#include <algorithm>
#include <cmath>
#include "DmDSPHelpers.h"
#include "SynthEngine.h"

namespace ABD
{

// Los ocho destinos del bus de fx, en el orden del enum (74-81). Se leen
// del enum en vez de escribir el numero, para que el 74 viva en un sitio.
static ModDestination destinoFxParametros(int hueco)
{
    switch (hueco)
    {
    case 0:
        return ModDestination::kFx1Parameters;
    case 1:
        return ModDestination::kFx2Parameters;
    case 2:
        return ModDestination::kFx3Parameters;
    case 3:
        return ModDestination::kFx4Parameters;
    default:
        return ModDestination::kNone;
    }
}

static ModDestination destinoFxNivel(int hueco)
{
    switch (hueco)
    {
    case 0:
        return ModDestination::kFx1Level;
    case 1:
        return ModDestination::kFx2Level;
    case 2:
        return ModDestination::kFx3Level;
    case 3:
        return ModDestination::kFx4Level;
    default:
        return ModDestination::kNone;
    }
}

void SynthEngine::fillLeadVoiceSources(float *sources) const noexcept
{
    int leadVoiceIdx = lastAllocatedVoiceIndex;
    if (leadVoiceIdx < 0 || leadVoiceIdx >= kNumVoices || !voices[leadVoiceIdx].isActive())
    {
        leadVoiceIdx = -1;
        for (int i = 0; i < kNumVoices; ++i)
        {
            if (voices[i].isActive())
            {
                leadVoiceIdx = i;
                break;
            }
        }
    }

    if (leadVoiceIdx >= 0)
    {
        sources[(int) ModSource::kNoteNumber] =
            (static_cast<float>(voices[leadVoiceIdx].getMidiNote()) - 48.0f) / 12.0f;
        sources[(int) ModSource::kVelocity] = voices[leadVoiceIdx].getVelocity();
        sources[(int) ModSource::kVoiceNumber] = voices[leadVoiceIdx].getVoiceIndexNormalized();
        sources[(int) ModSource::kUniVoice] = voices[leadVoiceIdx].getVoiceIndexNormalized();
        sources[(int) ModSource::kEnv1VCA] = voices[leadVoiceIdx].getEnv1Level();
        sources[(int) ModSource::kEnv2VCF] = voices[leadVoiceIdx].getEnv2Level();
        sources[(int) ModSource::kEnv3MOD] = voices[leadVoiceIdx].getEnv3Level();
    }
}

void SynthEngine::injectBusTone(abd::synth::AudioBlockView &buffer,
                                int numSamples,
                                DiagnosticTonePoint diagPoint,
                                DiagnosticTonePoint targetPoint,
                                float diagFreq,
                                float diagLevel) noexcept
{
    if (diagPoint != targetPoint || sampleRate <= 0.0)
        return;
    const int numCh = buffer.getNumChannels();
    using PR = abd::synth::PhaseReal;
    const PR phaseInc = std::clamp(
        static_cast<PR>(diagFreq) / static_cast<PR>(sampleRate), static_cast<PR>(0.0), static_cast<PR>(0.49));
    for (int s = 0; s < numSamples; ++s)
    {
        const float tone =
            std::sin(static_cast<float>(2.0 * 3.14159265358979323846 * static_cast<double>(testTonePhase_)))
            * diagLevel;
        testTonePhase_ += phaseInc;
        testTonePhase_ -= std::floor(testTonePhase_);
        for (int ch = 0; ch < numCh; ++ch)
            buffer.addSample(ch, s, tone);
    }
}

void SynthEngine::processSubBlockPostVoiceBus(abd::synth::AudioBlockView &buffer,
                                              int numSamples,
                                              DiagnosticTonePoint diagPoint,
                                              float diagFreq,
                                              float diagLevel,
                                              int &outActiveCount)
{
    // 2.5. HPF global post-VCA (hardware: VCF → VCA → SUM → HPF → FX, docs vca.md:38).
    {
        globalHpfMinHz = activeCalibration.transfer.hpf.minHz;
        globalHpfMaxHz = activeCalibration.transfer.hpf.maxHz;
        globalHpfModScaleHz = activeCalibration.transfer.hpf.modScaleHz;

        globalHpf[0].setBassBoostActive(globalHpfBassBoost);
        globalHpf[0].setBassBoostGain(globalHpfBassBoostGain * activeCalibration.transfer.hpf.bassBoostGain);
        globalHpf[1].setBassBoostActive(globalHpfBassBoost);
        globalHpf[1].setBassBoostGain(globalHpfBassBoostGain * activeCalibration.transfer.hpf.bassBoostGain);

        float commonSources[(int) ModSource::kMaxSources] = {};
        commonSources[(int) ModSource::kPitchBend] = currentPitchBend;
        commonSources[(int) ModSource::kModWheel] = currentModWheel;
        commonSources[(int) ModSource::kKeyPressure] = currentAftertouch;
        commonSources[(int) ModSource::kSustainPedal] = currentSustainPedal;
        commonSources[(int) ModSource::kFootController] = currentFootController;
        commonSources[(int) ModSource::kBreathController] = currentBreathController;
        commonSources[(int) ModSource::kExpressionPedal] = currentExpressionPedal;
        commonSources[(int) ModSource::kCC_X] = currentCC_X;
        commonSources[(int) ModSource::kCC_Y] = currentCC_Y;
        commonSources[(int) ModSource::kCC_Z] = currentCC_Z;
        commonSources[(int) ModSource::kLFO1Fade] = globalLfo1.getFadeGain();
        commonSources[(int) ModSource::kLFO2Fade] = globalLfo2.getFadeGain();

        const int numCh = std::min(2, buffer.getNumChannels());
        if (numSamples > 0)
        {
            commonSources[(int) ModSource::kLFO1] = globalLfo1Buffer[0];
            commonSources[(int) ModSource::kLFO2] = globalLfo2Buffer[0];
            commonSources[(int) ModSource::kLFO1Uni] = globalLfo1Buffer[0] * 0.5f + 0.5f;
            commonSources[(int) ModSource::kLFO2Uni] = globalLfo2Buffer[0] * 0.5f + 0.5f;
            commonSources[(int) ModSource::kControlSequencer] = controlSeqBuffer[0];
        }
        fillLeadVoiceSources(commonSources);

        for (int h = 0; h < 4; ++h)
            fxParamMod[h] = modMatrix.getModulationValue(destinoFxParametros(h), commonSources);

        const bool fxLevelModActive[4] = {modMatrix.hasDestination(ModDestination::kFx1Level),
                                          modMatrix.hasDestination(ModDestination::kFx2Level),
                                          modMatrix.hasDestination(ModDestination::kFx3Level),
                                          modMatrix.hasDestination(ModDestination::kFx4Level)};
        const bool anyFxLevelMod =
            fxLevelModActive[0] || fxLevelModActive[1] || fxLevelModActive[2] || fxLevelModActive[3];
        const bool hpfModActive = modMatrix.hasDestination(ModDestination::kFilterHPFCutoff);

        for (int h = 0; h < 4; ++h)
        {
            if (!fxLevelModActive[h] && numSamples > 0)
                std::fill_n(fxLevelMod[h].getRawDataPointer(), numSamples, 0.0f);
        }

        if (!hpfModActive)
        {
            const float fixedHpfCutoffHz = std::clamp(globalHpfCutoffHz, globalHpfMinHz, globalHpfMaxHz);
            if (fixedHpfCutoffHz != lastGlobalHpfCutoffHz)
            {
                for (int ch = 0; ch < numCh; ++ch)
                    globalHpf[ch].setCutoff(fixedHpfCutoffHz);
                lastGlobalHpfCutoffHz = fixedHpfCutoffHz;
            }
        }

        if (anyFxLevelMod || hpfModActive)
        {
            for (int s = 0; s < numSamples; ++s)
            {
                commonSources[(int) ModSource::kLFO1] = globalLfo1Buffer[s];
                commonSources[(int) ModSource::kLFO2] = globalLfo2Buffer[s];
                commonSources[(int) ModSource::kLFO1Uni] = globalLfo1Buffer[s] * 0.5f + 0.5f;
                commonSources[(int) ModSource::kLFO2Uni] = globalLfo2Buffer[s] * 0.5f + 0.5f;
                commonSources[(int) ModSource::kControlSequencer] = controlSeqBuffer[s];

                if (anyFxLevelMod)
                {
                    for (int h = 0; h < 4; ++h)
                        if (fxLevelModActive[h])
                            fxLevelMod[h].set(s, modMatrix.getModulationValue(destinoFxNivel(h), commonSources));
                }

                if (hpfModActive)
                {
                    const float hpfCutoffMod =
                        modMatrix.getModulationValue(ModDestination::kFilterHPFCutoff, commonSources);
                    const float hpfCutoffHz = std::clamp(
                        globalHpfCutoffHz + hpfCutoffMod * globalHpfModScaleHz, globalHpfMinHz, globalHpfMaxHz);
                    if (hpfCutoffHz != lastGlobalHpfCutoffHz)
                    {
                        for (int ch = 0; ch < numCh; ++ch)
                            globalHpf[ch].setCutoff(hpfCutoffHz);
                        lastGlobalHpfCutoffHz = hpfCutoffHz;
                    }
                }
                for (int ch = 0; ch < numCh; ++ch)
                    buffer.getWritePointer(ch)[s] = globalHpf[ch].process(buffer.getSample(ch, s));
            }
        }
        else
        {
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto *chData = buffer.getWritePointer(ch);
                for (int s = 0; s < numSamples; ++s)
                    chData[s] = globalHpf[ch].process(chData[s]);
            }
        }
    }

