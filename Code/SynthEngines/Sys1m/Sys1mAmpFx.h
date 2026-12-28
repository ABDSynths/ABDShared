#pragma once
// Sys1mAmpFx.h — Dual-pivot 700/800 Hz Amp Tone, Crusher, Patch Level, Pan/Gain Smoothers & Delay/Reverb.
// Implements abd::dsp::BlockProcessorNode (0% JUCE, 0 heap, WASM-safe).

#include "Sys1mCurves.h"
#include "Sys1mDelayReverb.h"
#include "Sys1mPatch.h"

#include <DspCore/DspMath.h>
#include <DspCore/LegoConcepts.h>
#include <SynthCore/EngineTypes.h>
#include <SynthCore/LinearSmoother.h>

#include <algorithm>
#include <cmath>

namespace abd::sys1m::dsp
{

class Sys1mAmpFx
{
public:
    void prepare(abd::synth::PhaseReal sampleRate, int /*maxBlockSize*/ = 256) noexcept
    {
        sampleRate_ = (sampleRate > static_cast<abd::synth::PhaseReal>(1000.0))
                          ? sampleRate : static_cast<abd::synth::PhaseReal>(48000.0);
        delayReverb_.prepare(sampleRate_);
        const float sr = static_cast<float>(sampleRate_);
        const float w0 = kTwoPi * 8000.0f / sr;
        const float cosW = std::cos(w0);
        const float alpha = std::sin(w0) / (2.0f * 3.5f);
        const float a0 = 1.0f + alpha;
        crushLpB0_ = ((1.0f - cosW) * 0.5f) / a0;
        crushLpB1_ = (1.0f - cosW) / a0;
        crushLpB2_ = crushLpB0_;
        crushLpA1_ = (-2.0f * cosW) / a0;
        crushLpA2_ = (1.0f - alpha) / a0;
        crushEnvA_ = std::exp(-1.0f / (sr * 0.020f));
        gainSmoother_.reset(static_cast<double>(sampleRate_), 0.005);
        panSmoother_.reset(static_cast<double>(sampleRate_), 0.005);
        reset();
    }

    void reset() noexcept
    {
        tiltLpL_ = tiltLpR_ = 0.0f;
        crushHoldL_ = crushHoldR_ = 0.0f;
        crushEnvL_ = crushEnvR_ = 0.0f;
        crushCounter_ = 0;
        crushLpZL1_ = crushLpZL2_ = crushLpZR1_ = crushLpZR2_ = 0.0f;
        gainSmoother_.setCurrentAndTargetValue(1.661f);
        panSmoother_.setCurrentAndTargetValue(0.0f);
        delayReverb_.reset();
    }

    void setParams(const Sys1mPatch& p) noexcept
    {
        tone_ = std::clamp(p.ampTonePct * 0.01f, -1.0f, 1.0f);
        const float rawCrush = std::clamp(p.ampCrusherPct * 0.01f, 0.0f, 1.0f);
        crusher_ = (p.modAssign == 5) ? std::clamp(rawCrush + p.modWheel, 0.0f, 1.0f) : rawCrush;
        delayType_ = std::clamp(p.delayType, 0, 2);
        delayLevel_ = std::clamp(p.delayLevelPct * 0.01f, 0.0f, 1.0f);
        delayTimeSec_ = p.tempoSync ? tempoSyncDelaySec(p.delayTimeMs, p.tempoBpm)
                                    : std::clamp(hwDelayMs(p.delayTimeMs) * 0.001f, 0.015f, 0.800f);
        delayLpfHz_ = std::clamp(p.delayLpfHz, 400.0f, 3000.0f);
        reverbType_ = std::clamp(p.reverbType, 0, 4);
        reverbLevel_ = std::clamp(p.reverbLevelPct * 0.01f, 0.0f, 1.0f);
        preDelayMs_ = std::clamp(p.reverbPreDelayMs, 0.0f, 100.0f);
        const float masterVol01 = std::clamp(p.masterVolumePct * 0.01f, 0.0f, 1.0f);
        const float patchLin = abd::dsp::exp2(std::clamp(p.patchLevelDb, -19.8f, 4.8f) / 6.0205999f);
        gainSmoother_.setTargetValue(1.928f * (0.35f + 0.65f * masterVol01) * std::clamp(p.expression, 0.0f, 1.0f) * patchLin);
        panSmoother_.setTargetValue(std::clamp(p.panpotPct * 0.01f, -1.0f, 1.0f));
    }

