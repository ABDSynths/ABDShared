#pragma once

#include "DmDSPHelpers.h"
#include "DmOscillator.h"

namespace ABD
{
/**
 * OSC2: Square/Pulse wave with Tone Mod (DeepMind Classic style).
 *
 * Improvements over original:
 *   - PolyBLEP anti-aliasing on both square wave edges
 *   - Slew-limited duty cycle to prevent clicks on Tone Mod changes
 *   - Improved tone modulation: soft saturation replaces naive tanh waveshaping
 */
class OSC2 : public Oscillator
{
  public:
    OSC2();
    ~OSC2() override = default;

    void prepare(double sampleRate) override;
    void setFrequency(double hz) override;
    void setModulationValue(int destination, float value) override;

    float nextSample() override;
    void resetPhase() override
    {
        phase = static_cast<abd::synth::PhaseReal>(0.0);
    }
    void setPhase(abd::synth::PhaseReal newPhase) override
    {
        phase = newPhase - std::floor(newPhase);
    }
    abd::synth::PhaseReal getPhase() const override
    {
        return phase;
    }
    abd::synth::PhaseReal getPhaseInc() const noexcept
    {
        return phaseInc;
    }
    void syncPhase(abd::synth::PhaseReal newPhase) noexcept
    {
        if (!std::isfinite(newPhase))
        {
            phase = static_cast<abd::synth::PhaseReal>(0.0);
            return;
        }
        phase = newPhase - std::floor(newPhase);
    }

  private:
    abd::synth::PhaseReal currentSampleRate = static_cast<abd::synth::PhaseReal>(44100.0);
    abd::synth::PhaseReal baseFrequency = static_cast<abd::synth::PhaseReal>(440.0);
    abd::synth::PhaseReal phase = static_cast<abd::synth::PhaseReal>(0.0);
    abd::synth::PhaseReal phaseInc = static_cast<abd::synth::PhaseReal>(0.0);

    float pitchModValue = 0.0f;
    float toneModValue = 0.0f;
    float currentDuty = 0.5f;    // slew-limited duty cycle
    float dutySlewCoeff = 0.1f;  // per-sample slew coeff, recomputed in prepare() from DAW SR
    // Duty slew time constant in seconds. Legacy per-sample coeff was 0.1 @
    // 44.1 kHz: tau = -1/(ln(1-0.1)·44100) = 0.0002152 s.
    // Defined centrally in DSPHelpers.h as kDutySlewTauSec
    static constexpr float kDutySlewTauSec = DSP::kDutySlewTauSec;
};
}  // namespace ABD
