#pragma once

#include "ABDRSYS8VoiceBlueprint.h"
#include "Sys8Patch.h"
#include "Sys8Registry.gen.h"
#include "SynthEngines/ISoundEngine.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace abd::engines
{

/**
 * @brief Clean-room Roland SYSTEM-8 ISoundEngine adapter for ABDShared & ABDMCX0X.
 *
 * Quarantine note: Calibration v2.6 (VST2 v1.3.3, 2.35 dB / 0.8412); 0/114 SysEx
 * addresses verified against hardware. SysEx codec is not wired to any import/export path.
 */
class Sys8SoundEngine final : public ISoundEngine
{
public:
    enum class ControlInputId : std::uint16_t
    {
        None = 0,
        CutoffOffset,
        ResonanceOffset,
        FilterEnvDepthOffset,
        AmpAttackOffset,
        AmpDecayOffset,
        AmpSustainOffset,
        AmpReleaseOffset,
        LfoRateOffset,
        LfoDepthOffset,
        VolumeOffset,
        PanOffset,
        GlideOffset,
        ModWheelOffset,
        kCount
    };

    static constexpr std::size_t kControlSlotCount = static_cast<std::size_t>(ControlInputId::kCount);

    Sys8SoundEngine() noexcept;
    ~Sys8SoundEngine() override = default;

    void prepare(double sampleRate, int maxBlockSize) noexcept override;
    void reset() noexcept override;

    [[nodiscard]] const char* getEngineTypeId() const noexcept override { return "sys8_synth"; }
    [[nodiscard]] const char* getEngineDisplayName() const noexcept override { return "Roland SYSTEM-8"; }
    [[nodiscard]] bool supportsDrumMode() const noexcept override { return false; }
    [[nodiscard]] EngineDescriptor getDescriptor() const noexcept override
    {
        return { getEngineTypeId(), getEngineDisplayName(), false, true, 16 };
    }

    [[nodiscard]] int getFactoryPresetCount() const noexcept override;
    [[nodiscard]] const char* getFactoryPresetName(int index) const noexcept override;
    [[nodiscard]] int getFactoryPresetCategory(int index) const noexcept override;
    bool loadFactoryPreset(int index) noexcept override;
    [[nodiscard]] const char* getCurrentPresetName() const noexcept override { return presetName_.data(); }

    bool setParamByKey(std::string_view key, float value) noexcept override;
    [[nodiscard]] bool getParamByKey(std::string_view key, float& outValue) const noexcept override;
    [[nodiscard]] std::string serializeStateJson() const override;
    bool deserializeStateJson(std::string_view jsonText) override;

    [[nodiscard]] const EngineControlInputDescriptor* getControlInputDescriptors(std::size_t& outCount) const noexcept override;
    void setControlInputs(const float* valuesByDestId, std::size_t arraySize) noexcept override;
    void clearControlInputs() noexcept override;
    void setTransportContext(const EngineTransportContext& ctx) noexcept override;

    void noteOn(int midiNote, float velocity01, float accent01 = 0.0f) noexcept override;
    void noteOff(int midiNote) noexcept override;
    void allNotesOff() noexcept override;
    void setSustainPedal(bool down) noexcept override;
    [[nodiscard]] bool renderBlock(float* outL, float* outR, int numSamples) noexcept override;

    [[nodiscard]] abd::abdrsys8::plugin::ABDRSYS8VoiceBlueprint& voice() noexcept { return voice_; }
    [[nodiscard]] const abd::abdrsys8::plugin::ABDRSYS8VoiceBlueprint& voice() const noexcept { return voice_; }
    [[nodiscard]] abd::abdrsys8::plugin::Sys8Patch& patch() noexcept { return basePatch_; }
    [[nodiscard]] const abd::abdrsys8::plugin::Sys8Patch& patch() const noexcept { return basePatch_; }

private:
    [[nodiscard]] float modOf(ControlInputId id) const noexcept;
    void decodeBasePatchFromParams() noexcept;
    void syncModulatedPatch() noexcept;
    void updatePresetNameBuffer(std::string_view name) noexcept;

    abd::abdrsys8::plugin::ABDRSYS8VoiceBlueprint voice_ {};
    abd::abdrsys8::plugin::Sys8ParamIndices indices_ {};
    std::array<float, ABDRSYS8::Registry::kParameterCount> rawParams_ {};
    abd::abdrsys8::plugin::Sys8Patch basePatch_ {};
    abd::abdrsys8::plugin::Sys8Patch modulatedPatch_ {};
    EngineTransportContext transport_ {};
    std::array<float, kControlSlotCount> controlInputs_ {};
    std::array<char, 64> presetName_ {};
    int silentSamples_ { 0 };
    bool hasTriggered_ { false };
};

} // namespace abd::engines
