#pragma once

namespace ABD
{

// Ruta y escala bipolar unificada del repo:
//   amount_bipolar in [-1, 1]  <- motor y lazo
//   amount_hw      in [-128, 127] <- sysEx / UI / presets
// Escala estandar: hwByteToBipolar = (hwByte - 128) / 128; bipolarToHwByte = clamp(c * 128 + 128, 0, 255).
inline constexpr float HW_BIPOLAR_SCALE = 1.0f / 128.0f;
inline constexpr float HW_BYTE_ZERO = 128.0f;  // byte neutro == 0.0 bipolar

[[nodiscard]] inline float hwByteToBipolar(float hwByte) noexcept
{
    return (hwByte - HW_BYTE_ZERO) * HW_BIPOLAR_SCALE;
}

[[nodiscard]] inline float bipolarToHwByte(float bipolar) noexcept
{
    const float c = (bipolar < -1.0f) ? -1.0f : (bipolar > 1.0f ? 1.0f : bipolar);
    const float raw = c * 128.0f + HW_BYTE_ZERO;
    return (raw > 255.0f) ? 255.0f : ((raw < 0.0f) ? 0.0f : raw);
}

struct ModRoute
{
    ModSource source = ModSource::kNone;
    ModDestination destination = ModDestination::kNone;
    float amount = 0.0f;  // Bipolar: [-1.0f, 1.0f], en unidades del destino
};

}  // namespace ABD
