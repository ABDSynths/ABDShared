#pragma once
/**
 * @file Matrix6kCurves.h
 * @brief Clean-room analytical response curves for Curtis CEM3396 & Oberheim Matrix-6/1000.
 *
 * Uses deterministic ABDShared::DspCore math (no system libm divergence, no copied ROM tables).
 */

#include <algorithm>
#include <cmath>

#include "DspCore/DspMath.h"

namespace abd::matrix6k::dsp
{

inline constexpr float kDcoMasterClockHz = 4000000.0f;
inline constexpr float kRtCtLowSec = 7.34e-4f;
inline constexpr float kRtCtHighSec = kRtCtLowSec / 13.8f;
inline constexpr float kHighRangeMidiNote = 60.5f;

[[nodiscard]] inline float midiNoteToDcoPeriodSec(float semitonesFromC0) noexcept
{
    const float clamped = std::clamp(semitonesFromC0, 0.0f, 128.0f);
    const float hz = 440.0f * abd::dsp::exp2((clamped - 57.0f) / 12.0f);
    return 1.0f / std::max(hz, 8.0f);
}

[[nodiscard]] inline float dcoDetuneSemitones(int detuneSteps) noexcept
{
    const int d = std::clamp(detuneSteps, -31, 31);
    const float sign = (d < 0) ? -1.0f : 1.0f;
    const float norm = static_cast<float>(std::abs(d)) / 31.0f;
    // Non-linear fine detune curve: gentle near center, wider at extremes (~0.52 semitones max)
    return sign * (0.14f * norm + 0.38f * norm * norm);
}

[[nodiscard]] inline float vcfParamToCutoffHz(float vcfCode0To127) noexcept
{
    const float clamped = std::clamp(vcfCode0To127, 0.0f, 160.0f);
    // 0..127 maps exponentially from ~16 Hz to ~20 kHz (12.5 Hz * 2^(x / 12.0))
    return std::clamp(12.5f * abd::dsp::exp2(clamped / 12.0f), 8.0f, 22000.0f);
}

[[nodiscard]] inline float vcfResonanceToK(float res0To63) noexcept
{
    const float norm = std::clamp(res0To63 / 63.0f, 0.0f, 1.0f);
    return norm * norm * 0.45f + norm * 4.40f;
}

[[nodiscard]] inline float lfoSpeedToHz(float speed0To63) noexcept
{
    const float norm = std::clamp(speed0To63 / 63.0f, 0.0f, 1.0f);
    return 0.08f * abd::dsp::exp2(norm * 8.3f);
}

[[nodiscard]] inline float envTimeToSeconds(float time0To63, float minSec, float maxSec) noexcept
{
    const float norm = std::clamp(time0To63 / 63.0f, 0.0f, 1.0f);
    const float ratio = maxSec / std::max(minSec, 1.0e-5f);
    return minSec * abd::dsp::pow(ratio, norm);
}

[[nodiscard]] inline float rampRateToPerSec(float rate0To63) noexcept
{
    const float timeSec = envTimeToSeconds(63.0f - std::clamp(rate0To63, 0.0f, 63.0f), 0.008f, 10.0f);
    return 1.0f / std::max(timeSec, 0.002f);
}

[[nodiscard]] inline float portamentoTimeSec(float rate0To63) noexcept
{
    const float r = std::clamp(rate0To63, 0.0f, 63.0f);
    if (r <= 0.5f)
        return 0.0f;
    return envTimeToSeconds(r, 0.004f, 6.5f);
}

[[nodiscard]] inline float cemDifferentialBalanceA(float mix0To1) noexcept
{
    const float vBal = (std::clamp(mix0To1, 0.0f, 1.0f) - 0.5f) * 4.0f;
    const float denom = 1.0f + abd::dsp::exp2(6.6364f * vBal);
    return 1.0f / denom;
}

[[nodiscard]] inline float cemLogVcaGain(float gain0To1) noexcept
{
    const float v = std::clamp(gain0To1, 0.0f, 1.0f) * 5.0f;
    if (v <= 0.3f)
        return 0.0f;
    if (v < 3.3f)
    {
        const float db = -90.0f + (v - 0.3f) * 25.0f;
        return abd::dsp::exp2(db * 0.1660964f);
    }
    return 0.178f + (std::min(v, 5.0f) - 3.3f) * (0.822f / 1.7f);
}

[[nodiscard]] inline float cemLinVcaGain(float gain0To1) noexcept
{
    const float v = std::clamp(gain0To1, 0.0f, 1.0f) * 5.0f;
    return std::clamp((v - 0.1f) / 4.4f, 0.0f, 1.1f);
}

} // namespace abd::matrix6k::dsp
