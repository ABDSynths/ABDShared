/*
  ==============================================================================

    FXWaveShaper.h
    Modelador de ondas no lineal (WaveShaper) con familias de curvas continuas.

    ENVOLTORIO DE PRODUCTO: ABDEep
    MOTOR DSP SUBYACENTE: abd::dsp::DspWaveShaper (ABDSharedCode/DspEffects/DspWaveShaper.h)

    EMULACIÃ“N DE HARDWARE REAL:
      - DeepMind 12 FX Type 51: Wave Shaper
      - Algoritmo digital de conformaciÃ³n no lineal (Surge WaveShaperEffect / Korg Prophecy waveshaper).

    DIAGNÃ“STICO Y ARQUITECTURA DSP ACTUAL:
      - Curvas de transferencia continuas: Soft-Clip (tanh), Wavefold y Sine-based.
      - Control de simetrÃ­a armÃ³nica (pares cuadrÃ¡ticos vs impares cÃºbicos).
      - Filtro de tono pasabajos y control de mezcla Dry/Wet.
      - 100% Real-Time Safe: sin asignaciones dinÃ¡micas en hilos de audio.

    BRECHAS DE FIDELIDAD Y LÃNEAS DE INVESTIGACIÃ“N PENDIENTES:
      1. Aliasing en pliegues de onda (Wavefolding):
         El plegado agresivo de ondas genera frecuencias que superan la frecuencia de Nyquist.
         Se debe investigar aÃ±adir sobremuestreo opcional o algoritmos de anti-derivada (ADAA).

    PARÃMETROS (Orden hardware DeepMind 12 - Type 51):
      0: Shape    (0-1, familia de curvas de transferencia)
      1: Symmetry (0-1, balance armÃ³nicos pares/impares)
      2: Gain     (0-1, ganancia de entrada)
      3: Tone     (0-1, filtro pasabajos post-shaper)
      4: Mix      (0-1, dry/wet mix)

  ==============================================================================
*/

#pragma once

#include <DspEffects/DspWaveShaper.h>
#include "FXBase.h"

namespace ABD
{
class FXWaveShaper : public FXBase
{
  public:
    FXWaveShaper();
    ~FXWaveShaper() override = default;

    void prepare(double sampleRate, int samplesPerBlock) override;
    void process(const float *inL, const float *inR, float *outL, float *outR, int numSamples) override;
    void setParameter(int index, float value) override;
    void reset() override;
    int getNumParameters() const override
    {
        return 5;
    }
    const char *getEffectName() const override
    {
        return "WaveShaper";
    }

  private:
    abd::dsp::DspWaveShaper shaper_;
};
}  // namespace ABD
