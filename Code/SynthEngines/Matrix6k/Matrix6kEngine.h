#pragma once
/**
 * @file Matrix6kEngine.h
 * @brief Clean-room 6/12-voice Oberheim Matrix-6 / Matrix-1000 / Matrix-6000 DSP engine.
 */

#include <array>
#include <cstdint>

#include "Matrix6kPatch.h"
#include "Matrix6kVoice.h"

namespace abd::matrix6k::dsp
{

class Matrix6kEngine
{
public:
    static constexpr int kMaxChunk = 64;

    void prepare(double sampleRate, int maxBlockSize = 512) noexcept;
    void reset() noexcept;

    void noteOn(int midiNote, float velocity01, const Matrix6kPatch& patch) noexcept;
    void noteOff(int midiNote, float relVelocity01, const Matrix6kPatch& patch) noexcept;
    void allNotesOff() noexcept;
    void setSustainPedal(bool down, const Matrix6kPatch& patch) noexcept;
    void setPitchBend(float normMinus1To1) noexcept { global_.lever1Bend = std::clamp(normMinus1To1, -1.0f, 1.0f); }
    void setModWheel(float norm01) noexcept { global_.lever2ModWheel = std::clamp(norm01, 0.0f, 1.0f); }
    void setBreath(float norm01) noexcept { global_.lever3Breath = std::clamp(norm01, 0.0f, 1.0f); }
    void setPedal1(float norm01) noexcept { global_.pedal1 = std::clamp(norm01, 0.0f, 1.0f); }
    void setAftertouch(float norm01) noexcept;

    [[nodiscard]] bool render(float* outL, float* outR, int numSamples, const Matrix6kPatch& patch) noexcept;
    [[nodiscard]] int activeVoiceCount() const noexcept;
    [[nodiscard]] std::uint32_t activeVoiceMask() const noexcept;

private:
    int allocateVoice(int midiNote, const Matrix6kPatch& patch) noexcept;
    void stepGlobalVibrato(float dt, const Matrix6kPatch& patch) noexcept;

    std::array<Matrix6kVoice, kMatrixMaxVoices> voices_ {};
    std::array<bool, kMatrixMaxVoices> sustained_ {};
    std::array<float, kMaxChunk> mixL_ {};
    std::array<float, kMaxChunk> mixR_ {};

    Matrix6kGlobalModState global_ {};
    double sampleRate_ { 44100.0 };
    int rotateCursor_ { 0 };
    bool sustainDown_ { false };
    float lastMidiNote_ { 60.0f };
    bool hasPlayedNote_ { false };
    float vibPhase_ { 0.0f };
    std::uint16_t vibLfsr_ { 0xCAFEu };
    float vibHeld_ { 0.0f };

    float dcInL_ { 0.0f }, dcOutL_ { 0.0f };
    float dcInR_ { 0.0f }, dcOutR_ { 0.0f };
    float dcCoeff_ { 0.999f };
};

} // namespace abd::matrix6k::dsp
