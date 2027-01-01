#pragma once
/**
 * @file Matrix6kPatch.h
 * @brief Clean-room Oberheim Matrix-6 / Matrix-1000 / Matrix-6000 patch model.
 *
 * Stores all 134 Matrix-1000 patch parameters plus extended Dual-Host controls
 * (voice count 6/12, stereo spread, master tune/pan/volume, vibrato).
 */

#include <array>
#include <cstdint>

namespace abd::matrix6k::dsp
{

inline constexpr int kMatrixMaxVoices = 12;
inline constexpr int kMatrixSlots = 10;
inline constexpr int kFixedModCount = 18;
inline constexpr int kNumSources = 21;
inline constexpr int kNumDestinations = 33;
inline constexpr int kPatchNameLen = 8;

enum class ModSource : int
{
    Unused = 0, Env1, Env2, Env3, Lfo1, Lfo2, Vibrato, Ramp1, Ramp2,
    Keyboard, Portamento, Tracking, Gate, Velocity, ReleaseVel, Pressure,
    Pedal1, Pedal2, Lever1, Lever2, Lever3
};

enum class ModDest : int
{
    Unused = 0,
    Dco1Freq, Dco1Pw, Dco1Shape,
    Dco2Freq, Dco2Pw, Dco2Shape,
    Mix, VcfFm, VcfFreq, VcfRes,
    Vca1, Vca2,
    Env1Delay, Env1Attack, Env1Decay, Env1Release, Env1Amp,
    Env2Delay, Env2Attack, Env2Decay, Env2Release, Env2Amp,
    Env3Delay, Env3Attack, Env3Decay, Env3Release, Env3Amp,
    Lfo1Speed, Lfo1Amp, Lfo2Speed, Lfo2Amp,
    PortaRate
};

struct Matrix6kLfoParams
{
    int speed { 24 };          // 0..63
    int trigger { 0 };         // 0=Free, 1=Single, 2=Multi, 3=Ext
    bool lag { false };
    int wave { 0 };            // 0=Tri, 1=UpSaw, 2=DownSaw, 3=Sq, 4=Rand, 5=Noise, 6=Sampled
    int retrigger { 0 };       // 0..31
    int sampleSource { 0 };    // 0..20
    int amplitude { 63 };      // 0..63
};

struct Matrix6kEnvParams
{
    int trigger { 0 };         // 0..7 (Single/Multi/Ext + Reset)
    int delay { 0 };           // 0..63
    int attack { 0 };          // 0..63
    int decay { 24 };          // 0..63
    int sustain { 48 };        // 0..63
    int release { 20 };        // 0..63
    int amplitude { 63 };      // 0..63
    int lfoTrigger { 0 };      // 0..3
    int mode { 0 };            // 0=Normal, 1=DADR, 2=FreeRun, 3=DADRFreerun
};

struct Matrix6kRampParams
{
    int rate { 20 };           // 0..63
    int mode { 0 };            // 0=Single, 1=Multi, 2=Ext, 3=ExtGated
};

struct Matrix6kModSlot
{
    int source { 0 };          // 0..20
    int amount { 0 };          // -63..+63
    int destination { 0 };     // 0..32
};

enum FixedModIndex : int
{
    kFixDco1Lfo1 = 0, kFixDco1PwLfo2, kFixDco2Lfo1, kFixDco2PwLfo2,
    kFixVcfEnv1, kFixVcfPressure, kFixVca1Velocity, kFixVca2Env2,
    kFixEnv1Velocity, kFixEnv2Velocity, kFixEnv3Velocity,
    kFixLfo1Ramp1, kFixLfo2Ramp2, kFixPortaVelocity,
    kFixFmEnv3, kFixFmPressure, kFixLfo1SpeedPressure, kFixLfo2SpeedKeyb
};

struct Matrix6kPatch
{
    std::array<char, kPatchNameLen + 1> name { 'I','N','I','T','6','0','0','0','\0' };
    int keyboardMode { 0 };    // 0=Reassign, 1=Rotate, 2=Unison, 3=Rob

    // DCO 1
    int dco1Freq { 0 };        // 0..63 (0 = 8' concert pitch)
    int dco1Shape { 0 };       // 0..63 (0=saw, 63=tri)
    int dco1Pw { 31 };         // 0..63
    int dco1Levers { 3 };      // 0=Off, 1=Bend, 2=Vib, 3=Both
    int dco1Waves { 2 };       // 0=Off, 1=Pulse, 2=Saw, 3=Both
    bool dco1Porta { true };
    bool dco1Click { false };

    // DCO 2
    int dco2Freq { 0 };        // 0..63 (0 = 8' concert pitch)
    int dco2Shape { 0 };       // 0..63
    int dco2Pw { 31 };         // 0..63
    int dco2Levers { 3 };      // 0..3
    int dco2Waves { 0 };       // 0..7 (bit0=Pulse, bit1=Saw, bit2=Noise)
    int dco2Detune { 0 };      // -31..+31
    int dco2Keyb { 3 };        // 0=Off, 1=Porta, 2=Keyb, 3=Both
    bool dco2Click { false };
    int syncMode { 0 };        // 0=Off, 1=Soft, 2=Medium, 3=Hard

    // Mix / VCF / VCA
    int dcoMix { 63 };         // 0..63 (63=DCO1, 31=50/50, 0=DCO2)
    int vcfFreq { 127 };       // 0..127
    int vcfRes { 0 };          // 0..63
    int vcfLevers { 3 };       // 0..3
    int vcfKeyb { 2 };         // 0=Off, 1=Porta, 2=Keyb, 3=Both
    int vcfFm { 0 };           // 0..63
    int vca1Level { 63 };      // 0..63

    // Portamento
    int portaRate { 0 };       // 0..63
    int lagMode { 0 };         // 0=Speed, 1=Time, 2=Expo, 3=Expo2
    bool legato { false };

    // Modulators
    std::array<Matrix6kLfoParams, 2> lfo {};
    std::array<Matrix6kEnvParams, 3> env { {
        { 0, 0, 4, 28, 32, 20, 63, 0, 0 },
        { 0, 0, 2, 20, 63, 22, 63, 0, 0 },
        { 0, 0, 10, 24, 32, 20, 63, 0, 0 }
    } };
    int trackSource { 9 };     // default Keyboard
    std::array<int, 5> trackPoints { 0, 16, 32, 48, 63 };
    std::array<Matrix6kRampParams, 2> ramp {};

    // 18 Fixed Panel Modulations (-63..+63) & 10 Matrix Buses
    std::array<int, kFixedModCount> fixedMods {
        0, 0, 0, 0, 0, 0, 0, 63, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    std::array<Matrix6kModSlot, kMatrixSlots> matrix {};

    // Extended / Host controls
    float masterVolume { 0.8f };       // 0..1
    float masterPan { 0.0f };          // -1..+1
    float masterTuneCents { 0.0f };    // -100..+100
    float stereoSpread { 0.25f };      // 0..1
    int voiceCount { 0 };              // 0=6 voices, 1=12 voices
    int bendRangeSemitones { 2 };      // 0..24
    int vibratoSpeed { 40 };           // 0..63
    int vibratoWave { 0 };             // 0..5
    int vibratoAmp { 0 };              // 0..63
    int vibratoModWheel { 28 };        // 0..63
};

} // namespace abd::matrix6k::dsp
