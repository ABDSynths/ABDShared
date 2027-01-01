#include "SynthEngines/Sys8/Sys8SoundEngine.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

using abd::engines::Sys8SoundEngine;

int main()
{
    int failed = 0;
    auto check = [&](bool cond, const char* msg) {
        std::printf("  [%s] %s\n", cond ? "PASS" : "FAIL", msg);
        if (!cond) ++failed;
    };

    std::printf("  [INFO] sizeof(Sys8SoundEngine) = %zu bytes (%.1f KB)\n",
                sizeof(Sys8SoundEngine), static_cast<double>(sizeof(Sys8SoundEngine)) / 1024.0);

    auto engine = std::make_unique<Sys8SoundEngine>();
    engine->prepare(48000.0, 256);

    const auto desc = engine->getDescriptor();
    check(std::string(desc.typeId) == "sys8_synth", "typeId == sys8_synth");
    check(!desc.supportsDrumMode && desc.supportsBankArchives, "descriptor supportsBankArchives == true, drum == false");
    check(engine->getFactoryPresetCount() == 16, "16 factory presets");

    std::size_t ctrlCount = 0;
    const auto* ctrls = engine->getControlInputDescriptors(ctrlCount);
    bool allRolesValid = (ctrls != nullptr && ctrlCount >= 12);
    for (std::size_t i = 0; i < ctrlCount; ++i)
        if (ctrls[i].semanticRole == 0) allRolesValid = false;
    check(allRolesValid, "all control inputs declare valid SemanticRoleHash");

    // Host aliases round-trip
    float val = 0.0f;
    check(engine->setParamByKey("cutoffHz", 1500.0f) && engine->getParamByKey("cutoffHz", val) && std::abs(val - 1500.0f) < 1.0f,
          "cutoffHz host alias round-trip");
    check(engine->setParamByKey("p1.resonance", 0.5f) && engine->getParamByKey("p1.resonance", val) && std::abs(val - 0.5f) < 0.01f,
          "p1.resonance host alias round-trip");
    check(engine->setParamByKey("lfo1.rate", 6.5f) && engine->getParamByKey("lfo1.rate", val) && std::abs(val - 6.5f) < 0.01f,
          "lfo1.rate host alias round-trip");
    check(engine->setParamByKey("p1.level", 0.8f) && engine->getParamByKey("p1.level", val) && std::abs(val - 0.8f) < 0.01f,
          "p1.level host alias round-trip");
    check(engine->setParamByKey("p1.pan", -0.25f) && engine->getParamByKey("p1.pan", val) && std::abs(val + 0.25f) < 0.01f,
          "p1.pan host alias round-trip");

    // Idle auto-sleep before noteOn
    std::array<float, 256> l {}, r {};
    check(!engine->renderBlock(l.data(), r.data(), 256), "idle auto-sleep returns false before noteOn");

    // Render 1 second (48000 samples) finite and audible
    engine->noteOn(60, 0.9f);
    float peak = 0.0f;
    bool allFinite = true;
    for (int b = 0; b < 188; ++b)
    {
        (void)engine->renderBlock(l.data(), r.data(), 256);
        for (int i = 0; i < 256; ++i)
        {
            if (!std::isfinite(l[i]) || !std::isfinite(r[i])) allFinite = false;
            peak = std::max(peak, std::max(std::abs(l[i]), std::abs(r[i])));
        }
    }
    check(allFinite && peak > 0.01f, "1s render produces finite audible stereo audio");

    // Auto-sleep after noteOff & tail drain
    engine->allNotesOff();
    bool slept = false;
    for (int b = 0; b < 600; ++b)
    {
        if (!engine->renderBlock(l.data(), r.data(), 256)) { slept = true; break; }
    }
    check(slept, "engine auto-sleeps after tail decays");

    // JSON round-trip on CDD parameter
    (void)engine->setParamByKey("filter_cutoff", 142.0f);
    const std::string json = engine->serializeStateJson();
    auto restored = std::make_unique<Sys8SoundEngine>();
    restored->prepare(48000.0, 256);
    check(restored->deserializeStateJson(json) && restored->getParamByKey("filter_cutoff", val) && std::abs(val - 142.0f) < 0.1f,
          "JSON state round-trip preserves filter_cutoff");

    return failed == 0 ? 0 : 1;
}
