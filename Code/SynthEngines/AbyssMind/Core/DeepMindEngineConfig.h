#pragma once

#include <cstdint>

namespace ABD
{

enum class DeepMindModel : std::uint8_t
{
    Dm12Hardware = 1,
    AbyssMindPro = 2,
};

enum class DeepMindFxProfile : std::uint8_t
{
    Bypass = 0,
    ClassicLite = 1,
    FullRack = 2,
};

struct DeepMindEngineConfig
{
    DeepMindModel model { DeepMindModel::AbyssMindPro };
    DeepMindFxProfile fxProfile { DeepMindFxProfile::FullRack };
    int maxActiveVoices { 12 };
};

} // namespace ABD
