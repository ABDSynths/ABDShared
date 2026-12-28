#pragma once

namespace ABD
{

// Parámetros de calibración para el filtro (extraídos del CalibrationSpec)
struct SynthVoiceFilterCalibrationParams
{
    float vcfMinHz, vcfCurveBase;
    float keytrackRefHz, keytrackAmountScale;
    float pitchBendCutoffScale;
    float hpfMinHz, hpfMaxHz, hpfModScaleHz;
    float cutoffDriftScale, resonanceDriftScale;
};

// Parámetros base del sintetizador (sincronizados desde el Engine)
struct SynthVoiceParams
{
    // OSC
    bool osc1SawEnable = true;
    bool osc1PulseEnable = false;
    float osc1PwmAmount = 0.5f;
    int osc1Range = 1;  // 0=16', 1=8', 2=4'
    float osc1PitchMod = 0.0f;
    int osc1PmSource = 0;            // 0-6: LFO1, LFO2, Env1, Env2, Env3, LFO1Uni, LFO2Uni
    int osc1PwmSource = 0;           // 0-5: Manual, LFO1, LFO2, Env1, Env2, Env3
    int osc1PmMode = 0;              // 0=OSC1+2, 1=OSC1 Only
    float osc1LfoAftertouch = 0.0f;  // 0-1: depth for aftertouch → pitch mod
    float osc1LfoModwheel = 0.0f;    // 0-1: depth for mod wheel → pitch mod

    float osc2Pitch = 0.0f;
    float osc2ToneMod = 0.0f;
    float osc2Level = 0.5f;
    float osc2PitchMod = 0.0f;
    int osc2Range = 1;
    int osc2PmSource = 0;              // 0-6: LFO1, LFO2, Env1, Env2, Env3, LFO1Uni, LFO2Uni
    int osc2TpmSource = 0;             // 0-5: Manual, LFO1, LFO2, Env1, Env2, Env3
    float osc2AftertouchPitch = 0.0f;  // 0-1: depth for aftertouch → pitch mod
    float osc2ModwheelPitch = 0.0f;    // 0-1: depth for mod wheel → pitch mod

    bool oscSync = false;
    float noiseLevel = 0.0f;
    float subLevel = 0.0f;  // 0-1, Sub Oscillator level (square wave, 1 octave down)

    // Filtros
    float vcfCutoff = 1.0f;
    float vcfResonance = 0.0f;
    int vcfModel = 0;        // 0=DM12 OTA, 1=Moog Ladder, 2=Korg MS-20
    int vcfMoogSubMode = 0;  // 0=LP, 1=BP, 2=HP (Moog sub-type)
    int vcfKorgSubMode = 0;  // 0=K35 LP, 1=K35 HP (Korg sub-type)
    int vcfPoleMode = 1;     // 24dB
    int vcfOversample = 1;   // 1x/2x/4x oversampling
    int vcfVoicingMode = 0;  // 0=DeepMind, 1=Juno106
    float vcfEnvDepth = 0.0f;
    float vcfEnvVel = 0.0f;
    float vcfLfoDepth = 0.0f;
    int vcfLfoSelect = 0;
    int vcfEnvPolarity = 1;  // Normal
    float vcfKeyTrack = 0.0f;
    float vcfPitchBend = 0.0f;
    float vcfAftertouchLfo = 0.0f;  // 0-1: aftertouch → LFO depth on cutoff
    float vcfModwheelLfo = 0.0f;    // 0-1: mod wheel → LFO depth on cutoff

    float hpfCutoff = 20.0f;
    bool hpfBassBoost = false;
    float hpfBassBoostGain = 1.0f;

    // VCA
    float vcaLevel = 0.8f;
    int vcaMode = 0;  // Transparent
    float vcaEnvDepth = 1.0f;
    float vcaVelSens = 0.0f;

    // Forma de onda base de los LFO (0..6). La matriz la desplaza en
    // kLfo1Shape / kLfo2Shape, por eso el valor del patch vive en params.
    int lfo1Shape = 0;
    int lfo2Shape = 0;

    // Analog Drift
    float voiceDrift = 0.0f;  // 0-1, pitch instability
    float paramDrift = 0.0f;  // 0-1, filter/env instability
    float driftRate = 0.0f;   // 0-1, speed of drift fluctuations

    // Portamento / Glide
    float portaTime = 0.0f;    // 0-1, glide time
    int portaMode = 0;         // 0-9, mode selector
    float portaOscBal = 0.0f;  // -128..127, OSC1/OSC2 balance during glide

    // Pitch Bend Range (semitonos)
    float pitchBendUp = 2.0f;    // 0-24, max upward bend
    float pitchBendDown = 2.0f;  // 0-24, max downward bend

    // Trigger Mode & Key Reset
    int triggerMode = 0;       // 0=Mono, 1=Retrig, 2=Legato, 3=One-shot
    bool oscKeyReset = false;  // reset oscillator phase on key down

    // Envelope trigger modes (0=Key, 1=LFO1, 2=LFO2, 3=Loop, 4=Seq)
    int env1TriggerMode = 0;  // ENV1 (VCA) trigger mode
    int env2TriggerMode = 0;  // ENV2 (VCF) trigger mode
    int env3TriggerMode = 0;  // ENV3 (MOD) trigger mode

    // LFO Arp Sync
    bool lfo1ArpSync = false;  // LFO1 sync to arpeggiator clock
    bool lfo2ArpSync = false;  // LFO2 sync to arpeggiator clock
    // LFO Extended Mode (Fase 9 - LfoAnalog ampliado)
    bool lfo1ExtMode = false, lfo2ExtMode = false;
    bool lfo1TempoSync = false, lfo2TempoSync = false;
    bool lfo1Bipolar = true, lfo2Bipolar = true;
    float lfo1Depth = 1.0f, lfo2Depth = 1.0f;
};

}  // namespace ABD
