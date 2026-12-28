#pragma once

#include <cstdint>

namespace ABD
{
namespace PatchByteCodec
{

/**
 * Devuelve el valor máximo nativo en el dump de hardware DeepMind 12 para el
 * parámetro `paramIndex` (0..11) del algoritmo de efecto `fxType` (1..35),
 * conforme a `docs/deepmind_fx.md`. Los parámetros continuos de FX en el
 * hardware operan en la escala `0..100` (donde `50` representa el centro o
 * ganancia unidad `0 dB` en controles bipolares como EQ, niveles por banda,
 * balance, tono o semitonos), mientras que los selectores discretos usan su
 * tope de enumeración exacto.
 */
inline float fxParamHardwareMax(std::uint8_t fxType, int paramIndex) noexcept
{
    switch (fxType)
    {
    case 1:   // HallRev
    case 2:   // PlateRev
    case 3:   // RichPltRev
    case 4:   // AmbVerb
    case 5:   // GatedRev
    case 6:   // ReverseRev
    case 26:  // ChamberRev
    case 27:  // RoomRev
        if (paramIndex == 1)
            return 50.0f;  // decay (0..50)
        if (paramIndex == 2)
            return 60.0f;  // size (0..60)
        if (paramIndex == 3)
            return 50.0f;  // damping (0..50)
        if (paramIndex == 4 && fxType != 3 && fxType != 5)
            return 50.0f;  // diffusion (0..50)
        if (paramIndex == 6 || paramIndex == 7)
            return 50.0f;  // loCut / hiCut (0..50)
        return 100.0f;
    case 7:  // RackAmp
        if (paramIndex == 8)
            return 1.0f;  // cabinet (0..1)
        return 40.0f;     // preAmp, buzz, punch, crunch, drive, level, low, high (0..40, center=20)
    case 8:               // MoodFilter
        if (paramIndex == 1)
            return 50.0f;  // depth (0..50)
        if (paramIndex == 2)
            return 50.0f;  // reso (0..50)
        if (paramIndex == 4)
            return 3.0f;  // type (0..3)
        if (paramIndex == 6)
            return 6.0f;  // wave (0..6)
        if (paramIndex == 9 || paramIndex == 10)
            return 50.0f;  // release / drive (0..50)
        if (paramIndex == 11)
            return 1.0f;  // poles (0..1)
        return 100.0f;
    case 9:  // Phaser
        if (paramIndex == 1)
            return 140.0f;  // depth
        if (paramIndex == 2 || paramIndex == 3)
            return 60.0f;  // reso / base
        if (paramIndex == 4)
            return 12.0f;  // stages (2..12)
        if (paramIndex == 6 || paramIndex == 8 || paramIndex == 9 || paramIndex == 11)
            return 40.0f;  // wave / envMod / attack / release
        if (paramIndex == 7 || paramIndex == 10)
            return 128.0f;  // phase / hold
        return 100.0f;
    case 10:  // Chorus
    case 11:  // Flanger
        if (paramIndex == 1 || paramIndex == 2)
            return 50.0f;  // widthL/R (0..50)
        if (paramIndex == 3 || paramIndex == 4)
            return 50.0f;  // delayL/R (0..50)
        if (paramIndex >= 6)
            return 50.0f;  // loCut, hiCut, phase, wave, spread / feed
        return 100.0f;
    case 12:  // ModDlyRev
        if (paramIndex == 0)
            return 200.0f;  // time (0..200)
        if (paramIndex == 1)
            return 3.0f;  // factor (0..3)
        if (paramIndex == 2 || paramIndex == 3 || paramIndex == 4)
            return 50.0f;  // feedback, feedHC, depth (0..50)
        if (paramIndex == 6)
            return 1.0f;  // mode (0..1)
        if (paramIndex == 7)
            return 2.0f;  // rType (0..2)
        if (paramIndex == 8)
            return 20.0f;  // decay (0..20)
        if (paramIndex == 9 || paramIndex == 10)
            return 40.0f;  // damping, balance (0..40, center=20)
        return 100.0f;
    case 13:  // Delay
        if (paramIndex == 1)
            return 100.0f;  // time (0..100)
        if (paramIndex == 2)
            return 3.0f;  // mode (0..3)
        if (paramIndex == 3 || paramIndex == 4)
            return 8.0f;  // factorL/R (0..8)
        if (paramIndex == 5)
            return 200.0f;  // offset (0..200, center=100)
        if (paramIndex >= 6)
            return 50.0f;  // loCut, hiCut, feedLC, feedL, feedR, feedHC (0..50)
        return 100.0f;
    case 14:  // 3TapDelay
        if (paramIndex == 1 || paramIndex == 3 || paramIndex == 5 || paramIndex == 8)
            return 50.0f;  // gainT, feedback, gainA, gainB (0..50)
        if (paramIndex == 2 || paramIndex == 6)
            return 40.0f;  // panT, panA (0..40, center=20)
        if (paramIndex == 4 || paramIndex == 7)
            return 8.0f;  // factorA/B (0..8)
        if (paramIndex == 9)
            return 40.0f;  // panB (0..40, center=20)
        if (paramIndex == 10)
            return 1.0f;  // x-feed (0..1)
        return 100.0f;
    case 15:  // 4TapDelay
        if (paramIndex == 1 || paramIndex == 2 || paramIndex == 5 || paramIndex == 7 || paramIndex == 9)
            return 50.0f;  // gain, feedback, gainA, gainB, gainC (0..50)
        if (paramIndex == 3)
            return 6.0f;  // spread (0..6)
        if (paramIndex == 4 || paramIndex == 6 || paramIndex == 8)
            return 8.0f;  // factorA/B/C (0..8)
        if (paramIndex == 10)
            return 1.0f;  // x-feed (0..1)
        return 100.0f;
    case 16:  // RotarySpkr
        if (paramIndex == 2 || paramIndex == 3)
            return 50.0f;  // accel, distance (0..50)
        if (paramIndex == 4)
            return 40.0f;  // balance (0..40, center=20)
        if (paramIndex == 6 || paramIndex == 7)
            return 1.0f;  // motor/speed (0..1)
        return 100.0f;
    case 17:  // Chorus-D
        if (paramIndex == 2)
            return 100.0f;  // mix (0..100)
        return 1.0f;        // on, mode, sw1..sw4 (0..1)
    case 18:                // Enhancer
        if (paramIndex <= 7)
            return 50.0f;  // outGain, spread, bassGain, bassFreq, midGain, midQ, hiGain, hiFreq (0..50)
        if (paramIndex == 8)
            return 1.0f;  // solo (0..1)
        return 100.0f;
    case 19:  // EdisonEX1
        if (paramIndex <= 2)
            return 1.0f;  // on, inMode, outMode (0..1)
        if (paramIndex >= 3 && paramIndex <= 7)
            return 50.0f;  // stSpread, lmfSpread, balance, cntrDist, gain (0..50, center=25)
        return 100.0f;
    case 20:  // Auto Pan
        if (paramIndex == 1)
            return 36.0f;  // phase (0..36 -> 0..180 deg)
        if (paramIndex >= 2 && paramIndex <= 5)
            return 20.0f;  // wave, depth, envSpd, envDepth (0..20)
        if (paramIndex >= 6 && paramIndex <= 8)
            return 40.0f;  // attack, hold, release (0..40)
        return 100.0f;
    case 21:  // T-RayDelay
        if (paramIndex == 3 || paramIndex == 4)
            return 50.0f;  // wobble, tone (0..50)
        return 100.0f;
    case 22:  // tcDeepRvrb
        if (paramIndex == 0)
            return 10.0f;  // preset (0..10)
        if (paramIndex == 3)
            return 150.0f;  // preDelay (0..150)
        return 100.0f;
    case 23:  // flangVerb
    case 24:  // chorusVerb
        if (paramIndex >= 1 && paramIndex <= 10)
            return 50.0f;
        return 100.0f;
    case 25:  // delayVerb
        if (paramIndex == 0)
            return 151.0f;  // time
        if (paramIndex == 1)
            return 13.0f;  // pattern (0..13)
        if (paramIndex >= 2 && paramIndex <= 10)
            return 50.0f;
        return 100.0f;
    case 28:  // vintageRev
        if (paramIndex == 11)
            return 1.0f;  // freeze (0..1)
        return 100.0f;
    case 29:  // dualPitch
    case 35:  // vintgPitch
        if (paramIndex == 0 || paramIndex == 6)
            return 24.0f;  // semi1, semi2 (0..24 -> -12..+12 st, 12=0 st)
        if (paramIndex == 4 || paramIndex == 10)
            return 40.0f;  // pan1, pan2 (0..40 -> -100..+100%, 20=center)
        if (paramIndex == 11)
            return 50.0f;  // hiCut (0..50)
        return 100.0f;
    case 30:  // midasEQ
        if (paramIndex == 0 || paramIndex == 2 || paramIndex == 5 || paramIndex == 8)
            return 50.0f;  // loShelfGain, loMidGain, hiMidGain, hiShelfGain (0..50, 25=0 dB)
        if (paramIndex == 10)
            return 1.0f;  // eq in/out (0..1)
        return 100.0f;
    case 31:  // fairComp
        if (paramIndex == 0)
            return 3.0f;  // mode (0..3)
        if (paramIndex == 1 || paramIndex == 7)
            return 40.0f;  // inGainLM / inGainRS (0..40)
        if (paramIndex == 3 || paramIndex == 9)
            return 5.0f;  // timeLM / timeRS (0..5)
        if (paramIndex == 5 || paramIndex == 11)
            return 25.0f;  // outGainLM / outGainRS (0..25)
        if (paramIndex == 6)
            return 40.0f;  // biasBal (0..40, center=20)
        return 100.0f;
    case 32:  // mulBndDist
        if (paramIndex == 1)
            return 5.0f;  // distType (0..5)
        if (paramIndex == 2 || paramIndex == 5 || paramIndex == 8 || paramIndex == 11)
            return 50.0f;  // lowLevel, midLevel, hiLevel, outGain (0..50 -> -12..+12 dB, 25=0 dB)
        if (paramIndex == 3 || paramIndex == 4 || paramIndex == 6 || paramIndex == 7 || paramIndex == 9)
            return 50.0f;  // drives & crossovers (0..50)
        if (paramIndex == 10)
            return 11.0f;  // cabinet (0..11)
        return 100.0f;
    case 33:  // noiseGate
        if (paramIndex == 0)
            return 50.0f;  // threshold (0..50)
        if (paramIndex == 2 || paramIndex == 3 || paramIndex == 4)
            return 50.0f;  // attack, release, hold (0..50)
        if (paramIndex == 5)
            return 12.0f;  // punch (0..12, 6=0 dB)
        if (paramIndex == 6)
            return 2.0f;  // mode (0..2)
        if (paramIndex == 7)
            return 1.0f;  // power (0..1)
        return 100.0f;
    case 34:  // decimDelay
        if (paramIndex == 3 || paramIndex == 4)
            return 8.0f;  // factorL/R (0..8)
        if (paramIndex == 5)
            return 24.0f;  // bitReduce (0..24)
        if (paramIndex == 8)
            return 3.0f;  // filter type (0..3)
        if (paramIndex == 9 || paramIndex == 10)
            return 50.0f;  // feedL/R (0..50)
        if (paramIndex == 11)
            return 1.0f;  // decimate pre/post (0..1)
        return 100.0f;
    default:
        return 100.0f;
    }
}

}  // namespace PatchByteCodec
}  // namespace ABD
