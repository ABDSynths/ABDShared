#pragma once
#include "SynthCore/GrooveArpeggiator.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace ABD
{
/**
 * @brief Contrato hardware DeepMind 12 / AbyssMind para abd::synth::GrooveArpeggiator.
 * Traduce NRPN 155-164 (11 modos, divisores en Hz, swing 0..1, octavas, patrones 0..64)
 * sobre el motor canónico aséptico de ABDShared::SynthCore.
 */
class Arpeggiator
{
  public:
    using HeldNote = abd::synth::GrooveArpeggiator::HeldNote;
    using NoteEvent = abd::synth::GrooveArpeggiator::NoteEvent;
    using FastRng = abd::synth::GrooveArpeggiator::FastRng;

    Arpeggiator() noexcept
    {
        core_.setAccentAmount(0.0f);
        core_.setStrumMs(0.0f);
        core_.setPatternMaskEnabled(false);
        core_.setKeySync(false);
        initUserPatterns();
    }

    void prepare(double sampleRate) noexcept
    {
        core_.prepare(sampleRate);
    }
    void reset() noexcept
    {
        core_.reset();
    }

    void setEnabled(bool on) noexcept
    {
        core_.setEnabled(on);
    }
    void setMode(int mode) noexcept
    {
        static constexpr abd::synth::GrooveArpMotif kDeepMindMotifs[11] = {
            abd::synth::GrooveArpMotif::Up,             // 0: Up
            abd::synth::GrooveArpMotif::Down,           // 1: Down
            abd::synth::GrooveArpMotif::Alt2Exclusive,  // 2: Up-Down
            abd::synth::GrooveArpMotif::UpInv,          // 3: Up-Inv
            abd::synth::GrooveArpMotif::DownInv,        // 4: Down-Inv
            abd::synth::GrooveArpMotif::UpDownInv,      // 5: Up-Dn-Inv
            abd::synth::GrooveArpMotif::UpAlt,          // 6: Up-Alt
            abd::synth::GrooveArpMotif::DownAlt,        // 7: Down-Alt
            abd::synth::GrooveArpMotif::Random,         // 8: Random
            abd::synth::GrooveArpMotif::AsPlayed,       // 9: As-Played
            abd::synth::GrooveArpMotif::ChordTrigger    // 10: Chord
        };
        modeIndex_ = std::clamp(mode, 0, 10);
        core_.setMotif(kDeepMindMotifs[modeIndex_]);
    }

    void setStepRateHz(float hz) noexcept
    {
        core_.setStepRateHz(std::max(0.01f, hz));
    }
    void setGate(float gate) noexcept
    {
        core_.setGateTime(std::clamp(gate, 0.0f, 1.0f));
    }
    void setHold(bool on) noexcept
    {
        core_.setLatchMode(on ? abd::synth::GrooveLatchMode::HoldAccumulate : abd::synth::GrooveLatchMode::Off);
    }
    void setKeySync(bool on) noexcept
    {
        core_.setKeySync(on);
    }
    void setOctaves(int octaves) noexcept
    {
        core_.setOctaveRange(std::clamp(octaves, 1, 6));
    }
    void setSwing(float swing) noexcept
    {
        core_.setSwingPercent(std::clamp(swing, 0.0f, 1.0f) * 100.0f);
    }
    void setRandomSeed(std::uint32_t s) noexcept
    {
        core_.setRandomSeed(s);
    }

    /** Contrato NRPN 162 (0=None, 1..32=Preset, 33..64=User). */
    void setPatternIndex(int pattern0to64) noexcept
    {
        const int clamped = std::clamp(pattern0to64, 0, 64);
        if (clamped == patternIndex_)
            return;
        patternIndex_ = clamped;
        if (clamped == 0)
        {
            core_.setPatternMaskEnabled(false);
            core_.resetPatternSteps();
            return;
        }
        core_.setPatternMaskEnabled(true);
        core_.setPatternLength(16);
        const std::uint16_t mask = (clamped <= 32) ? kFactoryMasks[clamped - 1] : userPatternMasks_[clamped - 33];
        for (int i = 0; i < 16; ++i)
        {
            abd::synth::GrooveBeatStep step {};
            step.active = ((mask >> i) & 1u) != 0;
            step.gateScale = 1.0f;
            step.velocityScale = 1.0f;
            core_.setStep(i, step);
        }
    }
    [[nodiscard]] int getPatternIndex() const noexcept
    {
        return patternIndex_;
    }

    void setUserPatternMask(int userSlot0to31, std::uint16_t mask) noexcept
    {
        if (userSlot0to31 >= 0 && userSlot0to31 < 32)
        {
            userPatternMasks_[userSlot0to31] = mask;
            if (patternIndex_ == 33 + userSlot0to31)
            {
                patternIndex_ = -1;
                setPatternIndex(33 + userSlot0to31);
            }
        }
    }

    void noteOn(int note, float velocity) noexcept
    {
        core_.noteOn(note, velocity);
    }
    void noteOff(int note) noexcept
    {
        core_.noteOff(note);
    }
    void allNotesOff() noexcept
    {
        core_.allNotesOff();
    }

    [[nodiscard]] bool isActive() const noexcept
    {
        return core_.isActive();
    }
    [[nodiscard]] bool isEnabled() const noexcept
    {
        return core_.isEnabled();
    }
    [[nodiscard]] int getMode() const noexcept
    {
        return modeIndex_;
    }
    [[nodiscard]] int getHeldCount() const noexcept
    {
        return core_.getHeldCount();
    }
    [[nodiscard]] float getGate() const noexcept
    {
        return core_.getGateTime();
    }

    /** Acceso al núcleo extendido para el modo AbyssMind ampliado. */
    [[nodiscard]] abd::synth::GrooveArpeggiator &core() noexcept
    {
        return core_;
    }
    [[nodiscard]] const abd::synth::GrooveArpeggiator &core() const noexcept
    {
        return core_;
    }

    template <typename EventConsumer> void generate(int numSamples, EventConsumer &&consumeEvent)
    {
        core_.generate(numSamples, consumeEvent);
    }

  private:
    static constexpr std::array<std::uint16_t, 32> kFactoryMasks = {
        0xFFFFu, 0x5555u, 0x7777u, 0xEEEEu, 0x9249u, 0xB6B6u, 0xD5D5u, 0xA492u, 0x8888u, 0x4924u, 0x6DB6u,
        0xF5F5u, 0x7D7Du, 0xDB6Du, 0xE7E7u, 0x9999u, 0xB5B5u, 0xD6D6u, 0x7B7Bu, 0xE5E5u, 0xA9A9u, 0x5D5Du,
        0x9D9Du, 0xB7B7u, 0xF7F7u, 0xDFDFu, 0xFEFEu, 0x8A8Au, 0xC6C6u, 0xE2E2u, 0x9A9Au, 0x7373u};

    void initUserPatterns() noexcept
    {
        for (std::size_t i = 0; i < userPatternMasks_.size(); ++i)
            userPatternMasks_[i] = kFactoryMasks[i];
    }

    abd::synth::GrooveArpeggiator core_ {};
    int modeIndex_ {0};
    int patternIndex_ {0};
    std::array<std::uint16_t, 32> userPatternMasks_ {};
};

using DeepMindArpAdapter = Arpeggiator;
using NoteEvent = Arpeggiator::NoteEvent;
using FastRng = Arpeggiator::FastRng;
}  // namespace ABD
