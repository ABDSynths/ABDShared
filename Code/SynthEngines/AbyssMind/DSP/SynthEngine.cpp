#include "SynthEngine.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "DmDSPHelpers.h"

namespace ABD
{
SynthEngine::SynthEngine()
{
    std::memset(polyChordHeldNotes, 0, sizeof(polyChordHeldNotes));
    activeCalibration = CalibrationSpec::factoryDefaults();
    calibrationBuffers[0] = activeCalibration;
    calibrationBuffers[1] = activeCalibration;
    masterScopeTap.setActive(true);
}

void SynthEngine::prepare(double newSampleRate, int newSamplesPerBlock)
{
    sampleRate = DSP::validateSampleRate(newSampleRate);
    samplesPerBlock = std::max(1, newSamplesPerBlock);
#if defined(ABD_EMBEDDED_STATIC)
    const int preallocSamples = std::clamp(samplesPerBlock, 1, ABD_EMBEDDED_MAX_BLOCK_SIZE);
#else
    const int preallocSamples = std::max(samplesPerBlock, 4096);
#endif

    for (int i = 0; i < kNumVoices; ++i)
    {
        voices[i].initializeVoicePersonality(i);
        voices[i].prepare(sampleRate);
    }

    // Preparar y resetear LFOs globales
    globalLfo1.setSampleRate(sampleRate);
    globalLfo1.reset();
    globalLfo2.setSampleRate(sampleRate);
    globalLfo2.reset();
    globalLfo1Buffer.resize(preallocSamples);
    globalLfo1Buffer.fill(0.0f);
    globalLfo2Buffer.resize(preallocSamples);
    globalLfo2Buffer.fill(0.0f);
    controlSeqBuffer.resize(preallocSamples);
    controlSeqBuffer.fill(0.0f);
    controlSeqTriggerBuffer.resize(preallocSamples);
    controlSeqTriggerBuffer.fill(0);
    lastAllocatedVoiceIndex = 0;

    // Preparar Arpegiador y Secuenciador de Control
    arpeggiator.prepare(sampleRate);
    controlSequencer.prepare(sampleRate);

    // Un buffer de modulacion de nivel por hueco del bus de fx. Cuatro, no
    // uno comido: el bus procesa hueco a hueco y `setSlotModulation` toma el
    // puntero del que le toca.
    for (int s = 0; s < 4; ++s)
    {
        fxLevelMod[static_cast<size_t>(s)].resize(preallocSamples);
        fxLevelMod[static_cast<size_t>(s)].fill(0.0f);
    }
    std::memset(fxParamMod, 0, sizeof(fxParamMod));

    // Preparar y resetear FX Engine
    fxEngine.prepare(sampleRate, preallocSamples);
    fxEngine.reset();

    // Preparar HPF global (post-VCA, un filtro por canal)
    globalHpf[0].prepare(sampleRate);
    globalHpf[1].prepare(sampleRate);
    lastGlobalHpfCutoffHz = -1.0f;
    envCacheInitialized = false;
    lastModSlots.fill(CachedModSlot {});

    // Preparar filtro analógico global de salida (ZDF/TPT 2º orden Butterworth)
    analogOutputFilter[0].prepare(sampleRate);
    analogOutputFilter[0].setMode(abd::dsp::FilterMode::LowPass);
    analogOutputFilter[0].setResonance(0.0);  // Q = filterMinQ ≈ 0.7071
    analogOutputFilter[0].setCutoff(analogOutputCutoffHz);

    analogOutputFilter[1].prepare(sampleRate);
    analogOutputFilter[1].setMode(abd::dsp::FilterMode::LowPass);
    analogOutputFilter[1].setResonance(0.0);
    analogOutputFilter[1].setCutoff(analogOutputCutoffHz);

    // Preparar filtro analógico de desacoplo AC / DC-blocking subsónico (ZDF/TPT 2º orden HighPass)
    analogOutputAcFilter[0].prepare(sampleRate);
    analogOutputAcFilter[0].setMode(abd::dsp::FilterMode::HighPass);
    analogOutputAcFilter[0].setResonance(0.0);
    analogOutputAcFilter[0].setCutoff(analogOutputAcCutoffHz);

    analogOutputAcFilter[1].prepare(sampleRate);
    analogOutputAcFilter[1].setMode(abd::dsp::FilterMode::HighPass);
    analogOutputAcFilter[1].setResonance(0.0);
    analogOutputAcFilter[1].setCutoff(analogOutputAcCutoffHz);

    // Sincronizar el VoiceAllocator y el estado transitorio con las voces recién inicializadas.
    voiceAlloc.reset();
    std::memset(polyChordHeldNotes, 0, sizeof(polyChordHeldNotes));
    polyChordNoteCount = 0;
    std::memset(monoHeldNotes, 0, sizeof(monoHeldNotes));
    monoHeldNoteCount = 0;
    std::memset(sustainLatchedNotes, 0, sizeof(sustainLatchedNotes));
    sustainLatchCount = 0;
    currentPeakLevel = 0.0f;
    analogOutputFilter[0].reset();
    analogOutputFilter[1].reset();
    analogOutputAcFilter[0].reset();
    analogOutputAcFilter[1].reset();
    testTonePhase_ = static_cast<abd::synth::PhaseReal>(0.0);
    std::memset(audioCaptureBuffer, 0, sizeof(audioCaptureBuffer));
    audioCaptureWritePos.store(0, std::memory_order_relaxed);
    pendingPanic.store(false, std::memory_order_relaxed);
    pendingResetControllers.store(false, std::memory_order_relaxed);

    lastGlobalVolume = globalVolume;
    globalVolumeInitialized = false;
}

void SynthEngine::processBlock(abd::synth::AudioBlockView buffer,
                               const abd::synth::MidiEvent *midiEvents,
                               int numMidiEvents)
{
    const abd::synth::SpinLock::ScopedLockType processLock(engineProcessSpinLock);

    if (pendingPanic.exchange(false, std::memory_order_acq_rel))
    {
        for (int i = 0; i < kNumVoices; ++i)
            voices[i].stopNote(true);
        voiceAlloc.reset();
        arpeggiator.allNotesOff();
        std::memset(polyChordHeldNotes, 0, sizeof(polyChordHeldNotes));
        polyChordNoteCount = 0;
        std::memset(monoHeldNotes, 0, sizeof(monoHeldNotes));
        monoHeldNoteCount = 0;
        sustainLatchCount = 0;
        currentPeakLevel = 0.0f;
    }

    if (pendingResetControllers.exchange(false, std::memory_order_acq_rel))
    {
        currentPitchBend = 0.0f;
        currentModWheel = 0.0f;
        currentAftertouch = 0.0f;
        currentSustainPedal = 0.0f;
        currentFootController = 0.0f;
        currentBreathController = 0.0f;
        currentExpressionPedal = 0.0f;
        currentCC_X = 0.0f;
        currentCC_Y = 0.0f;
        currentCC_Z = 0.0f;
        sustainLatchCount = 0;
        for (int i = 0; i < kNumVoices; ++i)
        {
            voices[i].setExternalModulation(ModSource::kPitchBend, 0.0f);
            voices[i].setExternalModulation(ModSource::kModWheel, 0.0f);
            voices[i].setExternalModulation(ModSource::kKeyPressure, 0.0f);
            voices[i].setExternalModulation(ModSource::kSustainPedal, 0.0f);
            voices[i].setExternalModulation(ModSource::kFootController, 0.0f);
            voices[i].setExternalModulation(ModSource::kBreathController, 0.0f);
            voices[i].setExternalModulation(ModSource::kExpressionPedal, 0.0f);
            voices[i].setExternalModulation(ModSource::kCC_X, 0.0f);
            voices[i].setExternalModulation(ModSource::kCC_Y, 0.0f);
            voices[i].setExternalModulation(ModSource::kCC_Z, 0.0f);
        }
    }

    // 0. Pre-calcular buffers de LFO global y ControlSequencer por sub-bloque (<= preallocSamples, zero-alloc en audio
    // thread)
    const int totalSamples = buffer.getNumSamples();
    if (globalLfo1Buffer.isEmpty())
#if defined(ABD_EMBEDDED_STATIC)
        prepare(sampleRate, std::clamp(totalSamples, 1, ABD_EMBEDDED_MAX_BLOCK_SIZE));
#else
        prepare(sampleRate, std::max(totalSamples, 4096));
#endif

    {
        const int calIdx = activeCalibrationIndex.load(std::memory_order_acquire);
        activeCalibration = calibrationBuffers[calIdx];
    }

    for (int i = 0; i < kNumVoices; ++i)
        voices[i].setCalibration(&activeCalibration);
    const DiagnosticTonePoint diagPoint = diagTonePoint_.load(std::memory_order_relaxed);
    const float diagFreq = testToneFrequency_.load(std::memory_order_relaxed);
    const float diagLevel = testToneLevel_.load(std::memory_order_relaxed);
    for (int i = 0; i < kNumVoices; ++i)
        voices[i].setDiagnosticToneConfig(static_cast<int>(diagPoint), diagFreq, diagLevel);

    currentPeakLevel = 0.0f;

    const int maxChunk = std::max(1, globalLfo1Buffer.size());
    if (totalSamples <= maxChunk)
    {
        processSubBlock(buffer, midiEvents, numMidiEvents, 0, totalSamples, true);
    }
    else
    {
        constexpr int kMaxSubBlockChannels = abd::synth::AudioBlockView::kMaxChannels;
        const int numCh = std::min(buffer.getNumChannels(), kMaxSubBlockChannels);
        float *channelPtrs[kMaxSubBlockChannels] = {};

        for (int chunkStart = 0; chunkStart < totalSamples; chunkStart += maxChunk)
        {
            const int chunkLen = std::min(maxChunk, totalSamples - chunkStart);
            const bool isLastChunk = (chunkStart + chunkLen) >= totalSamples;
            for (int ch = 0; ch < numCh; ++ch)
                channelPtrs[ch] = buffer.getWritePointer(ch, chunkStart);

            abd::synth::AudioBlockView subBuffer(channelPtrs, numCh, chunkLen);
            processSubBlock(subBuffer, midiEvents, numMidiEvents, chunkStart, totalSamples, isLastChunk);
        }
    }

    // 5. Publicar snapshot lock-free de estado de voces para DebugPanel y CalibrationLab
    updateVoiceSnapshot();
}

}  // namespace ABD
