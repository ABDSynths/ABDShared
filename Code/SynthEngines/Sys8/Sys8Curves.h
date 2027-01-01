#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace abd::abdrsys8::plugin::curves
{
// Provisional calibrated laws from MEASUREMENTS_SYSTEM8.md ([M] VST2 v1.3.3; pendiente verificacion en hardware).

inline constexpr float kPitchEnvMaxSt = 35.0f; // [M] §6.3: max pitch env range +-35 st

// [M] §3.2.1: MOD SENS FILTER = CC109; depth in octaves at CC109=127 and Mod Wheel=127.
inline constexpr float kModSensFilterOct = 0.42f;

// [M] §4.3: OSC3/Sub octave multipliers: 0..2 = SIN (-2, -1, 0 oct), 3..5 = TRI (0, -1, -2 oct).
inline constexpr std::array<float, 6> kOsc3SubMult { 0.25f, 0.5f, 1.0f, 1.0f, 0.5f, 0.25f };

[[nodiscard]] inline float lutInterp5(const std::array<float, 5>& tbl, float u01) noexcept
{
    const float x = std::clamp(u01, 0.0f, 1.0f) * 4.0f;
    const std::size_t idx = std::min<std::size_t>(3u, static_cast<std::size_t>(x));
    const float frac = x - static_cast<float>(idx);
    return tbl[idx] + frac * (tbl[idx + 1u] - tbl[idx]);
}

[[nodiscard]] inline float lutInterp9(const std::array<float, 9>& tbl, float u01) noexcept
{
    const float x = std::clamp(u01, 0.0f, 1.0f) * 8.0f;
    const std::size_t idx = std::min<std::size_t>(7u, static_cast<std::size_t>(x));
    const float frac = x - static_cast<float>(idx);
    return tbl[idx] + frac * (tbl[idx + 1u] - tbl[idx]);
}

[[nodiscard]] inline float lutInterpLog5(const std::array<float, 5>& hzTbl, float u01) noexcept
{
    const float x = std::clamp(u01, 0.0f, 1.0f) * 4.0f;
    const std::size_t idx = std::min<std::size_t>(3u, static_cast<std::size_t>(x));
    const float frac = x - static_cast<float>(idx);
    return hzTbl[idx] * std::pow(hzTbl[idx + 1u] / hzTbl[idx], frac);
}

// [M] §4.4: Mixer gain dB relative to full (0..127); OSC3 +1.34 dB, Noise -4.47 dB.
[[nodiscard]] inline float mixerGainLinear(float u01, float offsetDb = 0.0f) noexcept
{
    if (u01 <= 1e-4f) return 0.0f;
    static constexpr std::array<float, 9> kDb { -120.0f, -24.71f, -18.69f, -15.21f, -12.66f, -8.55f, -4.25f, -1.39f, 0.0f };
    const float db = lutInterp9(kDb, u01) + offsetDb;
    return (db <= -96.0f) ? 0.0f : std::pow(10.0f, db * 0.05f);
}

// [M] §4.4: Bus soft-saturation matching +1.82 dB sum compression for OSC1+OSC2 at max.
[[nodiscard]] inline float mixerBusSaturate(float x) noexcept
{
    return std::tanh(x * 0.95f) * 1.05f;
}

// [M] §5.2: Self-oscillation pitch tracking at CC 0, 32, 64, 96, 127.
[[nodiscard]] inline float cutoffHzFromRaw(float u01) noexcept
{
    static constexpr std::array<float, 5> kCutHz { 28.0f, 87.2f, 570.6f, 3621.8f, 21712.0f };
    return lutInterpLog5(kCutHz, u01);
}

// [M] §5.2: Self-oscillation threshold at CC9 >= 112 (u >= 0.88), sub-oscillating <= 96 (u <= 0.755).
[[nodiscard]] inline float resonanceFromRaw(float u01) noexcept
{
    const float u = std::clamp(u01, 0.0f, 1.0f);
    if (u <= 0.755f) return (u / 0.755f) * 0.86f;
    return 0.86f + ((u - 0.755f) / 0.245f) * 0.13f;
}

// [M] §5.1 / tables_2.md: Mild passband compensation on top of Sys1mAcbFilter's natural ladder drop.
[[nodiscard]] inline float filterResPassbandGain(float res01) noexcept
{
    static constexpr std::array<float, 5> kDropDb { 0.0f, -0.4f, -0.8f, -1.2f, -1.6f };
    const float db = lutInterp5(kDropDb, res01);
    return std::pow(10.0f, db * 0.05f);
}

// [M] §5.5: HPF -3 dB corner frequency (Hz) at 9 points.
[[nodiscard]] inline float hpfHzFromRaw(float u01) noexcept
{
    static constexpr std::array<float, 9> kHpfHz { 20.0f, 35.0f, 35.0f, 35.0f, 59.0f, 129.0f, 410.0f, 1852.0f, 4605.0f };
    return lutInterp9(kHpfHz, u01);
}

// [M] §6.1 & §6.6 (f3l_*): Amp Attack 10-90% ms (uncapped).
[[nodiscard]] inline float ampAttackMs(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 0.5f, 35.0f, 65.0f, 176.5f, 466.3f, 1040.2f, 1831.3f, 2670.3f, 3316.5f };
    return lutInterp9(kMs, u01);
}

