#include <algorithm>
#include <cmath>
#include <cstring>
#include "LfoSyncApply.h"
#include "SynthEngine.h"

namespace ABD
{

void SynthEngine::readCommonSynthParams(const abd::synth::ParamReadContext &ctx, SynthVoice::VoiceParams &commonParams)
{
    auto getFloat = [&](const char *id) noexcept { return ctx.getFloat(ctx.userData, id, 0.0f); };
    auto getBool = [&](const char *id) noexcept { return ctx.getBool(ctx.userData, id); };
    auto getInt = [&](const char *id) noexcept { return ctx.getInt(ctx.userData, id); };

    // OSC 1
    commonParams.osc1SawEnable = getBool("osc1_saw_enable");
    commonParams.osc1PulseEnable = getBool("osc1_square_enable");
    commonParams.osc1PwmAmount = getFloat("osc1_pwm_amount");
    commonParams.osc1Range = getInt("osc1_range");
    commonParams.osc1PitchMod = getFloat("osc1_pitch_mod");
    commonParams.osc1PmSource = std::clamp(getInt("osc1_pm_source"), 0, 6);
    commonParams.osc1PwmSource = std::clamp(getInt("osc1_pwm_source"), 0, 5);
    commonParams.osc1PmMode = std::clamp(getInt("osc1_pm_mode"), 0, 1);
    commonParams.osc1LfoAftertouch = getFloat("osc1_lfo_aftertouch");
    commonParams.osc1LfoModwheel = getFloat("osc1_lfo_modwheel");

    // OSC 2
    commonParams.osc2Pitch = getFloat("osc2_pitch");
    commonParams.osc2ToneMod = getFloat("osc2_tone_mod");
    commonParams.osc2Level = getFloat("osc2_level");
    commonParams.osc2PitchMod = getFloat("osc2_pitch_mod");
    commonParams.osc2Range = getInt("osc2_range");
    commonParams.osc2PmSource = std::clamp(getInt("osc2_pm_source"), 0, 6);
    commonParams.osc2TpmSource = std::clamp(getInt("osc2_tpm_source"), 0, 5);
    commonParams.osc2AftertouchPitch = getFloat("osc2_aftertouch_pitch");
    commonParams.osc2ModwheelPitch = getFloat("osc2_modwheel_pitch");

    // Global/Noise/Sub
    commonParams.oscSync = getBool("osc_sync_enable");
    commonParams.noiseLevel = getFloat("noise_level");
    commonParams.subLevel = getFloat("sub_level");

    // VCF
    commonParams.vcfCutoff = getFloat("vcf_cutoff");
    commonParams.vcfResonance = getFloat("vcf_resonance");
    commonParams.vcfPoleMode = getInt("vcf_pole_mode");
    commonParams.vcfOversample = std::clamp(getInt("vcf_oversample"), 0, 2);
    commonParams.vcfModel = (engineConfig_.model == DeepMindModel::Dm12Hardware) ? 0 : std::clamp(getInt("vcf_model"), 0, 2);
    commonParams.vcfMoogSubMode = std::clamp(getInt("vcf_moog_submode"), 0, 2);
    commonParams.vcfKorgSubMode = std::clamp(getInt("vcf_korg_submode"), 0, 1);
    commonParams.vcfVoicingMode = getInt("vcf_voicing_mode");
    commonParams.vcfEnvDepth = getFloat("vcf_env_depth");
    commonParams.vcfEnvVel = getFloat("vcf_env_vel");
    commonParams.vcfLfoDepth = getFloat("vcf_lfo_depth");
    commonParams.vcfLfoSelect = getInt("vcf_lfo_select");
    commonParams.vcfEnvPolarity = getInt("vcf_env_polarity");
    commonParams.vcfKeyTrack = getFloat("vcf_key_tracking");
    commonParams.vcfPitchBend = getFloat("vcf_pitch_bend");
    commonParams.vcfAftertouchLfo = getFloat("vcf_aftertouch_lfo");
    commonParams.vcfModwheelLfo = getFloat("vcf_modwheel_lfo");

    // HPF (params con rango físico: cutoff 20-2000 Hz, bass boost gain 0.1-3.0)
    commonParams.hpfCutoff = getFloat("hpf_cutoff");
    commonParams.hpfBassBoost = getBool("hpf_boost_enable");
    commonParams.hpfBassBoostGain = getFloat("hpf_bass_boost_gain");

    // VCA
    commonParams.vcaLevel = getFloat("vca_level");
    commonParams.vcaMode = getInt("vca_mode");
    commonParams.vcaEnvDepth = getFloat("vca_env_depth");
    commonParams.vcaVelSens = getFloat("vca_vel_sens");

    // Analog Drift
    commonParams.voiceDrift = getFloat("voice_drift");
    commonParams.paramDrift = getFloat("param_drift");
    commonParams.driftRate = getFloat("drift_rate");

    // Trigger Mode, Key Reset, Pitch Bend Range & LFO Arp Sync
    commonParams.triggerMode = std::clamp(getInt("trigger_mode"), 0, 4);
    commonParams.oscKeyReset = getBool("osc_key_reset");
    commonParams.pitchBendUp = getFloat("pitch_bend_up");
    commonParams.pitchBendDown = getFloat("pitch_bend_down");
    commonParams.env1TriggerMode = std::clamp(getInt("env1_trigger_mode"), 0, 4);
    commonParams.env2TriggerMode = std::clamp(getInt("env2_trigger_mode"), 0, 4);
    commonParams.env3TriggerMode = std::clamp(getInt("env3_trigger_mode"), 0, 4);
    commonParams.lfo1ArpSync = getBool("lfo1_arp_sync");
    commonParams.lfo2ArpSync = getBool("lfo2_arp_sync");

    // Portamento / Glide
    globalPortamentoTime = getFloat("global_portamento");
    portaMode = std::clamp(getInt("porta_mode"), 0, 13);
    portaOscBal = getFloat("porta_osc_bal");
    commonParams.portaTime = globalPortamentoTime;
    commonParams.portaMode = portaMode;
    commonParams.portaOscBal = portaOscBal;
}

void SynthEngine::updateVoiceGlobalAndArpSeqParameters(const abd::synth::ParamReadContext &ctx,
                                                       const SynthVoice::VoiceParams &commonParams,
                                                       const LfoBlockSyncState &syncState)
{
    auto getFloat = [&](const char *id) noexcept { return ctx.getFloat(ctx.userData, id, 0.0f); };
    auto getBool = [&](const char *id) noexcept { return ctx.getBool(ctx.userData, id); };
    auto getInt = [&](const char *id) noexcept { return ctx.getInt(ctx.userData, id); };

    // Voice Mode y Unison
    voiceMode = std::clamp(getInt("voice_mode"), 0, 12);
    unisonDetuneBase = getFloat("unison_detune");
    unisonDetune = unisonDetuneBase;
    // En hardware DM12, byte 83 (VCA Pan Spread) es bipolar respecto a 128 (0.5 normalizado)
    vcaPanSpread = std::abs(getFloat("vca_pan_spread") - 0.5f) * 2.0f;

    // Chord Memory (`chord_key` no forma parte del registro del host)
    chordEnable = getBool("chord_enable");
    polyChordEnable = getBool("poly_chord_enable");
    chordType = std::clamp(getInt("chord_type"), 0, 7);

    if (!polyChordEnable)
    {
        polyChordNoteCount = 0;
        std::memset(polyChordHeldNotes, 0, sizeof(polyChordHeldNotes));
    }

    // Transpose & Global Tune
    transposeSemitones = (int) std::round(getFloat("transpose"));
    globalTuneCents = getFloat("global_tune");

    // Master Gain — permite boost hasta 2x
    globalVolume = std::clamp(getFloat("global_volume"), 0.0f, 2.0f);

    // Global HPF (post-VCA)
    globalHpfCutoffHz = commonParams.hpfCutoff;
    globalHpfBassBoost = commonParams.hpfBassBoost;
    globalHpfBassBoostGain = commonParams.hpfBassBoostGain;

    // Master Soft-Clip
    masterSoftclipBypass = getBool("master_softclip_bypass");
    masterSoftclipHeadroom = std::clamp(getFloat("master_softclip_headroom"), 0.0f, 1.0f);

    // ARP/SEQ (`arp_rate` en APVTS ya viene en BPM 20..275)
    const float internalBpm = std::max(20.0f, getFloat("arp_rate"));
    masterBpm = (hostBpm >= 20.0f && hostBpm <= 400.0f) ? hostBpm : internalBpm;

    static const float clockMultipliers[13] = {
        0.5f, 2.0f / 3.0f, 0.75f, 1.0f, 4.0f / 3.0f, 1.5f, 2.0f, 8.0f / 3.0f, 3.0f, 4.0f, 6.0f, 8.0f, 12.0f};
    const int arpClockDiv = std::clamp(getInt("arp_clock_divider"), 0, 12);
    arpClockHz = std::max((masterBpm / 60.0f) * clockMultipliers[arpClockDiv], 0.01f);

    arpGateBase = std::clamp(getFloat("arp_gate_time") / 255.0f, 0.0f, 1.0f);
    arpeggiator.setEnabled(getBool("arp_enable"));
    arpeggiator.setMode(getInt("arp_mode"));
    arpeggiator.setStepRateHz(arpClockHz);
    arpeggiator.setGate(arpGateBase);
    arpeggiator.setHold(getBool("arp_hold"));
    arpeggiator.setKeySync(getBool("arp_key_sync"));
    arpeggiator.setOctaves(getInt("arp_octave") + 1);
    arpeggiator.setSwing(std::clamp(getFloat("arp_swing") / 25.0f, 0.0f, 1.0f));
    arpeggiator.setPatternIndex(getInt("arp_pattern"));

    controlSequencer.setEnabled(getBool("seq_enable"));
    controlSequencer.setClockDivider(getInt("seq_clock"));
    controlSequencer.setLength(getInt("seq_length") + 2);
    controlSequencer.setSwing(std::clamp(getFloat("seq_swing") / 25.0f, 0.0f, 1.0f));
    controlSequencer.setKeyLoopMode(getInt("seq_key_loop"));
    controlSequencer.setSlewRate(std::clamp(getFloat("seq_slew_rate") / 255.0f, 0.0f, 1.0f));
    controlSequencer.setMasterBpm(masterBpm);

    static constexpr const char *kNombresPaso[32] = {
        "seq_step_1",  "seq_step_2",  "seq_step_3",  "seq_step_4",  "seq_step_5",  "seq_step_6",  "seq_step_7",
        "seq_step_8",  "seq_step_9",  "seq_step_10", "seq_step_11", "seq_step_12", "seq_step_13", "seq_step_14",
        "seq_step_15", "seq_step_16", "seq_step_17", "seq_step_18", "seq_step_19", "seq_step_20", "seq_step_21",
        "seq_step_22", "seq_step_23", "seq_step_24", "seq_step_25", "seq_step_26", "seq_step_27", "seq_step_28",
        "seq_step_29", "seq_step_30", "seq_step_31", "seq_step_32"};
    for (int p = 0; p < 32; ++p)
        controlSequencer.setStep(p + 1, getFloat(kNombresPaso[p]));

    notePriority = std::clamp(getInt("note_priority"), 0, 2);
    arpSyncActive = commonParams.lfo1ArpSync || commonParams.lfo2ArpSync;

    if (arpSyncActive)
    {
        globalLfo1ArpSyncHz = SynthEngine::lfoArpSyncHzFromRate(syncState.rawRate1, masterBpm);
        globalLfo2ArpSyncHz = SynthEngine::lfoArpSyncHzFromRate(syncState.rawRate2, masterBpm);
    }
    else
    {
        globalLfo1ArpSyncHz = 1.0f;
        globalLfo2ArpSyncHz = 1.0f;
    }

    // Propagar parámetros precalculados al LFO global y a las 12 voces
    lfo1ExtMode = syncState.extMode1;
    lfo2ExtMode = syncState.extMode2;
    lfo1TempoSync = syncState.tempoSync1;
    lfo2TempoSync = syncState.tempoSync2;
    lfo1KeySyncMode = syncState.keySyncMode1;
    lfo2KeySyncMode = syncState.keySyncMode2;
    lfo1Bipolar = !lfo1ExtMode || syncState.bipolar1;
    lfo2Bipolar = !lfo2ExtMode || syncState.bipolar2;
    applyLfoSyncConfig(globalLfo1, syncState, 1, masterBpm);
    applyLfoSyncConfig(globalLfo2, syncState, 2, masterBpm);

    for (int i = 0; i < kNumVoices; ++i)
    {
        voices[i].params = commonParams;
        voices[i].params.lfo1Shape =
            resolveEffectiveLfoShape(syncState.shape1, syncState.extMode1, syncState.pulse25_1);
        voices[i].params.lfo2Shape =
            resolveEffectiveLfoShape(syncState.shape2, syncState.extMode2, syncState.pulse25_2);
        voices[i].params.lfo1ExtMode = syncState.extMode1;
        voices[i].params.lfo2ExtMode = syncState.extMode2;
        voices[i].params.lfo1TempoSync = syncState.tempoSync1;
        voices[i].params.lfo2TempoSync = syncState.tempoSync2;
        voices[i].params.lfo1Bipolar = lfo1Bipolar;
        voices[i].params.lfo2Bipolar = lfo2Bipolar;
        voices[i].params.lfo1Depth = syncState.extMode1 ? syncState.depth1 : 1.0f;
        voices[i].params.lfo2Depth = syncState.extMode2 ? syncState.depth2 : 1.0f;
        voices[i].lfo1MonoMode = lfo1MonoMode;
        voices[i].lfo2MonoMode = lfo2MonoMode;
        voices[i].voicePanSpread = vcaPanSpread;
        voices[i].globalTuneCents = globalTuneCents;
        voices[i].arpClockHz = arpClockHz;
        voices[i].lfo1ArpSyncHz = globalLfo1ArpSyncHz;
        voices[i].lfo2ArpSyncHz = globalLfo2ArpSyncHz;

        voices[i].drift.setDriftParams(commonParams.voiceDrift, commonParams.paramDrift, commonParams.driftRate);

        if (syncState.envChanged[0])
        {
            voices[i].env1VCA.setParameters(
                lastEnvs[0].attSec, lastEnvs[0].decSec, lastEnvs[0].susLvl, lastEnvs[0].relSec);
            voices[i].env1VCA.setCurves(
                lastEnvs[0].attCurve, lastEnvs[0].decCurve, lastEnvs[0].susCurve, lastEnvs[0].relCurve);
        }
        if (syncState.envChanged[1])
        {
            voices[i].env2VCF.setParameters(
                lastEnvs[1].attSec, lastEnvs[1].decSec, lastEnvs[1].susLvl, lastEnvs[1].relSec);
            voices[i].env2VCF.setCurves(
                lastEnvs[1].attCurve, lastEnvs[1].decCurve, lastEnvs[1].susCurve, lastEnvs[1].relCurve);
        }
        if (syncState.envChanged[2])
        {
            voices[i].env3MOD.setParameters(
                lastEnvs[2].attSec, lastEnvs[2].decSec, lastEnvs[2].susLvl, lastEnvs[2].relSec);
            voices[i].env3MOD.setCurves(
                lastEnvs[2].attCurve, lastEnvs[2].decCurve, lastEnvs[2].susCurve, lastEnvs[2].relCurve);
        }

        applyLfoSyncConfig(voices[i].lfo1, syncState, 1, masterBpm);
        applyLfoSyncConfig(voices[i].lfo2, syncState, 2, masterBpm);
    }
}

}  // namespace ABD
