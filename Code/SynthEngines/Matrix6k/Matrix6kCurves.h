#pragma once
/**
 * @file Matrix6kCurves.h
 * @brief Clean-room analytical response curves for Curtis CEM3396 & Oberheim Matrix-6/1000.
 *
 * Uses deterministic ABDShared::DspCore math (no system libm divergence, no copied ROM tables).
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "DspCore/DspMath.h"

namespace abd::matrix6k::dsp
{

inline constexpr float kDcoMasterClockHz = 4000000.0f;
inline constexpr float kRtCtLowSec = 7.34e-4f;
inline constexpr float kRtCtHighSec = kRtCtLowSec / 13.8f;
inline constexpr float kHighRangePitchIndex = 60.5f;

template <std::size_t N>
[[nodiscard]] inline float piecewiseLerp(float x, const std::array<std::pair<float, float>, N>& pts) noexcept
{
    if (x <= pts[0].first) return pts[0].second;
    for (std::size_t i = 1; i < N; ++i)
    {
        if (x <= pts[i].first)
        {
            const float span = std::max(1.0e-6f, pts[i].first - pts[i - 1].first);
            const float t = (x - pts[i - 1].first) / span;
            return pts[i - 1].second + (pts[i].second - pts[i - 1].second) * t;
        }
    }
    return pts[N - 1].second;
}

[[nodiscard]] inline float midiNoteToDcoPeriodSec(float pitchIndex) noexcept
{
    // A4 (MIDI 69) with keyIndex = 69 - 12 = 57 and dcoFreq = 0 (offset -12) => pitchIndex = 45.0 -> 440.0 Hz
    const float clamped = std::clamp(pitchIndex, -12.0f, 128.0f);
    const float hz = std::clamp(440.0f * abd::dsp::exp2((clamped - 45.0f) / 12.0f), 16.0f, 20000.0f);
    return 1.0f / hz;
}

[[nodiscard]] inline float dcoDetuneSemitones(int detuneSteps) noexcept
{
    static constexpr std::array<std::pair<float, float>, 5> kDetunePts { {
        { 0.0f, 0.0f }, { 8.0f, 0.03125f }, { 13.0f, 0.0781f }, { 29.0f, 0.3906f }, { 31.0f, 0.4961f }
    } };
    const int d = std::clamp(detuneSteps, -31, 31);
    const float sign = (d < 0) ? -1.0f : 1.0f;
    return sign * piecewiseLerp(static_cast<float>(std::abs(d)), kDetunePts);
}

[[nodiscard]] inline float modAmountPitchSemis(int amt) noexcept
{
    static constexpr std::array<std::pair<float, float>, 10> kPts { {
        { 0.0f, 0.0f }, { 6.0f, 0.0234f }, { 12.0f, 0.0703f }, { 24.0f, 0.2344f }, { 36.0f, 0.5625f },
        { 42.0f, 1.00f }, { 48.0f, 2.375f }, { 54.0f, 4.50f }, { 58.0f, 8.125f }, { 63.0f, 16.25f }
    } };
    const int a = std::clamp(amt, -63, 63);
    return ((a < 0) ? -1.0f : 1.0f) * piecewiseLerp(static_cast<float>(std::abs(a)), kPts);
}

[[nodiscard]] inline float modAmountShapeNorm(int amt) noexcept
{
    static constexpr std::array<std::pair<float, float>, 8> kPts { {
        { 0.0f, 0.0f }, { 12.0f, 0.0088f }, { 24.0f, 0.0311f }, { 40.0f, 0.0977f },
        { 48.0f, 0.2852f }, { 54.0f, 0.5625f }, { 58.0f, 1.00f }, { 63.0f, 2.00f }
    } };
    const int a = std::clamp(amt, -63, 63);
    return ((a < 0) ? -1.0f : 1.0f) * piecewiseLerp(static_cast<float>(std::abs(a)), kPts);
}

[[nodiscard]] inline float modAmountOtherNorm(int amt) noexcept
{
    static constexpr std::array<std::pair<float, float>, 9> kPts { {
        { 0.0f, 0.0f }, { 6.0f, 0.0015f }, { 16.0f, 0.0073f }, { 32.0f, 0.0244f }, { 40.0f, 0.0713f },
        { 45.0f, 0.1250f }, { 50.0f, 0.2500f }, { 56.0f, 0.5625f }, { 63.0f, 0.9961f }
    } };
    const int a = std::clamp(amt, -63, 63);
    return ((a < 0) ? -1.0f : 1.0f) * piecewiseLerp(static_cast<float>(std::abs(a)), kPts);
}

[[nodiscard]] inline float modAmountParamCurve(int amt) noexcept
{
    const int a = std::clamp(amt, -63, 63);
    const int mag = std::abs(a);
    float val = 1.0f;
    if (mag <= 44)
        val = static_cast<float>(mag) / 255.0f;
    else if (mag < 63)
        val = (44.0f / 255.0f) * abd::dsp::pow(255.0f / 44.0f, static_cast<float>(mag - 44) / 19.0f);
    return (a < 0) ? -val : val;
}

[[nodiscard]] inline float vcfPitchToCutoffHz(float vcfPitch) noexcept
{
    const float norm = std::clamp(vcfPitch / 128.0f, 0.0f, 1.0f);
    const float cal = 0.085f - 0.047f * norm;
    const float dac = std::clamp(1.0f - norm + cal, 0.0f, 1.0f);
    const float volts = dac * 5.095f - 3.08f;
    return std::clamp(974.0f * abd::dsp::exp2(-2.0f * volts), 20.0f, 22000.0f);
}

[[nodiscard]] inline float vcfResonanceToK(float resNorm01) noexcept
{
    const float r = std::clamp(resNorm01, 0.0f, 1.0f);
    return 4.95f * abd::dsp::pow(r, 1.75f);
}

[[nodiscard]] inline float envRateFromParam(float param0To63) noexcept
{
    // Calibrated against measured REF envelope stage times (F3 attack/decay/release):
    // stage time = 131.072 / rate^2 -> 10 ms (param 0) ... 27 s (param 63).
    static constexpr std::array<std::pair<float, float>, 9> kRatePts { {
        { 0.0f, 115.0f }, { 8.0f, 58.0f }, { 16.0f, 40.0f }, { 20.0f, 24.5f }, { 24.0f, 17.0f },
        { 32.0f, 14.6f }, { 44.0f, 10.4f }, { 56.0f, 5.1f }, { 63.0f, 2.2f }
    } };
    return piecewiseLerp(param0To63, kRatePts);
}

[[nodiscard]] inline float envStageRate(float param0To63, float mod01) noexcept
{
    // Modulation subtracts up to 255 from the rate; negative mod can push the rate above the LUT.
    return std::clamp(envRateFromParam(param0To63) - mod01 * 255.0f, 2.0f, 256.0f);
}

[[nodiscard]] inline float envStageTimeSec(float rate) noexcept
{
    return 131.072f / (rate * rate);
}

[[nodiscard]] inline float modParamRateLegacy(float param0To63) noexcept
{
    // Rate curve used by ramps and portamento (kept separate from envelope calibration).
    static constexpr std::array<std::pair<float, float>, 7> kRatePts { {
        { 0.0f, 255.0f }, { 2.0f, 254.0f }, { 3.0f, 230.0f }, { 17.0f, 90.0f },
        { 20.0f, 60.0f }, { 22.0f, 47.0f }, { 63.0f, 6.0f }
    } };
    return piecewiseLerp(param0To63, kRatePts);
}

[[nodiscard]] inline float envDelayTimeSec(float delay0To63) noexcept
{
    if (delay0To63 <= 0.5f) return 0.0f;
    const int d = static_cast<int>(std::lround(std::clamp(delay0To63, 0.0f, 63.0f)));
    return std::fabs(modAmountParamCurve(d)) * 3.5f;
}

[[nodiscard]] inline float lfoSpeedToHz(float speed0To63) noexcept
{
    // Measured REF rates at speeds 0, 16, 32, 48 and 63 (long captures for slow rates).
    static constexpr std::array<std::pair<float, float>, 5> kLfoPts { {
        { 0.0f, 0.025f }, { 16.0f, 0.236f }, { 32.0f, 0.80f }, { 48.0f, 2.22f }, { 63.0f, 18.9f }
    } };
    return piecewiseLerp(speed0To63, kLfoPts);
}

[[nodiscard]] inline float rampRateToPerSec(float rate0To63) noexcept
{
    if (rate0To63 <= 0.5f) return 500.0f;
    const float r = std::max(2.0f, modParamRateLegacy(rate0To63) - 2.0f);
    return std::max(0.08f, (r * r) / 131.072f);
}

[[nodiscard]] inline float portamentoTimeSec(float rate0To63) noexcept
{
    if (rate0To63 <= 0.5f) return 0.0f;
    // Exponential glide time constant measured from REF (rate 8..63); slow rates grow steeply.
    static constexpr std::array<std::pair<float, float>, 16> kPortaPts { {
        { 8.0f, 0.03f }, { 16.0f, 0.084f }, { 24.0f, 0.42f }, { 32.0f, 0.62f }, { 40.0f, 1.0f },
        { 44.0f, 1.35f }, { 48.0f, 1.91f }, { 52.0f, 2.91f }, { 53.0f, 4.95f }, { 54.0f, 8.42f },
        { 55.0f, 16.8f }, { 56.0f, 28.1f }, { 57.0f, 42.1f }, { 58.0f, 70.2f }, { 60.0f, 105.3f }, { 63.0f, 421.0f }
    } };
    return piecewiseLerp(rate0To63, kPortaPts);
}

[[nodiscard]] inline float cemDifferentialBalanceA(float mix0To1) noexcept
{
    // mix0To1 = 1.0 (param 63) -> 100% DCO 1; 0.5 (31..32) -> 50/50; 0.0 (0) -> 100% DCO 2
    const float vBal = (std::clamp(mix0To1, 0.0f, 1.0f) - 0.5f) * 4.92f;
    return 1.0f / (1.0f + abd::dsp::exp2(-6.6364f * vBal));
}

[[nodiscard]] inline float cemLogVcaGain(float gain0To1) noexcept
{
    const float v = std::clamp(gain0To1, 0.0f, 1.0f) * 5.0f;
    if (v <= 0.3f) return 0.0f;
    return (v < 3.3f)
        ? abd::dsp::exp2((-90.0f + (v - 0.3f) * 25.0f) * 0.1660964f)
        : 0.178f + (std::min(v, 5.0f) - 3.3f) * (0.822f / 1.7f);
}

[[nodiscard]] inline float cemLinVcaGain(float gain0To1) noexcept
{
    const float v = std::clamp(gain0To1, 0.0f, 1.0f) * 5.0f;
    return std::clamp((v - 0.1f) / 4.4f, 0.0f, 1.1f);
}

} // namespace abd::matrix6k::dsp
