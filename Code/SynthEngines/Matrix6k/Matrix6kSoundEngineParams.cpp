#include "Matrix6kSoundEngine.h"

#include <algorithm>
#include <cmath>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>

#include "Matrix6kParamMap.h"
#include "SynthCore/MiniJsonParser.h"

namespace abd::engines
{
namespace
{
using namespace abd::matrix6k::dsp;

void appendEscaped(std::ostringstream& os, std::string_view s)
{
    for (const char c : s)
    {
        if (c == '\\') os << "\\\\";
        else if (c == '"') os << "\\\"";
        else if (c == '\n') os << "\\n";
        else os << c;
    }
}
} // namespace

bool Matrix6kSoundEngine::setParamByKey(std::string_view key, float value) noexcept
{
    if (!std::isfinite(value)) return false;
    auto& p = basePatch_;

    if (setIndexedModParam(p, key, value)) { syncModulatedPatch(); return true; }
    if (const int fIdx = findFixedModIndex(key); fIdx >= 0)
    {
        p.fixedMods[static_cast<std::size_t>(fIdx)] = detail::clampInt(value, -63, 63);
        syncModulatedPatch();
        return true;
    }

    if (key == "master_volume") p.masterVolume = std::clamp(value, 0.0f, 1.25f);
    else if (key == "master_pan") p.masterPan = std::clamp(value, -1.0f, 1.0f);
    else if (key == "master_tune") p.masterTuneCents = std::clamp(value, -100.0f, 100.0f);
    else if (key == "stereo_spread") p.stereoSpread = std::clamp(value, 0.0f, 1.0f);
    else if (key == "voice_count") p.voiceCount = detail::clampInt(value, 0, 1);
    else if (key == "keyboard_mode" || key == "keyboardMode") p.keyboardMode = detail::clampInt(value, 0, 3);
    else if (key == "porta_rate") p.portaRate = detail::clampInt(value, 0, 63);
    else if (key == "lag_mode") p.lagMode = detail::clampInt(value, 0, 3);
    else if (key == "legato") p.legato = (value >= 0.5f);
    else if (key == "bend_range") p.bendRangeSemitones = detail::clampInt(value, 0, 24);
    else if (key == "vib_speed") p.vibratoSpeed = detail::clampInt(value, 0, 63);
    else if (key == "vib_wave") p.vibratoWave = detail::clampInt(value, 0, 5);
    else if (key == "vib_amp") p.vibratoAmp = detail::clampInt(value, 0, 63);
    else if (key == "vib_mod_wheel") p.vibratoModWheel = detail::clampInt(value, 0, 63);
    else if (key == "dco1_freq") p.dco1Freq = detail::clampInt(value, 0, 63);
    else if (key == "dco1_shape") p.dco1Shape = detail::clampInt(value, 0, 63);
    else if (key == "dco1_pw") p.dco1Pw = detail::clampInt(value, 0, 63);
    else if (key == "dco1_waves") p.dco1Waves = detail::clampInt(value, 0, 3);
    else if (key == "dco1_levers") p.dco1Levers = detail::clampInt(value, 0, 3);
    else if (key == "dco1_porta") p.dco1Porta = (value >= 0.5f);
    else if (key == "dco1_click") p.dco1Click = (value >= 0.5f);
    else if (key == "sync_mode") p.syncMode = detail::clampInt(value, 0, 3);
    else if (key == "dco2_freq") p.dco2Freq = detail::clampInt(value, 0, 63);
    else if (key == "dco2_detune") p.dco2Detune = detail::clampInt(value, -31, 31);
    else if (key == "dco2_shape") p.dco2Shape = detail::clampInt(value, 0, 63);
    else if (key == "dco2_pw") p.dco2Pw = detail::clampInt(value, 0, 63);
    else if (key == "dco2_waves") p.dco2Waves = detail::clampInt(value, 0, 7);
    else if (key == "dco2_levers") p.dco2Levers = detail::clampInt(value, 0, 3);
    else if (key == "dco2_keyb") p.dco2Keyb = detail::clampInt(value, 0, 3);
    else if (key == "dco2_click") p.dco2Click = (value >= 0.5f);
    else if (key == "dco_mix") p.dcoMix = detail::clampInt(value, 0, 63);
    else if (key == "vcf_freq") p.vcfFreq = detail::clampInt(value, 0, 127);
    else if (key == "vcf_res") p.vcfRes = detail::clampInt(value, 0, 63);
    else if (key == "vcf_keyb") p.vcfKeyb = detail::clampInt(value, 0, 3);
    else if (key == "vcf_levers") p.vcfLevers = detail::clampInt(value, 0, 3);
    else if (key == "vcf_fm") p.vcfFm = detail::clampInt(value, 0, 63);
    else if (key == "vca1_level") p.vca1Level = detail::clampInt(value, 0, 63);
    else if (key == "track_source") p.trackSource = detail::clampInt(value, 0, 20);
    else if (key == "track_pt1") p.trackPoints[0] = detail::clampInt(value, 0, 63);
    else if (key == "track_pt2") p.trackPoints[1] = detail::clampInt(value, 0, 63);
    else if (key == "track_pt3") p.trackPoints[2] = detail::clampInt(value, 0, 63);
    else if (key == "track_pt4") p.trackPoints[3] = detail::clampInt(value, 0, 63);
    else if (key == "track_pt5") p.trackPoints[4] = detail::clampInt(value, 0, 63);
    else if (key == "ramp1_rate") p.ramp[0].rate = detail::clampInt(value, 0, 63);
    else if (key == "ramp1_mode") p.ramp[0].mode = detail::clampInt(value, 0, 3);
    else if (key == "ramp2_rate") p.ramp[1].rate = detail::clampInt(value, 0, 63);
    else if (key == "ramp2_mode") p.ramp[1].mode = detail::clampInt(value, 0, 3);
    // Physical host aliases (ABDMCX0X)
    else if (key == "cutoffHz" || key == "p1.cutoffHz" || key == "tvf.cutoff")
        p.vcfFreq = detail::clampInt(12.0f * std::log2(std::clamp(value, 12.5f, 20000.0f) / 12.5f), 0, 127);
    else if (key == "resonance" || key == "p1.resonance" || key == "tvf.resonance")
        p.vcfRes = detail::clampInt(std::clamp(value, 0.0f, 1.0f) * 63.0f, 0, 63);
    else if (key == "p1.amp.t1Ms" || key == "tva.attack")
        p.env[1].attack = detail::clampInt(std::clamp(value, 1.2f, 12000.0f) / 12000.0f * 63.0f, 0, 63);
    else if (key == "p1.amp.t2Ms" || key == "tva.decay")
        p.env[1].decay = detail::clampInt(std::clamp(value, 2.0f, 14000.0f) / 14000.0f * 63.0f, 0, 63);
    else if (key == "p1.amp.l2" || key == "p1.amp.l3" || key == "tva.sustain")
        p.env[1].sustain = detail::clampInt(std::clamp(value, 0.0f, 1.0f) * 63.0f, 0, 63);
    else if (key == "p1.amp.t4Ms" || key == "tva.release")
        p.env[1].release = detail::clampInt(std::clamp(value, 2.0f, 16000.0f) / 16000.0f * 63.0f, 0, 63);
    else if (key == "coarse" || key == "p1.coarse") p.dco1Freq = detail::clampInt(24.0f + value, 0, 63);
    else if (key == "fine" || key == "p1.fine") p.dco2Detune = detail::clampInt(value * 0.31f, -31, 31);
    else if (key == "tuningA4") p.masterTuneCents = std::clamp(1200.0f * std::log2(std::clamp(value, 400.0f, 480.0f) / 440.0f), -100.0f, 100.0f);
    else if (key == "porta.enabled" || key == "portaSwitch") p.dco1Porta = (value >= 0.5f);
    else if (key == "porta.timeMs" || key == "slide" || key == "glide") p.portaRate = detail::clampInt(std::clamp(value, 0.0f, 5000.0f) / 5000.0f * 63.0f, 0, 63);
    else if (key == "lfo1.rate") p.lfo[0].speed = detail::clampInt(std::log2(std::clamp(value, 0.08f, 25.0f) / 0.08f) / 8.3f * 63.0f, 0, 63);
    else if (key == "lfo1.depth") p.lfo[0].amplitude = detail::clampInt(std::clamp(value, 0.0f, 1.0f) * 63.0f, 0, 63);
    else if (key == "p1.level") p.masterVolume = std::clamp(value, 0.0f, 1.25f);
    else if (key == "p1.pan") p.masterPan = std::clamp(value, -1.0f, 1.0f);
    else return false;

    syncModulatedPatch();
    return true;
}

bool Matrix6kSoundEngine::getParamByKey(std::string_view key, float& outValue) const noexcept
{
    const auto& p = basePatch_;
    if (getIndexedModParam(p, key, outValue)) return true;
    if (const int fIdx = findFixedModIndex(key); fIdx >= 0) { outValue = static_cast<float>(p.fixedMods[static_cast<std::size_t>(fIdx)]); return true; }

    if (key == "master_volume") outValue = p.masterVolume;
    else if (key == "master_pan") outValue = p.masterPan;
    else if (key == "master_tune") outValue = p.masterTuneCents;
    else if (key == "stereo_spread") outValue = p.stereoSpread;
    else if (key == "voice_count") outValue = static_cast<float>(p.voiceCount);
    else if (key == "keyboard_mode" || key == "keyboardMode") outValue = static_cast<float>(p.keyboardMode);
    else if (key == "porta_rate") outValue = static_cast<float>(p.portaRate);
    else if (key == "lag_mode") outValue = static_cast<float>(p.lagMode);
    else if (key == "legato") outValue = p.legato ? 1.0f : 0.0f;
    else if (key == "bend_range") outValue = static_cast<float>(p.bendRangeSemitones);
    else if (key == "vib_speed") outValue = static_cast<float>(p.vibratoSpeed);
    else if (key == "vib_wave") outValue = static_cast<float>(p.vibratoWave);
    else if (key == "vib_amp") outValue = static_cast<float>(p.vibratoAmp);
    else if (key == "vib_mod_wheel") outValue = static_cast<float>(p.vibratoModWheel);
    else if (key == "dco1_freq") outValue = static_cast<float>(p.dco1Freq);
    else if (key == "dco1_shape") outValue = static_cast<float>(p.dco1Shape);
    else if (key == "dco1_pw") outValue = static_cast<float>(p.dco1Pw);
    else if (key == "dco1_waves") outValue = static_cast<float>(p.dco1Waves);
    else if (key == "dco1_levers") outValue = static_cast<float>(p.dco1Levers);
    else if (key == "dco1_porta") outValue = p.dco1Porta ? 1.0f : 0.0f;
    else if (key == "dco1_click") outValue = p.dco1Click ? 1.0f : 0.0f;
    else if (key == "sync_mode") outValue = static_cast<float>(p.syncMode);
    else if (key == "dco2_freq") outValue = static_cast<float>(p.dco2Freq);
    else if (key == "dco2_detune") outValue = static_cast<float>(p.dco2Detune);
    else if (key == "dco2_shape") outValue = static_cast<float>(p.dco2Shape);
    else if (key == "dco2_pw") outValue = static_cast<float>(p.dco2Pw);
    else if (key == "dco2_waves") outValue = static_cast<float>(p.dco2Waves);
    else if (key == "dco2_levers") outValue = static_cast<float>(p.dco2Levers);
    else if (key == "dco2_keyb") outValue = static_cast<float>(p.dco2Keyb);
    else if (key == "dco2_click") outValue = p.dco2Click ? 1.0f : 0.0f;
    else if (key == "dco_mix") outValue = static_cast<float>(p.dcoMix);
    else if (key == "vcf_freq") outValue = static_cast<float>(p.vcfFreq);
    else if (key == "vcf_res") outValue = static_cast<float>(p.vcfRes);
    else if (key == "vcf_keyb") outValue = static_cast<float>(p.vcfKeyb);
    else if (key == "vcf_levers") outValue = static_cast<float>(p.vcfLevers);
    else if (key == "vcf_fm") outValue = static_cast<float>(p.vcfFm);
    else if (key == "vca1_level") outValue = static_cast<float>(p.vca1Level);
    else if (key == "track_source") outValue = static_cast<float>(p.trackSource);
    else if (key == "track_pt1") outValue = static_cast<float>(p.trackPoints[0]);
    else if (key == "track_pt2") outValue = static_cast<float>(p.trackPoints[1]);
    else if (key == "track_pt3") outValue = static_cast<float>(p.trackPoints[2]);
    else if (key == "track_pt4") outValue = static_cast<float>(p.trackPoints[3]);
    else if (key == "track_pt5") outValue = static_cast<float>(p.trackPoints[4]);
    else if (key == "ramp1_rate") outValue = static_cast<float>(p.ramp[0].rate);
    else if (key == "ramp1_mode") outValue = static_cast<float>(p.ramp[0].mode);
    else if (key == "ramp2_rate") outValue = static_cast<float>(p.ramp[1].rate);
    else if (key == "ramp2_mode") outValue = static_cast<float>(p.ramp[1].mode);
    else if (key == "cutoffHz" || key == "p1.cutoffHz" || key == "tvf.cutoff")
        outValue = 12.5f * std::exp2(static_cast<float>(p.vcfFreq) / 12.0f);
    else if (key == "resonance" || key == "p1.resonance" || key == "tvf.resonance")
        outValue = static_cast<float>(p.vcfRes) / 63.0f;
    else if (key == "p1.level") outValue = p.masterVolume;
    else if (key == "p1.pan") outValue = p.masterPan;
    else return false;

    return true;
}

std::string Matrix6kSoundEngine::serializeStateJson() const
{
    std::ostringstream os;
    os.imbue(std::locale::classic());
    const auto& p = basePatch_;
    os << "{\"engineTypeId\":\"matrix6k_synth\",\"presetName\":\"";
    appendEscaped(os, presetName_.data());
    os << "\",\"params\":{";
    static constexpr const char* kScalarKeys[] = {
        "master_volume","master_pan","master_tune","stereo_spread","voice_count","keyboard_mode",
        "porta_rate","lag_mode","legato","bend_range","vib_speed","vib_wave","vib_amp","vib_mod_wheel",
        "dco1_freq","dco1_shape","dco1_pw","dco1_waves","dco1_levers","dco1_porta","dco1_click","sync_mode",
        "dco2_freq","dco2_detune","dco2_shape","dco2_pw","dco2_waves","dco2_levers","dco2_keyb","dco2_click","dco_mix",
        "vcf_freq","vcf_res","vcf_keyb","vcf_levers","vcf_fm","vca1_level",
        "track_source","track_pt1","track_pt2","track_pt3","track_pt4","track_pt5",
        "ramp1_rate","ramp1_mode","ramp2_rate","ramp2_mode",
        "fix_dco1_lfo1","fix_dco1_pw_lfo2","fix_dco2_lfo1","fix_dco2_pw_lfo2","fix_vcf_env1","fix_vcf_press",
        "fix_vca1_vel","fix_vca2_env2","fix_env1_vel","fix_env2_vel","fix_env3_vel","fix_lfo1_ramp1",
        "fix_lfo2_ramp2","fix_porta_vel","fix_fm_env3","fix_fm_press","fix_lfo1_spd_press","fix_lfo2_spd_keyb"
    };
    bool first = true;
    auto emit = [&](std::string_view k) {
        float v = 0.0f;
        if (!getParamByKey(k, v)) return;
        if (!first) os << ',';
        first = false;
        os << '"' << k << "\":" << v;
    };
    for (const char* k : kScalarKeys) emit(k);
    for (int i = 1; i <= 2; ++i)
        for (const char* s : { "speed","trigger","lag","wave","retrigger","sample_src","amp" })
            emit("lfo" + std::to_string(i) + "_" + s);
    for (int i = 1; i <= 3; ++i)
        for (const char* s : { "trigger","delay","attack","decay","sustain","release","amp","lfo_trig","mode" })
            emit("env" + std::to_string(i) + "_" + s);
    for (int i = 0; i < 10; ++i)
        for (const char* s : { "src","amt","dst" })
            emit("mod" + std::to_string(i) + "_" + s);
    os << "}}";
    return os.str();
}

bool Matrix6kSoundEngine::deserializeStateJson(std::string_view jsonText)
{
    abd::synth::json::JsonValue root;
    if (!abd::synth::json::parseJson(jsonText, root) || !root.isObject()) return false;
    if (const auto* pn = root.find("presetName"); pn && pn->isString() && !pn->strVal.empty())
        updatePresetNameBuffer(pn->strVal);
    const auto* params = root.find("params");
    if (params && params->isObject())
    {
        for (const auto& [k, v] : params->objVal)
        {
            if (v.isNumber()) (void)setParamByKey(k, static_cast<float>(v.numVal));
            else if (v.isBool()) (void)setParamByKey(k, v.boolVal ? 1.0f : 0.0f);
        }
    }
    syncModulatedPatch();
    return true;
}

} // namespace abd::engines
