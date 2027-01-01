#pragma once
/**
 * @file Matrix6kSoundEngine.h
 * @brief Clean-room Oberheim Matrix-6 / Matrix-1000 / Matrix-6000 ISoundEngine adapter.
 */

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "Matrix6kEngine.h"
#include "SynthEngines/ISoundEngine.h"

namespace abd::engines
{

class Matrix6kSoundEngine final : public ISoundEngine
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

    Matrix6kSoundEngine() noexcept;
    ~Matrix6kSoundEngine() override = default;

    void prepare(double sampleRate, int maxBlockSize) noexcept override;
    void reset() noexcept override;

    [[nodiscard]] const char* getEngineTypeId() const noexcept override { return "matrix6k_synth"; }
    [[nodiscard]] const char* getEngineDisplayName() const noexcept override { return "Oberheim Matrix-6000"; }
    [[nodiscard]] bool supportsDrumMode() const noexcept override { return false; }
    [[nodiscard]] EngineDescriptor getDescriptor() const noexcept override
    {
        return { getEngineTypeId(), getEngineDisplayName(), false, true, 32 };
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

    bool loadSysExBytes(const std::uint8_t* data, std::size_t len) noexcept;

    [[nodiscard]] abd::matrix6k::dsp::Matrix6kEngine& engine() noexcept { return engine_; }
    [[nodiscard]] const abd::matrix6k::dsp::Matrix6kEngine& engine() const noexcept { return engine_; }
    [[nodiscard]] abd::matrix6k::dsp::Matrix6kPatch& patch() noexcept { return basePatch_; }
    [[nodiscard]] const abd::matrix6k::dsp::Matrix6kPatch& patch() const noexcept { return basePatch_; }

private:
    [[nodiscard]] float modOf(ControlInputId id) const noexcept;
    void syncModulatedPatch() noexcept;
    void updatePresetNameBuffer(std::string_view name) noexcept;

    abd::matrix6k::dsp::Matrix6kEngine engine_ {};
    abd::matrix6k::dsp::Matrix6kPatch basePatch_ {};
    abd::matrix6k::dsp::Matrix6kPatch modulatedPatch_ {};
    EngineTransportContext transport_ {};
    std::array<float, kControlSlotCount> controlInputs_ {};
    std::array<char, 64> presetName_ {};
    bool hasTriggered_ { false };
};

} // namespace abd::engines
