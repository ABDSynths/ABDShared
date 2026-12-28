#include <algorithm>
#include <cstring>
#include "SynthEngine.h"

namespace ABD
{
void SynthEngine::triggerChordForRoot(int rootNote, int numChordNotes, const int *intervals, float velocity)
{
    int voicesPerNote = getVoicesPerNote(voiceMode);

    for (int iv = 0; iv < numChordNotes && intervals[iv] >= 0; ++iv)
    {
        int chordNote = std::clamp(rootNote + intervals[iv], 0, 127);

        // En modos multi-voz (Unison / Mono2..6), si la nota ya tenía voces activas,
        // liberarlas primero para que findFreeVoice(-1) asigne voicesPerNote voces distintas
        // en vez de auto-robar la primera voz en cada iteración del bucle.
        if (voicesPerNote > 1)
        {
            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive() && voices[i].getMidiNote() == chordNote)
                {
                    voices[i].stopNote(true);
                    voiceAlloc.markSlotReleased(i);
                }
            }
        }

        for (int v = 0; v < voicesPerNote; ++v)
        {
            int voiceIdx = findFreeVoice((voicesPerNote > 1) ? -1 : chordNote);
            if (voiceIdx < 0 || voiceIdx >= kNumVoices)
                break;

            float detuneST = 0.0f;
            float panPos = 0.5f;
            if (voicesPerNote > 1)
            {
                getUnisonParams(v, voicesPerNote, detuneST, panPos);
            }
            else
            {
                // En modos polifónicos (voicesPerNote == 1), Pan Spread distribuye las 12 voces
                // de forma alterna L/R para mantener el balance estéreo estático balanceado:
                // Voces pares hacia la izquierda, impares hacia la derecha.
                static constexpr float kPolyVoicePan[12] = {
                    0.35f, 0.65f, 0.20f, 0.80f, 0.05f, 0.95f, 0.40f, 0.60f, 0.25f, 0.75f, 0.10f, 0.90f};
                panPos = kPolyVoicePan[std::clamp(voiceIdx, 0, kNumVoices - 1)];
            }

            voices[voiceIdx].unisonDetuneSemitones = detuneST;
            voices[voiceIdx].unisonPanPosition = panPos;
            if (voices[voiceIdx].isActive())
            {
                voices[voiceIdx].stopNote(true);
                voiceAlloc.markSlotReleased(voiceIdx);
            }
            voices[voiceIdx].startNote(chordNote, velocity, (float) voiceIdx / (float) (kNumVoices - 1));
            voices[voiceIdx].setRootNote(rootNote);
            voiceAlloc.commitAllocation(voiceIdx, chordNote);

            voices[voiceIdx].setExternalModulation(ModSource::kPitchBend, currentPitchBend);
            voices[voiceIdx].setExternalModulation(ModSource::kModWheel, currentModWheel);
            voices[voiceIdx].setExternalModulation(ModSource::kKeyPressure, currentAftertouch);
            voices[voiceIdx].setExternalModulation(ModSource::kSustainPedal, currentSustainPedal);
            voices[voiceIdx].setExternalModulation(ModSource::kFootController, currentFootController);
            voices[voiceIdx].setExternalModulation(ModSource::kBreathController, currentBreathController);
            voices[voiceIdx].setExternalModulation(ModSource::kExpressionPedal, currentExpressionPedal);
            voices[voiceIdx].setExternalModulation(ModSource::kCC_X, currentCC_X);
            voices[voiceIdx].setExternalModulation(ModSource::kCC_Y, currentCC_Y);
            voices[voiceIdx].setExternalModulation(ModSource::kCC_Z, currentCC_Z);
            voices[voiceIdx].setExternalModulation(ModSource::kUniVoice,
                                                   (voicesPerNote > 1) ? ((float) v / (float) (voicesPerNote - 1))
                                                                       : ((float) voiceIdx / (float) (kNumVoices - 1)));
        }
    }
}

