#pragma once
// abd_noise_gen.hpp — Shared White/Pink (3-pole Kellet) noise generator.
// Pure C++20 header-only (0% JUCE, 0 heap allocation, RT & WASM safe).

#include <cstdint>

namespace abd::dsp
{

class NoiseGenerator
{
public:
    void reset(std::uint32_t seed = 0x9E3779B9u) noexcept
    {
        rng_ = seed ? seed : 0x9E3779B9u;
        pinkB0_ = pinkB1_ = pinkB2_ = 0.0f;
    }

    [[nodiscard]] float nextWhite() noexcept
    {
        rng_ ^= rng_ << 13;
        rng_ ^= rng_ >> 17;
        rng_ ^= rng_ << 5;
        return static_cast<float>(static_cast<std::int32_t>(rng_)) * (1.0f / 2147483648.0f);
    }

    [[nodiscard]] float nextPink() noexcept
    {
        const float w = nextWhite();
        pinkB0_ = 0.99765f * pinkB0_ + w * 0.0990460f;
        pinkB1_ = 0.96300f * pinkB1_ + w * 0.2965164f;
        pinkB2_ = 0.57000f * pinkB2_ + w * 1.0526913f;
        return (pinkB0_ + pinkB1_ + pinkB2_ + w * 0.1848f) * 0.22f;
    }

    [[nodiscard]] float nextSample(bool white) noexcept
    {
        return white ? nextWhite() : nextPink();
    }

private:
    std::uint32_t rng_{0x9E3779B9u};
    float pinkB0_{0.0f};
    float pinkB1_{0.0f};
    float pinkB2_{0.0f};
};

} // namespace abd::dsp
