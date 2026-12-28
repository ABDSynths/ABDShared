#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include <SynthCore/EngineTypes.h>
#include "Core/ParameterConversion.gen.h"
#include "Core/ParameterRegistry.gen.h"
#include "Core/PatchByteCodec.h"

namespace ABD
{

/**
 * Almacén plano de parámetros en C++20 puro (0 JUCE, 0 heap dinámico).
 * Cubre los 232 parámetros del registro + los 101 parámetros internos del motor.
 * Permite alimentar SynthEngineCore desde hosts sin JUCE (Raspberry Pi, WASM, MCU/FM-1).
 */
class FlatParamStore
{
  public:
    static constexpr std::size_t kInternalParamCount = 101;
    static constexpr std::size_t kTotalSlots = Registry::kParameterCount + kInternalParamCount;
    static constexpr std::size_t kNoSlot = static_cast<std::size_t>(-1);

    FlatParamStore() noexcept
    {
        resetToDefaults();
    }

    void resetToDefaults() noexcept
    {
        values_.fill(0.0f);
        for (std::size_t i = 0; i < Registry::kParameterCount; ++i)
        {
            const auto &p = Registry::kParameters[i];
            const float norm = (p.defaultValue >= 0.0f) ? p.defaultValue : 0.0f;
            values_[i] = normalizedToRawValue(p.id, p.codecType, p.enumMax, norm);
        }

        // Defaults musicales seguros para parámetros clave no fijados en el registro
        setRaw("osc1_saw_enable", 1.0f);
        setRaw("osc1_range", 1.0f);
        setRaw("osc2_range", 1.0f);
        setRaw("vcf_cutoff", 1.0f);
        setRaw("vcf_env_polarity", 1.0f);
        setRaw("hpf_cutoff", 38.6f);
        setRaw("hpf_bass_boost_gain", 1.0f);
        setRaw("vca_level", 0.8f);
        setRaw("vca_env_depth", 1.0f);
        setRaw("env1_sustain", 1.0f);
        setRaw("env1_release", 0.1f);
        setRaw("env2_sustain", 1.0f);
        setRaw("global_volume", 0.8f);
        setRaw("master_softclip_headroom", 0.85f);
        setRaw("arp_rate", 120.0f);
        setRaw("arp_gate_time", 128.0f);
        setRaw("fx1_mix", 1.0f);
        setRaw("fx2_mix", 1.0f);
        setRaw("fx3_mix", 1.0f);
        setRaw("fx4_mix", 1.0f);
        setRaw("fx1_gain", 1.0f);
        setRaw("fx2_gain", 1.0f);
        setRaw("fx3_gain", 1.0f);
        setRaw("fx4_gain", 1.0f);
        setRaw("lfo1_depth", 1.0f);
        setRaw("lfo2_depth", 1.0f);
    }

    static std::size_t resolveSlot(std::string_view sv) noexcept
    {
        if (const auto *entry = Registry::findParameterById(sv))
            return static_cast<std::size_t>(entry->index);
        for (std::size_t i = 0; i < kInternalParamCount; ++i)
            if (sv == kInternalParamIds[i])
                return Registry::kParameterCount + i;
        return kNoSlot;
    }

    bool setRaw(const char *id, float val) noexcept
    {
        if (id == nullptr)
            return false;
        const std::size_t slot = resolveSlot(id);
        if (slot == kNoSlot)
            return false;
        values_[slot] = val;
        return true;
    }

    bool setNormalized(const char *id, float norm01) noexcept
    {
        if (id == nullptr)
            return false;
        const std::size_t slot = resolveSlot(id);
        if (slot == kNoSlot)
            return false;
        const float n = std::clamp(norm01, 0.0f, 1.0f);
        if (slot < Registry::kParameterCount)
        {
            const auto &p = Registry::kParameters[slot];
            values_[slot] = normalizedToRawValue(p.id, p.codecType, p.enumMax, n);
        }
        else
        {
            values_[slot] = n;
        }
        return true;
    }

    [[nodiscard]] float getRaw(const char *id, float fallback = 0.0f) const noexcept
    {
        if (id == nullptr)
            return fallback;
        const std::size_t slot = resolveSlot(id);
        return (slot != kNoSlot) ? values_[slot] : fallback;
    }

    [[nodiscard]] float getSlot(std::size_t slot) const noexcept
    {
        return (slot < kTotalSlots) ? values_[slot] : 0.0f;
    }

    void setSlot(std::size_t slot, float val) noexcept
    {
        if (slot < kTotalSlots)
            values_[slot] = val;
    }

    static float normalizedToRaw(const char *id, std::uint8_t codecType, std::uint8_t enumMax, float norm) noexcept
    {
        return normalizedToRawValue(id, codecType, enumMax, norm);
    }

    int applyPatchBytes(const std::uint8_t *patch242) noexcept
    {
        if (patch242 == nullptr)
            return 0;
        int written = 0;
        for (const auto &p : Registry::kParameters)
        {
            if (p.byteOffset >= Registry::kByteMapSize)
                continue;
            const float norm = PatchByteCodec::rawPatchByteToNormalized(patch242, p.byteOffset);
            values_[static_cast<std::size_t>(p.index)] = normalizedToRawValue(p.id, p.codecType, p.enumMax, norm);
            ++written;
        }
        return written;
    }

