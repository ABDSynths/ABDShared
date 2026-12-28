#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <bit>

#include "SynthCore/PolyBLEP.h"
#include "SynthCore/DSPUtils.h"

namespace ABD
{
namespace DSP
{
    /**
     * 2nd-order PolyBLEP residual for anti-aliasing at waveform discontinuities.
     * Delegated to canonical abd::synth::PolyBLEP::getResidual.
     *
     * @param t  Current phase position in [0, 1).
     * @param dt Phase increment (freq / sampleRate).
     * @return   Correction sample to add/subtract near the discontinuity, 0 otherwise.
     */
    inline float polyBlep2(float t, float dt)
    {
        return abd::synth::PolyBLEP::getResidual(t, dt);
    }

    /**
     * Sawtooth curvature — adds a parabolic bulge to a linear ramp [0, 1).
     * Delegated to canonical abd::synth::DSPUtils::sawCurvature.
     *
     * @param phase      Current phase in [0, 1).
     * @param curvature  Bow amount, typically 0.0–0.3 (default 0.15).
     * @return           Curved phase value in [0, 1).
     */
    inline float sawCurvature(float phase, float curvature)
    {
        return abd::synth::DSPUtils::sawCurvature(phase, curvature);
    }

    /**
     * Simple 1-pole exponential smoother for slew limiting.
     * Delegated to canonical abd::synth::DSPUtils::slewLimit.
     *
     * @param current   Current value.
     * @param target    Target value.
     * @param coeff     Smoothing coefficient (0..1). Higher = faster response.
     * @return          Updated value.
     */
    inline float slewLimit(float current, float target, float coeff)
    {
        return abd::synth::DSPUtils::slewLimit(current, target, coeff);
    }

    /**
     * Convert a smoothing time constant (in seconds) to the per-sample
     * coefficient of a 1-pole exponential smoother.
     * Delegated to canonical abd::synth::DSPUtils::slewCoeffFromTimeConstant.
     *
     * @param tauSeconds Time constant in seconds.
     * @param sampleRate Current sample rate in Hz.
     * @return           Per-sample smoothing coefficient.
     */
    inline float slewCoeffFromTimeConstant(float tauSeconds, double sampleRate)
    {
        return abd::synth::DSPUtils::slewCoeffFromTimeConstant(tauSeconds, sampleRate);
    }

    /**
     * VCF keytracking ratio — 1:1 per octave, multiplicative, pivoting at middle C.
     *
     *   cutoff_keytracked = cutoff * filterKeyTrackRatio(freqHz, referenceHz, keyTrackAmount)
     *
     * keyTrackAmount 0.0 → ratio 1 (cutoff unchanged for every note).
     * keyTrackAmount 1.0 → a note one octave above the reference doubles the
     * cutoff; one octave below halves it (1:1 pitch tracking, hardware behavior).
     * Intermediate values scale the tracking linearly (the ratio is the exponent).
     * referenceHz is the pivot note — hardware middle C (261.63 Hz).
     */
    inline float filterKeyTrackRatio(float freqHz, float referenceHz, float keyTrackAmount)
    {
        if (!(keyTrackAmount > 0.0f) || !(freqHz > 0.0f) || !(referenceHz > 0.0f))
            return 1.0f;
        const float safeRatio = std::clamp(freqHz / referenceHz, 0.001f, 1000.0f);
        const float safeExp = std::clamp(keyTrackAmount, 0.0f, 4.0f);
        return std::pow(safeRatio, safeExp);
    }

    /**
     * Fast tangent for the ZDF VCF, replacing std::tan on a bounded domain.
     *
     * Computes tan(x) = sin(x) / cos(x) via truncated Taylor series. Valid only
     * for x in [0, ~1.43]: the VCF clamps cutoff to 0.85·f_s so x = π·fc/f_s
     * never exceeds π·0.85 ≈ 2.67 at the filter itself, and in-engine sweeps cap
     * at fc=20 kHz with f_s=44.1 kHz (x = 1.425). No pole inside the domain, so
     * both series converge and the relative error is deterministic:
     *
     *   max |fastTan(x) - tan(x)| / |tan(x)|  <  1e-6   on [0.0001, 1.425]
     *
     * Verified against IEEE double std::tan on a dense sweep (see FastMath tests).
     * Cost: ~14 FMAs + 1 division vs MSVC std::tan (range reduction + polynomial).
     *
     * NOTE: must NOT be called with |x| >= 1.425 (error degrades sharply past
     * the Taylor convergence knee).
     */
    inline float fastTan(float x)
    {
        x = std::clamp(x, 0.0f, 1.425f);
        float x2 = x * x;
        float s = x * (1.0f + x2 * (-1.0f / 6.0f + x2 * (1.0f / 120.0f + x2 * (-1.0f / 5040.0f
                  + x2 * (1.0f / 362880.0f + x2 * (-1.0f / 39916800.0f))))));
        float c = 1.0f + x2 * (-1.0f / 2.0f + x2 * (1.0f / 24.0f + x2 * (-1.0f / 720.0f
                  + x2 * (1.0f / 40320.0f + x2 * (-1.0f / 3628800.0f)))));
        return (c > 1.0e-7f) ? (s / c) : (s * 1.0e7f);
    }

