#pragma once
#include "Sys8Curves.h"
#include "Sys8Registry.gen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace abd::abdrsys8::plugin
{
struct Sys8Patch
{
    int osc1Wave { 0 }, osc1Var { 1 }, osc1OctaveSt { 0 }, osc1CoarseSt { 0 }, osc1Mod { 0 };
    float osc1FineCents { 0.0f }, osc1Color { 0.25f }, osc1CrossMod { 0.0f };

    int osc2Wave { 0 }, osc2Var { 1 }, osc2OctaveSt { 0 }, osc2CoarseSt { 0 }, osc2Mod { 0 };
    float osc2FineCents { 0.0f }, osc2Color { 0.25f };
    bool osc2Ring { false }, osc2Sync { false };

    int osc3Wave { 0 };
    float osc3Color { 0.0f }, osc3TuneCents { 0.0f };

    float osc1Lvl { 0.8f }, osc2Lvl { 0.35f }, osc3Lvl { 0.0f }, noiseLvl { 0.0f };
    bool noiseWhite { true };

    float pitchEnvDepthSt { 0.0f }, pitchEnvAtkMs { 1.0f }, pitchEnvDecMs { 80.0f };

    int lfoWave { 0 }, lfoVar { 1 };
    float lfoRateHz { 2.5f }, lfoFadeMs { 0.0f };
    float lfoPitch { 0.0f }, lfoFilter { 0.0f }, lfoAmp { 0.0f };
    bool lfoKeyTrig { false }, lfoTrigEnv { false };

    int filterVar { 1 }, filterType { 0 };
    float cutoffHz { 4200.0f }, res01 { 0.2f }, hpfHz { 20.0f };
    float filterEnv { 0.2f }, filterKey { 0.0f }, filterVelSens { 0.0f };
    float fltAtkMs { 4.0f }, fltDecMs { 240.0f }, fltSus01 { 0.6f }, fltRelMs { 180.0f };

    float ampLevel { 0.85f }, ampTone { 0.0f }, ampVelSens { 0.0f };
    float ampAtkMs { 1.0f }, ampDecMs { 220.0f }, ampSus01 { 0.72f }, ampRelMs { 180.0f };

    int fxType { 0 }, delayType { 0 }, reverbType { 0 };
    float fxTone { 0.0f }, fxDepth { 0.0f };
    float delayTimeSec { 0.32f }, delayLevel { 0.0f }, dlyHiCutHz { 1800.0f };
    float reverbTime { 0.55f }, reverbLevel { 0.0f }, reverbPreDelayMs { 20.0f };

    int monoMode { 0 }, octaveShiftSt { 0 }, transposeSt { 0 }, bendGain { 0 };
    int partOctaveSt { 0 }, partTransposeSt { 0 };
    bool legato { false }, velocityOff { false }, boostMode { false };
    float portamentoMs { 5.0f }, bendRangeSt { 2.0f }, pan01 { 0.5f }, condition01 { 0.1f };
    float bendSensPitch { 1.0f }, bendSensFilter { 0.0f }, modSensPitch { 0.5f }, modSensFilter { 0.0f };
    float masterTuneHz { 440.0f }, partLevelDb { 0.0f }, partFineCents { 0.0f }, outputGainDb { 0.0f };
    bool vocCarrier { false };
    float vocFormant01 { 0.0f }, vocConsonantBi { 0.0f }, vocBalanceBi { 0.0f };
};

struct Sys8ParamIndices
{
    int osc1Wave { -1 }, osc1Var { -1 }, osc1Octave { -1 }, osc1Coarse { -1 }, osc1Fine { -1 };
    int osc1Color { -1 }, osc1Mod { -1 }, osc1CrossMod { -1 };
    int osc2Wave { -1 }, osc2Var { -1 }, osc2Octave { -1 }, osc2Coarse { -1 }, osc2Fine { -1 };
    int osc2Color { -1 }, osc2Mod { -1 }, osc2Ring { -1 }, osc2Sync { -1 };
    int osc3Wave { -1 }, osc3Color { -1 }, osc3Tune { -1 };
    int mixOsc1 { -1 }, mixOsc2 { -1 }, mixOsc3 { -1 }, mixNoise { -1 }, mixNoiseType { -1 };
    int pitAmt { -1 }, pitAtk { -1 }, pitDec { -1 };
    int lfoWave { -1 }, lfoVar { -1 }, lfoRate { -1 }, lfoPit { -1 }, lfoFlt { -1 }, lfoAmp { -1 };
    int lfoFade { -1 }, lfoKeyTrig { -1 }, lfoTrigEnv { -1 };
    int fltVar { -1 }, fltType { -1 }, fltCut { -1 }, fltRes { -1 }, fltHpf { -1 };
    int fltEnv { -1 }, fltKey { -1 }, fltVel { -1 }, fltAtk { -1 }, fltDec { -1 }, fltSus { -1 }, fltRel { -1 };
    int ampVel { -1 }, ampTone { -1 }, ampLvl { -1 }, ampAtk { -1 }, ampDec { -1 }, ampSus { -1 }, ampRel { -1 };
    int fxType { -1 }, fxTone { -1 }, fxDepth { -1 };
    int dlyType { -1 }, dlyTime { -1 }, dlyLvl { -1 }, dlyHiCut { -1 };
    int revType { -1 }, revTime { -1 }, revLvl { -1 }, revPreDly { -1 };
    int mono { -1 }, legato { -1 }, porta { -1 }, bendRange { -1 }, bendGain { -1 };
    int bendSensPit { -1 }, bendSensFlt { -1 }, modSensPit { -1 }, modSensFlt { -1 };
    int octShift { -1 }, transpose { -1 }, masterTune { -1 }, velOff { -1 }, pan { -1 }, cond { -1 };
    int partLvl { -1 }, partOct { -1 }, partTrans { -1 }, partFine { -1 }, outGain { -1 }, boost { -1 };
    int vocCarrier { -1 }, vocFormant { -1 }, vocConsonant { -1 }, vocBalance { -1 };
};

[[nodiscard]] inline int findSys8Idx(const char* id) noexcept
{
    const auto* p = ABDRSYS8::Registry::findParameterById(id);
    return p ? static_cast<int>(p->index) : -1;
}

[[nodiscard]] inline Sys8ParamIndices resolveSys8Indices() noexcept
{
    Sys8ParamIndices i {};
    i.osc1Wave = findSys8Idx("osc1_wave"); i.osc1Var = findSys8Idx("osc1_variation");
    i.osc1Octave = findSys8Idx("osc1_octave"); i.osc1Coarse = findSys8Idx("osc1_coarse_tune");
    i.osc1Fine = findSys8Idx("osc1_fine_tune"); i.osc1Color = findSys8Idx("osc1_color");
    i.osc1Mod = findSys8Idx("osc1_mod"); i.osc1CrossMod = findSys8Idx("osc1_cross_mod");
    i.osc2Wave = findSys8Idx("osc2_wave"); i.osc2Var = findSys8Idx("osc2_variation");
    i.osc2Octave = findSys8Idx("osc2_octave"); i.osc2Coarse = findSys8Idx("osc2_coarse_tune");
    i.osc2Fine = findSys8Idx("osc2_fine_tune"); i.osc2Color = findSys8Idx("osc2_color");
    i.osc2Mod = findSys8Idx("osc2_mod"); i.osc2Ring = findSys8Idx("osc2_ring"); i.osc2Sync = findSys8Idx("osc2_sync");
    i.osc3Wave = findSys8Idx("osc3_wave"); i.osc3Color = findSys8Idx("osc3_color"); i.osc3Tune = findSys8Idx("osc3_tune");
    i.mixOsc1 = findSys8Idx("mixer_osc1_level"); i.mixOsc2 = findSys8Idx("mixer_osc2_level");
    i.mixOsc3 = findSys8Idx("mixer_osc3_level"); i.mixNoise = findSys8Idx("mixer_noise_level");
    i.mixNoiseType = findSys8Idx("mixer_noise_type");
    i.pitAmt = findSys8Idx("pitch_env_amount"); i.pitAtk = findSys8Idx("pitch_env_attack"); i.pitDec = findSys8Idx("pitch_env_decay");
    i.lfoWave = findSys8Idx("lfo_wave"); i.lfoVar = findSys8Idx("lfo_variation"); i.lfoRate = findSys8Idx("lfo_rate");
    i.lfoPit = findSys8Idx("lfo_pitch"); i.lfoFlt = findSys8Idx("lfo_filter"); i.lfoAmp = findSys8Idx("lfo_amp");
    i.lfoFade = findSys8Idx("lfo_fade_time"); i.lfoKeyTrig = findSys8Idx("lfo_key_trig"); i.lfoTrigEnv = findSys8Idx("lfo_trig_env");
    i.fltVar = findSys8Idx("filter_variation"); i.fltType = findSys8Idx("filter_type");
    i.fltCut = findSys8Idx("filter_cutoff"); i.fltRes = findSys8Idx("filter_resonance"); i.fltHpf = findSys8Idx("hpf_cutoff");
    i.fltEnv = findSys8Idx("filter_env"); i.fltKey = findSys8Idx("filter_key"); i.fltVel = findSys8Idx("filter_velocity_sens");
    i.fltAtk = findSys8Idx("filter_attack"); i.fltDec = findSys8Idx("filter_decay");
    i.fltSus = findSys8Idx("filter_sustain"); i.fltRel = findSys8Idx("filter_release");
    i.ampVel = findSys8Idx("amp_velocity_sens"); i.ampTone = findSys8Idx("amp_tone"); i.ampLvl = findSys8Idx("amp_level");
    i.ampAtk = findSys8Idx("amp_attack"); i.ampDec = findSys8Idx("amp_decay");
    i.ampSus = findSys8Idx("amp_sustain"); i.ampRel = findSys8Idx("amp_release");
    i.fxType = findSys8Idx("effects_type"); i.fxTone = findSys8Idx("effects_tone"); i.fxDepth = findSys8Idx("effects_depth");
    i.dlyType = findSys8Idx("delay_chorus_type"); i.dlyTime = findSys8Idx("delay_chorus_time");
    i.dlyLvl = findSys8Idx("delay_chorus_level"); i.dlyHiCut = findSys8Idx("dlyhicut");
    i.revType = findSys8Idx("reverb_type"); i.revTime = findSys8Idx("reverb_time");
    i.revLvl = findSys8Idx("reverb_level"); i.revPreDly = findSys8Idx("reverb_pre_delay");
    i.mono = findSys8Idx("mono"); i.legato = findSys8Idx("legato"); i.porta = findSys8Idx("portamento_time");
    i.bendRange = findSys8Idx("bend_range"); i.bendGain = findSys8Idx("bend_gain");
    i.bendSensPit = findSys8Idx("bend_sens_pitch"); i.bendSensFlt = findSys8Idx("bend_sens_filter");
    i.modSensPit = findSys8Idx("mod_sens_pitch"); i.modSensFlt = findSys8Idx("mod_sens_filter");
    i.octShift = findSys8Idx("octave_shift"); i.transpose = findSys8Idx("transpose");
    i.masterTune = findSys8Idx("master_tune"); i.velOff = findSys8Idx("velocity_off");
    i.pan = findSys8Idx("part_pan"); i.cond = findSys8Idx("condition");
    i.partLvl = findSys8Idx("part_level"); i.partOct = findSys8Idx("part_octave");
    i.partTrans = findSys8Idx("part_transpose"); i.partFine = findSys8Idx("part_fine_tune");
    i.outGain = findSys8Idx("output_gain"); i.boost = findSys8Idx("boost_mode");
    i.vocCarrier = findSys8Idx("input_voc_carrier"); i.vocFormant = findSys8Idx("input_voc_formant");
    i.vocConsonant = findSys8Idx("input_voc_consonant"); i.vocBalance = findSys8Idx("input_voc_balance");
    return i;
}

template <std::size_t N>
[[nodiscard]] inline Sys8Patch decodeSys8Patch(const std::array<float, N>& raw, const Sys8ParamIndices& ix) noexcept
{
    auto g = [&](int idx, float fb) noexcept {
        return (idx >= 0 && static_cast<std::size_t>(idx) < N) ? raw[static_cast<std::size_t>(idx)] : fb;
    };
    auto u255 = [&](int idx, float fb) noexcept { return std::clamp(g(idx, fb) * (1.0f / 255.0f), 0.0f, 1.0f); };
    auto bi128 = [&](int idx, float fb) noexcept { return std::clamp(g(idx, fb) * (1.0f / 128.0f), -1.0f, 1.0f); };
    static constexpr std::array<int, 6> kOctSt { -36, -24, -12, 0, 12, 24 };

    Sys8Patch p {};
    p.osc1Wave = std::clamp(static_cast<int>(std::lround(g(ix.osc1Wave, 0.0f))), 0, 5);
    p.osc1Var = std::clamp(static_cast<int>(std::lround(g(ix.osc1Var, 1.0f))), 1, 4);
    p.osc1OctaveSt = kOctSt[static_cast<std::size_t>(std::clamp(static_cast<int>(std::lround(g(ix.osc1Octave, 3.0f))), 0, 5))];
    p.osc1CoarseSt = std::clamp(static_cast<int>(std::lround(g(ix.osc1Coarse, 0.0f))), -11, 11);
    p.osc1FineCents = bi128(ix.osc1Fine, 0.0f) * 100.0f;
    p.osc1Color = u255(ix.osc1Color, 64.0f);
    p.osc1Mod = std::clamp(static_cast<int>(std::lround(g(ix.osc1Mod, 0.0f))), 0, 5);
    p.osc1CrossMod = u255(ix.osc1CrossMod, 0.0f);

    p.osc2Wave = std::clamp(static_cast<int>(std::lround(g(ix.osc2Wave, 0.0f))), 0, 5);
    p.osc2Var = std::clamp(static_cast<int>(std::lround(g(ix.osc2Var, 1.0f))), 1, 4);
    p.osc2OctaveSt = kOctSt[static_cast<std::size_t>(std::clamp(static_cast<int>(std::lround(g(ix.osc2Octave, 3.0f))), 0, 5))];
    p.osc2CoarseSt = std::clamp(static_cast<int>(std::lround(g(ix.osc2Coarse, 0.0f))), -11, 11);
    p.osc2FineCents = bi128(ix.osc2Fine, 0.0f) * 100.0f;
    p.osc2Color = u255(ix.osc2Color, 64.0f);
    p.osc2Mod = std::clamp(static_cast<int>(std::lround(g(ix.osc2Mod, 0.0f))), 0, 5);
    p.osc2Ring = g(ix.osc2Ring, 0.0f) >= 0.5f;
    p.osc2Sync = g(ix.osc2Sync, 0.0f) >= 0.5f;

    p.osc3Wave = std::clamp(static_cast<int>(std::lround(g(ix.osc3Wave, 0.0f))), 0, 5);
    p.osc3Color = u255(ix.osc3Color, 0.0f);
    p.osc3TuneCents = std::clamp(g(ix.osc3Tune, 0.0f), -1200.0f, 1200.0f);

    p.osc1Lvl = curves::mixerGainLinear(u255(ix.mixOsc1, 200.0f), 0.0f);
    p.osc2Lvl = curves::mixerGainLinear(u255(ix.mixOsc2, 90.0f), 0.0f);
    p.osc3Lvl = curves::mixerGainLinear(u255(ix.mixOsc3, 0.0f), 1.34f);
    p.noiseLvl = curves::mixerGainLinear(u255(ix.mixNoise, 0.0f), -4.47f);
    p.noiseWhite = g(ix.mixNoiseType, 1.0f) >= 0.5f;

    p.pitchEnvDepthSt = bi128(ix.pitAmt, 0.0f) * curves::kPitchEnvMaxSt;
    p.pitchEnvAtkMs = curves::pitchEnvAttackMs(u255(ix.pitAtk, 0.0f));
    p.pitchEnvDecMs = curves::pitchEnvDecayT20Ms(u255(ix.pitDec, 40.0f));

    p.lfoWave = std::clamp(static_cast<int>(std::lround(g(ix.lfoWave, 0.0f))), 0, 5);
    p.lfoVar = std::clamp(static_cast<int>(std::lround(g(ix.lfoVar, 1.0f))), 1, 3);
    p.lfoRateHz = curves::lfoRateHz(u255(ix.lfoRate, 84.0f));
    p.lfoFadeMs = curves::lfoFadeMs(u255(ix.lfoFade, 0.0f));
    p.lfoPitch = bi128(ix.lfoPit, 0.0f); p.lfoFilter = bi128(ix.lfoFlt, 0.0f); p.lfoAmp = bi128(ix.lfoAmp, 0.0f);
    p.lfoKeyTrig = g(ix.lfoKeyTrig, 0.0f) >= 0.5f; p.lfoTrigEnv = g(ix.lfoTrigEnv, 0.0f) >= 0.5f;

    p.filterVar = std::clamp(static_cast<int>(std::lround(g(ix.fltVar, 1.0f))), 1, 8);
    p.filterType = std::clamp(static_cast<int>(std::lround(g(ix.fltType, 0.0f))), 0, 5);
    p.cutoffHz = curves::cutoffHzFromRaw(u255(ix.fltCut, 180.0f));
    p.res01 = curves::resonanceFromRaw(u255(ix.fltRes, 40.0f));
    p.hpfHz = curves::hpfHzFromRaw(u255(ix.fltHpf, 0.0f));
    p.filterEnv = bi128(ix.fltEnv, 24.0f); p.filterKey = bi128(ix.fltKey, 0.0f);
    p.filterVelSens = u255(ix.fltVel, 0.0f);
    p.fltAtkMs = curves::fltAttackMs(u255(ix.fltAtk, 4.0f));
    p.fltDecMs = curves::fltDecayT20Ms(u255(ix.fltDec, 90.0f));
    p.fltSus01 = curves::fltSustainNorm(u255(ix.fltSus, 140.0f));
    p.fltRelMs = curves::fltReleaseT20Ms(u255(ix.fltRel, 75.0f));
    // [M] A/B v2.5: with a positive filter-env held open at sustain, the linear sub-resonance law over-attenuated
    // the ladder body (P01 V1_Dry was 3.3 dB low with matching spectrum). Attenuate resonance by the sustained
    // cutoff offset (fltSus * filterEnv * 8.2 oct), cubic so small offsets are untouched. Self-oscillation branch unchanged.
    {
        const float susOct = p.fltSus01 * std::max(p.filterEnv, 0.0f) * 8.2f;
        if (p.res01 < 0.86f && susOct > 0.0f) p.res01 *= 1.0f / (1.0f + 1.75f * susOct * susOct * susOct);
    }

    p.ampLevel = u255(ix.ampLvl, 210.0f); p.ampTone = bi128(ix.ampTone, 0.0f);
    p.ampVelSens = u255(ix.ampVel, 0.0f);
    p.ampAtkMs = curves::ampAttackMs(u255(ix.ampAtk, 4.0f));
    p.ampDecMs = curves::ampDecayT20Ms(u255(ix.ampDec, 90.0f));
    p.ampSus01 = curves::ampSustainLinear(u255(ix.ampSus, 180.0f));
    p.ampRelMs = curves::ampReleaseT20Ms(u255(ix.ampRel, 70.0f));

    p.fxType = std::clamp(static_cast<int>(std::lround(g(ix.fxType, 0.0f))), 0, 5);
    p.fxTone = std::clamp((g(ix.fxTone, 128.0f) - 128.0f) * (1.0f / 128.0f), -1.0f, 1.0f);
    p.fxDepth = u255(ix.fxDepth, 0.0f);
    p.delayType = std::clamp(static_cast<int>(std::lround(g(ix.dlyType, 0.0f))), 0, 5);
    p.delayTimeSec = curves::delayTimeSec(u255(ix.dlyTime, 96.0f));
    p.delayLevel = u255(ix.dlyLvl, 0.0f);
    p.dlyHiCutHz = std::clamp(g(ix.dlyHiCut, 1800.0f), 630.0f, 12500.0f);
    p.reverbType = std::clamp(static_cast<int>(std::lround(g(ix.revType, 4.0f))), 0, 5);
    p.reverbTime = u255(ix.revTime, 180.0f);
    p.reverbLevel = u255(ix.revLvl, 0.0f);
    p.reverbPreDelayMs = std::clamp(g(ix.revPreDly, 20.0f), 0.0f, 100.0f);

    p.monoMode = std::clamp(static_cast<int>(std::lround(g(ix.mono, 0.0f))), 0, 2);
    p.legato = g(ix.legato, 0.0f) >= 0.5f;
    p.portamentoMs = curves::portamentoMs(u255(ix.porta, 0.0f));
    p.bendRangeSt = std::clamp(g(ix.bendRange, 2.0f), 1.0f, 24.0f);
    p.bendGain = std::clamp(static_cast<int>(std::lround(g(ix.bendGain, 0.0f))), 0, 3);
    p.bendSensPitch = u255(ix.bendSensPit, 255.0f); p.bendSensFilter = u255(ix.bendSensFlt, 0.0f);
    p.modSensPitch = u255(ix.modSensPit, 0.0f); p.modSensFilter = u255(ix.modSensFlt, 0.0f);
    p.octaveShiftSt = std::clamp(static_cast<int>(std::lround(g(ix.octShift, 0.0f))), -3, 3) * 12;
    p.transposeSt = std::clamp(static_cast<int>(std::lround(g(ix.transpose, 0.0f))), -5, 6);
    p.masterTuneHz = std::clamp(g(ix.masterTune, 440.0f), 430.0f, 450.0f);
    p.velocityOff = g(ix.velOff, 0.0f) >= 0.5f;
    p.pan01 = std::clamp(g(ix.pan, 5.0f) * 0.1f, 0.0f, 1.0f);
    p.condition01 = std::clamp((g(ix.cond, 0.0f) + 128.0f) * (1.0f / 255.0f), 0.0f, 1.0f) * 0.5f;
    p.partLevelDb = std::clamp(g(ix.partLvl, 0.0f), -53.0f, 10.0f);
    p.partOctaveSt = std::clamp(static_cast<int>(std::lround(g(ix.partOct, 0.0f))), -3, 3) * 12;
    p.partTransposeSt = std::clamp(static_cast<int>(std::lround(g(ix.partTrans, 0.0f))), -12, 12);
    p.partFineCents = std::clamp(g(ix.partFine, 0.0f), -100.0f, 100.0f);
    p.outputGainDb = std::clamp(g(ix.outGain, 0.0f), -12.0f, 12.0f);
    p.boostMode = g(ix.boost, 0.0f) >= 0.5f;
    p.vocCarrier = g(ix.vocCarrier, 0.0f) >= 0.5f;
    p.vocFormant01 = u255(ix.vocFormant, 0.0f);
    p.vocConsonantBi = std::clamp(g(ix.vocConsonant, 0.0f) * (1.0f / 40.0f), -1.0f, 1.0f);
    p.vocBalanceBi = bi128(ix.vocBalance, 0.0f);
    return p;
}
} // namespace abd::abdrsys8::plugin
