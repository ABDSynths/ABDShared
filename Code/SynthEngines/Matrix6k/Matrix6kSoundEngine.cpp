#include "Matrix6kSoundEngine.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "DspCore/DspCore.h"
#include "Matrix6kFactoryPresets.h"
#include "Matrix6kSysExCodec.h"
#include "SynthCore/SemanticRoleHash.h"

namespace abd::engines
{
namespace
{
using Id = Matrix6kSoundEngine::ControlInputId;

constexpr EngineControlInputDescriptor kControlInputs[] = {
    { static_cast<abd::synth::ModDestinationId>(Id::CutoffOffset),         "cutoff_offset",     "Filter Cutoff",    abd::synth::role::kFilterCutoff,       -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::ResonanceOffset),      "resonance_offset",  "Filter Resonance", abd::synth::role::kFilterResonance,    -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::FilterEnvDepthOffset), "fenv_depth_offset", "Filter Env Depth", abd::synth::role::kFilterEnvDepth,     -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::AmpAttackOffset),      "amp_attack_offset", "Amp Attack",       abd::synth::role::kAmpEnvAttack,        -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::AmpDecayOffset),       "amp_decay_offset",  "Amp Decay",        abd::synth::role::kAmpEnvDecay,         -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::AmpSustainOffset),     "amp_sustain_offset","Amp Sustain",      abd::synth::role::kAmpEnvSustain,       -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::AmpReleaseOffset),     "amp_release_offset","Amp Release",      abd::synth::role::kAmpEnvRelease,       -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::LfoRateOffset),        "lfo1_rate_offset",  "LFO Rate",         abd::synth::role::kLfo1Rate,            -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::LfoDepthOffset),       "lfo1_depth_offset", "LFO Depth",        abd::synth::role::kLfo1Depth,           -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::VolumeOffset),         "volume_offset",     "Part Volume",      abd::synth::role::kPartVolume,          -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::PanOffset),            "pan_offset",        "Part Pan",         abd::synth::role::kPartPan,             -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::GlideOffset),          "glide_offset",      "Portamento Time",  abd::synth::role::kPortamentoGlideTime, -1.0f, 1.0f, 1.0f },
    { static_cast<abd::synth::ModDestinationId>(Id::ModWheelOffset),       "mod_wheel_offset",  "Mod Wheel",        abd::synth::role::kModulationWheel,     -1.0f, 1.0f, 1.0f },
};
} // namespace

Matrix6kSoundEngine::Matrix6kSoundEngine() noexcept
{
    (void)loadFactoryPreset(0);
}

void Matrix6kSoundEngine::prepare(double sampleRate, int maxBlockSize) noexcept
{
    engine_.prepare(sampleRate, maxBlockSize);
    clearControlInputs();
    syncModulatedPatch();
}

void Matrix6kSoundEngine::reset() noexcept
{
    engine_.reset();
    clearControlInputs();
    hasTriggered_ = false;
    syncModulatedPatch();
}

int Matrix6kSoundEngine::getFactoryPresetCount() const noexcept
{
    return abd::matrix6k::dsp::kMatrixFactoryPresetCount;
}

const char* Matrix6kSoundEngine::getFactoryPresetName(int index) const noexcept
{
    const auto& list = abd::matrix6k::dsp::getMatrix6kFactoryPresets();
    if (index < 0 || index >= static_cast<int>(list.size())) return list[0].name;
    return list[static_cast<std::size_t>(index)].name;
}

int Matrix6kSoundEngine::getFactoryPresetCategory(int index) const noexcept
{
    const auto& list = abd::matrix6k::dsp::getMatrix6kFactoryPresets();
    if (index < 0 || index >= static_cast<int>(list.size())) return 0;
    return list[static_cast<std::size_t>(index)].categoryId;
}

bool Matrix6kSoundEngine::loadFactoryPreset(int index) noexcept
{
    const auto& list = abd::matrix6k::dsp::getMatrix6kFactoryPresets();
    if (index < 0 || index >= static_cast<int>(list.size())) return false;
    basePatch_ = list[static_cast<std::size_t>(index)].patch;
    updatePresetNameBuffer(list[static_cast<std::size_t>(index)].name);
    syncModulatedPatch();
    return true;
}

const EngineControlInputDescriptor* Matrix6kSoundEngine::getControlInputDescriptors(std::size_t& outCount) const noexcept
{
    outCount = sizeof(kControlInputs) / sizeof(kControlInputs[0]);
    return kControlInputs;
}

void Matrix6kSoundEngine::setControlInputs(const float* valuesByDestId, std::size_t arraySize) noexcept
{
    if (!valuesByDestId) return;
    const std::size_t limit = std::min(arraySize, kControlSlotCount);
    for (std::size_t i = 0; i < limit; ++i)
        controlInputs_[i] = std::clamp(valuesByDestId[i], -1.0f, 1.0f);
    syncModulatedPatch();
}

void Matrix6kSoundEngine::clearControlInputs() noexcept
{
    controlInputs_.fill(0.0f);
    syncModulatedPatch();
}

void Matrix6kSoundEngine::setTransportContext(const EngineTransportContext& ctx) noexcept
{
    transport_ = ctx;
}

void Matrix6kSoundEngine::noteOn(int midiNote, float velocity01, float accent01) noexcept
{
    const float vel = std::clamp(velocity01 + accent01 * 0.2f, 0.01f, 1.0f);
    hasTriggered_ = true;
    engine_.noteOn(midiNote, vel, modulatedPatch_);
}

