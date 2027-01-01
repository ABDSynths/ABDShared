#include "Matrix6kFactoryPresets.h"

#include <algorithm>
#include <cstring>

namespace abd::matrix6k::dsp
{
namespace
{
void setName(Matrix6kPatch& p, const char* txt) noexcept
{
    p.name.fill(' ');
    for (std::size_t i = 0; i < kPatchNameLen && txt[i] != '\0'; ++i)
        p.name[i] = txt[i];
    p.name[kPatchNameLen] = '\0';
}

Matrix6kFactoryPreset makePreset(const char* name, int cat, auto&& fn) noexcept
{
    Matrix6kPatch p {};
    setName(p, name);
    fn(p);
    return { name, cat, p };
}

std::array<Matrix6kFactoryPreset, kMatrixFactoryPresetCount> buildPresets() noexcept
{
    return { {
        makePreset("MTRXBRAS", 0, [](Matrix6kPatch& p) { // 01 Matrix Brass
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco1Shape = 8;
            p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = 8; p.dcoMix = 31;
            p.vcfFreq = 38; p.vcfRes = 18; p.fixedMods[kFixVcfEnv1] = 48;
            p.env[0].attack = 8; p.env[0].decay = 28; p.env[0].sustain = 34; p.env[0].release = 22;
            p.env[1].attack = 4; p.env[1].decay = 22; p.env[1].sustain = 56; p.env[1].release = 24;
            p.lfo[0].speed = 26; p.lfo[0].amplitude = 24; p.fixedMods[kFixDco1Lfo1] = 4; p.fixedMods[kFixDco2Lfo1] = -4;
            p.fixedMods[kFixVca1Velocity] = 20;
        }),
        makePreset("CEMSTRNG", 1, [](Matrix6kPatch& p) { // 02 Analog Strings
            p.dco1Freq = 0; p.dco1Waves = 3; p.dco1Pw = 28; p.dco1Shape = 14;
            p.dco2Freq = 0; p.dco2Waves = 3; p.dco2Detune = -10; p.dcoMix = 31;
            p.vcfFreq = 54; p.vcfRes = 10; p.fixedMods[kFixVcfEnv1] = 36;
            p.env[0].attack = 26; p.env[0].decay = 36; p.env[0].sustain = 42; p.env[0].release = 34;
            p.env[1].attack = 24; p.env[1].decay = 24; p.env[1].sustain = 58; p.env[1].release = 36;
            p.lfo[1].speed = 22; p.lfo[1].amplitude = 40; p.fixedMods[kFixDco1PwLfo2] = 28; p.fixedMods[kFixDco2PwLfo2] = -28;
            p.stereoSpread = 0.65f;
        }),
        makePreset("SUBBASS6", 3, [](Matrix6kPatch& p) { // 03 CEM Bass
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 31;
            p.dco2Freq = 12; p.dco2Waves = 2; p.dco2Detune = 5; p.dcoMix = 42;
            p.vcfFreq = 26; p.vcfRes = 24; p.fixedMods[kFixVcfEnv1] = 48;
            p.env[0].attack = 0; p.env[0].decay = 22; p.env[0].sustain = 10; p.env[0].release = 14;
            p.env[1].attack = 0; p.env[1].decay = 26; p.env[1].sustain = 44; p.env[1].release = 16;
            p.fixedMods[kFixVca1Velocity] = 24;
        }),
        makePreset("SYNCLEAD", 2, [](Matrix6kPatch& p) { // 04 Sync Lead
            p.dco1Freq = 0; p.dco1Waves = 2; p.syncMode = 3;
            p.dco2Freq = 7; p.dco2Waves = 2; p.dcoMix = 48;
            p.vcfFreq = 64; p.vcfRes = 24; p.fixedMods[kFixVcfEnv1] = 36;
            p.env[0].attack = 2; p.env[0].decay = 30; p.env[0].sustain = 20; p.env[0].release = 18;
            p.env[1].attack = 0; p.env[1].decay = 16; p.env[1].sustain = 63; p.env[1].release = 18;
            p.matrix[0] = { 1, 48, 1 }; p.portaRate = 14; p.legato = true;
        }),
        makePreset("WARMPAD ", 4, [](Matrix6kPatch& p) { // 05 Warm Pad
            p.dco1Freq = 0; p.dco1Waves = 3; p.dco1Pw = 22; p.dco1Shape = 20;
            p.dco2Freq = 12; p.dco2Waves = 2; p.dco2Detune = 9; p.dcoMix = 32;
            p.vcfFreq = 44; p.vcfRes = 16; p.fixedMods[kFixVcfEnv1] = 40;
            p.env[0].attack = 24; p.env[0].decay = 38; p.env[0].sustain = 38; p.env[0].release = 40;
            p.env[1].attack = 22; p.env[1].decay = 34; p.env[1].sustain = 56; p.env[1].release = 42;
            p.lfo[0].speed = 20; p.lfo[0].amplitude = 28; p.fixedMods[kFixDco1Lfo1] = 5; p.fixedMods[kFixDco2Lfo1] = -5;
            p.stereoSpread = 0.6f;
        }),
        makePreset("FASTPLCK", 5, [](Matrix6kPatch& p) { // 06 Poly Pluck
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 12; p.dco2Waves = 1; p.dco2Detune = 4; p.dcoMix = 38;
            p.vcfFreq = 28; p.vcfRes = 24; p.fixedMods[kFixVcfEnv1] = 54;
            p.env[0].attack = 0; p.env[0].decay = 16; p.env[0].sustain = 0; p.env[0].release = 14;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 0; p.env[1].release = 16;
            p.fixedMods[kFixVca1Velocity] = 28;
        }),
        makePreset("FLTRSWP ", 4, [](Matrix6kPatch& p) { // 07 Filter Sweep
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = 12; p.dcoMix = 31;
            p.vcfFreq = 30; p.vcfRes = 36; p.fixedMods[kFixVcfEnv1] = 54;
            p.env[0].attack = 28; p.env[0].decay = 38; p.env[0].sustain = 28; p.env[0].release = 36;
            p.env[1].attack = 16; p.env[1].decay = 30; p.env[1].sustain = 58; p.env[1].release = 38;
            p.stereoSpread = 0.55f;
        }),
        makePreset("FMBELL1K", 5, [](Matrix6kPatch& p) { // 08 FM Bell
            p.dco1Freq = 12; p.dco1Waves = 2; p.dco1Shape = 63;
            p.dco2Freq = 19; p.dco2Waves = 2; p.dco2Shape = 54; p.dcoMix = 38;
            p.vcfFreq = 34; p.vcfRes = 38; p.vcfFm = 36; p.fixedMods[kFixFmEnv3] = 44;
            p.env[0].attack = 0; p.env[0].decay = 34; p.env[0].sustain = 0; p.env[0].release = 34;
            p.env[1].attack = 0; p.env[1].decay = 38; p.env[1].sustain = 0; p.env[1].release = 36;
            p.env[2].attack = 0; p.env[2].decay = 24; p.env[2].sustain = 0; p.env[2].release = 22;
        }),
        makePreset("RESOFUNK", 3, [](Matrix6kPatch& p) { // 09 Reso Funk
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 18; p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = 6; p.dcoMix = 34;
            p.vcfFreq = 26; p.vcfRes = 40; p.fixedMods[kFixVcfEnv1] = 56;
            p.env[0].attack = 0; p.env[0].decay = 16; p.env[0].sustain = 6; p.env[0].release = 12;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 32; p.env[1].release = 14;
            p.fixedMods[kFixEnv1Velocity] = 28;
        }),
        makePreset("PWMCHOIR", 4, [](Matrix6kPatch& p) { // 10 Choir Air
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 31; p.dco2Freq = 0; p.dco2Waves = 1; p.dco2Pw = 31; p.dco2Detune = 10; p.dcoMix = 31;
            p.vcfFreq = 52; p.vcfRes = 20; p.fixedMods[kFixVcfEnv1] = 32;
            p.lfo[1].speed = 26; p.lfo[1].amplitude = 44; p.fixedMods[kFixDco1PwLfo2] = 38; p.fixedMods[kFixDco2PwLfo2] = -38;
            p.env[0].attack = 24; p.env[0].decay = 36; p.env[0].sustain = 40; p.env[0].release = 34;
            p.env[1].attack = 22; p.env[1].sustain = 58; p.env[1].release = 36; p.stereoSpread = 0.65f;
        }),
        makePreset("UNISN6K ", 2, [](Matrix6kPatch& p) { // 11 Unison Fifths
            p.keyboardMode = 2; p.dco1Freq = 0; p.dco1Waves = 3; p.dco1Pw = 22;
            p.dco2Freq = 7; p.dco2Waves = 2; p.dco2Detune = 10; p.dcoMix = 34;
            p.vcfFreq = 56; p.vcfRes = 22; p.fixedMods[kFixVcfEnv1] = 42;
            p.env[0].attack = 2; p.env[0].decay = 28; p.env[0].sustain = 28; p.env[0].release = 22;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 58; p.env[1].release = 22;
            p.portaRate = 16; p.legato = true;
        }),
        makePreset("OBPOLYKY", 6, [](Matrix6kPatch& p) { // 12 Electric Keys
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco1Shape = 26; p.dco2Freq = 12; p.dco2Waves = 1; p.dco2Pw = 24; p.dco2Detune = 4; p.dcoMix = 38;
            p.vcfFreq = 46; p.vcfRes = 14; p.fixedMods[kFixVcfEnv1] = 44;
            p.env[0].attack = 0; p.env[0].decay = 26; p.env[0].sustain = 18; p.env[0].release = 22;
            p.env[1].attack = 0; p.env[1].decay = 30; p.env[1].sustain = 36; p.env[1].release = 24;
            p.fixedMods[kFixVca1Velocity] = 28;
        }),
        makePreset("DRONE5TH", 7, [](Matrix6kPatch& p) { // 13 Dark Drone
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 7; p.dco2Waves = 2; p.dco2Detune = -8; p.dcoMix = 31;
            p.vcfFreq = 36; p.vcfRes = 30; p.vcfFm = 18; p.fixedMods[kFixVcfEnv1] = 36;
            p.env[1].attack = 32; p.env[1].sustain = 60; p.env[1].release = 44;
            p.lfo[0].speed = 14; p.matrix[0] = { 4, 38, 9 }; p.stereoSpread = 0.7f;
        }),
        makePreset("PERCHIT ", 5, [](Matrix6kPatch& p) { // 14 Percussive Hit
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 7; p.dco2Waves = 4; p.dcoMix = 42;
            p.vcfFreq = 42; p.vcfRes = 34; p.fixedMods[kFixVcfEnv1] = 52;
            p.env[0].attack = 0; p.env[0].decay = 14; p.env[0].sustain = 0; p.env[0].release = 12;
            p.env[1].attack = 0; p.env[1].decay = 18; p.env[1].sustain = 0; p.env[1].release = 14;
        }),
        makePreset("SOFTFLUT", 6, [](Matrix6kPatch& p) { // 15 Soft Flute
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco1Shape = 63; p.dco2Freq = 0; p.dco2Waves = 4; p.dcoMix = 52;
            p.vcfFreq = 48; p.vcfRes = 14; p.fixedMods[kFixVcfEnv1] = 28;
            p.env[1].attack = 16; p.env[1].sustain = 58; p.env[1].release = 22;
            p.lfo[0].speed = 32; p.lfo[0].amplitude = 26; p.fixedMods[kFixDco1Lfo1] = 8;
        }),
        makePreset("DADRCYCL", 7, [](Matrix6kPatch& p) { // 16 Cyber Arpeggio
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 12; p.dco2Waves = 1; p.dco2Detune = 6; p.dcoMix = 34;
            p.vcfFreq = 34; p.vcfRes = 34; p.fixedMods[kFixVcfEnv1] = 50;
            p.env[0].mode = 3; p.env[0].delay = 6; p.env[0].attack = 8; p.env[0].decay = 18; p.env[0].sustain = 12;
            p.env[1].attack = 2; p.env[1].sustain = 52; p.env[1].release = 26;
        }),
        makePreset("DETUNSAW", 2, [](Matrix6kPatch& p) { // 17 Detuned Saw
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = 14; p.dcoMix = 31;
            p.vcfFreq = 68; p.vcfRes = 16; p.fixedMods[kFixVcfEnv1] = 36;
            p.env[0].attack = 0; p.env[0].decay = 28; p.env[0].sustain = 40; p.env[0].release = 20;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 60; p.env[1].release = 22;
            p.stereoSpread = 0.5f;
        }),
        makePreset("GLASSPAD", 4, [](Matrix6kPatch& p) { // 18 Glassy Pad
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco1Shape = 50; p.dco2Freq = 12; p.dco2Waves = 2; p.dco2Shape = 58; p.dcoMix = 34;
            p.vcfFreq = 46; p.vcfRes = 30; p.vcfFm = 24; p.fixedMods[kFixFmEnv3] = 36;
            p.env[0].attack = 22; p.env[0].decay = 38; p.env[0].sustain = 36; p.env[0].release = 40;
            p.env[1].attack = 20; p.env[1].decay = 34; p.env[1].sustain = 52; p.env[1].release = 42;
            p.env[2].attack = 12; p.env[2].decay = 28; p.env[2].sustain = 18; p.env[2].release = 30;
            p.matrix[0] = { 11, 32, 9 };
        }),
        makePreset("SNAPBASS", 3, [](Matrix6kPatch& p) { // 19 Sub Punch
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 18; p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = -5; p.dcoMix = 34;
            p.vcfFreq = 24; p.vcfRes = 20; p.fixedMods[kFixVcfEnv1] = 52;
            p.env[0].attack = 0; p.env[0].decay = 16; p.env[0].sustain = 6; p.env[0].release = 10;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 34; p.env[1].release = 12;
        }),
        makePreset("PWMLUSH ", 1, [](Matrix6kPatch& p) { // 20 PWM Lush
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 28; p.dco2Freq = 0; p.dco2Waves = 1; p.dco2Pw = 34; p.dco2Detune = 9; p.dcoMix = 31;
            p.vcfFreq = 58; p.vcfRes = 14; p.fixedMods[kFixVcfEnv1] = 32;
            p.lfo[1].speed = 24; p.lfo[1].amplitude = 46; p.fixedMods[kFixDco1PwLfo2] = 40; p.fixedMods[kFixDco2PwLfo2] = -40;
            p.env[1].attack = 20; p.env[1].sustain = 58; p.env[1].release = 36; p.stereoSpread = 0.65f;
        }),
        makePreset("REZCLAV ", 6, [](Matrix6kPatch& p) { // 21 Matrix Clav
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 12; p.dco2Freq = 12; p.dco2Waves = 2; p.dcoMix = 40;
            p.vcfFreq = 32; p.vcfRes = 36; p.fixedMods[kFixVcfEnv1] = 54;
            p.env[0].attack = 0; p.env[0].decay = 18; p.env[0].sustain = 8; p.env[0].release = 14;
            p.env[1].attack = 0; p.env[1].decay = 22; p.env[1].sustain = 14; p.env[1].release = 14;
            p.fixedMods[kFixVca1Velocity] = 34;
        }),
        makePreset("SHSCIFI ", 7, [](Matrix6kPatch& p) { // 22 Sci-Fi Zap
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 0; p.dco2Waves = 6; p.dcoMix = 40;
            p.vcfFreq = 42; p.vcfRes = 48; p.lfo[0].wave = 4; p.lfo[0].speed = 38; p.lfo[0].amplitude = 56;
            p.matrix[0] = { 4, 52, 9 }; p.matrix[1] = { 4, 42, 1 };
        }),
        makePreset("WARMORGN", 6, [](Matrix6kPatch& p) { // 23 Octave Organ
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 31; p.dco2Freq = 12; p.dco2Waves = 1; p.dco2Pw = 16; p.dcoMix = 34;
            p.vcfFreq = 74; p.vcfRes = 8; p.dco1Click = true;
            p.env[1].attack = 0; p.env[1].decay = 10; p.env[1].sustain = 63; p.env[1].release = 8;
        }),
        makePreset("VELVHORN", 0, [](Matrix6kPatch& p) { // 24 Velocity Horn
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco1Shape = 26; p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = -7; p.dcoMix = 34;
            p.vcfFreq = 36; p.vcfRes = 14; p.fixedMods[kFixVcfEnv1] = 46; p.fixedMods[kFixEnv1Velocity] = 32;
            p.env[0].attack = 16; p.env[0].decay = 30; p.env[0].sustain = 38; p.env[0].release = 26;
            p.env[1].attack = 12; p.env[1].decay = 28; p.env[1].sustain = 54; p.env[1].release = 28;
        }),
        makePreset("RAMPWAVE", 4, [](Matrix6kPatch& p) { // 25 Ramp Swell
            p.dco1Freq = 0; p.dco1Waves = 1; p.dco1Pw = 16; p.dco2Freq = 0; p.dco2Waves = 1; p.dco2Detune = 6; p.dcoMix = 31;
            p.vcfFreq = 58; p.vcfRes = 18; p.ramp[0].rate = 18; p.ramp[1].rate = 24;
            p.matrix[0] = { 7, 46, 2 }; p.matrix[1] = { 8, -40, 5 }; p.env[1].attack = 20; p.env[1].sustain = 58; p.env[1].release = 34;
        }),
        makePreset("TRACKSWP", 3, [](Matrix6kPatch& p) { // 26 Tracking Acid
            p.dco1Freq = 0; p.dco1Waves = 3; p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = -6; p.dcoMix = 36;
            p.vcfFreq = 32; p.vcfRes = 40; p.trackSource = 1; p.trackPoints = { 0, 24, 52, 28, 63 };
            p.matrix[0] = { 11, 50, 9 }; p.env[0].attack = 0; p.env[0].decay = 22; p.env[0].sustain = 12;
            p.env[1].attack = 0; p.env[1].sustain = 46; p.env[1].release = 18;
        }),
        makePreset("HARDSYNC", 2, [](Matrix6kPatch& p) { // 27 Hard Sync Solo
            p.dco1Freq = 0; p.dco1Waves = 3; p.dco2Freq = 12; p.dco2Waves = 2; p.syncMode = 3; p.dcoMix = 52;
            p.vcfFreq = 72; p.vcfRes = 20; p.matrix[0] = { 4, 24, 1 }; p.lfo[0].speed = 26;
            p.portaRate = 12; p.legato = true;
        }),
        makePreset("MARIMBA ", 5, [](Matrix6kPatch& p) { // 28 Mellow Marimba
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco1Shape = 54; p.dco2Freq = 19; p.dco2Waves = 2; p.dco2Shape = 60; p.dcoMix = 46;
            p.vcfFreq = 38; p.vcfRes = 18; p.fixedMods[kFixVcfEnv1] = 36;
            p.env[0].attack = 0; p.env[0].decay = 16; p.env[0].sustain = 0; p.env[0].release = 14;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 0; p.env[1].release = 18;
        }),
        makePreset("12VOICES", 4, [](Matrix6kPatch& p) { // 29 Stereo Clouds
            p.voiceCount = 1; p.stereoSpread = 0.85f;
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco1Shape = 18; p.dco2Freq = 0; p.dco2Waves = 2; p.dco2Detune = 12; p.dcoMix = 31;
            p.vcfFreq = 52; p.vcfRes = 16; p.fixedMods[kFixVcfEnv1] = 34;
            p.env[0].attack = 24; p.env[0].decay = 38; p.env[0].sustain = 36; p.env[0].release = 40;
            p.env[1].attack = 22; p.env[1].sustain = 58; p.env[1].release = 42;
        }),
        makePreset("FMSWEEP ", 7, [](Matrix6kPatch& p) { // 30 Metallic Clang
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 19; p.dco2Waves = 2; p.dcoMix = 38;
            p.vcfFreq = 44; p.vcfRes = 38; p.vcfFm = 44; p.fixedMods[kFixFmEnv3] = 44;
            p.env[2].attack = 0; p.env[2].decay = 26; p.env[2].sustain = 0; p.env[2].release = 22;
            p.env[1].attack = 0; p.env[1].decay = 34; p.env[1].sustain = 0; p.env[1].release = 28;
        }),
        makePreset("CLASPOLY", 6, [](Matrix6kPatch& p) { // 31 Classic Poly
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 0; p.dco2Waves = 1; p.dco2Pw = 22; p.dco2Detune = 6; p.dcoMix = 34;
            p.vcfFreq = 48; p.vcfRes = 16; p.fixedMods[kFixVcfEnv1] = 44;
            p.env[0].attack = 0; p.env[0].decay = 28; p.env[0].sustain = 28; p.env[0].release = 22;
            p.env[1].attack = 0; p.env[1].decay = 24; p.env[1].sustain = 56; p.env[1].release = 24;
        }),
        makePreset("INIT6000", 0, [](Matrix6kPatch& p) { // 32 Init 6000
            p.dco1Freq = 0; p.dco1Waves = 2; p.dco2Freq = 0; p.dco2Waves = 0; p.dcoMix = 63;
            p.vcfFreq = 127; p.vcfRes = 0; p.vca1Level = 63; p.fixedMods[kFixVca2Env2] = 63;
            p.env[1].attack = 0; p.env[1].decay = 16; p.env[1].sustain = 63; p.env[1].release = 16;
        }),
    } };
}
} // namespace

const std::array<Matrix6kFactoryPreset, kMatrixFactoryPresetCount>& getMatrix6kFactoryPresets() noexcept
{
    static const auto kPresets = buildPresets();
    return kPresets;
}

} // namespace abd::matrix6k::dsp