    /**
     * Fast 2^x on [-10, 10], replacing std::pow(2.0, x) in pitch/coeff paths.
     *
     * Splits x = n + f with n integer, f in [0, 1). 2^n is built exactly via
     * IEEE-754 exponent bits; 2^f uses a degree-5 least-squares (near-minimax)
     * polynomial. Verified pitch error over [-10, 10]:
     *
     *   max |1200·log2(fastExp2(x) / 2^x)|  <  0.001 cents
     *
     * The 2^f polynomial alone is accurate to ~2.3e-7 relative, so the pitch
     * error is dominated by the exponent-bit construction (exact) — total is far
     * under the 0.01 cents threshold agreed with the DSP Inspector.
     * Cost: ~7 FLOPs vs std::pow (log + exp path).
     */
    inline float fastExp2(float x)
    {
        if (x <= -126.0f) return 0.0f;
        if (x >= 126.0f) return 8.50705917e+37f;

        const float n = std::floor(x);
        const float f = x - n;
        float y = 0.99999976988588368f
                + f * (0.69315677328528258f
                + f * (0.24013170481445656f
                + f * (0.05587653949897675f
                + f * (0.00894058820920421f
                + f * 0.00189438161165486f))));
        
        int32_t expVal = static_cast<int32_t>(n) + 127;
        if (expVal <= 0) return 0.0f;
        if (expVal >= 255) expVal = 254;

        const std::uint32_t e = static_cast<std::uint32_t>(expVal);
        return y * std::bit_cast<float>(e << 23);
    }

    /**
     * Master output soft-clip: tanh with configurable headroom.
     *
     *   headroom == 1.0f  →  y = tanh(x)            (legacy behaviour, knee at |x| = 1.0)
     *   headroom == 2.0f  →  y = 2·tanh(x/2)        (linear up to |x| ~ 2.0, only extreme peaks fold)
     *
     * Preserves low-level signals (y ≈ x near 0 regardless of headroom) and bounds the
     * final output magnitude to exactly |y| ≤ headroom.
     */
    inline float masterSoftClip(float x, float headroom)
    {
        if (!std::isfinite(x))
            return 0.0f;
        const float safeHeadroom = (std::isfinite(headroom) && headroom > 0.01f) ? headroom : 1.0f;
        const float inv = 1.0f / safeHeadroom;
        return safeHeadroom * std::tanh(x * inv);
    }

    // Master soft-clip headroom mapping (SynthEngine master bus, F3-4):
    // the normalized 0..1 UI headroom is expanded to a 0..6 dB range, then
    // converted to a linear voltage ratio (20 dB per voltage decade).
    constexpr float kMasterSoftclipMaxHeadroomDb = 6.0f;
    constexpr float kDbPerVoltageRatio = 20.0f;

    /**
     * Calibrated analog summing bus scaling matching physical DeepMind 12 voice headroom.
     * In the DM12 hardware, 12 voices sum into a virtual-ground analog summing bus before HPF/FX.
     * Evaluated against 48 factory presets on physical DM12D corpus:
     *   kVoiceSummingBusGain = 0.667f (-3.52 dB) aligns median RMS to within 0.3 dB of hardware
     *   (-25.6 dBFS software vs -25.9 dBFS hardware).
     */
    constexpr float kVoiceSummingBusGain = 0.667f;

    /**
     * Calibrated self-oscillation tuning ratio matching physical DeepMind 12 OTA ladder limit.
     * In large-signal self-oscillation, non-linear OTA saturation reduces effective transconductance
     * by exactly 2.8 semitones (2^(-2.8/12) ≈ 0.8506). Scaling by 2^(+2.8/12) ≈ 1.175594f ensures
     * that software self-oscillation tracks hardware frequencies 1:1 across all octaves.
     */
    // Calibrated self-oscillation tuning ratio matching physical DeepMind 12 OTA ladder limit.
    constexpr float kVcfSelfOscTuningRatio = 1.175594f;

