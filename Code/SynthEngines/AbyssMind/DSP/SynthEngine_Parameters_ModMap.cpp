#include "SynthEngine.h"

namespace ABD
{

// Traducción de índices oficiales del hardware / WebUI (MOD_SOURCES 0..22
// y FULL_MOD_DESTINATIONS 0..132 + extendidos >=133) a los enums internos.
ModSource SynthEngine::mapHwSourceToModSource(int hwSrc) noexcept
{
    switch (hwSrc)
    {
    case 0:
        return ModSource::kNone;
    case 1:
        return ModSource::kPitchBend;
    case 2:
        return ModSource::kModWheel;
    case 3:
        return ModSource::kFootController;
    case 4:
        return ModSource::kBreathController;
    case 5:
        return ModSource::kKeyPressure;
    case 6:
        return ModSource::kLFO1;
    case 7:
        return ModSource::kLFO2;
    case 8:
        return ModSource::kEnv1VCA;
    case 9:
        return ModSource::kEnv2VCF;
    case 10:
        return ModSource::kEnv3MOD;
    case 11:
        return ModSource::kNoteNumber;
    case 12:
        return ModSource::kVelocity;
    case 13:
        return ModSource::kControlSequencer;
    case 14:
        return ModSource::kLFO1Uni;
    case 15:
        return ModSource::kLFO2Uni;
    case 16:
        return ModSource::kLFO1Fade;
    case 17:
        return ModSource::kLFO2Fade;
    case 18:
        return ModSource::kVoiceNumber;
    case 19:
        return ModSource::kUniVoice;
    case 20:
        return ModSource::kCC_X;
    case 21:
        return ModSource::kCC_Y;
    case 22:
        return ModSource::kCC_Z;
    default:
        return ModSource::kNone;
    }
}

ModDestination SynthEngine::mapHwDestToModDestination(int hwDest) noexcept
{
    switch (hwDest)
    {
    case 0:
        return ModDestination::kNone;
    // LFO 1 & 2 (1-8)
    case 1:
        return ModDestination::kLfo1Rate;
    case 2:
        return ModDestination::kLfo1Delay;
    case 3:
        return ModDestination::kLfo1Slew;
    case 4:
        return ModDestination::kLfo1Shape;
    case 5:
        return ModDestination::kLfo2Rate;
    case 6:
        return ModDestination::kLfo2Delay;
    case 7:
        return ModDestination::kLfo2Slew;
    case 8:
        return ModDestination::kLfo2Shape;
    // OSC & Porta (9-16)
    case 9:
        return ModDestination::kOscBothPitch;
    case 10:
        return ModDestination::kOsc1Pitch;
    case 11:
        return ModDestination::kOsc2Pitch;
    case 12:
        return ModDestination::kOsc1PmDepth;
    case 13:
        return ModDestination::kOsc1SquareWidth;
    case 14:
        return ModDestination::kOsc2ToneMod;
    case 15:
        return ModDestination::kOsc2PmDepth;
    case 16:
        return ModDestination::kPortaTime;
    // VCF (17-20)
    case 17:
        return ModDestination::kFilterCutoff;
    case 18:
        return ModDestination::kFilterResonance;
    case 19:
        return ModDestination::kFilterEnvDepth;
    case 20:
        return ModDestination::kFilterLfoDepth;
    // Envelopes (21-55)
    case 21:
        return ModDestination::kAllEnvRates;
    case 22:
        return ModDestination::kAllAttack;
    case 23:
        return ModDestination::kAllDecay;
    case 24:
        return ModDestination::kAllSustain;
    case 25:
        return ModDestination::kAllRelease;
    case 26:
        return ModDestination::kEnv1Rates;
    case 27:
        return ModDestination::kEnv2Rates;
    case 28:
        return ModDestination::kEnv3Rates;
    case 29:
        return ModDestination::kEnv1Curves;
    case 30:
        return ModDestination::kEnv2Curves;
    case 31:
        return ModDestination::kEnv3Curves;
    case 32:
        return ModDestination::kEnv1Attack;
    case 33:
        return ModDestination::kEnv1Decay;
    case 34:
        return ModDestination::kEnv1Sustain;
    case 35:
        return ModDestination::kEnv1Release;
    case 36:
        return ModDestination::kEnv1AttackCurve;
    case 37:
        return ModDestination::kEnv1DecayCurve;
    case 38:
        return ModDestination::kEnv1SustainCurve;
    case 39:
        return ModDestination::kEnv1ReleaseCurve;
    case 40:
        return ModDestination::kEnv2Attack;
    case 41:
        return ModDestination::kEnv2Decay;
    case 42:
        return ModDestination::kEnv2Sustain;
    case 43:
        return ModDestination::kEnv2Release;
    case 44:
        return ModDestination::kEnv2AttackCurve;
    case 45:
        return ModDestination::kEnv2DecayCurve;
    case 46:
        return ModDestination::kEnv2SustainCurve;
    case 47:
        return ModDestination::kEnv2ReleaseCurve;
    case 48:
        return ModDestination::kEnv3Attack;
    case 49:
        return ModDestination::kEnv3Decay;
    case 50:
        return ModDestination::kEnv3Sustain;
    case 51:
        return ModDestination::kEnv3Release;
    case 52:
        return ModDestination::kEnv3AttackCurve;
    case 53:
        return ModDestination::kEnv3DecayCurve;
    case 54:
        return ModDestination::kEnv3SustainCurve;
    case 55:
        return ModDestination::kEnv3ReleaseCurve;
    // VCA & Common (56-77)
    case 56:
        return ModDestination::kAmpLevel;  // VCA All
    case 57:
        return ModDestination::kAmpLevelActive;  // VCA Active
    case 58:
        return ModDestination::kVcaEnvDepth;
    case 59:
        return ModDestination::kAmpPanSpread;
    case 60:
        return ModDestination::kAmpPan;
    case 61:
        return ModDestination::kOsc2Level;
    case 62:
        return ModDestination::kNoiseLevel;
    case 63:
        return ModDestination::kFilterHPFCutoff;
    case 64:
        return ModDestination::kUnisonDetune;
    case 65:
        return ModDestination::kOscDrift;
    case 66:
        return ModDestination::kParamDrift;
    case 67:
        return ModDestination::kDriftRate;
    case 68:
        return ModDestination::kArpGate;
    case 69:
        return ModDestination::kSeqSlew;
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
    case 77:
        return static_cast<ModDestination>((int) ModDestination::kModDepth1 + (hwDest - 70));
    // FX 1..4 Parameters (78-125) & Levels (126-129)
    default:
        if (hwDest >= 78 && hwDest <= 89)
            return ModDestination::kFx1Parameters;
        if (hwDest >= 90 && hwDest <= 101)
            return ModDestination::kFx2Parameters;
        if (hwDest >= 102 && hwDest <= 113)
            return ModDestination::kFx3Parameters;
        if (hwDest >= 114 && hwDest <= 125)
            return ModDestination::kFx4Parameters;
        if (hwDest == 126)
            return ModDestination::kFx1Level;
        if (hwDest == 127)
            return ModDestination::kFx2Level;
        if (hwDest == 128)
            return ModDestination::kFx3Level;
        if (hwDest == 129)
            return ModDestination::kFx4Level;
        if (hwDest == 133)
            return ModDestination::kOsc1Level;
        if (hwDest == 134)
            return ModDestination::kSubOscLevel;
        if (hwDest == 135)
            return ModDestination::kFilterKeyTrack;
        return ModDestination::kNone;
    }
}

}  // namespace ABD
