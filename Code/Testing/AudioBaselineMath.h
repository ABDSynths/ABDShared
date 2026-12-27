#pragma once
// AudioBaselineMath.h — Pure C++20 SHA-256, PCM16 WAV writer, and 32-band Goertzel spectral metrics.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace abd::testing
{

inline constexpr std::size_t kBaselineBands = 32;

[[nodiscard]] inline std::string sha256Hex(const std::uint8_t* data, std::size_t len)
{
    static constexpr std::array<std::uint32_t, 64> kK {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };
    std::array<std::uint32_t, 8> h {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };
    auto rotr = [](std::uint32_t x, std::uint32_t n) noexcept { return (x >> n) | (x << (32u - n)); };

    const std::size_t rem = len % 64u;
    const std::size_t padLen = len + 1u + ((rem <= 55u) ? (55u - rem) : (119u - rem)) + 8u;
    std::vector<std::uint8_t> msg(padLen, 0u);
    if (len > 0 && data != nullptr)
        std::copy_n(data, len, msg.begin());
    msg[len] = 0x80u;
    const std::uint64_t bitLen = static_cast<std::uint64_t>(len) * 8ull;
    for (int i = 0; i < 8; ++i)
        msg[padLen - 1u - static_cast<std::size_t>(i)] = static_cast<std::uint8_t>((bitLen >> (i * 8)) & 0xFFu);

    std::array<std::uint32_t, 64> w {};
    for (std::size_t off = 0; off < padLen; off += 64u)
    {
        for (std::size_t i = 0; i < 16u; ++i)
        {
            const std::size_t j = off + i * 4u;
            w[i] = (static_cast<std::uint32_t>(msg[j]) << 24)
                 | (static_cast<std::uint32_t>(msg[j + 1u]) << 16)
                 | (static_cast<std::uint32_t>(msg[j + 2u]) << 8)
                 | static_cast<std::uint32_t>(msg[j + 3u]);
        }
        for (std::size_t i = 16u; i < 64u; ++i)
        {
            const std::uint32_t s0 = rotr(w[i - 15u], 7u) ^ rotr(w[i - 15u], 18u) ^ (w[i - 15u] >> 3);
            const std::uint32_t s1 = rotr(w[i - 2u], 17u) ^ rotr(w[i - 2u], 19u) ^ (w[i - 2u] >> 10);
            w[i] = w[i - 16u] + s0 + w[i - 7u] + s1;
        }
        auto a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (std::size_t i = 0; i < 64u; ++i)
        {
            const std::uint32_t S1 = rotr(e, 6u) ^ rotr(e, 11u) ^ rotr(e, 25u);
            const std::uint32_t ch = (e & f) ^ ((~e) & g);
            const std::uint32_t t1 = hh + S1 + ch + kK[i] + w[i];
            const std::uint32_t S0 = rotr(a, 2u) ^ rotr(a, 13u) ^ rotr(a, 22u);
            const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    static constexpr char kHex[] = "0123456789abcdef";
    std::string out(64u, '0');
    for (std::size_t i = 0; i < 8u; ++i)
        for (int n = 0; n < 8; ++n)
            out[i * 8u + static_cast<std::size_t>(n)] = kHex[(h[i] >> (28 - n * 4)) & 0xFu];
    return out;
}

inline bool encodeAndWriteStereoWav(
    const std::filesystem::path& wavPath,
    const std::vector<float>& left,
    const std::vector<float>& right,
    int sampleRate,
    std::string& outPcmSha256)
{
    const std::size_t n = (std::min)(left.size(), right.size());
    std::vector<std::uint8_t> pcm(n * 4u, 0u);
    auto toI16 = [](float x) noexcept -> std::int16_t {
        if (!std::isfinite(x)) return 0;
        const float c = std::clamp(x, -1.0f, 1.0f);
        return static_cast<std::int16_t>(std::lrint(c * 32767.0f));
    };
    for (std::size_t i = 0; i < n; ++i)
    {
        const std::uint16_t l = static_cast<std::uint16_t>(toI16(left[i]));
        const std::uint16_t r = static_cast<std::uint16_t>(toI16(right[i]));
        pcm[i * 4u + 0u] = static_cast<std::uint8_t>(l & 0xFFu);
        pcm[i * 4u + 1u] = static_cast<std::uint8_t>((l >> 8) & 0xFFu);
        pcm[i * 4u + 2u] = static_cast<std::uint8_t>(r & 0xFFu);
        pcm[i * 4u + 3u] = static_cast<std::uint8_t>((r >> 8) & 0xFFu);
    }
    outPcmSha256 = sha256Hex(pcm.data(), pcm.size());

    if (wavPath.empty())
        return true;

    std::error_code ec;
    if (wavPath.has_parent_path())
        std::filesystem::create_directories(wavPath.parent_path(), ec);
    std::ofstream ofs(wavPath, std::ios::binary | std::ios::trunc);
    if (!ofs)
        return false;

    const std::uint32_t dataBytes = static_cast<std::uint32_t>(pcm.size());
    const std::uint32_t riffSize = 36u + dataBytes;
    const std::uint32_t sr = static_cast<std::uint32_t>(sampleRate);
    const std::uint32_t byteRate = sr * 4u;
    auto putU16 = [&](std::uint16_t v) { const std::uint8_t b[2] { static_cast<std::uint8_t>(v & 0xFFu), static_cast<std::uint8_t>(v >> 8) }; ofs.write(reinterpret_cast<const char*>(b), 2); };
    auto putU32 = [&](std::uint32_t v) { const std::uint8_t b[4] { static_cast<std::uint8_t>(v & 0xFFu), static_cast<std::uint8_t>((v >> 8) & 0xFFu), static_cast<std::uint8_t>((v >> 16) & 0xFFu), static_cast<std::uint8_t>(v >> 24) }; ofs.write(reinterpret_cast<const char*>(b), 4); };
    ofs.write("RIFF", 4); putU32(riffSize); ofs.write("WAVEfmt ", 8);
    putU32(16u); putU16(1u); putU16(2u); putU32(sr); putU32(byteRate); putU16(4u); putU16(16u);
    ofs.write("data", 4); putU32(dataBytes);
    if (!pcm.empty())
        ofs.write(reinterpret_cast<const char*>(pcm.data()), static_cast<std::streamsize>(pcm.size()));
    return static_cast<bool>(ofs);
}

inline void computeSpectrum32(
    const std::vector<float>& left,
    const std::vector<float>& right,
    double sampleRate,
    std::array<double, kBaselineBands>& outBands,
    double& outCentroidHz) noexcept
{
    outBands.fill(0.0);
    outCentroidHz = 0.0;
    const std::size_t n = (std::min)(left.size(), right.size());
    constexpr std::size_t kWin = 512u;
    constexpr std::size_t kHop = 256u;
    if (n < kWin)
        return;

    static constexpr double kTwoPi = 6.28318530717958647692;
    std::array<double, kWin> hann {};
    for (std::size_t i = 0; i < kWin; ++i)
        hann[i] = 0.5 * (1.0 - std::cos(kTwoPi * static_cast<double>(i) / static_cast<double>(kWin - 1u)));

    std::array<double, kBaselineBands> freqs {}, coeffs {}, bandSq {};
    for (std::size_t b = 0; b < kBaselineBands; ++b)
    {
        freqs[b] = 20.0 * std::pow(1000.0, static_cast<double>(b) / static_cast<double>(kBaselineBands - 1u));
        coeffs[b] = 2.0 * std::cos(kTwoPi * freqs[b] / sampleRate);
    }

    std::size_t frames = 0;
    for (std::size_t start = 0; start + kWin <= n; start += kHop)
    {
        ++frames;
        for (std::size_t b = 0; b < kBaselineBands; ++b)
        {
            const double c = coeffs[b];
            double s1 = 0.0, s2 = 0.0;
            for (std::size_t i = 0; i < kWin; ++i)
            {
                const std::size_t idx = start + i;
                const double mono = 0.5 * (static_cast<double>(left[idx]) + static_cast<double>(right[idx])) * hann[i];
                const double s0 = mono + c * s1 - s2;
                s2 = s1;
                s1 = s0;
            }
            const double p = (std::max)(0.0, s1 * s1 + s2 * s2 - c * s1 * s2);
            bandSq[b] += p / static_cast<double>(kWin * kWin);
        }
    }
    if (frames == 0)
        return;

    double magSum = 0.0, weightedFreq = 0.0;
    for (std::size_t b = 0; b < kBaselineBands; ++b)
    {
        outBands[b] = std::sqrt(bandSq[b] / static_cast<double>(frames));
        magSum += outBands[b];
        weightedFreq += freqs[b] * outBands[b];
    }
    if (magSum > 1.0e-12)
        outCentroidHz = weightedFreq / magSum;
}

[[nodiscard]] inline double spectralCorrelation(
    const std::array<double, kBaselineBands>& a,
    const std::array<double, kBaselineBands>& b) noexcept
{
    double dot = 0.0, na = 0.0, nb = 0.0;
    for (std::size_t i = 0; i < kBaselineBands; ++i)
    {
        dot += a[i] * b[i];
        na += a[i] * a[i];
        nb += b[i] * b[i];
    }
    const double denom = std::sqrt(na) * std::sqrt(nb);
    if (denom <= 1.0e-20)
        return (na <= 1.0e-20 && nb <= 1.0e-20) ? 1.0 : 0.0;
    return std::clamp(dot / denom, 0.0, 1.0);
}

} // namespace abd::testing
