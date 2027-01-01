#include "Matrix6kVoice.h"

#include <algorithm>
#include <cmath>

#include "Matrix6kCurves.h"

namespace abd::matrix6k::dsp
{

void Matrix6kVoice::prepare(double sampleRate) noexcept
{
    sampleRate_ = std::max(sampleRate, 8000.0);
    cvSmoothK_ = 1.0f - std::exp(-1.0f / (0.001f * static_cast<float>(sampleRate_)));
    converter_.prepare(sampleRate_);
    filter_.prepare(sampleRate_);
    reset();
}

void Matrix6kVoice::reset() noexcept
{
    converter_.reset();
    filter_.reset();
    mod_.reset(60.0f);
    midiNote_ = -1;
    controlCountdown_ = 0;
    age_ = 0;
    active_ = false;
    smoothLogGain_ = 0.0f;
    smoothLinGain_ = 0.0f;
}

void Matrix6kVoice::noteOn(int midiNote, float velocity01, int voiceIdx, const Matrix6kPatch& patch, bool legato) noexcept
{
    (void)voiceIdx;
    midiNote_ = std::clamp(midiNote, 0, 127);
    active_ = true;
    controlCountdown_ = 0;
    mod_.triggerNote(patch, static_cast<float>(midiNote_), velocity01, legato);
}

void Matrix6kVoice::noteOff(float relVelocity01) noexcept
{
    mod_.releaseNote(relVelocity01);
}

void Matrix6kVoice::killImmediate() noexcept
{
    mod_.gate = 0.0f;
    for (auto& e : mod_.env)
    {
        e.level = 0.0f;
        e.out = 0.0f;
        e.stage = Matrix6kEnvState::Stage::Idle;
    }
    smoothLogGain_ = 0.0f;
    smoothLinGain_ = 0.0f;
    active_ = false;
    midiNote_ = -1;
}

bool Matrix6kVoice::isActive() const noexcept
{
    return active_;
}

void Matrix6kVoice::computeControlFrame(const Matrix6kPatch& p, const Matrix6kGlobalModState& g, int voiceIdx) noexcept
{
    const float keySemis = std::clamp(mod_.noteHeld - 12.0f, 0.0f, 120.0f);
    const float glideSemis = std::clamp(mod_.glideNote - 12.0f, 0.0f, 120.0f);
    const float bendSemis = g.lever1Bend * static_cast<float>(p.bendRangeSemitones);
    const float vibSemis = g.vibratoOut * 1.5f;
    const float masterTuneSemis = p.masterTuneCents * 0.01f;

    auto computeDcoPitch = [&](int dcoIdx) -> float {
        const bool isDco2 = (dcoIdx == 1);
        const int baseOffset = isDco2 ? p.dco2Freq : p.dco1Freq;
        const int levers = isDco2 ? p.dco2Levers : p.dco1Levers;
        const int keyMode = isDco2 ? p.dco2Keyb : (p.dco1Porta ? 1 : 2);
        const int destId = isDco2 ? static_cast<int>(ModDest::Dco2Freq) : static_cast<int>(ModDest::Dco1Freq);

        float semis = static_cast<float>(baseOffset) + masterTuneSemis;
        if (keyMode == 1 || keyMode == 3) semis += glideSemis;
        else if (keyMode == 2) semis += keySemis;
        if ((levers & 1) != 0) semis += bendSemis;
        if ((levers & 2) != 0) semis += vibSemis;
        if (isDco2)
        {
            semis += dcoDetuneSemitones(p.dco2Detune);
            if (p.keyboardMode == 2)
                semis += ((voiceIdx & 1) ? -1.0f : 1.0f) * (0.04f * static_cast<float>(voiceIdx + 1));
        }
        semis += mod_.sumDest(destId, p, g) * 24.0f;
        return std::clamp(semis, 0.0f, 127.0f);
    };

    const float pitchA = computeDcoPitch(0);
    const float pitchB = computeDcoPitch(1);
    convIn_.periodA = midiNoteToDcoPeriodSec(pitchA);
    convIn_.periodB = midiNoteToDcoPeriodSec(pitchB);
    convIn_.rtctA = (pitchA >= kHighRangeMidiNote) ? kRtCtHighSec : kRtCtLowSec;
    convIn_.rtctB = (pitchB >= kHighRangeMidiNote) ? kRtCtHighSec : kRtCtLowSec;

    convIn_.shapeNormA = std::clamp(static_cast<float>(p.dco1Shape) / 63.0f + mod_.sumDest(static_cast<int>(ModDest::Dco1Shape), p, g), 0.0f, 1.0f);
    convIn_.shapeNormB = std::clamp(static_cast<float>(p.dco2Shape) / 63.0f + mod_.sumDest(static_cast<int>(ModDest::Dco2Shape), p, g), 0.0f, 1.0f);
    convIn_.pwNormA = std::clamp(static_cast<float>(p.dco1Pw) / 63.0f + mod_.sumDest(static_cast<int>(ModDest::Dco1Pw), p, g) * 0.5f, 0.02f, 0.98f);
    convIn_.pwNormB = std::clamp(static_cast<float>(p.dco2Pw) / 63.0f + mod_.sumDest(static_cast<int>(ModDest::Dco2Pw), p, g) * 0.5f, 0.02f, 0.98f);

    convIn_.pulseA = (p.dco1Waves & 1) != 0;
    convIn_.slopedA = (p.dco1Waves & 2) != 0;
    convIn_.pulseB = (p.dco2Waves & 1) != 0;
    convIn_.slopedB = (p.dco2Waves & 2) != 0 || (p.dco2Waves & 4) != 0;
    convIn_.noiseB = (p.dco2Waves & 4) != 0;
    convIn_.syncMode = p.syncMode;

    const float mixNorm = std::clamp(static_cast<float>(p.dcoMix) / 63.0f + mod_.sumDest(static_cast<int>(ModDest::Mix), p, g) * 0.5f, 0.0f, 1.0f);
    mixGainA_ = cemDifferentialBalanceA(mixNorm);

    float vcfCode = static_cast<float>(p.vcfFreq);
    if (p.vcfKeyb == 1 || p.vcfKeyb == 3) vcfCode += glideSemis;
    else if (p.vcfKeyb == 2) vcfCode += keySemis;
    if ((p.vcfLevers & 1) != 0) vcfCode += bendSemis;
    if ((p.vcfLevers & 2) != 0) vcfCode += vibSemis;
    vcfCode += mod_.sumDest(static_cast<int>(ModDest::VcfFreq), p, g) * 63.0f;
    vcfCutoffHz_ = vcfParamToCutoffHz(vcfCode);

    const float resCode = static_cast<float>(p.vcfRes) + mod_.sumDest(static_cast<int>(ModDest::VcfRes), p, g) * 63.0f;
    vcfResK_ = vcfResonanceToK(resCode);
    vcfFmDepth_ = std::clamp(static_cast<float>(p.vcfFm) / 63.0f + mod_.sumDest(static_cast<int>(ModDest::VcfFm), p, g), 0.0f, 1.5f) * 2.0f;

    targetLogGain_ = std::clamp(static_cast<float>(p.vca1Level) / 63.0f + mod_.sumDest(static_cast<int>(ModDest::Vca1), p, g), 0.0f, 1.0f);
    targetLinGain_ = std::clamp(mod_.sumDest(static_cast<int>(ModDest::Vca2), p, g), 0.0f, 1.0f);
}

void Matrix6kVoice::renderBlock(const Matrix6kPatch& patch, const Matrix6kGlobalModState& global,
                                int voiceIdx, int activeVoiceCap, float* outL, float* outR, int numSamples) noexcept
{
    if (!active_) return;
    age_ += static_cast<std::uint64_t>(numSamples);

    const float spreadSign = (voiceIdx & 1) ? 1.0f : -1.0f;
    const float spreadAmt = patch.stereoSpread * (static_cast<float>((voiceIdx / 2) + 1) / static_cast<float>(std::max(1, activeVoiceCap / 2)));
    const float pan = std::clamp(patch.masterPan + spreadSign * spreadAmt * 0.65f, -1.0f, 1.0f);
    const float panL = std::cos((pan + 1.0f) * 0.25f * 3.14159265f);
    const float panR = std::sin((pan + 1.0f) * 0.25f * 3.14159265f);

    const float controlDt = static_cast<float>(kControlInterval) / static_cast<float>(sampleRate_);
    for (int i = 0; i < numSamples; ++i)
    {
        if (controlCountdown_ <= 0)
        {
            mod_.stepControl(controlDt, patch, global);
            computeControlFrame(patch, global, voiceIdx);
            controlCountdown_ = kControlInterval;
        }
        --controlCountdown_;

        float convA = 0.0f, convB = 0.0f, noise = 0.0f;
        converter_.processSample(convIn_, convA, convB, noise);
        const float mix = convA * mixGainA_ + convB * (1.0f - mixGainA_);
        const float filtered = filter_.processSampleFm(mix * 0.5f + noise * 1.0e-4f, vcfCutoffHz_, vcfResK_, convA, vcfFmDepth_);

        smoothLogGain_ += (targetLogGain_ - smoothLogGain_) * cvSmoothK_;
        smoothLinGain_ += (targetLinGain_ - smoothLinGain_) * cvSmoothK_;
        const float gain = cemLogVcaGain(smoothLogGain_) * cemLinVcaGain(smoothLinGain_);
        const float sample = filtered * gain;

        outL[i] += sample * panL;
        outR[i] += sample * panR;
    }

    if (mod_.gate < 0.5f && mod_.env[1].stage == Matrix6kEnvState::Stage::Idle && smoothLinGain_ < 1.0e-4f)
    {
        active_ = false;
        midiNote_ = -1;
    }
}

} // namespace abd::matrix6k::dsp
