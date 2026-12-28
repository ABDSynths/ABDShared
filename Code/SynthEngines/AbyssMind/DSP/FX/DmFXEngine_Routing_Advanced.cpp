#include <cassert>
#include "DmFXEngine.h"

namespace ABD
{

// ============================================================
// Routing Modes 2 & 6: (1∥2)→(3∥4) — Parallel pairs in series (two stages)
// ============================================================
void FXEngine::processParallelPairsSeries(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // Stage 1: FX1 ∥ FX2
    for (int ch = 0; ch < numCh; ++ch)
    {
        slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);
        slotBuf2.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }
    if (slots[0].isActive())
        slots[0].process(slotBuf1, numSamples);
    if (slots[1].isActive())
        slots[1].process(slotBuf2, numSamples);

    // Mezclar Stage 1 en buffer principal
    int activeStage1 = (slots[0].isActive() ? 1 : 0) + (slots[1].isActive() ? 1 : 0);
    if (activeStage1 > 0)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *out = buffer.getWritePointer(ch);
            const float *b1 = slotBuf1.getReadPointer(ch);
            const float *b2 = slotBuf2.getReadPointer(ch);
            for (int s = 0; s < numSamples; ++s)
                out[s] = b1[s] * (slots[0].isActive() ? 1.0f : 0.0f) + b2[s] * (slots[1].isActive() ? 1.0f : 0.0f);
        }
    }

    // Stage 2: FX3 ∥ FX4
    for (int ch = 0; ch < numCh; ++ch)
    {
        slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);
        slotBuf2.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }
    if (slots[2].isActive())
        slots[2].process(slotBuf1, numSamples);
    if (slots[3].isActive())
        slots[3].process(slotBuf2, numSamples);

    // Mezclar Stage 2 en buffer principal
    int activeStage2 = (slots[2].isActive() ? 1 : 0) + (slots[3].isActive() ? 1 : 0);
    if (activeStage2 > 0)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *out = buffer.getWritePointer(ch);
            const float *b1 = slotBuf1.getReadPointer(ch);
            const float *b2 = slotBuf2.getReadPointer(ch);
            for (int s = 0; s < numSamples; ++s)
                out[s] = b1[s] * (slots[2].isActive() ? 1.0f : 0.0f) + b2[s] * (slots[3].isActive() ? 1.0f : 0.0f);
        }
    }
}

// ============================================================
// Routing Mode 7: (1→2→3) ∥ 4 — Series chain + parallel effect
// ============================================================
void FXEngine::processSeriesChainParallel(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // Copiar dry para FX4
    for (int ch = 0; ch < numCh; ++ch)
        slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);

    // FX1 → FX2 → FX3 en serie
    if (slots[0].isActive())
        slots[0].process(buffer, numSamples);
    if (slots[1].isActive())
        slots[1].process(buffer, numSamples);
    if (slots[2].isActive())
        slots[2].process(buffer, numSamples);

    // FX4 en paralelo (sobre copia dry)
    if (slots[3].isActive())
        slots[3].process(slotBuf1, numSamples);

    // Mezclar: serie (buffer) + FX4 (slotBuf1)
    bool hasSeries = slots[0].isActive() || slots[1].isActive() || slots[2].isActive();
    bool hasParallel = slots[3].isActive();
    if (hasSeries && hasParallel)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *out = buffer.getWritePointer(ch);
            const float *par = slotBuf1.getReadPointer(ch);
            for (int s = 0; s < numSamples; ++s)
                out[s] = out[s] + par[s];
        }
    }
    else if (hasParallel && !hasSeries)
    {
        // Solo FX4 activo, copiar resultado
        for (int ch = 0; ch < numCh; ++ch)
            buffer.copyFrom(ch, 0, slotBuf1.viewConst(numSamples), ch, 0, numSamples);
    }
}

// ============================================================
// Routing Mode 8: (1∥2)→3→4 — Parallel front, series back
// ============================================================
void FXEngine::processParallelFrontSeries(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // FX1 ∥ FX2 en paralelo al inicio
    for (int ch = 0; ch < numCh; ++ch)
    {
        slotBuf1.copyFrom(ch, 0, buffer, ch, 0, numSamples);
        slotBuf2.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }
    if (slots[0].isActive())
        slots[0].process(slotBuf1, numSamples);
    if (slots[1].isActive())
        slots[1].process(slotBuf2, numSamples);

    // Mezclar paralelo en buffer
    int activePar = (slots[0].isActive() ? 1 : 0) + (slots[1].isActive() ? 1 : 0);
    if (activePar > 0)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *out = buffer.getWritePointer(ch);
            const float *b1 = slotBuf1.getReadPointer(ch);
            const float *b2 = slotBuf2.getReadPointer(ch);
            for (int s = 0; s < numSamples; ++s)
                out[s] = b1[s] * (slots[0].isActive() ? 1.0f : 0.0f) + b2[s] * (slots[1].isActive() ? 1.0f : 0.0f);
        }
    }

    // Series: FX3 → FX4
    if (slots[2].isActive())
        slots[2].process(buffer, numSamples);
    if (slots[3].isActive())
        slots[3].process(buffer, numSamples);
}

// ============================================================
// Routing Mode 9: 1→2→3→4+FB — Series with global feedback
// ============================================================
void FXEngine::processSeriesWithFeedback(abd::synth::AudioBlockView &buffer, int numSamples)
{
    int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // Buffer de feedback pre-alocado en prepare()/process() (>= numSamples y >= numCh)
    assert(fbBuffer.getNumSamples() >= numSamples && fbBuffer.getNumChannels() >= numCh);
    // NOTA: No hacer clear() aquí — el buffer se inicializa vacío al allocarse
    // y conserva la salida del bloque anterior como señal de feedback.

    // Mezclar feedback con entrada (solo si hay feedback)
    // El feedback se sanitiza y satura suavemente a [-1.0f, 1.0f] para evitar divergencia/clips exponenciales
    if (fbGain > 0.001f)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *out = buffer.getWritePointer(ch);
            const float *fb = fbBuffer.getReadPointer(ch);
            for (int s = 0; s < numSamples; ++s)
            {
                float fbSample = fb[s];
                if (!std::isfinite(fbSample))
                    fbSample = 0.0f;
                else
                    fbSample = std::tanh(fbSample);

                out[s] = out[s] + fbSample * fbGain;
            }
        }
    }

    // Series: FX1 → FX2 → FX3 → FX4
    if (slots[0].isActive())
        slots[0].process(buffer, numSamples);
    if (slots[1].isActive())
        slots[1].process(buffer, numSamples);
    if (slots[2].isActive())
        slots[2].process(buffer, numSamples);
    if (slots[3].isActive())
        slots[3].process(buffer, numSamples);

    // Guardar salida para feedback en el próximo bloque (con protección anti-NaN/Inf)
    for (int ch = 0; ch < numCh; ++ch)
    {
        const float *src = buffer.getReadPointer(ch);
        float *dst = fbBuffer.getWritePointer(ch);
        for (int s = 0; s < numSamples; ++s)
        {
            float val = src[s];
            dst[s] = std::isfinite(val) ? std::clamp(val, -8.0f, 8.0f) : 0.0f;
        }
    }
}

}  // namespace ABD
