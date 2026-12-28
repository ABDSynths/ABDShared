#pragma once

#include <cstddef>
#include <cstdint>
#include <array>
#include "SynthCore/ModMatrix.h"

namespace ABD
{

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Fuentes de modulación oficiales del hardware (24 fuentes principales)
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// El orden y los valores del enum son idénticos a los del manual DeepMind 12 y a
// `modmatrix_data.js`. No cambiar el orden ni los saltos sin actualizar el byte
// del sysEx y la UI que escribe los slots.
enum class ModSource
{
    kNone = 0,
    kLFO1,
    kLFO2,
    kLFO1Uni,
    kLFO2Uni,
    kEnv1VCA,
    kEnv2VCF,
    kEnv3MOD,
    kNoteNumber,    // Keyboard tracking (Key)
    kVelocity,      // Note Velocity
    kReleaseVelocity,
    kKeyPressure,   // Aftertouch / Channel Pressure
    kModWheel,
    kPitchBend,
    kFootController,
    kExpressionPedal,
    kBreathController,
    kSustainPedal,
    kControlSequencer, // Secuenciador de control
    kVoiceNumber,      // Voice index / Unison spread source
    kCC_X,             // Eje X
    kCC_Y,             // Eje Y
    kCC_Z,             // Eje Z
    kLFO1Fade,         // LFO 1 (Fade) - HW Source 16
    kLFO2Fade,         // LFO 2 (Fade) - HW Source 17
    kUniVoice,         // Unison Voice - HW Source 19
    kMaxSources
};

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Destinos de modulación oficiales (132 destinos del hardware, agrupados por
// módulos). Los bytes de los efectos (74..81) son EXACTAMENTE los del manual.
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Los ocho destinos de FX se numeran con el código del manual, no con el
// correlativo del enum, porque el byte que ve el hardware ES ese código. Ver el
// bloque de comentarios en ModulationMatrix.h histórico y en docs/.
enum class ModDestination
{
    kNone = 0,

    // OSCILADORES (OSC1 y OSC2)
    kOsc1Pitch,
    kOsc2Pitch,
    kOsc1SquareWidth,  // PWM
    kOsc2ToneMod,
    kOsc1Level,
    kOsc2Level,
    kSubOscLevel,
    kNoiseLevel,

    // FILTROS (VCF & HPF)
    kFilterCutoff,
    kFilterResonance,
    kFilterEnvDepth,
    kFilterLfoDepth,
    kFilterKeyTrack,
    kFilterHPFCutoff,  // Frecuencia HPF

    // AMPLIFICADOR (VCA)
    kAmpLevel,
    kAmpPan,
    kAmpPanSpread,

    // MODULADORES (LFO 1 & 2)
    kLfo1Rate,
    kLfo1Delay,
    kLfo1Slew,
    kLfo2Rate,
    kLfo2Delay,
    kLfo2Slew,

    // ENVOLVENTES (ENV 1, 2 & 3)
    kEnv1Attack,
    kEnv1Decay,
    kEnv1Sustain,
    kEnv1Release,
    kEnv2Attack,
    kEnv2Decay,
    kEnv2Sustain,
    kEnv2Release,
    kEnv3Attack,
    kEnv3Decay,
    kEnv3Sustain,
    kEnv3Release,

    // CURVAS Y GRUPOS DE ENVOLVENTES + DESTINOS DEDICADOS DE VOZ/GLOBALES (36..70)
    kEnv1AttackCurve  = 36,
    kEnv1DecayCurve   = 37,
    kEnv1SustainCurve = 38,
    kEnv1ReleaseCurve = 39,
    kAllEnvRates      = 40,
    kAllAttack        = 41,
    kAllDecay         = 42,
    kAllSustain       = 43,
    kEnv2AttackCurve  = 44,
    kEnv2DecayCurve   = 45,
    kEnv2SustainCurve = 46,
    kEnv2ReleaseCurve = 47,
    kAllRelease       = 48,
    kEnv1Rates        = 49,
    kEnv2Rates        = 50,
    kEnv3Rates        = 51,
    kEnv3AttackCurve  = 52,
    kEnv3DecayCurve   = 53,
    kEnv3SustainCurve = 54,
    kEnv3ReleaseCurve = 55,
    kEnv1Curves       = 56,
    kEnv2Curves       = 57,
    kEnv3Curves       = 58,
    kOscBothPitch     = 59,
    kOsc1PmDepth      = 60,
    kOsc2PmDepth      = 61,
    kPortaTime        = 62,
    kUnisonDetune     = 63,
    kVcaEnvDepth      = 64,

    // Destinos que el hardware sí ejerce y que caían en kNone. Ocupan los
    // huecos 65..70 del enum (73 sigue libre) para no mover ningún código que
    // ya usen presets, pruebas o la UI.
    kLfo1Shape      = 65, // hwDest 4  — desplazamiento discreto de la forma (0..6)
    kLfo2Shape      = 66, // hwDest 8
    kAmpLevelActive = 67, // hwDest 57 — VCA solo mientras la nota sigue sostenida
    kOscDrift       = 68, // hwDest 65
    kParamDrift     = 69, // hwDest 66
    kDriftRate      = 70, // hwDest 67

    // BUS DE EFECTOS (FX). Los ocho destinos que nombra el manual del
    // DeepMind 12 — `Fx 1..4 Parameters` y `Fx 1..4 Level` — y NUMERADOS
    // COMO EL MANUAL (74-81), no con el correlativo del enum.
    //
    // Y POR QUÉ EL NÚMERO ES EL DEL MANUAL Y NO EL DEL ENUM. El byte de
    // destino ES el manual: la tabla que ve el usuario la escribe
    // `modmatrix_data.js` con esos códigos y el motor castea el byte crudo
    // tal cual (`static_cast<ModDestination>`). Con el bloque al final del
    // enum, en 36-47, el motor ejecutaba una ruta distinta de la que el
    // usuario acababa de elegir sin que nada lo dijera. Aquí el código del
    // byte ES el valor del enum, así que el casteo sigue siendo el de
    // siempre y las dos historias cuentan lo mismo.
    //
    // Y POR QUÉ OCHO Y NO DOCE. El enum declaraba `kFx1Param1` Y
    // `kFx1Param2`, dos parámetros por hueco. El manual tiene UNO por
    // hueco, `Fx 1 Parameters`: los doce eran de más, y un destino de
    // modulación que el hardware no ejerce es un destino que el usuario
    // elige y no pasa nada. Un `Fx N Parameters` mueve los dos parámetros
    // que cada efecto declare modulables (ver `FXBase::getModulationParams`).
    kArpGate       = 71, // Puerta del arpegiador (duración de la nota por reloj)
    kSeqSlew       = 72, // Tasa de slew/glide del secuenciador de control
    kFx1Parameters = 74,
    kFx2Parameters = 75,
    kFx3Parameters = 76,
    kFx4Parameters = 77,
    kFx1Level     = 78,
    kFx2Level     = 79,
    kFx3Level     = 80,
    kFx4Level     = 81,

    // META-MODULACIÓN DE SLOTS DE MATRIZ (HW Dest 70..77 -> Mod Depth 1..8)
    kModDepth1     = 82,
    kModDepth2     = 83,
    kModDepth3     = 84,
    kModDepth4     = 85,
    kModDepth5     = 86,
    kModDepth6     = 87,
    kModDepth7     = 88,
    kModDepth8     = 89,

    /**
        El número de códigos que cubre el enum, no el número de destinos.

        No es lo mismo porque el bloque de FX se numera con los códigos del
        manual (74-81) y el enum es más disperso que una cuenta corrida: por
        eso los bucles que-barren destinos tienen que ir hasta aquí y no
        hasta "cuántos hay".
    */
    kMaxDestinations = 90
};

} // namespace ABD

#include "ModulationMatrix_Scale.h"

namespace ABD
{

// Adapter delgado sobre `abd::synth::ModMatrixT<kNumSlots>` (ver ModulationMatrix.cpp).
class ModulationMatrix
{
public:
    static constexpr int kNumSlots = 32; // 32 buses de modulación (AbyssMind Pro)

