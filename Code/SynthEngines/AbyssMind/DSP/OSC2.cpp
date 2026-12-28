#include "OSC2.h"
#include <algorithm>
#include <cmath>
#include "DmDSPHelpers.h"

namespace ABD
{
OSC2::OSC2() {}

void OSC2::prepare(double sampleRate)
{
    const double sr = DSP::validateSampleRate(sampleRate);
    currentSampleRate = static_cast<abd::synth::PhaseReal>(sr);
    phase = static_cast<abd::synth::PhaseReal>(0.0);
    phaseInc = static_cast<abd::synth::PhaseReal>(0.0);
    currentDuty = 0.5f;
    dutySlewCoeff = DSP::slewCoeffFromTimeConstant(DSP::kDutySlewTauSec, sr);
}

void OSC2::setFrequency(double hz)
{
    if (!std::isfinite(hz))
        return;
    using PR = abd::synth::PhaseReal;
    const PR maxHz = (currentSampleRate > static_cast<PR>(0.0)) ? (currentSampleRate * static_cast<PR>(0.49))
                                                                : static_cast<PR>(21600.0);
    baseFrequency = std::clamp(static_cast<PR>(hz), static_cast<PR>(0.1), maxHz);
}

void OSC2::setModulationValue(int destination, float value)
{
    if (!std::isfinite(value))
        return;

    if (destination == kPitchMod)
    {
        pitchModValue = std::clamp(value, -120.0f, 120.0f);
    }
    else if (destination == kToneMod)
    {
        toneModValue = std::max(0.0f, std::min(value, 1.0f));
    }
}

float OSC2::nextSample()
{
    using PR = abd::synth::PhaseReal;
    if (currentSampleRate <= static_cast<PR>(0.0))
        return 0.0f;

    // --- Phase advance ---
    PR modHz = (pitchModValue == 0.0f)
                   ? baseFrequency
                   : (baseFrequency * static_cast<PR>(DSP::fastExp2(pitchModValue * (1.0f / 12.0f))));
    if (!std::isfinite(modHz))
        modHz = baseFrequency;
    PR dt = std::clamp(modHz / currentSampleRate, static_cast<PR>(0.0), static_cast<PR>(0.49));
    phase += dt;
    if (!std::isfinite(phase))
        phase = static_cast<PR>(0.0);
    if (phase >= static_cast<PR>(1.0) || phase < static_cast<PR>(0.0))
        phase -= std::floor(phase);

    phaseInc = dt;

    // --- OSC2 Tone Mod Waveform Generation ---
    // DeepMind 12 Hardware Architecture:
    // OSC2 generates a square wave where the Tone Mod fader/parameter introduces a symmetrical
    // pulse interruption into each half-cycle:
    //   - First half-cycle [0, 0.5): nominal +1, interrupted by a negative pulse [-1] of width w.
    //   - Second half-cycle [0.5, 1.0): nominal -1, interrupted by a positive pulse [+1] of width w.
    // The interruption is centered within each half-cycle at phase 0.25 and 0.75:
    //   - At Tone Mod = 0% (fader 0): w = 0 (pure symmetrical square wave).
    //   - At Tone Mod = 50% (fader 128): w = 1/6 (interruption width equals 1/3 of the half cycle,
    //     producing 3 equal sub-pulses per cycle; 3rd harmonic peak, hollow metallic timbre).
    //   - At Tone Mod = 100% (fader 255): w = 1/3 (interruption takes up 2/3 of the half cycle).
    // All 6 transition edges are band-limited using 2nd-order PolyBLEP residuals.
    const float blepDt = static_cast<float>(dt);
    const float p = static_cast<float>(phase);

    float outSample = (p < 0.5f) ? 1.0f : -1.0f;

    // PolyBLEP at primary square wave edges:
    // Phase wrap (p=0.0): RISING edge (-1 -> +1)
    outSample += DSP::polyBlep2(p, blepDt);
    // Half cycle (p=0.5): FALLING edge (+1 -> -1)
    float distHalf = p - 0.5f;
    if (distHalf < 0.0f)
        distHalf += 1.0f;
    outSample -= DSP::polyBlep2(distHalf, blepDt);

    // Tone Mod pulse interruptions
    if (toneModValue > 0.005f)
    {
        const float w = toneModValue * (1.0f / 3.0f);
        const float t1 = 0.25f - 0.5f * w;
        const float t2 = 0.25f + 0.5f * w;
        const float t3 = 0.75f - 0.5f * w;
        const float t4 = 0.75f + 0.5f * w;

        // Apply pulse interruption values
        if (p >= t1 && p < t2)
            outSample = -1.0f;
        else if (p >= t3 && p < t4)
            outSample = 1.0f;

        // PolyBLEP band-limiting on interruption edges:
        // Edge 1 (t1): FALLING (+1 -> -1)
        float d1 = p - t1;
        if (d1 < 0.0f)
            d1 += 1.0f;
        outSample -= DSP::polyBlep2(d1, blepDt);

        // Edge 2 (t2): RISING (-1 -> +1)
        float d2 = p - t2;
        if (d2 < 0.0f)
            d2 += 1.0f;
        outSample += DSP::polyBlep2(d2, blepDt);

        // Edge 3 (t3): RISING (-1 -> +1)
        float d3 = p - t3;
        if (d3 < 0.0f)
            d3 += 1.0f;
        outSample += DSP::polyBlep2(d3, blepDt);

        // Edge 4 (t4): FALLING (+1 -> -1)
        float d4 = p - t4;
        if (d4 < 0.0f)
            d4 += 1.0f;
        outSample -= DSP::polyBlep2(d4, blepDt);
    }

    return outSample;
}
}  // namespace ABD
