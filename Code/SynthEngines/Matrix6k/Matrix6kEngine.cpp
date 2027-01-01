#include "Matrix6kEngine.h"

#include <algorithm>
#include <cmath>

#include "DspCore/DspSafety.h"
#include "Matrix6kCurves.h"

namespace abd::matrix6k::dsp
{

void Matrix6kEngine::prepare(double sampleRate, int /*maxBlockSize*/) noexcept
{
    sampleRate_ = std::max(sampleRate, 8000.0);
    dcCoeff_ = 1.0f - (2.0f * 3.14159265f * 5.0f / static_cast<float>(sampleRate_));
    for (auto& v : voices_)
        v.prepare(sampleRate_);
    reset();
}

void Matrix6kEngine::reset() noexcept
{
    for (auto& v : voices_)
        v.reset();
    sustained_.fill(false);
    sustainDown_ = false;
    rotateCursor_ = 0;
    lastMidiNote_ = 60.0f;
    hasPlayedNote_ = false;
    vibPhase_ = 0.0f;
    vibLfsr_ = 0xCAFEu;
    vibHeld_ = 0.0f;
    dcInL_ = dcOutL_ = dcInR_ = dcOutR_ = 0.0f;
}

void Matrix6kEngine::setAftertouch(float norm01) noexcept
{
    const float p = std::clamp(norm01, 0.0f, 1.0f);
    global_.pressure = p;
    for (auto& v : voices_)
        if (v.isActive()) v.setPressure(p);
}

int Matrix6kEngine::allocateVoice(int midiNote, const Matrix6kPatch& patch) noexcept
{
    const int cap = (patch.voiceCount > 0) ? kMatrixMaxVoices : 6;
    if (patch.keyboardMode == 2) // Unison uses voice 0..cap-1 or primary slot
    {
        for (int i = 0; i < cap; ++i)
            if (voices_[static_cast<std::size_t>(i)].assignedNote() == midiNote) return i;
    }

    if (patch.keyboardMode != 1) // Reassign / Rob: reuse same note first
    {
        for (int i = 0; i < cap; ++i)
        {
            const auto& v = voices_[static_cast<std::size_t>(i)];
            if (!v.isActive() && v.assignedNote() == midiNote) return i;
        }
    }

    for (int k = 0; k < cap; ++k)
    {
        const int idx = (rotateCursor_ + k) % cap;
        if (!voices_[static_cast<std::size_t>(idx)].isActive())
        {
            rotateCursor_ = (idx + 1) % cap;
            return idx;
        }
    }

    // Voice stealing: oldest released first, then oldest held
    int bestIdx = 0;
    bool bestReleased = false;
    std::uint64_t oldestAge = 0;
    for (int i = 0; i < cap; ++i)
    {
        const auto& v = voices_[static_cast<std::size_t>(i)];
        const bool released = !v.isGateOn();
        if (i == 0 || (released && !bestReleased) || (released == bestReleased && v.age() > oldestAge))
        {
            bestIdx = i;
            bestReleased = released;
            oldestAge = v.age();
        }
    }
    voices_[static_cast<std::size_t>(bestIdx)].killImmediate();
    rotateCursor_ = (bestIdx + 1) % cap;
    return bestIdx;
}

void Matrix6kEngine::noteOn(int midiNote, float velocity01, const Matrix6kPatch& patch) noexcept
{
    const int n = std::clamp(midiNote, 0, 127);
    const float vel = std::clamp(velocity01, 0.01f, 1.0f);
    const bool anyHeld = (activeVoiceCount() > 0);
    if (patch.keyboardMode == 2) // Unison: stack voices; collapse to one voice per note on chords
    {
        const int cap = (patch.voiceCount > 0) ? kMatrixMaxVoices : 6;
        bool otherHeld = false;
        for (int i = 0; i < cap; ++i)
        {
            const auto& v = voices_[static_cast<std::size_t>(i)];
            if (v.isActive() && v.isGateOn() && v.assignedNote() != n) { otherHeld = true; break; }
        }
        if (!otherHeld)
        {
            for (int i = 0; i < cap; ++i)
            {
                sustained_[static_cast<std::size_t>(i)] = false;
                voices_[static_cast<std::size_t>(i)].noteOn(n, vel, i, patch, anyHeld, lastMidiNote_, hasPlayedNote_);
            }
            lastMidiNote_ = static_cast<float>(n);
            hasPlayedNote_ = true;
            return;
        }
        int kept[128];
        std::fill(kept, kept + 128, -1);
        for (int i = 0; i < cap; ++i)
        {
            auto& v = voices_[static_cast<std::size_t>(i)];
            if (!v.isActive() || !v.isGateOn() || v.assignedNote() == n) continue;
            const int m = v.assignedNote();
            if (kept[m] < 0) kept[m] = i;
            else v.killImmediate();
        }
        const int idx = allocateVoice(n, patch);
        sustained_[static_cast<std::size_t>(idx)] = false;
        voices_[static_cast<std::size_t>(idx)].noteOn(n, vel, idx, patch, anyHeld, lastMidiNote_, hasPlayedNote_);
        lastMidiNote_ = static_cast<float>(n);
        hasPlayedNote_ = true;
        return;
    }
    const int idx = allocateVoice(n, patch);
    sustained_[static_cast<std::size_t>(idx)] = false;
    voices_[static_cast<std::size_t>(idx)].noteOn(n, vel, idx, patch, anyHeld, lastMidiNote_, hasPlayedNote_);
    lastMidiNote_ = static_cast<float>(n);
    hasPlayedNote_ = true;
}

void Matrix6kEngine::noteOff(int midiNote, float relVelocity01, const Matrix6kPatch& patch) noexcept
{
    const int n = std::clamp(midiNote, 0, 127);
    const int cap = (patch.voiceCount > 0) ? kMatrixMaxVoices : 6;
    for (int i = 0; i < cap; ++i)
    {
        auto& v = voices_[static_cast<std::size_t>(i)];
        if (v.isActive() && v.isGateOn() && v.assignedNote() == n)
        {
            if (sustainDown_) sustained_[static_cast<std::size_t>(i)] = true;
            else v.noteOff(relVelocity01);
        }
    }
}

void Matrix6kEngine::allNotesOff() noexcept
{
    sustainDown_ = false;
    sustained_.fill(false);
    for (auto& v : voices_)
        if (v.isActive()) v.noteOff(0.5f);
}

void Matrix6kEngine::setSustainPedal(bool down, const Matrix6kPatch& patch) noexcept
{
    sustainDown_ = down;
    global_.pedal2 = down ? 1.0f : 0.0f;
    if (!down)
    {
        const int cap = (patch.voiceCount > 0) ? kMatrixMaxVoices : 6;
        for (int i = 0; i < cap; ++i)
        {
            if (sustained_[static_cast<std::size_t>(i)])
            {
                sustained_[static_cast<std::size_t>(i)] = false;
                if (voices_[static_cast<std::size_t>(i)].isActive())
                    voices_[static_cast<std::size_t>(i)].noteOff(0.5f);
            }
        }
    }
}

void Matrix6kEngine::stepGlobalVibrato(float dt, const Matrix6kPatch& p) noexcept
{
    const float spd = lfoSpeedToHz(static_cast<float>(p.vibratoSpeed));
    vibPhase_ += spd * dt;
    const bool wrapped = (vibPhase_ >= 1.0f);
    if (wrapped) vibPhase_ -= std::floor(vibPhase_);

    float w = 0.0f;
    if (p.vibratoWave == 0) w = (vibPhase_ < 0.5f) ? (vibPhase_ * 4.0f - 1.0f) : (3.0f - vibPhase_ * 4.0f);
    else if (p.vibratoWave == 1) w = vibPhase_ * 2.0f - 1.0f;
    else if (p.vibratoWave == 2) w = 1.0f - vibPhase_ * 2.0f;
    else if (p.vibratoWave == 3) w = (vibPhase_ < 0.5f) ? 1.0f : 0.0f;
    else
    {
        if (wrapped || p.vibratoWave == 5)
        {
            const std::uint16_t bit = ((vibLfsr_ >> 0) ^ (vibLfsr_ >> 2) ^ (vibLfsr_ >> 3) ^ (vibLfsr_ >> 5)) & 1u;
            vibLfsr_ = static_cast<std::uint16_t>((vibLfsr_ >> 1) | (bit << 15));
            vibHeld_ = (static_cast<float>(vibLfsr_ & 0xFFu) / 127.5f) - 1.0f;
        }
        w = vibHeld_;
    }
    const float amp = std::clamp(static_cast<float>(p.vibratoAmp) / 63.0f
        + global_.lever2ModWheel * (static_cast<float>(p.vibratoModWheel) / 63.0f), 0.0f, 1.0f);
    global_.vibratoOut = w * amp;
}

bool Matrix6kEngine::render(float* outL, float* outR, int numSamples, const Matrix6kPatch& patch) noexcept
{
    if (!outL || !outR || numSamples <= 0) return false;
    const int cap = (patch.voiceCount > 0) ? kMatrixMaxVoices : 6;

    bool anyActive = false;
    for (int i = 0; i < cap; ++i)
        if (voices_[static_cast<std::size_t>(i)].isActive()) { anyActive = true; break; }

    if (!anyActive)
    {
        std::fill_n(outL, numSamples, 0.0f);
        std::fill_n(outR, numSamples, 0.0f);
        return false;
    }

    const float gain = 0.22f * std::clamp(patch.masterVolume, 0.0f, 1.25f);
    int offset = 0;
    while (offset < numSamples)
    {
        const int chunk = std::min(kMaxChunk, numSamples - offset);
        stepGlobalVibrato(static_cast<float>(chunk) / static_cast<float>(sampleRate_), patch);
        std::fill_n(mixL_.data(), chunk, 0.0f);
        std::fill_n(mixR_.data(), chunk, 0.0f);

        for (int v = 0; v < cap; ++v)
            voices_[static_cast<std::size_t>(v)].renderBlock(patch, global_, v, cap, mixL_.data(), mixR_.data(), chunk);

        for (int i = 0; i < chunk; ++i)
        {
            const float inL = mixL_[static_cast<std::size_t>(i)];
            const float inR = mixR_[static_cast<std::size_t>(i)];
            const float yL = abd::dsp::flushDenorm(inL - dcInL_ + dcCoeff_ * dcOutL_);
            const float yR = abd::dsp::flushDenorm(inR - dcInR_ + dcCoeff_ * dcOutR_);
            dcInL_ = inL; dcOutL_ = yL;
            dcInR_ = inR; dcOutR_ = yR;
            outL[offset + i] = abd::dsp::fastTanh(yL * gain);
            outR[offset + i] = abd::dsp::fastTanh(yR * gain);
        }
        offset += chunk;
    }
    return true;
}

int Matrix6kEngine::activeVoiceCount() const noexcept
{
    int count = 0;
    for (const auto& v : voices_)
        if (v.isActive()) ++count;
    return count;
}

std::uint32_t Matrix6kEngine::activeVoiceMask() const noexcept
{
    std::uint32_t mask = 0u;
    for (std::size_t i = 0; i < voices_.size(); ++i)
        if (voices_[i].isActive()) mask |= (1u << i);
    return mask;
}

} // namespace abd::matrix6k::dsp
