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
        makePreset("MTRXBRAS", 0, [](Matrix6kPatch& p) {
            p.dco1Freq = 24; p.dco1Waves = 2; p.dco1Shape = 8;
            p.dco2Freq = 24; p.dco2Waves = 2; p.dco2Detune = 9; p.dcoMix = 32;
            p.vcfFreq = 46; p.vcfRes = 18; p.fixedMods[kFixVcfEnv1] = 48;
            p.env[0].attack = 10; p.env[0].decay = 30; p.env[0].sustain = 34; p.env[0].release = 22;
            p.env[1].attack = 6; p.env[1].decay = 22; p.env[1].sustain = 56; p.env[1].release = 24;
            p.lfo[0].speed = 28; p.lfo[0].amplitude = 24; p.fixedMods[kFixDco1Lfo1] = 4; p.fixedMods[kFixDco2Lfo1] = 5;
        }),
        makePreset("CEMSTRNG", 1, [](Matrix6kPatch& p) {
            p.dco1Freq = 24; p.dco1Waves = 3; p.dco1Pw = 28; p.dco1Shape = 14;
            p.dco2Freq = 24; p.dco2Waves = 3; p.dco2Detune = -11; p.dcoMix = 32;
            p.vcfFreq = 62; p.vcfRes = 10; p.fixedMods[kFixVcfEnv1] = 32;
            p.env[0].attack = 28; p.env[0].decay = 36; p.env[0].sustain = 42; p.env[0].release = 34;
            p.env[1].attack = 26; p.env[1].decay = 24; p.env[1].sustain = 58; p.env[1].release = 38;
            p.lfo[1].speed = 22; p.lfo[1].amplitude = 40; p.fixedMods[kFixDco1PwLfo2] = 20; p.fixedMods[kFixDco2PwLfo2] = -20;
            p.stereoSpread = 0.65f;
        }),
        makePreset("SYNCLEAD", 2, [](Matrix6kPatch& p) {
            p.dco1Freq = 24; p.dco1Waves = 2; p.syncMode = 3;
            p.dco2Freq = 31; p.dco2Waves = 2; p.dcoMix = 16;
            p.vcfFreq = 78; p.vcfRes = 26; p.fixedMods[kFixVcfEnv1] = 28;
            p.env[0].attack = 2; p.env[0].decay = 32; p.env[0].sustain = 20; p.env[0].release = 18;
            p.env[1].attack = 0; p.env[1].decay = 16; p.env[1].sustain = 63; p.env[1].release = 18;
            p.matrix[0] = { 1, 36, 1 }; // Env1 -> DCO1 Freq
            p.portaRate = 14; p.legato = true;
        }),
        makePreset("SUBBASS6", 3, [](Matrix6kPatch& p) {
            p.dco1Freq = 12; p.dco1Waves = 1; p.dco1Pw = 31;
            p.dco2Freq = 24; p.dco2Waves = 2; p.dco2Detune = 5; p.dcoMix = 26;
            p.vcfFreq = 36; p.vcfRes = 24; p.fixedMods[kFixVcfEnv1] = 44;
            p.env[0].attack = 0; p.env[0].decay = 24; p.env[0].sustain = 10; p.env[0].release = 14;
            p.env[1].attack = 0; p.env[1].decay = 26; p.env[1].sustain = 40; p.env[1].release = 16;
            p.fixedMods[kFixVca1Velocity] = 28;
        }),
        makePreset("GLASSPAD", 4, [](Matrix6kPatch& p) {
            p.dco1Freq = 24; p.dco1Waves = 2; p.dco1Shape = 48;
            p.dco2Freq = 36; p.dco2Waves = 2; p.dco2Shape = 58; p.dcoMix = 34;
            p.vcfFreq = 54; p.vcfRes = 32; p.vcfFm = 22; p.fixedMods[kFixFmEnv3] = 24;
            p.env[0].attack = 24; p.env[0].decay = 40; p.env[0].sustain = 36; p.env[0].release = 42;
            p.env[1].attack = 20; p.env[1].decay = 34; p.env[1].sustain = 52; p.env[1].release = 44;
            p.env[2].attack = 12; p.env[2].decay = 28; p.env[2].sustain = 18; p.env[2].release = 30;
            p.matrix[0] = { 11, 24, 9 }; // Tracking -> VCF Freq
        }),
        makePreset("FMBELL1K", 5, [](Matrix6kPatch& p) {
            p.dco1Freq = 36; p.dco1Waves = 2; p.dco1Shape = 63;
            p.dco2Freq = 43; p.dco2Waves = 2; p.dco2Shape = 50; p.dcoMix = 28;
            p.vcfFreq = 42; p.vcfRes = 40; p.vcfFm = 36; p.fixedMods[kFixFmEnv3] = 40;
            p.env[0].attack = 0; p.env[0].decay = 36; p.env[0].sustain = 0; p.env[0].release = 34;
            p.env[1].attack = 0; p.env[1].decay = 40; p.env[1].sustain = 0; p.env[1].release = 38;
            p.env[2].attack = 0; p.env[2].decay = 24; p.env[2].sustain = 0; p.env[2].release = 20;
        }),
        makePreset("UNISN6K ", 2, [](Matrix6kPatch& p) {
            p.keyboardMode = 2; p.dco1Freq = 24; p.dco1Waves = 3; p.dco1Pw = 22;
            p.dco2Freq = 24; p.dco2Waves = 3; p.dco2Detune = 14; p.dcoMix = 32;
            p.vcfFreq = 68; p.vcfRes = 22; p.fixedMods[kFixVcfEnv1] = 36;
            p.env[0].attack = 2; p.env[0].decay = 28; p.env[0].sustain = 28; p.env[0].release = 22;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 58; p.env[1].release = 22;
            p.portaRate = 18;
        }),
        makePreset("RAMPWAVE", 1, [](Matrix6kPatch& p) {
            p.dco1Waves = 1; p.dco1Pw = 16; p.dco2Waves = 1; p.dco2Detune = 6; p.dcoMix = 32;
            p.vcfFreq = 72; p.vcfRes = 16; p.ramp[0].rate = 18; p.ramp[1].rate = 26;
            p.matrix[0] = { 7, 36, 2 }; // Ramp1 -> DCO1 PW
            p.matrix[1] = { 8, -30, 5 }; // Ramp2 -> DCO2 PW
        }),
        makePreset("OBPOLYKY", 6, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco1Shape = 18; p.dco2Waves = 1; p.dco2Pw = 24; p.dco2Detune = 4; p.dcoMix = 28;
            p.vcfFreq = 58; p.vcfRes = 14; p.fixedMods[kFixVcfEnv1] = 38;
            p.env[0].attack = 0; p.env[0].decay = 26; p.env[0].sustain = 18; p.env[0].release = 22;
            p.env[1].attack = 0; p.env[1].decay = 30; p.env[1].sustain = 34; p.env[1].release = 24;
        }),
        makePreset("REZCLAV ", 6, [](Matrix6kPatch& p) {
            p.dco1Waves = 1; p.dco1Pw = 10; p.dco2Waves = 2; p.dco2Freq = 36; p.dcoMix = 20;
            p.vcfFreq = 44; p.vcfRes = 38; p.fixedMods[kFixVcfEnv1] = 52;
            p.env[0].attack = 0; p.env[0].decay = 18; p.env[0].sustain = 8; p.env[0].release = 14;
            p.env[1].attack = 0; p.env[1].decay = 22; p.env[1].sustain = 12; p.env[1].release = 14;
            p.fixedMods[kFixVca1Velocity] = 36;
        }),
        makePreset("SHSCIFI ", 7, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Waves = 6; p.dcoMix = 24;
            p.vcfFreq = 56; p.vcfRes = 50; p.lfo[0].wave = 4; p.lfo[0].speed = 38; p.lfo[0].amplitude = 56;
            p.matrix[0] = { 4, 48, 9 }; // LFO1 -> VCF Freq
            p.matrix[1] = { 4, 20, 1 }; // LFO1 -> DCO1 Freq
        }),
        makePreset("VELVHORN", 0, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco1Shape = 26; p.dco2Waves = 2; p.dco2Detune = -7; p.dcoMix = 30;
            p.vcfFreq = 48; p.vcfRes = 12; p.fixedMods[kFixVcfEnv1] = 42;
            p.env[0].attack = 16; p.env[0].decay = 32; p.env[0].sustain = 38; p.env[0].release = 26;
            p.env[1].attack = 12; p.env[1].decay = 28; p.env[1].sustain = 54; p.env[1].release = 28;
        }),
        makePreset("DARKCELL", 1, [](Matrix6kPatch& p) {
            p.dco1Freq = 12; p.dco1Waves = 2; p.dco2Freq = 24; p.dco2Waves = 2; p.dco2Detune = 8; p.dcoMix = 28;
            p.vcfFreq = 40; p.vcfRes = 20; p.fixedMods[kFixVcfEnv1] = 34;
            p.env[0].attack = 22; p.env[0].decay = 36; p.env[0].sustain = 40; p.env[0].release = 32;
            p.env[1].attack = 20; p.env[1].decay = 32; p.env[1].sustain = 52; p.env[1].release = 32;
        }),
        makePreset("PWMCHOIR", 4, [](Matrix6kPatch& p) {
            p.dco1Waves = 1; p.dco1Pw = 31; p.dco2Waves = 1; p.dco2Pw = 31; p.dco2Detune = 10; p.dcoMix = 32;
            p.vcfFreq = 64; p.vcfRes = 18; p.lfo[0].speed = 24; p.lfo[1].speed = 30;
            p.fixedMods[kFixDco1PwLfo2] = 32; p.fixedMods[kFixDco2PwLfo2] = -32;
            p.env[1].attack = 24; p.env[1].sustain = 60; p.env[1].release = 36;
        }),
        makePreset("ACIDMTRX", 3, [](Matrix6kPatch& p) {
            p.dco1Freq = 12; p.dco1Waves = 2; p.dco2Waves = 0; p.dcoMix = 0;
            p.vcfFreq = 32; p.vcfRes = 48; p.fixedMods[kFixVcfEnv1] = 56;
            p.env[0].attack = 0; p.env[0].decay = 16; p.env[0].sustain = 0; p.env[0].release = 12;
            p.env[1].attack = 0; p.env[1].decay = 24; p.env[1].sustain = 20; p.env[1].release = 12;
            p.portaRate = 12; p.legato = true;
        }),
        makePreset("NOISEPER", 7, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Waves = 4; p.dcoMix = 42;
            p.vcfFreq = 60; p.vcfRes = 44; p.fixedMods[kFixVcfEnv1] = 48;
            p.env[0].attack = 0; p.env[0].decay = 12; p.env[0].sustain = 0; p.env[0].release = 10;
            p.env[1].attack = 0; p.env[1].decay = 16; p.env[1].sustain = 0; p.env[1].release = 12;
        }),
        makePreset("DUO5TH  ", 2, [](Matrix6kPatch& p) {
            p.dco1Freq = 24; p.dco1Waves = 2; p.dco2Freq = 31; p.dco2Waves = 2; p.dco2Detune = 4; p.dcoMix = 32;
            p.vcfFreq = 72; p.vcfRes = 20; p.fixedMods[kFixVcfEnv1] = 30;
        }),
        makePreset("SOFTFLUT", 6, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco1Shape = 63; p.dco2Waves = 4; p.dcoMix = 12;
            p.vcfFreq = 56; p.vcfRes = 16; p.fixedMods[kFixVcfEnv1] = 20;
            p.env[1].attack = 16; p.env[1].sustain = 58; p.env[1].release = 22;
            p.lfo[0].speed = 32; p.fixedMods[kFixDco1Lfo1] = 6;
        }),
        makePreset("WARMORGN", 6, [](Matrix6kPatch& p) {
            p.dco1Waves = 1; p.dco1Pw = 31; p.dco2Freq = 36; p.dco2Waves = 1; p.dco2Pw = 16; p.dcoMix = 28;
            p.vcfFreq = 86; p.vcfRes = 8; p.dco1Click = true;
            p.env[1].attack = 0; p.env[1].decay = 10; p.env[1].sustain = 63; p.env[1].release = 8;
        }),
        makePreset("TRACKSWP", 4, [](Matrix6kPatch& p) {
            p.dco1Waves = 3; p.dco2Waves = 3; p.dco2Detune = -8; p.dcoMix = 32;
            p.vcfFreq = 48; p.vcfRes = 30; p.trackSource = 1; p.trackPoints = { 0, 24, 52, 28, 63 };
            p.matrix[0] = { 11, 46, 9 }; p.env[0].attack = 18; p.env[0].decay = 36; p.env[0].sustain = 24;
            p.env[1].attack = 14; p.env[1].sustain = 56; p.env[1].release = 38;
        }),
        makePreset("FASTPLCK", 5, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Freq = 36; p.dco2Waves = 1; p.dcoMix = 22;
            p.vcfFreq = 38; p.vcfRes = 26; p.fixedMods[kFixVcfEnv1] = 56;
            p.env[0].attack = 0; p.env[0].decay = 14; p.env[0].sustain = 0; p.env[0].release = 12;
            p.env[1].attack = 0; p.env[1].decay = 18; p.env[1].sustain = 0; p.env[1].release = 16;
        }),
        makePreset("12VOICES", 4, [](Matrix6kPatch& p) {
            p.voiceCount = 1; p.stereoSpread = 0.85f;
            p.dco1Waves = 2; p.dco1Shape = 16; p.dco2Waves = 2; p.dco2Detune = 12; p.dcoMix = 32;
            p.vcfFreq = 64; p.vcfRes = 14; p.fixedMods[kFixVcfEnv1] = 28;
            p.env[1].attack = 22; p.env[1].sustain = 58; p.env[1].release = 40;
        }),
        makePreset("SOFTSYNC", 2, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Freq = 29; p.dco2Waves = 2; p.syncMode = 1; p.dcoMix = 10;
            p.vcfFreq = 76; p.vcfRes = 24; p.matrix[0] = { 1, 24, 1 };
            p.env[0].attack = 4; p.env[0].decay = 28; p.env[0].sustain = 12;
        }),
        makePreset("MEDSYNC ", 2, [](Matrix6kPatch& p) {
            p.dco1Waves = 3; p.dco2Freq = 36; p.dco2Waves = 2; p.syncMode = 2; p.dcoMix = 14;
            p.vcfFreq = 82; p.vcfRes = 18; p.matrix[0] = { 4, 18, 1 }; p.lfo[0].speed = 26;
        }),
        makePreset("DADRCYCL", 7, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Waves = 1; p.dco2Detune = 6; p.dcoMix = 28;
            p.vcfFreq = 44; p.vcfRes = 34; p.fixedMods[kFixVcfEnv1] = 44;
            p.env[0].mode = 3; p.env[0].delay = 8; p.env[0].attack = 12; p.env[0].decay = 20; p.env[0].sustain = 16;
            p.env[1].attack = 4; p.env[1].sustain = 52; p.env[1].release = 28;
        }),
        makePreset("ROTATE6 ", 6, [](Matrix6kPatch& p) {
            p.keyboardMode = 1; p.stereoSpread = 0.75f;
            p.dco1Waves = 2; p.dco1Shape = 30; p.dco2Waves = 1; p.dco2Pw = 20; p.dcoMix = 28;
            p.vcfFreq = 68; p.vcfRes = 22; p.fixedMods[kFixVcfEnv1] = 32;
        }),
        makePreset("DRONE5TH", 4, [](Matrix6kPatch& p) {
            p.dco1Freq = 12; p.dco1Waves = 2; p.dco2Freq = 19; p.dco2Waves = 2; p.dcoMix = 32;
            p.vcfFreq = 50; p.vcfRes = 28; p.vcfFm = 16;
            p.env[1].attack = 32; p.env[1].sustain = 60; p.env[1].release = 46;
            p.lfo[0].speed = 12; p.matrix[0] = { 4, 22, 9 };
        }),
        makePreset("SNAPBASS", 3, [](Matrix6kPatch& p) {
            p.dco1Freq = 12; p.dco1Waves = 1; p.dco1Pw = 18; p.dco2Freq = 12; p.dco2Waves = 2; p.dco2Detune = -5; p.dcoMix = 32;
            p.vcfFreq = 34; p.vcfRes = 20; p.fixedMods[kFixVcfEnv1] = 50;
            p.env[0].attack = 0; p.env[0].decay = 16; p.env[0].sustain = 6; p.env[0].release = 10;
            p.env[1].attack = 0; p.env[1].decay = 20; p.env[1].sustain = 30; p.env[1].release = 12;
        }),
        makePreset("VIBRLEAD", 2, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Waves = 1; p.dco2Detune = 5; p.dcoMix = 24;
            p.vcfFreq = 84; p.vcfRes = 18; p.vibratoSpeed = 34; p.vibratoAmp = 24;
            p.portaRate = 10; p.legato = true;
        }),
        makePreset("RESOCHRD", 4, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Freq = 31; p.dco2Waves = 2; p.dcoMix = 28;
            p.vcfFreq = 52; p.vcfRes = 42; p.fixedMods[kFixVcfEnv1] = 36;
            p.env[0].attack = 14; p.env[0].decay = 30; p.env[0].sustain = 28;
            p.env[1].attack = 12; p.env[1].sustain = 54; p.env[1].release = 34;
        }),
        makePreset("FMSWEEP ", 7, [](Matrix6kPatch& p) {
            p.dco1Waves = 2; p.dco2Freq = 12; p.dco2Waves = 2; p.dcoMix = 16;
            p.vcfFreq = 60; p.vcfRes = 36; p.vcfFm = 44; p.fixedMods[kFixFmEnv3] = 32;
            p.env[2].attack = 20; p.env[2].decay = 36; p.env[2].sustain = 10;
            p.env[1].attack = 10; p.env[1].sustain = 56; p.env[1].release = 30;
        }),
        makePreset("INIT6000", 0, [](Matrix6kPatch& p) {
            p.dco1Freq = 24; p.dco1Waves = 2; p.dco2Freq = 24; p.dco2Waves = 0; p.dcoMix = 0;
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
