#include "Sys8SoundEngine.h"

#include "Sys8FactoryPresets.h"
#include "DspCore/DspCore.h"
#include "SynthCore/SemanticRoleHash.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace abd::engines
{

namespace
{
using Id = Sys8SoundEngine::ControlInputId;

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

// Quarantine note: Calibration v2.6 (VST2 v1.3.3, 2.35 dB / 0.8412); 0/114 SysEx addresses verified against hardware.
Sys8SoundEngine::Sys8SoundEngine() noexcept
{
    indices_ = abd::abdrsys8::plugin::resolveSys8Indices();
    (void)loadFactoryPreset(0);
    prepare(48000.0, 512);
}

void Sys8SoundEngine::prepare(double sampleRate, int) noexcept
{
    voice_.prepare((sampleRate > 1000.0) ? sampleRate : 48000.0);
    clearControlInputs();
    silentSamples_ = 0;
    syncModulatedPatch();
}

void Sys8SoundEngine::reset() noexcept
{
    voice_.reset();
    clearControlInputs();
    hasTriggered_ = false;
    silentSamples_ = 0;
    syncModulatedPatch();
}

int Sys8SoundEngine::getFactoryPresetCount() const noexcept
{
    return abd::abdrsys8::plugin::kSys8FactoryPresetCount;
}

const char* Sys8SoundEngine::getFactoryPresetName(int index) const noexcept
{
    if (index < 0 || index >= abd::abdrsys8::plugin::kSys8FactoryPresetCount)
        return abd::abdrsys8::plugin::kSys8Presets[0].name;
    return abd::abdrsys8::plugin::kSys8Presets[static_cast<std::size_t>(index)].name;
}

int Sys8SoundEngine::getFactoryPresetCategory(int) const noexcept
{
    return 0;
}

bool Sys8SoundEngine::loadFactoryPreset(int index) noexcept
{
    if (index < 0 || index >= abd::abdrsys8::plugin::kSys8FactoryPresetCount)
        return false;
    abd::abdrsys8::plugin::applySys8FactoryPreset(rawParams_, index, indices_);
    decodeBasePatchFromParams();
    updatePresetNameBuffer(abd::abdrsys8::plugin::kSys8Presets[static_cast<std::size_t>(index)].name);
    syncModulatedPatch();
    return true;
}

const EngineControlInputDescriptor* Sys8SoundEngine::getControlInputDescriptors(std::size_t& outCount) const noexcept
{
    outCount = sizeof(kControlInputs) / sizeof(kControlInputs[0]);
    return kControlInputs;
}

void Sys8SoundEngine::setControlInputs(const float* valuesByDestId, std::size_t arraySize) noexcept
{
    if (valuesByDestId == nullptr) return;
    const std::size_t limit = std::min(arraySize, kControlSlotCount);
    for (std::size_t i = 0; i < limit; ++i)
        controlInputs_[i] = std::clamp(valuesByDestId[i], -1.0f, 1.0f);
    syncModulatedPatch();
}

void Sys8SoundEngine::clearControlInputs() noexcept
{
    controlInputs_.fill(0.0f);
    syncModulatedPatch();
}

void Sys8SoundEngine::setTransportContext(const EngineTransportContext& ctx) noexcept
{
    transport_ = ctx;
    // Note: bpm and aftertouch01 have no target in ABDRSYS8VoiceBlueprint and are ignored intentionally.
    syncModulatedPatch();
}

void Sys8SoundEngine::noteOn(int midiNote, float velocity01, float accent01) noexcept
{
    const float vel = std::clamp(velocity01 + accent01 * 0.2f, 0.0f, 1.0f);
    hasTriggered_ = true;
    silentSamples_ = 0;
    voice_.noteOn(midiNote, vel, modulatedPatch_);
}

void Sys8SoundEngine::noteOff(int midiNote) noexcept
{
    voice_.noteOff(midiNote);
}

void Sys8SoundEngine::allNotesOff() noexcept
{
    voice_.allNotesOff();
}

void Sys8SoundEngine::setSustainPedal(bool down) noexcept
{
    voice_.setSustainPedal(down);
}

bool Sys8SoundEngine::renderBlock(float* outL, float* outR, int numSamples) noexcept
{
    if (outL == nullptr || numSamples <= 0) return false;
    const abd::dsp::ScopedNoDenormals noDenormals;
    float* right = outR ? outR : outL;

    if (!hasTriggered_ || (voice_.activeCount() == 0 && silentSamples_ >= 2048))
    {
        std::memset(outL, 0, static_cast<std::size_t>(numSamples) * sizeof(float));
        if (right != outL)
            std::memset(right, 0, static_cast<std::size_t>(numSamples) * sizeof(float));
        return false;
    }

    voice_.setPitchBendSemitones(transport_.pitchBendSemitones, modulatedPatch_.bendRangeSt);
    (void)voice_.render(outL, right, numSamples, modulatedPatch_);

    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
        peak = std::max(peak, std::max(std::abs(outL[i]), std::abs(right[i])));

    if (voice_.activeCount() == 0 && peak < 1.0e-6f)
        silentSamples_ += numSamples;
    else
        silentSamples_ = 0;
    return true;
}

float Sys8SoundEngine::modOf(ControlInputId id) const noexcept
{
    const auto idx = static_cast<std::size_t>(id);
    return (idx < kControlSlotCount) ? controlInputs_[idx] : 0.0f;
}

void Sys8SoundEngine::decodeBasePatchFromParams() noexcept
{
    basePatch_ = abd::abdrsys8::plugin::decodeSys8Patch(rawParams_, indices_);
}

void Sys8SoundEngine::syncModulatedPatch() noexcept
{
    modulatedPatch_ = basePatch_;
    const float cutMod = modOf(ControlInputId::CutoffOffset);
    if (cutMod != 0.0f)
        modulatedPatch_.cutoffHz = std::clamp(basePatch_.cutoffHz * std::exp2(cutMod * 3.0f), 28.0f, 21712.0f);
    modulatedPatch_.res01 = std::clamp(basePatch_.res01 + modOf(ControlInputId::ResonanceOffset) * 0.5f, 0.0f, 0.99f);
    modulatedPatch_.filterEnv = std::clamp(basePatch_.filterEnv + modOf(ControlInputId::FilterEnvDepthOffset), -1.0f, 1.0f);
    modulatedPatch_.ampAtkMs = std::clamp(basePatch_.ampAtkMs * std::exp2(modOf(ControlInputId::AmpAttackOffset) * 2.0f), 0.5f, 3316.5f);
    modulatedPatch_.ampDecMs = std::clamp(basePatch_.ampDecMs * std::exp2(modOf(ControlInputId::AmpDecayOffset) * 2.0f), 1.2f, 4359.8f);
    modulatedPatch_.ampSus01 = std::clamp(basePatch_.ampSus01 + modOf(ControlInputId::AmpSustainOffset), 0.0f, 1.0f);
    modulatedPatch_.ampRelMs = std::clamp(basePatch_.ampRelMs * std::exp2(modOf(ControlInputId::AmpReleaseOffset) * 2.0f), 1.0f, 4411.8f);
    modulatedPatch_.lfoRateHz = std::clamp(basePatch_.lfoRateHz * std::exp2(modOf(ControlInputId::LfoRateOffset) * 2.0f), 0.05f, 124.1f);
    modulatedPatch_.lfoFilter = std::clamp(basePatch_.lfoFilter + modOf(ControlInputId::LfoDepthOffset), -1.0f, 1.0f);
    modulatedPatch_.ampLevel = std::clamp(basePatch_.ampLevel + modOf(ControlInputId::VolumeOffset) * 0.5f, 0.0f, 1.0f);
    modulatedPatch_.pan01 = std::clamp(basePatch_.pan01 + modOf(ControlInputId::PanOffset) * 0.5f, 0.0f, 1.0f);
    modulatedPatch_.portamentoMs = std::clamp(basePatch_.portamentoMs + modOf(ControlInputId::GlideOffset) * 500.0f, 0.0f, 1535.0f);
    modulatedPatch_.transposeSt = std::clamp(
        basePatch_.transposeSt + static_cast<int>(std::lround(transport_.masterTuneSemitones)), -24, 24);
    voice_.setModWheel(std::clamp(transport_.modWheel01 + modOf(ControlInputId::ModWheelOffset), 0.0f, 1.0f));
}

void Sys8SoundEngine::updatePresetNameBuffer(std::string_view name) noexcept
{
    presetName_.fill('\0');
    const std::size_t n = std::min(name.size(), presetName_.size() - 1u);
    if (n > 0u) std::memcpy(presetName_.data(), name.data(), n);
}

} // namespace abd::engines
