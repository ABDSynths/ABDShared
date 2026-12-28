#include "DmFXEngine.h"
#include <algorithm>
#include <cassert>

namespace ABD
{
FXEngine::FXEngine() {}

void FXEngine::prepare(double sampleRate, int samplesPerBlock)
{
    const double safeSr = (std::isfinite(sampleRate) && sampleRate > 1000.0) ? sampleRate : 44100.0;
#if defined(ABD_EMBEDDED_STATIC)
    const int preallocSamples = std::clamp(samplesPerBlock, 1, ABD_EMBEDDED_MAX_BLOCK_SIZE);
#else
    const int preallocSamples = std::max(samplesPerBlock, 4096);
#endif

    for (int i = 0; i < kNumSlots; ++i)
        slots[i].prepare(safeSr, preallocSamples);

    // Pre-alocar buffers internos
    ensureBuffers(2, preallocSamples);
    fbBuffer.clear();
}

void FXEngine::ensureBuffers(int numChannels, int numSamples)
{
    if (lastPreparedChannels >= numChannels && lastPreparedSamples >= numSamples)
        return;
    lastPreparedChannels = std::max(lastPreparedChannels, numChannels);
#if defined(ABD_EMBEDDED_STATIC)
    lastPreparedSamples = std::clamp(std::max(lastPreparedSamples, numSamples), 1, ABD_EMBEDDED_MAX_BLOCK_SIZE);
#else
    lastPreparedSamples = std::max({lastPreparedSamples, numSamples, 4096});
#endif
    parallelBuffer.setSize(lastPreparedChannels, lastPreparedSamples, false, true, true);
    accumBuffer.setSize(lastPreparedChannels, lastPreparedSamples, false, true, true);
    slotBuf1.setSize(lastPreparedChannels, lastPreparedSamples, false, true, true);
    slotBuf2.setSize(lastPreparedChannels, lastPreparedSamples, false, true, true);
    fbBuffer.setSize(lastPreparedChannels, lastPreparedSamples, false, true, true);
}

void FXEngine::process(abd::synth::AudioBlockView buffer)
{
    if (fxMode == 2)
        return;  // Bypass global

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numSamples <= 0 || numCh <= 0)
        return;

    // Forward modulator to all slots (for FXVocoder external mode) under try-lock
    const abd::synth::SpinLock::ScopedTryLockType modTryLock(modLock);
    if (modTryLock.isLocked() && (extModL != nullptr || extModR != nullptr))
    {
        for (int s = 0; s < kNumSlots; ++s)
            slots[s].setModulatorInput(extModL, extModR, extModNumSamples);
    }

    // Pre-alocar unicamente si prepare() no se llamo o si crecio el numero de canales
    if (lastPreparedSamples <= 0 || lastPreparedChannels < numCh)
#if defined(ABD_EMBEDDED_STATIC)
        ensureBuffers(std::max(2, numCh), std::clamp(numSamples, 1, ABD_EMBEDDED_MAX_BLOCK_SIZE));
#else
        ensureBuffers(std::max(2, numCh), std::max(numSamples, 4096));
#endif

    const int maxChunk = std::max(1, lastPreparedSamples);
    if (numSamples <= maxChunk)
    {
        processSubBlock(buffer, numSamples);
    }
    else
    {
        constexpr int kMaxFxChannels = 16;
        const int safeCh = std::min(numCh, kMaxFxChannels);
        float *channelPtrs[kMaxFxChannels] = {};

        for (int offset = 0; offset < numSamples; offset += maxChunk)
        {
            const int chunkLen = std::min(maxChunk, numSamples - offset);
            for (int ch = 0; ch < safeCh; ++ch)
                channelPtrs[ch] = buffer.getWritePointer(ch, offset);

            abd::synth::AudioBlockView subBuffer(channelPtrs, safeCh, chunkLen);
            for (int s = 0; s < kNumSlots; ++s)
            {
                const float *lvlPtr = (slotLevelMod[s] != nullptr && offset + chunkLen <= slotLevelModSamples[s])
                                          ? (slotLevelMod[s] + offset)
                                          : nullptr;
                slots[s].setMatrixModulation(lvlPtr, slotParamMod[s], chunkLen);
            }
            processSubBlock(subBuffer, chunkLen);
        }
    }

    // Clear modulator pointers after processing
    if (modTryLock.isLocked())
    {
        extModL = nullptr;
        extModR = nullptr;
        extModNumSamples = 0;
    }
}

void FXEngine::processSubBlock(abd::synth::AudioBlockView &buffer, int numSamples)
{
    if (numSamples <= 0)
        return;
    const int numCh = buffer.getNumChannels();
    assert(lastPreparedChannels >= numCh && lastPreparedSamples >= numSamples);

    // For Send mode (1): save dry signal before processing
    if (fxMode == 1)
    {
        for (int ch = 0; ch < numCh; ++ch)
            parallelBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }

    switch (fxRouting)
    {
    case 0:
        processSeries(buffer, numSamples);
        break;
    case 1:
        processParallel2x2(buffer, numSamples);
        break;
    case 2:
        processParallelPairsSeries(buffer, numSamples);
        break;  // (1∥2)→(3∥4) en serie
    case 3:
        processFullParallel(buffer, numSamples);
        break;  // 1∥2∥3∥4 en full paralelo
    case 4:
        processDualSeriesParallel(buffer, numSamples);
        break;
    case 5:
        processSeriesSplitMid(buffer, numSamples);
        break;
    case 6:
        processParallelPairsSeries(buffer, numSamples);
        break;
    case 7:
        processSeriesChainParallel(buffer, numSamples);
        break;
    case 8:
        processParallelFrontSeries(buffer, numSamples);
        break;
    case 9:
        processSeriesWithFeedback(buffer, numSamples);
        break;
    default:
        processSeries(buffer, numSamples);
        break;
    }

    // For Send mode (1): mix dry + processed at the send level ratio.
    // The dry signal passes through at (1 - sendLevel), and the processed
    // FX output at sendLevel. Since each slot already applies its own dry/wet mix,
    // the final blend is: out = dry * (1 - sendLevel) + processed * sendLevel
    // sendLevel=0.5 → previously hardcoded 50/50; sendLevel=0 → dry only; sendLevel=1 → full wet
    if (fxMode == 1)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float *out = buffer.getWritePointer(ch);
            const float *dry = parallelBuffer.getReadPointer(ch);
            for (int s = 0; s < numSamples; ++s)
                out[s] = dry[s] * (1.0f - sendLevel) + out[s] * sendLevel;
        }
    }
}

void FXEngine::reset()
{
    for (int i = 0; i < kNumSlots; ++i)
        slots[i].reset();
    fbBuffer.clear();
}

FXSlot &FXEngine::getSlot(int index)
{
    return slots[index];
}

const FXSlot &FXEngine::getSlot(int index) const
{
    return slots[index];
}
}  // namespace ABD
