#pragma once

#include "SynthCore/ArpeggiatorJuno.h"
#include "SynthCore/CvToControl.h"
#include "SynthCore/MicroTuningTable.h"
#include "SynthCore/MidiClockFollower.h"
#include "SynthCore/MidiEffects/MidiEffects.h"

#include <cmath>
#include <cstdint>

namespace abd::synth::tests
{

template <typename CheckFn>
inline void testSharedUtilitiesSmoke(CheckFn&& check)
{
    abd::synth::CvToControl cv;
    cv.setKeyboardSemitones(0.0);
    const double iLow = cv.timingCurrent();
    cv.setKeyboardSemitones(12.0);
    const double iHigh = cv.timingCurrent();
    check(std::isfinite(iLow) && std::isfinite(iHigh) && iHigh > iLow,
          "CvToControl timingCurrent increases monotonically with pitch");

    abd::synth::ArpeggiatorJuno arp;
    arp.SetSampleRate(48000.0f);
    arp.mEnabled = true;
    check(arp.mEnabled && abd::synth::ArpeggiatorJuno::arpRate(0.5f) > 0.0f,
          "ArpeggiatorJuno prepares and computes RC arpRate");

    abd::synth::MicroTuningTable tuning;
    tuning.reset12Tet();
    check(std::abs(tuning.midiNoteToHz(69.0f) - 440.0f) < 1.0e-3f,
          "MicroTuningTable 12-TET A4 is 440 Hz");
    tuning.setNoteCents(9, 100.0f);
    check(tuning.midiNoteToHz(69.0f) > 460.0f,
          "MicroTuningTable +100 cents raises A4");

    abd::synth::MidiClockFollower clock;
    clock.prepare(48000.0);
    const std::uint64_t step = 1000;
    for (int i = 0; i < 6; ++i)
        clock.handleByte(0xF8u, static_cast<std::uint64_t>(i) * step);
    check(clock.hasLock() && std::abs(clock.estimatedBpm() - 120.0) < 1.0,
          "MidiClockFollower locks to 120 BPM");

    abd::midi_fx::MidiFxChain chain;
    chain.prepare(48000.0);
    check(!chain.isAnyActive(), "MidiFxChain umbrella compiles and starts bypassed");
}

} // namespace abd::synth::tests
