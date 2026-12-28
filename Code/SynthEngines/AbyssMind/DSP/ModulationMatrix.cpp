#include "ModulationMatrix.h"
#include <algorithm>

namespace ABD
{

void ModulationMatrix::clear() noexcept
{
    matrix.clear();
    hasMetaMod_ = false;
    hasLfoMod_ = false;
    hasEnvSustainMod_ = false;
    hasEnvRateMod_ = false;
    hasEnvCurveMod_ = false;
    hasDriftMod_ = false;
    destActiveCount_.fill(0);
    activeSlotCount_ = 0;
}

void ModulationMatrix::rebuildRoutingIndex() noexcept
{
    hasMetaMod_ = false;
    for (int s = 0; s < kNumSlots; ++s)
    {
        const auto& r = matrix.getRoute(static_cast<std::size_t>(s));
        if (r.source != 0 && r.amount != 0.0f
            && r.destination >= static_cast<abd::synth::ModDestinationId>(ModDestination::kModDepth1)
            && r.destination <= static_cast<abd::synth::ModDestinationId>(ModDestination::kModDepth8))
        {
            hasMetaMod_ = true;
            break;
        }
    }

    destActiveCount_.fill(0);
    activeSlotCount_ = 0;
    hasLfoMod_ = false;
    hasEnvSustainMod_ = false;
    hasEnvRateMod_ = false;
    hasEnvCurveMod_ = false;
    hasDriftMod_ = false;

    for (int s = 0; s < kNumSlots; ++s)
    {
        const auto& r = matrix.getRoute(static_cast<std::size_t>(s));
        if (r.source == 0 || r.destination == 0)
            continue;
        if (r.amount == 0.0f && !(hasMetaMod_ && s < 8))
            continue;

        if (r.destination < destActiveCount_.size())
            ++destActiveCount_[r.destination];

        const auto dst = static_cast<ModDestination>(r.destination);
        if ((dst >= ModDestination::kLfo1Rate && dst <= ModDestination::kLfo2Slew)
            || dst == ModDestination::kLfo1Shape || dst == ModDestination::kLfo2Shape)
            hasLfoMod_ = true;
        else if (dst == ModDestination::kAllSustain || dst == ModDestination::kEnv1Sustain
                 || dst == ModDestination::kEnv2Sustain || dst == ModDestination::kEnv3Sustain)
            hasEnvSustainMod_ = true;
        else if (dst == ModDestination::kAllEnvRates || dst == ModDestination::kAllAttack
                 || dst == ModDestination::kAllDecay || dst == ModDestination::kAllRelease
                 || (dst >= ModDestination::kEnv1Rates && dst <= ModDestination::kEnv3Rates)
                 || dst == ModDestination::kEnv1Attack || dst == ModDestination::kEnv1Decay || dst == ModDestination::kEnv1Release
                 || dst == ModDestination::kEnv2Attack || dst == ModDestination::kEnv2Decay || dst == ModDestination::kEnv2Release
                 || dst == ModDestination::kEnv3Attack || dst == ModDestination::kEnv3Decay || dst == ModDestination::kEnv3Release)
            hasEnvRateMod_ = true;
        else if ((dst >= ModDestination::kEnv1AttackCurve && dst <= ModDestination::kEnv1ReleaseCurve)
                 || (dst >= ModDestination::kEnv2AttackCurve && dst <= ModDestination::kEnv2ReleaseCurve)
                 || (dst >= ModDestination::kEnv3AttackCurve && dst <= ModDestination::kEnv3ReleaseCurve)
                 || (dst >= ModDestination::kEnv1Curves && dst <= ModDestination::kEnv3Curves))
            hasEnvCurveMod_ = true;
        else if (dst == ModDestination::kOscDrift || dst == ModDestination::kParamDrift || dst == ModDestination::kDriftRate)
            hasDriftMod_ = true;

        activeSlots_[activeSlotCount_++] = static_cast<std::uint8_t>(s);
    }
}

void ModulationMatrix::setRoute(int slotIndex,
                                ModSource src,
                                ModDestination dest,
                                float amount) noexcept
{
    if (slotIndex < 0 || slotIndex >= kNumSlots)
        return;

    // Política de Deep: kNone local == id 0 == inerte, por lo que una ruta
    // con src o dest = kNone limpia el slot.
    if (src == ModSource::kNone || dest == ModDestination::kNone)
    {
        matrix.setRoute(static_cast<std::size_t>(slotIndex), 0, 0, 0.0f);
    }
    else
    {
        matrix.setRoute(static_cast<std::size_t>(slotIndex),
                        static_cast<abd::synth::ModSourceId>(src),
                        static_cast<abd::synth::ModDestinationId>(dest),
                        amount);
    }

    rebuildRoutingIndex();
}

float ModulationMatrix::getModulationValueActive(ModDestination dest,
                                                 const float* sourceValues) const noexcept
{
    constexpr std::size_t kSourceCount = static_cast<std::size_t>(ModSource::kMaxSources);
    const auto targetDest = static_cast<abd::synth::ModDestinationId>(dest);

    const bool applyMeta = hasMetaMod_ && !(dest >= ModDestination::kModDepth1 && dest <= ModDestination::kModDepth8);

    float total = 0.0f;
    for (std::uint8_t i = 0; i < activeSlotCount_; ++i)
    {
        const std::size_t slot = activeSlots_[i];
        const auto& route = matrix.getRoute(slot);
        if (route.destination != targetDest)
            continue;
        const auto sourceIndex = static_cast<std::size_t>(route.source);
        if (sourceIndex >= kSourceCount)
            continue;

        float effAmount = route.amount;
        if (applyMeta && slot < 8)
        {
            const auto metaDest = static_cast<abd::synth::ModDestinationId>(
                static_cast<int>(ModDestination::kModDepth1) + static_cast<int>(slot));
            effAmount = std::clamp(effAmount + matrix.get(metaDest, sourceValues, kSourceCount), -1.0f, 1.0f);
        }
        if (effAmount == 0.0f)
            continue;

        total += sourceValues[sourceIndex] * effAmount;
    }

    return total;
}

void ModulationMatrix::evaluateAll(const float* sourceValues, float* outDestValues) const noexcept
{
    if (outDestValues == nullptr)
        return;

    constexpr std::size_t kSourceCount = static_cast<std::size_t>(ModSource::kMaxSources);
    constexpr std::size_t kDestCount   = static_cast<std::size_t>(ModDestination::kMaxDestinations);

    std::fill_n(outDestValues, kDestCount, 0.0f);

    if (activeSlotCount_ == 0 || sourceValues == nullptr)
        return;

    if (!hasMetaMod_)
    {
        for (std::uint8_t i = 0; i < activeSlotCount_; ++i)
        {
            const auto& route = matrix.getRoute(static_cast<std::size_t>(activeSlots_[i]));
            const auto srcIdx = static_cast<std::size_t>(route.source);
            const auto dstIdx = static_cast<std::size_t>(route.destination);
            if (srcIdx >= kSourceCount || dstIdx >= kDestCount || route.amount == 0.0f)
                continue;
            outDestValues[dstIdx] += sourceValues[srcIdx] * route.amount;
        }
        return;
    }

    float metaOffsets[8] = {};
    constexpr std::size_t kMetaFirst = static_cast<std::size_t>(ModDestination::kModDepth1);
    constexpr std::size_t kMetaLast  = static_cast<std::size_t>(ModDestination::kModDepth8);

    for (std::uint8_t i = 0; i < activeSlotCount_; ++i)
    {
        const auto& route = matrix.getRoute(static_cast<std::size_t>(activeSlots_[i]));
        const auto srcIdx = static_cast<std::size_t>(route.source);
        const auto dstIdx = static_cast<std::size_t>(route.destination);
        if (srcIdx >= kSourceCount || dstIdx < kMetaFirst || dstIdx > kMetaLast || route.amount == 0.0f)
            continue;
        const float contrib = sourceValues[srcIdx] * route.amount;
        metaOffsets[dstIdx - kMetaFirst] += contrib;
        outDestValues[dstIdx] += contrib;
    }

    for (std::uint8_t i = 0; i < activeSlotCount_; ++i)
    {
        const std::size_t slot = activeSlots_[i];
        const auto& route      = matrix.getRoute(slot);
        const auto srcIdx      = static_cast<std::size_t>(route.source);
        const auto dstIdx      = static_cast<std::size_t>(route.destination);
        if (srcIdx >= kSourceCount || dstIdx >= kDestCount || (dstIdx >= kMetaFirst && dstIdx <= kMetaLast))
            continue;

        float effAmount = route.amount;
        if (slot < 8)
            effAmount = std::clamp(effAmount + metaOffsets[slot], -1.0f, 1.0f);
        if (effAmount == 0.0f)
            continue;

        outDestValues[dstIdx] += sourceValues[srcIdx] * effAmount;
    }
}

} // namespace ABD

