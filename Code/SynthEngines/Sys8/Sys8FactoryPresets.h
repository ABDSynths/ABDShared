#pragma once
#include "Sys8Patch.h"
#include "Sys8Registry.gen.h"

#include <algorithm>
#include <array>

namespace abd::abdrsys8::plugin
{
static constexpr int kSys8FactoryPresetCount = 16;

struct Sys8PresetDef
{
    const char* name;
    float o1W, o1Var, o1C, o1Oct, o1Mod, o1XMod;
    float o2W, o2Var, o2C, o2Oct, o2Fine, o2Ring, o2Sync;
    float o3W, o3C;
    float mix1, mix2, mix3, mixN;
    float lfoW, lfoVar, lfoR, lfoP, lfoF, lfoA;
    float fltVar, fltType, cut, res, hpf, fEnv, fKey, fAtk, fDec, fSus, fRel;
    float ampLvl, ampTone, ampVel, ampAtk, ampDec, ampSus, ampRel;
    float fxType, fxD, fxT, dlyType, dlyT, dlyL, revType, revT, revL;
    float mono, legato, porta;
};

// Clean-room incubation presets exclusive to ABDRSYS8 (bipolar fields in host domain -128..+127, center 0).
inline constexpr std::array<Sys8PresetDef, kSys8FactoryPresetCount> kSys8Presets {{
    { "Init SYS-8",           0,1, 64,3,0,  0,  0,1, 64,3,  0,0,0, 0,  0, 200, 90,  0,  0, 0,1, 80, 0, 0, 0, 1,0,180, 40,  0, 24,  0,  4, 90,140, 75, 210,  0,  0,  4, 90,180, 70, 0,  0,128, 0, 96,  0, 2,128,  0, 0,0,  0 },
    { "SYS-8 Poly Brass",     0,1, 82,3,1, 10,  0,1, 74,3, 12,0,0, 1, 20, 215,175, 45,  0, 0,1, 70, 8,12, 0, 1,0,132, 48, 12, 48, 20, 24,115,155, 85, 215,  8, 60, 22,105,190, 85, 0, 24,132, 2, 84, 64, 2,150, 88, 0,0,  0 },
    { "Juno-106 Strings",     0,1, 96,3,1,  0,  1,1,110,3,  8,0,0, 1,  0, 195,150, 80,  0, 1,2, 62, 6,16, 4, 2,0,145, 36, 48, 28, 12, 58,150,185,120, 205, 16, 24, 72,145,215,135, 5, 20,128, 3, 92, 92, 3,170,112, 0,0,  0 },
    { "Jupiter-8 Pad",        0,1,115,3,1,  0,  3,1,135,3,-10,0,0, 4, 30, 210,185, 70, 18, 0,2, 54, 4,24, 8, 3,0,128, 44, 24, 36, 24, 65,160,190,130, 208,  4, 40, 80,155,210,145, 0,  0,128, 5,110, 86, 3,185,125, 0,0,  0 },
    { "JX-3P Metallic Sync",  0,1, 90,3,0, 48,  1,2,128,4, 24,0,1, 2, 40, 205,170,  0,  0, 1,1, 88, 2,12, 0, 4,2,158, 72, 30, 56, 16,  6, 95, 90, 90, 212, 20, 75,  4, 95,165, 80, 1, 38,140, 0,105, 55, 4,140, 84, 0,0,  0 },
    { "FM Electric Keys",     2,3,155,3,3, 85,  2,3,120,4,  0,1,0, 2, 15, 210,140, 50,  0, 0,1, 66, 0, 4, 0, 1,2,172, 34, 28, 44, 20,  2, 85, 70, 95, 215, 16,100,  2, 90, 85, 95, 5, 22,136, 2, 88, 74, 4,155, 96, 0,0,  0 },
    { "SideBand Sweep Pad",   3,2,140,3,1, 22,  3,2,148,3, 10,0,0, 3, 25, 195,165, 65, 28, 1,3, 46, 0,40, 4, 5,1,138, 98, 22, 42, 12, 74,165,175,140, 202,  8, 30, 78,150,205,140, 5, 42,128, 5,118, 90, 5,195,128, 0,0,  0 },
    { "Formant Vocal Choir",  4,2,132,3,1,  0,  4,2,124,3, -8,0,0, 1, 10, 200,165, 60, 22, 0,2, 58, 4,28, 4, 6,0,148, 86, 35, 32,  8, 62,135,180,125, 204,  4, 35, 85,140,205,140, 2,  0,128, 3, 94, 82, 3,188,122, 0,0,  0 },
    { "Unison Reese Bass",    3,1,165,2,1,  0,  3,1,155,2,-14,0,0, 0, 50, 225,190,140,  0, 0,1, 74, 0,16, 0, 1,0, 96, 64,  0, 36,  8,  4, 80,115, 55, 222,-12, 55,  3, 75,185, 50, 0, 54,116, 0, 82,  0, 1, 90,  0, 2,1, 24 },
    { "Acid Mono Squelch",    0,1, 95,2,0,  0,  1,2,115,2,  0,0,0, 0,  0, 230,110,120,  0, 2,1, 95, 0, 8, 0, 1,1, 78,178, 18, 72,  4,  2, 62, 35, 45, 224, -4, 85,  2, 68,145, 40, 0, 72,122, 0, 92, 42, 0, 95, 36, 1,1, 32 },
    { "Cross-Mod Bell",       2,2,168,4,2,145,  2,2,132,4, 14,1,0, 2, 35, 205,155,  0, 14, 0,1, 72, 4, 0, 0, 7,2,196, 46, 40, 40, 24,  2, 95, 45,115, 210, 24, 80,  2,110, 60,125, 0, 18,142, 1,104, 88, 4,175,110, 0,0,  0 },
    { "8-Voice Dream Harp",   2,1, 80,3,3,  0,  5,1,110,3,  6,0,0, 4, 15, 198,148, 55,  0, 1,1, 68, 2, 8, 0, 2,2,168, 38, 20, 42, 16,  3, 82, 75,100, 210, 12, 95,  2, 88, 80,110, 0,  0,128, 1,112, 92, 2,185,120, 0,0,  0 },
    { "Sub-3 Deep Organ",     1,1, 64,3,0,  0,  1,1, 96,4,  0,0,0, 1, 80, 190,150,210,  0, 0,1,112, 6, 0, 4, 2,0,155, 28,  0, 14,  0,  2, 50,210, 40, 216, -8, 15,  2, 40,245, 38, 5, 34,124, 2, 78, 58, 1,130, 82, 0,0,  0 },
    { "Crusher Grit Lead",    0,2,150,3,1, 65,  1,2,140,3, 10,0,1, 3, 45, 220,175, 95, 16, 3,3, 98, 4,12, 0, 1,0,142, 84, 15, 52, 16,  4, 88,125, 65, 218, 12, 70,  3, 80,190, 60, 4, 82,138, 0, 96, 48, 1,110, 52, 1,1, 18 },
    { "Harmonic Glass",       5,3,172,4,4, 42,  5,3,160,3,  4,0,0, 5, 20, 195,160, 65,  0, 0,2, 52, 2,20, 4, 7,1,164, 62, 32, 38, 28, 18,125,130,115, 208, 20, 75, 16,120,165,125, 0,  0,128, 5,116, 84, 4,190,124, 0,0,  0 },
    { "Phaser Poly Clav",     1,1,148,3,3,  0,  0,1, 88,3,  2,0,0, 4,  0, 212,135, 50,  0, 0,1, 76, 0, 8, 0, 3,0,146, 58, 28, 60, 20,  2, 68, 45, 55, 216, 16,105,  2, 62, 70, 48, 5, 96,134, 4, 88, 66, 1,115, 60, 0,0,  0 },
}};

inline void applySys8FactoryPreset(
    std::array<float, ABDRSYS8::Registry::kParameterCount>& params,
    int index,
    const Sys8ParamIndices& ix) noexcept
{
    for (std::size_t i = 0; i < ABDRSYS8::Registry::kParameterCount; ++i)
        params[i] = ABDRSYS8::Registry::kParameters[i].defaultValue;

    const auto& p = kSys8Presets[static_cast<std::size_t>(std::clamp(index, 0, kSys8FactoryPresetCount - 1))];
    auto set = [&](int idx, float val) noexcept {
        if (idx >= 0 && static_cast<std::size_t>(idx) < params.size())
        {
            const auto& s = ABDRSYS8::Registry::kParameters[static_cast<std::size_t>(idx)];
            params[static_cast<std::size_t>(idx)] = std::clamp(val, s.minValue, s.maxValue);
        }
    };
    set(ix.osc1Wave, p.o1W); set(ix.osc1Var, p.o1Var); set(ix.osc1Color, p.o1C);
    set(ix.osc1Octave, p.o1Oct); set(ix.osc1Mod, p.o1Mod); set(ix.osc1CrossMod, p.o1XMod);
    set(ix.osc2Wave, p.o2W); set(ix.osc2Var, p.o2Var); set(ix.osc2Color, p.o2C);
    set(ix.osc2Octave, p.o2Oct); set(ix.osc2Fine, p.o2Fine); set(ix.osc2Ring, p.o2Ring); set(ix.osc2Sync, p.o2Sync);
    set(ix.osc3Wave, p.o3W); set(ix.osc3Color, p.o3C);
    set(ix.mixOsc1, p.mix1); set(ix.mixOsc2, p.mix2); set(ix.mixOsc3, p.mix3); set(ix.mixNoise, p.mixN);
    set(ix.lfoWave, p.lfoW); set(ix.lfoVar, p.lfoVar); set(ix.lfoRate, p.lfoR);
    set(ix.lfoPit, p.lfoP); set(ix.lfoFlt, p.lfoF); set(ix.lfoAmp, p.lfoA);
    set(ix.fltVar, p.fltVar); set(ix.fltType, p.fltType); set(ix.fltCut, p.cut); set(ix.fltRes, p.res);
    set(ix.fltHpf, p.hpf); set(ix.fltEnv, p.fEnv); set(ix.fltKey, p.fKey);
    set(ix.fltAtk, p.fAtk); set(ix.fltDec, p.fDec); set(ix.fltSus, p.fSus); set(ix.fltRel, p.fRel);
    set(ix.ampLvl, p.ampLvl); set(ix.ampTone, p.ampTone); set(ix.ampVel, p.ampVel);
    set(ix.ampAtk, p.ampAtk); set(ix.ampDec, p.ampDec); set(ix.ampSus, p.ampSus); set(ix.ampRel, p.ampRel);
    set(ix.fxType, p.fxType); set(ix.fxDepth, p.fxD); set(ix.fxTone, p.fxT);
    set(ix.dlyType, p.dlyType); set(ix.dlyTime, p.dlyT); set(ix.dlyLvl, p.dlyL);
    set(ix.revType, p.revType); set(ix.revTime, p.revT); set(ix.revLvl, p.revL);
    set(ix.mono, p.mono); set(ix.legato, p.legato); set(ix.porta, p.porta); set(ix.pan, 5.0f);
}
} // namespace abd::abdrsys8::plugin
