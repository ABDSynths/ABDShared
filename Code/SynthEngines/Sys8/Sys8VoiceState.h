#pragma once
#include "Sys8Curves.h"
#include "Sys8MorphTables.h"
#include "Sys8Patch.h"

#include <DspCore/DspMath.h>
#include <DspCore/DspSafety.h>
#include <DspCore/DspSys1mAcbFilter.h>
#include <SynthEngines/Sys1m/Sys1mOscillator.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace abd::abdrsys8::plugin
{
struct Sys8Voice
{
    bool active { false }, sustained { false };
    int note { 60 }, pStage { 0 }, fStage { 0 }, aStage { 0 };
    std::uint64_t age { 0 };
    float vel { 0.8f }, glideNote { 60.0f };
    float osc3Phase { 0.0f }, lfoPhase { 0.0f }, lfoFade { 1.0f }, pinkState { 0.0f };
    float osc1MorphPhase { 0.0f }, osc2MorphPhase { 0.0f };
    float pEnv { 0.0f }, fEnv { 0.0f }, aEnv { 0.0f };
    float svfIc1 { 0.0f }, svfIc2 { 0.0f }, svf2Ic1 { 0.0f }, svf2Ic2 { 0.0f };
    std::uint32_t rng { 0x13579BDFu };
    float heldSh { 0.0f }, unisonDetuneCents { 0.0f }, panOffset { 0.0f };
    abd::sys1m::dsp::Sys1mOscillator osc1 {};
    abd::sys1m::dsp::Sys1mOscillator osc2 {};
    abd::dsp::Sys1mAcbFilter filter {};

    void prepare(double sr) noexcept { osc1.prepare(sr); osc2.prepare(sr); filter.prepare(sr, 256); reset(); }

    void reset() noexcept
    {
        active = false; sustained = false;
        pEnv = fEnv = aEnv = 0.0f; pStage = fStage = aStage = 0;
        osc3Phase = lfoPhase = pinkState = heldSh = osc1MorphPhase = osc2MorphPhase = 0.0f;
        svfIc1 = svfIc2 = svf2Ic1 = svf2Ic2 = 0.0f;
        lfoFade = 1.0f;
        osc1.reset(); osc2.reset(); filter.reset();
    }
};

namespace detail
{
// [M] §6.1: Exponential RC decay matching measured t(-40 dB) ~= 2 * t(-20 dB).
[[nodiscard]] inline float stepAd(float& env, int& stage, float atkMs, float decT20Ms, float sr) noexcept
{
    if (stage == 1) { env += 1.0f / std::max(1.0f, 1.25f * atkMs * 0.001f * sr); if (env >= 1.0f) { env = 1.0f; stage = 2; } }
    else if (stage == 2) { env *= std::exp(-2.302585f / std::max(1.0f, decT20Ms * 0.001f * sr)); }
    return env;
}

[[nodiscard]] inline float stepAdsr(float& env, int& stage, float atkMs, float decT20Ms, float sus01, float relT20Ms, float sr) noexcept
{
    if (stage == 1)
    {
        const float mul = (atkMs > 60.0f) ? 1.25f : ((atkMs > 3.0f) ? 1.20f : 1.0f);
        env += 1.0f / std::max(1.0f, mul * atkMs * 0.001f * sr);
        if (env >= 1.0f) { env = 1.0f; stage = 2; }
        const float pwr = (atkMs > 60.0f) ? 1.50f : 1.35f;
        return (atkMs > 3.0f) ? std::pow(std::clamp(env, 0.0f, 1.0f), pwr) : env;
    }
    else if (stage == 2) { env = sus01 + (env - sus01) * std::exp(-2.302585f / std::max(1.0f, decT20Ms * 0.001f * sr)); }
    else if (stage == 3) { env *= std::exp(-2.302585f / std::max(1.0f, relT20Ms * 0.001f * sr)); }
    return env;
}

// [M] §6.4: LFO up to ~124 Hz (Var 1..3; Var 2/3 curves provisional pending isolated hardware capture).
[[nodiscard]] inline float stepLfo(Sys8Voice& v, const Sys8Patch& p, float sr) noexcept
{
    v.lfoPhase += std::clamp(p.lfoRateHz, 0.05f, 150.0f) / sr;
    if (v.lfoPhase >= 1.0f)
    {
        v.lfoPhase -= 1.0f;
        v.rng ^= v.rng << 13; v.rng ^= v.rng >> 17; v.rng ^= v.rng << 5;
        v.heldSh = static_cast<float>(static_cast<std::int32_t>(v.rng)) * (1.0f / 2147483648.0f);
        if (p.lfoTrigEnv && v.aStage != 3) { v.pEnv = 1.0f; v.pStage = 1; v.fStage = 1; v.aStage = 1; }
    }
    if (p.lfoFadeMs > 2.0f && v.lfoFade < 1.0f) v.lfoFade = std::min(1.0f, v.lfoFade + 1.0f / (p.lfoFadeMs * 0.001f * sr));
    float raw = 0.0f;
    switch (p.lfoWave)
    {
    case 1: raw = (v.lfoPhase < 0.5f) ? (4.0f * v.lfoPhase - 1.0f) : (3.0f - 4.0f * v.lfoPhase); break;
    case 2: raw = 1.0f - 2.0f * v.lfoPhase; break;
    case 3: raw = (v.lfoPhase < 0.5f) ? 1.0f : -1.0f; break;
    case 4: raw = v.heldSh; break;
    case 5: raw = abd::dsp::sin(6.2831853f * v.lfoPhase + 1.7f * v.heldSh); break;
    default: raw = abd::dsp::sin(6.2831853f * v.lfoPhase); break;
    }
    if (p.lfoVar == 2) raw = 0.65f * raw + 0.35f * abd::dsp::sin(12.5663706f * v.lfoPhase);
    else if (p.lfoVar == 3) raw = abd::dsp::tanh(raw * 2.2f) * (0.6f + 0.4f * abd::dsp::sin(18.8495559f * v.lfoPhase));
    return raw * v.lfoFade;
}

// [M] §4.3: 0..2 = SIN (-2, -1, 0 oct), 3..5 = TRI (0, -1, -2 oct).
[[nodiscard]] inline float stepOsc3(Sys8Voice& v, float baseFreq3, const Sys8Patch& p, float sr) noexcept
{
    const float freq = baseFreq3 * curves::kOsc3SubMult[static_cast<std::size_t>(p.osc3Wave % 6)];
    v.osc3Phase += std::clamp(freq, 8.0f, 0.45f * sr) / sr;
    if (v.osc3Phase >= 1.0f) v.osc3Phase -= 1.0f;
    const float tri = (v.osc3Phase < 0.5f) ? (1.0f - 4.0f * v.osc3Phase) : (-3.0f + 4.0f * v.osc3Phase);
    const float sinW = abd::dsp::sin(6.2831853f * v.osc3Phase);
    return abd::dsp::tanh((p.osc3Wave < 3 ? sinW : tri) * (1.0f + 2.0f * p.osc3Color));
}

[[nodiscard]] inline float stepNoise(Sys8Voice& v, const Sys8Patch& p) noexcept
{
    v.rng ^= v.rng << 13; v.rng ^= v.rng >> 17; v.rng ^= v.rng << 5;
    const float w = static_cast<float>(static_cast<std::int32_t>(v.rng)) * (1.0f / 2147483648.0f);
    v.pinkState = abd::dsp::flushDenorm(v.pinkState * 0.96f + w * 0.18f);
    return p.noiseWhite ? w : v.pinkState;
}

// [M] §4.2.1/§4.2.2/§4.2.3 (f6/f6b/f6c): measured SYSTEM-8 OSC Variation morph laws.
// Law A = CC 8..23 (idx 1), Law B = CC 24..39 (idx 2), Law C = CC 40..127 (idx 3..8).
// Base columns (Sys8MorphTables.h) = SYSTEM-8 law; altIdx/altGain = Calibration v2.3 overlay
// for Law C high Color only.
[[nodiscard]] inline float applyOscMorph(float freqHz, float color01, int wave, int oscVar, float& morphPhase,
                                         float sr) noexcept
{
    const float freq = std::clamp(freqHz, 8.0f, 0.45f * sr);
    const float inc = freq / sr;
    morphPhase += inc;
    if (morphPhase >= 1.0f) morphPhase -= 1.0f;
    const float p = std::clamp(morphPhase, 0.0f, 1.0f);
    const int law = std::clamp(oscVar, 2, 4) - 2; // 0=A (var 2), 1=B (var 3), 2=C (var 4)
    const int w = std::clamp(wave, 0, 5);
    const float cCC = std::clamp(color01, 0.0f, 1.0f) * 127.0f;
    int k = 0;
    while (k < 7 && cCC > curves::kSys8MorphColorCC[static_cast<std::size_t>(k + 1)]) ++k;
    const float c0 = curves::kSys8MorphColorCC[static_cast<std::size_t>(k)];
    const float c1 = curves::kSys8MorphColorCC[static_cast<std::size_t>(k + 1)];
    const float t = (c1 > c0) ? std::clamp((cCC - c0) / (c1 - c0), 0.0f, 1.0f) : 0.0f;
    const auto& A = curves::kSys8MorphTable[law][w][k];
    const auto& B = curves::kSys8MorphTable[law][w][k + 1];
    const float fmI = A.fmI + t * (B.fmI - A.fmI);
    const float gain = A.gain + t * (B.gain - A.gain);
    const float reA = A.h2Amp * std::cos(A.h2Phase), imA = A.h2Amp * std::sin(A.h2Phase);
    const float reB = B.h2Amp * std::cos(B.h2Phase), imB = B.h2Amp * std::sin(B.h2Phase);
    const float re = reA + t * (reB - reA), im = imA + t * (imB - imA);
    const float h2amp = std::sqrt(re * re + im * im);
    const float h2phase = std::atan2(im, re);
    const float altIdx = A.altIdx + t * (B.altIdx - A.altIdx);
    const float altGain = A.altGain + t * (B.altGain - A.altGain);
    const float theta = 6.2831853f * p;
    const bool calOverlay = (w <= 1) ? cCC > curves::kSys8CalibLawCMinW01
                                     : cCC > curves::kSys8CalibLawCMinW2;
    if (law == 2 && altGain > 0.0f && calOverlay)
    {
        const float c = cCC / 127.0f;
        const float fund = abd::dsp::sin(theta);
        const float fm = abd::dsp::sin(theta + c * altIdx * abd::dsp::sin(2.0f * theta));
        return (fund * (1.0f - c) + fm * c) * altGain;
    }
    const float bMax = 0.40f * sr / freq - 1.0f;
    const float iEff = std::min(fmI, std::max(0.0f, bMax));
    float out = abd::dsp::sin(theta + iEff * abd::dsp::sin(theta));
    if (h2amp > 0.0f) out += h2amp * abd::dsp::cos(2.0f * theta + h2phase);
    return out * gain;
}

// 2-pole TPT SVF: mode 0=LP, 1=BP, 2=HP
[[nodiscard]] inline float stepSvf2Pole(float x, float fc, float q, float& ic1, float& ic2, float sr, int mode) noexcept
{
    const float g = std::tan(3.14159265f * std::clamp(fc, 18.0f, 0.44f * sr) / sr);
    const float k = 1.0f / std::max(0.5f, q);
    const float a1 = 1.0f / (1.0f + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;
    const float v3 = x - ic2;
    const float v1 = a1 * ic1 + a2 * v3;
    const float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = abd::dsp::flushDenorm(2.0f * v1 - ic1);
    ic2 = abd::dsp::flushDenorm(2.0f * v2 - ic2);
    if (mode == 1) return v1;
    if (mode == 2) return x - k * v1 - v2;
    return v2;
}

// [M] §5.1-§5.4 (tables_2.md): Filter Variations 1..8 + HPF/LPF types + ladder passband drop & self-osc ceiling.
[[nodiscard]] inline float processFilterVar(Sys8Voice& v, float mix, float cutHz, float sr, const Sys8Patch& p) noexcept
{
    const float resGain = curves::filterResPassbandGain(p.res01);
    v.filter.setTopology(p.hpfHz, (p.filterType % 3) != 0);
    if (p.filterType >= 3) // HPF 12/18/24 dB
    {
        const float q = 0.707f + p.res01 * 4.5f;
        const float hp1 = stepSvf2Pole(mix, cutHz, q, v.svfIc1, v.svfIc2, sr, 2);
        const float hp2 = (p.filterType >= 4) ? stepSvf2Pole(hp1, cutHz, 0.707f, v.svf2Ic1, v.svf2Ic2, sr, 2) : hp1;
        return (p.filterType == 4) ? 0.5f * (hp1 + hp2) : hp2;
    }
    const float ladder = v.filter.processSample(mix * resGain, cutHz, p.res01);
    const float capped = (p.res01 > 0.90f) ? (0.58f * abd::dsp::tanh(ladder * (1.0f / 0.58f))) : ladder;
    if (p.filterVar == 1) return capped;
    if (p.filterVar == 2) // SBF: upper side-band HPF + resonant peak with low-mid body ([M] P06)
    {
        const float sbHp1 = stepSvf2Pole(mix, std::clamp(cutHz * 2.6f, 2200.0f, 8500.0f), 1.3f + p.res01 * 2.0f, v.svfIc1, v.svfIc2, sr, 2);
        const float sbPk = stepSvf2Pole(sbHp1, std::clamp(cutHz * 4.4f, 5200.0f, 12500.0f), 1.8f, v.svf2Ic1, v.svf2Ic2, sr, 1);
        return 0.16f * capped + 0.28f * sbHp1 + 0.20f * sbPk;
    }
    if (p.filterVar == 3) return capped * 1.30f; // SYSTEM-1 ladder body with slight lift
    if (p.filterVar == 4) // JUPITER-8 brighter 12 dB blend ([M] P05/P07 V3)
    {
        const float lp12 = stepSvf2Pole(mix, std::clamp(cutHz * 2.6f, 40.0f, 0.42f * sr), 0.9f + p.res01 * 1.8f, v.svfIc1, v.svfIc2, sr, 0);
        return (0.42f * capped + 0.58f * lp12) * 0.95f;
    }
    if (p.filterVar == 5) // JUNO-106 warm resonant LPF ([M] §5.4 / P07)
    {
        static constexpr std::array<float, 3> kMaxHz { 1500.0f, 750.0f, 380.0f };
        const float cutNorm = std::clamp(std::log2(std::max(cutHz, 28.0f) / 28.0f) / 9.6f, 0.0f, 1.0f);
        const float fWarm = 125.0f + cutNorm * (kMaxHz[static_cast<std::size_t>(p.filterType % 3)] - 125.0f);
        const float lp = stepSvf2Pole(mix, fWarm * 1.45f, 1.0f + p.res01 * 2.2f, v.svfIc1, v.svfIc2, sr, 0);
        const float pk = stepSvf2Pole(lp, fWarm, 2.0f, v.svf2Ic1, v.svf2Ic2, sr, 1);
        return (lp * 1.22f + pk * 0.30f) * 1.12f;
    }
    if (p.filterVar == 6) // FORMANT2 formant + low body + upper air ([M] P04/P06 V3)
    {
        static constexpr std::array<float, 3> kForm6 { 2100.0f, 1050.0f, 780.0f };
        static constexpr std::array<float, 3> kGain6 { 2.62f, 1.00f, 1.00f };
        const std::size_t ft = static_cast<std::size_t>(p.filterType % 3);
        const float f6 = (ft == 0)
            ? kForm6[0] * std::clamp(0.55f + cutHz * 0.00025f, 0.45f, 2.1f)
            : kForm6[ft] * (std::clamp(cutHz, 300.0f, 1500.0f) / 900.0f);
        const float bp = stepSvf2Pole(mix, std::clamp(f6, 180.0f, 9500.0f), 2.0f + p.res01 * 1.8f, v.svfIc1, v.svfIc2, sr, 1);
        const float air = stepSvf2Pole(mix, std::clamp(f6 * 1.8f, 1200.0f, 12000.0f), 1.1f, v.svf2Ic1, v.svf2Ic2, sr, 2);
        return ((ft == 0) ? (0.45f * bp + 0.32f * air + 0.22f * capped)
                          : (0.90f * bp + 0.12f * air + 0.35f * capped)) * kGain6[ft];
    }
    // Var 7, 8: narrow dark vocal LPF
    const float dark = stepSvf2Pole(mix, std::min(cutHz, 480.0f), 1.4f + p.res01 * 2.0f, v.svfIc1, v.svfIc2, sr, 0);
    return 0.55f * capped + 0.70f * dark;
}
} // namespace detail
} // namespace abd::abdrsys8::plugin
