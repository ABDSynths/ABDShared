#pragma once
// Sys8EffectsBus.h — Dedicated Roland SYSTEM-8 FX bus: Amp Tone, 6 Pedals (OD/DS/MT/FZ/CR/PH),
// 6 Delay/Chorus modes (DLY/PAN/CH1/CH2/FL/DLY+CH), and 6 Reverb modes (AMBI/ROOM/HALL1/2/PLATE/MOD).
// Calibrated to MEASUREMENTS_SYSTEM8.md §7.1-§7.4 ([M] VST2 v1.3.3; pendiente verificacion en hardware).

#include "Sys8Curves.h"
#include "Sys8Patch.h"

#include <DspCore/DspMath.h>
#include <DspCore/DspSafety.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace abd::abdrsys8::plugin
{
class Sys8EffectsBus
{
public:
    static constexpr std::size_t kMaxDly = 98304u;  // > 1.0 s @ 96 kHz
    static constexpr std::size_t kMaxChor = 4096u;
    static constexpr std::size_t kMaxPre = 10240u;  // > 100 ms @ 96 kHz
    static constexpr std::size_t kCombMax = 4096u;
    static constexpr std::size_t kApMax = 1536u;

    void prepare(double sr) noexcept
    {
        sr_ = (sr > 1000.0) ? static_cast<float>(sr) : 48000.0f;
        const float sc = sr_ / 48000.0f;
        static constexpr std::array<int, 4> kBaseL { 1116, 1188, 1277, 1356 };
        static constexpr std::array<int, 4> kBaseR { 1139, 1211, 1300, 1379 };
        static constexpr std::array<int, 2> kBaseAp { 556, 441 };
        for (std::size_t i = 0; i < 4u; ++i)
        {
            combLenL_[i] = std::min<std::size_t>(kCombMax - 1u, static_cast<std::size_t>(kBaseL[i] * sc));
            combLenR_[i] = std::min<std::size_t>(kCombMax - 1u, static_cast<std::size_t>(kBaseR[i] * sc));
        }
        for (std::size_t i = 0; i < 2u; ++i)
            apLen_[i] = std::min<std::size_t>(kApMax - 1u, static_cast<std::size_t>(kBaseAp[i] * sc));
        reset();
    }

    void reset() noexcept
    {
        dlyL_.fill(0.0f); dlyR_.fill(0.0f);
        chorL_.fill(0.0f); chorR_.fill(0.0f);
        preBuf_.fill(0.0f);
        dlyW_ = chorW_ = preW_ = 0u;
        tiltLpL_ = tiltLpR_ = fxLpL_ = fxLpR_ = dlyLpL_ = dlyLpR_ = 0.0f;
        crushHoldL_ = crushHoldR_ = 0.0f; crushCnt_ = 0;
        chorPhase_ = phaserPhase_ = 0.0f;
        vocLpL_ = vocBpL_ = vocLpR_ = vocBpR_ = 0.0f;
        phL_.fill(0.0f); phR_.fill(0.0f);
        for (auto& c : combL_) c.fill(0.0f);
        for (auto& c : combR_) c.fill(0.0f);
        combIdxL_.fill(0u); combIdxR_.fill(0u);
        combDampL_.fill(0.0f); combDampR_.fill(0.0f);
        for (auto& a : apL_) a.fill(0.0f);
        for (auto& a : apR_) a.fill(0.0f);
        apIdx_.fill(0u);
    }

    void processSample(float& l, float& r, const Sys8Patch& p) noexcept
    {
        // 1. [M] §7.1 Amp Tone (CC69)
        const float tiltA = std::clamp(1.0f - std::exp(-6.2831853f * 750.0f / sr_), 0.001f, 0.99f);
        tiltLpL_ = abd::dsp::flushDenorm(tiltLpL_ + tiltA * (l - tiltLpL_));
        tiltLpR_ = abd::dsp::flushDenorm(tiltLpR_ + tiltA * (r - tiltLpR_));
        float loG = 1.0f, hiG = 1.0f;
        curves::ampToneGains(p.ampTone, loG, hiG);
        l = tiltLpL_ * loG + (l - tiltLpL_) * hiG;
        r = tiltLpR_ * loG + (r - tiltLpR_) * hiG;

        // 2. [M] §7.2 Effects Pedal (OD/DS/MT/FZ/CR/PH)
        if (p.fxDepth > 0.01f) applyPedal(l, r, p);

        // 3. [M] §7.3 Delay/Chorus (parallel wet injection)
        if (p.delayLevel > 0.001f) applyDelayChorus(l, r, p);

        // 4. [M] §7.4 Reverb (parallel wet injection)
        if (p.reverbLevel > 0.001f) applyReverb(l, r, p);

        // 5. Optional Vocoder carrier formant/consonant/balance stage (zero impact when vocCarrier == false)
        if (p.vocCarrier) applyVocoderStage(l, r, p);
    }

    void drainBypassed(float& l, float& r, const Sys8Patch& p) noexcept
    {
        if (p.delayLevel > 0.001f) applyDelayChorus(l, r, p);
        if (p.reverbLevel > 0.001f) applyReverb(l, r, p);
    }

private:
    void applyPedal(float& l, float& r, const Sys8Patch& p) noexcept
    {
        const float d = std::clamp(p.fxDepth, 0.0f, 1.0f);
        const float tone01 = std::clamp(0.5f * (p.fxTone + 1.0f), 0.0f, 1.0f);
        if (p.fxType == 4) // CR: zero-gain-inflation sample-rate decimator + bit crush + tone LPF
        {
            const int holdN = 1 + static_cast<int>(d * 16.0f);
            if (++crushCnt_ >= holdN) { crushCnt_ = 0; crushHoldL_ = l; crushHoldR_ = r; }
            const float step = 0.008f + (1.0f - d) * 0.06f;
            float qL = std::round(crushHoldL_ / step) * step;
            float qR = std::round(crushHoldR_ / step) * step;
            const float fc = 600.0f + tone01 * 5400.0f;
            const float a = std::clamp(1.0f - std::exp(-6.2831853f * fc / sr_), 0.01f, 0.99f);
            fxLpL_ = abd::dsp::flushDenorm(fxLpL_ + a * (qL - fxLpL_));
            fxLpR_ = abd::dsp::flushDenorm(fxLpR_ + a * (qR - fxLpR_));
            l += (fxLpL_ - l) * d;
            r += (fxLpR_ - r) * d;
            return;
        }
        if (p.fxType == 5) // PH: 4-stage LFO-swept all-pass phaser (+2.5..3.6 dB wet)
        {
            phaserPhase_ += 0.45f / sr_;
            if (phaserPhase_ >= 1.0f) phaserPhase_ -= 1.0f;
            const float ap = std::clamp(0.35f + 0.30f * abd::dsp::sin(6.2831853f * phaserPhase_) + p.fxTone * 0.18f, 0.08f, 0.88f);
            float yL = l, yR = r;
            for (std::size_t s = 0; s < 4u; ++s)
            {
                const float oL = -ap * yL + phL_[s]; phL_[s] = abd::dsp::flushDenorm(yL + ap * oL); yL = oL;
                const float oR = -ap * yR + phR_[s]; phR_[s] = abd::dsp::flushDenorm(yR + ap * oR); yR = oR;
            }
            const float wet = 0.35f + 0.45f * d;
            l = l + wet * yL;
            r = r + wet * yR;
            return;
        }
        // 0=OD, 1=DS, 2=MT, 3=FZ
        const float lowToneBoost = std::max(0.0f, -p.fxTone);
        const float drive = (p.fxType == 0) ? (1.8f + d * (6.5f + 7.5f * lowToneBoost))
                          : (p.fxType == 1) ? (1.5f + d * (4.5f + 4.5f * lowToneBoost))
                          : (p.fxType == 2) ? (1.8f + d * (6.0f + 5.0f * lowToneBoost))
                                            : (1.6f + d * (4.0f + 4.5f * lowToneBoost));
        const float makeup = (p.fxType == 0) ? (1.0f + d * (0.55f + 1.85f * lowToneBoost))
                           : (p.fxType == 1) ? (1.0f + d * (0.25f + 1.65f * lowToneBoost))
                           : (p.fxType == 2) ? (1.0f + d * (0.55f + 1.90f * lowToneBoost))
                                             : (1.0f + d * (0.05f + 1.15f * lowToneBoost));
        const float fc = (p.fxType == 0) ? (1200.0f + tone01 * 4800.0f)
                       : ((p.fxType == 1 || p.fxType == 3) ? (750.0f + tone01 * 5200.0f) : (600.0f + tone01 * 2800.0f));
        const float a = std::clamp(1.0f - std::exp(-6.2831853f * fc / sr_), 0.01f, 0.99f);
        fxLpL_ = abd::dsp::flushDenorm(fxLpL_ + a * (abd::dsp::tanh(l * drive) - fxLpL_));
        fxLpR_ = abd::dsp::flushDenorm(fxLpR_ + a * (abd::dsp::tanh(r * drive) - fxLpR_));
        l += (fxLpL_ * makeup - l) * d;
        r += (fxLpR_ * makeup - r) * d;
    }

    void applyDelayChorus(float& l, float& r, const Sys8Patch& p) noexcept
    {
        const float lvl = std::clamp(p.delayLevel, 0.0f, 1.0f);
        const int tp = std::clamp(p.delayType, 0, 5);
        chorL_[chorW_] = l; chorR_[chorW_] = r;
        auto readChor = [&](const std::array<float, kMaxChor>& buf, float samp) noexcept {
            const float pos = static_cast<float>(chorW_) + static_cast<float>(kMaxChor) - std::clamp(samp, 1.0f, 2000.0f);
            const std::size_t i0 = static_cast<std::size_t>(pos) % kMaxChor;
            const std::size_t i1 = (i0 + 1u) % kMaxChor;
            const float f = pos - std::floor(pos);
            return buf[i0] + f * (buf[i1] - buf[i0]);
        };
        float chOutL = 0.0f, chOutR = 0.0f;
        if (tp == 2 || tp == 3 || tp == 4 || tp == 5)
        {
            const float rate = (tp == 3) ? 0.95f : ((tp == 4) ? 0.35f : 0.60f);
            chorPhase_ += rate / sr_;
            if (chorPhase_ >= 1.0f) chorPhase_ -= 1.0f;
            const float s0 = abd::dsp::sin(6.2831853f * chorPhase_);
            const float c0 = abd::dsp::sin(6.2831853f * chorPhase_ + 1.5707963f);
            const float baseMs = (tp == 4) ? 2.4f : ((tp == 3) ? 13.0f : 7.5f);
            const float depthMs = (tp == 4) ? 1.8f : ((tp == 3) ? 7.5f : 3.2f);
            const float dSampL = (baseMs + depthMs * s0) * 0.001f * sr_;
            const float dSampR = (tp == 4) ? dSampL : ((baseMs + depthMs * ((tp == 3) ? -s0 : c0)) * 0.001f * sr_);
            chOutL = readChor(chorL_, dSampL);
            chOutR = readChor(chorR_, dSampR);
            if (tp == 4)
            {
                chorL_[chorW_] = abd::dsp::flushDenorm(l + 0.42f * chOutL);
                chorR_[chorW_] = abd::dsp::flushDenorm(r + 0.42f * chOutR);
            }
        }
        chorW_ = (chorW_ + 1u) % kMaxChor;
        if (tp == 2 || tp == 3 || tp == 4) // CH1 / CH2 / FL: zero long tail
        {
            if (tp == 3) { l = l * (1.0f - 0.85f * lvl) + 1.22f * lvl * chOutL; r = r * (1.0f - 0.85f * lvl) - 1.22f * lvl * chOutR; }
            else if (tp == 2) { l = l * (1.0f - 0.15f * lvl) + 1.08f * lvl * chOutL; r = r * (1.0f - 0.15f * lvl) - 0.96f * lvl * chOutR; }
            else { const float wet = 0.65f * lvl; l += wet * chOutL; r += wet * chOutR; }
            return;
        }
        if (p.delayTimeSec <= 0.016f) return; // [M] §7.3 Time=0 -> no tail output
        const std::size_t sampR = std::clamp<std::size_t>(static_cast<std::size_t>(p.delayTimeSec * sr_), 1u, kMaxDly - 1u);
        const std::size_t sampL = (tp == 1) ? std::max<std::size_t>(1u, sampR / 2u) : sampR;
        const float rawL = dlyL_[(dlyW_ + kMaxDly - sampL) % kMaxDly];
        const float rawR = dlyR_[(dlyW_ + kMaxDly - sampR) % kMaxDly];
        const float lpA = std::clamp(1.0f - std::exp(-6.2831853f * std::clamp(p.dlyHiCutHz, 630.0f, 12500.0f) / sr_), 0.01f, 0.99f);
        dlyLpL_ = abd::dsp::flushDenorm(dlyLpL_ + lpA * (rawL - dlyLpL_));
        dlyLpR_ = abd::dsp::flushDenorm(dlyLpR_ + lpA * (rawR - dlyLpR_));
        const float fb = (tp == 1 ? 0.50f : 0.45f) * std::pow(lvl, 0.5f);
        if (tp == 1) // PAN ping-pong
        {
            dlyL_[dlyW_] = abd::dsp::flushDenorm(l + fb * dlyLpR_);
            dlyR_[dlyW_] = abd::dsp::flushDenorm(fb * dlyLpL_);
        }
        else // DLY (mono) or DLY+CH (stereo)
        {
            const float inL = (tp == 5) ? (l + 0.65f * chOutL) : 0.5f * (l + r);
            const float inR = (tp == 5) ? (r - 0.95f * chOutR) : inL;
            dlyL_[dlyW_] = abd::dsp::flushDenorm(inL + fb * dlyLpL_);
            dlyR_[dlyW_] = abd::dsp::flushDenorm(inR + fb * dlyLpR_);
        }
        dlyW_ = (dlyW_ + 1u) % kMaxDly;
        const float wet = (tp == 1 ? 0.95f : (tp == 5 ? 0.72f : 0.52f)) * lvl;
        if (tp == 5) { l = l * (1.0f - 0.12f * lvl) + wet * (rawL + 1.05f * chOutL); r = r * (1.0f - 0.12f * lvl) + wet * (rawR - 1.15f * chOutR); }
        else if (tp == 1) { l = l * (1.0f - 0.10f * lvl) + 1.45f * lvl * rawL; r = r * (1.0f - 0.18f * lvl) + 1.55f * lvl * rawR; }
        else { l += wet * rawL; r += wet * rawR; }
    }

    void applyReverb(float& l, float& r, const Sys8Patch& p) noexcept
    {
        const float rt60 = curves::reverbRt60Sec(p.reverbType, p.reverbTime);
        const float revLvl = std::clamp(p.reverbLevel, 0.0f, 1.0f);
        const float revDamp = (p.reverbType == 1) ? 0.14f : ((p.reverbType == 0) ? 0.09f : 0.045f);
        const std::size_t preSamp = std::clamp<std::size_t>(
            static_cast<std::size_t>(std::clamp(p.reverbPreDelayMs, 0.0f, 100.0f) * 0.001f * sr_), 0u, kMaxPre - 1u);
        const float monoIn = 0.5f * (l + r);
        const float revIn = (preSamp == 0u) ? monoIn : preBuf_[(preW_ + kMaxPre - preSamp) % kMaxPre];
        preBuf_[preW_] = abd::dsp::flushDenorm(monoIn);
        preW_ = (preW_ + 1u) % kMaxPre;

        float rvL = 0.0f, rvR = 0.0f;
        for (std::size_t c = 0; c < 4u; ++c)
        {
            const std::size_t iL = combIdxL_[c], iR = combIdxR_[c];
            const float yL = combL_[c][iL], yR = combR_[c][iR];
            const float fbL = std::clamp(std::pow(10.0f, -3.0f * (static_cast<float>(combLenL_[c]) / sr_) / rt60), 0.1f, 0.985f);
            const float fbR = std::clamp(std::pow(10.0f, -3.0f * (static_cast<float>(combLenR_[c]) / sr_) / rt60), 0.1f, 0.985f);
            combDampL_[c] = abd::dsp::flushDenorm((1.0f - revDamp) * yL + revDamp * combDampL_[c]);
            combDampR_[c] = abd::dsp::flushDenorm((1.0f - revDamp) * yR + revDamp * combDampR_[c]);
            combL_[c][iL] = abd::dsp::flushDenorm(revIn + fbL * combDampL_[c]);
            combR_[c][iR] = abd::dsp::flushDenorm(revIn + fbR * combDampR_[c]);
            combIdxL_[c] = (iL + 1u) % combLenL_[c];
            combIdxR_[c] = (iR + 1u) % combLenR_[c];
            rvL += yL; rvR += (c & 1u) ? -yR : yR;
        }
        rvL *= 0.25f; rvR *= 0.25f;
        for (std::size_t a = 0; a < 2u; ++a)
        {
            const std::size_t idx = apIdx_[a];
            const float bL = apL_[a][idx], bR = apR_[a][idx];
            apL_[a][idx] = abd::dsp::flushDenorm(rvL + 0.5f * bL);
            apR_[a][idx] = abd::dsp::flushDenorm(rvR + 0.5f * bR);
            rvL = bL - 0.5f * rvL; rvR = bR - 0.5f * rvR;
            apIdx_[a] = (idx + 1u) % apLen_[a];
        }
        const float wet = 0.43f * revLvl;
        l += wet * rvL;
        r += wet * ((p.reverbType == 0 && p.reverbTime > 0.7f) ? -rvR : rvR);
    }

    void applyVocoderStage(float& l, float& r, const Sys8Patch& p) noexcept
    {
        const float fc = 320.0f + p.vocFormant01 * 3080.0f;
        const float f = std::clamp(2.0f * std::sin(3.14159265f * std::min(fc, 0.42f * sr_) / sr_), 0.01f, 0.95f);
        auto stepF = [&](float x, float& lp, float& bp) noexcept {
            const float hp = x - lp - 0.35f * bp;
            bp = abd::dsp::flushDenorm(bp + f * hp); lp = abd::dsp::flushDenorm(lp + f * bp);
            return 1.35f * bp + (0.4f + 0.55f * p.vocConsonantBi) * hp;
        };
        const float vL = stepF(l, vocLpL_, vocBpL_), vR = stepF(r, vocLpR_, vocBpR_);
        const float wet = std::clamp(0.5f * (p.vocBalanceBi + 1.0f), 0.0f, 1.0f);
        l = l * (1.0f - wet) + vL * wet; r = r * (1.0f - wet) + vR * wet;
    }

    float sr_ { 48000.0f };
    std::array<float, kMaxDly> dlyL_ {}, dlyR_ {};
    std::array<float, kMaxChor> chorL_ {}, chorR_ {};
    std::array<float, kMaxPre> preBuf_ {};
    std::size_t dlyW_ { 0u }, chorW_ { 0u }, preW_ { 0u };
    float tiltLpL_ { 0.0f }, tiltLpR_ { 0.0f }, fxLpL_ { 0.0f }, fxLpR_ { 0.0f }, dlyLpL_ { 0.0f }, dlyLpR_ { 0.0f };
    float crushHoldL_ { 0.0f }, crushHoldR_ { 0.0f }, chorPhase_ { 0.0f }, phaserPhase_ { 0.0f };
    float vocLpL_ { 0.0f }, vocBpL_ { 0.0f }, vocLpR_ { 0.0f }, vocBpR_ { 0.0f };
    int crushCnt_ { 0 };
    std::array<float, 4> phL_ {}, phR_ {};
    std::array<std::array<float, kCombMax>, 4> combL_ {}, combR_ {};
    std::array<std::size_t, 4> combIdxL_ {}, combIdxR_ {};
    std::array<std::size_t, 4> combLenL_ { 1116u, 1188u, 1277u, 1356u }, combLenR_ { 1139u, 1211u, 1300u, 1379u };
    std::array<float, 4> combDampL_ {}, combDampR_ {};
    std::array<std::array<float, kApMax>, 2> apL_ {}, apR_ {};
    std::array<std::size_t, 2> apIdx_ {}, apLen_ { 556u, 441u };
};
} // namespace abd::abdrsys8::plugin
