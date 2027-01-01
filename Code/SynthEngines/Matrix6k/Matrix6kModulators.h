#pragma once
/**
 * @file Matrix6kModulators.h
 * @brief Clean-room Oberheim Matrix modulators: 3 DADSR envelopes, 2 LFOs, 2 ramps,
 *        5-point tracking generator, portamento, and unified modulation bus summation.
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "Matrix6kCurves.h"
#include "Matrix6kPatch.h"

namespace abd::matrix6k::dsp
{

struct Matrix6kGlobalModState
{
    float vibratoOut { 0.0f };
    float pedal1 { 0.0f };
    float pedal2 { 0.0f };
    float lever1Bend { 0.0f };
    float lever2ModWheel { 0.0f };
    float lever3Breath { 0.0f };
    float pressure { 0.0f };
};

struct Matrix6kEnvState
{
    enum class Stage { Idle, Delay, Attack, Decay, Sustain, Release };
    Stage stage { Stage::Idle };
    float level { 0.0f };
    float delayRemaining { 0.0f };
    float out { 0.0f };
};

struct Matrix6kLfoState
{
    float phase { 0.0f };
    float lastHalf { 0.0f };
    float heldRandom { -1.0f };
    float lagged { 0.0f };
    float out { 0.0f };
    std::uint16_t lfsr { 0xACE1u };
    int randWarmup { 6 };
};

struct Matrix6kRampState
{
    float level { 0.0f };
    bool active { false };
};

struct Matrix6kVoiceModState
{
    std::array<Matrix6kEnvState, 3> env {};
    std::array<Matrix6kLfoState, 2> lfo {};
    std::array<Matrix6kRampState, 2> ramp {};
    float trackOut { 0.0f };
    float glideNote { 60.0f }, glideStartNote { 60.0f };
    float glideSrc { 0.0f };
    float noteHeld { 60.0f };
    float gate { 0.0f };
    float velocity { 0.0f };
    float releaseVelocity { 0.0f };
    float pressure { 0.0f };

    void reset(float defaultNote = 60.0f) noexcept
    {
        env = {};
        lfo = {};
        lfo[0].lfsr = 0xACE1u;
        lfo[1].lfsr = 0xBEEFu;
        lfo[0].heldRandom = -1.0f;
        lfo[1].heldRandom = -1.0f;
        lfo[0].randWarmup = 6;
        lfo[1].randWarmup = 6;
        ramp = {};
        trackOut = 0.0f;
        glideNote = defaultNote;
        glideStartNote = defaultNote;
        noteHeld = defaultNote;
        gate = 0.0f;
    }

    void triggerNote(const Matrix6kPatch& p, float midiNote, float vel01, bool legatoTransition,
                     float prevGlobalNote = 60.0f, bool hasPrevNote = false) noexcept
    {
        const bool wasGateOff = (gate < 0.5f);
        noteHeld = midiNote;
        velocity = std::clamp(vel01, 0.0f, 1.0f);
        gate = 1.0f;
        (void)legatoTransition;
        const bool shouldGlide = (p.portaRate > 0) && (p.lagMode != 0) && hasPrevNote && !p.legato;
        if (!shouldGlide) glideNote = midiNote;
        else if (wasGateOff) glideNote = prevGlobalNote;
        glideStartNote = glideNote;

        for (int i = 0; i < 3; ++i)
        {
            const auto& ep = p.env[static_cast<std::size_t>(i)];
            const bool multi = (ep.trigger & 2) != 0;
            if (wasGateOff || multi)
            {
                auto& es = env[static_cast<std::size_t>(i)];
                if ((ep.trigger & 1) != 0) es.level = 0.0f;
                const float dly = envDelayTimeSec(static_cast<float>(ep.delay));
                es.delayRemaining = (ep.delay > 0) ? dly : 0.0f;
                es.stage = (es.delayRemaining > 0.0f) ? Matrix6kEnvState::Stage::Delay : Matrix6kEnvState::Stage::Attack;
            }
        }
        for (int i = 0; i < 2; ++i)
        {
            const auto& lp = p.lfo[static_cast<std::size_t>(i)];
            if (lp.trigger == 2 || (lp.trigger == 1 && wasGateOff))
                lfo[static_cast<std::size_t>(i)].phase = static_cast<float>(lp.retrigger) / 32.0f;
            const auto& rp = p.ramp[static_cast<std::size_t>(i)];
            if (rp.mode == 1 || (rp.mode == 0 && wasGateOff))
            {
                ramp[static_cast<std::size_t>(i)].level = 0.0f;
                ramp[static_cast<std::size_t>(i)].active = true;
            }
        }
    }

    void releaseNote(float relVel01) noexcept
    {
        releaseVelocity = std::clamp(relVel01, 0.0f, 1.0f);
        gate = 0.0f;
        for (auto& es : env)
            if (es.stage != Matrix6kEnvState::Stage::Idle) es.stage = Matrix6kEnvState::Stage::Release;
    }

    [[nodiscard]] float readSource(int srcId, const Matrix6kGlobalModState& g) const noexcept
    {
        switch (static_cast<ModSource>(srcId))
        {
        case ModSource::Env1: return env[0].out;
        case ModSource::Env2: return env[1].out;
        case ModSource::Env3: return env[2].out;
        case ModSource::Lfo1: return lfo[0].out;
        case ModSource::Lfo2: return lfo[1].out;
        case ModSource::Vibrato: return g.vibratoOut;
        case ModSource::Ramp1: return ramp[0].level;
        case ModSource::Ramp2: return ramp[1].level;
        case ModSource::Keyboard: return std::clamp((noteHeld - 36.0f) / 60.0f, 0.0f, 1.0f);
        case ModSource::Portamento: return glideSrc;
        case ModSource::Tracking: return trackOut;
        case ModSource::Gate: return gate;
        case ModSource::Velocity: return velocity;
        case ModSource::ReleaseVel: return releaseVelocity;
        case ModSource::Pressure: return std::max(pressure, g.pressure);
        case ModSource::Pedal1: return g.pedal1;
        case ModSource::Pedal2: return g.pedal2;
        case ModSource::Lever1: return g.lever1Bend;
        case ModSource::Lever2: return g.lever2ModWheel;
        case ModSource::Lever3: return g.lever3Breath;
        default: return -1.0f; // Off: minimum value (also used by LFO Sampled with source Off)
        }
    }

    template <typename LawFn>
    [[nodiscard]] float sumDestWithLaw(int destId, const Matrix6kPatch& p, const Matrix6kGlobalModState& g, LawFn&& law) const noexcept
    {
        static constexpr std::array<int, kFixedModCount> kFixedSrc {
            4, 5, 4, 5, 1, 15, 13, 2, 13, 13, 13, 7, 8, 13, 3, 15, 15, 9
        };
        static constexpr std::array<int, kFixedModCount> kFixedDst {
            1, 2, 4, 5, 9, 9, 11, 12, 17, 22, 27, 29, 31, 32, 8, 8, 28, 30
        };
        float sum = 0.0f;
        for (int i = 0; i < kFixedModCount; ++i)
        {
            const int amt = p.fixedMods[static_cast<std::size_t>(i)];
            if (amt != 0 && kFixedDst[static_cast<std::size_t>(i)] == destId)
                sum += readSource(kFixedSrc[static_cast<std::size_t>(i)], g) * law(amt);
        }
        for (const auto& m : p.matrix)
        {
            if (m.amount != 0 && m.source > 0 && m.destination == destId)
                sum += readSource(m.source, g) * law(m.amount);
        }
        return sum;
    }

    [[nodiscard]] float sumPitchSemis(int d, const Matrix6kPatch& p, const Matrix6kGlobalModState& g) const noexcept
    { return std::clamp(sumDestWithLaw(d, p, g, modAmountPitchSemis), -36.0f, 36.0f); }
    [[nodiscard]] float sumShapeNorm(int d, const Matrix6kPatch& p, const Matrix6kGlobalModState& g) const noexcept
    { return std::clamp(sumDestWithLaw(d, p, g, modAmountShapeNorm), -2.0f, 2.0f); }
    [[nodiscard]] float sumOtherNorm(int d, const Matrix6kPatch& p, const Matrix6kGlobalModState& g) const noexcept
    { return std::clamp(sumDestWithLaw(d, p, g, modAmountOtherNorm), -1.5f, 1.5f); }
    [[nodiscard]] float sumLevelNorm(int d, const Matrix6kPatch& p, const Matrix6kGlobalModState& g) const noexcept
    { return std::clamp(sumDestWithLaw(d, p, g, [](int a) { return static_cast<float>(a) / 63.0f; }), -1.5f, 1.5f); }
    [[nodiscard]] float sumParamCurve(int d, const Matrix6kPatch& p, const Matrix6kGlobalModState& g) const noexcept
    { return std::clamp(sumDestWithLaw(d, p, g, modAmountParamCurve), -1.5f, 1.5f); }
    [[nodiscard]] float sumLfoSpeedSteps(int d, const Matrix6kPatch& p, const Matrix6kGlobalModState& g) const noexcept
    { return std::clamp(sumDestWithLaw(d, p, g, [](int a) { return static_cast<float>(a); }), -63.0f, 63.0f); }

    void stepControl(float dt, const Matrix6kPatch& p, const Matrix6kGlobalModState& g) noexcept
    {
        const float portaSec = portamentoTimeSec(static_cast<float>(p.portaRate) + sumParamCurve(static_cast<int>(ModDest::PortaRate), p, g) * 63.0f);
        if (p.lagMode == 0 || portaSec <= 1.0e-4f) glideNote = noteHeld;
        else if (p.lagMode >= 2) glideNote += (noteHeld - glideNote) * (1.0f - std::exp(-dt / portaSec));
        else {
            // Time/Lag mode 1 is linear and about 2.3x faster than the exponential time constant.
            const float span = std::max(1.0f, std::fabs(noteHeld - glideStartNote));
            const float maxStep = (span / (portaSec * 0.43f)) * dt;
            glideNote += std::clamp(noteHeld - glideNote, -maxStep, maxStep);
        }
        glideSrc = std::clamp((glideNote - 36.0f) / 60.0f, 0.0f, 1.0f);

        const float trkIn = std::clamp(readSource(p.trackSource, g), 0.0f, 1.0f) * 4.0f;
        const int idx = std::clamp(static_cast<int>(trkIn), 0, 3);
        const float ptA = static_cast<float>(p.trackPoints[static_cast<std::size_t>(idx)]) / 63.0f;
        const float ptB = static_cast<float>(p.trackPoints[static_cast<std::size_t>(idx + 1)]) / 63.0f;
        trackOut = ptA + (ptB - ptA) * (trkIn - static_cast<float>(idx));

        for (int i = 0; i < 2; ++i) {
            auto& r = ramp[static_cast<std::size_t>(i)];
            if (r.active) {
                r.level = std::min(1.0f, r.level + rampRateToPerSec(static_cast<float>(p.ramp[static_cast<std::size_t>(i)].rate)) * dt);
                if (r.level >= 1.0f) r.active = false;
            }
        }

        for (int i = 0; i < 2; ++i) {
            const auto& lp = p.lfo[static_cast<std::size_t>(i)];
            auto& ls = lfo[static_cast<std::size_t>(i)];
            const int spdDst = (i == 0) ? static_cast<int>(ModDest::Lfo1Speed) : static_cast<int>(ModDest::Lfo2Speed);
            const int ampDst = (i == 0) ? static_cast<int>(ModDest::Lfo1Amp) : static_cast<int>(ModDest::Lfo2Amp);
            const float hz = lfoSpeedToHz(static_cast<float>(lp.speed) + sumLfoSpeedSteps(spdDst, p, g));
            const float prevPhase = ls.phase;
            ls.phase += hz * dt;
            const bool wrapped = (ls.phase >= 1.0f);
            if (wrapped) ls.phase -= std::floor(ls.phase);
            ls.lastHalf = (prevPhase < 0.5f && ls.phase >= 0.5f) ? 1.0f : 0.0f;

            float w = 0.0f;
            if (lp.wave == 0) w = (ls.phase < 0.5f) ? (ls.phase * 4.0f - 1.0f) : (3.0f - ls.phase * 4.0f);
            else if (lp.wave == 1) w = ls.phase * 2.0f - 1.0f;
            else if (lp.wave == 2) w = 1.0f - ls.phase * 2.0f;
            else if (lp.wave == 3) w = (ls.phase < 0.5f) ? 1.0f : 0.0f;
            else if (lp.wave == 4 || lp.wave == 5) {
                // wave5 = random step each LFO wrap; wave4 holds minimum for its first cycles.
                if (wrapped) {
                    if (lp.wave == 5 || ls.randWarmup <= 0) {
                        const std::uint16_t bit = ((ls.lfsr >> 0) ^ (ls.lfsr >> 2) ^ (ls.lfsr >> 3) ^ (ls.lfsr >> 5)) & 1u;
                        ls.lfsr = static_cast<std::uint16_t>((ls.lfsr >> 1) | (bit << 15));
                        ls.heldRandom = (static_cast<float>(ls.lfsr & 0xFFu) / 127.5f) - 1.0f;
                    } else {
                        --ls.randWarmup;
                    }
                }
                w = ls.heldRandom;
            } else {
                if (wrapped) ls.heldRandom = readSource(lp.sampleSource, g);
                w = ls.heldRandom;
            }
            if (lp.lag) { ls.lagged += (w - ls.lagged) * (1.0f - std::exp(-dt * hz * 6.0f)); w = ls.lagged; }
            const float amp = std::clamp(static_cast<float>(lp.amplitude) / 63.0f + sumParamCurve(ampDst, p, g), 0.0f, 1.0f);
            ls.out = w * amp;
        }

        for (int i = 0; i < 3; ++i) {
            const auto& ep = p.env[static_cast<std::size_t>(i)];
            auto& es = env[static_cast<std::size_t>(i)];
            const int baseDst = static_cast<int>(ModDest::Env1Delay) + i * 5;
            const float sus = std::clamp(static_cast<float>(ep.sustain) / 63.0f, 0.0f, 1.0f);
            const bool dadr = (ep.mode & 1) != 0;
            const bool freeRun = (ep.mode & 2) != 0;

            if (es.stage == Matrix6kEnvState::Stage::Delay) {
                es.delayRemaining -= dt;
                if (es.delayRemaining <= 0.0f) es.stage = Matrix6kEnvState::Stage::Attack;
            }
            if (es.stage == Matrix6kEnvState::Stage::Attack) {
                const float rAtk = envStageRate(static_cast<float>(ep.attack), sumParamCurve(baseDst + 1, p, g));
                if (rAtk >= 255.5f) { es.level = 1.0f; es.stage = Matrix6kEnvState::Stage::Decay; }
                else {
                    es.level = std::min(1.0f, es.level + dt / envStageTimeSec(rAtk));
                    if (es.level >= 1.0f) es.stage = Matrix6kEnvState::Stage::Decay;
                }
            } else if (es.stage == Matrix6kEnvState::Stage::Decay) {
                const float rDec = envStageRate(static_cast<float>(ep.decay), sumParamCurve(baseDst + 2, p, g));
                es.level += (sus - es.level) * (1.0f - std::exp(-dt / envStageTimeSec(rDec)));
                if (std::fabs(es.level - sus) < 0.002f) {
                    es.level = sus;
                    es.stage = dadr ? Matrix6kEnvState::Stage::Release : (freeRun && gate > 0.5f ? Matrix6kEnvState::Stage::Attack : Matrix6kEnvState::Stage::Sustain);
                }
            } else if (es.stage == Matrix6kEnvState::Stage::Sustain) {
                es.level = sus;
                if (dadr || gate < 0.5f) es.stage = Matrix6kEnvState::Stage::Release;
            } else if (es.stage == Matrix6kEnvState::Stage::Release) {
                const float rRel = envStageRate(static_cast<float>(ep.release), sumParamCurve(baseDst + 3, p, g));
                es.level *= std::exp(-dt / envStageTimeSec(rRel));
                if (es.level < 1.0e-4f) {
                    es.level = 0.0f;
                    es.stage = (freeRun && gate > 0.5f) ? Matrix6kEnvState::Stage::Attack : Matrix6kEnvState::Stage::Idle;
                }
            }
            const float envAmp = std::clamp(static_cast<float>(ep.amplitude) / 63.0f + sumParamCurve(baseDst + 4, p, g), 0.0f, 1.0f);
            es.out = es.level * envAmp;
        }
    }
};

} // namespace abd::matrix6k::dsp
