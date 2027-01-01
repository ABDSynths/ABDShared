#pragma once
/**
 * @file Matrix6kFactoryPresets.h
 * @brief 32 original clean-room factory presets for Oberheim Matrix-6000.
 */

#include <array>

#include "Matrix6kPatch.h"

namespace abd::matrix6k::dsp
{

inline constexpr int kMatrixFactoryPresetCount = 32;

struct Matrix6kFactoryPreset
{
    const char* name;
    int categoryId;
    Matrix6kPatch patch;
};

[[nodiscard]] const std::array<Matrix6kFactoryPreset, kMatrixFactoryPresetCount>& getMatrix6kFactoryPresets() noexcept;

} // namespace abd::matrix6k::dsp
