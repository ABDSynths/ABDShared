#include <algorithm>
#include <cmath>
#include "SynthVoice.h"

namespace ABD
{
namespace
{
// Profundidad del vibrato dedicado (osc1_pitch_mod / osc2_pitch_mod).
//
// Medido en hardware Behringer DeepMind 12 mediante barrido empírico de alta resolución
// (25 puntos entre byte 0 y 255): la respuesta del potenciómetro no es lineal.
// En el tramo bajo (bytes 0..108) ofrece resolución fina para vibrato sutil (~0.017 st/byte,
// alcanzando ~1.8 st de amplitud bipolar a byte 110), mientras que a partir de byte 110
// la curva se expande rápidamente hasta +/- 37.3 semitonos (+/- 3.1 octavas) a fondo de escala.
// Modelar esto con una ganancia lineal fija (ej. 4.92 st) causaba que a fader alto (byte 200)
// el motor sólo recorriera +/- 3.86 st frente a los +/- 20.56 st del hardware (error exacto x0.18 ~ x0.15).
static constexpr float kPitchModDepthSemitonesTable[256] = {
    0.0000f,  0.0173f,  0.0346f,  0.0519f,  0.0692f,  0.0865f,  0.1038f,  0.1211f,  0.1384f,  0.1557f,  0.1730f,
    0.1905f,  0.2080f,  0.2255f,  0.2430f,  0.2605f,  0.2780f,  0.2955f,  0.3130f,  0.3305f,  0.3480f,  0.3652f,
    0.3824f,  0.3996f,  0.4168f,  0.4340f,  0.4512f,  0.4684f,  0.4856f,  0.5028f,  0.5200f,  0.5370f,  0.5540f,
    0.5710f,  0.5880f,  0.6050f,  0.6220f,  0.6390f,  0.6560f,  0.6730f,  0.6900f,  0.7066f,  0.7232f,  0.7398f,
    0.7564f,  0.7730f,  0.7896f,  0.8062f,  0.8228f,  0.8394f,  0.8560f,  0.8721f,  0.8882f,  0.9043f,  0.9204f,
    0.9365f,  0.9526f,  0.9687f,  0.9848f,  1.0009f,  1.0170f,  1.0321f,  1.0472f,  1.0623f,  1.0774f,  1.0925f,
    1.1076f,  1.1227f,  1.1378f,  1.1529f,  1.1680f,  1.1831f,  1.1982f,  1.2133f,  1.2284f,  1.2435f,  1.2586f,
    1.2737f,  1.2888f,  1.3039f,  1.3190f,  1.3337f,  1.3484f,  1.3631f,  1.3778f,  1.3925f,  1.4072f,  1.4219f,
    1.4366f,  1.4513f,  1.4660f,  1.4815f,  1.4970f,  1.5125f,  1.5280f,  1.5435f,  1.5590f,  1.5745f,  1.5900f,
    1.6055f,  1.6210f,  1.6340f,  1.6470f,  1.6600f,  1.6730f,  1.6860f,  1.7206f,  1.7552f,  1.7898f,  1.8244f,
    1.8590f,  2.0690f,  2.2790f,  2.5040f,  2.7290f,  2.9525f,  3.1760f,  3.3910f,  3.6060f,  3.8115f,  4.0170f,
    4.2440f,  4.4710f,  4.6827f,  4.8943f,  5.1060f,  5.3038f,  5.5016f,  5.6994f,  5.8972f,  6.0950f,  6.3157f,
    6.5364f,  6.7571f,  6.9778f,  7.1985f,  7.4192f,  7.6399f,  7.8606f,  8.0813f,  8.3020f,  8.5066f,  8.7112f,
    8.9158f,  9.1204f,  9.3250f,  9.5296f,  9.7342f,  9.9388f,  10.1434f, 10.3480f, 10.5613f, 10.7746f, 10.9879f,
    11.2012f, 11.4145f, 11.6278f, 11.8411f, 12.0544f, 12.2677f, 12.4810f, 12.7004f, 12.9198f, 13.1392f, 13.3586f,
    13.5780f, 13.7974f, 14.0168f, 14.2362f, 14.4556f, 14.6750f, 14.8801f, 15.0852f, 15.2903f, 15.4954f, 15.7005f,
    15.9056f, 16.1107f, 16.3158f, 16.5209f, 16.7260f, 16.9183f, 17.1106f, 17.3029f, 17.4952f, 17.6875f, 17.8798f,
    18.0721f, 18.2644f, 18.4567f, 18.6490f, 18.8402f, 19.0314f, 19.2226f, 19.4138f, 19.6050f, 19.7962f, 19.9874f,
    20.1786f, 20.3698f, 20.5610f, 20.7445f, 20.9280f, 21.1115f, 21.2950f, 21.4785f, 21.6620f, 21.8455f, 22.0290f,
    22.2125f, 22.3960f, 22.5637f, 22.7314f, 22.8991f, 23.0668f, 23.2345f, 23.4022f, 23.5699f, 23.7376f, 23.9053f,
    24.0730f, 24.2529f, 24.4329f, 24.6128f, 24.7927f, 24.9727f, 25.1526f, 25.3325f, 25.5125f, 25.6924f, 25.8723f,
    26.0523f, 26.2322f, 26.4121f, 26.5921f, 26.7720f, 27.2983f, 27.8246f, 28.3509f, 28.8772f, 29.4035f, 29.9298f,
    30.4561f, 30.9824f, 31.5087f, 32.0350f, 32.5613f, 33.0876f, 33.6139f, 34.1402f, 34.6665f, 35.1928f, 35.7191f,
    36.2454f, 36.7717f, 37.2980f,
};
}  // namespace

float SynthVoice::evalPitchModDepthSemitones(float normalizedDepth) noexcept
{
    const float scaled = std::clamp(normalizedDepth, 0.0f, 1.0f) * 255.0f;
    const int idx = std::clamp(static_cast<int>(scaled), 0, 254);
    const float frac = scaled - static_cast<float>(idx);
    return kPitchModDepthSemitonesTable[idx]
           + frac * (kPitchModDepthSemitonesTable[idx + 1] - kPitchModDepthSemitonesTable[idx]);
}

float SynthVoice::calcGlideRate(float portaTime, int portaMode, float intervalSemitones, float sampleRate)
{
    (void) intervalSemitones;
    if (!(portaTime > 0.0f) || !(sampleRate > 0.0f))
        return 1.0f;
    float tau = portaTime * 5.0f;
    const float denomSamples = std::max(1.0f, tau * sampleRate);
    bool isFixRate = (portaMode == 2 || portaMode == 3 || (portaMode >= 6 && portaMode <= 13));
    if (isFixRate)
        return std::clamp(12.0f / denomSamples, 0.0f, 128.0f);
    float rate = 1.0f - std::exp(-1.0f / denomSamples);
    if (portaMode == 4 || portaMode == 5)
        rate = rate * rate;
    return std::clamp(rate, 0.0f, 1.0f);
}

void SynthVoice::computeOscPitchModulations(float &osc1PitchMod, float &osc2PitchMod)
{
    auto selectPmSource = [this](int src) noexcept -> float
    {
        switch (src)
        {
        case 0:
            return modSources[(int) ModSource::kLFO1];
        case 1:
            return modSources[(int) ModSource::kLFO2];
        case 2:
            return modSources[(int) ModSource::kEnv1VCA];
        case 3:
            return modSources[(int) ModSource::kEnv2VCF];
        case 4:
            return modSources[(int) ModSource::kEnv3MOD];
        case 5:
            return modSources[(int) ModSource::kLFO1Uni];
        case 6:
            return modSources[(int) ModSource::kLFO2Uni];
        default:
            return 0.0f;
        }
    };

    const float oscBothPitchMod = getDestMod(ModDestination::kOscBothPitch) * 12.0f;
    osc1PitchMod = oscBothPitchMod + getDestMod(ModDestination::kOsc1Pitch) * 12.0f;
    osc2PitchMod = oscBothPitchMod + getDestMod(ModDestination::kOsc2Pitch) * 12.0f;

    const float kpSq = modSources[(int) ModSource::kKeyPressure] * modSources[(int) ModSource::kKeyPressure];
    const float mwSq = modSources[(int) ModSource::kModWheel] * modSources[(int) ModSource::kModWheel];

    // --- Dedicated OSC1 pitch modulation (osc1_pm_source + osc1_pitch_mod) ---
    const float osc1DedicatedPitchSrc = selectPmSource(params.osc1PmSource);
    // Hardware DeepMind 12: Aftertouch > Pitch Mod y ModWheel > Pitch Mod escalan
    // la profundidad de la fuente seleccionada en osc1_pm_source (vibrato/PM).
    const float osc1TotalPmDepth = std::clamp(params.osc1PitchMod + getDestMod(ModDestination::kOsc1PmDepth)
                                                  + params.osc1LfoAftertouch * kpSq + params.osc1LfoModwheel * mwSq,
                                              0.0f,
                                              1.0f);
    const float osc1ExtraPitchMod = osc1DedicatedPitchSrc * evalPitchModDepthSemitones(osc1TotalPmDepth);
    osc1PitchMod += osc1ExtraPitchMod;
    if (params.osc1PmMode == 0)
        osc2PitchMod += osc1ExtraPitchMod;

    // --- Dedicated OSC2 pitch modulation (osc2_pm_source + osc2_pitch_mod) ---
    const float osc2DedicatedPitchSrc = selectPmSource(params.osc2PmSource);
    const float osc2TotalPmDepth = std::clamp(params.osc2PitchMod + getDestMod(ModDestination::kOsc2PmDepth)
                                                  + params.osc2AftertouchPitch * kpSq + params.osc2ModwheelPitch * mwSq,
                                              0.0f,
                                              1.0f);
    osc2PitchMod += osc2DedicatedPitchSrc * evalPitchModDepthSemitones(osc2TotalPmDepth);
}

void SynthVoice::updateOscPwmAndToneMod()
{
    auto selectWaveModSource = [this](int src) noexcept -> float
    {
        switch (src)
        {
        case 1:
            return modSources[(int) ModSource::kLFO1];
        case 2:
            return modSources[(int) ModSource::kLFO2];
        case 3:
            return modSources[(int) ModSource::kEnv1VCA];
        case 4:
            return modSources[(int) ModSource::kEnv2VCF];
        case 5:
            return modSources[(int) ModSource::kEnv3MOD];
        default:
            return 0.0f;
        }
    };

    // Modulación PWM en OSC1
    const float pwmSourceValue = selectWaveModSource(params.osc1PwmSource);
    const float pwmMod = getDestMod(ModDestination::kOsc1SquareWidth);
    const float pwmBase = (params.osc1PwmSource == 0) ? params.osc1PwmAmount : 0.5f;
    const float pwmModulation = (params.osc1PwmSource > 0) ? pwmSourceValue * params.osc1PwmAmount * 0.5f : 0.0f;
    // HW forensic: at byte 255 the DCO1 pulse collapses to DC (duty=1.0, silence).
    osc1.setModulationValue((int) Oscillator::ModulationDestination::kPWM,
                            std::clamp(pwmBase + pwmModulation + pwmMod, 0.0f, 1.0f));

    // Modulación Tone Mod en OSC2
    const float toneModSourceValue = selectWaveModSource(params.osc2TpmSource);
    const float toneMod = getDestMod(ModDestination::kOsc2ToneMod);
    float toneModScaled = 0.0f;
    if (params.osc2TpmSource == 0)
        toneModScaled = params.osc2ToneMod;
    else if (params.osc2TpmSource == 1 || params.osc2TpmSource == 2)
        // LFO1/LFO2 son bipolares [-1, +1]: mapear a [0, osc2ToneMod] para no recortar el semiciclo negativo.
        toneModScaled = (0.5f + 0.5f * toneModSourceValue) * params.osc2ToneMod;
    else
        toneModScaled = toneModSourceValue * params.osc2ToneMod;
    osc2.setModulationValue((int) Oscillator::ModulationDestination::kToneMod,
                            std::clamp(toneModScaled + toneMod, 0.0f, 1.0f));
}

}  // namespace ABD
