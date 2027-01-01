#pragma once
// DspRolandSys8Fx.h — Rack-ready wrapper for Roland SYSTEM-8 Pedal/Tone, Delay/Chorus & Reverb.
// Reuses SynthEngines/Sys8/Sys8EffectsBus.h (0% JUCE, 0 heap, WASM-safe).

#include "SynthEngines/Sys8/Sys8EffectsBus.h"

#include <algorithm>

namespace abd::dsp
{

class DspRolandSys8Fx
{
public:
    enum class Stage : int { Pedal = 0, DelayChorus = 1, Reverb = 2 };

    void prepare(double sampleRate) noexcept
    {
        bus_.prepare(sampleRate);
        clearPatch();
    }

    void reset() noexcept
    {
        bus_.reset();
    }

    void setPedalParameters(int pedalType0_5, float depth01, float fxTone01, float ampTone01) noexcept
    {
        clearPatch();
        patch_.fxType = std::clamp(pedalType0_5, 0, 5);
        patch_.fxDepth = std::clamp(depth01, 0.0f, 1.0f);
        patch_.fxTone = std::clamp(fxTone01, 0.0f, 1.0f) * 2.0f - 1.0f;
        patch_.ampTone = std::clamp(ampTone01, 0.0f, 1.0f) * 2.0f - 1.0f;
    }

    void setDelayChorusParameters(int delayType0_5, float timeNorm01, float hiCutNorm01, float level01) noexcept
    {
        clearPatch();
        patch_.delayType = std::clamp(delayType0_5, 0, 5);
        patch_.delayTimeSec = 0.017f + std::clamp(timeNorm01, 0.0f, 1.0f) * 0.983f;
        patch_.dlyHiCutHz = 630.0f + std::clamp(hiCutNorm01, 0.0f, 1.0f) * 11870.0f;
        patch_.delayLevel = std::clamp(level01, 0.0f, 1.0f);
    }

    void setReverbParameters(int reverbType0_5, float timeNorm01, float preDelayNorm01, float level01) noexcept
    {
        clearPatch();
        patch_.reverbType = std::clamp(reverbType0_5, 0, 5);
        patch_.reverbTime = std::clamp(timeNorm01, 0.0f, 1.0f);
        patch_.reverbPreDelayMs = std::clamp(preDelayNorm01, 0.0f, 1.0f) * 100.0f;
        patch_.reverbLevel = std::clamp(level01, 0.0f, 1.0f);
    }

    void process(const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float l = inL[i];
            float r = inR[i];
            bus_.processSample(l, r, patch_);
            outL[i] = l;
            outR[i] = r;
        }
    }

private:
    void clearPatch() noexcept
    {
        patch_.ampTone = 0.0f;
        patch_.fxType = 0;
        patch_.fxDepth = 0.0f;
        patch_.fxTone = 0.0f;
        patch_.delayType = 0;
        patch_.delayTimeSec = 0.0f;
        patch_.delayLevel = 0.0f;
        patch_.dlyHiCutHz = 4000.0f;
        patch_.reverbType = 0;
        patch_.reverbTime = 0.0f;
        patch_.reverbLevel = 0.0f;
        patch_.reverbPreDelayMs = 0.0f;
        patch_.vocCarrier = false;
    }

    abd::abdrsys8::plugin::Sys8Patch patch_{};
    abd::abdrsys8::plugin::Sys8EffectsBus bus_{};
};

} // namespace abd::dsp
