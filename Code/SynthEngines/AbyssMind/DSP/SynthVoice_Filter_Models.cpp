#include <algorithm>
#include <cmath>
#include "DmDSPHelpers.h"
#include "SynthVoice.h"
#include "DmKorgMS20VCF.h"
#include "DmMoogLadderVCF.h"

namespace ABD
{
namespace
{
// Tabla empírica de profundidad de modulación LFO → VCF Cutoff en octavas.
// Medida punto a punto contra hardware físico Behringer DeepMind 12 mediante barrido sistemático
// de 12 profundidades (0..255) a lo largo del recorrido analógico del filtro OTA (IR3109).
static constexpr float kVcfLfoDepthOctavesTable[256] = {
    0.0000f, 0.0013f, 0.0027f, 0.0040f, 0.0053f, 0.0066f, 0.0080f, 0.0093f, 0.0106f, 0.0119f, 0.0132f, 0.0146f, 0.0159f,
    0.0172f, 0.0186f, 0.0199f, 0.0212f, 0.0225f, 0.0238f, 0.0252f, 0.0265f, 0.0281f, 0.0297f, 0.0313f, 0.0329f, 0.0344f,
    0.0360f, 0.0376f, 0.0392f, 0.0408f, 0.0424f, 0.0440f, 0.0456f, 0.0472f, 0.0488f, 0.0503f, 0.0519f, 0.0535f, 0.0551f,
    0.0567f, 0.0583f, 0.0594f, 0.0606f, 0.0617f, 0.0629f, 0.0640f, 0.0651f, 0.0663f, 0.0674f, 0.0686f, 0.0697f, 0.0708f,
    0.0720f, 0.0731f, 0.0743f, 0.0754f, 0.0765f, 0.0777f, 0.0788f, 0.0800f, 0.0811f, 0.0868f, 0.0925f, 0.0982f, 0.1039f,
    0.1096f, 0.1153f, 0.1210f, 0.1267f, 0.1324f, 0.1381f, 0.1437f, 0.1494f, 0.1551f, 0.1608f, 0.1665f, 0.1722f, 0.1779f,
    0.1836f, 0.1893f, 0.1950f, 0.1993f, 0.2037f, 0.2080f, 0.2123f, 0.2167f, 0.2210f, 0.2253f, 0.2297f, 0.2340f, 0.2384f,
    0.2427f, 0.2470f, 0.2514f, 0.2557f, 0.2600f, 0.2644f, 0.2687f, 0.2730f, 0.2774f, 0.2817f, 0.2890f, 0.2962f, 0.3035f,
    0.3108f, 0.3180f, 0.3253f, 0.3326f, 0.3399f, 0.3471f, 0.3544f, 0.3617f, 0.3689f, 0.3762f, 0.3835f, 0.3907f, 0.3980f,
    0.4053f, 0.4126f, 0.4198f, 0.4271f, 0.4378f, 0.4486f, 0.4593f, 0.4701f, 0.4808f, 0.4916f, 0.5023f, 0.5131f, 0.5238f,
    0.5345f, 0.5453f, 0.5560f, 0.5668f, 0.5775f, 0.5883f, 0.5990f, 0.6098f, 0.6205f, 0.6313f, 0.6420f, 0.6491f, 0.6562f,
    0.6633f, 0.6703f, 0.6774f, 0.6845f, 0.6916f, 0.6987f, 0.7058f, 0.7128f, 0.7199f, 0.7270f, 0.7341f, 0.7412f, 0.7483f,
    0.7554f, 0.7624f, 0.7695f, 0.7766f, 0.7837f, 0.7899f, 0.7962f, 0.8024f, 0.8086f, 0.8148f, 0.8211f, 0.8273f, 0.8335f,
    0.8398f, 0.8460f, 0.8522f, 0.8585f, 0.8647f, 0.8709f, 0.8771f, 0.8834f, 0.8896f, 0.8958f, 0.9021f, 0.9083f, 0.9123f,
    0.9163f, 0.9203f, 0.9243f, 0.9284f, 0.9324f, 0.9364f, 0.9404f, 0.9444f, 0.9484f, 0.9524f, 0.9564f, 0.9604f, 0.9644f,
    0.9685f, 0.9725f, 0.9765f, 0.9805f, 0.9845f, 0.9885f, 0.9912f, 0.9939f, 0.9966f, 0.9992f, 1.0019f, 1.0046f, 1.0073f,
    1.0100f, 1.0127f, 1.0153f, 1.0180f, 1.0207f, 1.0234f, 1.0261f, 1.0288f, 1.0315f, 1.0341f, 1.0368f, 1.0395f, 1.0422f,
    1.0445f, 1.0467f, 1.0490f, 1.0512f, 1.0535f, 1.0557f, 1.0580f, 1.0602f, 1.0625f, 1.0648f, 1.0670f, 1.0693f, 1.0715f,
    1.0738f, 1.0760f, 1.0783f, 1.0805f, 1.0828f, 1.0850f, 1.0873f, 1.0873f, 1.0874f, 1.0874f, 1.0875f, 1.0875f, 1.0876f,
    1.0876f, 1.0877f, 1.0877f, 1.0878f, 1.0878f, 1.0879f, 1.0879f, 1.0880f, 1.0880f,
};
}  // namespace

float SynthVoice::evalVcfLfoDepthOctaves(float normalizedDepth) noexcept
{
    const float scaled = std::clamp(normalizedDepth, 0.0f, 1.0f) * 255.0f;
    const int idx = std::clamp(static_cast<int>(scaled), 0, 254);
    const float frac = scaled - static_cast<float>(idx);
    return kVcfLfoDepthOctavesTable[idx] + frac * (kVcfLfoDepthOctavesTable[idx + 1] - kVcfLfoDepthOctavesTable[idx]);
}

float SynthVoice::syncAndProcessFilterModel(int activeModel, float combinedOsc, float cutoffHz, float effectiveRes)
{
    if (params.vcfPoleMode != lastPoleMode)
    {
        vcf.setPoleMode(params.vcfPoleMode);
        lastPoleMode = params.vcfPoleMode;
    }
    int effectiveOversample = params.vcfOversample == 0 ? 1 : params.vcfOversample == 1 ? 2 : 4;
    if (effectiveOversample != lastOversample)
    {
        vcf.setOversample(effectiveOversample);
        lastOversample = effectiveOversample;
    }
    if (params.vcfVoicingMode != lastVcfVoicingMode)
    {
        if (params.vcfVoicingMode == 0)
        {
            vcf.setMode(JunoVCF_ZDF::Mode::DeepMind);
            abd::dsp::VcfVoicing dmVoicing;
            dmVoicing.resonanceCurve = [](float r)
            {
                const float baseK = JunoVCF_ZDF::ResK_J106(std::clamp(r * 1.24f, 0.0f, 1.0f));
                return baseK * (1.0f + 0.45f * std::max(0.0f, r - 0.50f));
            };
            dmVoicing.gainCompCurve = [](float r)
            { return 1.0f / (1.0f + abd::dsp::VcfCalibration::kDeepMindGainCompStrength * r * r); };
            dmVoicing.stageSaturationAmount = abd::dsp::VcfCalibration::kDeepMindStageSaturation;
            vcf.setVoicing(dmVoicing);
        }
        else
        {
            vcf.setMode(JunoVCF_ZDF::Mode::Juno106);
        }
        lastVcfVoicingMode = params.vcfVoicingMode;
    }
    if (activeModel != lastVcfModel)
    {
        vcf.prepare(sampleRate);
        moogVcf.prepare(sampleRate);
        korgVcf.prepare(sampleRate);
        lastVcfModel = activeModel;
    }
    if (params.vcfMoogSubMode != lastMoogSubMode)
    {
        moogVcf.prepare(sampleRate);
        lastMoogSubMode = params.vcfMoogSubMode;
    }
    if (params.vcfKorgSubMode != lastKorgSubMode)
    {
        korgVcf.prepare(sampleRate);
        lastKorgSubMode = params.vcfKorgSubMode;
    }

    switch (activeModel)
    {
    case 1:
        moogVcf.setCutoff(cutoffHz);
        moogVcf.setResonance(effectiveRes);
        moogVcf.setPoleMode(params.vcfPoleMode);
        moogVcf.setSubMode(params.vcfMoogSubMode);
        return moogVcf.process(combinedOsc);
    case 2:
        korgVcf.setCutoff(cutoffHz);
        korgVcf.setResonance(effectiveRes);
        korgVcf.setPoleMode(params.vcfPoleMode);
        korgVcf.setSubMode(params.vcfKorgSubMode);
        return korgVcf.process(combinedOsc);
    default:
        break;
    }
    vcf.setCutoff(cutoffHz);
    vcf.setResonance(effectiveRes);
    return vcf.process(combinedOsc);
}
}  // namespace ABD
