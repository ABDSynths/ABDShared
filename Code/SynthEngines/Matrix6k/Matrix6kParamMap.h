#pragma once
/**
 * @file Matrix6kParamMap.h
 * @brief Clean-room parameter key <-> Matrix6kPatch field mapping.
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

#include "Matrix6kPatch.h"

namespace abd::matrix6k::dsp
{

namespace detail
{
inline int clampInt(float v, int lo, int hi) noexcept
{
    return std::clamp(static_cast<int>(std::lround(v)), lo, hi);
}
} // namespace detail

inline bool setIndexedModParam(Matrix6kPatch& p, std::string_view key, float value) noexcept
{
    if (key.size() >= 7 && key.substr(0, 3) == "mod" && key[3] >= '0' && key[3] <= '9' && key[4] == '_')
    {
        const int idx = key[3] - '0';
        const auto sub = key.substr(5);
        if (sub == "src") { p.matrix[idx].source = detail::clampInt(value, 0, 20); return true; }
        if (sub == "amt") { p.matrix[idx].amount = detail::clampInt(value, -63, 63); return true; }
        if (sub == "dst") { p.matrix[idx].destination = detail::clampInt(value, 0, 32); return true; }
    }
    if (key.size() >= 5 && key.substr(0, 3) == "lfo" && (key[3] == '1' || key[3] == '2') && key[4] == '_')
    {
        auto& l = p.lfo[key[3] - '1'];
        const auto sub = key.substr(5);
        if (sub == "speed") { l.speed = detail::clampInt(value, 0, 63); return true; }
        if (sub == "trigger") { l.trigger = detail::clampInt(value, 0, 3); return true; }
        if (sub == "lag") { l.lag = (value >= 0.5f); return true; }
        if (sub == "wave") { l.wave = detail::clampInt(value, 0, 6); return true; }
        if (sub == "retrigger") { l.retrigger = detail::clampInt(value, 0, 31); return true; }
        if (sub == "sample_src") { l.sampleSource = detail::clampInt(value, 0, 20); return true; }
        if (sub == "amp") { l.amplitude = detail::clampInt(value, 0, 63); return true; }
    }
    if (key.size() >= 5 && key.substr(0, 3) == "env" && (key[3] >= '1' && key[3] <= '3') && key[4] == '_')
    {
        auto& e = p.env[key[3] - '1'];
        const auto sub = key.substr(5);
        if (sub == "trigger") { e.trigger = detail::clampInt(value, 0, 7); return true; }
        if (sub == "delay") { e.delay = detail::clampInt(value, 0, 63); return true; }
        if (sub == "attack") { e.attack = detail::clampInt(value, 0, 63); return true; }
        if (sub == "decay") { e.decay = detail::clampInt(value, 0, 63); return true; }
        if (sub == "sustain") { e.sustain = detail::clampInt(value, 0, 63); return true; }
        if (sub == "release") { e.release = detail::clampInt(value, 0, 63); return true; }
        if (sub == "amp") { e.amplitude = detail::clampInt(value, 0, 63); return true; }
        if (sub == "lfo_trig") { e.lfoTrigger = detail::clampInt(value, 0, 3); return true; }
        if (sub == "mode") { e.mode = detail::clampInt(value, 0, 3); return true; }
    }
    return false;
}

inline bool getIndexedModParam(const Matrix6kPatch& p, std::string_view key, float& out) noexcept
{
    if (key.size() >= 7 && key.substr(0, 3) == "mod" && key[3] >= '0' && key[3] <= '9' && key[4] == '_')
    {
        const int idx = key[3] - '0';
        const auto sub = key.substr(5);
        if (sub == "src") { out = static_cast<float>(p.matrix[idx].source); return true; }
        if (sub == "amt") { out = static_cast<float>(p.matrix[idx].amount); return true; }
        if (sub == "dst") { out = static_cast<float>(p.matrix[idx].destination); return true; }
    }
    if (key.size() >= 5 && key.substr(0, 3) == "lfo" && (key[3] == '1' || key[3] == '2') && key[4] == '_')
    {
        const auto& l = p.lfo[key[3] - '1'];
        const auto sub = key.substr(5);
        if (sub == "speed") { out = static_cast<float>(l.speed); return true; }
        if (sub == "trigger") { out = static_cast<float>(l.trigger); return true; }
        if (sub == "lag") { out = l.lag ? 1.0f : 0.0f; return true; }
        if (sub == "wave") { out = static_cast<float>(l.wave); return true; }
        if (sub == "retrigger") { out = static_cast<float>(l.retrigger); return true; }
        if (sub == "sample_src") { out = static_cast<float>(l.sampleSource); return true; }
        if (sub == "amp") { out = static_cast<float>(l.amplitude); return true; }
    }
    if (key.size() >= 5 && key.substr(0, 3) == "env" && (key[3] >= '1' && key[3] <= '3') && key[4] == '_')
    {
        const auto& e = p.env[key[3] - '1'];
        const auto sub = key.substr(5);
        if (sub == "trigger") { out = static_cast<float>(e.trigger); return true; }
        if (sub == "delay") { out = static_cast<float>(e.delay); return true; }
        if (sub == "attack") { out = static_cast<float>(e.attack); return true; }
        if (sub == "decay") { out = static_cast<float>(e.decay); return true; }
        if (sub == "sustain") { out = static_cast<float>(e.sustain); return true; }
        if (sub == "release") { out = static_cast<float>(e.release); return true; }
        if (sub == "amp") { out = static_cast<float>(e.amplitude); return true; }
        if (sub == "lfo_trig") { out = static_cast<float>(e.lfoTrigger); return true; }
        if (sub == "mode") { out = static_cast<float>(e.mode); return true; }
    }
    return false;
}

inline int findFixedModIndex(std::string_view key) noexcept
{
    static constexpr std::array<std::string_view, kFixedModCount> kFixedKeys {
        "fix_dco1_lfo1", "fix_dco1_pw_lfo2", "fix_dco2_lfo1", "fix_dco2_pw_lfo2",
        "fix_vcf_env1", "fix_vcf_press", "fix_vca1_vel", "fix_vca2_env2",
        "fix_env1_vel", "fix_env2_vel", "fix_env3_vel", "fix_lfo1_ramp1",
        "fix_lfo2_ramp2", "fix_porta_vel", "fix_fm_env3", "fix_fm_press",
        "fix_lfo1_spd_press", "fix_lfo2_spd_keyb"
    };
    for (int i = 0; i < kFixedModCount; ++i)
        if (kFixedKeys[static_cast<std::size_t>(i)] == key) return i;
    return -1;
}

} // namespace abd::matrix6k::dsp
