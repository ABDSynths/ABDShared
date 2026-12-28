#include "OSC1.h"
#include <algorithm>
#include <cmath>
#include "DmDSPHelpers.h"

namespace ABD
{
OSC1::OSC1() {}

void OSC1::prepare(double sampleRate)
{
    const double sr = DSP::validateSampleRate(sampleRate);
    currentSampleRate = static_cast<abd::synth::PhaseReal>(sr);
    phase = static_cast<abd::synth::PhaseReal>(0.0);
    phaseInc = static_cast<abd::synth::PhaseReal>(0.0);
    wrappedThisSample = false;
    currentPwmDuty = 0.5f;
    pwmSlewCoeff = DSP::slewCoeffFromTimeConstant(DSP::kPwmSlewTauSec, sr);
}

void OSC1::setFrequency(double hz)
{
    if (!std::isfinite(hz))
        return;
    using PR = abd::synth::PhaseReal;
    const PR maxHz = (currentSampleRate > static_cast<PR>(0.0)) ? (currentSampleRate * static_cast<PR>(0.49))
                                                                : static_cast<PR>(21600.0);
    baseFrequency = std::clamp(static_cast<PR>(hz), static_cast<PR>(0.1), maxHz);
}

void OSC1::setModulationValue(int destination, float value)
{
    if (!std::isfinite(value))
        return;

    if (destination == kPitchMod)
    {
        pitchModValue = std::clamp(value, -120.0f, 120.0f);
    }
    else if (destination == kPWM)
    {
        pwmModValue = std::clamp(value, 0.0f, 1.0f);
    }
}

void OSC1::setSawActive(bool active)
{
    sawActive = active;
}

void OSC1::setSquareActive(bool active)
{
    squareActive = active;
}

float OSC1::nextSample()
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
    wrappedThisSample = (phase >= static_cast<PR>(1.0));
    if (wrappedThisSample || phase < static_cast<PR>(0.0))
        phase -= std::floor(phase);

    phaseInc = dt;

    float outSample = 0.0f;
    const float blepDt = static_cast<float>(dt);

    // --- Sawtooth with curvature + PolyBLEP ---
    // Hardware DeepMind 12 DCO: Saw ramps downwards (+1 -> -1) across phase [0, 1).
    // Summed with Square (+1 on [0, 0.5), -1 on [0.5, 1)), both waveforms reinforce
    // constructively without destructive phase cancellation.
    if (sawActive)
    {
        float pos = DSP::sawCurvature(static_cast<float>(phase), sawCurve);
        float saw = 1.0f - 2.0f * pos;

        // PolyBLEP correction at phase wrap (ramp-down jumps from -1 to +1, rising step = +2)
        saw += DSP::polyBlep2(static_cast<float>(phase), blepDt);

        outSample += saw;
    }

    // --- Pulse with PWM + slew limiting + PolyBLEP at both edges ---
    if (squareActive)
    {
        // DeepMind 12 Hardware Architecture (Manual Section 8.3.2):
        // In Manual PWM mode, fader=0 corresponds to 50.0% duty cycle (symmetrical square).
        // Raising the fader narrows the pulse width (duty cycle drops from 50% towards 0%),
        // reaching ~27.4% at fader 128 (midpoint), and at byte 255 (pwmModValue >= 0.996f),
        // the comparator threshold exceeds the ramp peak and the pulse collapses completely
        // to DC (0 AC output).
        float targetDuty = 0.5f - pwmModValue * 0.445f;
        if (pwmModValue >= 0.996f)
            targetDuty = 0.0f;
        else
            targetDuty = std::clamp(targetDuty, 0.055f, 0.50f);

        // Slew limit to smooth PWM transitions (prevents clicks)
        // SR-normalized coefficient: same physical response at any sample rate
        currentPwmDuty = DSP::slewLimit(currentPwmDuty, targetDuty, pwmSlewCoeff);

        if (currentPwmDuty <= 0.005f || currentPwmDuty >= 0.995f)
        {
            // Collapsed pulse (DC coupled out by analog high-pass / blocking caps -> 0 AC)
        }
        else
        {
            // Bipolar pulse wave (DC centered)
            float pulse = (phase < currentPwmDuty) ? 1.0f : -1.0f;

            // PolyBLEP correction at phase wrap — RISING edge (-1 → +1)
            pulse += DSP::polyBlep2(static_cast<float>(phase), blepDt);

            // PolyBLEP correction at duty cycle edge — FALLING edge (+1 → -1), so subtract
            float distFromEdge = static_cast<float>(phase) - currentPwmDuty;
            if (distFromEdge < 0.0f)
                distFromEdge += 1.0f;
            pulse -= DSP::polyBlep2(distFromEdge, blepDt);

            // Hardware DCO1 Pulse weighting: The analog mixing resistor scales the DCO1 pulse
            // to match the Saw RMS energy (0.60x linear gain, ~-4.4 dB relative to full rail).
            outSample += pulse * 0.60f;
        }
    }

    // In the DeepMind 12 analog summing bus, activating both Saw and Square
    // connects both DCO1 waveform outputs additively into the OTA filter input
    // without dividing by 2.
    return outSample;
}
}  // namespace ABD