    ModulationMatrix() = default;
    ~ModulationMatrix() = default;

    void clear() noexcept;

    /** Escribe una ruta en `slotIndex` con amount bipolar en [-1, 1]; kNone limpia el slot. */
    void setRoute(int slotIndex, ModSource src, ModDestination dest, float amount) noexcept;

    /** Suma bipolar de rutas activas para `dest` en unidades del destino (0.0f si inactivo/kNone). */
    [[nodiscard]] inline float getModulationValue(ModDestination dest, const float* sourceValues) const noexcept
    {
        if (activeSlotCount_ == 0 || dest == ModDestination::kNone || sourceValues == nullptr)
            return 0.0f;
        const auto dIdx = static_cast<std::size_t>(dest);
        if (dIdx >= destActiveCount_.size() || destActiveCount_[dIdx] == 0)
            return 0.0f;
        return getModulationValueActive(dest, sourceValues);
    }

    /** Evalúa todas las rutas activas en una pasada hacia `outDestValues[0..kMaxDestinations-1]`. */
    void evaluateAll(const float* sourceValues, float* outDestValues) const noexcept;

    [[nodiscard]] bool hasAnyRoute() const noexcept { return activeSlotCount_ > 0; }
    [[nodiscard]] bool hasLfoMod() const noexcept { return hasLfoMod_; }
    [[nodiscard]] bool hasEnvSustainMod() const noexcept { return hasEnvSustainMod_; }
    [[nodiscard]] bool hasEnvRateMod() const noexcept { return hasEnvRateMod_; }
    [[nodiscard]] bool hasEnvCurveMod() const noexcept { return hasEnvCurveMod_; }
    [[nodiscard]] bool hasDriftMod() const noexcept { return hasDriftMod_; }

    [[nodiscard]] bool hasDestination(ModDestination dest) const noexcept
    {
        const auto idx = static_cast<size_t>(dest);
        return idx < destActiveCount_.size() && destActiveCount_[idx] > 0;
    }

    const abd::synth::ModMatrixT<kNumSlots, true>& getUnderlying() const noexcept { return matrix; }
    abd::synth::ModMatrixT<kNumSlots, true>& getUnderlying() noexcept { return matrix; }

private:
    [[nodiscard]] float getModulationValueActive(ModDestination dest, const float* sourceValues) const noexcept;
    void rebuildRoutingIndex() noexcept;

    abd::synth::ModMatrixT<kNumSlots, true> matrix;
    bool hasMetaMod_ = false;
    bool hasLfoMod_ = false;
    bool hasEnvSustainMod_ = false;
    bool hasEnvRateMod_ = false;
    bool hasEnvCurveMod_ = false;
    bool hasDriftMod_ = false;
    std::array<std::uint8_t, static_cast<size_t>(ModDestination::kMaxDestinations)> destActiveCount_ {};
    std::array<std::uint8_t, static_cast<size_t>(kNumSlots)> activeSlots_ {};
    std::uint8_t activeSlotCount_ = 0;
};

} // namespace ABD
