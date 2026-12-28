#include <algorithm>
#include <cmath>
#include "DmDSPHelpers.h"
#include "SynthVoice.h"

namespace ABD
{

void SynthVoice::updateModulationSources(int sampleIndex,
                                         const float *globalLfo1,
                                         const float *globalLfo2,
                                         const float *controlSeqBuffer,
                                         const uint8_t *controlSeqTriggerBuffer)
{
    if (controlSeqBuffer != nullptr)
        modSources[(int) ModSource::kControlSequencer] = controlSeqBuffer[sampleIndex];

    // Seq Step trigger para envolventes (modo 4)
    if (controlSeqTriggerBuffer != nullptr && controlSeqTriggerBuffer[sampleIndex] != 0)
    {
        if (params.env1TriggerMode == 4 || params.triggerMode == 4)
            env1VCA.trigger();
        if (params.env2TriggerMode == 4 || params.triggerMode == 4)
            env2VCF.trigger();
        if (params.env3TriggerMode == 4 || params.triggerMode == 4)
            env3MOD.trigger();
    }

    // Arp Sync: si está activo, override del rate del LFO con la división de la tabla de Clock Divide
    if (params.lfo1ArpSync && !(params.lfo1ExtMode && params.lfo1TempoSync))
        lfo1.setRate(lfo1ArpSyncHz);

    // 1. Decidir LFO1: local o global según mono_mode
    //    raw=0 → Poly (LFO local independiente, comportamiento por defecto)
    //    raw=1 → Mono (usa valor del LFO global — misma salida para todas las voces)
    //    raw≥2 → Spread (LFO local con offset de fase inicial fijado en startNote)
    int rawLfo1MM = std::min(255, std::max(0, (int) std::round(lfo1MonoMode * 255.0f)));
    if (rawLfo1MM == 0)
    {
        modSources[(int) ModSource::kLFO1] = lfo1.nextSample();
    }
    else if (rawLfo1MM == 1 && globalLfo1 != nullptr)
    {
        // Mono: usar el valor precalculado del LFO global (mismo para todas las voces)
        modSources[(int) ModSource::kLFO1] = globalLfo1[sampleIndex];
    }
    else
    {
        // Spread: el offset de fase ya se fijó en startNote, solo avanzar
        modSources[(int) ModSource::kLFO1] = lfo1.nextSample();
    }
    modSources[(int) ModSource::kLFO1Uni] =
        params.lfo1Bipolar ? (modSources[(int) ModSource::kLFO1] * 0.5f + 0.5f) : modSources[(int) ModSource::kLFO1];
    modSources[(int) ModSource::kLFO1Fade] = lfo1.getFadeGain();

    // Arp Sync para LFO2 (tabla de Clock Divide, rate propio)
    if (params.lfo2ArpSync && !(params.lfo2ExtMode && params.lfo2TempoSync))
        lfo2.setRate(lfo2ArpSyncHz);

    // 2. Decidir LFO2: mismo esquema que LFO1
    int rawLfo2MM = std::min(255, std::max(0, (int) std::round(lfo2MonoMode * 255.0f)));
    if (rawLfo2MM == 0)
    {
        modSources[(int) ModSource::kLFO2] = lfo2.nextSample();
    }
    else if (rawLfo2MM == 1 && globalLfo2 != nullptr)
    {
        modSources[(int) ModSource::kLFO2] = globalLfo2[sampleIndex];
    }
    else
    {
        modSources[(int) ModSource::kLFO2] = lfo2.nextSample();
    }
    modSources[(int) ModSource::kLFO2Uni] =
        params.lfo2Bipolar ? (modSources[(int) ModSource::kLFO2] * 0.5f + 0.5f) : modSources[(int) ModSource::kLFO2];
    modSources[(int) ModSource::kLFO2Fade] = lfo2.getFadeGain();

    // Detectar zero-crossing de LFOs para re-trigger de envolventes
    // (LFO trigger modes 1=LFO1, 2=LFO2)
    float lfo1Sample = modSources[(int) ModSource::kLFO1];
    float lfo2Sample = modSources[(int) ModSource::kLFO2];
    const float lfo1Thresh = params.lfo1Bipolar ? 0.0f : (0.5f * params.lfo1Depth);
    const float lfo2Thresh = params.lfo2Bipolar ? 0.0f : (0.5f * params.lfo2Depth);
    const bool lfo1Trig = (params.lfo1Depth > 0.0001f) && (prevLfo1Sample < lfo1Thresh && lfo1Sample >= lfo1Thresh);
    const bool lfo2Trig = (params.lfo2Depth > 0.0001f) && (prevLfo2Sample < lfo2Thresh && lfo2Sample >= lfo2Thresh);

    if (lfo1Trig)
    {
        if (params.env1TriggerMode == 1)
            env1VCA.trigger();
        if (params.env2TriggerMode == 1)
            env2VCF.trigger();
        if (params.env3TriggerMode == 1)
            env3MOD.trigger();
    }
    if (lfo2Trig)
    {
        if (params.env1TriggerMode == 2)
            env1VCA.trigger();
        if (params.env2TriggerMode == 2)
            env2VCF.trigger();
        if (params.env3TriggerMode == 2)
            env3MOD.trigger();
    }
    prevLfo1Sample = lfo1Sample;
    prevLfo2Sample = lfo2Sample;

    // 4. Avanzar drift analógico una muestra
    drift.nextSample();

    modSources[(int) ModSource::kEnv1VCA] = env1VCA.nextSample();
    modSources[(int) ModSource::kEnv2VCF] = env2VCF.nextSample();
    modSources[(int) ModSource::kEnv3MOD] = env3MOD.nextSample();
}

void SynthVoice::applySampleModulation(const ModulationMatrix &matrix, float driftEnvScale)
{
    if (matrix.hasLfoMod())
    {
        const float lfo1RateMod = getDestMod(ModDestination::kLfo1Rate);
        const float lfo1DelayMod = getDestMod(ModDestination::kLfo1Delay);
        const float lfo1SlewMod = getDestMod(ModDestination::kLfo1Slew);
        const float lfo2RateMod = getDestMod(ModDestination::kLfo2Rate);
        const float lfo2DelayMod = getDestMod(ModDestination::kLfo2Delay);
        const float lfo2SlewMod = getDestMod(ModDestination::kLfo2Slew);

        lfo1.setRateScale((lfo1RateMod != 0.0f) ? ABD::DSP::fastExp2(lfo1RateMod * 4.0f) : 1.0f);
        lfo1.setDelayScale(std::max(0.01f, 1.0f + lfo1DelayMod));
        lfo1.setSlewScale(std::max(0.0f, 1.0f + lfo1SlewMod));
        lfo2.setRateScale((lfo2RateMod != 0.0f) ? ABD::DSP::fastExp2(lfo2RateMod * 4.0f) : 1.0f);
        lfo2.setDelayScale(std::max(0.01f, 1.0f + lfo2DelayMod));
        lfo2.setSlewScale(std::max(0.0f, 1.0f + lfo2SlewMod));

        // Formas de LFO modulables (HW Dst 4 y 8). El selector es discreto: +1.0 de
        // matriz recorre las formas disponibles (0..6 clásico, 0..7 en modo extendido).
        const long maxShape1 = params.lfo1ExtMode ? 7L : 6L;
        const long maxShape2 = params.lfo2ExtMode ? 7L : 6L;
        const float lfo1ShapeMod = getDestMod(ModDestination::kLfo1Shape);
        lfo1.setShape((int) std::clamp(std::lround((float) params.lfo1Shape + lfo1ShapeMod * 6.0f), 0L, maxShape1));
        const float lfo2ShapeMod = getDestMod(ModDestination::kLfo2Shape);
        lfo2.setShape((int) std::clamp(std::lround((float) params.lfo2Shape + lfo2ShapeMod * 6.0f), 0L, maxShape2));
    }

    if (matrix.hasEnvSustainMod())
    {
        const float allSusMod = getDestMod(ModDestination::kAllSustain);
        env1VCA.setSustainOffset(allSusMod + getDestMod(ModDestination::kEnv1Sustain));
        env2VCF.setSustainOffset(allSusMod + getDestMod(ModDestination::kEnv2Sustain));
        env3MOD.setSustainOffset(allSusMod + getDestMod(ModDestination::kEnv3Sustain));
    }

    if (matrix.hasEnvRateMod())
    {
        const float allEnvRatesMod = getDestMod(ModDestination::kAllEnvRates);
        const float allAttackMod = getDestMod(ModDestination::kAllAttack);
        const float allDecayMod = getDestMod(ModDestination::kAllDecay);
        const float allRelMod = getDestMod(ModDestination::kAllRelease);

        auto stageTimeScale = [&](Envelope::Stage st,
                                  ModDestination kAtt,
                                  ModDestination kDec,
                                  ModDestination kRel,
                                  ModDestination kEnvRates) noexcept -> float
        {
            float timeMod = allEnvRatesMod + getDestMod(kEnvRates);
            if (st == Envelope::Stage::kAttack)
                timeMod += allAttackMod + getDestMod(kAtt);
            else if (st == Envelope::Stage::kDecay)
                timeMod += allDecayMod + getDestMod(kDec);
            else if (st == Envelope::Stage::kRelease)
                timeMod += allRelMod + getDestMod(kRel);
            // En hardware un amount positivo alarga la etapa (menor scale = fase más lenta)
            return (timeMod != 0.0f) ? ABD::DSP::fastExp2(-timeMod * 2.0f) : 1.0f;
        };

        env1VCA.setTimeScale(driftEnvScale
                             * stageTimeScale(env1VCA.getCurrentStage(),
                                              ModDestination::kEnv1Attack,
                                              ModDestination::kEnv1Decay,
                                              ModDestination::kEnv1Release,
                                              ModDestination::kEnv1Rates));
        env2VCF.setTimeScale(driftEnvScale
                             * stageTimeScale(env2VCF.getCurrentStage(),
                                              ModDestination::kEnv2Attack,
                                              ModDestination::kEnv2Decay,
                                              ModDestination::kEnv2Release,
                                              ModDestination::kEnv2Rates));
        env3MOD.setTimeScale(driftEnvScale
                             * stageTimeScale(env3MOD.getCurrentStage(),
                                              ModDestination::kEnv3Attack,
                                              ModDestination::kEnv3Decay,
                                              ModDestination::kEnv3Release,
                                              ModDestination::kEnv3Rates));
    }
    else
    {
        env1VCA.setTimeScale(driftEnvScale);
        env2VCF.setTimeScale(driftEnvScale);
        env3MOD.setTimeScale(driftEnvScale);
    }

    if (matrix.hasEnvCurveMod())
    {
        // Modulación dinámica de curvatura de envolventes (Destinos 29-31 globales y 36-39, 44-47, 52-55 específicos)
        const float env1CurvesMod = getDestMod(ModDestination::kEnv1Curves);
        env1VCA.setCurveModulation(Envelope::Stage::kAttack,
                                   env1CurvesMod + getDestMod(ModDestination::kEnv1AttackCurve));
        env1VCA.setCurveModulation(Envelope::Stage::kDecay,
                                   env1CurvesMod + getDestMod(ModDestination::kEnv1DecayCurve));
        env1VCA.setCurveModulation(Envelope::Stage::kSustain,
                                   env1CurvesMod + getDestMod(ModDestination::kEnv1SustainCurve));
        env1VCA.setCurveModulation(Envelope::Stage::kRelease,
                                   env1CurvesMod + getDestMod(ModDestination::kEnv1ReleaseCurve));

        const float env2CurvesMod = getDestMod(ModDestination::kEnv2Curves);
        env2VCF.setCurveModulation(Envelope::Stage::kAttack,
                                   env2CurvesMod + getDestMod(ModDestination::kEnv2AttackCurve));
        env2VCF.setCurveModulation(Envelope::Stage::kDecay,
                                   env2CurvesMod + getDestMod(ModDestination::kEnv2DecayCurve));
        env2VCF.setCurveModulation(Envelope::Stage::kSustain,
                                   env2CurvesMod + getDestMod(ModDestination::kEnv2SustainCurve));
        env2VCF.setCurveModulation(Envelope::Stage::kRelease,
                                   env2CurvesMod + getDestMod(ModDestination::kEnv2ReleaseCurve));

        const float env3CurvesMod = getDestMod(ModDestination::kEnv3Curves);
        env3MOD.setCurveModulation(Envelope::Stage::kAttack,
                                   env3CurvesMod + getDestMod(ModDestination::kEnv3AttackCurve));
        env3MOD.setCurveModulation(Envelope::Stage::kDecay,
                                   env3CurvesMod + getDestMod(ModDestination::kEnv3DecayCurve));
        env3MOD.setCurveModulation(Envelope::Stage::kSustain,
                                   env3CurvesMod + getDestMod(ModDestination::kEnv3SustainCurve));
        env3MOD.setCurveModulation(Envelope::Stage::kRelease,
                                   env3CurvesMod + getDestMod(ModDestination::kEnv3ReleaseCurve));
    }
}

}  // namespace ABD
