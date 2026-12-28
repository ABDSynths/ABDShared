#include <cstring>
#include <map>
#include "SynthEngine.h"

namespace ABD
{
void SynthEngine::updateVoiceSnapshot()
{
    const int readIdx = activeTelemetryIndex.load(std::memory_order_relaxed);
    const int writeIdx = 1 - readIdx;
    auto &buf = telemetryBuffers[writeIdx];

    for (int i = 0; i < kNumVoices; ++i)
    {
        auto &src = voices[i];
        auto &dst = buf.voiceSnapshots[i];
        dst.active = src.isActive();
        dst.midiNote = src.isActive() ? src.getMidiNote() : -1;
        dst.velocity = src.isActive() ? src.noteVelocity : 0.0f;
        dst.detuneSemitones = src.unisonDetuneSemitones;
        dst.panPosition = src.unisonPanPosition;
        dst.voicePanSpread = src.voicePanSpread;
        dst.modOsc1DetuneSemitones = src.lastModOsc1DetuneSemitones;
        dst.modOsc2DetuneSemitones = src.lastModOsc2DetuneSemitones;
        dst.modPan = src.lastModPan;
        dst.modVcfCutoffHz = src.lastModVcfCutoffHz;
    }
    buf.snapPitchBend = currentPitchBend;
    buf.snapModWheel = currentModWheel;
    buf.snapAftertouch = currentAftertouch;
    buf.snapSustainPedal = currentSustainPedal;
    buf.snapPeakLevel = currentPeakLevel;
    buf.polyChordNoteCount = polyChordNoteCount;

    auto &diag = buf.diagnosticSnapshot;
    diag.blockCounter = telemetryBuffers[readIdx].diagnosticSnapshot.blockCounter + 1;
    diag.timestamp = diag.blockCounter;
    diag.vcfOversample = voices[0].params.vcfOversample;
    diag.vcfVoicingMode = voices[0].params.vcfVoicingMode;
    diag.driftAmount = voices[0].params.paramDrift;

    diag.pitchBend = buf.snapPitchBend;
    diag.modWheel = buf.snapModWheel;
    diag.aftertouch = buf.snapAftertouch;
    diag.sustainPedal = buf.snapSustainPedal;
    diag.peakLevel = buf.snapPeakLevel;
    diag.voiceMode = voiceMode;

    diag.polyChordNoteCount = polyChordNoteCount;

    for (int i = 0; i < kNumVoices; ++i)
    {
        diag.voiceSnapshots[i] = voices[i].getDiagnosticSnapshot(i);
    }

    auto &shared = buf.sharedSnapshot;
    shared.vuLeft = currentPeakLevel;
    shared.vuRight = currentPeakLevel;
    shared.peakLeft = currentPeakLevel;
    shared.peakRight = currentPeakLevel;
    uint32_t activeCount = 0;
    for (int i = 0; i < kNumVoices; ++i)
    {
        const bool act = buf.voiceSnapshots[i].active;
        shared.voiceActive[static_cast<size_t>(i)] = act;
        shared.voiceNote[static_cast<size_t>(i)] =
            act && buf.voiceSnapshots[i].midiNote >= 0 ? static_cast<uint8_t>(buf.voiceSnapshots[i].midiNote) : 0u;
        shared.voiceVelocity[static_cast<size_t>(i)] = buf.voiceSnapshots[i].velocity;
        shared.voiceEnvelopeAmp[static_cast<size_t>(i)] = voices[i].getVcaEnvelopeLevel();
        shared.voiceEnvelopeFilter[static_cast<size_t>(i)] = voices[i].getVcfEnvelopeLevel();
        if (act)
            ++activeCount;
    }
    shared.activeVoiceCount = activeCount;
    shared.currentArpStep = 0;
    shared.currentModSeqStep = controlSequencer.getCurrentStep();
    shared.isArpActive = arpeggiator.isActive();
    shared.isModSeqActive = controlSequencer.isEnabled();

    activeTelemetryIndex.store(writeIdx, std::memory_order_release);
}

EngineDiagnosticSnapshot SynthEngine::getDiagnosticSnapshot() const
{
    const int idx = activeTelemetryIndex.load(std::memory_order_acquire);
    return telemetryBuffers[idx].diagnosticSnapshot;
}

void SynthEngine::panic()
{
    const abd::synth::SpinLock::ScopedTryLockType processTryLock(engineProcessSpinLock);
    if (!processTryLock.isLocked())
    {
        pendingPanic.store(true, std::memory_order_release);
        return;
    }

    for (int i = 0; i < kNumVoices; ++i)
    {
        voices[i].stopNote(true);
    }
    voiceAlloc.reset();
    arpeggiator.allNotesOff();

    std::memset(polyChordHeldNotes, 0, sizeof(polyChordHeldNotes));
    polyChordNoteCount = 0;

    std::memset(monoHeldNotes, 0, sizeof(monoHeldNotes));
    monoHeldNoteCount = 0;

    sustainLatchCount = 0;
    currentPeakLevel = 0.0f;

    for (int b = 0; b < 2; ++b)
    {
        telemetryBuffers[b].polyChordNoteCount = 0;
        telemetryBuffers[b].snapPeakLevel = 0.0f;
        for (int i = 0; i < kNumVoices; ++i)
        {
            telemetryBuffers[b].voiceSnapshots[i].active = false;
            telemetryBuffers[b].voiceSnapshots[i].midiNote = -1;
        }
    }
}

void SynthEngine::resetMidiControllers()
{
    const abd::synth::SpinLock::ScopedTryLockType processTryLock(engineProcessSpinLock);
    if (!processTryLock.isLocked())
    {
        pendingResetControllers.store(true, std::memory_order_release);
        return;
    }

    currentPitchBend = 0.0f;
    currentModWheel = 0.0f;
    currentAftertouch = 0.0f;
    currentSustainPedal = 0.0f;
    currentFootController = 0.0f;
    currentBreathController = 0.0f;
    currentExpressionPedal = 0.0f;
    sustainLatchCount = 0;

    // Propagar a todas las voces activas para que el cambio tenga efecto inmediato
    for (int i = 0; i < kNumVoices; ++i)
    {
        voices[i].setExternalModulation(ModSource::kPitchBend, 0.0f);
        voices[i].setExternalModulation(ModSource::kModWheel, 0.0f);
        voices[i].setExternalModulation(ModSource::kKeyPressure, 0.0f);
        voices[i].setExternalModulation(ModSource::kSustainPedal, 0.0f);
        voices[i].setExternalModulation(ModSource::kFootController, 0.0f);
        voices[i].setExternalModulation(ModSource::kBreathController, 0.0f);
        voices[i].setExternalModulation(ModSource::kExpressionPedal, 0.0f);
    }
}
}  // namespace ABD
