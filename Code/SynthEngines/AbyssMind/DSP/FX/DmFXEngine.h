#pragma once

#include <SynthCore/EngineTypes.h>
#include <array>
#include <atomic>
#include "DmFXSlot.h"

namespace ABD
{
/**
 * FXEngine: Orquestador de 4 slots de efectos con matriz de ruteo.
 *
 * Routing modes (0-9):
 *   0: Series 1→2→3→4
 *   1: Parallel 1/2 + Series 3→4
 *   2: Parallel 1/2 + Parallel 3/4
 *   3: Full Parallel 1∥2∥3∥4
 *   4: (1→2) ∥ (3→4)  — Two series chains in parallel
 *   5: 1→(2∥3)→4      — Series with parallel middle split
 *   6: (1∥2)→(3∥4)     — Parallel pairs in series (two stages)
 *   7: (1→2→3) ∥ 4    — Series chain + parallel effect
 *   8: (1∥2)→3→4      — Parallel front, series back
 *   9: 1→2→3→4+FB     — Series with global feedback
 *
 * FX Mode:
 *   0: Insert
 *   1: Send
 *   2: Bypass
 */
class FXEngine
{
  public:
    FXEngine();
    ~FXEngine() = default;

    void prepare(double sampleRate, int samplesPerBlock);

    void updateParameters(const abd::synth::ParamReadContext &ctx);

    void setFXMode(int mode)
    {
        fxMode = std::clamp(mode, 0, 2);
    }
    void setFxProfile(DeepMindFxProfile profile) noexcept
    {
        for (int i = 0; i < kNumSlots; ++i)
            slots[i].setFxProfile(profile);
    }
    void setRoutingMode(int mode)
    {
        fxRouting = std::clamp(mode, 0, 9);
    }

    /** Provide external modulator audio (e.g. mic/sidechain) to all slots.
     *  Call this before process() each block. Pointers are consumed after process(). */
    void setModulatorBuffer(const float *modL, const float *modR, int numSamples);

    /**
     * Modulacion de la matriz para UN hueco: los dos destinos que el manual
     * le da, `Fx N Level` y `Fx N Parameters`.
     *
     * @param slot        Hueco 0..3
     * @param level       Buffer muestra a muestra del nivel, con la
     *                    cantidad ya dentro, o `nullptr`
     * @param paramAmount Cantidad para los parametros que el efecto declare
     *                    modulables (`FXBase::getModulationParams`)
     * @param numSamples  Longitud de `level`
     */
    void setSlotModulation(int slot, const float *level, float paramAmount, int numSamples);

    /** Procesa todo el bloque de audio a través de los 4 slots FX */
    void process(abd::synth::AudioBlockView buffer);

    void reset();

    FXSlot &getSlot(int index);
    const FXSlot &getSlot(int index) const;

    int getRoutingMode() const
    {
        return fxRouting;
    }
    int getFXMode() const
    {
        return fxMode;
    }

    bool hasActiveEffects() const noexcept
    {
        if (fxMode == 2)  // 2 = Bypass
            return false;
        for (int i = 0; i < kNumSlots; ++i)
        {
            if (slots[i].getType() != 0 && slots[i].getGain() > 0.0f)
                return true;
        }
        return false;
    }

  private:
    static constexpr int kNumSlots = 4;
    FXSlot slots[kNumSlots];

    int lastSlotType[kNumSlots] = {-1, -1, -1, -1};
    float lastSlotGain[kNumSlots] = {-1.0f, -1.0f, -1.0f, -1.0f};
    float lastSlotMix[kNumSlots] = {-1.0f, -1.0f, -1.0f, -1.0f};
    float lastSlotParams[kNumSlots][12] = {};
    bool slotParamsInitialized[kNumSlots] = {false, false, false, false};

    int fxRouting = 0;  // 0-9 modo de ruteo
    int fxMode = 0;     // 0=Insert, 1=Send, 2=Bypass

    // Buffers auxiliares pre-alocados para routing en paralelo
    abd::synth::AudioBlockStorage parallelBuffer;
    abd::synth::AudioBlockStorage accumBuffer;
    abd::synth::AudioBlockStorage slotBuf1;
    abd::synth::AudioBlockStorage slotBuf2;
    int lastPreparedChannels = 0;
    int lastPreparedSamples = 0;

    // Send mode state
    float sendLevel = 0.5f;

    // Feedback state for mode 9
    abd::synth::AudioBlockStorage fbBuffer;
    float fbGain = 0.0f;

    // External modulator persistent storage and pointers
    static constexpr int kMaxExternalModSamples = 512;
    std::array<float, kMaxExternalModSamples> internalModL {};
    std::array<float, kMaxExternalModSamples> internalModR {};
    std::atomic<int> internalModCount {0};
    abd::synth::SpinLock modLock;

    const float *extModL = nullptr;
    const float *extModR = nullptr;
    int extModNumSamples = 0;

    void copyExternalModulatorData(const float *modL, const float *modR, int numSamples);

    const float *slotLevelMod[kNumSlots] = {};
    int slotLevelModSamples[kNumSlots] = {};
    float slotParamMod[kNumSlots] = {};

    void processSubBlock(abd::synth::AudioBlockView &buffer, int numSamples);
    void ensureBuffers(int numChannels, int numSamples);
    void processSeries(abd::synth::AudioBlockView &buffer, int numSamples);
    void processParallel2x2(abd::synth::AudioBlockView &buffer, int numSamples);
    void processFullParallel(abd::synth::AudioBlockView &buffer, int numSamples);

    // Nuevos routing modes
    void processDualSeriesParallel(abd::synth::AudioBlockView &buffer, int numSamples);   // mode 4
    void processSeriesSplitMid(abd::synth::AudioBlockView &buffer, int numSamples);       // mode 5
    void processParallelPairsSeries(abd::synth::AudioBlockView &buffer, int numSamples);  // mode 6
    void processSeriesChainParallel(abd::synth::AudioBlockView &buffer, int numSamples);  // mode 7
    void processParallelFrontSeries(abd::synth::AudioBlockView &buffer, int numSamples);  // mode 8
    void processSeriesWithFeedback(abd::synth::AudioBlockView &buffer, int numSamples);   // mode 9
};
}  // namespace ABD