    void processBlock(float* outL, float* outR, int numSamples) noexcept
    {
        const float sr = static_cast<float>(sampleRate_);
        const float pivotHz = (tone_ < 0.0f) ? 700.0f : 800.0f;
        const float tiltA = std::clamp(1.0f - std::exp(-kTwoPi * pivotHz / sr), 0.001f, 0.99f);
        const float lowGain = (tone_ == 0.0f) ? 1.0f : abd::dsp::exp2(-tone_ * 0.90f);
        const float highGain = (tone_ == 0.0f) ? 1.0f : abd::dsp::exp2(tone_ * 0.90f);
        const bool crushActive = (crusher_ > 0.01f);
        const int crushStep = crushActive
                                  ? (1 + static_cast<int>(std::lround(100.0f * std::pow(crusher_, 2.6f) * (sr / 96000.0f))))
                                  : 1;
        const float quantSteps = crushActive ? std::max(64.0f, 256.0f - 192.0f * crusher_) : 0.0f;
        const float cNorm = crushActive ? std::clamp(crusher_, 0.0f, 1.0f) : 0.0f;
        const float crushGain = crushActive
            ? 1.738f * abd::dsp::exp2(crushCurve(cNorm, kCrushGainDb) * 0.1660964f) : 1.0f;
        const float crushPeakK = crushActive ? crushCurve(cNorm, kCrushPeakK) : 0.0f;
        if (!crushActive)
        {
            crushCounter_ = 0;
            crushEnvL_ = crushEnvR_ = 0.0f;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            float l = outL[i];
            float r = outR[i];
            if (tone_ != 0.0f)
            {
                tiltLpL_ = abd::dsp::flushDenorm(tiltLpL_ + tiltA * (l - tiltLpL_));
                tiltLpR_ = abd::dsp::flushDenorm(tiltLpR_ + tiltA * (r - tiltLpR_));
                l = lowGain * tiltLpL_ + highGain * (l - tiltLpL_);
                r = lowGain * tiltLpR_ + highGain * (r - tiltLpR_);
            }
            if (crushActive)
            {
                crushEnvL_ = crushEnvA_ * crushEnvL_ + (1.0f - crushEnvA_) * l * l;
                crushEnvR_ = crushEnvA_ * crushEnvR_ + (1.0f - crushEnvA_) * r * r;
                l *= crushGain;
                r *= crushGain;
                if (crushStep > 1)
                {
                    if (crushCounter_ == 0)
                    {
                        crushHoldL_ = std::round(l * quantSteps) / quantSteps;
                        crushHoldR_ = std::round(r * quantSteps) / quantSteps;
                    }
                    crushCounter_ = (crushCounter_ + 1) % crushStep;
                    l = crushHoldL_;
                    r = crushHoldR_;
                }
                const float lpL = crushLpB0_ * l + crushLpZL1_;
                crushLpZL1_ = abd::dsp::flushDenorm(crushLpB1_ * l - crushLpA1_ * lpL + crushLpZL2_);
                crushLpZL2_ = abd::dsp::flushDenorm(crushLpB2_ * l - crushLpA2_ * lpL);
                const float lpR = crushLpB0_ * r + crushLpZR1_;
                crushLpZR1_ = abd::dsp::flushDenorm(crushLpB1_ * r - crushLpA1_ * lpR + crushLpZR2_);
                crushLpZR2_ = abd::dsp::flushDenorm(crushLpB2_ * r - crushLpA2_ * lpR);
                const float trimL = std::min(1.0f, std::pow(std::max(crushEnvL_ * kCrushEnvInvRef2, 1e-12f), 0.85f));
                const float trimR = std::min(1.0f, std::pow(std::max(crushEnvR_ * kCrushEnvInvRef2, 1e-12f), 0.85f));
                l = lpL * trimL;
                r = lpR * trimR;
                const float magL = std::fabs(l);
                if (magL > kCrushPeakThresh) l += crushPeakK * l * (magL - kCrushPeakThresh);
                const float magR = std::fabs(r);
                if (magR > kCrushPeakThresh) r += crushPeakK * r * (magR - kCrushPeakThresh);
                l = std::clamp(l, -kCrushCeil, kCrushCeil);
                r = std::clamp(r, -kCrushCeil, kCrushCeil);
            }
            delayReverb_.processSample(l, r, delayType_, delayLevel_, delayTimeSec_, delayLpfHz_,
                                       reverbType_, reverbLevel_, preDelayMs_);
            const float g = gainSmoother_.getNextValue();
            const float pan = panSmoother_.getNextValue();
            outL[i] = abd::dsp::flushDenorm(l * g * (1.0f - std::max(0.0f, pan)));
            outR[i] = abd::dsp::flushDenorm(r * g * (1.0f + std::min(0.0f, pan)));
        }
    }

private:
    // Curvas de calibracion del crusher (medidas con capturas HW; nodos CC12 = 16..127).
    // Ganancia extra del crusher (dB) y ganancia del realce de picos (senal interna) segun crusher_ [0..1].
    static float crushCurve(float c, const float* ys) noexcept
    {
        static constexpr float xs[8] = {0.1259842f, 0.2519685f, 0.3779528f, 0.5039370f,
                                        0.6299213f, 0.7559055f, 0.8818898f, 1.0f};
        if (c <= xs[0]) return ys[0];
        if (c >= xs[7]) return ys[7];
        int i = 0;
        while (i < 6 && c >= xs[i + 1]) ++i;
        return ys[i] + (c - xs[i]) / (xs[i + 1] - xs[i]) * (ys[i + 1] - ys[i]);
    }
    static constexpr float kCrushGainDb[8] = {-0.10f, 0.38f, -0.20f, 0.94f, -0.06f, 0.22f, -0.27f, 1.55f};
    static constexpr float kCrushPeakK[8] = {7.4435f, 5.9814f, 3.6719f, 2.6086f, 3.5556f, 3.8381f, 6.3303f, 3.7550f};
    abd::synth::PhaseReal sampleRate_{48000.0};
    float tone_{0.0f}, crusher_{0.0f}, delayLevel_{0.0f}, delayTimeSec_{0.214f}, delayLpfHz_{2200.0f};
    float reverbLevel_{0.0f}, preDelayMs_{12.0f};
    int delayType_{2}, reverbType_{2};
    static constexpr float kCrushEnvInvRef2 = 197.8f; // 1 / (0.0711)^2: ref de envolvente (nivel medio)
    static constexpr float kCrushPeakThresh = 0.301f; // umbral de expansion de picos (senal interna)
    static constexpr float kCrushCeil = 0.584f;        // techo interno (~0.97 en salida con ganancia nominal)
    float tiltLpL_{0.0f}, tiltLpR_{0.0f};
    float crushHoldL_{0.0f}, crushHoldR_{0.0f};
    float crushEnvL_{0.0f}, crushEnvR_{0.0f}, crushEnvA_{0.99f};
    int crushCounter_{0};
    float crushLpB0_{0.0f}, crushLpB1_{0.0f}, crushLpB2_{0.0f}, crushLpA1_{0.0f}, crushLpA2_{0.0f};
    float crushLpZL1_{0.0f}, crushLpZL2_{0.0f}, crushLpZR1_{0.0f}, crushLpZR2_{0.0f};
    abd::synth::LinearSmoother<float> gainSmoother_{1.661f};
    abd::synth::LinearSmoother<float> panSmoother_{0.0f};
    Sys1mDelayReverb delayReverb_;
};

static_assert(abd::dsp::BlockProcessorNode<Sys1mAmpFx>);

} // namespace abd::sys1m::dsp
