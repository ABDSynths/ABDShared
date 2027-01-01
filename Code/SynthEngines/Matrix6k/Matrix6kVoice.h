#pragma once
/**
 * @file Matrix6kVoice.h
 * @brief Clean-room 6/12-voice Oberheim Matrix CEM3396 synthesizer voice.
 */

#include <cstdint>

#include "DspCore/DspCem3396Vcf.h"
#include "Matrix6kModulators.h"
#include "Matrix6kPatch.h"
#include "Matrix6kWaveConverter.h"

namespace abd::matrix6k::dsp
{

class Matrix6kVoice
{
public:
    static constexpr int kControlInterval = 8;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    void noteOn(int midiNote, float velocity01, int voiceIdx, const Matrix6kPatch& patch, bool legato,
                float prevGlobalNote = 60.0f, bool hasPrevNote = false) noexcept;
    void noteOff(float relVelocity01) noexcept;
    void killImmediate() noexcept;

    [[nodiscard]] bool isActive() const noexcept;
    [[nodiscard]] bool isGateOn() const noexcept { return mod_.gate > 0.5f; }
    [[nodiscard]] int assignedNote() const noexcept { return midiNote_; }
    [[nodiscard]] std::uint64_t age() const noexcept { return age_; }
    void setPressure(float p01) noexcept { mod_.pressure = p01; }

    void renderBlock(const Matrix6kPatch& patch, const Matrix6kGlobalModState& global,
                     int voiceIdx, int activeVoiceCap, float* outL, float* outR, int numSamples) noexcept;

private:
    void computeControlFrame(const Matrix6kPatch& patch, const Matrix6kGlobalModState& global, int voiceIdx) noexcept;

    Matrix6kWaveConverter converter_ {};
    abd::dsp::Cem3396Vcf filter_ {};
    Matrix6kVoiceModState mod_ {};

    double sampleRate_ { 44100.0 };
    float cvSmoothK_ { 0.02f };
    int midiNote_ { -1 };
    int controlCountdown_ { 0 };
    std::uint64_t age_ { 0 };
    bool active_ { false };

    Matrix6kWaveConverter::Inputs convIn_ {};
    float vcfCutoffHz_ { 20000.0f };
    float vcfResK_ { 0.0f };
    float vcfFmDepth_ { 0.0f };
    float mixGainA_ { 1.0f };
    float targetLogGain_ { 0.0f };
    float targetLinGain_ { 0.0f };
    float smoothLogGain_ { 0.0f };
    float smoothLinGain_ { 0.0f };
    float selfOscKick_ { 0.0f };
};

} // namespace abd::matrix6k::dsp
