#pragma once
// DspRolandSys1mFx.h — Rack-ready wrappers for Roland SYSTEM-1m Tone/Crusher, Delay & Reverb.
// Reuses SynthEngines/Sys1m/{Sys1mAmpFx,Sys1mDelayReverb}.h (0% JUCE, 0 heap, WASM-safe).

#include "SynthEngines/Sys1m/Sys1mAmpFx.h"
#include "SynthEngines/Sys1m/Sys1mDelayReverb.h"

#include <algorithm>
#include <cmath>

namespace abd::dsp
{

class DspRolandSys1mToneCrusher
{
public:
    void prepare(double sampleRate) noexcept
    {
        ampFx_.prepare(sampleRate);
        applyPatch();
    }

    void reset() noexcept
    {
        ampFx_.reset();
        applyPatch();
    }

    void setParameters(float toneNorm01, float crusherNorm01) noexcept
    {
        patch_.ampTonePct = std::clamp(toneNorm01, 0.0f, 1.0f) * 200.0f - 100.0f;
        patch_.ampCrusherPct = std::clamp(crusherNorm01, 0.0f, 1.0f) * 100.0f;
        applyPatch();
    }

    void process(const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            outL[i] = inL[i];
            outR[i] = inR[i];
        }
        ampFx_.processBlock(outL, outR, n);
    }

private:
    void applyPatch() noexcept
    {
        patch_.delayLevelPct = 0.0f;
        patch_.reverbLevelPct = 0.0f;
        patch_.masterVolumePct = 100.0f;
        patch_.panpotPct = 0.0f;
        patch_.patchLevelDb = 0.0f;
        patch_.expression = 1.0f;
        ampFx_.setParams(patch_);
    }

    abd::sys1m::dsp::Sys1mPatch patch_{};
    abd::sys1m::dsp::Sys1mAmpFx ampFx_{};
};

class DspRolandSys1mDelay
{
public:
    void prepare(double sampleRate) noexcept { engine_.prepare(sampleRate); }
    void reset() noexcept { engine_.reset(); }

    void setParameters(int delayType, float level01, float timeNorm01, float lpfNorm01) noexcept
    {
        type_ = std::clamp(delayType, 0, 2);
        level_ = std::clamp(level01, 0.0f, 1.0f);
        timeSec_ = 0.015f + std::clamp(timeNorm01, 0.0f, 1.0f) * 0.785f;
        lpfHz_ = 400.0f + std::clamp(lpfNorm01, 0.0f, 1.0f) * 2600.0f;
    }

    void process(const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float l = inL[i];
            float r = inR[i];
            engine_.processSample(l, r, type_, level_, timeSec_, lpfHz_, 0, 0.0f, 0.0f);
            outL[i] = l;
            outR[i] = r;
        }
    }

private:
    abd::sys1m::dsp::Sys1mDelayReverb engine_{};
    int type_{2};
    float level_{0.35f}, timeSec_{0.214f}, lpfHz_{2200.0f};
};

class DspRolandSys1mReverb
{
public:
    void prepare(double sampleRate) noexcept { engine_.prepare(sampleRate); }
    void reset() noexcept { engine_.reset(); }

    void setParameters(int reverbType, float level01, float preDelayNorm01) noexcept
    {
        type_ = std::clamp(reverbType, 0, 4);
        level_ = std::clamp(level01, 0.0f, 1.0f);
        preDelayMs_ = std::clamp(preDelayNorm01, 0.0f, 1.0f) * 100.0f;
    }

    void process(const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float l = inL[i];
            float r = inR[i];
            engine_.processSample(l, r, 0, 0.0f, 0.214f, 2200.0f, type_, level_, preDelayMs_);
            outL[i] = l;
            outR[i] = r;
        }
    }

private:
    abd::sys1m::dsp::Sys1mDelayReverb engine_{};
    int type_{2};
    float level_{0.35f}, preDelayMs_{12.0f};
};

} // namespace abd::dsp
