#include "AbyssMindSoundEngine.h"
#include "SynthCore/MiniJsonParser.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace abd::engines
{
namespace
{
bool parseModSlotKeyState(std::string_view key, int& outSlot, std::string_view& outField) noexcept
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

bool parseSeqStepKeyState(std::string_view key, int& outStep) noexcept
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

bool AbyssMindSoundEngine::getParamByKey(std::string_view key, float& outValue) const noexcept
{
    int modSlot = 0;
    std::string_view modField;
    if (parseModSlotKeyState(key, modSlot, modField))
    {
        const auto& s = modSlots_[static_cast<std::size_t>(modSlot)];
        if (modField == "source") outValue = static_cast<float>(s.source);
        else if (modField == "destination") outValue = static_cast<float>(s.destination);
        else outValue = s.depth;
        return true;
    }

    if (fxRack_.getParam(key, outValue))
        return true;

    int seqStepIdx = 0;
    if (parseSeqStepKeyState(key, seqStepIdx))
    {
        outValue = seqState_.steps[static_cast<std::size_t>(seqStepIdx)];
        return true;
    }
    if (key == "seqEnabled")  { outValue = seqState_.enabled ? 1.0f : 0.0f; return true; }
    if (key == "seqLength")   { outValue = static_cast<float>(seqState_.length); return true; }
    if (key == "seqClockDiv") { outValue = static_cast<float>(seqState_.clockDiv); return true; }
    if (key == "seqSwing")    { outValue = seqState_.swingPct; return true; }
    if (key == "seqSlew")     { outValue = seqState_.slewRaw; return true; }
    if (key == "seqKeySync")  { outValue = static_cast<float>(seqState_.keySync); return true; }

    const auto& p = patch_;
    if (key == "pulseWidth")         outValue = p.pulseWidth;
    else if (key == "portaTime")     outValue = p.portaTimeMs;
    else if (key == "cutoffHz")      outValue = p.cutoffHz;
    else if (key == "hpfCutoff")     outValue = p.hpfCutoffHz;
    else if (key == "resonance")     outValue = p.resonance;
    else if (key == "filterEnvOct")  outValue = p.filterEnvOct;
    else if (key == "drive")         outValue = p.drive;
    else if (key == "attack")        outValue = p.attack;
    else if (key == "decay")         outValue = p.decay;
    else if (key == "sustain")       outValue = p.sustain;
    else if (key == "release")       outValue = p.release;
    else if (key == "lfoRate")       outValue = p.lfoRate;
    else if (key == "lfoDepth")      outValue = p.lfoDepth;
    else if (key == "lfo1Shape")     outValue = static_cast<float>(p.lfo1Shape);
    else if (key == "chorusSend")    outValue = p.chorusSend;
    else if (key == "level")         outValue = p.levelDb;
    else if (key == "pan")           outValue = p.pan;
    else if (key == "osc2Level")     outValue = p.osc2Level;
    else if (key == "osc2Pitch")     outValue = p.osc2Pitch;
    else if (key == "subLevel")      outValue = p.subLevel;
    else if (key == "noiseLevel")    outValue = p.noiseLevel;
    else if (key == "vcfModel")      outValue = static_cast<float>(p.vcfModel);
    else if (key == "vcfPoleMode")   outValue = static_cast<float>(p.vcfPoleMode);
    else if (key == "vcfKeyTrack")   outValue = p.vcfKeyTrack;
    else if (key == "voiceDrift")    outValue = p.voiceDrift;
    else if (key == "paramDrift")    outValue = p.paramDrift;
    else if (key == "osc1Saw")       outValue = p.osc1Saw ? 1.0f : 0.0f;
    else if (key == "osc1Pulse")     outValue = p.osc1Pulse ? 1.0f : 0.0f;
    else if (key == "osc1Range")     outValue = static_cast<float>(p.osc1Range);
    else if (key == "osc2Range")     outValue = static_cast<float>(p.osc2Range);
    else if (key == "oscSync")       outValue = p.oscSync ? 1.0f : 0.0f;
    else if (key == "oscKeyReset")   outValue = p.oscKeyReset ? 1.0f : 0.0f;
    else if (key == "osc1PitchMod")  outValue = p.osc1PitchMod;
    else if (key == "osc1PmMode")    outValue = static_cast<float>(p.osc1PmMode);
    else if (key == "osc1PmSource")  outValue = static_cast<float>(p.osc1PmSource);
    else if (key == "osc1PwmSource") outValue = static_cast<float>(p.osc1PwmSource);
    else if (key == "osc2ToneMod")   outValue = p.osc2ToneMod;
    else if (key == "osc2PitchMod")  outValue = p.osc2PitchMod;
    else if (key == "osc2PmSource")  outValue = static_cast<float>(p.osc2PmSource);
    else if (key == "osc2TpmSource") outValue = static_cast<float>(p.osc2TpmSource);
    else if (key == "vcfVoicingMode") outValue = static_cast<float>(p.vcfVoicingMode);
    else if (key == "vcfMoogSubMode") outValue = static_cast<float>(p.vcfMoogSubMode);
    else if (key == "vcfKorgSubMode") outValue = static_cast<float>(p.vcfKorgSubMode);
    else if (key == "vcfOversample") outValue = static_cast<float>(p.vcfOversample);
    else if (key == "vcfEnvVel")     outValue = p.vcfEnvVel;
    else if (key == "vcfPitchBend")  outValue = p.vcfPitchBend;
    else if (key == "vcfLfoSelect")  outValue = static_cast<float>(p.vcfLfoSelect);
    else if (key == "hpfBassBoost")  outValue = p.hpfBassBoost ? 1.0f : 0.0f;
    else if (key == "env1TriggerMode") outValue = static_cast<float>(p.env1TriggerMode);
    else if (key == "env2TriggerMode") outValue = static_cast<float>(p.env2TriggerMode);
    else if (key == "env3TriggerMode") outValue = static_cast<float>(p.env3TriggerMode);
    else if (key == "env2Attack")    outValue = p.env2Attack;
    else if (key == "env2Decay")     outValue = p.env2Decay;
    else if (key == "env2Sustain")   outValue = p.env2Sustain;
    else if (key == "env2Release")   outValue = p.env2Release;
    else if (key == "env3Attack")    outValue = p.env3Attack;
    else if (key == "env3Decay")     outValue = p.env3Decay;
    else if (key == "env3Sustain")   outValue = p.env3Sustain;
    else if (key == "env3Release")   outValue = p.env3Release;
    else if (key == "lfo2Shape")     outValue = static_cast<float>(p.lfo2Shape);
    else if (key == "lfo2Rate")      outValue = p.lfo2Rate;
    else if (key == "lfo1Bipolar")   outValue = p.lfo1Bipolar ? 1.0f : 0.0f;
    else if (key == "lfo2Bipolar")   outValue = p.lfo2Bipolar ? 1.0f : 0.0f;
    else if (key == "lfo1Depth")     outValue = p.lfo1Depth;
    else if (key == "lfo2Depth")     outValue = p.lfo2Depth;
    else if (key == "lfo1ArpSync")   outValue = p.lfo1ArpSync ? 1.0f : 0.0f;
    else if (key == "lfo2ArpSync")   outValue = p.lfo2ArpSync ? 1.0f : 0.0f;
    else if (key == "vcaMode")       outValue = static_cast<float>(p.vcaMode);
    else if (key == "vcaEnvDepth")   outValue = p.vcaEnvDepth;
    else if (key == "vcaVelSens")    outValue = p.vcaVelSens;
    else if (key == "driftRate")     outValue = p.driftRate;
    else if (key == "portaMode")     outValue = static_cast<float>(p.portaMode);
    else if (key == "portaOscBal")   outValue = p.portaOscBal;
    else if (key == "pitchBendUp")   outValue = p.pitchBendUp;
    else if (key == "pitchBendDown") outValue = p.pitchBendDown;
    else if (key == "triggerMode")   outValue = static_cast<float>(p.triggerMode);
    else if (key == "preset")        outValue = static_cast<float>(currentPresetIndex_);
    else return false;
    return true;
}

std::string AbyssMindSoundEngine::serializeStateJson() const
{
    char buf[2048];
    const auto& p = patch_;
    std::snprintf(buf, sizeof(buf),
        "{\"version\":1,\"typeId\":\"abyssmind_synth\",\"preset\":%d,\"presetName\":\"%s\","
        "\"pulseWidth\":%.3f,\"portaTime\":%.1f,\"cutoffHz\":%.1f,\"hpfCutoff\":%.1f,\"resonance\":%.3f,"
        "\"filterEnvOct\":%.3f,\"drive\":%.3f,\"attack\":%.4f,\"decay\":%.4f,"
        "\"sustain\":%.3f,\"release\":%.4f,\"lfoRate\":%.3f,\"lfoDepth\":%.3f,"
        "\"chorusSend\":%.3f,\"level\":%.2f,\"pan\":%.3f,\"osc2Level\":%.3f,"
        "\"osc2Pitch\":%.2f,\"subLevel\":%.3f,\"noiseLevel\":%.3f,\"vcfModel\":%d,"
        "\"voiceDrift\":%.3f,\"paramDrift\":%.3f,"
        "\"fx.routing\":%d,\"fx.mode\":%d,\"fx.sendLevel\":%.3f,"
        "\"seqEnabled\":%d,\"seqLength\":%d,\"seqClockDiv\":%d,\"seqSwing\":%.1f,\"seqSlew\":%.1f,\"seqKeySync\":%d",
        currentPresetIndex_, presetName_.data(), p.pulseWidth, p.portaTimeMs, p.cutoffHz, p.hpfCutoffHz,
        p.resonance, p.filterEnvOct, p.drive, p.attack, p.decay, p.sustain, p.release,
        p.lfoRate, p.lfoDepth, p.chorusSend, p.levelDb, p.pan, p.osc2Level,
        p.osc2Pitch, p.subLevel, p.noiseLevel, p.vcfModel, p.voiceDrift, p.paramDrift,
        fxRack_.getRouting(), fxRack_.getMode(), fxRack_.getSendLevel(),
        seqState_.enabled ? 1 : 0, seqState_.length, seqState_.clockDiv, seqState_.swingPct, seqState_.slewRaw, seqState_.keySync);
    std::string out(buf);
    for (int i = 0; i < AbyssMindFxRack::kNumSlots; ++i)
    {
        const auto& s = fxRack_.getSlotConfig(i);
        std::snprintf(buf, sizeof(buf),
            ",\"fx.%d.type\":%d,\"fx.%d.bypass\":%d,\"fx.%d.p1\":%.3f,\"fx.%d.p2\":%.3f,\"fx.%d.mix\":%.3f,\"fx.%d.gain\":%.3f",
            i, s.dmFxId, i, s.bypass ? 1 : 0, i, s.p1, i, s.p2, i, s.mix, i, s.gain);
        out += buf;
    }
    for (int i = 0; i < 32; ++i)
    {
        std::snprintf(buf, sizeof(buf), ",\"seqStep%d\":%.1f", i, seqState_.steps[static_cast<std::size_t>(i)]);
        out += buf;
    }
    out += '}';
    return out;
}

bool AbyssMindSoundEngine::deserializeStateJson(std::string_view jsonText)
{
    abd::synth::json::Parser parser(jsonText);
    abd::synth::json::JsonValue root;
    if (!parser.parse(root) || !root.isObject()) return false;
    if (const auto* t = root.find("typeId"); t != nullptr && t->isString() && t->strVal != "abyssmind_synth") return false;
    if (const auto* p = root.find("preset"); p != nullptr && p->isNumber()) (void)loadFactoryPreset(static_cast<int>(std::lround(p->numVal)));
    if (const auto* syx = root.find("dm12SyxHex"); syx != nullptr && syx->isString() && syx->strVal.size() >= 484)
    {
        auto hexNib = [](char c) noexcept -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
            if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
            return -1;
        };
        std::array<std::uint8_t, 242> raw {};
        bool hexOk = true;
        for (std::size_t i = 0; i < 242u && hexOk; ++i)
        {
            const int hi = hexNib(syx->strVal[i * 2u]), lo = hexNib(syx->strVal[i * 2u + 1u]);
            if (hi < 0 || lo < 0) hexOk = false;
            else raw[i] = static_cast<std::uint8_t>((hi << 4) | lo);
        }
        if (hexOk) (void)loadDeepMindSysEx(raw.data(), raw.size());
    }
    if (const auto* n = root.find("presetName"); n != nullptr && n->isString()) setPresetName(n->strVal.c_str());
    for (const char* k : { "pulseWidth", "portaTime", "cutoffHz", "hpfCutoff", "resonance", "filterEnvOct",
                           "drive", "attack", "decay", "sustain", "release", "lfoRate",
                           "lfoDepth", "lfo1Shape", "lfo2Shape", "lfo2Rate", "lfo1Bipolar", "lfo2Bipolar",
                           "lfo1Depth", "lfo2Depth", "lfo1ArpSync", "lfo2ArpSync", "chorusSend", "level", "pan",
                           "osc1Saw", "osc1Pulse", "osc1Range", "osc2Range", "oscSync", "oscKeyReset",
                           "osc1PitchMod", "osc1PmMode", "osc1PmSource", "osc1PwmSource", "osc2ToneMod",
                           "osc2PitchMod", "osc2PmSource", "osc2TpmSource", "osc2Level", "osc2Pitch", "subLevel",
                           "noiseLevel", "vcfModel", "vcfVoicingMode", "vcfMoogSubMode", "vcfKorgSubMode",
                           "vcfPoleMode", "vcfOversample", "vcfKeyTrack", "vcfEnvVel", "vcfPitchBend",
                           "vcfLfoSelect", "hpfBassBoost", "vcaMode", "vcaEnvDepth", "vcaVelSens", "voiceDrift",
                           "paramDrift", "driftRate", "portaMode", "portaOscBal", "pitchBendUp",
                           "pitchBendDown", "triggerMode", "env1TriggerMode", "env2TriggerMode", "env3TriggerMode",
                           "env2Attack", "env2Decay", "env2Sustain", "env2Release",
                           "env3Attack", "env3Decay", "env3Sustain", "env3Release",
                           "fx.routing", "fx.mode", "fx.sendLevel",
                           "fx.0.type", "fx.0.bypass", "fx.0.p1", "fx.0.p2", "fx.0.mix", "fx.0.gain",
                           "fx.1.type", "fx.1.bypass", "fx.1.p1", "fx.1.p2", "fx.1.mix", "fx.1.gain",
                           "fx.2.type", "fx.2.bypass", "fx.2.p1", "fx.2.p2", "fx.2.mix", "fx.2.gain",
                           "fx.3.type", "fx.3.bypass", "fx.3.p1", "fx.3.p2", "fx.3.mix", "fx.3.gain",
                           "seqEnabled", "seqLength", "seqClockDiv", "seqSwing", "seqSlew", "seqKeySync" })
        if (const auto* v = root.find(k); v != nullptr && v->isNumber()) (void)setParamByKey(k, static_cast<float>(v->numVal));
    for (int i = 0; i < 32; ++i)
    {
        char sk[16];
        std::snprintf(sk, sizeof(sk), "seqStep%d", i);
        if (const auto* v = root.find(sk); v != nullptr && v->isNumber())
            (void)setParamByKey(sk, static_cast<float>(v->numVal));
    }
    syncControlSeq();
    syncVoices();
    return true;
}

} // namespace abd::engines
