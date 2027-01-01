#include "Matrix6kSysExCodec.h"

#include <algorithm>
#include <cstring>

namespace abd::matrix6k::dsp
{

namespace
{
std::uint8_t u6(int v) noexcept { return static_cast<std::uint8_t>(std::clamp(v, 0, 63)); }
std::uint8_t u7(int v) noexcept { return static_cast<std::uint8_t>(std::clamp(v, 0, 127)); }
std::uint8_t s7(int v) noexcept { return static_cast<std::uint8_t>(static_cast<std::int8_t>(std::clamp(v, -63, 63))); }
int d7(std::uint8_t b) noexcept
{
    const int signedVal = (b & 0x40u) ? (static_cast<int>(b & 0x7Fu) - 128) : static_cast<int>(b & 0x3Fu);
    return std::clamp(signedVal, -63, 63);
}
} // namespace

void patchToRawBytes134(const Matrix6kPatch& p, std::array<std::uint8_t, kMatrixPatchBytes>& out) noexcept
{
    out.fill(0u);
    for (std::size_t i = 0; i < 8u; ++i)
        out[i] = static_cast<std::uint8_t>(p.name[i] ? (p.name[i] & 0x3Fu) : 0x20u);

    out[8] = static_cast<std::uint8_t>(p.keyboardMode & 3);
    out[9] = u6(p.dco1Freq);
    out[10] = u6(p.dco1Shape);
    out[11] = u6(p.dco1Pw);
    out[12] = static_cast<std::uint8_t>(p.dco1Levers & 3);
    out[13] = static_cast<std::uint8_t>(p.dco1Waves & 3);
    out[14] = u6(p.dco2Freq);
    out[15] = u6(p.dco2Shape);
    out[16] = u6(p.dco2Pw);
    out[17] = static_cast<std::uint8_t>(p.dco2Levers & 3);
    out[18] = static_cast<std::uint8_t>(p.dco2Waves & 7);
    out[19] = static_cast<std::uint8_t>(static_cast<std::int8_t>(std::clamp(p.dco2Detune, -31, 31)));
    out[20] = u6(p.dcoMix);
    out[21] = p.dco1Porta ? 1u : 0u;
    out[22] = p.dco1Click ? 1u : 0u;
    out[23] = static_cast<std::uint8_t>(p.dco2Keyb & 3);
    out[24] = p.dco2Click ? 1u : 0u;
    out[25] = static_cast<std::uint8_t>(p.syncMode & 3);
    out[26] = u7(p.vcfFreq);
    out[27] = u6(p.vcfRes);
    out[28] = static_cast<std::uint8_t>(p.vcfLevers & 3);
    out[29] = static_cast<std::uint8_t>(p.vcfKeyb & 3);
    out[30] = u6(p.vcfFm);
    out[31] = u6(p.vca1Level);
    out[32] = u6(p.portaRate);
    out[33] = static_cast<std::uint8_t>(p.lagMode & 3);
    out[34] = p.legato ? 1u : 0u;

    for (int i = 0; i < 2; ++i)
    {
        const std::size_t b = 35u + static_cast<std::size_t>(i) * 7u;
        const auto& l = p.lfo[static_cast<std::size_t>(i)];
        out[b + 0] = u6(l.speed);
        out[b + 1] = static_cast<std::uint8_t>(l.trigger & 3);
        out[b + 2] = l.lag ? 1u : 0u;
        out[b + 3] = static_cast<std::uint8_t>(std::clamp(l.wave, 0, 6));
        out[b + 4] = static_cast<std::uint8_t>(std::clamp(l.retrigger, 0, 31));
        out[b + 5] = static_cast<std::uint8_t>(std::clamp(l.sampleSource, 0, 20));
        out[b + 6] = u6(l.amplitude);
    }

    for (int i = 0; i < 3; ++i)
    {
        const std::size_t b = 49u + static_cast<std::size_t>(i) * 9u;
        const auto& e = p.env[static_cast<std::size_t>(i)];
        out[b + 0] = static_cast<std::uint8_t>(e.trigger & 7);
        out[b + 1] = u6(e.delay);
        out[b + 2] = u6(e.attack);
        out[b + 3] = u6(e.decay);
        out[b + 4] = u6(e.sustain);
        out[b + 5] = u6(e.release);
        out[b + 6] = u6(e.amplitude);
        out[b + 7] = static_cast<std::uint8_t>(e.lfoTrigger & 3);
        out[b + 8] = static_cast<std::uint8_t>(e.mode & 3);
    }

    out[76] = static_cast<std::uint8_t>(std::clamp(p.trackSource, 0, 20));
    for (int i = 0; i < 5; ++i)
        out[77u + static_cast<std::size_t>(i)] = u6(p.trackPoints[static_cast<std::size_t>(i)]);

    out[82] = u6(p.ramp[0].rate);
    out[83] = static_cast<std::uint8_t>(p.ramp[0].mode & 3);
    out[84] = u6(p.ramp[1].rate);
    out[85] = static_cast<std::uint8_t>(p.ramp[1].mode & 3);

    for (int i = 0; i < kFixedModCount; ++i)
        out[86u + static_cast<std::size_t>(i)] = s7(p.fixedMods[static_cast<std::size_t>(i)]);

    for (int i = 0; i < kMatrixSlots; ++i)
    {
        const std::size_t b = 104u + static_cast<std::size_t>(i) * 3u;
        out[b + 0] = static_cast<std::uint8_t>(std::clamp(p.matrix[static_cast<std::size_t>(i)].source, 0, 20));
        out[b + 1] = s7(p.matrix[static_cast<std::size_t>(i)].amount);
        out[b + 2] = static_cast<std::uint8_t>(std::clamp(p.matrix[static_cast<std::size_t>(i)].destination, 0, 32));
    }
}

void rawBytes134ToPatch(const std::array<std::uint8_t, kMatrixPatchBytes>& in, Matrix6kPatch& p) noexcept
{
    for (std::size_t i = 0; i < 8u; ++i)
    {
        const std::uint8_t c = in[i] & 0x7Fu;
        if (c >= 32u && c < 127u) p.name[i] = static_cast<char>(c);
        else if (c >= 1u && c <= 31u) p.name[i] = static_cast<char>(c + 64u);
        else p.name[i] = ' ';
    }
    p.name[8] = '\0';

    p.keyboardMode = in[8] & 3;
    p.dco1Freq = in[9] & 63;
    p.dco1Shape = in[10] & 63;
    p.dco1Pw = in[11] & 63;
    p.dco1Levers = in[12] & 3;
    p.dco1Waves = in[13] & 3;
    p.dco2Freq = in[14] & 63;
    p.dco2Shape = in[15] & 63;
    p.dco2Pw = in[16] & 63;
    p.dco2Levers = in[17] & 3;
    p.dco2Waves = in[18] & 7;
    {
        const int raw = static_cast<int>(in[19] & 0x3Fu);
        p.dco2Detune = std::clamp((raw & 0x20) ? (raw - 64) : raw, -31, 31);
    }
    p.dcoMix = in[20] & 63;
    p.dco1Porta = (in[21] & 1) != 0;
    p.dco1Click = (in[22] & 1) != 0;
    p.dco2Keyb = in[23] & 3;
    p.dco2Click = (in[24] & 1) != 0;
    p.syncMode = in[25] & 3;
    p.vcfFreq = in[26] & 127;
    p.vcfRes = in[27] & 63;
    p.vcfLevers = in[28] & 3;
    p.vcfKeyb = in[29] & 3;
    p.vcfFm = in[30] & 63;
    p.vca1Level = in[31] & 63;
    p.portaRate = in[32] & 63;
    p.lagMode = in[33] & 3;
    p.legato = (in[34] & 1) != 0;

    for (int i = 0; i < 2; ++i)
    {
        const std::size_t b = 35u + static_cast<std::size_t>(i) * 7u;
        auto& l = p.lfo[static_cast<std::size_t>(i)];
        l.speed = in[b + 0] & 63;
        l.trigger = in[b + 1] & 3;
        l.lag = (in[b + 2] & 1) != 0;
        l.wave = std::clamp(static_cast<int>(in[b + 3] & 7), 0, 6);
        l.retrigger = in[b + 4] & 31;
        l.sampleSource = std::clamp(static_cast<int>(in[b + 5] & 31), 0, 20);
        l.amplitude = in[b + 6] & 63;
    }

    for (int i = 0; i < 3; ++i)
    {
        const std::size_t b = 49u + static_cast<std::size_t>(i) * 9u;
        auto& e = p.env[static_cast<std::size_t>(i)];
        e.trigger = in[b + 0] & 7;
        e.delay = in[b + 1] & 63;
        e.attack = in[b + 2] & 63;
        e.decay = in[b + 3] & 63;
        e.sustain = in[b + 4] & 63;
        e.release = in[b + 5] & 63;
        e.amplitude = in[b + 6] & 63;
        e.lfoTrigger = in[b + 7] & 3;
        e.mode = in[b + 8] & 3;
    }

    p.trackSource = std::clamp(static_cast<int>(in[76] & 31), 0, 20);
    for (int i = 0; i < 5; ++i)
        p.trackPoints[static_cast<std::size_t>(i)] = in[77u + static_cast<std::size_t>(i)] & 63;

    p.ramp[0].rate = in[82] & 63;
    p.ramp[0].mode = in[83] & 3;
    p.ramp[1].rate = in[84] & 63;
    p.ramp[1].mode = in[85] & 3;

    for (int i = 0; i < kFixedModCount; ++i)
        p.fixedMods[static_cast<std::size_t>(i)] = d7(in[86u + static_cast<std::size_t>(i)]);

    for (int i = 0; i < kMatrixSlots; ++i)
    {
        const std::size_t b = 104u + static_cast<std::size_t>(i) * 3u;
        p.matrix[static_cast<std::size_t>(i)].source = std::clamp(static_cast<int>(in[b + 0] & 31), 0, 20);
        p.matrix[static_cast<std::size_t>(i)].amount = d7(in[b + 1]);
        p.matrix[static_cast<std::size_t>(i)].destination = std::clamp(static_cast<int>(in[b + 2] & 63), 0, 32);
    }
}

std::size_t encodeSinglePatchSysEx(const Matrix6kPatch& patch, std::uint8_t patchNumber,
                                   std::uint8_t opcode, std::uint8_t* out275) noexcept
{
    if (!out275) return 0u;
    std::array<std::uint8_t, kMatrixPatchBytes> raw {};
    patchToRawBytes134(patch, raw);
    out275[0] = 0xF0u;
    out275[1] = 0x10u;
    out275[2] = 0x06u;
    out275[3] = (opcode == 0x0Du) ? 0x0Du : 0x01u;
    out275[4] = patchNumber & 0x7Fu;
    std::uint32_t sum = 0u;
    for (std::size_t i = 0; i < kMatrixPatchBytes; ++i)
    {
        out275[5u + 2u * i] = raw[i] & 0x0Fu;
        out275[6u + 2u * i] = (raw[i] >> 4) & 0x0Fu;
        sum += raw[i];
    }
    out275[273] = static_cast<std::uint8_t>(sum & 0x7Fu);
    out275[274] = 0xF7u;
    return kMatrixSingleSysExLen;
}

bool decodeSinglePatchSysEx(const std::uint8_t* data, std::size_t length,
                            Matrix6kPatch& outPatch, int* outSlot) noexcept
{
    if (!data || length != kMatrixSingleSysExLen) return false;
    if (data[0] != 0xF0u || data[1] != 0x10u || data[2] != 0x06u) return false;
    if (data[3] != 0x01u && data[3] != 0x0Du) return false;
    if (data[274] != 0xF7u) return false;

    std::array<std::uint8_t, kMatrixPatchBytes> raw {};
    std::uint32_t sum = 0u;
    for (std::size_t i = 0; i < kMatrixPatchBytes; ++i)
    {
        const std::uint8_t lo = data[5u + 2u * i] & 0x0Fu;
        const std::uint8_t hi = data[6u + 2u * i] & 0x0Fu;
        raw[i] = static_cast<std::uint8_t>(lo | (hi << 4));
        sum += raw[i];
    }
    if (static_cast<std::uint8_t>(sum & 0x7Fu) != (data[273] & 0x7Fu)) return false;

    rawBytes134ToPatch(raw, outPatch);
    if (outSlot) *outSlot = static_cast<int>(data[4] & 0x7Fu);
    return true;
}

bool applyRemoteParamEdit(Matrix6kPatch& patch, std::uint8_t paramNumber, std::uint8_t value) noexcept
{
    static constexpr std::array<std::uint8_t, 100> kByteMap {
        9, 86, 25, 11, 87, 10, 13, 12, 21, 22, 14, 88, 19, 16, 89, 15, 18, 17, 23, 24,
        20, 26, 90, 91, 27, 28, 29, 31, 92, 93, 30, 100, 101, 76, 77, 78, 79, 80, 81, 0,
        82, 83, 84, 85, 32, 99, 33, 34, 8, 0, 50, 51, 52, 53, 54, 55, 94, 49, 57, 56,
        59, 60, 61, 62, 63, 64, 95, 58, 66, 65, 68, 69, 70, 71, 72, 73, 96, 67, 75, 74,
        35, 102, 38, 39, 41, 97, 36, 37, 40, 0, 42, 103, 45, 46, 48, 98, 43, 44, 47, 0
    };
    if (paramNumber >= kByteMap.size()) return false;
    const std::uint8_t byteIdx = kByteMap[paramNumber];
    if (byteIdx == 0u) return false;

    std::array<std::uint8_t, kMatrixPatchBytes> raw {};
    patchToRawBytes134(patch, raw);
    raw[byteIdx] = (paramNumber != 21u && (value & 0x40u)) ? static_cast<std::uint8_t>(value | 0x80u) : (value & 0x7Fu);
    rawBytes134ToPatch(raw, patch);
    return true;
}

bool applyMatrixBusEdit(Matrix6kPatch& patch, std::uint8_t bus, std::uint8_t src,
                        std::uint8_t amount7Bit, std::uint8_t dst) noexcept
{
    if (bus >= kMatrixSlots) return false;
    auto& slot = patch.matrix[bus];
    slot.source = std::clamp(static_cast<int>(src & 0x1Fu), 0, 20);
    slot.amount = d7(amount7Bit);
    slot.destination = std::clamp(static_cast<int>(dst & 0x3Fu), 0, 32);
    return true;
}

} // namespace abd::matrix6k::dsp
