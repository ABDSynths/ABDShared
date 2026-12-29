#pragma once
// Sys1mOscillator.h — 12-waveform ACB-style oscillator (6 Standard + 6 Extended + Sub divider).
// Reuses abd::synth::MultiWavePolyBlepOsc and abd::dsp::DspMath (0% JUCE, 0 heap, WASM-safe).

#include "Sys1mCurves.h"

#include <DspCore/DspMath.h>
#include <SynthCore/EngineTypes.h>
#include <SynthCore/MultiWavePolyBlepOsc.h>

#include <array>
#include <cstdint>

namespace abd::sys1m::dsp
{

class Sys1mOscillator
{
public:
    static constexpr int kNumSuperVoices = 7;

    void prepare(abd::synth::PhaseReal sampleRate) noexcept
    {
        sampleRate_ = (sampleRate > static_cast<abd::synth::PhaseReal>(1000.0))
                          ? sampleRate : static_cast<abd::synth::PhaseReal>(48000.0);
        reset();
    }

    void reset(uint32_t seed = 0x13579BDFu) noexcept
    {
        phase_ = 0.0f;
        subPhase_ = 0.0f;
        syncSlavePhase_ = 0.0f;
        bellPhase_ = 0.0f;
        hpState_ = 0.0f;
        cbEnv_ = 1.0f;
        rngState_ = (seed != 0u) ? seed : 0x13579BDFu;
        heldNoise_ = 0.0f;
        for (auto& sp : superPhases_) sp = 0.0f;
    }

    void triggerNote() noexcept
    {
        cbEnv_ = 1.0f;
        for (auto& sp : superPhases_) sp = phase_;
    }

    void forceSyncReset(float frac01) noexcept
    {
        phase_ = abd::synth::wrapPhase01(std::clamp(frac01, 0.0f, 1.0f));
        for (auto& sp : superPhases_)
            sp = phase_;
    }

