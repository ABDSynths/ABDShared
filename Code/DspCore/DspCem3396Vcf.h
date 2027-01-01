#pragma once
/**
 * @file DspCem3396Vcf.h
 * @brief Clean-room 4-pole TPT/ZDF low-pass ladder filter modeled after Curtis CEM3396.
 *
 * Features trapezoidal zero-delay feedback, input-stage soft saturation, first-stage
 * asymmetric damping, bass/level resonance compensation, and audio-rate cutoff FM.
 * Pure C++20 header-only (zero JUCE, zero heap, RT-safe, deterministic Native/WASM math).
 */

#include <algorithm>
#include <cmath>

#include "DspCore/DspMath.h"
#include "DspCore/DspSafety.h"

namespace abd::dsp
{

class Cem3396Vcf
{
public:
    void setSampleRate(double sampleRate) noexcept
    {
        sampleRate_ = std::max(static_cast<float>(sampleRate), 8000.0f);
        invSampleRate_ = 1.0f / sampleRate_;
        damp_ = 0.2f * std::sqrt(44000.0f * invSampleRate_);
        invDamp_ = 1.0f / damp_;
        reset();
    }

    void prepare(double sampleRate, int /*maxBlockSize*/ = 0) noexcept
    {
        setSampleRate(sampleRate);
    }

    void reset() noexcept
    {
        for (float& st : s_)
            st = 0.0f;
    }

    [[nodiscard]] float processSample(float input, float cutoffHz, float resonance01) noexcept
    {
        const float k = std::clamp(resonance01, 0.0f, 1.0f) * 4.85f;
        return processCore(input, cutoffHz, k);
    }

    [[nodiscard]] float processSampleFm(float input, float baseCutoffHz, float resonanceK,
                                        float fmModSample, float fmDepth) noexcept
    {
        const float k = std::clamp(resonanceK, 0.0f, 5.0f);
        const float modFactor = std::max(0.0f, 1.0f + fmDepth * fmModSample * 0.5f);
        return processCore(input, baseCutoffHz * modFactor, k);
    }

private:
    static constexpr float kPi = 3.14159265358979323846f;

    [[nodiscard]] float processCore(float input, float cutoffHz, float k) noexcept
    {
        const float fc = std::clamp(cutoffHz, 5.0f, sampleRate_ * kNyquistMargin);
        const float w = kPi * fc * invSampleRate_;
        const float cosW = abd::dsp::cos(w);
        const float g = (std::fabs(cosW) > 1.0e-5f) ? (abd::dsp::sin(w) / cosW) : 100.0f;
        const float inv = 1.0f / (1.0f + g);
        const float gg = g * inv;
        const float g2 = gg * gg;
        const float g3 = g2 * gg;
        const float g4 = g3 * gg;

        const float sSum = (g3 * s_[0] + g2 * s_[1] + gg * s_[2] + s_[3]) * inv;
        float x = abd::dsp::fastTanh((input - k * sSum) / (1.0f + k * g4));

        for (int i = 0; i < 4; ++i)
        {
            const float v = (x - s_[i]) * gg;
            const float y = v + s_[i];
            s_[i] = flushDenorm(y + v);
            if (i == 0)
                s_[0] = flushDenorm(abd::dsp::atan(s_[0] * damp_) * invDamp_);
            x = y;
        }

        const float comp = 2.0f * (1.0f + 0.25f * std::min(k, 4.0f));
        const float out = x * comp;
        if (!std::isfinite(out))
        {
            reset();
            return 0.0f;
        }
        return out;
    }

    float sampleRate_ { 44100.0f };
    float invSampleRate_ { 1.0f / 44100.0f };
    float damp_ { 0.2f };
    float invDamp_ { 5.0f };
    float s_[4] { 0.0f, 0.0f, 0.0f, 0.0f };
};

} // namespace abd::dsp
