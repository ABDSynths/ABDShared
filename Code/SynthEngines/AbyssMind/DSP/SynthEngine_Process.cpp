#include <algorithm>
#include <cassert>
#include "DmDSPHelpers.h"
#include "SynthEngine.h"

namespace ABD
{

void SynthEngine::processSubBlock(abd::synth::AudioBlockView &buffer,
                                  const abd::synth::MidiEvent *midiEvents,
                                  int numMidiEvents,
                                  int chunkStart,
                                  int totalBlockSamples,
                                  bool isLastChunk)
{
    const int numSamples = buffer.getNumSamples();
    assert(numSamples <= globalLfo1Buffer.size());
    const int chunkEnd = chunkStart + numSamples;
    const DiagnosticTonePoint diagPoint = diagTonePoint_.load(std::memory_order_relaxed);
    const float diagFreq = testToneFrequency_.load(std::memory_order_relaxed);
    const float diagLevel = testToneLevel_.load(std::memory_order_relaxed);

    // Aplicar arp sync a LFOs globales solo si alguna voz lo tiene activo
    // (usa la tabla de Clock Divide del hardware, rate por-LFO distinto)
    if (arpSyncActive)
    {
        if (!(lfo1ExtMode && lfo1TempoSync))
            globalLfo1.setRate(globalLfo1ArpSyncHz);
        if (!(lfo2ExtMode && lfo2TempoSync))
            globalLfo2.setRate(globalLfo2ArpSyncHz);
    }

    syncExtendedLfosToTransport(chunkStart);

    // Avanzar LFOs globales muestra a muestra para todo el bloque
    for (int s = 0; s < numSamples; ++s)
    {
        globalLfo1Buffer.set(s, globalLfo1.nextSample());
        globalLfo2Buffer.set(s, globalLfo2.nextSample());
    }

    // Resolver modulación de Arp Gate (71) y Seq Slew (72) desde fuentes comunes
    // ANTES de procesar el MIDI del bloque (ver SynthEngineUnitTests_ArpSeq.cpp:106-108 y 647-649).
    const bool arpOn = arpeggiator.isEnabled();
    const bool seqOn = controlSequencer.isEnabled();

    {
        float arpCommonSources[(int) ModSource::kMaxSources] = {};
        arpCommonSources[(int) ModSource::kPitchBend] = currentPitchBend;
        arpCommonSources[(int) ModSource::kModWheel] = currentModWheel;
        arpCommonSources[(int) ModSource::kKeyPressure] = currentAftertouch;
        arpCommonSources[(int) ModSource::kSustainPedal] = currentSustainPedal;
        arpCommonSources[(int) ModSource::kFootController] = currentFootController;
        arpCommonSources[(int) ModSource::kBreathController] = currentBreathController;
        arpCommonSources[(int) ModSource::kExpressionPedal] = currentExpressionPedal;
        arpCommonSources[(int) ModSource::kCC_X] = currentCC_X;
        arpCommonSources[(int) ModSource::kCC_Y] = currentCC_Y;
        arpCommonSources[(int) ModSource::kCC_Z] = currentCC_Z;
        arpCommonSources[(int) ModSource::kLFO1Fade] = globalLfo1.getFadeGain();
        arpCommonSources[(int) ModSource::kLFO2Fade] = globalLfo2.getFadeGain();
        if (numSamples > 0)
        {
            arpCommonSources[(int) ModSource::kLFO1] = globalLfo1Buffer[0];
            arpCommonSources[(int) ModSource::kLFO2] = globalLfo2Buffer[0];
            arpCommonSources[(int) ModSource::kLFO1Uni] =
                lfo1Bipolar ? (globalLfo1Buffer[0] * 0.5f + 0.5f) : globalLfo1Buffer[0];
            arpCommonSources[(int) ModSource::kLFO2Uni] =
                lfo2Bipolar ? (globalLfo2Buffer[0] * 0.5f + 0.5f) : globalLfo2Buffer[0];
        }
        fillLeadVoiceSources(arpCommonSources);

        const float gateMod = modMatrix.getModulationValue(ModDestination::kArpGate, arpCommonSources);
        arpeggiator.setGate(std::clamp(arpGateBase + gateMod, 0.0f, 1.0f));

        const float slewMod = modMatrix.getModulationValue(ModDestination::kSeqSlew, arpCommonSources);
        controlSequencer.setSlewModulation(slewMod);
    }

    // Pre-calcular buffer del ControlSequencer y pulsos de avance de paso (Seq Step trigger)
    const uint8_t *seqTrigPtr = nullptr;
    if (seqOn)
    {
        for (int s = 0; s < numSamples; ++s)
        {
            const int prevStep = controlSequencer.getCurrentStep();
            const float val = controlSequencer.nextSample();
            const int curStep = controlSequencer.getCurrentStep();
            controlSeqBuffer.set(s, val);
            controlSeqTriggerBuffer.set(s, (curStep != prevStep) ? 1 : 0);
        }
        seqTrigPtr = controlSeqTriggerBuffer.getRawDataPointer();
    }
    else
    {
        for (int s = 0; s < numSamples; ++s)
        {
            controlSeqBuffer.set(s, 0.0f);
            controlSeqTriggerBuffer.set(s, 0);
        }
    }

    buffer.clear();

    // 2. Procesar eventos MIDI en orden cronológico con timing a nivel de muestra.
    int renderPos = 0;
    const float *seqPtr = controlSeqBuffer.getRawDataPointer();

    auto renderSegment = [&](int endPos)
    {
        endPos = std::clamp(endPos, renderPos, numSamples);
        if (endPos <= renderPos)
            return;

        float *outL = (buffer.getNumChannels() > 0) ? buffer.getWritePointer(0) : nullptr;
        float *outR = (buffer.getNumChannels() > 1) ? buffer.getWritePointer(1) : nullptr;
        for (int i = 0; i < kNumVoices; ++i)
            voices[i].process(outL,
                              outR,
                              renderPos,
                              endPos - renderPos,
                              modMatrix,
                              globalLfo1Buffer.getRawDataPointer(),
                              globalLfo2Buffer.getRawDataPointer(),
                              lfo1MonoMode,
                              lfo2MonoMode,
                              seqPtr,
                              seqTrigPtr);
        renderPos = endPos;
    };

    auto renderTo = [&](int endPos)
    {
        endPos = std::clamp(endPos, renderPos, numSamples);
        if (endPos <= renderPos)
            return;

        if (arpOn)
        {
            const int segOrigin = renderPos;
            const int segLen = endPos - renderPos;
            arpeggiator.generate(segLen,
                                 [&](const Arpeggiator::NoteEvent &ev)
                                 {
                                     const int absSample = std::clamp(segOrigin + ev.sampleOffset, segOrigin, endPos);
                                     renderSegment(absSample);
                                     if (ev.isNoteOn)
                                         triggerNote(ev.note, ev.velocity);
                                     else
                                         releaseNote(ev.note);
                                 });
        }

        renderSegment(endPos);
    };

    for (int e = 0; e < numMidiEvents; ++e)
    {
        const auto &msg = midiEvents[e];
        const int rawPos = std::clamp(msg.samplePosition, 0, totalBlockSamples);
        if (rawPos < chunkStart)
            continue;
        if (isLastChunk ? (rawPos > chunkEnd) : (rawPos >= chunkEnd))
            continue;

        int samplePosition = rawPos - chunkStart;

        // Renderizar hasta el instante del evento para que tome efecto en su muestra exacta
        renderTo(samplePosition);

        if (msg.isNoteOn())
        {
            int transposedNote = std::clamp(msg.getNoteNumber() + transposeSemitones, 0, 127);
            if (arpOn)
                arpeggiator.noteOn(transposedNote, msg.getFloatVelocity());
            else
                triggerNote(transposedNote, msg.getFloatVelocity());
        }
        else if (msg.isNoteOff())
        {
            int transposedNote = std::clamp(msg.getNoteNumber() + transposeSemitones, 0, 127);
            float relVel = msg.getFloatVelocity();
            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive() && voices[i].getRootNote() == transposedNote)
                    voices[i].setExternalModulation(ModSource::kReleaseVelocity, relVel);
            }
            if (arpOn)
                arpeggiator.noteOff(transposedNote);
            else
                releaseNote(transposedNote);
        }
        else if (msg.isPitchWheel())
        {
            // Mapear Pitch Wheel a bipolar [-1.0f, 1.0f]
            currentPitchBend = (float) msg.getPitchWheelValue() / 8192.0f - 1.0f;
            for (int i = 0; i < kNumVoices; ++i)
                voices[i].setExternalModulation(ModSource::kPitchBend, currentPitchBend);
        }
        else if (msg.isController())
        {
            int ccNum = msg.getControllerNumber();
            float ccVal = (float) msg.getControllerValue() / 127.0f;

            if (ccNum == 1)  // Mod Wheel
            {
                currentModWheel = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kModWheel, currentModWheel);
            }
            else if (ccNum == 2)  // Breath Controller
            {
                currentBreathController = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kBreathController, currentBreathController);
            }
            else if (ccNum == 4)  // Foot Controller
            {
                currentFootController = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kFootController, currentFootController);
            }
            else if (ccNum == 11)  // Expression Pedal
            {
                currentExpressionPedal = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kExpressionPedal, currentExpressionPedal);
            }
            else if (ccNum == 64)  // Sustain Pedal (latch)
            {
                bool pedalWasDown = currentSustainPedal >= 0.5f;
                bool pedalIsDown = ccVal >= 0.5f;  // CC64 ≥ 64 = pressed
                currentSustainPedal = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kSustainPedal, currentSustainPedal);
                // Latch release: only notes whose key was let go while the
                // pedal was held enter their release phase now.
                if (pedalWasDown && !pedalIsDown)
                    releaseSustainLatchedNotes();
            }
            else if (ccNum == 115)  // Ctrl X (CC 115)
            {
                currentCC_X = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kCC_X, currentCC_X);
            }
            else if (ccNum == 116)  // Ctrl Y (CC 116)
            {
                currentCC_Y = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kCC_Y, currentCC_Y);
            }
            else if (ccNum == 117)  // Ctrl Z (CC 117)
            {
                currentCC_Z = ccVal;
                for (int i = 0; i < kNumVoices; ++i)
                    voices[i].setExternalModulation(ModSource::kCC_Z, currentCC_Z);
            }
        }
        else if (msg.isChannelPressure())  // Channel Aftertouch (monophonic)
        {
            currentAftertouch = (float) msg.getChannelPressureValue() / 127.0f;
            for (int i = 0; i < kNumVoices; ++i)
                voices[i].setExternalModulation(ModSource::kKeyPressure, currentAftertouch);
        }
        else if (msg.isAftertouch())  // Polyphonic Key Pressure (per-note aftertouch)
        {
            int targetNote = std::clamp(msg.getNoteNumber() + transposeSemitones, 0, 127);
            float polyAt = (float) msg.getAfterTouchValue() / 127.0f;
            currentAftertouch = polyAt;
            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive()
                    && (voices[i].getMidiNote() == targetNote || voices[i].getRootNote() == targetNote))
                    voices[i].setExternalModulation(ModSource::kKeyPressure, polyAt);
            }
        }
    }

    // Renderizar el tramo final tras el último evento MIDI
    renderTo(numSamples);

    int activeCount = 0;
    processSubBlockPostVoiceBus(buffer, numSamples, diagPoint, diagFreq, diagLevel, activeCount);
    processSubBlockOutputBus(buffer, numSamples, diagPoint, diagFreq, diagLevel, activeCount);
}

}  // namespace ABD
