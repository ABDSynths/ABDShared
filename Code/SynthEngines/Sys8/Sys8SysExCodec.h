#pragma once
#include "Sys8SysExTable.h"
#include "Sys8Registry.gen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace abd::abdrsys8::plugin::sysex
{
inline constexpr std::uint8_t kRolandManufId = 0x41u;
inline constexpr std::uint8_t kSys8Model0 = 0x00u;
inline constexpr std::uint8_t kSys8Model1 = 0x00u;
inline constexpr std::uint8_t kSys8Model2 = 0x7Eu;
inline constexpr std::uint8_t kCmdRq1 = 0x11u;
inline constexpr std::uint8_t kCmdDt1 = 0x12u;
inline constexpr std::uint8_t kDefaultDevId = 0x10u;
inline constexpr std::uint32_t kPatchNameAddr = sys8Addr(0x03, 0x00, 0x01, 0x00);

[[nodiscard]] inline std::uint8_t rolandChecksum(const std::uint8_t* data, std::size_t len) noexcept
{
    std::uint32_t sum = 0u;
    for (std::size_t i = 0; i < len; ++i) sum += (data[i] & 0x7Fu);
    return static_cast<std::uint8_t>((128u - (sum & 0x7Fu)) & 0x7Fu);
}

[[nodiscard]] inline bool validateDt1Frame(
    const std::uint8_t* data, std::size_t size,
    std::uint32_t& outAddr, const std::uint8_t*& outPayload, std::size_t& outLen) noexcept
{
    if (!data || size < 14u) return false;
    if (data[0] != 0xF0u || data[size - 1u] != 0xF7u) return false;
    if (data[1] != kRolandManufId || data[2] > 0x7Fu) return false;
    if (data[3] != kSys8Model0 || data[4] != kSys8Model1 || data[5] != kSys8Model2 || data[6] != kCmdDt1) return false;
    const std::uint8_t chk = data[size - 2u];
    const std::uint8_t expected = rolandChecksum(data + 7u, size - 9u);
    if (chk != expected) return false;
    outAddr = sys8Addr(data[7], data[8], data[9], data[10]);
    outPayload = data + 11u;
    outLen = size - 13u;
    return outLen >= 1u;
}

[[nodiscard]] inline std::uint32_t decodeBusValue(const std::uint8_t* p, std::uint8_t width) noexcept
{
    if (width == 1u) return static_cast<std::uint32_t>(p[0] & 0x7Fu);
    if (width == 2u) return static_cast<std::uint32_t>(((p[0] & 0x0Fu) << 4) | (p[1] & 0x0Fu));
    std::uint32_t v = 0u;
    for (std::uint8_t i = 0; i < 8u; ++i) v = (v << 4) | static_cast<std::uint32_t>(p[i] & 0x0Fu);
    return v;
}

inline void encodeBusValue(std::uint32_t v, std::uint8_t width, std::uint8_t* dst) noexcept
{
    if (width == 1u) { dst[0] = static_cast<std::uint8_t>(v & 0x7Fu); return; }
    if (width == 2u)
    {
        dst[0] = static_cast<std::uint8_t>((v >> 4) & 0x0Fu);
        dst[1] = static_cast<std::uint8_t>(v & 0x0Fu);
        return;
    }
    for (std::uint8_t i = 0; i < 8u; ++i)
        dst[7u - i] = static_cast<std::uint8_t>((v >> (i * 4u)) & 0x0Fu);
}

[[nodiscard]] inline float busToHostValue(std::uint32_t bus, const Sys8SysExEntry& e, const ABDRSYS8::Registry::ParamSpec& s) noexcept
{
    float v = static_cast<float>(bus);
    switch (e.mode)
    {
    case 1u: v = static_cast<float>(static_cast<std::int32_t>(bus) - 128); break;
    case 2u: v = (static_cast<float>(static_cast<std::int32_t>(bus) - 128) * 1200.0f) / 128.0f; break;
    case 3u: v = static_cast<float>(bus) + 1.0f; break;
    case 4u: v = static_cast<float>(static_cast<std::int32_t>(bus) - 11); break;
    case 5u: v = static_cast<float>(static_cast<std::int32_t>(bus)); break;
    case 6u: v = 430.0f + static_cast<float>(bus) * 0.1f; break;
    case 7u: v = 40.0f + static_cast<float>(bus) * 0.1f; break;
    case 8u: v = (bus <= 6u) ? static_cast<float>(bus) : static_cast<float>(static_cast<std::int32_t>(bus) - 12); break;
    case 9u: v = s.minValue + (static_cast<float>(bus) / 14.0f) * (s.maxValue - s.minValue); break;
    default: break;
    }
    return std::clamp(v, s.minValue, s.maxValue);
}

[[nodiscard]] inline std::uint32_t hostToBusValue(float host, const Sys8SysExEntry& e, const ABDRSYS8::Registry::ParamSpec& s) noexcept
{
    const float c = std::clamp(host, s.minValue, s.maxValue);
    switch (e.mode)
    {
    case 1u: return static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::lround(c)) + 128, 0, 255));
    case 2u: return static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::lround((c * 128.0f) / 1200.0f)) + 128, 0, 255));
    case 3u: return static_cast<std::uint32_t>(std::max(0, static_cast<int>(std::lround(c)) - 1));
    case 4u: return static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::lround(c)) + 11, 0, 22));
    case 5u: return static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(c)));
    case 6u: return static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::lround((c - 430.0f) * 10.0f)), 0, 200));
    case 7u: return static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::lround((c - 40.0f) * 10.0f)), 0, 2600));
    case 8u: { const int iv = static_cast<int>(std::lround(c)); return static_cast<std::uint32_t>(iv >= 0 ? iv : (iv + 12)); }
    case 9u: {
        const float span = std::max(1e-3f, s.maxValue - s.minValue);
        return static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::lround(((c - s.minValue) / span) * 14.0f)), 0, 14));
    }
    default: return static_cast<std::uint32_t>(std::max(0, static_cast<int>(std::lround(c))));
    }
}