void Matrix6kSoundEngine::noteOff(int midiNote) noexcept
{
    engine_.noteOff(midiNote, 0.5f, modulatedPatch_);
}

void Matrix6kSoundEngine::allNotesOff() noexcept
{
    engine_.allNotesOff();
}

void Matrix6kSoundEngine::setSustainPedal(bool down) noexcept
{
    engine_.setSustainPedal(down, modulatedPatch_);
}

bool Matrix6kSoundEngine::renderBlock(float* outL, float* outR, int numSamples) noexcept
{
    if (!outL || !outR || numSamples <= 0) return false;
    if (!hasTriggered_)
    {
        std::fill_n(outL, numSamples, 0.0f);
        std::fill_n(outR, numSamples, 0.0f);
        return false;
    }
    const bool active = engine_.render(outL, outR, numSamples, modulatedPatch_);
    if (!active) hasTriggered_ = false;
    return active;
}

bool Matrix6kSoundEngine::loadSysExBytes(const std::uint8_t* data, std::size_t len) noexcept
{
    if (!data || len < 5u) return false;
    if (data[0] == 0xF0u && data[1] == 0x10u && data[2] == 0x06u)
    {
        if ((data[3] == 0x01u || data[3] == 0x0Du) && len == abd::matrix6k::dsp::kMatrixSingleSysExLen)
        {
            if (abd::matrix6k::dsp::decodeSinglePatchSysEx(data, len, basePatch_))
            {
                updatePresetNameBuffer(basePatch_.name.data());
                syncModulatedPatch();
                return true;
            }
            return false;
        }
        if (data[3] == 0x06u && len >= 7u)
        {
            const bool ok = abd::matrix6k::dsp::applyRemoteParamEdit(basePatch_, data[4], data[5]);
            if (ok) syncModulatedPatch();
            return ok;
        }
        if (data[3] == 0x0Bu && len >= 9u)
        {
            const bool ok = abd::matrix6k::dsp::applyMatrixBusEdit(basePatch_, data[4], data[5], data[6], data[7]);
            if (ok) syncModulatedPatch();
            return ok;
        }
    }
    return false;
}

float Matrix6kSoundEngine::modOf(ControlInputId id) const noexcept
{
    return controlInputs_[static_cast<std::size_t>(id)];
}

void Matrix6kSoundEngine::syncModulatedPatch() noexcept
{
    modulatedPatch_ = basePatch_;
    modulatedPatch_.vcfFreq = std::clamp(basePatch_.vcfFreq + static_cast<int>(std::lround(modOf(Id::CutoffOffset) * 36.0f)), 0, 127);
    modulatedPatch_.vcfRes = std::clamp(basePatch_.vcfRes + static_cast<int>(std::lround(modOf(Id::ResonanceOffset) * 32.0f)), 0, 63);
    modulatedPatch_.fixedMods[abd::matrix6k::dsp::kFixVcfEnv1] = std::clamp(
        basePatch_.fixedMods[abd::matrix6k::dsp::kFixVcfEnv1] + static_cast<int>(std::lround(modOf(Id::FilterEnvDepthOffset) * 48.0f)), -63, 63);
    modulatedPatch_.env[1].attack = std::clamp(basePatch_.env[1].attack + static_cast<int>(std::lround(modOf(Id::AmpAttackOffset) * 32.0f)), 0, 63);
    modulatedPatch_.env[1].decay = std::clamp(basePatch_.env[1].decay + static_cast<int>(std::lround(modOf(Id::AmpDecayOffset) * 32.0f)), 0, 63);
    modulatedPatch_.env[1].sustain = std::clamp(basePatch_.env[1].sustain + static_cast<int>(std::lround(modOf(Id::AmpSustainOffset) * 32.0f)), 0, 63);
    modulatedPatch_.env[1].release = std::clamp(basePatch_.env[1].release + static_cast<int>(std::lround(modOf(Id::AmpReleaseOffset) * 32.0f)), 0, 63);
    modulatedPatch_.lfo[0].speed = std::clamp(basePatch_.lfo[0].speed + static_cast<int>(std::lround(modOf(Id::LfoRateOffset) * 32.0f)), 0, 63);
    modulatedPatch_.lfo[0].amplitude = std::clamp(basePatch_.lfo[0].amplitude + static_cast<int>(std::lround(modOf(Id::LfoDepthOffset) * 32.0f)), 0, 63);
    modulatedPatch_.masterVolume = std::clamp(basePatch_.masterVolume + modOf(Id::VolumeOffset), 0.0f, 1.25f);
    modulatedPatch_.masterPan = std::clamp(basePatch_.masterPan + modOf(Id::PanOffset), -1.0f, 1.0f);
    modulatedPatch_.portaRate = std::clamp(basePatch_.portaRate + static_cast<int>(std::lround(modOf(Id::GlideOffset) * 32.0f)), 0, 63);
    if (std::fabs(modOf(Id::ModWheelOffset)) > 1.0e-5f)
        engine_.setModWheel(std::clamp(modOf(Id::ModWheelOffset), 0.0f, 1.0f));
}

void Matrix6kSoundEngine::updatePresetNameBuffer(std::string_view name) noexcept
{
    presetName_.fill('\0');
    const std::size_t n = std::min(name.size(), presetName_.size() - 1u);
    if (n > 0u) std::memcpy(presetName_.data(), name.data(), n);
}

} // namespace abd::engines
