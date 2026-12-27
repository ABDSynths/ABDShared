#pragma once
// AudioBaselineSuite.h — Fixed-MIDI 4-take audio baseline capture & regression check (48 kHz, 1.5 s).

#include "PluginWrapper/IPluginEngine.h"
#include "PluginWrapper/PluginBridgeJson.h"
#include "SynthCore/MiniJsonParser.h"
#include "Testing/AudioBaselineMath.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace abd::testing
{

inline constexpr double kBaselineSampleRate = 48000.0;
inline constexpr int kBaselineBlockSize = 64;
inline constexpr int kBaselineTotalBlocks = 1125; // 72000 samples = 1.5 s at 48 kHz
inline constexpr double kBaselineMaxRmsDiffDb = 0.10;
inline constexpr double kBaselineMinSpectralCorr = 0.999;

struct AudioBaselineTake
{
    std::string id;
    int presetIndex { -1 };
    double rmsL { 0.0 };
    double rmsR { 0.0 };
    double rmsMono { 0.0 };
    double peakL { 0.0 };
    double peakR { 0.0 };
    double spectralCentroidHz { 0.0 };
    std::uint64_t nanInfCount { 0 };
    std::string pcmSha256;
    std::array<double, kBaselineBands> spectrum32 {};
};

struct AudioBaselineSuiteResult
{
    std::string engineId;
    std::vector<AudioBaselineTake> takes;
};

[[nodiscard]] inline AudioBaselineTake renderBaselineTake(
    abd::plugin::IPluginEngine& engine,
    std::string_view takeId,
    int presetIndex,
    int fallbackVariant,
    const std::filesystem::path& wavPath)
{
    AudioBaselineTake t {};
    t.id = std::string(takeId);
    t.presetIndex = presetIndex;

    engine.prepare(kBaselineSampleRate, kBaselineBlockSize);
    engine.reset();

    if (presetIndex >= 0)
    {
        const bool loaded = (engine.getFactoryPresetCount() > presetIndex) && engine.loadFactoryPreset(presetIndex);
        if (!loaded)
        {
            const std::size_t pCount = engine.getParamCount();
            const auto* descs = engine.getParamDescriptors();
            int tweaked = 0;
            for (std::size_t i = 0; i < pCount && descs != nullptr && tweaked < 2; ++i)
            {
                const auto& d = descs[i];
                if ((d.flags & (abd::plugin::kParamStepped | abd::plugin::kParamBoolean | abd::plugin::kParamHidden | abd::plugin::kParamReadOnly)) != 0u)
                    continue;
                if (d.maxValue <= d.minValue)
                    continue;
                const float frac = (fallbackVariant == 1)
                    ? (tweaked == 0 ? 0.35f : 0.65f)
                    : (tweaked == 0 ? 0.70f : 0.25f);
                engine.setParamByIndex(d.id, d.minValue + frac * (d.maxValue - d.minValue));
                ++tweaked;
            }
        }
    }

    const std::size_t totalSamples = static_cast<std::size_t>(kBaselineTotalBlocks) * static_cast<std::size_t>(kBaselineBlockSize);
    std::vector<float> allL(totalSamples, 0.0f), allR(totalSamples, 0.0f);
    std::array<float, kBaselineBlockSize> blkL {}, blkR {};

    double sumSqL = 0.0, sumSqR = 0.0, sumSqMono = 0.0;
    for (int blk = 0; blk < kBaselineTotalBlocks; ++blk)
    {
        if (blk == 0)
        {
            engine.noteOn(60, 0.90f);
            engine.noteOn(64, 0.72f);
            engine.noteOn(67, 0.55f);
        }
        else if (blk == 150)
        {
            const std::uint8_t pbUp[3] { 0xE0, 0x00, 0x60 };
            engine.handleRawMidi(pbUp, 3);
        }
        else if (blk == 300)
        {
            engine.noteOn(72, 0.95f);
            const std::uint8_t atOn[2] { 0xD0, 96 };
            engine.handleRawMidi(atOn, 2);
        }
        else if (blk == 450)
        {
            const std::uint8_t pbCenter[3] { 0xE0, 0x00, 0x40 };
            const std::uint8_t atOff[2] { 0xD0, 0 };
            engine.handleRawMidi(pbCenter, 3);
            engine.handleRawMidi(atOff, 2);
        }
        else if (blk == 650)
        {
            engine.noteOff(60);
            engine.noteOff(64);
            engine.noteOff(67);
            engine.noteOff(72);
        }

        blkL.fill(0.0f);
        blkR.fill(0.0f);
        (void)engine.renderBlock(blkL.data(), blkR.data(), kBaselineBlockSize);

        const std::size_t base = static_cast<std::size_t>(blk) * static_cast<std::size_t>(kBaselineBlockSize);
        for (int i = 0; i < kBaselineBlockSize; ++i)
        {
            const float l = blkL[static_cast<std::size_t>(i)];
            const float r = blkR[static_cast<std::size_t>(i)];
            if (!std::isfinite(l) || !std::isfinite(r)) { ++t.nanInfCount; continue; }
            allL[base + static_cast<std::size_t>(i)] = l;
            allR[base + static_cast<std::size_t>(i)] = r;
            const double dl = static_cast<double>(l);
            const double dr = static_cast<double>(r);
            const double mono = 0.5 * (dl + dr);
            sumSqL += dl * dl;
            sumSqR += dr * dr;
            sumSqMono += mono * mono;
            t.peakL = (std::max)(t.peakL, std::abs(dl));
            t.peakR = (std::max)(t.peakR, std::abs(dr));
        }
    }

    const double n = static_cast<double>(totalSamples);
    t.rmsL = std::sqrt(sumSqL / n);
    t.rmsR = std::sqrt(sumSqR / n);
    t.rmsMono = std::sqrt(sumSqMono / n);
    computeSpectrum32(allL, allR, kBaselineSampleRate, t.spectrum32, t.spectralCentroidHz);
    (void)encodeAndWriteStereoWav(wavPath, allL, allR, static_cast<int>(kBaselineSampleRate), t.pcmSha256);
    return t;
}

[[nodiscard]] inline AudioBaselineSuiteResult runBaselineSuite(
    abd::plugin::IPluginEngine& engine,
    const std::filesystem::path& wavDir = {})
{
    AudioBaselineSuiteResult res {};
    res.engineId = engine.getEngineTypeId() ? engine.getEngineTypeId() : "";
    auto wavFor = [&](const char* name) -> std::filesystem::path {
        return wavDir.empty() ? std::filesystem::path {} : (wavDir / (std::string(name) + ".wav"));
    };
    res.takes.push_back(renderBaselineTake(engine, "init", -1, 0, wavFor("init")));
    res.takes.push_back(renderBaselineTake(engine, "factory_0", 0, 0, wavFor("factory_0")));
    res.takes.push_back(renderBaselineTake(engine, "factory_1", 1, 1, wavFor("factory_1")));
    res.takes.push_back(renderBaselineTake(engine, "factory_2", 2, 2, wavFor("factory_2")));
    return res;
}

[[nodiscard]] inline std::string serializeBaselineSuiteJson(const AudioBaselineSuiteResult& suite)
{
    std::ostringstream os;
    char num[64];
    os << "{\n"
       << "  \"schemaVersion\": 1,\n"
       << "  \"schema\": \"abd.audioBaseline.v1\",\n"
       << "  \"engineId\": \"" << abd::plugin::jsonEscape(suite.engineId) << "\",\n"
       << "  \"sampleRate\": 48000,\n"
       << "  \"blockSize\": 64,\n"
       << "  \"durationSec\": 1.5,\n"
       << "  \"thresholds\": { \"maxRmsDiffDb\": 0.1, \"minSpectralCorrelation\": 0.999 },\n"
       << "  \"takes\": [\n";
    for (std::size_t i = 0; i < suite.takes.size(); ++i)
    {
        const auto& t = suite.takes[i];
        os << "    {\n"
           << "      \"id\": \"" << abd::plugin::jsonEscape(t.id) << "\",\n"
           << "      \"presetIndex\": " << t.presetIndex << ",\n";
        std::snprintf(num, sizeof(num), "%.8f", t.rmsL); os << "      \"rmsL\": " << num << ",\n";
        std::snprintf(num, sizeof(num), "%.8f", t.rmsR); os << "      \"rmsR\": " << num << ",\n";
        std::snprintf(num, sizeof(num), "%.8f", t.rmsMono); os << "      \"rmsMono\": " << num << ",\n";
        std::snprintf(num, sizeof(num), "%.8f", t.peakL); os << "      \"peakL\": " << num << ",\n";
        std::snprintf(num, sizeof(num), "%.8f", t.peakR); os << "      \"peakR\": " << num << ",\n";
        std::snprintf(num, sizeof(num), "%.3f", t.spectralCentroidHz); os << "      \"spectralCentroidHz\": " << num << ",\n";
        os << "      \"nanInfCount\": " << static_cast<unsigned long long>(t.nanInfCount) << ",\n"
           << "      \"pcmSha256\": \"" << t.pcmSha256 << "\",\n"
           << "      \"spectrum32\": [";
        for (std::size_t b = 0; b < kBaselineBands; ++b)
        {
            std::snprintf(num, sizeof(num), "%.8f", t.spectrum32[b]);
            os << num << (b + 1 < kBaselineBands ? ", " : "");
        }
        os << "]\n    }" << (i + 1 < suite.takes.size() ? "," : "") << "\n";
    }
    os << "  ]\n}\n";
    return os.str();
}

[[nodiscard]] inline bool parseBaselineSuiteJson(std::string_view jsonText, AudioBaselineSuiteResult& out)
{
    abd::synth::json::JsonValue root;
    if (!abd::synth::json::parseJson(jsonText, root) || !root.isObject()) return false;
    const auto* eid = root.find("engineId");
    const auto* takesVal = root.find("takes");
    if (!takesVal || !takesVal->isArray()) return false;
    out.engineId = (eid && eid->isString()) ? eid->strVal : "";
    out.takes.clear();
    for (const auto& item : takesVal->arrVal)
    {
        if (!item.isObject()) return false;
        AudioBaselineTake t {};
        const auto* idV = item.find("id");
        const auto* rmsLV = item.find("rmsL");
        const auto* rmsRV = item.find("rmsR");
        const auto* rmsMV = item.find("rmsMono");
        const auto* cenV = item.find("spectralCentroidHz");
        const auto* specV = item.find("spectrum32");
        if (!idV || !idV->isString() || !rmsLV || !rmsLV->isNumber() || !rmsRV || !rmsRV->isNumber()
            || !rmsMV || !rmsMV->isNumber() || !cenV || !cenV->isNumber() || !specV || !specV->isArray()
            || specV->arrVal.size() != kBaselineBands)
            return false;
        t.id = idV->strVal;
        t.rmsL = rmsLV->numVal;
        t.rmsR = rmsRV->numVal;
        t.rmsMono = rmsMV->numVal;
        t.spectralCentroidHz = cenV->numVal;
        for (std::size_t b = 0; b < kBaselineBands; ++b)
        {
            if (!specV->arrVal[b].isNumber()) return false;
            t.spectrum32[b] = specV->arrVal[b].numVal;
        }
        out.takes.push_back(std::move(t));
    }
    return !out.takes.empty();
}

[[nodiscard]] inline bool verifyBaselineSuite(
    const AudioBaselineSuiteResult& actual,
    const AudioBaselineSuiteResult& expected,
    std::string& outFailureReason)
{
    if (actual.takes.size() != expected.takes.size())
    {
        outFailureReason = "Take count mismatch";
        return false;
    }
    for (std::size_t i = 0; i < actual.takes.size(); ++i)
    {
        const auto& a = actual.takes[i];
        const auto& e = expected.takes[i];
        if (a.nanInfCount > 0u) { outFailureReason = a.id + ": non-finite samples"; return false; }
        if (e.rmsMono <= 1.0e-5)
        {
            if (a.rmsMono > 1.0e-4) { outFailureReason = a.id + ": expected silence but got signal"; return false; }
            std::printf("  [baseline] %-10s silent-match rms=%.6f\n", a.id.c_str(), a.rmsMono);
            continue;
        }
        const double diffDb = std::abs(20.0 * std::log10((a.rmsMono + 1.0e-9) / (e.rmsMono + 1.0e-9)));
        const double corr = spectralCorrelation(a.spectrum32, e.spectrum32);
        std::printf("  [baseline] %-10s rmsDiff=%.4fdB specCorr=%.6f centroid=%.1fHz\n",
                    a.id.c_str(), diffDb, corr, a.spectralCentroidHz);
        if (diffDb > kBaselineMaxRmsDiffDb)
        {
            outFailureReason = a.id + ": RMS drift > 0.1 dB";
            return false;
        }
        if (corr < kBaselineMinSpectralCorr)
        {
            outFailureReason = a.id + ": spectral correlation < 0.999";
            return false;
        }
    }
    return true;
}

} // namespace abd::testing
