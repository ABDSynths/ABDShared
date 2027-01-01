#include "Sys8SoundEngine.h"

#include "SynthCore/MiniJsonParser.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <string_view>

namespace abd::engines
{

namespace
{
void appendEscaped(std::ostringstream& os, std::string_view s)
{
    for (const char c : s)
    {
        if (c == '\\') os << "\\\\";
        else if (c == '"') os << "\\\"";
        else if (c == '\n') os << "\\n";
        else if (c == '\r') os << "\\r";
        else os << c;
    }
}

int findSys8RegistryIndex(std::string_view key) noexcept
{
    const auto* p = ABDRSYS8::Registry::findParameterById(key);
    if (p != nullptr) return static_cast<int>(p->index);
    return ABDRSYS8::Registry::resolveAliasIndex(key);
}
} // namespace

bool Sys8SoundEngine::setParamByKey(std::string_view key, float value) noexcept
{
    if (!std::isfinite(value)) return false;

    const int idx = findSys8RegistryIndex(key);
    if (idx >= 0 && static_cast<std::size_t>(idx) < ABDRSYS8::Registry::kParameterCount)
    {
        const auto& spec = ABDRSYS8::Registry::kParameters[static_cast<std::size_t>(idx)];
        rawParams_[static_cast<std::size_t>(idx)] = std::clamp(value, spec.minValue, spec.maxValue);
        decodeBasePatchFromParams();
        syncModulatedPatch();
        return true;
    }

    if (key == "cutoffHz" || key == "p1.cutoffHz" || key == "tvf.cutoff")
        basePatch_.cutoffHz = std::clamp(value, 28.0f, 21712.0f);
    else if (key == "resonance" || key == "p1.resonance" || key == "tvf.resonance")
        basePatch_.res01 = std::clamp(value, 0.0f, 0.99f);
    else if (key == "p1.amp.t1Ms" || key == "tva.attack")
        basePatch_.ampAtkMs = std::clamp(value, 0.5f, 3316.5f);
    else if (key == "p1.amp.t2Ms" || key == "tva.decay")
        basePatch_.ampDecMs = std::clamp(value, 1.2f, 4359.8f);
    else if (key == "p1.amp.l2" || key == "p1.amp.l3" || key == "tva.sustain")
        basePatch_.ampSus01 = std::clamp(value, 0.0f, 1.0f);
    else if (key == "p1.amp.t4Ms" || key == "tva.release")
        basePatch_.ampRelMs = std::clamp(value, 1.0f, 4411.8f);
    else if (key == "coarse" || key == "p1.coarse")
        basePatch_.transposeSt = std::clamp(static_cast<int>(std::lround(value)), -24, 24);
    else if (key == "fine" || key == "p1.fine")
        basePatch_.partFineCents = std::clamp(value, -100.0f, 100.0f);
    else if (key == "tuningA4")
        basePatch_.masterTuneHz = std::clamp(value, 430.0f, 450.0f);
    else if (key == "porta.enabled" || key == "portaSwitch")
        basePatch_.legato = (value >= 0.5f);
    else if (key == "porta.timeMs" || key == "slide" || key == "glide")
        basePatch_.portamentoMs = std::clamp(value, 0.0f, 1535.0f);
    else if (key == "lfo1.rate")
        basePatch_.lfoRateHz = std::clamp(value, 0.05f, 124.1f);
    else if (key == "lfo1.depth")
        basePatch_.lfoFilter = std::clamp(value, -1.0f, 1.0f);
    else if (key == "p1.level")
        basePatch_.ampLevel = std::clamp(value, 0.0f, 1.0f);
    else if (key == "p1.pan")
        basePatch_.pan01 = std::clamp(value * 0.5f + 0.5f, 0.0f, 1.0f);
    else
        return false;

    syncModulatedPatch();
    return true;
}

bool Sys8SoundEngine::getParamByKey(std::string_view key, float& outValue) const noexcept
{
    const int idx = findSys8RegistryIndex(key);
    if (idx >= 0 && static_cast<std::size_t>(idx) < ABDRSYS8::Registry::kParameterCount)
    {
        outValue = rawParams_[static_cast<std::size_t>(idx)];
        return true;
    }

    if (key == "cutoffHz" || key == "p1.cutoffHz" || key == "tvf.cutoff")
        outValue = basePatch_.cutoffHz;
    else if (key == "resonance" || key == "p1.resonance" || key == "tvf.resonance")
        outValue = basePatch_.res01;
    else if (key == "p1.amp.t1Ms" || key == "tva.attack")
        outValue = basePatch_.ampAtkMs;
    else if (key == "p1.amp.t2Ms" || key == "tva.decay")
        outValue = basePatch_.ampDecMs;
    else if (key == "p1.amp.l2" || key == "p1.amp.l3" || key == "tva.sustain")
        outValue = basePatch_.ampSus01;
    else if (key == "p1.amp.t4Ms" || key == "tva.release")
        outValue = basePatch_.ampRelMs;
    else if (key == "coarse" || key == "p1.coarse")
        outValue = static_cast<float>(basePatch_.transposeSt);
    else if (key == "fine" || key == "p1.fine")
        outValue = basePatch_.partFineCents;
    else if (key == "tuningA4")
        outValue = basePatch_.masterTuneHz;
    else if (key == "porta.enabled" || key == "portaSwitch")
        outValue = basePatch_.legato ? 1.0f : 0.0f;
    else if (key == "porta.timeMs" || key == "slide" || key == "glide")
        outValue = basePatch_.portamentoMs;
    else if (key == "lfo1.rate")
        outValue = basePatch_.lfoRateHz;
    else if (key == "lfo1.depth")
        outValue = basePatch_.lfoFilter;
    else if (key == "p1.level")
        outValue = basePatch_.ampLevel;
    else if (key == "p1.pan")
        outValue = (basePatch_.pan01 - 0.5f) * 2.0f;
    else
        return false;

    return true;
}

std::string Sys8SoundEngine::serializeStateJson() const
{
    std::ostringstream os;
    os << "{\"version\":2,\"schemaVersion\":2,\"domain\":\"wire\",\"typeId\":\"sys8_synth\",\"presetName\":\"";
    appendEscaped(os, presetName_.data());
    os << "\",\"params\":{";
    for (std::size_t i = 0; i < ABDRSYS8::Registry::kParameterCount; ++i)
    {
        if (i > 0u) os << ',';
        os << '"' << ABDRSYS8::Registry::kParameters[i].id << "\":" << rawParams_[i];
    }
    os << "}}";
    return os.str();
}

bool Sys8SoundEngine::deserializeStateJson(std::string_view jsonText)
{
    abd::synth::json::JsonValue root;
    abd::synth::json::Parser parser(jsonText);
    if (!parser.parse(root) || !root.isObject()) return false;

    const std::string t = root.getString("typeId", "sys8_synth");
    if (!t.empty() && t != "sys8_synth") return false;

    const std::string name = root.getString("presetName", "");
    if (!name.empty()) updatePresetNameBuffer(name);

    const auto* params = root.find("params");
    const auto* srcObj = (params && params->isObject()) ? params : &root;
    for (const auto& kv : srcObj->objVal)
    {
        const int idx = findSys8RegistryIndex(kv.first);
        if (idx < 0 || static_cast<std::size_t>(idx) >= ABDRSYS8::Registry::kParameterCount) continue;
        const auto& spec = ABDRSYS8::Registry::kParameters[static_cast<std::size_t>(idx)];
        if (kv.second.isNumber())
            rawParams_[static_cast<std::size_t>(idx)] = std::clamp(static_cast<float>(kv.second.numVal), spec.minValue, spec.maxValue);
        else if (kv.second.isBool())
            rawParams_[static_cast<std::size_t>(idx)] = std::clamp(kv.second.boolVal ? 1.0f : 0.0f, spec.minValue, spec.maxValue);
    }
    decodeBasePatchFromParams();
    syncModulatedPatch();
    return true;
}

} // namespace abd::engines
