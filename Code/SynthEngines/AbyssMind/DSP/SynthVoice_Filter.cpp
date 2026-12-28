#include <algorithm>
#include <cmath>
#include "DmDSPHelpers.h"
#include "SynthVoice.h"

namespace ABD
{
namespace
{
// Esquina inferior del VCF, medida en hardware: con cutoff a 0 y resonancia en
// auto-oscilación, el OTA (IR3109) oscila a 21.5 Hz en 4-pole y 2-pole.
static constexpr float kVcfFloorHz = 21.5f;
}  // namespace

float SynthVoice::processFilterSection(const ModulationMatrix &matrix,
                                       float combinedOsc,
                                       float freq1,
                                       float driftCutoff,
                                       float driftResonance,
                                       float velocityValue,
                                       const FilterCalibrationParams &cal)
{
    (void) freq1;
    (void) matrix;

    // 1. Resolver modulación de cutoff VCF
    float vcfCutoffMod = getDestMod(ModDestination::kFilterCutoff);

    float env2Value = modSources[(int) ModSource::kEnv2VCF];

    // VCF Env Velocity Sensitivity: la velocity escala la profundidad del envelope VCF

    // vcfEnvDepth es unipolar en hardware DeepMind 12 (0.0=0%, 1.0=100%);
    // la polaridad la controla el botón INVERT (vcfEnvPolarity: 1=Normal +1, 0=Inverted -1).
    const float signedEnvDepth = std::clamp(params.vcfEnvDepth, 0.0f, 1.0f);
    // Polaridad: Normal=+1, Inverted=−1 (botón INVERT del hardware)
    float polarityScale = (params.vcfEnvPolarity == 1) ? 1.0f : -1.0f;
    float effectiveEnvDepth = signedEnvDepth * polarityScale;
    const float envVelScale = 1.0f - params.vcfEnvVel + params.vcfEnvVel * velocityValue;
    const float combinedEnvDepth = std::clamp(signedEnvDepth * envVelScale, 0.0f, 1.0f);
    float velScaledEnvDepth = combinedEnvDepth * polarityScale;

    // Y LA MATRIZ, QUE SON LOS MANDOS DE ARRIBA POR OTRO CAMINO. El 22 y el 23
    // del manual son la profundidad de la envolvente y la del LFO del filtro,
    // pero pidiendo una ruta de la matriz en vez de tocar el mando: se SUMAN a
    // los mandos y no los sustituyen, asi que un patch que los usa sigue
    // respetando lo que el usuario tiene escrito en el panel.
    //
    // Y LA POLARIDAD TAMBIEN SE APLICA A LA MATRIZ. El boton INVERT del
    // hardware es del control y no del origen: si el usuario le dio la vuelta al
    // mando quiere que la envolvente baje el filtro, y que una ruta de la
    // matriz lo suba seria mover algo que no ha pedido.
    const float envProfMatriz = getDestMod(ModDestination::kFilterEnvDepth) * polarityScale;
    const float velScaledEnvDepthTotal = velScaledEnvDepth + envProfMatriz;

    // VCF Pitch Bend Depth: el pitch bend modula el cutoff
    float pitchBendValue = modSources[(int) ModSource::kPitchBend];
    float pitchBendCutoffMod = pitchBendValue * params.vcfPitchBend * cal.pitchBendCutoffScale;

    float lfoCutoffDepth = params.vcfLfoDepth;
    float lfoValue =
        (params.vcfLfoSelect == 0) ? modSources[(int) ModSource::kLFO1] : modSources[(int) ModSource::kLFO2];

    // Drift analógico del filtro: pequeña fluctuación en cutoff y resonancia
    float cutoffDriftMod = driftCutoff * params.paramDrift * cal.cutoffDriftScale;
    float resonanceDriftMod = driftResonance * params.paramDrift * cal.resonanceDriftScale;

    // LFO depth modulado por Aftertouch y Mod Wheel
    const float at = modSources[(int) ModSource::kKeyPressure];
    const float mw = modSources[(int) ModSource::kModWheel];
    float lfoDepthFromAftertouch = params.vcfAftertouchLfo * (at * at);
    float lfoDepthFromModwheel = params.vcfModwheelLfo * (mw * mw);
    float totalLfoDepth = lfoCutoffDepth + lfoDepthFromAftertouch + lfoDepthFromModwheel;

    // Y el 23, que es el mismo mando de LFO pero desde la matriz.
    totalLfoDepth += getDestMod(ModDestination::kFilterLfoDepth);

    // Mapeo musical logarítmico del Cutoff (calibrado)
    // En el hardware DeepMind 12, el destino de matriz 20 (VCF Frequency) suma su excursión
    // en octavas con pendiente de ~1.5x sobre la curva exponencial del filtro OTA.
    // El fader físico VCF LFO y la matriz modulan el cutoff mediante la curva de respuesta analógica
    // calibrada punto a punto contra hardware físico (evalVcfLfoDepthOctaves).
    // El LFO no entra en unidades lineales de fader: un desplazamiento fijo de nivel recorre
    // un número de octavas distinto según dónde esté el fader (la ley OTA no es
    // lineal) y en el extremo bajo satura contra los raíles. Se aplica después, en
    // octavas, sobre el cutoff ya resuelto.
    const float effectiveLfoDepthOct = evalVcfLfoDepthOctaves(totalLfoDepth);
    const float lfoCutoffOct = lfoValue * effectiveLfoDepthOct;
    // KeyTracking y ModSource::kNoteNumber -> kFilterCutoff operan en octavas tras la tabla OTA
    // (pivote en MIDI 48 = C3; pendiente física medida a KT=255 = 1.294 oct/oct across Cut 72/89/128,
    // R^2 > 0.999 en hardware DM12D). Las fuentes normalizadas de ModDest 17 (Env3, LFO, MW, etc.)
    // suman en espacio lineal de fader/CV antes de la tabla OTA, igual que Env2, tal como se
    // verificó en hardware (Cut=19 + Env3:+88 == Cut=84 + Env3:+56).
    constexpr float kHwKeyTrackMaxOctPerOct = 1.294f;
    const float keyTrackMod = getDestMod(ModDestination::kFilterKeyTrack);
    const float effectiveKeyTrack = std::clamp(params.vcfKeyTrack + keyTrackMod, 0.0f, 1.0f);
    const float noteMidi = (currentMidiNote >= 0) ? (float) currentMidiNote : 60.0f;
    const float keytrackOct =
        effectiveKeyTrack * kHwKeyTrackMaxOctPerOct * cal.keytrackAmountScale * ((noteMidi - 48.0f) / 12.0f);
    float matrixCutoffOct = 0.0f;
    float matrixCutoffLvl = vcfCutoffMod;
    if (vcfCutoffMod != 0.0f && matrix.hasDestination(ModDestination::kFilterCutoff))
    {
        float noteCutoffAmt = 0.0f;
        const auto &underlying = matrix.getUnderlying();
        for (std::size_t s = 0; s < ModulationMatrix::kNumSlots; ++s)
        {
            const auto &r = underlying.getRoute(s);
            if (r.source == static_cast<abd::synth::ModSourceId>(ModSource::kNoteNumber)
                && r.destination == static_cast<abd::synth::ModDestinationId>(ModDestination::kFilterCutoff)
                && r.amount != 0.0f)
                noteCutoffAmt += r.amount;
        }
        if (noteCutoffAmt != 0.0f)
        {
            const float noteContribution = modSources[(int) ModSource::kNoteNumber] * noteCutoffAmt;
            matrixCutoffOct = noteContribution;
            matrixCutoffLvl -= noteContribution;
        }
    }

    float targetCutoffLvl =
        params.vcfCutoff + (env2Value * velScaledEnvDepthTotal) + matrixCutoffLvl + pitchBendCutoffMod + cutoffDriftMod;
    targetCutoffLvl = std::clamp(targetCutoffLvl, 0.0f, 1.5f);

    // Exponential smoothing on cutoff level (SR-normalized coeff, ~1ms at 44.1 kHz)
    // Prevents zipper noise on fast slider moves while preserving modulation sharpness
    smoothedCutoffLvl += (targetCutoffLvl - smoothedCutoffLvl) * cutoffSmoothCoeff;
    if (!std::isfinite(smoothedCutoffLvl))
        smoothedCutoffLvl = targetCutoffLvl;
    smoothedCutoffLvl = std::clamp(smoothedCutoffLvl, 0.0f, 1.5f);

    const float safeMinHz = std::max(1.0f, cal.vcfMinHz);
    const float safeCurveBase = std::max(1.001f, cal.vcfCurveBase);
    float cutoffHz;
    if (safeMinHz == lastCalVcfMinHz && safeCurveBase == lastCalVcfCurveBase
        && std::abs(smoothedCutoffLvl - lastSmoothedCutoffLvl) < 1.0e-5f)
    {
        cutoffHz = lastCutoffHz;  // steady state — reuse cached pow()
    }
    else
    {
        // Ley de control OTA analógica DM12 (IR3109): tabla de 256 puntos medida punto a punto
        // contra hardware físico DeepMind 12D (lote 16 auto-oscilación pura):
        //   fader 0..48   -> 21.5 Hz (piso físico analógico)
        //   fader 128     -> 209.3 Hz
        //   fader 200     -> 2135.2 Hz
        //   fader 255     -> 8315.2 Hz (techo físico en auto-oscilación por compresión I_abc)
        // Con interpolación lineal exacta (0.0 cents de error en puntos medidos) y
        // extrapolación logarítmica suave si envolvente o matriz empujan xCut > 1.0.
        const float xCut = smoothedCutoffLvl;
        if (xCut <= 0.0f)
        {
            cutoffHz = kVcfFloorHz;
        }
        else if (xCut < 1.0f)
        {
            const float indexF = xCut * 255.0f;
            const int i0 = static_cast<int>(indexF);
            const float frac = indexF - static_cast<float>(i0);
            cutoffHz = (ABD::DSP::kVcfCutoffHzTable[i0]
                        + frac * (ABD::DSP::kVcfCutoffHzTable[i0 + 1] - ABD::DSP::kVcfCutoffHzTable[i0]))
                       * ABD::DSP::kVcfSelfOscTuningRatio;
        }
        else
        {
            // Extrapolación suave por encima de fader 255 (envolventes o modulación positiva)
            const float excess = xCut - 1.0f;
            cutoffHz = std::clamp(ABD::DSP::kVcfCutoffHzTable[255] * ABD::DSP::kVcfSelfOscTuningRatio
                                      * ABD::DSP::fastExp2(excess * 2.432f),
                                  kVcfFloorHz,
                                  22000.0f);
        }
        cutoffHz = std::clamp(cutoffHz, kVcfFloorHz, 22000.0f);
        lastCutoffHz = cutoffHz;
        lastSmoothedCutoffLvl = smoothedCutoffLvl;
        lastCalVcfMinHz = safeMinHz;
        lastCalVcfCurveBase = safeCurveBase;
    }

    // LFO → VCF en octavas, sobre el cutoff ya resuelto por la ley OTA (ver
    // kVcfLfoOctPerDepth). Aplica antes del keytracking: el hardware escala el
    // resultado del LFO con la nota igual que el resto del cutoff.
    if (lfoCutoffOct != 0.0f)
        cutoffHz = std::clamp(cutoffHz * ABD::DSP::fastExp2(lfoCutoffOct), 5.0f, (float) (sampleRate * 0.45));

    // Keytracking y ModDest 17 en octavas sobre el cutoff resuelto por la ley OTA.
    const float totalOctShift = keytrackOct + matrixCutoffOct;
    if (totalOctShift != 0.0f)
        cutoffHz = std::clamp(cutoffHz * ABD::DSP::fastExp2(totalOctShift), 5.0f, (float) (sampleRate * 0.45));

    float keyTrackHz = (cutoffHz > lastBaseCutoffHz) ? (cutoffHz - lastBaseCutoffHz) : 0.0f;
    // Almacenar cutoff modulado para el DebugPanel
    lastModVcfCutoffHz = cutoffHz;

    // 2. Resolver resonancia y delegar sincronización/procesado de filtro por modelo
    float filterResMod = getDestMod(ModDestination::kFilterResonance);
    float effectiveRes = std::clamp(params.vcfResonance + filterResMod + resonanceDriftMod, 0.0f, 1.0f);
    int activeModel = params.vcfModel;
    float filtered = syncAndProcessFilterModel(activeModel, combinedOsc, cutoffHz, effectiveRes);

    // 3. HPF (diagnóstico). El filtrado HPF real se aplica en el bus global del
    //    motor, post-VCA y post-suma de voces (hardware: VCF → VCA → SUM → HPF → FX,
    //    destino de modulación "common"). Aquí solo se resuelve el cutoff para el
    //    DebugPanel / Calibration Lab.
    float hpfCutoffMod = getDestMod(ModDestination::kFilterHPFCutoff);
    float hpfCutoffHz = std::clamp(params.hpfCutoff + hpfCutoffMod * cal.hpfModScaleHz, cal.hpfMinHz, cal.hpfMaxHz);

    // 7. Almacenar valores de diagnóstico intermedios
    if (params.vcfCutoff != lastDiagVcfCutoff)
    {
        const float xBase = std::clamp(params.vcfCutoff, 0.0f, 1.0f);
        const float octBase =
            ((((-12.6486f * xBase + 14.7861f) * xBase + 6.6440f) * xBase + 1.4643f) * xBase) + 4.2104f;
        lastBaseCutoffHz = std::clamp(ABD::DSP::fastExp2(octBase), kVcfFloorHz, 22000.0f);
        lastDiagVcfCutoff = params.vcfCutoff;
    }
    lastEffectiveCutoffHz = cutoffHz;
    lastVcfResonance = effectiveRes;
    lastEnvDepthSign = effectiveEnvDepth;
    lastKeytrackHz = keyTrackHz;
    lastHpfCutoffHz = hpfCutoffHz;
    lastLfo1Value = modSources[(int) ModSource::kLFO1];
    lastLfo2Value = modSources[(int) ModSource::kLFO2];
    lastEnv1Value = modSources[(int) ModSource::kEnv1VCA];
    lastEnv2Value = env2Value;
    lastDriftHz = cutoffDriftMod;
    lastCutoffFromEnv = env2Value * velScaledEnvDepth;
    lastCutoffFromLfo = lfoCutoffOct;  // octavas, no unidades de fader
    lastCutoffFromDrift = cutoffDriftMod;
    lastCutoffFromKeytrack = keyTrackHz;

    return filtered;
}

}  // namespace ABD
