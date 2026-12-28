#include <cmath>
#include "SynthVoice.h"
#include "../Core/CalibrationSpec.h"

namespace ABD
{

float SynthVoice::processSample(const ModulationMatrix &matrix,
                                int sampleIndex,
                                const float *globalLfo1,
                                const float *globalLfo2,
                                const float *controlSeqBuffer,
                                const uint8_t *controlSeqTriggerBuffer)
{
    // Immutable calibration for this block (set by SynthEngine per-block)
    static const CalibrationSpec kDefaultCal = CalibrationSpec::factoryDefaults();
    const auto &cal = (calibration != nullptr) ? *calibration : kDefaultCal;

    // Drift modulable por matriz (HW Dst 65/66/67 -> kOscDrift/kParamDrift/kDriftRate).
    // Solo se recalculan los objetivos del DriftEngine cuando cambia el valor
    // efectivo: la matriz se mueve a ritmo de control, no de muestra.
    if (matrix.hasDriftMod())
    {
        const float oscDriftMod = getDestMod(ModDestination::kOscDrift);
        const float paramDriftMod = getDestMod(ModDestination::kParamDrift);
        const float driftRateMod = getDestMod(ModDestination::kDriftRate);
        const float effVoiceDrift = std::clamp(params.voiceDrift + oscDriftMod, 0.0f, 1.0f);
        const float effParamDrift = std::clamp(params.paramDrift + paramDriftMod, 0.0f, 1.0f);
        const float effDriftRate = std::clamp(params.driftRate + driftRateMod, 0.0f, 1.0f);
        if (effVoiceDrift != lastEffVoiceDrift || effParamDrift != lastEffParamDrift
            || effDriftRate != lastEffDriftRate)
        {
            drift.setDriftParams(effVoiceDrift, effParamDrift, effDriftRate);
            lastEffVoiceDrift = effVoiceDrift;
            lastEffParamDrift = effParamDrift;
            lastEffDriftRate = effDriftRate;
        }
    }
    else
    {
        const float effVoiceDrift = std::clamp(params.voiceDrift, 0.0f, 1.0f);
        const float effParamDrift = std::clamp(params.paramDrift, 0.0f, 1.0f);
        const float effDriftRate = std::clamp(params.driftRate, 0.0f, 1.0f);
        if (effVoiceDrift != lastEffVoiceDrift || effParamDrift != lastEffParamDrift
            || effDriftRate != lastEffDriftRate)
        {
            drift.setDriftParams(effVoiceDrift, effParamDrift, effDriftRate);
            lastEffVoiceDrift = effVoiceDrift;
            lastEffParamDrift = effParamDrift;
            lastEffDriftRate = effDriftRate;
        }
    }
    const float effVoiceDrift = lastEffVoiceDrift;

    // 0. Obtener valores de drift analógico para esta muestra (dynamic + static escalado por voiceDrift)
    float driftOsc1 = drift.getOsc1PitchDrift() + staticPitchOffset1 * effVoiceDrift;
    float driftOsc2 = drift.getOsc2PitchDrift() + staticPitchOffset2 * effVoiceDrift;
    float driftCutoff = drift.getVcfCutoffDrift() + staticCutoffOffset * effVoiceDrift;
    float driftResonance = drift.getVcfResonanceDrift() + staticResOffset * effVoiceDrift;

    // 1. Aplicar envTimeDrift y modulaciones de matriz a las envolventes y LFOs antes de avanzar
    const float driftEnvScale =
        1.0f
        + (drift.getEnvTimeDrift() + staticEnvTimeOffset * effVoiceDrift) * cal.transfer.envelopes.driftToTimeScale;

    applySampleModulation(matrix, driftEnvScale);

    // 2. Actualizar envolventes y LFOs (con soporte Mono/Spread y Seq Trigger)
    updateModulationSources(sampleIndex, globalLfo1, globalLfo2, controlSeqBuffer, controlSeqTriggerBuffer);

    if (matrix.hasAnyRoute())
    {
        matrix.evaluateAll(modSources, modDestValues.data());
        modDestDirty = true;
    }
    else if (modDestDirty)
    {
        modDestValues.fill(0.0f);
        modDestDirty = false;
    }

    float velocityValue = modSources[(int) ModSource::kVelocity];

    // Extraer parámetros de calibración para el filtro en un struct común
    FilterCalibrationParams calF;
    calF.vcfMinHz = cal.transfer.vcfCutoff.minHz;
    calF.vcfCurveBase = cal.transfer.vcfCutoff.curveBase;
    calF.keytrackRefHz = cal.transfer.vcfKeytrack.referenceHz;
    calF.keytrackAmountScale = cal.transfer.vcfKeytrack.amountScale;
    calF.pitchBendCutoffScale = cal.transfer.vcfPitchBend.cutoffScale;
    calF.hpfMinHz = cal.transfer.hpf.minHz;
    calF.hpfMaxHz = cal.transfer.hpf.maxHz;
    calF.hpfModScaleHz = cal.transfer.hpf.modScaleHz;
    calF.cutoffDriftScale = cal.voice.cutoffDriftScale;
    calF.resonanceDriftScale = cal.voice.resonanceDriftScale;

    // 3. Oscillator section: pitch modulación, portamento, generación de osciladores
    float freq1, freq2;
    float combinedOsc =
        processOscillatorSection(matrix, sampleIndex, globalLfo1, globalLfo2, driftOsc1, driftOsc2, freq1, freq2);

    float diagSample = 0.0f;
    if (diagnosticTonePoint == 4 || diagnosticTonePoint == 5)
    {
        diagSample =
            std::sin(static_cast<float>(2.0 * 3.14159265358979323846 * diagnosticTonePhase)) * diagnosticToneLevel;
        const double diagDt = std::clamp(static_cast<double>(diagnosticToneFreqHz) * invSampleRate, 0.0, 0.49);
        diagnosticTonePhase += diagDt;
        diagnosticTonePhase -= std::floor(diagnosticTonePhase);
    }

    if (diagnosticTonePoint == 4)  // Pre-Filter (Post-Osc)
        combinedOsc = diagSample;

    // 4. Filter section: VCF + HPF con switching de modelo
    float filtered = processFilterSection(matrix, combinedOsc, freq1, driftCutoff, driftResonance, velocityValue, calF);

    if (diagnosticTonePoint == 5)  // Pre-Amp (Post-Filter)
        filtered = diagSample;

    // 5. VCA section: amplificación final (Transparent / Ballsy)
    return processVCASection(filtered, velocityValue, matrix);
}

void SynthVoice::process(float *outL,
                         float *outR,
                         int startSample,
                         int numSamples,
                         const ModulationMatrix &matrix,
                         const float *engineGlobalLfo1,
                         const float *engineGlobalLfo2,
                         float engineLfo1MonoMode,
                         float engineLfo2MonoMode,
                         const float *controlSeqBuffer,
                         const uint8_t *controlSeqTriggerBuffer)
{
    if (!isActive())
        return;

    // Sincronizar modo Mono/Spread desde el Engine (si se proporcionó)
    if (engineLfo1MonoMode >= 0.0f)
        lfo1MonoMode = engineLfo1MonoMode;
    if (engineLfo2MonoMode >= 0.0f)
        lfo2MonoMode = engineLfo2MonoMode;

    // Sincronizar flags de envolventes y resetear offsets de modulación no activos una vez por bloque
    env1VCA.setLoopMode(params.env1TriggerMode == 3);
    env2VCF.setLoopMode(params.env2TriggerMode == 3);
    env3MOD.setLoopMode(params.env3TriggerMode == 3);

    const bool oneShotMode = (params.triggerMode == 3);
    env1VCA.setBypassSustain(oneShotMode);
    env2VCF.setBypassSustain(oneShotMode);
    env3MOD.setBypassSustain(oneShotMode);

    if (!matrix.hasLfoMod())
    {
        lfo1.setRateScale(1.0f);
        lfo1.setDelayScale(1.0f);
        lfo1.setSlewScale(1.0f);
        lfo2.setRateScale(1.0f);
        lfo2.setDelayScale(1.0f);
        lfo2.setSlewScale(1.0f);
        lfo1.setShape(params.lfo1Shape);
        lfo2.setShape(params.lfo2Shape);
    }
    if (!matrix.hasEnvSustainMod())
    {
        env1VCA.setSustainOffset(0.0f);
        env2VCF.setSustainOffset(0.0f);
        env3MOD.setSustainOffset(0.0f);
    }
    if (!matrix.hasEnvCurveMod())
    {
        for (auto stage :
             {Envelope::Stage::kAttack, Envelope::Stage::kDecay, Envelope::Stage::kSustain, Envelope::Stage::kRelease})
        {
            env1VCA.setCurveModulation(stage, 0.0f);
            env2VCF.setCurveModulation(stage, 0.0f);
            env3MOD.setCurveModulation(stage, 0.0f);
        }
    }

    if (matrix.hasAnyRoute())
    {
        matrix.evaluateAll(modSources, modDestValues.data());
        modDestDirty = true;
    }
    else if (modDestDirty)
    {
        modDestValues.fill(0.0f);
        modDestDirty = false;
    }

    // Escribir en el buffer estéreo sumando las muestras
    for (int sample = 0; sample < numSamples; ++sample)
    {
        // startSample offsetea el índice de los buffers LFO globales: con render
        // segmentado (sample-accurate MIDI) la voz procesa tramos [startSample, ...),
        // por lo que el índice absoluto es startSample + sample.
        float s = processSample(matrix,
                                startSample + sample,
                                engineGlobalLfo1,
                                engineGlobalLfo2,
                                controlSeqBuffer,
                                controlSeqTriggerBuffer);
        if (!std::isfinite(s))
            s = 0.0f;

        // Panorámica: base desde Unison stacking + modulaciones (kAmpPan y kAmpPanSpread)
        float spreadMod = getDestMod(ModDestination::kAmpPanSpread);
        float effectiveSpread = std::clamp(voicePanSpread + spreadMod, 0.0f, 1.0f);
        float basePan = 0.5f + (unisonPanPosition - 0.5f) * effectiveSpread;
        float panMod = getDestMod(ModDestination::kAmpPan);
        float pan = std::clamp(basePan + panMod, 0.0f, 1.0f);
        // Almacenar pan modulado para el DebugPanel
        lastModPan = pan;

        const float voiceOutput = s * DSP::kVoiceSummingBusGain;
        const int idx = startSample + sample;
        if (outL != nullptr && outR != nullptr)
        {
            outL[idx] += voiceOutput * (1.0f - pan);
            outR[idx] += voiceOutput * pan;
        }
        else if (outL != nullptr)
        {
            outL[idx] += voiceOutput;
        }
    }

    // Si la envolvente VCA terminó (Stage::kIdle), invalidar la nota para liberar la voz
    if (!env1VCA.isActive())
    {
        currentMidiNote = -1;
    }
}

}  // namespace ABD