    [[nodiscard]] float processSample(float baseFreqHz, int wave0_5, bool extendedBank,
                                      float color01, float phaseModRad,
                                      bool& wrapOccurred, float& wrapFrac,
                                      float& outSubMinus1, float& outSubMinus2) noexcept
    {
        const float sr = static_cast<float>(sampleRate_);
        const float freq = std::clamp(baseFreqHz, 8.0f, 0.45f * sr);
        const float inc = freq / sr;
        const float color = std::clamp(color01, 0.0f, 1.0f);

        const float prevPhase = phase_;
        const float modNorm = phaseModRad / kTwoPi;
        const float pEval = abd::synth::wrapPhase01(prevPhase + modNorm);

        float mainOut = 0.0f;
        if (!extendedBank)
            mainOut = renderStandard(pEval, inc, freq, wave0_5, color);
        else
            mainOut = renderExtended(pEval, inc, freq, wave0_5, color);

        // Advance primary phase & sub-sample wrap fraction for Hard Sync
        phase_ += inc;
        wrapOccurred = false;
        wrapFrac = 0.0f;
        if (phase_ >= 1.0f)
        {
            phase_ -= 1.0f;
            wrapOccurred = true;
            wrapFrac = (inc > 1.0e-8f) ? (phase_ / inc) : 0.0f;
            if (rngState_ == 0u) rngState_ = 0x2468ACE1u;
            rngState_ ^= rngState_ << 13;
            rngState_ ^= rngState_ >> 17;
            rngState_ ^= rngState_ << 5;
            heldNoise_ = static_cast<float>(static_cast<int32_t>(rngState_)) * (1.0f / 2147483648.0f);
        }

        // Sub-oscillator (-1 Oct / -2 Oct) phase-locked divider: pure triangle in both modes (HW H3 = -19 dB).
        subPhase_ += 0.25f * inc;
        if (subPhase_ >= 1.0f) subPhase_ -= 1.0f;
        const float sub1Phase = abd::synth::wrapPhase01(subPhase_ * 2.0f);
        const float tri2 = (subPhase_ < 0.5f) ? (4.0f * subPhase_ - 1.0f) : (3.0f - 4.0f * subPhase_);
        const float tri1 = (sub1Phase < 0.5f) ? (4.0f * sub1Phase - 1.0f) : (3.0f - 4.0f * sub1Phase);
        outSubMinus2 = 1.45f * tri2;
        outSubMinus1 = 1.80f * tri1;

        return abd::dsp::flushDenorm(mainOut);
    }

private:
    float nextNoise() noexcept
    {
        if (rngState_ == 0u) rngState_ = 0x2468ACE1u;
        rngState_ ^= rngState_ << 13;
        rngState_ ^= rngState_ >> 17;
        rngState_ ^= rngState_ << 5;
        return static_cast<float>(static_cast<int32_t>(rngState_)) * (1.0f / 2147483648.0f);
    }
    float renderStandard(float p, float inc, float freqHz, int wave, float color) noexcept
    {
        switch (std::clamp(wave, 0, 5))
        {
        case 0: // Saw + Color harmonic tilt/double-saw
        {
            const float saw1 = (1.0f - 2.0f * p) + abd::synth::polyBlepResidual(p, inc);
            const float p2 = abd::synth::wrapPhase01(p + 0.5f * color);
            const float saw2 = (1.0f - 2.0f * p2) + abd::synth::polyBlepResidual(p2, inc);
            return 0.72f * ((1.0f - 0.5f * color) * saw1 + 0.5f * color * saw2);
        }
        case 1: // Square / PWM (DC-compensated, positive pulse width = duty)
        {
            const float duty = pulseDutyFromColor(color);
            const float raw = (p < duty ? 1.0f : -1.0f)
                            + abd::synth::polyBlepResidual(p, inc)
                            - abd::synth::polyBlepResidual(abd::synth::wrapPhase01(p - duty), inc);
            const float dcOffset = 2.0f * duty - 1.0f;
            return 0.72f * (raw - dcOffset);
        }
        case 2: // Triangle + Color fold
        {
            const float tri = (p < 0.5f) ? (1.0f - 4.0f * p) : (-3.0f + 4.0f * p);
            const float driven = tri * (1.0f + 1.8f * color);
            return 0.78f * abd::dsp::sin(driven * 1.35f);
        }
        case 3: // SuperSaw (7-voice cluster + f0 HPF)
        case 4: // SuperSquare
        case 5: // SuperTri
        {
            static constexpr std::array<float, kNumSuperVoices> kSpread{
                -0.50f, -0.29f, -0.09f, 0.0f, 0.092f, 0.285f, 0.495f
            };
            const float totalCents = superDetuneCents(color);
            const float sr = static_cast<float>(sampleRate_);
            float sum = 0.0f;
            for (int v = 0; v < kNumSuperVoices; ++v)
            {
                const float cents = kSpread[static_cast<std::size_t>(v)] * totalCents;
                const float vInc = std::clamp(freqHz * abd::dsp::exp2(cents / 1200.0f), 8.0f, 0.45f * sr) / sr;
                float& sp = superPhases_[static_cast<std::size_t>(v)];
                if (wave == 3)
                    sum += (1.0f - 2.0f * sp) + abd::synth::polyBlepResidual(sp, vInc);
                else if (wave == 4)
                {
                    const float duty = 0.5f + 0.30f * color;
                    sum += (sp < duty ? -1.0f : 1.0f) - abd::synth::polyBlepResidual(sp, vInc)
                         + abd::synth::polyBlepResidual(abd::synth::wrapPhase01(sp - duty), vInc);
                }
                else
                    sum += (sp < 0.5f) ? (1.0f - 4.0f * sp) : (-3.0f + 4.0f * sp);

                sp += vInc;
                if (sp >= 1.0f) sp -= 1.0f;
            }
            (void)sr;
            return sum * 0.45f; // nivel Super ~-4..-5.8 dB bajo vs HW; se sube 0.36->0.45
        }
        default:
            return 0.0f;
        }
    }

