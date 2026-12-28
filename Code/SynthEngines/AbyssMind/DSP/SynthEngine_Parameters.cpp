#include <algorithm>
#include <cassert>
#include <cmath>
#include "SynthEngine.h"

// El códec de bytes del preset. Vive en Core porque lo usan tambien el
// plugin (PatchController) y el banco de pruebas.
#include "PatchByteCodec.h"

// La capa de traduccion wire <-> dominio.
#include "ParameterConversion.gen.h"

namespace ABD
{
namespace
{
float domainOf(const char *id, float normalizedValue) noexcept
{
    if (const auto *e = Registry::Conversion::findConversionById(id))
        return Registry::Conversion::normalizedToDomain(*e, normalizedValue);
    return normalizedValue;
}
}  // namespace

float SynthEngine::lfoArpSyncHzFromRate(float rateNorm, float bpm)
{
    // Tabla de Clock Divide del hardware DM12 (docs lfos.md:23-48): 20 divisiones
    static const float clockDivisions[20] = {4.0f,         3.0f,         2.0f,          1.0f,         0.5f,
                                             3.0f / 8.0f,  1.0f / 3.0f,  1.0f / 4.0f,   3.0f / 16.0f, 1.0f / 6.0f,
                                             1.0f / 8.0f,  3.0f / 32.0f, 1.0f / 12.0f,  1.0f / 16.0f, 3.0f / 64.0f,
                                             1.0f / 24.0f, 1.0f / 32.0f, 3.0f / 128.0f, 1.0f / 48.0f, 1.0f / 64.0f};
    static const int tableSize = (int) (sizeof(clockDivisions) / sizeof(clockDivisions[0]));

    int raw = std::clamp((int) (rateNorm * 255.0f + 0.5f), 8, 255);
    int index = std::min((int) ((raw - 8) / 247.0f * (tableSize - 1) + 0.5f), tableSize - 1);
    const float division = clockDivisions[index];
    return std::max(bpm, 20.0f) / 60.0f / (division * 4.0f);
}

void SynthEngine::setVoiceMode(int mode)
{
    voiceMode = std::clamp(mode, 0, 12);
}

void SynthEngine::setEnv1Times(float attack, float decay, float sustain, float release)
{
    for (int i = 0; i < kNumVoices; ++i)
        voices[i].env1VCA.setParameters(attack, decay, sustain, release);
}

void SynthEngine::setUnisonDetune(float detune)
{
    unisonDetune = std::clamp(detune, 0.0f, 1.0f);
}

void SynthEngine::setVcaPanSpread(float spread)
{
    vcaPanSpread = std::clamp(spread, 0.0f, 1.0f);
    for (int i = 0; i < kNumVoices; ++i)
        voices[i].voicePanSpread = vcaPanSpread;
}

void SynthEngine::setEngineConfig(const DeepMindEngineConfig &cfg) noexcept
{
    engineConfig_ = cfg;
    activeVoiceLimit_ = std::clamp(cfg.maxActiveVoices, 1, kMaxVoices);
    engineConfig_.maxActiveVoices = activeVoiceLimit_;
    fxEngine.setFxProfile(cfg.fxProfile);
    if (cfg.model == DeepMindModel::Dm12Hardware)
    {
        setVcfModel(0);
        lfo1ExtMode = false;
        lfo2ExtMode = false;
        for (int i = 8; i < ModulationMatrix::kNumSlots; ++i)
            modMatrix.setRoute(i, ModSource::kNone, ModDestination::kNone, 0.0f);
    }
}

void SynthEngine::setVcfModel(int model)
{
    const int m = (engineConfig_.model == DeepMindModel::Dm12Hardware) ? 0 : std::clamp(model, 0, 2);
    for (int i = 0; i < kNumVoices; ++i)
    {
        voices[i].params.vcfModel = m;
        voices[i].cachedVcfModel = m;
    }
}

void SynthEngine::setVcfOversample(int oversample)
{
    const int os = std::clamp(oversample, 0, 2);
    for (int i = 0; i < kNumVoices; ++i)
        voices[i].params.vcfOversample = os;
}

void SynthEngine::setVcfCutoff(float cutoff)
{
    const float c = std::clamp(cutoff, 0.0f, 1.0f);
    for (int i = 0; i < kNumVoices; ++i)
    {
        voices[i].params.vcfCutoff = c;
        voices[i].smoothedCutoffLvl = c;
    }
}

int SynthEngine::loadPatchBytes(const std::uint8_t *patch242, FlatParamStore &store)
{
    assert(patch242 != nullptr);
    if (patch242 == nullptr)
        return 0;

    const int written = store.applyPatchBytes(patch242);
    updateParameters(store);
    return written;
}

void SynthEngine::updateModMatrixAndFxParameters(const abd::synth::ParamReadContext &ctx)
{
    static constexpr const char *kSlotSrcIds[32] = {
        "mod_matrix_slot1_src",  "mod_matrix_slot2_src",  "mod_matrix_slot3_src",  "mod_matrix_slot4_src",
        "mod_matrix_slot5_src",  "mod_matrix_slot6_src",  "mod_matrix_slot7_src",  "mod_matrix_slot8_src",
        "mod_matrix_slot9_src",  "mod_matrix_slot10_src", "mod_matrix_slot11_src", "mod_matrix_slot12_src",
        "mod_matrix_slot13_src", "mod_matrix_slot14_src", "mod_matrix_slot15_src", "mod_matrix_slot16_src",
        "mod_matrix_slot17_src", "mod_matrix_slot18_src", "mod_matrix_slot19_src", "mod_matrix_slot20_src",
        "mod_matrix_slot21_src", "mod_matrix_slot22_src", "mod_matrix_slot23_src", "mod_matrix_slot24_src",
        "mod_matrix_slot25_src", "mod_matrix_slot26_src", "mod_matrix_slot27_src", "mod_matrix_slot28_src",
        "mod_matrix_slot29_src", "mod_matrix_slot30_src", "mod_matrix_slot31_src", "mod_matrix_slot32_src"};
    static constexpr const char *kSlotDestIds[32] = {
        "mod_matrix_slot1_dest",  "mod_matrix_slot2_dest",  "mod_matrix_slot3_dest",  "mod_matrix_slot4_dest",
        "mod_matrix_slot5_dest",  "mod_matrix_slot6_dest",  "mod_matrix_slot7_dest",  "mod_matrix_slot8_dest",
        "mod_matrix_slot9_dest",  "mod_matrix_slot10_dest", "mod_matrix_slot11_dest", "mod_matrix_slot12_dest",
        "mod_matrix_slot13_dest", "mod_matrix_slot14_dest", "mod_matrix_slot15_dest", "mod_matrix_slot16_dest",
        "mod_matrix_slot17_dest", "mod_matrix_slot18_dest", "mod_matrix_slot19_dest", "mod_matrix_slot20_dest",
        "mod_matrix_slot21_dest", "mod_matrix_slot22_dest", "mod_matrix_slot23_dest", "mod_matrix_slot24_dest",
        "mod_matrix_slot25_dest", "mod_matrix_slot26_dest", "mod_matrix_slot27_dest", "mod_matrix_slot28_dest",
        "mod_matrix_slot29_dest", "mod_matrix_slot30_dest", "mod_matrix_slot31_dest", "mod_matrix_slot32_dest"};
    static constexpr const char *kSlotDepthIds[32] = {
        "mod_matrix_slot1_depth",  "mod_matrix_slot2_depth",  "mod_matrix_slot3_depth",  "mod_matrix_slot4_depth",
        "mod_matrix_slot5_depth",  "mod_matrix_slot6_depth",  "mod_matrix_slot7_depth",  "mod_matrix_slot8_depth",
        "mod_matrix_slot9_depth",  "mod_matrix_slot10_depth", "mod_matrix_slot11_depth", "mod_matrix_slot12_depth",
        "mod_matrix_slot13_depth", "mod_matrix_slot14_depth", "mod_matrix_slot15_depth", "mod_matrix_slot16_depth",
        "mod_matrix_slot17_depth", "mod_matrix_slot18_depth", "mod_matrix_slot19_depth", "mod_matrix_slot20_depth",
        "mod_matrix_slot21_depth", "mod_matrix_slot22_depth", "mod_matrix_slot23_depth", "mod_matrix_slot24_depth",
        "mod_matrix_slot25_depth", "mod_matrix_slot26_depth", "mod_matrix_slot27_depth", "mod_matrix_slot28_depth",
        "mod_matrix_slot29_depth", "mod_matrix_slot30_depth", "mod_matrix_slot31_depth", "mod_matrix_slot32_depth"};

    for (int slot = 0; slot < ModulationMatrix::kNumSlots; ++slot)
    {
        int srcVal = ctx.getInt(ctx.userData, kSlotSrcIds[slot]);
        int destVal = ctx.getInt(ctx.userData, kSlotDestIds[slot]);
        float amount = ctx.getFloat(ctx.userData, kSlotDepthIds[slot], 0.0f);

        auto &cached = lastModSlots[static_cast<size_t>(slot)];
        if (srcVal == cached.src && destVal == cached.dest && amount == cached.amount)
            continue;

        cached.src = srcVal;
        cached.dest = destVal;
        cached.amount = amount;

        modMatrix.setRoute(slot, mapHwSourceToModSource(srcVal), mapHwDestToModDestination(destVal), amount);
    }

    fxEngine.updateParameters(ctx);
}

void SynthEngine::updateParameters(const abd::synth::ParamReadContext &ctx)
{
    SynthVoice::VoiceParams commonParams;
    readCommonSynthParams(ctx, commonParams);

    LfoBlockSyncState syncState;
    updateEnvAndLfoParameters(ctx, syncState);
    updateVoiceGlobalAndArpSeqParameters(ctx, commonParams, syncState);
    updateModMatrixAndFxParameters(ctx);
}

}  // namespace ABD
