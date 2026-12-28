#include "SynthVoice.h"
#include <cmath>
#include "DmDSPHelpers.h"
#include "../Core/CalibrationSpec.h"

namespace ABD
{
SynthVoice::SynthVoice()
{
    std::fill(std::begin(modSources), std::end(modSources), 0.0f);
}

void SynthVoice::prepare(double newSampleRate)
{
    sampleRate = DSP::validateSampleRate(newSampleRate);
    invSampleRate = static_cast<abd::synth::PhaseReal>(1.0 / sampleRate);
    cutoffSmoothCoeff = DSP::slewCoeffFromTimeConstant(DSP::kCutoffSmoothTauSec, sampleRate);
    ampSmoothCoeff = DSP::slewCoeffFromTimeConstant(DSP::kAmpSmoothTauSec, sampleRate);
    osc1.prepare(sampleRate);
    osc2.prepare(sampleRate);
    vcf.prepare(sampleRate);
    moogVcf.prepare(sampleRate);
    korgVcf.prepare(sampleRate);
    lastVcfModel = -1;
    lastMoogSubMode = -1;
    lastKorgSubMode = -1;
    env1VCA.setSampleRate(sampleRate);
    env1VCA.reset();
    env2VCF.setSampleRate(sampleRate);
    env2VCF.reset();
    env3MOD.setSampleRate(sampleRate);
    env3MOD.reset();
    lfo1.setSampleRate(sampleRate);
    lfo1.reset();
    lfo2.setSampleRate(sampleRate);
    lfo2.reset();
    drift.setSampleRate(sampleRate);

    // Free-running DCO initial phase per voice (incoherent unison summing when oscKeyReset == false)
    using PR = abd::synth::PhaseReal;
    const PR p1 = static_cast<PR>(noiseSeed & 0xFFFFu) / static_cast<PR>(65536.0);
    const PR p2 = static_cast<PR>((noiseSeed >> 16) & 0xFFFFu) / static_cast<PR>(65536.0);
    const PR ps = static_cast<PR>(((noiseSeed * 1664525u + 1013904223u) >> 16) & 0xFFFFu) / static_cast<PR>(65536.0);
    osc1.setPhase(p1);
    osc2.setPhase(p2);
    subPhase = ps;
    prevOsc1Phase = osc1.getPhase();
    diagnosticTonePhase = 0.0;
    prevLfo1Sample = 0.0f;
    prevLfo2Sample = 0.0f;
    noiseFilterState = 0.0f;
    noiseFilterState2 = 0.0f;
    smoothedCutoffLvl = params.vcfCutoff;
    smoothedAmpLevel = 0.0f;
    stealingFadeGain = 1.0f;
    portaActive = false;
    currentMidiNote = -1;
    lastMidiNote = -1;
    rootNoteTriggered = -1;
    lastPoleMode = -1;
    lastOversample = -1;
    lastVcfVoicingMode = -1;
    lastSmoothedCutoffLvl = -1.0f;
    lastDiagVcfCutoff = -1.0f;
}

void SynthVoice::setExternalModulation(ModSource source, float value)
{
    int idx = (int) source;
    if (idx >= 0 && idx < (int) ModSource::kMaxSources)
    {
        modSources[idx] = value;
    }
}

void SynthVoice::setDiagnosticToneConfig(int point, float freqHz, float level) noexcept
{
    diagnosticTonePoint = point;
    diagnosticToneFreqHz = freqHz;
    diagnosticToneLevel = level;
}

void SynthVoice::setEnvelopeParameters(int envIdx, float aSec, float dSec, float s01, float rSec) noexcept
{
    if (envIdx == 0)
        env1VCA.setParameters(aSec, dSec, s01, rSec);
    else if (envIdx == 1)
        env2VCF.setParameters(aSec, dSec, s01, rSec);
    else if (envIdx == 2)
        env3MOD.setParameters(aSec, dSec, s01, rSec);
}

void SynthVoice::setLfoParameters(int lfoIdx, float rateHz, int shape) noexcept
{
    if (lfoIdx == 0)
    {
        lfo1.setRate(rateHz);
        lfo1.setShape(shape);
    }
    else if (lfoIdx == 1)
    {
        lfo2.setRate(rateHz);
        lfo2.setShape(shape);
    }
}
}  // namespace ABD