// [M] §6.1 & §6.6 (f3l_*): Amp Decay time to -20 dB (ms, uncapped).
[[nodiscard]] inline float ampDecayT20Ms(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 1.2f, 58.7f, 118.9f, 226.3f, 612.5f, 1361.8f, 2403.8f, 3527.1f, 4359.8f };
    return lutInterp9(kMs, u01);
}

// [M] §6.1 & §6.6 (f3l_*): Amp Release time to -20 dB (ms, uncapped).
[[nodiscard]] inline float ampReleaseT20Ms(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 1.0f, 60.2f, 119.6f, 229.4f, 615.5f, 1363.8f, 2446.7f, 3567.7f, 4411.8f };
    return lutInterp9(kMs, u01);
}

// [M] §6.1: Amp Sustain non-linear dB LUT (relative to CC127 = 0 dB).
[[nodiscard]] inline float ampSustainLinear(float u01) noexcept
{
    if (u01 <= 1e-4f) return 0.0f;
    static constexpr std::array<float, 9> kDb { -120.0f, -30.68f, -20.60f, -14.47f, -10.01f, -6.68f, -3.98f, -1.78f, 0.0f };
    const float db = lutInterp9(kDb, u01);
    return (db <= -96.0f) ? 0.0f : std::pow(10.0f, db * 0.05f);
}

// [M] §6.2 & §6.6 (f3l_fenv_*): Dedicated Filter Env Attack/Decay/Release/Sustain LUTs.
[[nodiscard]] inline float fltAttackMs(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 2.0f, 31.0f, 78.0f, 174.0f, 499.0f, 563.0f, 2000.1f, 2901.5f, 3589.9f };
    return lutInterp9(kMs, u01);
}

[[nodiscard]] inline float fltDecayT20Ms(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 12.0f, 41.9f, 115.6f, 136.5f, 641.9f, 1379.1f, 2409.4f, 3489.8f, 4109.5f };
    return lutInterp9(kMs, u01);
}

[[nodiscard]] inline float fltReleaseT20Ms(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 2.0f, 45.0f, 97.0f, 187.0f, 482.0f, 1103.0f, 1924.0f, 2715.0f, 3535.0f };
    return lutInterp9(kMs, u01);
}

[[nodiscard]] inline float fltSustainNorm(float u01) noexcept
{
    static constexpr std::array<float, 9> kSus { 0.0f, 0.032f, 0.103f, 0.175f, 0.282f, 0.405f, 0.556f, 0.778f, 1.0f };
    return lutInterp9(kSus, u01);
}

// [M] §6.3 & §6.6 (f3l_penv_*): Dedicated Pitch Env Attack/Decay LUTs (5-point).
[[nodiscard]] inline float pitchEnvAttackMs(float u01) noexcept
{
    static constexpr std::array<float, 5> kMs { 1.0f, 150.0f, 897.0f, 2936.0f, 4185.0f };
    return lutInterp5(kMs, u01);
}