inline int applyDt1FrameToParams(
    const std::uint8_t* data, std::size_t size,
    std::array<float, ABDRSYS8::Registry::kParameterCount>& params,
    char* outName16 = nullptr) noexcept
{
    std::uint32_t baseAddr = 0u;
    const std::uint8_t* payload = nullptr;
    std::size_t len = 0u;
    if (!validateDt1Frame(data, size, baseAddr, payload, len)) return 0;

    int applied = 0;
    if (outName16 && baseAddr <= kPatchNameAddr && baseAddr + len >= kPatchNameAddr + 32u)
    {
        const std::size_t off = static_cast<std::size_t>(kPatchNameAddr - baseAddr);
        for (std::size_t c = 0; c < 16u; ++c)
        {
            const std::uint8_t ch = static_cast<std::uint8_t>(((payload[off + c * 2u] & 0x0Fu) << 4) | (payload[off + c * 2u + 1u] & 0x0Fu));
            outName16[c] = (ch >= 0x20u && ch < 0x7Fu) ? static_cast<char>(ch) : ' ';
        }
        outName16[16] = '\0';
    }
    for (const auto& e : kSys8SysExTable)
    {
        if (e.addr < baseAddr || e.addr + e.width > baseAddr + len) continue;
        const std::size_t off = static_cast<std::size_t>(e.addr - baseAddr);
        const std::uint32_t bus = decodeBusValue(payload + off, e.width);
        const auto& spec = ABDRSYS8::Registry::kParameters[e.paramIdx];
        params[e.paramIdx] = busToHostValue(bus, e, spec);
        ++applied;
    }
    return applied;
}

[[nodiscard]] inline std::size_t encodeSingleParamDt1(
    std::uint32_t paramIndex, float hostValue, std::uint8_t devId, std::uint8_t* outBuf, std::size_t cap) noexcept
{
    if (!outBuf) return 0u;
    for (const auto& e : kSys8SysExTable)
    {
        if (e.paramIdx != paramIndex) continue;
        const std::size_t total = 13u + e.width;
        if (cap < total) return 0u;
        outBuf[0] = 0xF0u; outBuf[1] = kRolandManufId; outBuf[2] = devId & 0x7Fu;
        outBuf[3] = kSys8Model0; outBuf[4] = kSys8Model1; outBuf[5] = kSys8Model2; outBuf[6] = kCmdDt1;
        outBuf[7] = static_cast<std::uint8_t>((e.addr >> 21) & 0x7Fu);
        outBuf[8] = static_cast<std::uint8_t>((e.addr >> 14) & 0x7Fu);
        outBuf[9] = static_cast<std::uint8_t>((e.addr >> 7) & 0x7Fu);
        outBuf[10] = static_cast<std::uint8_t>(e.addr & 0x7Fu);
        const auto& spec = ABDRSYS8::Registry::kParameters[e.paramIdx];
        encodeBusValue(hostToBusValue(hostValue, e, spec), e.width, outBuf + 11u);
        outBuf[11u + e.width] = rolandChecksum(outBuf + 7u, 4u + e.width);
        outBuf[12u + e.width] = 0xF7u;
        return total;
    }
    return 0u;
}

[[nodiscard]] inline std::size_t encodeRq1(
    std::uint8_t a0, std::uint8_t a1, std::uint8_t a2, std::uint8_t a3,
    std::uint8_t l0, std::uint8_t l1, std::uint8_t l2, std::uint8_t l3,
    std::uint8_t devId, std::uint8_t* outBuf, std::size_t cap) noexcept
{
    if (!outBuf || cap < 17u) return 0u;
    outBuf[0] = 0xF0u; outBuf[1] = kRolandManufId; outBuf[2] = devId & 0x7Fu;
    outBuf[3] = kSys8Model0; outBuf[4] = kSys8Model1; outBuf[5] = kSys8Model2; outBuf[6] = kCmdRq1;
    outBuf[7] = a0 & 0x7Fu; outBuf[8] = a1 & 0x7Fu; outBuf[9] = a2 & 0x7Fu; outBuf[10] = a3 & 0x7Fu;
    outBuf[11] = l0 & 0x7Fu; outBuf[12] = l1 & 0x7Fu; outBuf[13] = l2 & 0x7Fu; outBuf[14] = l3 & 0x7Fu;
    outBuf[15] = rolandChecksum(outBuf + 7u, 8u);
    outBuf[16] = 0xF7u;
    return 17u;
}
} // namespace abd::abdrsys8::plugin::sysex