    // 3. Contar voces activas al cierre del bloque (para el VU Meter de DebugPanel)
    int activeCount = 0;
    for (int i = 0; i < kNumVoices; ++i)
    {
        if (voices[i].isActive())
            activeCount++;
    }
    outActiveCount = activeCount;

    if (activeCount > 0)
        currentPeakLevel = std::max(currentPeakLevel, buffer.getMagnitude(0, numSamples));

    // Point 3: Pre-Effects (Injects after voices/HPF, before FXEngine)
    injectBusTone(buffer, numSamples, diagPoint, DiagnosticTonePoint::PreEffects, diagFreq, diagLevel);

    {
        const int numCh = std::min(2, buffer.getNumChannels());
        if (numCh >= 2)
            preFxScopeTap.writeStereo(
                buffer.getReadPointer(0), buffer.getReadPointer(1), static_cast<size_t>(numSamples));
        else if (numCh == 1)
            preFxScopeTap.writeStereo(
                buffer.getReadPointer(0), buffer.getReadPointer(0), static_cast<size_t>(numSamples));
    }

    // El bus de fx recibe su modulacion ANTES de procesar, y la consume en el mismo `process`.
    for (int h = 0; h < 4; ++h)
        fxEngine.setSlotModulation(h, fxLevelMod[h].getRawDataPointer(), fxParamMod[h], numSamples);

    // Procesar FX Engine (post-voices, pre-master gain)
    fxEngine.process(buffer);

    // Point 2: Pre-Master Volume (Injects after FXEngine, before master gain)
    injectBusTone(buffer, numSamples, diagPoint, DiagnosticTonePoint::PreMasterVolume, diagFreq, diagLevel);
}

}  // namespace ABD