[[nodiscard]] inline float pitchEnvDecayT20Ms(float u01) noexcept
{
    static constexpr std::array<float, 5> kMs { 2.0f, 321.0f, 1671.0f, 5349.0f, 7605.0f };
    return lutInterp5(kMs, u01);
}

// [M] §6.4: LFO Rate Hz (Var 1; CC112 recalculated to 86.8 Hz, CC127 >= 124 Hz [H]).
[[nodiscard]] inline float lfoRateHz(float u01) noexcept
{
    static constexpr std::array<float, 9> kHz { 0.05f, 0.07f, 0.36f, 1.77f, 7.81f, 25.0f, 52.6f, 86.8f, 124.1f };
    return lutInterp9(kHz, u01);
}

// [M] §6.4 & §6.6 (f3l_lfo_fade_*): LFO Fade Time (ms) to 90% depth (uncapped).
[[nodiscard]] inline float lfoFadeMs(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 2.0f, 5.0f, 105.0f, 355.0f, 455.0f, 955.0f, 1805.0f, 4105.0f, 7405.0f };
    return lutInterp9(kMs, u01);
}

// [M] §6.5 & §6.5.1 (f3p_porta_*): Portamento 95% glide time (ms, uncapped).
[[nodiscard]] inline float portamentoMs(float u01) noexcept
{
    static constexpr std::array<float, 9> kMs { 5.0f, 25.0f, 35.0f, 110.0f, 290.0f, 535.0f, 955.0f, 1315.0f, 1535.0f };
    return lutInterp9(kMs, u01);
}

// [M] §6.5: Amp velocity sensitivity relative to sens=0 (-14.88 dB): vel 0/32/64/96/127 -> -32/-25.6/-11.9/-1.1/+6.7 dB.
[[nodiscard]] inline float ampVelocityGain(float vel01, float sens01) noexcept
{
    static constexpr std::array<float, 5> kDb { -32.0f, -25.64f, -11.92f, -1.11f, 6.66f };
    const float db = lutInterp5(kDb, std::clamp(vel01, 0.0f, 1.0f)) * std::clamp(sens01, 0.0f, 1.0f);
    return std::pow(10.0f, db * 0.05f);
}

// [M] §7.3: Delay time 15 ms .. 980 ms.
[[nodiscard]] inline float delayTimeSec(float u01) noexcept
{
    return 0.015f + std::clamp(u01, 0.0f, 1.0f) * 0.965f;
}

// [M] §7.1: Amp Tone (CC69: dark +1.86 dB low at -1, min at 0, bright +9.64 dB high at +1).
inline void ampToneGains(float toneBi, float& loG, float& hiG) noexcept
{
    const float t = std::clamp(toneBi, -1.0f, 1.0f);
    if (t >= 0.0f) { loG = 1.0f; hiG = std::pow(10.0f, (t * 9.64f) * 0.05f); }
    else { loG = std::pow(10.0f, (-t * 1.86f) * 0.05f); hiG = std::pow(10.0f, (t * 2.5f) * 0.05f); }
}

// [M] §7.4: Reverb RT60 (s) for types 0..5 (AMBI, ROOM, HALL1, HALL2, PLATE, MOD) at time 0, 0.5, 1.0.
[[nodiscard]] inline float reverbRt60Sec(int revType, float revTime01) noexcept
{
    static constexpr std::array<std::array<float, 3>, 6> kRt {{
        { 0.05f, 0.43f, 8.58f }, { 0.05f, 0.50f, 3.10f }, { 0.25f, 1.54f, 6.85f },
        { 0.26f, 1.83f, 8.24f }, { 0.27f, 2.05f, 8.99f }, { 0.26f, 1.97f, 8.65f }
    }};
    const auto& row = kRt[static_cast<std::size_t>(std::clamp(revType, 0, 5))];
    const float u = std::clamp(revTime01, 0.0f, 1.0f) * 2.0f;
    if (u <= 1.0f) return row[0] + u * (row[1] - row[0]);
    return row[1] + (u - 1.0f) * (row[2] - row[1]);
}
} // namespace abd::abdrsys8::plugin::curves
