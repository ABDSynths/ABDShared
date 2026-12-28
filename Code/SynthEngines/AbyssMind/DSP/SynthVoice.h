#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include "DmDSPHelpers.h"
#include "DmDriftEngine.h"
#include "DmEnvelope.h"
#include "Filter.h"
#include "DmLFO.h"
#include "ModulationMatrix.h"
#include "OSC1.h"
#include "OSC2.h"
#include "SynthVoice_Types.h"
#include "DmKorgMS20VCF.h"
#include "DmMoogLadderVCF.h"
#include "../Core/CalibrationSpec.h"
#include "Core/DiagnosticSnapshots.h"

namespace ABD
{
/**
 * SynthVoice representa una sola voz del sintetizador DeepMind (monofónica/polifónica).
 * Administra sus propios generadores de sonido, moduladores y filtros.
 */
class SynthVoice
{
  public:
    using FilterCalibrationParams = SynthVoiceFilterCalibrationParams;
    using VoiceParams = SynthVoiceParams;

    SynthVoice();
    ~SynthVoice() = default;

    void prepare(double sampleRate);
    void initializeVoicePersonality(int voiceSlotIndex);
    void startNote(int midiNoteNumber, float velocity, float voiceIndexNormalized);
    void stopNote(bool force = false);

    bool isActive() const { return env1VCA.isActive(); }
    int getMidiNote() const { return currentMidiNote; }
    int getRootNote() const { return rootNoteTriggered; }
    void setRootNote(int note) { rootNoteTriggered = note; }
    bool isReleasing() const { return env1VCA.getCurrentStage() == Envelope::Stage::kRelease; }
    float getVcaEnvelopeLevel() const { return env1VCA.getCurrentLevel(); }
    float getVelocity() const noexcept { return noteVelocity; }
    float getVoiceIndexNormalized() const noexcept { return voiceIndex; }
    float getEnv1Level() const noexcept { return env1VCA.getCurrentLevel(); }
    float getEnv2Level() const noexcept { return env2VCF.getCurrentLevel(); }
    float getEnv3Level() const noexcept { return env3MOD.getCurrentLevel(); }

    void setCalibration(const CalibrationSpec *cal) { calibration = cal; }
    void setExternalModulation(ModSource source, float value);

    // Configurar modo Mono/Spread para LFOs (0=Poly, ~0.004=Mono, 0.008-1.0=Spread)
    float lfo1MonoMode = 0.0f;
    float lfo2MonoMode = 0.0f;
    float globalTuneCents = 0.0f;

    // Unison stacking — set before startNote()
    float unisonDetuneSemitones = 0.0f;
    float unisonPanPosition = 0.5f;
    float voicePanSpread = 0.0f;

    // Portamento / Glide state
    float currentPortaPitch = 0.0f;
    float targetPortaPitch = 0.0f;
    float portaBasePitch = 0.0f;
    bool portaActive = false;

    // Hard Sync state
    abd::synth::PhaseReal prevOsc1Phase = static_cast<abd::synth::PhaseReal>(0.0);

    // LFO trigger mode state (zero-crossing detection for envelope retrigger)
    float prevLfo1Sample = 0.0f;
    float prevLfo2Sample = 0.0f;

    // Arpeggiator clock frequency & LFO Arp Sync rates (Clock Divide tabla HW)
    float arpClockHz = 1.0f;
    float lfo1ArpSyncHz = 1.0f;
    float lfo2ArpSyncHz = 1.0f;

    // Instantaneous modulated values (updated every sample in processSample)
    float lastModOsc1DetuneSemitones = 0.0f;
    float lastModOsc2DetuneSemitones = 0.0f;
    float lastModPan = 0.5f;
    float lastModVcfCutoffHz = 1000.0f;

    // Procesamiento de un bloque de audio
    void process(float *outL,
                 float *outR,
                 int startSample,
                 int numSamples,
                 const ModulationMatrix &matrix,
                 const float *globalLfo1Buffer = nullptr,
                 const float *globalLfo2Buffer = nullptr,
                 float engineLfo1MonoMode = -1.0f,
                 float engineLfo2MonoMode = -1.0f,
                 const float *controlSeqBuffer = nullptr,
                 const uint8_t *controlSeqTriggerBuffer = nullptr);

    VoiceDiagnosticSnapshot getDiagnosticSnapshot(int voiceIndex) const;
    float getCurrentOscFreqHz() const noexcept;
    void setPortamentoTimeNormalized(float norm);
    void setPortamentoModeRaw(int rawMode);
    void setOscSyncEnabled(bool enabled);
    void setOsc2Pitch(float pitch);
    void setOsc2Level(float level);

    void setDiagnosticToneConfig(int point, float freqHz, float level) noexcept;
    float getVcfEnvelopeLevel() const noexcept { return env2VCF.getCurrentLevel(); }
    VoiceParams &mutableParams() noexcept { return params; }
    const VoiceParams &getParams() const noexcept { return params; }
    void setEnvelopeParameters(int envIdx, float aSec, float dSec, float s01, float rSec) noexcept;
    void setLfoParameters(int lfoIdx, float rateHz, int shape) noexcept;

  private:
    int diagnosticTonePoint = 0;
    float diagnosticToneFreqHz = 440.0f;
    float diagnosticToneLevel = 0.25f;
    double diagnosticTonePhase = 0.0;

