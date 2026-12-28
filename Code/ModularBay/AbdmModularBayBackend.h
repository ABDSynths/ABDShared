#pragma once
// AbdmModularBayBackend.h — Zero-duplication adapter from ModularBayHost to ABDAXModular_Core.
// Requires ABDAXModular_Core include path & link target on the consuming synth.

#include "ModularBayBus.h"
#include "Core/GraphEngine.h"

#include <algorithm>
#include <cstdint>
#include <memory>

namespace abd::modular_bay
{

class AbdmModularBayBackend final : public IModularBayBackend
{
public:
    static constexpr std::uint32_t kSlotKeyBase = 1000u;

    static constexpr std::uint32_t slotInstanceKey(std::uint8_t slot) noexcept
    {
        return kSlotKeyBase + static_cast<std::uint32_t>(slot);
    }

    void prepare(double sampleRate, std::uint32_t maxBlockSize) noexcept override
    {
        engine_.prepare(sampleRate, maxBlockSize);
    }

    void reset() noexcept override
    {
        engine_.reset();
    }

    void setBypassed(bool bypassed) noexcept override
    {
        bypassed_.store(bypassed, std::memory_order_release);
    }

    // Control thread (non-RT): publishes new compiled modular bay graph via atomic RCU swap.
    void publishGraph(std::unique_ptr<abd::axmod::dsp::CompiledGraph> nextGraph)
    {
        engine_.publishGraph(std::move(nextGraph));
    }

    std::size_t reclaimRetired()
    {
        return engine_.reclaimRetired();
    }

    bool setSlotParam(std::uint8_t slot, std::uint32_t paramId, float value) noexcept override
    {
        if (slot >= kMaxSlots) return false;
        return engine_.pushParamChange(
            slotInstanceKey(slot),
            static_cast<abd::axmod::dsp::spec::ParamId>(paramId),
            value);
    }

    void processBay(const BoundaryIn& in, BoundaryOut& out, std::uint32_t numFrames) noexcept override
    {
        if (bypassed_.load(std::memory_order_acquire))
        {
            if (out.audioOutL)
            {
                if (in.audioInL) std::copy_n(in.audioInL, numFrames, out.audioOutL);
                else std::fill_n(out.audioOutL, numFrames, 0.0f);
            }
            if (out.audioOutR)
            {
                if (in.audioInR) std::copy_n(in.audioInR, numFrames, out.audioOutR);
                else if (out.audioOutL) std::copy_n(out.audioOutL, numFrames, out.audioOutR);
                else std::fill_n(out.audioOutR, numFrames, 0.0f);
            }
            return;
        }

        const float* inPtrs[8] = {
            in.audioInL,
            in.audioInR,
            in.extIn,
            in.vOct,
            in.gate,
            in.cv[0],
            in.cv[1],
            in.cv[2],
        };
        float* outPtrs[6] = {
            out.audioOutL,
            out.audioOutR,
            out.cvOut[0],
            out.cvOut[1],
            out.cvOut[2],
            out.cvOut[3],
        };
        engine_.processBlock(inPtrs, 8u, outPtrs, 6u, numFrames);
    }

    abd::axmod::dsp::GraphEngine& graphEngine() noexcept { return engine_; }

private:
    abd::axmod::dsp::GraphEngine engine_{};
    std::atomic<bool> bypassed_{false};
};

} // namespace abd::modular_bay
