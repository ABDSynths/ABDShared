#pragma once
/**
 * @file Matrix6kWaveConverter.h
 * @brief Clean-room Curtis CEM3396 dual wave converter with cubic B-spline BLEP/BLAMP.
 *
 * Models two ramp converters (A and B), variable saw-to-triangle waveshapers,
 * DC-centered pulse comparators, 4-mode oscillator sync, and DCO 2 noise mode.
 */

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace abd::matrix6k::dsp
{

struct CemConverterState
{
    float phase { 0.0f };
    float offset { 0.0f };
    float lastRamp { 0.0f };
    float duty { 0.5f };
    float h1 { 0.0f };
    float h2 { 0.0f };
    float hist[3] { 0.0f, 0.0f, 0.0f };
};

class Matrix6kWaveConverter
{
public:
    static constexpr float kShaperPeak = 2.5f;
    static constexpr float kShaperEnd = 5.0f;
    static constexpr float kRampLimit = 10.0f;

    void prepare(double sampleRate) noexcept
    {
        sampleRate_ = std::max(static_cast<float>(sampleRate), 8000.0f);
        invRate_ = 1.0f / sampleRate_;
        heightK_ = 1.0f - std::exp(-1.0f / (0.006f * sampleRate_));
        noiseGain_ = std::sqrt(sampleRate_ / 96000.0f);
        reset();
    }

    void reset() noexcept
    {
        a_ = {};
        b_ = {};
        prng_ = 0x13579BDFu;
    }

    struct Inputs
    {
        float periodA { 0.01f };
        float periodB { 0.01f };
        float rtctA { 7.34e-4f };
        float rtctB { 7.34e-4f };
        float shapeNormA { 0.0f };
        float shapeNormB { 0.0f };
        float pwNormA { 0.5f };
        float pwNormB { 0.5f };
        bool slopedA { true };
        bool pulseA { false };
        bool slopedB { false };
        bool pulseB { false };
        bool noiseB { false };
        int syncMode { 0 };
    };

    void processSample(const Inputs& in, float& outA, float& outB, float& outNoise) noexcept
    {
        outNoise = nextNoise();
        const float wsA = computeWaveshapeVolts(a_, in.periodA, in.rtctA, in.shapeNormA);
        const float wsB = computeWaveshapeVolts(b_, in.periodB, in.rtctB, in.shapeNormB);

        const float dPhaseB = (!in.noiseB && in.periodB > 0.0f) ? (invRate_ / in.periodB) : 0.0f;
        bool bFell = false;
        float bFallD = 0.0f;

        if (in.noiseB)
        {
            const float naiveB = in.slopedB ? (outNoise * noiseGain_) : 0.0f;
            outB = advanceHistory(b_.hist, naiveB);
        }
        else
        {
            outB = stepConverter(b_, dPhaseB, in.periodB, in.rtctB, wsB, in.pwNormB,
                                 in.slopedB, in.pulseB, bFell, bFallD);
        }

        const float dPhaseA = (in.periodA > 0.0f) ? (invRate_ / in.periodA) : 0.0f;
        if (bFell && in.syncMode > 0 && dPhaseA > 0.0f && dPhaseA < 0.5f)
            applySyncToA(in, dPhaseA, wsA, bFallD);

        bool unusedFell = false;
        float unusedFallD = 0.0f;
        outA = stepConverter(a_, dPhaseA, in.periodA, in.rtctA, wsA, in.pwNormA,
                             in.slopedA, in.pulseA, unusedFell, unusedFallD);
    }

private:
    static float shaper(float v) noexcept
    {
        if (v <= 0.0f) return 0.0f;
        if (v <= kShaperPeak) return v * (1.0f / kShaperPeak);
        if (v <= kShaperEnd) return (kShaperEnd - v) * (1.0f / kShaperPeak);
        return 0.0f;
    }

    static float shaperSlope(float v) noexcept
    {
        if (v < kShaperPeak) return 1.0f / kShaperPeak;
        if (v < kShaperEnd) return -1.0f / kShaperPeak;
        return 0.0f;
    }

    static float blep(float t) noexcept
    {
        const float a = std::fabs(t);
        if (a >= 2.0f) return 0.0f;
        float i = 0.0f;
        if (a < 1.0f)
        {
            i = 0.5f + (4.0f * a - 2.0f * a * a * a + 0.75f * a * a * a * a) * (1.0f / 6.0f);
        }
        else
        {
            const float u = 2.0f - a;
            i = 1.0f - u * u * u * u * (1.0f / 24.0f);
        }
        return (t < 0.0f) ? (1.0f - i) : (i - 1.0f);
    }

    static float blamp(float t) noexcept
    {
        const float a = std::fabs(t);
        if (a >= 2.0f) return 0.0f;
        if (a < 1.0f)
            return 7.0f / 30.0f - 0.5f * a + (2.0f * a * a - 0.5f * a * a * a * a + 0.15f * a * a * a * a * a) * (1.0f / 6.0f);
        const float u = 2.0f - a;
        return u * u * u * u * u * (1.0f / 120.0f);
    }

    static void addStep(float corr[4], float h, float d) noexcept
    {
        for (int k = 0; k < 4; ++k)
            corr[k] += h * blep(d + static_cast<float>(k - 2));
    }

    static void addKink(float corr[4], float slopeDelta, float d) noexcept
    {
        for (int k = 0; k < 4; ++k)
            corr[k] += slopeDelta * blamp(d + static_cast<float>(k - 2));
    }

    static float advanceHistory(float h[3], float naive) noexcept
    {
        const float out = h[0];
        h[0] = h[1];
        h[1] = h[2] + naive;
        h[2] = 0.0f;
        return out;
    }

    [[nodiscard]] float computeWaveshapeVolts(CemConverterState& st, float period, float rtct, float shapeNorm) noexcept
    {
        const float targetHeight = 2.5f + std::clamp(shapeNorm, 0.0f, 1.0f) * 2.5f;
        if (st.h2 <= 0.0f)
            st.h1 = st.h2 = targetHeight;
        st.h1 += (targetHeight - st.h1) * heightK_;
        st.h2 += (st.h1 - st.h2) * heightK_;
        return (period > 0.0f) ? (st.h2 * rtct / period) : 0.0f;
    }

    void applySyncToA(const Inputs& in, float dPhaseA, float wsA, float bFallD) noexcept
    {
        const float timer = a_.phase + dPhaseA * (1.0f - bFallD);
        if (timer >= 1.0f) return;

        const bool restart = (in.syncMode & 2) != 0;
        const bool discharge = ((in.syncMode & 1) != 0) || (timer >= 0.5f);
        const float vp = std::max(0.0f, wsA) * in.periodA / in.rtctA;
        const float pw = std::clamp(in.pwNormA, 0.0f, 1.0f) * vp;

        if (discharge && (timer + a_.offset) > 0.0f)
        {
            const float v = std::min(vp * (timer + a_.offset), kRampLimit);
            float sl[4] {}, pu[4] {};
            addStep(sl, -shaper(v), bFallD);
            addKink(sl, (shaperSlope(0.0f) - shaperSlope(v)) * vp * dPhaseA, bFallD);
            if (in.pulseA && pw > 0.0f && v >= pw)
                addStep(pu, 2.0f, bFallD);
            for (int k = 0; k < 3; ++k)
                a_.hist[k] += (in.pulseA ? pu[k] : 0.0f) + (in.slopedA ? sl[k] * 2.0f : 0.0f);
        }
        if (restart)
        {
            a_.phase = -dPhaseA * (1.0f - bFallD);
            a_.offset = discharge ? 0.0f : std::min(timer + a_.offset, 64.0f);
        }
        else
        {
            a_.offset = -timer;
        }
    }

    float stepConverter(CemConverterState& st, float dPhase, float period, float rtct, float ws,
                        float pwNorm, bool slopedOn, bool pulseOn, bool& fell, float& fallD) noexcept
    {
        if ((!slopedOn && !pulseOn) || period <= 0.0f || rtct <= 0.0f || dPhase >= 0.5f)
        {
            st.phase = st.offset = st.lastRamp = 0.0f;
            return advanceHistory(st.hist, 0.0f);
        }

        const float vp = std::max(0.0f, ws) * period / rtct;
        const float dv = vp * dPhase;
        const float pw = std::clamp(pwNorm, 0.02f, 0.98f) * vp;
        const float duty = (vp > 0.0f) ? std::clamp(pw / vp, 0.0f, 1.0f) : 0.5f;

        float sl[4] {}, pu[4] {};
        const float start = st.phase;
        float end = start + dPhase;
        float offset = st.offset;

        auto checkCrossings = [&](float p0, float p1, float after) {
            const float v0 = vp * (p0 + offset);
            const float v1 = vp * (p1 + offset);
            const float dvs = std::max(1.0e-9f, dv);
            if (slopedOn && v0 < kShaperPeak && v1 >= kShaperPeak)
                addKink(sl, -2.0f / kShaperPeak * dv, std::min(0.9999f, (v1 - kShaperPeak) / dvs + after));
            if (slopedOn && v0 < kShaperEnd && v1 >= kShaperEnd)
                addKink(sl, 1.0f / kShaperPeak * dv, std::min(0.9999f, (v1 - kShaperEnd) / dvs + after));
            if (pulseOn && pw > 0.0f && v0 < pw && v1 >= pw)
                addStep(pu, -2.0f, std::min(0.9999f, (v1 - pw) / dvs + after));
        };

        if (end >= 1.0f)
        {
            end -= 1.0f;
            const float d = end / dPhase;
            checkCrossings(start, 1.0f, d);
            const float vEnd = std::min(vp * (1.0f + offset), kRampLimit);
            if (slopedOn)
            {
                addStep(sl, -shaper(vEnd), d);
                addKink(sl, (shaperSlope(0.0f) - shaperSlope(vEnd)) * dv, d);
            }
            if (pulseOn && pw > 0.0f && vEnd >= pw)
                addStep(pu, 2.0f, d);
            offset = 0.0f;
            checkCrossings(0.0f, end, 0.0f);
        }
        else
        {
            checkCrossings(start, end, 0.0f);
            if (start < 0.5f && end >= 0.5f) { fell = true; fallD = (end - 0.5f) / dPhase; }
        }

        st.phase = end;
        st.offset = offset;
        const float v = std::min(vp * (end + offset), kRampLimit);
        const float sloped = slopedOn ? (shaper(v) * 2.0f - 1.0f) : 0.0f;
        const float pulse = pulseOn ? ((v < pw ? 2.0f : 0.0f) - 2.0f * duty) : 0.0f;
        st.lastRamp = v;
        st.duty = duty;

        const float cc0 = (pulseOn ? pu[0] : 0.0f) + (slopedOn ? sl[0] * 2.0f : 0.0f);
        const float cc1 = (pulseOn ? pu[1] : 0.0f) + (slopedOn ? sl[1] * 2.0f : 0.0f);
        const float cc2 = (pulseOn ? pu[2] : 0.0f) + (slopedOn ? sl[2] * 2.0f : 0.0f);
        const float cc3 = (pulseOn ? pu[3] : 0.0f) + (slopedOn ? sl[3] * 2.0f : 0.0f);

        const float out = st.hist[0] + cc0;
        st.hist[0] = st.hist[1] + cc1;
        st.hist[1] = st.hist[2] + (pulse + sloped) + cc2;
        st.hist[2] = cc3;
        return out;
    }

    [[nodiscard]] float nextNoise() noexcept
    {
        prng_ ^= prng_ << 13;
        prng_ ^= prng_ >> 17;
        prng_ ^= prng_ << 5;
        return static_cast<float>(static_cast<std::int32_t>(prng_)) * (1.0f / 2147483648.0f);
    }

    CemConverterState a_ {};
    CemConverterState b_ {};
    float sampleRate_ { 44100.0f };
    float invRate_ { 1.0f / 44100.0f };
    float heightK_ { 0.01f };
    float noiseGain_ { 0.68f };
    std::uint32_t prng_ { 0x13579BDFu };
};

} // namespace abd::matrix6k::dsp
