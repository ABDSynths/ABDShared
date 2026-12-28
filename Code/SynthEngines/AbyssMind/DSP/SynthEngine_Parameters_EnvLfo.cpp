#include <algorithm>
#include <cmath>
#include "SynthEngine.h"

namespace ABD
{
namespace
{
// Piecewise log-linear interpolation calibrated directly against physical DM12 HW
float evalHardwareEnvTimeSec(float paramIdTimeSec) noexcept
{
    const float t = std::clamp(paramIdTimeSec / 10.0f, 0.0f, 1.0f);
    static constexpr float kAnchorT[] = {0.0f,
                                         15.0f / 255.0f,
                                         32.0f / 255.0f,
                                         48.0f / 255.0f,
                                         64.0f / 255.0f,
                                         80.0f / 255.0f,
                                         103.0f / 255.0f,
                                         128.0f / 255.0f,
                                         160.0f / 255.0f,
                                         180.0f / 255.0f,
                                         197.0f / 255.0f,
                                         220.0f / 255.0f,
                                         1.0f};
    static constexpr float kAnchorLog[] = {-6.0323f,
                                           -4.0174f,
                                           -1.8326f,
                                           -1.1394f,
                                           -0.7985f,
                                           -0.5108f,
                                           -0.1625f,
                                           0.0198f,
                                           0.4947f,
                                           1.0716f,
                                           1.9416f,
                                           2.7701f,
                                           3.0910f};
    for (int i = 0; i < 12; ++i)
    {
        if (t <= kAnchorT[i + 1])
        {
            const float u = (t - kAnchorT[i]) / (kAnchorT[i + 1] - kAnchorT[i]);
            return std::clamp(std::exp(kAnchorLog[i] + u * (kAnchorLog[i + 1] - kAnchorLog[i])), 0.001f, 30.0f);
        }
    }
    return 22.0f;
}

struct EnvParamIds
{
    const char *att, *dec, *sus, *rel;
    const char *attC, *decC, *susC, *relC;
};

static constexpr EnvParamIds kEnvIds[3] = {{"env1_attack",
                                            "env1_decay",
                                            "env1_sustain",
                                            "env1_release",
                                            "env1_attack_curve",
                                            "env1_decay_curve",
                                            "env1_sustain_curve",
                                            "env1_release_curve"},
                                           {"env2_attack",
                                            "env2_decay",
                                            "env2_sustain",
                                            "env2_release",
                                            "env2_attack_curve",
                                            "env2_decay_curve",
                                            "env2_sustain_curve",
                                            "env2_release_curve"},
                                           {"env3_attack",
                                            "env3_decay",
                                            "env3_sustain",
                                            "env3_release",
                                            "env3_attack_curve",
                                            "env3_decay_curve",
                                            "env3_sustain_curve",
                                            "env3_release_curve"}};
}  // namespace

void SynthEngine::updateEnvAndLfoParameters(const abd::synth::ParamReadContext &ctx, LfoBlockSyncState &syncState)
{
    auto getFloat = [&](const char *id) noexcept { return ctx.getFloat(ctx.userData, id, 0.0f); };
    auto getBool = [&](const char *id) noexcept { return ctx.getBool(ctx.userData, id); };
    auto getInt = [&](const char *id) noexcept { return ctx.getInt(ctx.userData, id); };
    auto domainOfFn = [&](const char *id, float norm) noexcept { return ctx.domainOf(ctx.userData, id, norm); };

    // Hardware DM12 Decay/Release (D=165, R=165 -> ~1.60 s vs 1.894 s Attack table).
    constexpr float kEnvDecayReleaseScale = 0.845f;

    for (int idx = 0; idx < 3; ++idx)
    {
        const auto &ids = kEnvIds[idx];
        const float rawAtt = getFloat(ids.att);
        const float rawDec = getFloat(ids.dec);
        const float rawSus = getFloat(ids.sus);
        const float rawRel = getFloat(ids.rel);
        const float rawAttC = getFloat(ids.attC);
        const float rawDecC = getFloat(ids.decC);
        const float rawSusC = getFloat(ids.susC);
        const float rawRelC = getFloat(ids.relC);

        auto &entry = lastEnvs[static_cast<size_t>(idx)];
        const bool changed = !envCacheInitialized || rawAtt != entry.att || rawDec != entry.dec || rawSus != entry.sus
                             || rawRel != entry.rel || rawAttC != entry.attC || rawDecC != entry.decC
                             || rawSusC != entry.susC || rawRelC != entry.relC;
        syncState.envChanged[idx] = changed;

        if (changed)
        {
            entry.att = rawAtt;
            entry.dec = rawDec;
            entry.sus = rawSus;
            entry.rel = rawRel;
            entry.attC = rawAttC;
            entry.decC = rawDecC;
            entry.susC = rawSusC;
            entry.relC = rawRelC;
            entry.attSec = evalHardwareEnvTimeSec(domainOfFn(ids.att, rawAtt));
            entry.decSec = evalHardwareEnvTimeSec(domainOfFn(ids.dec, rawDec)) * kEnvDecayReleaseScale;
            entry.susLvl = rawSus;
            entry.relSec = evalHardwareEnvTimeSec(domainOfFn(ids.rel, rawRel)) * kEnvDecayReleaseScale;
            entry.attCurve = domainOfFn(ids.attC, rawAttC);
            entry.decCurve = domainOfFn(ids.decC, rawDecC);
            entry.susCurve = domainOfFn(ids.susC, rawSusC);
            entry.relCurve = domainOfFn(ids.relC, rawRelC);
        }
    }
    envCacheInitialized = true;

    // LFOs: ley física canónica DM12 unificada en spec y Classic: 0.041*e^(7.374747t).
    syncState.rawRate1 = getFloat("lfo1_rate");
    syncState.rawRate2 = getFloat("lfo2_rate");
    syncState.rateHz1 = domainOfFn("lfo1_rate", syncState.rawRate1);
    syncState.rateHz2 = domainOfFn("lfo2_rate", syncState.rawRate2);
    syncState.delaySec1 = domainOfFn("lfo1_delay", getFloat("lfo1_delay"));
    syncState.delaySec2 = domainOfFn("lfo2_delay", getFloat("lfo2_delay"));
    syncState.slew1 = getFloat("lfo1_slew");
    syncState.slew2 = getFloat("lfo2_slew");
    syncState.shape1 = getInt("lfo1_shape");
    syncState.shape2 = getInt("lfo2_shape");
    syncState.keySync1 = getBool("lfo1_key_sync");
    syncState.keySync2 = getBool("lfo2_key_sync");
    const bool isPro = (engineConfig_.model == DeepMindModel::AbyssMindPro);
    syncState.extMode1 = isPro && getBool("lfo1_ext_mode");
    syncState.extMode2 = isPro && getBool("lfo2_ext_mode");
    syncState.tempoSync1 = getBool("lfo1_tempo_sync");
    syncState.tempoSync2 = getBool("lfo2_tempo_sync");
    syncState.syncDiv1 = std::clamp(getInt("lfo1_sync_div"), 0, 19);
    syncState.syncDiv2 = std::clamp(getInt("lfo2_sync_div"), 0, 19);
    syncState.keySyncMode1 = std::clamp(getInt("lfo1_keysync_mode"), 0, 2);
    syncState.keySyncMode2 = std::clamp(getInt("lfo2_keysync_mode"), 0, 2);
    syncState.pulse25_1 = getBool("lfo1_pulse25");
    syncState.pulse25_2 = getBool("lfo2_pulse25");
    syncState.bipolar1 = (getInt("lfo1_polarity") == 0);
    syncState.bipolar2 = (getInt("lfo2_polarity") == 0);
    syncState.depth1 = std::clamp(getFloat("lfo1_depth"), 0.0f, 1.0f);
    syncState.depth2 = std::clamp(getFloat("lfo2_depth"), 0.0f, 1.0f);

    // Leer modo Mono/Spread para LFOs globales (se aplica tras calcular masterBpm)
    lfo1MonoMode = getFloat("lfo1_mono_mode");
    lfo2MonoMode = getFloat("lfo2_mono_mode");
}

void SynthEngine::syncExtendedLfosToTransport(int chunkStart) noexcept
{
    if (!hostIsPlaying || sampleRate <= 1.0)
        return;

    const double beatAtChunk =
        hostPpqPosition + (static_cast<double>(chunkStart) / sampleRate) * (static_cast<double>(masterBpm) / 60.0);

    if (lfo1ExtMode && lfo1TempoSync && lfo1KeySyncMode == 1)
    {
        globalLfo1.syncToSongPosition(beatAtChunk);
        for (int i = 0; i < kNumVoices; ++i)
            voices[i].lfo1.syncToSongPosition(beatAtChunk);
    }
    if (lfo2ExtMode && lfo2TempoSync && lfo2KeySyncMode == 1)
    {
        globalLfo2.syncToSongPosition(beatAtChunk);
        for (int i = 0; i < kNumVoices; ++i)
            voices[i].lfo2.syncToSongPosition(beatAtChunk);
    }
}

}  // namespace ABD
