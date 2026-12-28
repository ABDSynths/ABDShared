#pragma once

#include <algorithm>
#include "DmLFO.h"
#include "SynthEngine_Types.h"

namespace ABD
{

inline int resolveEffectiveLfoShape(int classicShape, bool extMode, bool pulse25) noexcept
{
    return (extMode && pulse25) ? static_cast<int>(LFO::Shape::kPulse25) : std::clamp(classicShape, 0, 6);
}

inline void applyLfoSyncConfig(LFO &lfo, const SynthEngineLfoSyncState &s, int unit, float masterBpm) noexcept
{
    const bool u1 = (unit == 1);
    const float rateHz = u1 ? s.rateHz1 : s.rateHz2;
    const float delaySec = u1 ? s.delaySec1 : s.delaySec2;
    const float slew = u1 ? s.slew1 : s.slew2;
    const int classicShape = u1 ? s.shape1 : s.shape2;
    const bool classicKeySync = u1 ? s.keySync1 : s.keySync2;

    lfo.setDelay(delaySec);
    lfo.setSlew(slew);

    const bool extMode = u1 ? s.extMode1 : s.extMode2;
    if (extMode)
    {
        const bool tempoSync = u1 ? s.tempoSync1 : s.tempoSync2;
        const int syncDiv = u1 ? s.syncDiv1 : s.syncDiv2;
        const int keySyncMode = u1 ? s.keySyncMode1 : s.keySyncMode2;
        const bool pulse25 = u1 ? s.pulse25_1 : s.pulse25_2;
        const bool bipolar = u1 ? s.bipolar1 : s.bipolar2;
        const float depth = u1 ? s.depth1 : s.depth2;

        lfo.setBpm(static_cast<double>(masterBpm));
        lfo.setSyncDivision(
            static_cast<LFO::SyncDivision>(std::clamp(syncDiv, 0, static_cast<int>(LFO::SyncDivision::Count) - 1)));
        lfo.setTempoSync(tempoSync);
        if (!tempoSync)
            lfo.setRate(rateHz);
        lfo.setShape(resolveEffectiveLfoShape(classicShape, true, pulse25));
        lfo.setKeySyncMode(static_cast<LFO::KeySyncMode>(std::clamp(keySyncMode, 0, 2)));
        lfo.setBipolar(bipolar);
        lfo.setDepth(std::clamp(depth, 0.0f, 1.0f));
        return;
    }

    lfo.setTempoSync(false);
    lfo.setRate(rateHz);
    lfo.setShape(std::clamp(classicShape, 0, 6));
    lfo.setKeySync(classicKeySync);
    lfo.setBipolar(true);
    lfo.setDepth(1.0f);
}

}  // namespace ABD
