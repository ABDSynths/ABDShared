#pragma once

#include "DspCore/DspCz1.h"
#include "DspCore/DspCz101Filter.h"
#include "DspCore/DspEnvelope.h"
#include "DspCore/DspFilterFamily.h"
#include "DspCore/DspRolandTc6116.h"
#include "DspCore/NeuronVS/NeuronBlockPump.h"

#include <cmath>

namespace
{

template <typename CheckFn>
inline void testDspCoreSharedModules(CheckFn&& check)
{
    static_assert(abd::dsp::IsFilterStage<abd::dsp::RolandTc6116Tvf>::value,
                  "RolandTc6116Tvf must honor IsFilterStage");

    abd::dsp::RolandTc6116Tvf tc;
    tc.prepare(44100.0);
    tc.setCutoff(1200.0);
    tc.setResonance(0.35);
    tc.setMode(abd::dsp::FilterMode::LowPass);
    const double lp = tc.processSample(0.5);
    tc.setMode(abd::dsp::FilterMode::HighPass);
    const double hp = tc.processSample(0.5);
    tc.setMode(abd::dsp::FilterMode::BandPass);
    const double bp = tc.processSample(0.5);
    check(std::isfinite(lp) && std::isfinite(hp) && std::isfinite(bp),
          "RolandTc6116Tvf LP/HP/BP outputs are finite");

    abd::dsp::Envelope8StageData envData;
    check(!envData.isValid && envData.rates[0] > 0.0f && envData.sustain > 0.0f,
          "Envelope8StageData defaults are valid");

    abd::dsp::CzFilterExtendedParams czParams;
    czParams.cutoffHz = 1800.0f;
    czParams.resonance = 0.7f;
    czParams.model = abd::dsp::CzModelType::CZ_101_1000;
    abd::dsp::Cz101FilterVoiceState czState;
    czState.sampleRate = 44100.0;
    abd::dsp::CzMultiCalcCoeffs(44100.0, czParams, czState.coefficients);
    const float czOut = abd::dsp::CzMultiFilterProcess(0.25f, czParams, czState);
    check(czState.coefficients.valid && std::isfinite(czOut),
          "CzMultiFilterProcess produces finite output");

    abd::dsp::neuron::NeuronBlockPump pump;
    pump.prepare(44100.0, 128);
    pump.reset();
    check(abd::dsp::neuron::kNeuronInternalBlockSize == 128,
          "NeuronBlockPump canonical internal block size is 128");
}

} // namespace