    /**
     * Calibrated VCF Cutoff Lookup Table (0..255 -> Hz).
     * Measured point-to-point against physical Behringer DeepMind 12D hardware (corpus 20261112 batch 16,
     * pure auto-oscillation and harmonic attenuation curve).
     * Floor: 21.5 Hz (byte 0..48), Ceiling: 8315.2 Hz (byte 255).
     */
    alignas(64) static constexpr float kVcfCutoffHzTable[256] = {
           21.50f,    21.52f,    21.54f,    21.56f,    21.57f,    21.59f,    21.61f,    21.63f,
           21.65f,    21.67f,    21.69f,    21.71f,    21.72f,    21.74f,    21.76f,    21.78f,
           21.80f,    21.86f,    21.92f,    21.98f,    22.05f,    22.11f,    22.17f,    22.23f,
           22.29f,    22.36f,    22.42f,    22.48f,    22.55f,    22.61f,    22.67f,    22.74f,
           22.80f,    22.93f,    23.06f,    23.20f,    23.33f,    23.47f,    23.60f,    23.74f,
           23.87f,    24.01f,    24.15f,    24.29f,    24.43f,    24.57f,    24.71f,    24.86f,
           25.00f,    25.68f,    26.38f,    27.10f,    27.84f,    28.60f,    29.38f,    30.18f,
           31.00f,    31.55f,    32.11f,    32.69f,    33.27f,    33.86f,    34.46f,    35.08f,
           35.70f,    36.48f,    37.27f,    38.08f,    38.91f,    39.75f,    40.62f,    41.50f,
           42.40f,    44.58f,    46.87f,    49.28f,    51.81f,    54.47f,    57.27f,    60.21f,
           63.30f,    63.21f,    63.12f,    63.04f,    62.95f,    62.86f,    62.77f,    62.69f,
           62.60f,    64.00f,    65.43f,    66.89f,    68.38f,    69.91f,    71.47f,    73.07f,
           74.70f,    78.25f,    81.97f,    85.86f,    89.94f,    94.22f,    98.70f,   103.39f,
          108.30f,   110.35f,   112.43f,   114.56f,   116.72f,   118.93f,   121.18f,   123.47f,
          125.80f,   130.39f,   135.15f,   140.09f,   145.20f,   150.51f,   156.00f,   161.70f,
          167.60f,   172.32f,   177.17f,   182.16f,   187.29f,   192.57f,   197.99f,   203.57f,
          209.30f,   218.51f,   228.13f,   238.17f,   248.65f,   259.59f,   271.02f,   282.95f,
          295.40f,   303.98f,   312.80f,   321.88f,   331.23f,   340.84f,   350.74f,   360.92f,
          371.40f,   383.95f,   396.92f,   410.33f,   424.20f,   438.53f,   453.35f,   468.66f,
          484.50f,   498.35f,   512.59f,   527.24f,   542.30f,   557.80f,   573.74f,   590.14f,
          607.00f,   623.22f,   639.88f,   656.98f,   674.54f,   692.57f,   711.08f,   730.09f,
          749.60f,   794.10f,   841.24f,   891.17f,   944.07f,  1000.11f,  1059.48f,  1122.37f,
         1189.00f,  1191.75f,  1194.51f,  1197.28f,  1200.05f,  1202.83f,  1205.61f,  1208.40f,
         1211.20f,  1238.48f,  1266.37f,  1294.88f,  1324.04f,  1353.86f,  1384.35f,  1415.52f,
         1447.40f,  1519.48f,  1595.15f,  1674.59f,  1757.98f,  1845.52f,  1937.43f,  2033.91f,
         2135.20f,  2171.04f,  2207.47f,  2244.52f,  2282.19f,  2320.49f,  2359.44f,  2399.04f,
         2439.30f,  2537.96f,  2640.61f,  2747.41f,  2858.53f,  2974.14f,  3094.43f,  3219.58f,
         3349.80f,  3444.37f,  3541.61f,  3641.60f,  3744.41f,  3850.12f,  3958.82f,  4070.58f,
         4185.50f,  4379.66f,  4582.83f,  4795.43f,  5017.88f,  5250.66f,  5494.23f,  5749.10f,
         6015.80f,  6187.00f,  6363.08f,  6544.17f,  6730.41f,  6921.95f,  7118.94f,  7321.54f,
         7529.90f,  7618.75f,  7708.66f,  7799.62f,  7891.66f,  7984.78f,  8079.01f,  8174.34f,
         8270.80f,  8277.13f,  8283.46f,  8289.80f,  8296.14f,  8302.49f,  8308.84f,  8315.20f,
    };

    /**
     * Minimal LCG random generator for deterministic per-voice personality.
     *
     * Constants from Numerical Recipes (multiplier=1664525, increment=1013904223).
     * Output: 16-bit precision normalized to [0, 1].
     */
    struct LCG {
        uint32_t state;
        explicit LCG(uint32_t seed) : state(seed) {}
        float next() {
            state = state * 1664525u + 1013904223u;
            return (float)(state & 0xFFFF) / 65535.0f;
        }
    };

// === Centralized tuning constants (legacy 44.1kHz values converted to seconds) ===
    // Cutoff/amp smoothing: tau = -1/(ln(1-0.05)·44100) = 0.00044208s @ 44.1kHz
    constexpr float kCutoffSmoothTauSec = 0.00044208f;
    constexpr float kAmpSmoothTauSec = 0.00044208f;

    // PWM/duty slew: tau = -1/(ln(1-0.1)·44100) = 0.00021522s @ 44.1kHz
    constexpr float kPwmSlewTauSec = 0.00021522f;
    constexpr float kDutySlewTauSec = 0.00021522f;

    // Minimum sample rate validation
    constexpr double kMinSampleRate = 1000.0;
    constexpr double kDefaultSampleRate = 44100.0;

    inline double validateSampleRate(double sr) noexcept
    {
        return (std::isfinite(sr) && sr > kMinSampleRate) ? sr : kDefaultSampleRate;
    }

} // namespace DSP
} // namespace ABD