    float renderExtended(float p, float inc, float freqHz, int wave, float color) noexcept
    {
        (void)freqHz;
        switch (std::clamp(wave, 0, 5))
        {
        case 0: // Noise Saw
        {
            const float saw = (1.0f - 2.0f * p) + abd::synth::polyBlepResidual(p, inc);
            const float nMod = (0.14f + 0.65f * color) * nextNoise() * (0.4f + 0.6f * p);
            return 0.72f * (saw + nMod);
        }
        case 1: // Logic Operation (HW centroid: col0 611, col64 1277, col127 707 Hz)
        {
            const float ratio = 1.45f + 1.55f * abd::dsp::sin(3.14159265f * color);
            syncSlavePhase_ = abd::synth::wrapPhase01(syncSlavePhase_ + inc * ratio);
            const float s1 = abd::dsp::sin(kTwoPi * p);
            const float s2 = abd::dsp::sin(kTwoPi * syncSlavePhase_);
            const float logic = (s1 * s2 >= 0.0f) ? 1.0f : -1.0f;
            return 0.75f * s1 * (1.0f - 0.65f * color) + 0.80f * logic * (0.45f + 0.55f * color);
        }
        case 2: // FM (pure sine at Color=0, 2:1 self-FM with Color)
        {
            return 0.78f * abd::dsp::sin(kTwoPi * p + (3.6f * color) * abd::dsp::sin(2.0f * kTwoPi * p));
        }
        case 3: // FM + Sync
        {
            const float sInc = std::min(0.45f, inc * (1.0f + 4.0f * color));
            syncSlavePhase_ += sInc;
            if (syncSlavePhase_ >= 1.0f) syncSlavePhase_ -= 1.0f;
            if (p < inc) syncSlavePhase_ = 0.0f;
            return 0.78f * abd::dsp::sin(kTwoPi * syncSlavePhase_ + (2.4f * color) * abd::dsp::sin(kTwoPi * p));
        }
        case 4: // Vowel (Hanning-windowed dual formant; HW centroid 1105/833/523 Hz, gain 0/-11.6/+4.5 dB at col 0/64/127)
        {
            const float win = 0.5f * (1.0f - abd::dsp::cos(kTwoPi * p));
            const float fA = abd::dsp::sin(kTwoPi * (3.25f - 2.2f * color) * p);
            const float fB = abd::dsp::sin(kTwoPi * (6.5f - 4.0f * color) * p);
            const float gDb = (color < 0.5f) ? (-23.2f * color) : (-11.6f + 32.2f * (color - 0.5f));
            return 1.53f * abd::dsp::exp2(gDb * 0.1660964f) * win * (0.65f * fA + 0.45f * fB);
        }
        case 5: // CB / option 5: silent below ~Color 50 %, bell partials near 3x f0 at Color 100 % (HW wave 120/127)
        default:
        {
            const float env = 6.0e-5f + 0.99994f * abd::dsp::pow(color, 8.6f);
            bellPhase_ = abd::synth::wrapPhase01(bellPhase_ + inc * 1.5f);
            const float c1 = abd::dsp::tanh(1.6f * abd::dsp::sin(3.0f * kTwoPi * p));
            const float c2 = abd::dsp::tanh(1.6f * abd::dsp::sin(3.0f * kTwoPi * bellPhase_));
            return 0.50f * env * (c1 + 0.7f * c2);
        }
        }
    }

    abd::synth::PhaseReal sampleRate_{48000.0};
    float phase_{0.0f};
    float subPhase_{0.0f};
    float syncSlavePhase_{0.0f};
    float bellPhase_{0.0f};
    float hpState_{0.0f};
    float cbEnv_{1.0f};
    uint32_t rngState_{0x13579BDFu};
    float heldNoise_{0.0f};
    std::array<float, kNumSuperVoices> superPhases_{};
};

} // namespace abd::sys1m::dsp
