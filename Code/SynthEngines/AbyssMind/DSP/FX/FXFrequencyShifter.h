#pragma once

#include <DspEffects/DspFrequencyShifter.h>
#include "FXBase.h"

namespace ABD
{
/**
 * @brief FXFrequencyShifter: Desplazador de frecuencia inarmÃ³nico SSB por heterodinaciÃ³n (Tipo 46).
 *
 * Wrapper JUCE que delega el procesamiento DSP en el motor puro `abd::dsp::DspFrequencyShifter`.
 *
 * TARGET DE HARDWARE Y TOPOLOGÃA:
 *   - Harold Bode / Moog Frequency Shifter:
 *     * Transformada de Hilbert FIR de 15 coeficientes para seÃ±al analÃ­tica.
 *     * HeterodinaciÃ³n compleja en cuadratura (Single Sideband, SSB).
 *     * Rango de desplazamiento lineal: -2000 Hz a +2000 Hz.
 *     * ModulaciÃ³n por LFO y lazo de feedback para campanillas y timbres metÃ¡licos resonantes.
 *
 * DIAGNÃ“STICO DE FIDELIDAD:
 *   - 100% Real-Time Safe: BÃºferes estÃ¡ticos sin heap en process().
 *   - Mapeo de parÃ¡metros: Mix, Shift, LFO Rate, LFO Depth, Feedback.
 *
 * LÃNEAS DE INVESTIGACIÃ“N:
 *   - Filtro Hilbert IIR polifÃ¡sico (Weaver method) para mayor rechazo de banda no deseada con menor latencia.
 */
class FXFrequencyShifter : public FXBase
{
  public:
    FXFrequencyShifter();
    ~FXFrequencyShifter() override = default;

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
        return "Frequency Shifter";
    }

  private:
    abd::dsp::DspFrequencyShifter engine_;
};
}  // namespace ABD