    [[nodiscard]] abd::synth::ParamReadContext makeReadContext() const noexcept
    {
        abd::synth::ParamReadContext ctx {};
        ctx.userData = const_cast<FlatParamStore *>(this);
        ctx.getFloat = [](void *ud, const char *id, float fallback) noexcept -> float
        { return static_cast<const FlatParamStore *>(ud)->getRaw(id, fallback); };
        ctx.getBool = [](void *ud, const char *id) noexcept -> bool
        { return static_cast<const FlatParamStore *>(ud)->getRaw(id, 0.0f) > 0.5f; };
        ctx.getInt = [](void *ud, const char *id) noexcept -> int
        { return static_cast<int>(std::round(static_cast<const FlatParamStore *>(ud)->getRaw(id, 0.0f))); };
        ctx.domainOf = [](void *, const char *id, float normalized) noexcept -> float
        {
            if (id != nullptr)
                if (const auto *e = Registry::Conversion::findConversionById(id))
                    return Registry::Conversion::normalizedToDomain(*e, normalized);
            return normalized;
        };
        return ctx;
    }

  private:
    static float normalizedToRawValue(const char *id, std::uint8_t codecType, std::uint8_t enumMax, float norm) noexcept
    {
        const std::string_view sv(id ? id : "");
        if (codecType == 2 && enumMax > 0)
            return std::round(std::clamp(norm, 0.0f, 1.0f) * static_cast<float>(enumMax));
        if (sv == "hpf_cutoff")
        {
            // Mismo skew que ParametersSpec.cpp (38.6..2383.1 Hz, skew=0.30797f)
            const float skewed = std::pow(std::clamp(norm, 0.0f, 1.0f), 1.0f / 0.30797f);
            return 38.6f + skewed * (2383.1f - 38.6f);
        }
        if (sv == "arp_rate")
            return 20.0f + std::clamp(norm, 0.0f, 1.0f) * (275.0f - 20.0f);
        if (sv == "arp_gate_time" || sv == "seq_slew_rate")
            return std::clamp(norm, 0.0f, 1.0f) * 255.0f;
        if (sv == "arp_swing" || sv == "seq_swing")
            return std::clamp(norm, 0.0f, 1.0f) * 25.0f;
        if (sv == "fx1_gain" || sv == "fx2_gain" || sv == "fx3_gain" || sv == "fx4_gain")
            return std::clamp(norm, 0.0f, 1.0f) * 1.5f;
        return std::clamp(norm, 0.0f, 1.0f);
    }

    static constexpr const char *kInternalParamIds[kInternalParamCount] = {
        "global_tune", "global_volume", "hpf_bass_boost_gain", "master_softclip_bypass",
        "master_softclip_headroom", "sub_level", "transpose", "vca_mode",
        "vcf_oversample", "vcf_voicing_mode", "fx1_mix", "fx2_mix",
        "fx3_mix", "fx4_mix", "arp_velocity_gate", "lfo1_ext_mode",
        "lfo1_tempo_sync", "lfo1_sync_div", "lfo1_keysync_mode", "lfo1_pulse25",
        "lfo1_polarity", "lfo1_depth", "lfo2_ext_mode", "lfo2_tempo_sync",
        "lfo2_sync_div", "lfo2_keysync_mode", "lfo2_pulse25", "lfo2_polarity",
        "lfo2_depth", "mod_matrix_slot9_dest", "mod_matrix_slot9_src", "mod_matrix_slot9_depth",
        "mod_matrix_slot10_dest", "mod_matrix_slot10_src", "mod_matrix_slot10_depth", "mod_matrix_slot11_dest",
        "mod_matrix_slot11_src", "mod_matrix_slot11_depth", "mod_matrix_slot12_dest", "mod_matrix_slot12_src",
        "mod_matrix_slot12_depth", "mod_matrix_slot13_dest", "mod_matrix_slot13_src", "mod_matrix_slot13_depth",
        "mod_matrix_slot14_dest", "mod_matrix_slot14_src", "mod_matrix_slot14_depth", "mod_matrix_slot15_dest",
        "mod_matrix_slot15_src", "mod_matrix_slot15_depth", "mod_matrix_slot16_dest", "mod_matrix_slot16_src",
        "mod_matrix_slot16_depth", "mod_matrix_slot17_dest", "mod_matrix_slot17_src", "mod_matrix_slot17_depth",
        "mod_matrix_slot18_dest", "mod_matrix_slot18_src", "mod_matrix_slot18_depth", "mod_matrix_slot19_dest",
        "mod_matrix_slot19_src", "mod_matrix_slot19_depth", "mod_matrix_slot20_dest", "mod_matrix_slot20_src",
        "mod_matrix_slot20_depth", "mod_matrix_slot21_dest", "mod_matrix_slot21_src", "mod_matrix_slot21_depth",
        "mod_matrix_slot22_dest", "mod_matrix_slot22_src", "mod_matrix_slot22_depth", "mod_matrix_slot23_dest",
        "mod_matrix_slot23_src", "mod_matrix_slot23_depth", "mod_matrix_slot24_dest", "mod_matrix_slot24_src",
        "mod_matrix_slot24_depth", "mod_matrix_slot25_dest", "mod_matrix_slot25_src", "mod_matrix_slot25_depth",
        "mod_matrix_slot26_dest", "mod_matrix_slot26_src", "mod_matrix_slot26_depth", "mod_matrix_slot27_dest",
        "mod_matrix_slot27_src", "mod_matrix_slot27_depth", "mod_matrix_slot28_dest", "mod_matrix_slot28_src",
        "mod_matrix_slot28_depth", "mod_matrix_slot29_dest", "mod_matrix_slot29_src", "mod_matrix_slot29_depth",
        "mod_matrix_slot30_dest", "mod_matrix_slot30_src", "mod_matrix_slot30_depth", "mod_matrix_slot31_dest",
        "mod_matrix_slot31_src", "mod_matrix_slot31_depth", "mod_matrix_slot32_dest", "mod_matrix_slot32_src",
        "mod_matrix_slot32_depth"
    };

    std::array<float, kTotalSlots> values_ {};
};

}  // namespace ABD
