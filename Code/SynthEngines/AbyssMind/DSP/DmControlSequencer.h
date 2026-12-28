#pragma once
#include "SynthCore/ControlSequencer.h"

#include <algorithm>

namespace ABD
{
/**
 * @brief Contrato hardware DeepMind 12 / AbyssMind para abd::synth::ControlSequencer.
 * Traduce la tabla NRPN de 16 divisores de reloj (LSB 117-154), swing 0..1,
 * modos Key-Loop (0..2), slew y pasos 1..32 sobre el motor canónico aséptico.
 */
class ControlSequencer
{
  public:
    ControlSequencer() noexcept
    {
        core_.setStraightSwing(false);
        core_.setStepQuarters(quartersPerStep(13));  // 1/16 default NRPN
    }

    void prepare(double sampleRate) noexcept
    {
        core_.prepare(sampleRate);
        core_.setStepQuarters(quartersPerStep(clockDivider_));
    }
    void reset() noexcept
    {
        core_.reset();
    }

    void setEnabled(bool on) noexcept
    {
        core_.setEnabled(on);
    }
    /** Tabla NRPN 0..15 del DeepMind 12 (LSB 118). */
    void setClockDivider(int div) noexcept
    {
        clockDivider_ = std::clamp(div, 0, 15);
        core_.setStepQuarters(quartersPerStep(clockDivider_));
    }
    void setLength(int stepCount) noexcept
    {
        core_.setLength(stepCount);
    }
    void setSwing(float swing) noexcept
    {
        core_.setSwing(swing);
    }
    void setKeyLoopMode(int mode) noexcept
    {
        core_.setKeyLoopMode(mode);
    }
    void setSlewRate(float rate) noexcept
    {
        core_.setSlewRate(rate);
    }
    void setSlewModulation(float m) noexcept
    {
        core_.setSlewModulation(m);
    }
    void setStep(int stepOneBased, float bipolar) noexcept
    {
        core_.setStep(stepOneBased, bipolar);
    }
    void setMasterBpm(float bpm) noexcept
    {
        core_.setMasterBpm(bpm);
    }

    float nextSample() noexcept
    {
        return core_.nextSample();
    }
    [[nodiscard]] bool isEnabled() const noexcept
    {
        return core_.isEnabled();
    }
    [[nodiscard]] int getCurrentStep() const noexcept
    {
        return core_.getCurrentStep();
    }

    [[nodiscard]] static float quartersPerStep(int clockDivider) noexcept
    {
        static constexpr float kDeepMindQuarters[16] = {16.0f,
                                                        12.0f,
                                                        8.0f,
                                                        4.0f,
                                                        2.0f,
                                                        1.5f,
                                                        4.0f / 3.0f,
                                                        1.0f,
                                                        0.75f,
                                                        2.0f / 3.0f,
                                                        0.5f,
                                                        0.375f,
                                                        1.0f / 3.0f,
                                                        0.25f,
                                                        3.0f / 16.0f,
                                                        1.0f / 6.0f};
        return kDeepMindQuarters[std::clamp(clockDivider, 0, 15)];
    }

    /** Acceso al núcleo canónico para el modo AbyssMind ampliado. */
    [[nodiscard]] abd::synth::ControlSequencer &core() noexcept
    {
        return core_;
    }
    [[nodiscard]] const abd::synth::ControlSequencer &core() const noexcept
    {
        return core_;
    }

  private:
    abd::synth::ControlSequencer core_ {};
    int clockDivider_ {13};
};

using DeepMindControlSeqAdapter = ControlSequencer;
}  // namespace ABD
