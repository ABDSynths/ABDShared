#pragma once
// ModularBayBus.h — RT-safe fixed boundary bus + 8-slot host for embedded ABDModular bays.
// 0% JUCE, 0 heap allocations in audio thread.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>

namespace abd::modular_bay
{

inline constexpr std::uint32_t kMaxSlots = 8;
inline constexpr std::uint32_t kMaxBoundaryCv = 4;
inline constexpr std::uint32_t kMaxFrames = 512;

struct BoundaryIn
{
    const float* audioInL{nullptr};
    const float* audioInR{nullptr};
    const float* extIn{nullptr};
    const float* vOct{nullptr};
    const float* gate{nullptr};
    const float* velocity{nullptr};
    const float* modWheel{nullptr};
    const float* cv[kMaxBoundaryCv]{};
};

struct BoundaryOut
{
    float* audioOutL{nullptr};
    float* audioOutR{nullptr};
    float* cvOut[kMaxBoundaryCv]{};
};

class IModularBayBackend
{
public:
    virtual ~IModularBayBackend() = default;
    virtual void prepare(double sampleRate, std::uint32_t maxBlockSize) noexcept = 0;
    virtual void reset() noexcept = 0;
    virtual void setBypassed(bool bypassed) noexcept = 0;
    virtual bool setSlotParam(std::uint8_t slot, std::uint32_t paramId, float value) noexcept = 0;
    virtual void processBay(const BoundaryIn& in, BoundaryOut& out, std::uint32_t numFrames) noexcept = 0;
};

class ModularBayHost final
{
public:
    void prepare(double sampleRate, std::uint32_t maxBlockSize) noexcept
    {
        sampleRate_ = sampleRate;
        maxBlockSize_ = maxBlockSize;
        if (backend_) backend_->prepare(sampleRate, maxBlockSize);
    }

    void reset() noexcept
    {
        if (backend_) backend_->reset();
    }

    void setBackend(std::unique_ptr<IModularBayBackend> backend)
    {
        backend_ = std::move(backend);
        if (backend_ && sampleRate_ > 0.0)
            backend_->prepare(sampleRate_, maxBlockSize_);
    }

    void setBypassed(bool bypassed) noexcept
    {
        bypassed_.store(bypassed, std::memory_order_release);
        if (backend_) backend_->setBypassed(bypassed);
    }

    [[nodiscard]] bool isBypassed() const noexcept
    {
        return bypassed_.load(std::memory_order_acquire);
    }

    bool setSlotParam(std::uint8_t slot, std::uint32_t paramId, float value) noexcept
    {
        if (slot >= kMaxSlots || !backend_) return false;
        return backend_->setSlotParam(slot, paramId, value);
    }

    void processBlock(const BoundaryIn& in, BoundaryOut& out, std::uint32_t numFrames) noexcept
    {
        if (numFrames == 0) return;
        if (!backend_ || bypassed_.load(std::memory_order_acquire))
        {
            copyStereoPassthrough(in, out, numFrames);
            clearCvOut(out, numFrames);
            return;
        }
        backend_->processBay(in, out, numFrames);
    }

private:
    static void copyStereoPassthrough(const BoundaryIn& in, BoundaryOut& out, std::uint32_t numFrames) noexcept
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
    }

    static void clearCvOut(BoundaryOut& out, std::uint32_t numFrames) noexcept
    {
        for (std::uint32_t i = 0; i < kMaxBoundaryCv; ++i)
            if (out.cvOut[i]) std::fill_n(out.cvOut[i], numFrames, 0.0f);
    }

    std::unique_ptr<IModularBayBackend> backend_;
    std::atomic<bool> bypassed_{false};
    double sampleRate_{0.0};
    std::uint32_t maxBlockSize_{512};
};

} // namespace abd::modular_bay
