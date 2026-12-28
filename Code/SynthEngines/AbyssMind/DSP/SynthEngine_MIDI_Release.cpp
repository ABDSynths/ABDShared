#include <algorithm>
#include <cstring>
#include "SynthEngine.h"

namespace ABD
{
void SynthEngine::releaseNote(int midiNoteNumber)
{
    // Sustain pedal latch: a key released while the pedal is down does NOT
    // enter its release phase — the envelope stays at sustain. The note is
    // remembered and released when the pedal goes up (releaseSustainLatchedNotes).
    if (currentSustainPedal >= 0.5f)
    {
        bool anyVoiceActive = false;
        for (int i = 0; i < kNumVoices; ++i)
        {
            if (voices[i].isActive() && voices[i].getRootNote() == midiNoteNumber)
            {
                anyVoiceActive = true;
                break;
            }
        }
        if (anyVoiceActive && !isSustainLatched(midiNoteNumber) && sustainLatchCount < 128)
            sustainLatchedNotes[sustainLatchCount++] = midiNoteNumber;
        return;
    }

    if (polyChordEnable)
    {
        for (int h = 0; h < polyChordNoteCount; ++h)
        {
            if (polyChordHeldNotes[h] == midiNoteNumber)
            {
                for (int r = h; r < polyChordNoteCount - 1; ++r)
                    polyChordHeldNotes[r] = polyChordHeldNotes[r + 1];
                polyChordNoteCount--;
                break;
            }
        }

        if (polyChordNoteCount == 0)
        {
            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive())
                {
                    voices[i].stopNote(false);
                    voiceAlloc.markSlotReleased(i);
                }
            }
        }
        else
        {
            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive() && voices[i].getRootNote() == midiNoteNumber)
                {
                    voices[i].stopNote(false);
                    voiceAlloc.markSlotReleased(i);
                }
            }
        }
        return;
    }

    // Mono mode
    if (voiceMode >= 6 && voiceMode <= 10)
    {
        for (int h = 0; h < monoHeldNoteCount; ++h)
        {
            if (monoHeldNotes[h] == midiNoteNumber)
            {
                for (int r = h; r < monoHeldNoteCount - 1; ++r)
                    monoHeldNotes[r] = monoHeldNotes[r + 1];
                monoHeldNoteCount--;
                break;
            }
        }

        if (monoHeldNoteCount > 0)
        {
            int nextNote = monoHeldNotes[0];
            if (notePriority == 1)
            {
                for (int h = 1; h < monoHeldNoteCount; ++h)
                    if (monoHeldNotes[h] > nextNote)
                        nextNote = monoHeldNotes[h];
            }
            else if (notePriority == 0)
            {
                for (int h = 1; h < monoHeldNoteCount; ++h)
                    if (monoHeldNotes[h] < nextNote)
                        nextNote = monoHeldNotes[h];
            }
            else
            {
                nextNote = monoHeldNotes[monoHeldNoteCount - 1];
            }

            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive())
                {
                    voices[i].stopNote(true);
                    voiceAlloc.markSlotReleased(i);
                }
            }
            triggerNote(nextNote, 0.8f);
            return;
        }

        for (int i = 0; i < kNumVoices; ++i)
        {
            if (voices[i].isActive())
            {
                voices[i].stopNote(false);
                voiceAlloc.markSlotReleased(i);
            }
        }
        return;
    }

    // Emitir note-off para la UI web
    pendingNoteOffNote.store(midiNoteNumber, std::memory_order_release);

    // Poly mode: liberar voces cuya nota raíz coincide con la nota liberada
    for (int i = 0; i < kNumVoices; ++i)
    {
        if (voices[i].isActive() && voices[i].getRootNote() == midiNoteNumber)
        {
            voices[i].stopNote(false);
            // Si la envolvente aún tiene cola audible, NO marcar como slot released inmediatamente,
            // dejando que el VoiceAllocator aplique el tier 4 (release-phase stealing por menor amplitud).
            if (!voices[i].isActive())
                voiceAlloc.markSlotReleased(i);
        }
    }
}

bool SynthEngine::isSustainLatched(int midiNoteNumber) const
{
    for (int i = 0; i < sustainLatchCount; ++i)
    {
        if (sustainLatchedNotes[i] == midiNoteNumber)
            return true;
    }
    return false;
}

void SynthEngine::releaseSustainLatchedNotes()
{
    const int count = sustainLatchCount;
    sustainLatchCount = 0;
    for (int i = 0; i < count; ++i)
        releaseNote(sustainLatchedNotes[i]);
}
}  // namespace ABD
