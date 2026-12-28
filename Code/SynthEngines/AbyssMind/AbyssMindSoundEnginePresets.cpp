#include "AbyssMindSoundEngine.h"

namespace abd::engines
{
namespace
{
constexpr const char* kPresetNames[AbyssMindSoundEngine::kPresetCount] = {
    "AbyssMind Init", "Deep Pad", "Juno Brass", "Analog Bass",
    "Chorus Strings", "Acid Lead", "Warm Poly Keys", "Drift Organ",
    "MS-20 Reso Pluck", "Moog Sub Drone", "Blade Brass", "Glass Arp Pluck"
};
constexpr int kPresetCats[AbyssMindSoundEngine::kPresetCount] = { 0, 4, 6, 3, 1, 0, 5, 5, 3, 3, 6, 2 };

void applyFactoryPatch(AbyssMindPatchState& p, int idx) noexcept
{
    p = AbyssMindPatchState {};
    switch (idx)
    {
        case 1: p.cutoffHz = 2400.0f; p.resonance = 0.25f; p.attack = 0.35f; p.decay = 0.8f; p.sustain = 0.85f; p.release = 1.4f; p.lfoRate = 0.7f; p.lfoDepth = 0.25f; p.chorusSend = 0.65f; break;
        case 2: p.cutoffHz = 1800.0f; p.resonance = 0.35f; p.filterEnvOct = 2.4f; p.attack = 0.04f; p.decay = 0.45f; p.sustain = 0.6f; p.release = 0.4f; p.env2Attack = 0.05f; p.env2Decay = 0.4f; break;
        case 3: p.cutoffHz = 700.0f; p.resonance = 0.48f; p.filterEnvOct = 2.8f; p.osc1Range = 0; p.subLevel = 0.55f; p.drive = 0.35f; p.decay = 0.28f; p.sustain = 0.35f; p.release = 0.16f; break;
        case 4: p.cutoffHz = 4500.0f; p.pulseWidth = 0.32f; p.attack = 0.28f; p.release = 1.1f; p.lfoRate = 3.2f; p.lfoDepth = 0.35f; p.chorusSend = 0.75f; p.osc2Pitch = 0.12f; break;
        case 5: p.cutoffHz = 1100.0f; p.resonance = 0.72f; p.filterEnvOct = 3.2f; p.vcfModel = 2; p.drive = 0.48f; p.decay = 0.22f; p.sustain = 0.2f; p.portaTimeMs = 45.0f; break;
        case 6: p.cutoffHz = 3400.0f; p.resonance = 0.18f; p.attack = 0.006f; p.decay = 0.48f; p.sustain = 0.45f; p.release = 0.55f; p.chorusSend = 0.45f; p.osc2Pitch = 0.07f; break;
        case 7: p.cutoffHz = 5200.0f; p.pulseWidth = 0.2f; p.voiceDrift = 0.22f; p.paramDrift = 0.16f; p.attack = 0.005f; p.sustain = 0.92f; p.release = 0.18f; p.lfoRate = 5.4f; p.lfoDepth = 0.18f; p.chorusSend = 0.55f; break;
        case 8: p.cutoffHz = 950.0f; p.resonance = 0.65f; p.vcfModel = 2; p.filterEnvOct = 3.5f; p.decay = 0.16f; p.sustain = 0.08f; p.release = 0.18f; p.env2Decay = 0.14f; p.env2Sustain = 0.05f; break;
        case 9: p.cutoffHz = 620.0f; p.resonance = 0.42f; p.vcfModel = 1; p.osc1Range = 0; p.subLevel = 0.7f; p.drive = 0.55f; p.attack = 0.18f; p.sustain = 0.95f; p.release = 0.85f; p.hpfCutoffHz = 45.0f; break;
        case 10: p.cutoffHz = 1650.0f; p.resonance = 0.28f; p.vcfModel = 1; p.filterEnvOct = 2.6f; p.attack = 0.08f; p.decay = 0.65f; p.sustain = 0.72f; p.release = 0.95f; p.chorusSend = 0.5f; p.voiceDrift = 0.15f; break;
        case 11: p.cutoffHz = 3900.0f; p.resonance = 0.30f; p.hpfCutoffHz = 180.0f; p.pulseWidth = 0.15f; p.decay = 0.18f; p.sustain = 0.12f; p.release = 0.22f; p.chorusSend = 0.6f; break;
        default: break;
    }
}
} // namespace

const char* AbyssMindSoundEngine::getFactoryPresetName(int index) const noexcept
{
    return (index >= 0 && index < kPresetCount) ? kPresetNames[index] : "";
}

int AbyssMindSoundEngine::getFactoryPresetCategory(int index) const noexcept
{
    return (index >= 0 && index < kPresetCount) ? kPresetCats[index] : 2;
}

bool AbyssMindSoundEngine::loadFactoryPreset(int index) noexcept
{
    if (index < 0 || index >= kPresetCount) return false;
    currentPresetIndex_ = index;
    applyFactoryPatch(patch_, index);
    modSlots_ = {};
    modMatrix_.clear();
    fxRack_.resetAll();
    seqState_ = {};
    lastSeqStep_ = -1;
    fxTailSilentBlocks_ = kMaxFxTailSilentBlocks;
    setPresetName(kPresetNames[index]);
    syncControlSeq();
    syncVoices();
    return true;
}

} // namespace abd::engines
