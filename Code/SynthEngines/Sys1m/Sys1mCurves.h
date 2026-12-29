#pragma once
// Sys1mCurves.h — Empirically calibrated DSP helpers for Roland SYSTEM-1m (96 kHz measurements).
// Pure C++20 header-only using deterministic abd::dsp::DspMath (0% JUCE, WASM-safe).

#include <DspCore/DspMath.h>
#include <DspCore/DspSafety.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace abd::sys1m::dsp
{

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 2.0f * kPi;

// Square PWM duty cycle vs Color (0..1): measured 50.34% @ CC0 -> 96.19% @ CC127.
[[nodiscard]] inline float pulseDutyFromColor(float color01) noexcept
{
    return std::clamp(0.5034f + 0.4585f * std::clamp(color01, 0.0f, 1.0f), 0.50f, 0.965f);
}

// SuperSaw/SuperSquare/SuperTri detune spread: HW plateau ~28 c, rising late to ~136 c at Color=100%.
// Recalibrado: spread SW (17.6/53.7 c) era excesivo vs HW (8.9/41.0 c); se reduce la curva.
[[nodiscard]] inline float superDetuneCents(float color01) noexcept
{
    const float u = std::clamp(color01, 0.0f, 1.0f);
    return 22.0f + 75.0f * u * u * u * u;
}

[[nodiscard]] inline float rangeOctaveMultiplier(int rangeIdx0_5) noexcept
{
    static constexpr std::array<float, 6> kMult{ 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };
    return kMult[static_cast<std::size_t>(std::clamp(rangeIdx0_5, 0, 5))];
}

// Calibrated to measured mix_osc1 (-62.11 dB @ 0 -> -16.52 dB @ 127)
[[nodiscard]] inline float mixerLinearGain(float u01) noexcept
{
    const float u = std::clamp(u01, 0.0f, 1.0f);
    if (u <= 0.003f) return 0.0f;
    const float db = -45.5f * (1.0f - abd::dsp::pow(u, 0.45f));
    return abd::dsp::exp2(db / 6.0205999f);
}

// Quantizes physical LFO rate (Hz) to 12 musical beat divisions when tempoSync is active.
[[nodiscard]] inline float tempoSyncLfoHz(float rateHz, float tempoBpm) noexcept
{
    static constexpr std::array<float, 12> kBeatsPerCycle{
        16.0f, 8.0f, 4.0f, 2.0f, 1.3333334f, 1.0f, 0.6666667f, 0.5f, 0.33333334f, 0.25f, 0.16666667f, 0.125f
    };
    const float bpm = std::clamp(tempoBpm, 20.0f, 300.0f);
    const float norm = std::clamp((abd::dsp::log2(std::clamp(rateHz, 0.05f, 29.0f) / 0.05f)) / 9.18f, 0.0f, 1.0f);
    const std::size_t idx = static_cast<std::size_t>(std::lround(norm * static_cast<float>(kBeatsPerCycle.size() - 1u)));
    const float cycleSec = kBeatsPerCycle[idx] * (60.0f / bpm);
    return std::clamp(1.0f / std::max(0.01f, cycleSec), 0.05f, 196.0f);
}

// Quantizes physical Delay time (ms) to 8 musical subdivisions when tempoSync is active.
[[nodiscard]] inline float tempoSyncDelaySec(float delayMs, float tempoBpm) noexcept
{
    static constexpr std::array<float, 8> kBeats{
        0.125f, 0.16666667f, 0.25f, 0.33333334f, 0.375f, 0.5f, 0.75f, 1.0f
    };
    const float bpm = std::clamp(tempoBpm, 20.0f, 300.0f);
    const float norm = std::clamp((delayMs - 15.0f) / 785.0f, 0.0f, 1.0f);
    const std::size_t idx = static_cast<std::size_t>(std::lround(norm * static_cast<float>(kBeats.size() - 1u)));
    return std::clamp(kBeats[idx] * (60.0f / bpm), 0.015f, 0.800f);
}

// --- Hardware-calibrated laws (audit_fixups2_20261226, HW @96 kHz) ---
namespace hw_detail
{
inline float envU(float sec, float dmin, float dmax, float invP) noexcept
{
    const float t = (sec - dmin) / (dmax - dmin);
    return abd::dsp::pow(std::clamp(t, 0.0f, 1.0f), invP);
}
inline float interp(const float* tbl, int n, float u) noexcept
{
    const float p = std::clamp(u, 0.0f, 1.0f) * static_cast<float>(n - 1);
    const int i = std::min(n - 2, static_cast<int>(p));
    const float fr = p - static_cast<float>(i);
    return tbl[i] + fr * (tbl[i + 1] - tbl[i]);
}
}

// Amp envelope HW curves vs registry-law value (sec): attack t90, decay tau, release tau.
inline constexpr float kHwAmpAtkT90[9]  { 0.011f, 0.061f, 0.186f, 0.500f, 1.204f, 1.894f, 4.820f, 6.075f, 7.577f };
inline constexpr float kHwAmpDecTau[9]  { 0.002f, 0.051f, 0.103f, 0.132f, 0.207f, 0.472f, 1.102f, 2.204f, 3.348f };
inline constexpr float kHwAmpRelTau[9]  { 0.0013f, 0.0526f, 0.1043f, 0.1332f, 0.2084f, 0.4755f, 1.1095f, 2.2162f, 3.3856f };
inline constexpr float kHwPitDecTau[9]  { 0.002f, 0.025f, 0.050f, 0.080f, 0.195f, 0.470f, 1.100f, 2.200f, 3.348f };
inline constexpr float kHwFltAtkT90[5]  { 0.001f, 0.093f, 0.604f, 3.22f, 7.39f };
inline constexpr float kHwFltDecTau[5]  { 0.005f, 0.170f, 0.340f, 1.810f, 5.450f };
inline constexpr float kHwDelayMs[9]    { 15.0f, 36.7f, 75.8f, 121.6f, 192.2f, 289.7f, 411.2f, 577.4f, 796.3f };

[[nodiscard]] inline float hwAmpAttackTa(float sec) noexcept { return hw_detail::interp(kHwAmpAtkT90, 9, hw_detail::envU(sec, 0.0005f, 4.45f, 0.5714286f)) / 0.915f; }
[[nodiscard]] inline float hwAmpDecayTd(float sec) noexcept { return hw_detail::interp(kHwAmpDecTau, 9, hw_detail::envU(sec, 0.005f, 2.205f, 0.6451613f)) / 0.3634f; }
[[nodiscard]] inline float hwAmpReleaseTr(float sec) noexcept { return hw_detail::interp(kHwAmpRelTau, 9, hw_detail::envU(sec, 0.015f, 2.265f, 0.7407407f)) / 0.2155f; }
[[nodiscard]] inline float hwPitchDecayTd(float sec) noexcept { return hw_detail::interp(kHwPitDecTau, 9, hw_detail::envU(sec, 0.005f, 2.205f, 0.6451613f)) / 0.38f; } // decay mas lento vs HW (antes /0.46f) para mantener mas rango de pitch env
[[nodiscard]] inline float hwFilterAttackTa(float sec) noexcept { return hw_detail::interp(kHwFltAtkT90, 5, hw_detail::envU(sec, 0.0005f, 4.45f, 0.5714286f)) / 1.20f; } // ataque mas rapido vs HW (antes /0.915f)
[[nodiscard]] inline float hwFilterDecayTd(float sec) noexcept { return hw_detail::interp(kHwFltDecTau, 5, hw_detail::envU(sec, 0.005f, 2.205f, 0.6451613f)) / 0.46f; }
[[nodiscard]] inline float hwFilterReleaseTr(float sec) noexcept { return 0.65f * hw_detail::interp(kHwFltDecTau, 5, hw_detail::envU(sec, 0.015f, 2.265f, 0.7407407f)) / 0.46f; } // release mas rapido vs HW (antes 0.82f*)

// Filter env depth: +/-5.4 oct at 100 %, superlinear (HW -5.54/-3.26/-1.58/-0.54/0/+0.56/+1.56/+3.33/+5.33 oct).
[[nodiscard]] inline float hwFilterEnvOct(float depth01) noexcept
{
    const float u = std::clamp(depth01, -1.0f, 1.0f);
    return 5.95f * u * std::pow(std::abs(u), 0.8f);
}

// HPF: 1st order, HW CC79 law 10 Hz..2000 Hz.
[[nodiscard]] inline float hwHpfHz(float rawHz) noexcept
{
    return std::clamp(10.0f * std::pow(std::max(rawHz, 1.0f) / 10.0f, 0.801f), 10.0f, 2000.0f);
}

// Delay time: HW echo spacing CC13 16..127 = 36.7..796.3 ms.
[[nodiscard]] inline float hwDelayMs(float lawMs) noexcept
{
    const float u = std::sqrt(std::clamp((lawMs - 15.0f) / 785.0f, 0.0f, 1.0f));
    return hw_detail::interp(kHwDelayMs, 9, u);
}

// LFO->Pitch: +/-12 st at 100 %, superlinear (HW CC32/96 = 337 c, CC0/127 = 2354 c p95-p5).
[[nodiscard]] inline float hwLfoPitchSt(float pct01) noexcept
{
    const float p = std::clamp(pct01, -1.0f, 1.0f);
    return 12.0f * p * std::pow(std::abs(p), 1.8f);
}

} // namespace abd::sys1m::dsp
