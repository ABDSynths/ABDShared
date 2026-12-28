#include <cassert>
#include "DmFXEngine.h"

namespace ABD
{

// ============================================================
// Routing Mode 0: 1→2→3→4 — Simple series chain
// ============================================================
void FXEngine::processSeries(abd::synth::AudioBlockView &buffer, int numSamples)
{
    for (int s = 0; s < kNumSlots; ++s)
    {
        if (slots[s].isActive())
            slots[s].process(buffer, numSamples);
    }
}

// ============================================================
// Routing Mode 1: (1∥2)→(3∥4) — Parallel pairs in series
// ============================================================
void FXEngine::processParallel2x2(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // FX1 y FX2 en paralelo usando buffers pre-alocados
    for (int ch = 0; ch < numCh; ++ch)
    {
        slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);
        slotBuf2.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }

    if (slots[0].isActive())
        slots[0].process(slotBuf1, numSamples);
    if (slots[1].isActive())
        slots[1].process(slotBuf2, numSamples);

    // Sumar ramas paralelas sin atenuacion 1/N (medido en HW DeepMind 12: +13.25 dB en 4x paralelo)
    for (int ch = 0; ch < numCh; ++ch)
    {
        float *out = buffer.getWritePointer(ch);
        const float *b1 = slotBuf1.getReadPointer(ch);
        const float *b2 = slotBuf2.getReadPointer(ch);
        for (int s = 0; s < numSamples; ++s)
            out[s] = b1[s] + b2[s];
    }

    // Series: FX3 → FX4
    if (slots[2].isActive())
        slots[2].process(buffer, numSamples);
    if (slots[3].isActive())
        slots[3].process(buffer, numSamples);
}

// ============================================================
// Routing Mode 3: 1∥2∥3∥4 — Full parallel
// ============================================================
void FXEngine::processFullParallel(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);
    accumBuffer.clear(0, numSamples);

    int activeCount = 0;
    for (int s = 0; s < kNumSlots; ++s)
    {
        if (!slots[s].isActive())
            continue;
        activeCount++;

        // Copiar dry a slotBuf1 y procesar
        for (int ch = 0; ch < numCh; ++ch)
            slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);
        slots[s].process(slotBuf1, numSamples);

        // Acumular
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *a = accumBuffer.getWritePointer(ch);
            const float *sData = slotBuf1.getReadPointer(ch);
            for (int n = 0; n < numSamples; ++n)
                a[n] += sData[n];
        }
    }

    if (activeCount > 0)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *out = buffer.getWritePointer(ch);
            const float *a = accumBuffer.getReadPointer(ch);
            for (int s = 0; s < numSamples; ++s)
                out[s] = a[s];
        }
    }
}

// ============================================================
// Routing Mode 4: (1→2) ∥ (3→4) — Two series chains in parallel
// ============================================================
void FXEngine::processDualSeriesParallel(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // Copiar dry a slotBuf1 y slotBuf2
    for (int ch = 0; ch < numCh; ++ch)
    {
        slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);
        slotBuf2.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }

    // Chain A: FX1 → FX2
    if (slots[0].isActive())
        slots[0].process(slotBuf1, numSamples);
    if (slots[1].isActive())
        slots[1].process(slotBuf1, numSamples);

    // Chain B: FX3 → FX4
    if (slots[2].isActive())
        slots[2].process(slotBuf2, numSamples);
    if (slots[3].isActive())
        slots[3].process(slotBuf2, numSamples);

    // Sumar A + B sin atenuacion 0.5
    for (int ch = 0; ch < numCh; ++ch)
    {
        float *out = buffer.getWritePointer(ch);
        const float *a = slotBuf1.getReadPointer(ch);
        const float *b = slotBuf2.getReadPointer(ch);
        for (int s = 0; s < numSamples; ++s)
            out[s] = a[s] + b[s];
    }
}

// ============================================================
// Routing Mode 5: 1→(2∥3)→4 — Series with parallel middle split
// ============================================================
void FXEngine::processSeriesSplitMid(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // FX1 en serie
    if (slots[0].isActive())
        slots[0].process(buffer, numSamples);

    // Copiar para paralelo en medio (FX2 ∥ FX3)
    for (int ch = 0; ch < numCh; ++ch)
    {
        slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);
        slotBuf2.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }

    if (slots[1].isActive())
        slots[1].process(slotBuf1, numSamples);
    if (slots[2].isActive())
        slots[2].process(slotBuf2, numSamples);

    // Sumar FX2 + FX3 sin atenuacion 0.5
    for (int ch = 0; ch < numCh; ++ch)
    {
        float *out = buffer.getWritePointer(ch);
        const float *b1 = slotBuf1.getReadPointer(ch);
        const float *b2 = slotBuf2.getReadPointer(ch);
        for (int s = 0; s < numSamples; ++s)
            out[s] = b1[s] + b2[s];
    }

    // FX4 en serie
    if (slots[3].isActive())
        slots[3].process(buffer, numSamples);
}

}  // namespace ABD
