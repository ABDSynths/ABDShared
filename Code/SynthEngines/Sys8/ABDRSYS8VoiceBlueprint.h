#pragma once
#include "Sys8Curves.h"
#include "Sys8EffectsBus.h"
#include "Sys8Patch.h"
#include "Sys8VoiceState.h"

#include <DspCore/DspMath.h>
#include <DspCore/DspSafety.h>
#include <SynthCore/LinearSmoother.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace abd::abdrsys8::plugin
{
class ABDRSYS8VoiceBlueprint
{
public:
    static constexpr int kMaxVoices = 8;

    void prepare(double sr) noexcept
    {
        sr_ = (sr > 1000.0) ? sr : 48000.0;
        for (std::size_t i = 0; i < voices_.size(); ++i)
        {
            voices_[i].prepare(sr_);
            voices_[i].rng = 0x13579BDFu + static_cast<std::uint32_t>(i * 977u);
        }
        fxBus_.prepare(sr_);
        gainSmooth_.reset(sr_, 0.005);
        panSmooth_.reset(sr_, 0.005);
        gainSmooth_.setCurrentAndTargetValue(0.502f);
        panSmooth_.setCurrentAndTargetValue(0.5f);
    }

    void reset() noexcept
    {
        for (auto& v : voices_) v.reset();
        fxBus_.reset();
        pitchBendNorm_ = 0.0f;
        modWheel01_ = 0.0f;
        sustainDown_ = false;
    }

    void setPitchBendNormalized(float norm) noexcept { pitchBendNorm_ = std::clamp(norm, -1.0f, 1.0f); }
    void setPitchBendSemitones(float st, float rangeSt = 2.0f) noexcept
    {
        const float r = std::max(1.0f, rangeSt);
        pitchBendNorm_ = std::clamp(st / r, -1.0f, 1.0f);
    }
    void setModWheel(float mod01) noexcept { modWheel01_ = std::clamp(mod01, 0.0f, 1.0f); }

    void setSustainPedal(bool down) noexcept
    {
        sustainDown_ = down;
        if (!down)
        {
            for (auto& v : voices_)
                if (v.active && v.sustained) { v.sustained = false; v.aStage = 3; v.fStage = 3; }
        }
    }

    void noteOn(int note, float vel, const Sys8Patch& p) noexcept
    {
        const float vClamped = p.velocityOff ? 0.8f : std::clamp(vel, 0.01f, 1.0f);
        if (p.monoMode == 1)
        {
            const bool retrig = !(p.legato && voices_[0].active && voices_[0].aStage != 3);
            triggerVoice(voices_[0], note, vClamped, 0.0f, 0.0f, retrig, p);
            for (std::size_t i = 1; i < voices_.size(); ++i) voices_[i].active = false;
            return;
        }
        if (p.monoMode == 2)
        {
            static constexpr std::array<float, 4> kUniCents { -14.0f, -5.0f, 5.0f, 14.0f };
            static constexpr std::array<float, 4> kUniPan { -0.35f, -0.12f, 0.12f, 0.35f };
            for (std::size_t i = 0; i < 4; ++i)
                triggerVoice(voices_[i], note, vClamped, kUniCents[i], kUniPan[i], true, p);
            for (std::size_t i = 4; i < voices_.size(); ++i) voices_[i].active = false;
            return;
        }
        Sys8Voice* slot = nullptr;
        std::uint64_t oldestAge = ~0ULL;
        for (auto& v : voices_)
        {
            if (!v.active) { slot = &v; break; }
            if (v.age < oldestAge) { oldestAge = v.age; slot = &v; }
        }
        if (slot) triggerVoice(*slot, note, vClamped, 0.0f, 0.0f, true, p);
    }

    void noteOff(int note) noexcept
    {
        for (auto& v : voices_)
        {
            if (v.active && v.note == note)
            {
                if (sustainDown_) v.sustained = true;
                else { v.aStage = 3; v.fStage = 3; }
            }
        }
    }

    void allNotesOff() noexcept
    {
        sustainDown_ = false;
        for (auto& v : voices_) { v.sustained = false; v.aStage = 3; v.fStage = 3; }
    }

    [[nodiscard]] int activeCount() const noexcept
    {
        int n = 0;
        for (const auto& v : voices_) if (v.active) ++n;
        return n;
    }

    bool render(float* outL, float* outR, int numSamples, const Sys8Patch& p) noexcept
    {
        const float sr = static_cast<float>(sr_);
        const float masterDbGain = std::pow(10.0f, (p.partLevelDb + p.outputGainDb) * 0.05f) * (p.boostMode ? 1.25f : 1.0f);
        gainSmooth_.setTargetValue(std::clamp(p.ampLevel * masterDbGain, 0.0f, 4.0f));
        panSmooth_.setTargetValue(std::clamp(p.pan01, 0.0f, 1.0f));
        const float portaCoef = (p.portamentoMs > 5.0f)
            ? std::clamp(1.0f - std::exp(-3.0f / (p.portamentoMs * 0.001f * sr)), 1e-5f, 1.0f) : 1.0f;
        const float pbPitchSt = pitchBendNorm_ * p.bendRangeSt * p.bendSensPitch * (1.0f + 0.5f * static_cast<float>(p.bendGain));
        const float lfoAmpScale = (p.lfoVar >= 2) ? 0.03f : 1.0f; // [M] §6.4: tremolo attenuated in LFO Var 2/3

        bool any = false;
        for (int i = 0; i < numSamples; ++i)
        {
            float sumL = 0.0f, sumR = 0.0f;
            for (std::size_t vi = 0; vi < voices_.size(); ++vi)
            {
                auto& v = voices_[vi];
                if (!v.active) continue;
                any = true;
                v.glideNote += portaCoef * (static_cast<float>(v.note) - v.glideNote);
                const float lfo = detail::stepLfo(v, p, sr);
                const float pEnv = detail::stepAd(v.pEnv, v.pStage, p.pitchEnvAtkMs, p.pitchEnvDecMs, sr);
                const float fEnv = detail::stepAdsr(v.fEnv, v.fStage, p.fltAtkMs, p.fltDecMs, p.fltSus01, p.fltRelMs, sr);
                const float aEnv = detail::stepAdsr(v.aEnv, v.aStage, p.ampAtkMs, p.ampDecMs, p.ampSus01, p.ampRelMs, sr);
                if (v.aStage == 3 && aEnv <= 1e-4f) { v.active = false; v.sustained = false; v.aEnv = 0.0f; continue; }

                const float drift = p.condition01 * (static_cast<float>(vi) - 3.5f) * 1.4f;
                const float modPit = modWheel01_ * p.modSensPitch * 2.0f * lfo;
                const float baseMidi = v.glideNote + static_cast<float>(p.octaveShiftSt + p.transposeSt + p.partOctaveSt + p.partTransposeSt)
                                     + pbPitchSt + pEnv * p.pitchEnvDepthSt + lfo * p.lfoPitch * 2.0f + modPit
                                     + (v.unisonDetuneCents + drift + p.partFineCents) * 0.01f;
                const float freq1 = p.masterTuneHz * abd::dsp::exp2((baseMidi + p.osc1OctaveSt + p.osc1CoarseSt + p.osc1FineCents * 0.01f - 69.0f) / 12.0f);
                const float freq2 = p.masterTuneHz * abd::dsp::exp2((baseMidi + p.osc2OctaveSt + p.osc2CoarseSt + p.osc2FineCents * 0.01f - 69.0f) / 12.0f);
                const float freq3 = p.masterTuneHz * abd::dsp::exp2((baseMidi + p.osc3TuneCents * 0.01f - 69.0f) / 12.0f);

                const float o3 = detail::stepOsc3(v, freq3, p, sr);
                auto modColor = [&](float baseC, int src) noexcept {
                    float m = 0.0f;
                    if (src == 1) m = lfo * 0.45f;
                    else if (src == 2) m = pEnv * 0.6f;
                    else if (src == 3) m = fEnv * 0.6f;
                    else if (src == 4) m = aEnv * 0.6f;
                    else if (src == 5) m = o3 * 0.45f;
                    return std::clamp(baseC + m, 0.0f, 1.0f);
                };

                bool wrap1 = false, wrap2 = false;
                float wFrac1 = 0.0f, wFrac2 = 0.0f, sub1 = 0.0f, sub2 = 0.0f, d1 = 0.0f, d2 = 0.0f;
                const float c1 = modColor(p.osc1Color, p.osc1Mod);
                const float c2 = modColor(p.osc2Color, p.osc2Mod);
                float o2Raw = v.osc2.processSample(freq2, p.osc2Wave, false, c2, 0.0f, wrap2, wFrac2, d1, d2);
                if (p.osc2Var >= 2) o2Raw = detail::applyOscMorph(freq2, c2, p.osc2Wave, p.osc2Var, v.osc2MorphPhase, sr);
                float o1 = v.osc1.processSample(freq1, p.osc1Wave, false, c1, o2Raw * p.osc1CrossMod * 3.2f, wrap1, wFrac1, sub1, sub2);
                if (p.osc1Var >= 2) o1 = detail::applyOscMorph(freq1, c1, p.osc1Wave, p.osc1Var, v.osc1MorphPhase, sr);
                if (p.osc2Sync && wrap1) v.osc2.forceSyncReset(wFrac1);
                const float o2 = p.osc2Ring ? (o1 * o2Raw * 2.45f) : o2Raw;
                const float nz = detail::stepNoise(v, p);
                const float mix = curves::mixerBusSaturate(o1 * p.osc1Lvl + o2 * p.osc2Lvl + o3 * p.osc3Lvl + nz * p.noiseLvl);

                const float fltVel = 1.0f - p.filterVelSens * (1.0f - v.vel);
                const float fltVelDirect = (v.vel - 0.55f) * p.filterVelSens * 3.6f; // [M] §6.5
                const float keySemi = (v.glideNote - 60.0f) * p.filterKey * 0.5f;
                const float modFltOct = (pitchBendNorm_ * p.bendSensFilter + modWheel01_ * p.modSensFilter * lfo) * curves::kModSensFilterOct; // [M] §3.2.1: CC109 = Mod Sens Filter
                const float cutHz = std::clamp(p.cutoffHz * abd::dsp::exp2((fEnv * p.filterEnv * fltVel * 8.2f + fltVelDirect + lfo * p.lfoFilter * 2.5f + modFltOct) + keySemi / 12.0f), 18.0f, 0.44f * sr);
                const float fltOut = detail::processFilterVar(v, mix, cutHz, sr, p);

                const float ampVel = curves::ampVelocityGain(v.vel, p.ampVelSens);
                const float amp = fltOut * aEnv * ampVel * (1.0f + lfo * p.lfoAmp * 0.35f * lfoAmpScale) * 0.94f; // [M] §8.2 base gain
                const float vPan = std::clamp(0.5f + v.panOffset, 0.0f, 1.0f);
                sumL += amp * (1.0f - vPan) * 2.0f;
                sumR += amp * vPan * 2.0f;
            }
            fxBus_.processSample(sumL, sumR, p);
            const float g = gainSmooth_.getNextValue();
            const float pan = panSmooth_.getNextValue();
            outL[i] = abd::dsp::flushDenorm(sumL * g * (1.0f - pan) * 2.0f);
            outR[i] = abd::dsp::flushDenorm(sumR * g * pan * 2.0f);
        }
        return any;
    }

    void renderBypassed(float* outL, float* outR, int numSamples, const Sys8Patch& p) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            float l = 0.0f, r = 0.0f;
            fxBus_.drainBypassed(l, r, p);
            outL[i] = abd::dsp::flushDenorm(l);
            outR[i] = abd::dsp::flushDenorm(r);
        }
    }