void SynthEngine::triggerNote(int midiNoteNumber, float velocity)
{
    // --- Chord Memory / Poly Chord expansion ---
    if (chordEnable || polyChordEnable)
    {
        int numChordNotes = 0;
        const int *intervals = getChordIntervals(chordType, numChordNotes);

        if (polyChordEnable)
        {
            // Poly Chord: acumular notas raíz
            if (polyChordNoteCount < kMaxChordNotes)
            {
                bool alreadyHeld = false;
                for (int h = 0; h < polyChordNoteCount; ++h)
                {
                    if (polyChordHeldNotes[h] == midiNoteNumber)
                    {
                        alreadyHeld = true;
                        break;
                    }
                }
                if (!alreadyHeld)
                {
                    polyChordHeldNotes[polyChordNoteCount++] = midiNoteNumber;
                }
            }

            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive())
                {
                    voices[i].stopNote(true);
                    voiceAlloc.markSlotReleased(i);
                }
            }

            for (int h = 0; h < polyChordNoteCount; ++h)
            {
                triggerChordForRoot(polyChordHeldNotes[h], numChordNotes, intervals, velocity);
            }
        }
        else
        {
            if (voiceMode >= 6 && voiceMode <= 10)
            {
                for (int i = 0; i < kNumVoices; ++i)
                {
                    if (voices[i].isActive())
                    {
                        voices[i].stopNote(true);
                        voiceAlloc.markSlotReleased(i);
                    }
                }
            }
            triggerChordForRoot(midiNoteNumber, numChordNotes, intervals, velocity);
        }

        pendingNoteOnNote.store(midiNoteNumber, std::memory_order_release);
        pendingNoteOnVel.store(velocity, std::memory_order_release);
        return;
    }

    // --- Normal note trigger (no chord) ---
    int voicesPerNote = getVoicesPerNote(voiceMode);

    if (voiceMode >= 6 && voiceMode <= 10)
    {
        bool alreadyHeld = false;
        for (int h = 0; h < monoHeldNoteCount; ++h)
        {
            if (monoHeldNotes[h] == midiNoteNumber)
            {
                alreadyHeld = true;
                break;
            }
        }
        if (!alreadyHeld && monoHeldNoteCount < 12)
            monoHeldNotes[monoHeldNoteCount++] = midiNoteNumber;

        bool shouldPlay = true;
        if (notePriority == 0 && monoHeldNoteCount > 1)
        {
            for (int h = 0; h < monoHeldNoteCount; ++h)
            {
                if (monoHeldNotes[h] < midiNoteNumber)
                {
                    shouldPlay = false;
                    break;
                }
            }
        }
        else if (notePriority == 1 && monoHeldNoteCount > 1)
        {
            for (int h = 0; h < monoHeldNoteCount; ++h)
            {
                if (monoHeldNotes[h] > midiNoteNumber)
                {
                    shouldPlay = false;
                    break;
                }
            }
        }

        if (shouldPlay)
        {
            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive())
                {
                    voices[i].stopNote(true);
                    voiceAlloc.markSlotReleased(i);
                }
            }
        }
        else
        {
            monoHeldNoteCount--;
            return;
        }
    }

    pendingNoteOnNote.store(midiNoteNumber, std::memory_order_release);
    pendingNoteOnVel.store(velocity, std::memory_order_release);

    // En modos multi-voz (Unison / Mono2..6), si la misma nota ya estaba activa,
    // liberarla antes del bucle para que findFreeVoice(-1) asigne voicesPerNote
    // voces distintas en lugar de auto-robar siempre la misma voz (Repeated Note Protection).
    if (voicesPerNote > 1)
    {
        for (int i = 0; i < kNumVoices; ++i)
        {
            if (voices[i].isActive() && voices[i].getMidiNote() == midiNoteNumber)
            {
                voices[i].stopNote(true);
                voiceAlloc.markSlotReleased(i);
            }
        }
    }

    for (int v = 0; v < voicesPerNote; ++v)
    {
        int voiceIdx = findFreeVoice((voicesPerNote > 1) ? -1 : midiNoteNumber);
        if (voiceIdx < 0 || voiceIdx >= kNumVoices)
            break;

        float voiceNormalized = (float) voiceIdx / (float) (kNumVoices - 1);
        float detuneST = 0.0f;
        float panPos = 0.5f;
        if (voicesPerNote > 1)
        {
            getUnisonParams(v, voicesPerNote, detuneST, panPos);
        }
        else
        {
            // En modos polifónicos (voicesPerNote == 1), Pan Spread distribuye las 12 voces
            // de forma alterna L/R para mantener el balance estéreo estático balanceado:
            // Voces pares hacia la izquierda, impares hacia la derecha.
            static constexpr float kPolyVoicePan[12] = {
                0.35f, 0.65f, 0.20f, 0.80f, 0.05f, 0.95f, 0.40f, 0.60f, 0.25f, 0.75f, 0.10f, 0.90f};
            panPos = kPolyVoicePan[std::clamp(voiceIdx, 0, kNumVoices - 1)];
        }

        voices[voiceIdx].unisonDetuneSemitones = detuneST;
        voices[voiceIdx].unisonPanPosition = panPos;
        if (voices[voiceIdx].isActive())
        {
            voices[voiceIdx].stopNote(true);
            voiceAlloc.markSlotReleased(voiceIdx);
        }
        voices[voiceIdx].startNote(midiNoteNumber, velocity, voiceNormalized);
        voices[voiceIdx].setRootNote(midiNoteNumber);
        voiceAlloc.commitAllocation(voiceIdx, midiNoteNumber);

        voices[voiceIdx].setExternalModulation(ModSource::kPitchBend, currentPitchBend);
        voices[voiceIdx].setExternalModulation(ModSource::kModWheel, currentModWheel);
        voices[voiceIdx].setExternalModulation(ModSource::kKeyPressure, currentAftertouch);
        voices[voiceIdx].setExternalModulation(ModSource::kSustainPedal, currentSustainPedal);
        voices[voiceIdx].setExternalModulation(ModSource::kFootController, currentFootController);
        voices[voiceIdx].setExternalModulation(ModSource::kBreathController, currentBreathController);
        voices[voiceIdx].setExternalModulation(ModSource::kExpressionPedal, currentExpressionPedal);
        voices[voiceIdx].setExternalModulation(ModSource::kCC_X, currentCC_X);
        voices[voiceIdx].setExternalModulation(ModSource::kCC_Y, currentCC_Y);
        voices[voiceIdx].setExternalModulation(ModSource::kCC_Z, currentCC_Z);
        voices[voiceIdx].setExternalModulation(
            ModSource::kUniVoice, (voicesPerNote > 1) ? ((float) v / (float) (voicesPerNote - 1)) : voiceNormalized);
    }
}
}  // namespace ABD
