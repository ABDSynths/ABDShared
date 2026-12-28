#include <algorithm>
#include <cmath>
#include "DmDSPHelpers.h"
#include "SynthEngine.h"

namespace ABD
{

void SynthEngine::processSubBlockOutputBus(abd::synth::AudioBlockView &buffer,
                                           int numSamples,
                                           DiagnosticTonePoint diagPoint,
                                           float diagFreq,
                                           float diagLevel,
                                           int activeCount)
{
    // Aplicar Master Gain (global_volume) a todo el buffer de salida con rampa suave
    // Nota: globalVolume viene clampeado a [0, 2] desde updateParameters
    if (!globalVolumeInitialized)
    {
        lastGlobalVolume = globalVolume;
        globalVolumeInitialized = true;
    }
    if (std::abs(globalVolume - lastGlobalVolume) > 1.0e-5f)
    {
        buffer.applyGainRamp(0, numSamples, lastGlobalVolume, globalVolume);
        lastGlobalVolume = globalVolume;
    }
    else if (std::abs(globalVolume - 1.0f) > 0.001f)
    {
        buffer.applyGain(globalVolume);
    }

    const bool outputIsSilent = (activeCount == 0 && buffer.getMagnitude(0, numSamples) == 0.0f);

    // 3.5 Soft-clip: proteger salida final contra clipping usando tanh
    // Con bypass activo (master_softclip_bypass) se deja la señal limpia.
    if (!masterSoftclipBypass && !outputIsSilent)
    {
        const float headroom =
            std::pow(10.0f, (masterSoftclipHeadroom * DSP::kMasterSoftclipMaxHeadroomDb) / DSP::kDbPerVoltageRatio);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto *channelData = buffer.getWritePointer(ch);
            for (int s = 0; s < numSamples; ++s)
                channelData[s] = DSP::masterSoftClip(channelData[s], headroom);
        }
    }

    // 3.6 Filtro de salida analógico global (post-VCA/post-FX roll-off y desacoplo AC emulando salida DM12)
    // Con sanitización anti-NaN/Inf para proteger los integradores TPT
    if ((analogOutputFilterEnabled || analogOutputAcFilterEnabled) && !outputIsSilent)
    {
        const int numCh = std::min(2, buffer.getNumChannels());
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto *channelData = buffer.getWritePointer(ch);
            for (int s = 0; s < numSamples; ++s)
            {
                float sample = channelData[s];
                if (!std::isfinite(sample))
                {
                    sample = 0.0f;
                    if (analogOutputFilterEnabled)
                        analogOutputFilter[ch].reset();
                    if (analogOutputAcFilterEnabled)
                        analogOutputAcFilter[ch].reset();
                }
                else
                {
                    sample = std::clamp(sample, -4.0f, 4.0f);
                }

                if (analogOutputFilterEnabled)
                {
                    float outSample = static_cast<float>(analogOutputFilter[ch].processSample(sample));
                    if (!std::isfinite(outSample))
                    {
                        analogOutputFilter[ch].reset();
                        outSample = 0.0f;
                    }
                    sample = outSample;
                }

                if (analogOutputAcFilterEnabled)
                {
                    float outSample = static_cast<float>(analogOutputAcFilter[ch].processSample(sample));
                    if (!std::isfinite(outSample))
                    {
                        analogOutputAcFilter[ch].reset();
                        outSample = 0.0f;
                    }
                    sample = outSample;
                }

                channelData[s] = sample;
            }
        }
    }

    // Point 1: Post-Master Volume (Injects directly to final output bus)
    injectBusTone(buffer, numSamples, diagPoint, DiagnosticTonePoint::PostMasterVolume, diagFreq, diagLevel);

    if (diagPoint != DiagnosticTonePoint::Disabled)
        currentPeakLevel = std::max(currentPeakLevel, buffer.getMagnitude(0, numSamples));

    // 4. Capturar muestras de audio reales para el osciloscopio en tiempo real y ABDShared::ScopeCore
    {
        const int numCh = std::min(2, buffer.getNumChannels());
        int writePos = audioCaptureWritePos.load(std::memory_order_relaxed);
        for (int s = 0; s < numSamples; ++s)
        {
            for (int ch = 0; ch < numCh; ++ch)
                audioCaptureBuffer[writePos * 2 + ch] = buffer.getSample(ch, s);
            writePos = (writePos + 1) % kAudioCaptureSize;
        }
        audioCaptureWritePos.store(writePos, std::memory_order_release);

        if (numCh >= 2)
            masterScopeTap.writeStereo(
                buffer.getReadPointer(0), buffer.getReadPointer(1), static_cast<size_t>(numSamples));
        else if (numCh == 1)
            masterScopeTap.writeStereo(
                buffer.getReadPointer(0), buffer.getReadPointer(0), static_cast<size_t>(numSamples));
    }
}

}  // namespace ABD
