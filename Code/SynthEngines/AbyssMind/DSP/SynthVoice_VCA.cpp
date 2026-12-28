#include <cmath>
#include "SynthVoice.h"

namespace ABD
{

float SynthVoice::processVCASection(float finalFiltered, float velocityValue, const ModulationMatrix &matrix)
{
    (void) matrix;
    float ampLevelMod = getDestMod(ModDestination::kAmpLevel);
    // HW Dst 56 mueve todas las voces; Dst 57 solo las que siguen sostenidas:
    // al entrar en release el hardware deja de aplicar esa ruta.
    if (env1VCA.getCurrentStage() != Envelope::Stage::kRelease)
        ampLevelMod += getDestMod(ModDestination::kAmpLevelActive);
    float vcaEnvelopeValue = modSources[(int) ModSource::kEnv1VCA];

    // VCA Env Depth: escala cuánto afecta la envolvente al nivel
    //   depth=0: sin envolvente (sonido continuo al nivel base)
    //   depth=1: envolvente controla completamente el nivel
    const float vcaEnvDepthMod = getDestMod(ModDestination::kVcaEnvDepth);
    const float effectiveVcaEnvDepth = std::clamp(params.vcaEnvDepth + vcaEnvDepthMod, 0.0f, 1.0f);
    float envScaled = 1.0f - effectiveVcaEnvDepth + effectiveVcaEnvDepth * vcaEnvelopeValue;

    // VCA Velocity Sensitivity: la velocity escala el nivel VCA en dB
    // En el hardware DM12 (medición empírica HIL):
    //   velSens=0: sin efecto de velocity (ganancia unitaria)
    //   velSens=1: rango dinámico analógico de ~52 dB exponencial
    //   attenuation_dB = -52.0f * velSens * (1.0f - velocityValue)
    //   velScale = 2^(attenuation_dB / 6.0206) = fastExp2(-8.637f * velSens * (1.0f - velocityValue))
    const float velScale =
        (params.vcaVelSens > 0.0f)
            ? ABD::DSP::fastExp2(-8.637f * params.vcaVelSens * (1.0f - std::clamp(velocityValue, 0.0f, 1.0f)))
            : 1.0f;

    const float vcaBaseLevel =
        (params.vcaLevel > 0.0f && params.vcaLevel < 1.0f) ? std::pow(params.vcaLevel, 0.77f) : params.vcaLevel;
    float ampLevel = (vcaBaseLevel + ampLevelMod) * envScaled * velScale;
    ampLevel = std::clamp(ampLevel, 0.0f, 1.0f);

    // Exponential smoothing on amp level (SR-normalized coeff, ~1ms at 44.1 kHz)
    // Prevents zipper noise on fast VCA level/velocity/envelope changes
    // Same approach as VCF cutoff smoothing �?" preserves modulation sharpness
    smoothedAmpLevel += (ampLevel - smoothedAmpLevel) * ampSmoothCoeff;
    ampLevel = smoothedAmpLevel;

    // Modo Ballsy / Transparent
    if (params.vcaMode == 1)
    {
        // --- Ballsy: Analog VCA saturation con carácter valve/tube ---
        // Modelo de saturación analógica en una sola etapa:
        //   1. Pre-drive variable según ampLevel
        //   2. Asymmetric bias para armónicos pares (tube warmth)
        //   3. Soft makeup gain para compensar compresión de la saturación
        float drive = (finalFiltered * ampLevel) * (1.0f + ampLevel);
        // Asymmetry: pequeña asimetría proporcional al nivel para armónicos pares
        float asymmetry = drive * 0.04f * ampLevel;
        float shaped = std::tanh(drive + asymmetry);
        // Makeup gain suave: cuando el tanh aplana la señal, la restaurar ligeramente
        float makeup = 1.0f + (1.0f - std::abs(shaped)) * 0.3f * ampLevel;
        return shaped * makeup * stealingFadeGain;
    }

    // --- Transparent: amplificación lineal limpia ---
    return finalFiltered * ampLevel * stealingFadeGain;
}

}  // namespace ABD
