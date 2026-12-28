#pragma once
// Sys1mScatter.h — Tempo-synced 16-step AIRA Scatter slicer/stutter/reverse processor.
// Pure C++20 header-only (0% JUCE, 0 heap, fixed ring buffer, WASM-safe).

#include <DspCore/DspSafety.h>
#include <SynthCore/EngineTypes.h>

#include <algorithm>
#include <array>
#include <cstddef>

namespace abd::sys1m::dsp
{

class Sys1mScatter
{
public:
    static constexpr std::size_t kRingSize = 49152; // ~0.51 s @ 96 kHz

    void prepare(abd::synth::PhaseReal sampleRate) noexcept
    {
        sampleRate_ = (sampleRate > static_cast<abd::synth::PhaseReal>(1000.0))
                          ? sampleRate : static_cast<abd::synth::PhaseReal>(48000.0);
        reset();
    }

    void reset() noexcept
    {
        bufL_.fill(0.0f);
        bufR_.fill(0.0f);
        writePos_ = 0;
        stepSample_ = 0.0f;
        stepIndex_ = 0;
        sliceStart_ = 0;
    }

    void processBlock(float* outL, float* outR, int numSamples,
                      int scatterType, int scatterDepth, float tempoBpm) noexcept
    {
        const float sr = static_cast<float>(sampleRate_);
        const float stepLen = std::max(64.0f, sr * 15.0f / std::clamp(tempoBpm, 20.0f, 300.0f));
        const int type = std::clamp(scatterType, 0, 10);
        const int depth = std::clamp(scatterDepth, 0, 10);
        const bool active = (type > 0 && depth > 0);
        const float fadeSamples = std::max(16.0f, sr * 0.002f);

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = outL[i];
            const float inR = outR[i];
            bufL_[writePos_] = abd::dsp::flushDenorm(inL);
            bufR_[writePos_] = abd::dsp::flushDenorm(inR);

            if (active)
            {
                const int mode = stepMode(type, depth, stepIndex_);
                if (mode > 0)
                {
                    float rOff = 0.0f;
                    float amp = 1.0f;
                    const float len = stepLen;
                    const float pos = stepSample_;

                    if (mode == 1) // 1/16 Gate
                    {
                        const float gateFrac = 0.55f - 0.03f * static_cast<float>(depth);
                        amp = (pos < len * gateFrac) ? 1.0f : 0.0f;
                    }
                    else if (mode == 2) // 1/32 Stutter repeat
                    {
                        const float sub = std::max(16.0f, len * 0.5f);
                        const float p = pos - static_cast<float>(static_cast<int>(pos / sub)) * sub;
                        rOff = p;
                    }
                    else if (mode == 3) // Reverse slice
                    {
                        rOff = std::max(0.0f, len - 1.0f - pos);
                    }
                    else if (mode == 4) // Half-speed down-pitch
                    {
                        rOff = pos * 0.5f;
                    }
                    else // Double-speed up-pitch
                    {
                        rOff = std::fmod(pos * 1.5f, len);
                    }

                    const float env = std::min(1.0f, std::min(pos, std::max(0.0f, len - pos)) / fadeSamples);
                    const std::size_t idx = (sliceStart_ + static_cast<std::size_t>(rOff)) % kRingSize;
                    outL[i] = abd::dsp::flushDenorm(bufL_[idx] * amp * env + inL * (1.0f - env));
                    outR[i] = abd::dsp::flushDenorm(bufR_[idx] * amp * env + inR * (1.0f - env));
                }
            }

            writePos_ = (writePos_ + 1) % kRingSize;
            stepSample_ += 1.0f;
            if (stepSample_ >= stepLen)
            {
                stepSample_ -= stepLen;
                stepIndex_ = (stepIndex_ + 1) & 15;
                sliceStart_ = (writePos_ + kRingSize - static_cast<std::size_t>(stepLen)) % kRingSize;
            }
        }
    }

private:
    static int stepMode(int type, int depth, int step) noexcept
    {
        static constexpr std::array<std::array<int, 16>, 10> kPatterns {{
            {{0,1,0,1, 0,1,0,1, 0,1,0,1, 0,1,1,1}}, // 1: Rhythmic Gate
            {{0,2,0,1, 0,2,0,2, 0,1,0,2, 1,2,1,2}}, // 2: Tight Stutter
            {{0,0,2,2, 0,0,2,0, 0,2,2,2, 0,2,2,2}}, // 3: Beat Repeat
            {{2,2,1,2, 0,2,1,2, 2,2,1,2, 2,1,2,2}}, // 4: 1/32 Roll
            {{0,3,0,0, 0,3,0,3, 0,0,3,0, 3,3,0,3}}, // 5: Reverse Slices
            {{0,3,2,3, 0,3,1,3, 0,3,2,3, 3,2,3,1}}, // 6: Reverse + Stutter
            {{0,4,0,4, 0,4,2,4, 0,4,0,4, 4,4,2,1}}, // 7: Half-Speed Tape
            {{0,5,0,2, 0,5,0,5, 0,2,5,0, 5,5,2,3}}, // 8: Up-Pitch Hop
            {{0,3,4,2, 0,5,3,1, 0,2,4,3, 5,3,2,1}}, // 9: Hybrid Glitch A
            {{2,3,5,1, 4,2,3,5, 1,3,4,2, 5,4,3,2}}, // 10: Chaos Matrix
        }};
        const int threshold = 10 - depth;
        if (((step * 7 + type * 3) % 10) < threshold && step != 14 && step != 15) return 0;
        return kPatterns[static_cast<std::size_t>(type - 1)][static_cast<std::size_t>(step)];
    }

    abd::synth::PhaseReal sampleRate_{48000.0};
    std::array<float, kRingSize> bufL_{};
    std::array<float, kRingSize> bufR_{};
    std::size_t writePos_{0};
    float stepSample_{0.0f};
    int stepIndex_{0};
    std::size_t sliceStart_{0};
};

} // namespace abd::sys1m::dsp
