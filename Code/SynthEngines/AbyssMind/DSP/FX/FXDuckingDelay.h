#pragma once

#include <DspEffects/DspDuckingDelay.h>
#include "FXBase.h"

namespace ABD
{
/**
 * @brief FXDuckingDelay: Retardo dinÃ¡mico con atenuaciÃ³n inteligente (Ducking).
 *
 * HARDWARE EMULADO:
 *   - Procesador dinÃ¡mico de retardo digital de estudio (DeepMind 12 FX Type 44),
 *     inspirado en el TC Electronic 2290 Dynamic Digital Delay.
 *   - ParÃ¡metros:
 *     * Mix: Balance Dry/Wet (0 a 100%).
 *     * Time: Tiempo de retardo variable de 50 ms a 1500 ms.
 *     * Feedback: RegeneraciÃ³n de repeticiones (0 a 95%).
 *     * Threshold: Umbral de entrada que activa la atenuaciÃ³n del retardo.
 *     * Ratio: Intensidad y profundidad de reducciÃ³n de ganancia (Ducking).
 *
 * DIAGNÃ“STICO DE FIDELIDAD ACTUAL:
 *   - Motor delegado en `abd::dsp::DspDuckingDelay` (100% RT-Safe, C++20 puro).
 *   - BÃºfer circular estÃ¡tico de 65536 muestras con bitmasking rÃ¡pido, cero heap.
 *
 * LÃNEAS DE INVESTIGACIÃ“N PENDIENTES:
 *   - Constantes de tiempo de ataque y relajaciÃ³n configurables por el usuario.
 */
class FXDuckingDelay : public FXBase
{
  public:
    FXDuckingDelay();
    ~FXDuckingDelay() override = default;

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
        return "Ducking Delay";
    }

  private:
    abd::dsp::DspDuckingDelay engine_;
};
}  // namespace ABD
