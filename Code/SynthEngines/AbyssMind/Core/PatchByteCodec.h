#pragma once

#include <algorithm>
#include <cstdint>

#include "ParameterRegistry.gen.h"
#include "PatchByteCodec_FxMax.h"

namespace ABD
{
namespace PatchByteCodec
{

/**
 * Convierte un byte físico del preset DM12 (0-255) al valor normalizado 0-1
 * que espera el parámetro APVTS. Réplica exacta de registry.gen.js:29-35
 * (rawToNormalized): bipolar → Fórmula C por tramos (raw < 128 ? (raw/128)*0.5 : 0.5+((raw-128)/127)*0.5);
 * enum → raw/enumMax; value → raw/255. Los offsets sin entrada en el registro caen a raw/255.
 */
inline float rawToNormalized(std::uint16_t byteOffset, std::uint8_t raw) noexcept
{
    const auto *p = Registry::findParameterByOffset(byteOffset);
    if (p == nullptr)
        return static_cast<float>(raw) / 255.0f;

    switch (p->codecType)
    {
    case 1:  // bipolar (Fórmula C por tramos / piecewise)
        if (raw < 128)
            return (static_cast<float>(raw) / 128.0f) * 0.5f;
        return 0.5f + ((static_cast<float>(raw) - 128.0f) / 127.0f) * 0.5f;
    case 2:  // enum
        if (p->enumMax > 0)
            return std::min(1.0f, static_cast<float>(raw) / static_cast<float>(p->enumMax));
        return static_cast<float>(raw) / 255.0f;
    default:  // value
        return static_cast<float>(raw) / 255.0f;
    }
}

/**
 * Convierte un byte de un dump completo de 242 bytes del DeepMind 12 a `0..1`
 * teniendo en cuenta el tipo de efecto activo de cada slot (`bytes 166, 179,
 * 192, 205`) para los parámetros de inserción (`bytes 167..217`) y las ganancias
 * de salida de slot (`bytes 218..221`, donde `100` equivale a ganancia unidad).
 */
inline float rawPatchByteToNormalized(const std::uint8_t *patch242, std::uint16_t byteOffset) noexcept
{
    if (patch242 == nullptr)
        return 0.0f;

    const std::uint8_t raw = patch242[byteOffset];

    // Porta Mode (byte 35): hardware range 0..13 (14 modes in ParametersSpec_Voice.cpp)
    if (byteOffset == 35)
        return std::clamp(static_cast<float>(raw) / 13.0f, 0.0f, 1.0f);

    // FX1..FX4 slot output gains (bytes 218..221): hardware 0..150 normalizado a 0..1
    // (al pasar por convertFrom0to1 sobre el rango [0.0, 1.5] produce raw/100.0: 100 = 1.0 unidad, 50 = 0.50 = -6 dB,
    // 150 = 1.5)
    if (byteOffset >= 218 && byteOffset <= 221)
        return std::clamp(static_cast<float>(raw) / 150.0f, 0.0f, 1.0f);

    // FX1 params (bytes 167..178, type at 166)
    if (byteOffset >= 167 && byteOffset <= 178)
    {
        const float maxVal = fxParamHardwareMax(patch242[166], static_cast<int>(byteOffset - 167));
        return std::clamp(static_cast<float>(raw) / maxVal, 0.0f, 1.0f);
    }
    // FX2 params (bytes 180..191, type at 179)
    if (byteOffset >= 180 && byteOffset <= 191)
    {
        const float maxVal = fxParamHardwareMax(patch242[179], static_cast<int>(byteOffset - 180));
        return std::clamp(static_cast<float>(raw) / maxVal, 0.0f, 1.0f);
    }
    // FX3 params (bytes 193..204, type at 192)
    if (byteOffset >= 193 && byteOffset <= 204)
    {
        const float maxVal = fxParamHardwareMax(patch242[192], static_cast<int>(byteOffset - 193));
        return std::clamp(static_cast<float>(raw) / maxVal, 0.0f, 1.0f);
    }
    // FX4 params (bytes 206..217, type at 205)
    if (byteOffset >= 206 && byteOffset <= 217)
    {
        const float maxVal = fxParamHardwareMax(patch242[205], static_cast<int>(byteOffset - 206));
        return std::clamp(static_cast<float>(raw) / maxVal, 0.0f, 1.0f);
    }

    return rawToNormalized(byteOffset, raw);
}

}  // namespace PatchByteCodec
}  // namespace ABD
