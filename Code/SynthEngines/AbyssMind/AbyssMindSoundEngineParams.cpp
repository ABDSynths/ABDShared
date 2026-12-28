#include "AbyssMindSoundEngine.h"

#include <algorithm>
#include <cmath>

namespace abd::engines
{
namespace
{
bool parseModSlotKey(std::string_view key, int& outSlot, std::string_view& outField) noexcept
{
    if (key.size() < 8 || key.substr(0, 4) != "mod.")
        return false;
    const std::size_t dotPos = key.find('.', 4);
    if (dotPos == std::string_view::npos || dotPos == 4 || dotPos > 6)
        return false;
    int idx = 0;
    for (std::size_t i = 4; i < dotPos; ++i)
    {
        if (key[i] < '0' || key[i] > '9')
            return false;
        idx = idx * 10 + (key[i] - '0');
    }
    if (idx < 0 || idx >= AbyssMindSoundEngine::kModSlotCount)
        return false;
    outSlot = idx;
    outField = key.substr(dotPos + 1);
    return outField == "source" || outField == "destination" || outField == "depth";
}

bool parseSeqStepKey(std::string_view key, int& outStep) noexcept
{
    if (key.size() < 8 || key.size() > 9 || key.substr(0, 7) != "seqStep")
        return false;
    int idx = 0;
    for (std::size_t i = 7; i < key.size(); ++i)
    {
        if (key[i] < '0' || key[i] > '9')
            return false;
        idx = idx * 10 + (key[i] - '0');
    }
    if (idx < 0 || idx >= 32)
        return false;
    outStep = idx;
    return true;
}
} // namespace

void AbyssMindSoundEngine::syncControlSeq() noexcept
{
    controlSeq_.setEnabled(seqState_.enabled);
    controlSeq_.setLength(std::clamp(seqState_.length, 1, 32));
    controlSeq_.setClockDivider(std::clamp(seqState_.clockDiv, 0, 15));
    controlSeq_.setStraightSwing(true);
    controlSeq_.setSwing(std::clamp((seqState_.swingPct - 50.0f) / 25.0f, 0.0f, 1.0f));
    controlSeq_.setSlewRate(std::clamp(seqState_.slewRaw / 255.0f, 0.0f, 1.0f));
    controlSeq_.setKeyLoopMode(std::clamp(seqState_.keySync, 0, 2));
    for (int i = 0; i < 32; ++i)
        controlSeq_.setStep(i + 1, std::clamp(seqState_.steps[static_cast<std::size_t>(i)] / 128.0f, -1.0f, 1.0f));
}

void AbyssMindSoundEngine::setPresetName(const char* name) noexcept
{
    presetName_.fill('\0');
    if (name == nullptr) return;
    for (std::size_t i = 0; i + 1 < presetName_.size() && name[i] != '\0'; ++i)
        presetName_[i] = name[i];
}

void AbyssMindSoundEngine::syncVoices() noexcept
{
    const float cutHz = std::clamp(patch_.cutoffHz * std::exp2(modOf(ControlInputId::CutoffOffset) * 2.5f), 20.0f, 20000.0f);
    const float cutNorm = std::clamp(std::log(std::max(cutHz, 50.0f) / 50.0f) / std::log(400.0f), 0.0f, 1.0f);
    const float res = std::clamp(patch_.resonance + modOf(ControlInputId::ResonanceOffset) * 0.4f, 0.0f, 1.0f);
    const float envOct = std::clamp(patch_.filterEnvOct + modOf(ControlInputId::FilterEnvDepthOffset) * 2.5f, -4.0f, 4.0f);
    const float pw = std::clamp(patch_.pulseWidth + modOf(ControlInputId::PulseWidthOffset) * 0.35f, 0.05f, 0.95f);
    const float lfoD = std::clamp(patch_.lfoDepth + modOf(ControlInputId::LfoDepthOffset) * 0.5f, 0.0f, 1.0f);
    const float porta = std::clamp((patch_.portaTimeMs / 2000.0f) + modOf(ControlInputId::GlideOffset) * 0.4f, 0.0f, 1.0f);
    const float tuneCents = transport_.masterTuneSemitones * 100.0f;

    for (auto& v : voices_)
    {
        auto& vp = v.mutableParams();
        vp.osc1SawEnable = patch_.osc1Saw;
        vp.osc1PulseEnable = patch_.osc1Pulse;
        vp.osc1PwmAmount = pw;
        vp.osc1Range = patch_.osc1Range;
        vp.osc1PitchMod = patch_.osc1PitchMod;
        vp.osc1PmMode = patch_.osc1PmMode;
        vp.osc1PmSource = patch_.osc1PmSource;
        vp.osc1PwmSource = patch_.osc1PwmSource;
        vp.osc2Level = patch_.osc2Level;
        vp.osc2Pitch = patch_.osc2Pitch;
        vp.osc2Range = patch_.osc2Range;
        vp.osc2ToneMod = patch_.osc2ToneMod;
        vp.osc2PitchMod = patch_.osc2PitchMod;
        vp.osc2PmSource = patch_.osc2PmSource;
        vp.osc2TpmSource = patch_.osc2TpmSource;
        vp.oscSync = patch_.oscSync;
        vp.oscKeyReset = patch_.oscKeyReset;
        vp.subLevel = patch_.subLevel;
        vp.noiseLevel = patch_.noiseLevel;
        vp.vcfCutoff = cutNorm;
        vp.vcfResonance = res;
        vp.vcfModel = patch_.vcfModel;
        vp.vcfMoogSubMode = patch_.vcfMoogSubMode;
        vp.vcfKorgSubMode = patch_.vcfKorgSubMode;
        vp.vcfPoleMode = patch_.vcfPoleMode;
        vp.vcfOversample = 1 << std::clamp(patch_.vcfOversample, 0, 2);
        vp.vcfVoicingMode = patch_.vcfVoicingMode;
        vp.vcfEnvDepth = std::clamp(std::fabs(envOct) / 4.0f, 0.0f, 1.0f);
        vp.vcfEnvVel = patch_.vcfEnvVel;
        vp.vcfEnvPolarity = (envOct >= 0.0f) ? 1 : 0;
        vp.vcfLfoDepth = lfoD * 0.5f;
        vp.vcfLfoSelect = patch_.vcfLfoSelect;
        vp.vcfKeyTrack = patch_.vcfKeyTrack;
        vp.vcfPitchBend = patch_.vcfPitchBend;
        vp.hpfCutoff = patch_.hpfCutoffHz;
        vp.hpfBassBoost = patch_.hpfBassBoost;
        vp.voiceDrift = patch_.voiceDrift;
        vp.paramDrift = patch_.paramDrift;
        vp.driftRate = patch_.driftRate;
        vp.portaTime = porta;
        vp.portaMode = patch_.portaMode;
        vp.portaOscBal = patch_.portaOscBal;
        vp.pitchBendUp = patch_.pitchBendUp;
        vp.pitchBendDown = patch_.pitchBendDown;
        vp.triggerMode = patch_.triggerMode;
        vp.env1TriggerMode = patch_.env1TriggerMode;
        vp.env2TriggerMode = patch_.env2TriggerMode;
        vp.env3TriggerMode = patch_.env3TriggerMode;
        vp.lfo1Shape = patch_.lfo1Shape;
        vp.lfo2Shape = patch_.lfo2Shape;
        vp.lfo1Bipolar = patch_.lfo1Bipolar;
        vp.lfo2Bipolar = patch_.lfo2Bipolar;
        vp.lfo1Depth = patch_.lfo1Depth;
        vp.lfo2Depth = patch_.lfo2Depth;
        vp.lfo1ArpSync = patch_.lfo1ArpSync;
        vp.lfo2ArpSync = patch_.lfo2ArpSync;
        vp.vcaLevel = 0.85f;
        vp.vcaMode = patch_.vcaMode;
        vp.vcaEnvDepth = patch_.vcaEnvDepth;
        vp.vcaVelSens = patch_.vcaVelSens;
        v.globalTuneCents = tuneCents;
        v.setEnvelopeParameters(0, patch_.attack, patch_.decay, patch_.sustain, patch_.release);
        v.setEnvelopeParameters(1, patch_.env2Attack, patch_.env2Decay, patch_.env2Sustain, patch_.env2Release);
        v.setEnvelopeParameters(2, patch_.env3Attack, patch_.env3Decay, patch_.env3Sustain, patch_.env3Release);
        v.setLfoParameters(0, patch_.lfoRate, patch_.lfo1Shape);
        v.setLfoParameters(1, patch_.lfo2Rate, patch_.lfo2Shape);
    }
}

bool AbyssMindSoundEngine::setParamByKey(std::string_view key, float value) noexcept
{
    int modSlot = 0;
    std::string_view modField;
    if (parseModSlotKey(key, modSlot, modField))
    {
        auto& s = modSlots_[static_cast<std::size_t>(modSlot)];
        if (modField == "source") s.source = std::clamp(static_cast<int>(std::lround(value)), 0, static_cast<int>(ABD::ModSource::kMaxSources) - 1);
        else if (modField == "destination") s.destination = std::clamp(static_cast<int>(std::lround(value)), 0, static_cast<int>(ABD::ModDestination::kMaxDestinations) - 1);
        else s.depth = std::clamp(value, -128.0f, 127.0f);
        modMatrix_.setRoute(modSlot, static_cast<ABD::ModSource>(s.source), static_cast<ABD::ModDestination>(s.destination), std::clamp(s.depth / 127.0f, -1.0f, 1.0f));
        return true;
    }

    if (fxRack_.setParam(key, value))
    {
        if (!fxRack_.hasActiveFx()) fxTailSilentBlocks_ = kMaxFxTailSilentBlocks;
        return true;
    }

    int seqStepIdx = 0;
    if (parseSeqStepKey(key, seqStepIdx))
    {
        const float clamped = std::clamp(value, -128.0f, 127.0f);
        seqState_.steps[static_cast<std::size_t>(seqStepIdx)] = clamped;
        controlSeq_.setStep(seqStepIdx + 1, std::clamp(clamped / 128.0f, -1.0f, 1.0f));
        return true;
    }
    if (key == "seqEnabled")  { seqState_.enabled = (value >= 0.5f); syncControlSeq(); return true; }
    if (key == "seqLength")   { seqState_.length = std::clamp(static_cast<int>(std::lround(value)), 1, 32); syncControlSeq(); return true; }
    if (key == "seqClockDiv") { seqState_.clockDiv = std::clamp(static_cast<int>(std::lround(value)), 0, 15); syncControlSeq(); return true; }
    if (key == "seqSwing")    { seqState_.swingPct = (value <= 25.0f) ? (50.0f + std::max(0.0f, value)) : std::clamp(value, 50.0f, 75.0f); syncControlSeq(); return true; }
    if (key == "seqSlew")     { seqState_.slewRaw = std::clamp(value, 0.0f, 255.0f); syncControlSeq(); return true; }
    if (key == "seqKeySync")  { seqState_.keySync = std::clamp(static_cast<int>(std::lround(value)), 0, 2); syncControlSeq(); return true; }

    auto& p = patch_;
    if (key == "pulseWidth")         p.pulseWidth = std::clamp(value, 0.05f, 0.95f);
    else if (key == "portaTime")     p.portaTimeMs = std::clamp(value, 0.0f, 2000.0f);
    else if (key == "cutoffHz")      p.cutoffHz = std::clamp(value, 20.0f, 20000.0f);
    else if (key == "hpfCutoff")     p.hpfCutoffHz = std::clamp(value, 20.0f, 2400.0f);
    else if (key == "resonance")     p.resonance = std::clamp(value, 0.0f, 1.0f);
    else if (key == "filterEnvOct")  p.filterEnvOct = std::clamp(value, -4.0f, 4.0f);
    else if (key == "drive")         p.drive = std::clamp(value, 0.0f, 1.0f);
    else if (key == "attack")        p.attack = std::clamp(value, 0.001f, 5.0f);
    else if (key == "decay")         p.decay = std::clamp(value, 0.005f, 5.0f);
    else if (key == "sustain")       p.sustain = std::clamp(value, 0.0f, 1.0f);
    else if (key == "release")       p.release = std::clamp(value, 0.01f, 8.0f);
    else if (key == "lfoRate")       p.lfoRate = std::clamp(value, 0.05f, 20.0f);
    else if (key == "lfoDepth")      p.lfoDepth = std::clamp(value, 0.0f, 1.0f);
    else if (key == "lfo1Shape")     p.lfo1Shape = std::clamp(static_cast<int>(value), 0, 6);
    else if (key == "chorusSend")    p.chorusSend = std::clamp(value, 0.0f, 1.0f);
    else if (key == "level")         p.levelDb = std::clamp(value, -60.0f, 0.0f);
    else if (key == "pan")           p.pan = std::clamp(value, -1.0f, 1.0f);
    else if (key == "osc2Level")     p.osc2Level = std::clamp(value, 0.0f, 1.0f);
    else if (key == "osc2Pitch")     p.osc2Pitch = std::clamp(value, -12.0f, 12.0f);
    else if (key == "subLevel")      p.subLevel = std::clamp(value, 0.0f, 1.0f);
    else if (key == "noiseLevel")    p.noiseLevel = std::clamp(value, 0.0f, 1.0f);
    else if (key == "vcfModel")      p.vcfModel = std::clamp(static_cast<int>(value), 0, 2);
    else if (key == "vcfPoleMode")   p.vcfPoleMode = std::clamp(static_cast<int>(value), 0, 1);
    else if (key == "vcfKeyTrack")   p.vcfKeyTrack = std::clamp(value, 0.0f, 1.0f);
    else if (key == "voiceDrift")    p.voiceDrift = std::clamp(value, 0.0f, 1.0f);
    else if (key == "paramDrift")    p.paramDrift = std::clamp(value, 0.0f, 1.0f);
    else if (key == "osc1Saw")       p.osc1Saw = (value >= 0.5f);
    else if (key == "osc1Pulse")     p.osc1Pulse = (value >= 0.5f);
    else if (key == "osc1Range")     p.osc1Range = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
    else if (key == "osc2Range")     p.osc2Range = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
    else if (key == "oscSync")       p.oscSync = (value >= 0.5f);
    else if (key == "oscKeyReset")   p.oscKeyReset = (value >= 0.5f);
    else if (key == "osc1PitchMod")  p.osc1PitchMod = std::clamp(value, 0.0f, 1.0f);
    else if (key == "osc1PmMode")    p.osc1PmMode = std::clamp(static_cast<int>(std::lround(value)), 0, 1);
    else if (key == "osc1PmSource")  p.osc1PmSource = std::clamp(static_cast<int>(std::lround(value)), 0, 6);
    else if (key == "osc1PwmSource") p.osc1PwmSource = std::clamp(static_cast<int>(std::lround(value)), 0, 5);
    else if (key == "osc2ToneMod")   p.osc2ToneMod = std::clamp(value, 0.0f, 1.0f);
    else if (key == "osc2PitchMod")  p.osc2PitchMod = std::clamp(value, 0.0f, 1.0f);
    else if (key == "osc2PmSource")  p.osc2PmSource = std::clamp(static_cast<int>(std::lround(value)), 0, 6);
    else if (key == "osc2TpmSource") p.osc2TpmSource = std::clamp(static_cast<int>(std::lround(value)), 0, 5);
    else if (key == "vcfVoicingMode") p.vcfVoicingMode = std::clamp(static_cast<int>(std::lround(value)), 0, 1);
    else if (key == "vcfMoogSubMode") p.vcfMoogSubMode = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
    else if (key == "vcfKorgSubMode") p.vcfKorgSubMode = std::clamp(static_cast<int>(std::lround(value)), 0, 1);
    else if (key == "vcfOversample") p.vcfOversample = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
    else if (key == "vcfEnvVel")     p.vcfEnvVel = std::clamp(value, 0.0f, 1.0f);
    else if (key == "vcfPitchBend")  p.vcfPitchBend = std::clamp(value, 0.0f, 1.0f);
    else if (key == "vcfLfoSelect")  p.vcfLfoSelect = std::clamp(static_cast<int>(std::lround(value)), 0, 1);
    else if (key == "hpfBassBoost")  p.hpfBassBoost = (value >= 0.5f);
    else if (key == "env1TriggerMode") p.env1TriggerMode = std::clamp(static_cast<int>(std::lround(value)), 0, 4);
    else if (key == "env2TriggerMode") p.env2TriggerMode = std::clamp(static_cast<int>(std::lround(value)), 0, 4);
    else if (key == "env3TriggerMode") p.env3TriggerMode = std::clamp(static_cast<int>(std::lround(value)), 0, 4);
    else if (key == "env2Attack")    p.env2Attack = std::clamp(value, 0.001f, 5.0f);
    else if (key == "env2Decay")     p.env2Decay = std::clamp(value, 0.005f, 5.0f);
    else if (key == "env2Sustain")   p.env2Sustain = std::clamp(value, 0.0f, 1.0f);
    else if (key == "env2Release")   p.env2Release = std::clamp(value, 0.01f, 8.0f);
    else if (key == "env3Attack")    p.env3Attack = std::clamp(value, 0.001f, 5.0f);
    else if (key == "env3Decay")     p.env3Decay = std::clamp(value, 0.005f, 5.0f);
    else if (key == "env3Sustain")   p.env3Sustain = std::clamp(value, 0.0f, 1.0f);
    else if (key == "env3Release")   p.env3Release = std::clamp(value, 0.01f, 8.0f);
    else if (key == "lfo2Shape")     p.lfo2Shape = std::clamp(static_cast<int>(std::lround(value)), 0, 6);
    else if (key == "lfo2Rate")      p.lfo2Rate = std::clamp(value, 0.05f, 20.0f);
    else if (key == "lfo1Bipolar")   p.lfo1Bipolar = (value >= 0.5f);
    else if (key == "lfo2Bipolar")   p.lfo2Bipolar = (value >= 0.5f);
    else if (key == "lfo1Depth")     p.lfo1Depth = std::clamp(value, 0.0f, 1.0f);
    else if (key == "lfo2Depth")     p.lfo2Depth = std::clamp(value, 0.0f, 1.0f);
    else if (key == "lfo1ArpSync")   p.lfo1ArpSync = (value >= 0.5f);
    else if (key == "lfo2ArpSync")   p.lfo2ArpSync = (value >= 0.5f);
    else if (key == "vcaMode")       p.vcaMode = std::clamp(static_cast<int>(std::lround(value)), 0, 1);
    else if (key == "vcaEnvDepth")   p.vcaEnvDepth = std::clamp(value, 0.0f, 1.0f);
    else if (key == "vcaVelSens")    p.vcaVelSens = std::clamp(value, 0.0f, 1.0f);
    else if (key == "driftRate")     p.driftRate = std::clamp(value, 0.0f, 1.0f);
    else if (key == "portaMode")     p.portaMode = std::clamp(static_cast<int>(std::lround(value)), 0, 9);
    else if (key == "portaOscBal")   p.portaOscBal = std::clamp(value, -128.0f, 127.0f);
    else if (key == "pitchBendUp")   p.pitchBendUp = std::clamp(value, 0.0f, 24.0f);
    else if (key == "pitchBendDown") p.pitchBendDown = std::clamp(value, 0.0f, 24.0f);
    else if (key == "triggerMode")   p.triggerMode = std::clamp(static_cast<int>(std::lround(value)), 0, 3);
    else if (key == "preset")        return loadFactoryPreset(static_cast<int>(std::lround(value)));
    else return false;
    syncVoices();
    return true;
}

} // namespace abd::engines
