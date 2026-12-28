// SynthTier1GateMain.cpp — Shared executable driver for CLAP strictness-10 + RT zero-alloc + CPU + Golden/Baseline Audio.

#include "PluginWrapper/ClapPluginInstance.h"
#include "Testing/AudioBaselineSuite.h"
#include "Testing/ClapComplianceValidator.h"
#include "Testing/GoldenAudioRegression.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

ABD_INSTALL_GLOBAL_RT_NEW_HOOKS()

namespace
{
bool readTextFile(const std::string& path, std::string& out)
{
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return false;
    std::ostringstream ss;
    ss << ifs.rdbuf();
    out = ss.str();
    return true;
}

bool writeTextFile(const std::string& path, const std::string& content)
{
    std::error_code ec;
    const auto parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) std::filesystem::create_directories(parent, ec);
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) return false;
    ofs << content;
    return static_cast<bool>(ofs);
}

bool isMissingLocalRomAllowed(abd::plugin::IPluginEngine& eng)
{
    const char* allow = std::getenv("ABD_ALLOW_MISSING_LOCAL_BANKS");
    if (!allow || std::strcmp(allow, "1") != 0) return false;
    const std::string bankStatus = eng.handleCustomBridgeCall("getBankStatus", "");
    return bankStatus.find("\"bankMounted\":false") != std::string::npos
        || bankStatus.find("\"mounted\":false") != std::string::npos;
}
} // namespace

int main(int argc, char* argv[])
{
    bool writeGolden = false;
    std::string goldenPath, captureBaselinePath, checkBaselinePath, wavDir;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--write-golden") == 0 && i + 1 < argc) { writeGolden = true; goldenPath = argv[++i]; }
        else if (std::strcmp(argv[i], "--golden") == 0 && i + 1 < argc) goldenPath = argv[++i];
        else if (std::strcmp(argv[i], "--capture-baseline") == 0 && i + 1 < argc) captureBaselinePath = argv[++i];
        else if (std::strcmp(argv[i], "--check-baseline") == 0 && i + 1 < argc) checkBaselinePath = argv[++i];
        else if (std::strcmp(argv[i], "--wav-dir") == 0 && i + 1 < argc) wavDir = argv[++i];
    }

    const auto& desc = abd::plugin::getPluginDescriptor();
    if (!captureBaselinePath.empty() || !checkBaselinePath.empty())
    {
        auto eng = abd::plugin::createPluginEngine();
        if (!eng) { std::printf("[FAIL] createPluginEngine() returned null\n"); return 1; }
        (void)eng->handleCustomBridgeCall("bootstrapWorkspace", "{}");
        const auto suite = abd::testing::runBaselineSuite(*eng, captureBaselinePath.empty() ? std::filesystem::path {} : std::filesystem::path(wavDir));
        if (!captureBaselinePath.empty())
        {
            if (!writeTextFile(captureBaselinePath, abd::testing::serializeBaselineSuiteJson(suite)))
            {
                std::printf("[FAIL] Cannot write audio baseline: %s\n", captureBaselinePath.c_str());
                return 1;
            }
            std::printf("[%s] Audio baseline captured (%zu takes) -> %s\n", desc.name, suite.takes.size(), captureBaselinePath.c_str());
            return 0;
        }
        std::string jsonText, reason;
        abd::testing::AudioBaselineSuiteResult expected {};
        if (!readTextFile(checkBaselinePath, jsonText) || !abd::testing::parseBaselineSuiteJson(jsonText, expected))
        {
            std::printf("[FAIL] Missing or malformed audio baseline: %s\n", checkBaselinePath.c_str());
            return 1;
        }
        if (!abd::testing::verifyBaselineSuite(suite, expected, reason))
        {
            bool anyNan = false;
            for (const auto& t : suite.takes)
                if (t.nanInfCount > 0) anyNan = true;
            if (!anyNan && isMissingLocalRomAllowed(*eng))
            {
                std::printf("[%s] [SKIP] ROM local-only no montada bajo ABD_ALLOW_MISSING_LOCAL_BANKS=1; render finito OK (%zu takes)\n",
                    desc.name, suite.takes.size());
                return 0;
            }
            std::printf("[%s] [FAIL] Audio baseline regression: %s\n", desc.name, reason.c_str());
            return 1;
        }
        std::printf("[%s] Audio baseline verified (%zu takes OK)\n", desc.name, suite.takes.size());
        return 0;
    }

    auto engineForClap = abd::plugin::createPluginEngine();
    if (!engineForClap) { std::printf("[FAIL] createPluginEngine() returned null\n"); return 1; }
    abd::plugin::ClapPluginInstance inst(nullptr, desc, std::move(engineForClap), {});
    const auto clapRep = abd::testing::runStrictness10ClapValidation(inst.clapPlugin(), 48000.0);
    std::printf("[%s] CLAP Strictness-10: %d passed, %d failed | cpuMean=%.2f%% cpuP99=%.2f%% rtAllocs=%llu\n",
        desc.name, clapRep.passed, clapRep.failed, clapRep.cpuMeanPercent, clapRep.cpuP99Percent,
        static_cast<unsigned long long>(clapRep.rtAllocs));
    if (clapRep.failed > 0) { std::printf("  [FAIL] %s\n", clapRep.firstError.c_str()); return 1; }

    auto goldenEngine = abd::plugin::createPluginEngine();
    (void)goldenEngine->handleCustomBridgeCall("bootstrapWorkspace", "{}");
    const auto metrics = abd::testing::renderStandardGoldenPhrase(*goldenEngine, 48000.0, 64);
    if (writeGolden && !goldenPath.empty())
    {
        if (!writeTextFile(goldenPath, abd::testing::serializeGoldenMetricsJson(goldenEngine->getEngineTypeId(), metrics)))
        {
            std::printf("[FAIL] Cannot write golden baseline: %s\n", goldenPath.c_str());
            return 1;
        }
        std::printf("[%s] Golden audio baseline written to %s (rmsL=%.6f, rmsR=%.6f)\n", desc.name, goldenPath.c_str(), metrics.rmsL, metrics.rmsR);
        return 0;
    }
    if (!goldenPath.empty())
    {
        std::string jsonText, reason;
        abd::testing::GoldenAudioMetrics expected {};
        if (!readTextFile(goldenPath, jsonText) || !abd::testing::parseGoldenMetricsJson(jsonText, expected))
        {
            std::printf("[FAIL] Missing or malformed golden baseline: %s\n", goldenPath.c_str());
            return 1;
        }
        if (!abd::testing::verifyGoldenMetrics(metrics, expected, {}, reason))
        {
            if (metrics.nanInfCount == 0 && isMissingLocalRomAllowed(*goldenEngine))
            {
                std::printf("[%s] [SKIP] ROM local-only no montada bajo ABD_ALLOW_MISSING_LOCAL_BANKS=1; CLAP Strictness-10 y render finito OK\n",
                    desc.name);
                return 0;
            }
            std::printf("[FAIL] Golden audio regression: %s (rmsL=%.6f vs %.6f)\n", reason.c_str(), metrics.rmsL, expected.rmsL);
            return 1;
        }
        std::printf("[%s] Golden audio verified (rmsL=%.6f, low=%.6f, mid=%.6f, high=%.6f)\n", desc.name, metrics.rmsL, metrics.lowBandRms, metrics.midBandRms, metrics.highBandRms);
    }
    return 0;
}