    // Helpers extraídos de processSample para división modular
    float processOscillatorSection(const ModulationMatrix &matrix,
                                   int sampleIndex,
                                   const float *globalLfo1,
                                   const float *globalLfo2,
                                   float driftOsc1,
                                   float driftOsc2,
                                   float &freq1,
                                   float &freq2);
    float processFilterSection(const ModulationMatrix &matrix,
                               float combinedOsc,
                               float freq1,
                               float driftCutoff,
                               float driftResonance,
                               float velocityValue,
                               const FilterCalibrationParams &cal);
    static float evalVcfLfoDepthOctaves(float normalizedDepth) noexcept;
    float syncAndProcessFilterModel(int activeModel, float combinedOsc, float cutoffHz, float effectiveRes);
    void applySampleModulation(const ModulationMatrix &matrix, float driftEnvScale);
    static float evalPitchModDepthSemitones(float normalizedDepth) noexcept;
    static float calcGlideRate(float portaTime, int portaMode, float intervalSemitones, float sampleRate);
    void computeOscPitchModulations(float &osc1PitchMod, float &osc2PitchMod);
    void updateOscPwmAndToneMod();
    float processVCASection(float finalFiltered, float velocityValue, const ModulationMatrix &matrix);

    double sampleRate = 44100.0;
    abd::synth::PhaseReal invSampleRate = static_cast<abd::synth::PhaseReal>(0.0);
    float cutoffSmoothCoeff = 0.05f;
    float ampSmoothCoeff = 0.05f;
    static constexpr float kSmoothTauSec = DSP::kCutoffSmoothTauSec;
    int currentMidiNote = -1;
    int lastMidiNote = -1;
    int rootNoteTriggered = -1;
    float noteVelocity = 0.0f;
    float voiceIndex = 0.0f;

    // Voice personality: static tolerances (set once at init)
    float staticPitchOffset1 = 0.0f;
    float staticPitchOffset2 = 0.0f;
    float staticCutoffOffset = 0.0f;
    float staticResOffset = 0.0f;
    float staticEnvTimeOffset = 0.0f;

    // Per-voice white noise LCG seed (deterministic, no global std::rand())
    uint32_t noiseSeed = 0u;
    float noiseFilterState = 0.0f;
    float noiseFilterState2 = 0.0f;

    // Cached filter config (only update VCF when params change)
    int lastPoleMode = -1;
    int lastOversample = -1;
    int lastVcfVoicingMode = -1;
    int lastVcfModel = -1;
    int lastMoogSubMode = -1;
    int lastKorgSubMode = -1;

    const CalibrationSpec *calibration = nullptr;

    OSC1 osc1;
    OSC2 osc2;
    VCF vcf;
    MoogLadderVCF moogVcf;
    KorgMS20VCF korgVcf;
    int cachedVcfModel = 0;

    Envelope env1VCA, env2VCF, env3MOD;
    LFO lfo1, lfo2;
    DriftEngine drift;

    float lastEffVoiceDrift = -1.0f;
    float lastEffParamDrift = -1.0f;
    float lastEffDriftRate = -1.0f;
    abd::synth::PhaseReal subPhase = static_cast<abd::synth::PhaseReal>(0.0);

    float smoothedCutoffLvl = 1.0f;
    float smoothedAmpLevel = 1.0f;
    float stealingFadeGain = 1.0f;

    float lastSmoothedCutoffLvl = -1.0f;
    float lastCutoffHz = 0.0f;
    float lastCalVcfMinHz = 0.0f;
    float lastCalVcfCurveBase = 1.0f;
    float lastDiagVcfMinHz = 0.0f;
    float lastDiagVcfCurveBase = 1.0f;
    float lastDiagVcfCutoff = -1.0f;

    float modSources[(int) ModSource::kMaxSources];
    std::array<float, static_cast<size_t>(ModDestination::kMaxDestinations)> modDestValues {};
    bool modDestDirty = true;

    [[nodiscard]] inline float getDestMod(ModDestination dest) const noexcept { return modDestValues[static_cast<size_t>(dest)]; }

    VoiceParams params;

    // Variables para diagnóstico (Diagnostic Trace)
    float lastBaseCutoffHz = 0.0f;
    float lastEffectiveCutoffHz = 0.0f;
    float lastVcfResonance = 0.0f;
    float lastEnvDepthSign = 0.0f;
    float lastKeytrackHz = 0.0f;
    float lastHpfCutoffHz = 0.0f;
    float lastLfo1Value = 0.0f;
    float lastLfo2Value = 0.0f;
    float lastEnv1Value = 0.0f;
    float lastEnv2Value = 0.0f;
    float lastDriftHz = 0.0f;
    float lastCalculatedFreq1 = 440.0f;
    float lastCutoffFromEnv = 0.0f;
    float lastCutoffFromLfo = 0.0f;
    float lastCutoffFromDrift = 0.0f;
    float lastCutoffFromKeytrack = 0.0f;

    friend class SynthEngine;
    friend class SynthEngineRapidSweepTests;
    friend class SynthEngineArpSeqUnitTests;
    friend class SynthEngineLfoExtendedTests;

    void updateModulationSources(int sampleIndex = 0,
                                 const float *globalLfo1 = nullptr,
                                 const float *globalLfo2 = nullptr,
                                 const float *controlSeqBuffer = nullptr,
                                 const uint8_t *controlSeqTriggerBuffer = nullptr);
    float processSample(const ModulationMatrix &matrix,
                        int sampleIndex,
                        const float *globalLfo1,
                        const float *globalLfo2,
                        const float *controlSeqBuffer,
                        const uint8_t *controlSeqTriggerBuffer);
};
}  // namespace ABD