private:
    void triggerVoice(Sys8Voice& v, int note, float vel, float detuneCents, float panOff, bool retrig, const Sys8Patch& p) noexcept
    {
        const bool wasActive = v.active;
        v.active = true; v.sustained = false;
        v.note = note; v.vel = vel; v.age = ++ageCounter_;
        v.unisonDetuneCents = detuneCents; v.panOffset = panOff;
        if (retrig)
        {
            v.glideNote = (p.portamentoMs > 5.0f && voices_[0].active) ? v.glideNote : static_cast<float>(note);
            v.pEnv = (p.pitchEnvAtkMs <= 2.0f) ? 1.0f : 0.0f; v.pStage = 1; v.fStage = 1; v.aStage = 1;
            if (!wasActive) { v.aEnv = 0.0f; v.fEnv = 0.0f; }
            if (p.lfoKeyTrig) v.lfoPhase = 0.0f;
            v.lfoFade = (p.lfoFadeMs > 2.0f) ? 0.0f : 1.0f;
            v.osc1.triggerNote(); v.osc2.triggerNote();
        }
    }

    double sr_ { 48000.0 };
    std::uint64_t ageCounter_ { 0 };
    float pitchBendNorm_ { 0.0f }, modWheel01_ { 0.0f };
    bool sustainDown_ { false };
    std::array<Sys8Voice, kMaxVoices> voices_ {};
    Sys8EffectsBus fxBus_ {};
    abd::synth::LinearSmoother<float> gainSmooth_ {};
    abd::synth::LinearSmoother<float> panSmooth_ {};
};
} // namespace abd::abdrsys8::plugin
