#pragma once

#include "DspEffects/DspOnePoleShelf.h"
#include "DspEffects/DspVirusPhaser.h"
#include "DspEffects/profiles/RolandSxxxFxProfile.h"

#include <array>
#include <cmath>

namespace
{

template <typename CheckFn>
inline void testDspEffectsExtraSmoke(CheckFn&& check)
{
    abd::dsp::OnePoleShelf shelf;
    shelf.reset();
    const float shelfOut = shelf.process(0.5f, 0.1f, 1.5f);
    check(std::isfinite(shelfOut), "OnePoleShelf produces finite sample");

    abd::dsp::DspVirusPhaser phaser;
    phaser.reset();
    std::array<float, 32> bufL {};
    std::array<float, 32> bufR {};
    bufL.fill(0.25f);
    bufR.fill(-0.25f);
    phaser.processStereoBlock(bufL.data(), bufR.data(), 32, 48000.0f, 4, 0.5f, 600.0f, 1.5f, 0.7f, 0.4f, 0.5f);
    check(std::isfinite(bufL[31]) && std::isfinite(bufR[31]), "DspVirusPhaser produces finite stereo block");

    check(abd::dsp::roland_sxxx_fx_detail::kReverbVariants[0].bossProgram == 3,
          "RolandSxxxFxProfile variant table is intact");
}

} // namespace
