#pragma once

#include <SynthCore/AudioThreadSnapshot.h>
#include <cstdint>
#include "Core/DiagnosticSnapshots.h"

namespace ABD
{

/**
 * @brief Puntos de inyección de tono diagnóstico de 440 Hz en el pipeline DSP.
 */
enum class DiagnosticTonePoint
{
    Disabled = 0,
    PostMasterVolume = 1,  // Salida final post-FX y post-Master Volume
    PreMasterVolume = 2,   // Post-FX, antes del Master Volume
    PreEffects = 3,        // Post-VCA/HPF (suma de voces), antes del FXEngine
    PreFilter = 4,         // Dentro de SynthVoice: reemplaza salida de osciladores antes del VCF
    PreAmp = 5             // Dentro de SynthVoice: reemplaza salida del VCF antes del VCA
};

struct SynthEngineVoiceSnapshot
{
    bool active = false;
    int midiNote = -1;
    float velocity = 0.0f;
    float detuneSemitones = 0.0f;
    float panPosition = 0.5f;
    float voicePanSpread = 0.0f;
    float modOsc1DetuneSemitones = 0.0f;
    float modOsc2DetuneSemitones = 0.0f;
    float modPan = 0.5f;
    float modVcfCutoffHz = 1000.0f;
};

struct SynthEngineTelemetryBuffer
{
    static constexpr int kTelemetryVoices = 12;
    SynthEngineVoiceSnapshot voiceSnapshots[kTelemetryVoices];
    float snapPitchBend = 0.0f;
    float snapModWheel = 0.0f;
    float snapAftertouch = 0.0f;
    float snapSustainPedal = 0.0f;
    float snapPeakLevel = 0.0f;
    int polyChordNoteCount = 0;
    EngineDiagnosticSnapshot diagnosticSnapshot;
    abd::synth::AudioThreadSnapshot sharedSnapshot {};
};

struct SynthEngineLfoSyncState
{
    float rawRate1 = 0.0f, rawRate2 = 0.0f;
    float rateHz1 = 1.0f, rateHz2 = 1.0f;
    float delaySec1 = 0.0f, delaySec2 = 0.0f;
    float slew1 = 0.0f, slew2 = 0.0f;
    int shape1 = 0, shape2 = 0;
    bool keySync1 = false, keySync2 = false;
    bool extMode1 = false, extMode2 = false;
    bool tempoSync1 = false, tempoSync2 = false;
    int syncDiv1 = 7, syncDiv2 = 7;
    int keySyncMode1 = 0, keySyncMode2 = 0;
    bool pulse25_1 = false, pulse25_2 = false;
    bool bipolar1 = true, bipolar2 = true;
    float depth1 = 1.0f, depth2 = 1.0f;
    bool envChanged[3] = {false, false, false};
};

struct SynthEngineCachedModSlot
{
    int src = -1;
    int dest = -1;
    float amount = 0.0f;
};

struct SynthEngineCachedEnvRaw
{
    float att = -1.0f, dec = -1.0f, sus = -1.0f, rel = -1.0f;
    float attC = -1.0f, decC = -1.0f, susC = -1.0f, relC = -1.0f;
    float attSec = 0.01f, decSec = 0.1f, susLvl = 1.0f, relSec = 0.1f;
    float attCurve = 0.5f, decCurve = 0.5f, susCurve = 0.5f, relCurve = 0.5f;
};

}  // namespace ABD
