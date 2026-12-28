#pragma once

#include "FXBase.h"
#include "FXChorus.h"
#include "FXDelay.h"
#include "FXFlanger.h"
#include "FXSimpleReverb.h"

namespace ABD
{
/**
 * FXHybridReverb: CombinaciÃ³n de Reverb y ModulaciÃ³n/Delay.
 * Soporta:
 *   flangVerb (23)
 *   chorusVerb (24)
 *   delayVerb (25)
 */
class FXHybridReverb : public FXBase
{
  public:
    FXHybridReverb(int type);
    ~FXHybridReverb() override = default;

    void prepare(double sampleRate, int samplesPerBlock) override;
    void process(const float *inL, const float *inR, float *outL, float *outR, int numSamples) override;
    void setParameter(int index, float value) override;
    void reset() override;
    int getNumParameters() const override
    {
        return 12;
    }
    const char *getEffectName() const override;
    void setHardwareCalibratedMode(bool enabled) noexcept
    {
        if (reverb)
            reverb->setHardwareCalibratedMode(enabled);
    }

  private:
    int type;
    float mix = 0.5f;

    std::unique_ptr<FXSimpleReverb> reverb;
    std::unique_ptr<FXFlanger> flanger;
    std::unique_ptr<FXChorus> chorus;
    std::unique_ptr<FXDelay> delay;

    abd::synth::AudioBlockStorage tempBuffer;
};
}  // namespace ABD
