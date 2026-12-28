#pragma once

#include <Core/ScopeTap.h>
#include <DspCore/DspFilterTpt.h>
#include <SynthCore/EngineTypes.h>
#include <SynthCore/VoiceAllocator.h>
#include <array>
#include <atomic>
#include <cstdint>
#include "Core/CalibrationSpec.h"
#include "Core/DeepMindEngineConfig.h"
#include "DmArpeggiator.h"
#include "DmControlSequencer.h"
#include "DmFlatParamStore.h"
#include "FX/DmFXEngine.h"
#include "ModulationMatrix.h"
#include "SynthEngine_Types.h"
#include "SynthVoice.h"

namespace ABD
{
/** SynthEngine coordina la polifonía (12 voces), MIDI, APVTS, matriz de modulación y bus FX. */
class SynthEngine
{
  public:
    using VoiceSnapshot = SynthEngineVoiceSnapshot;
    using TelemetryBuffer = SynthEngineTelemetryBuffer;
    using LfoBlockSyncState = SynthEngineLfoSyncState;
    using CachedModSlot = SynthEngineCachedModSlot;
    using CachedEnvRaw = SynthEngineCachedEnvRaw;

    SynthEngine();
    ~SynthEngine() = default;

    void prepare(double sampleRate, int samplesPerBlock);
    void updateParameters(const abd::synth::ParamReadContext &ctx);
    void updateParameters(const FlatParamStore &store) { updateParameters(store.makeReadContext()); }
    void processBlock(abd::synth::AudioBlockView buffer, const abd::synth::MidiEvent *midiEvents, int numMidiEvents);

    ModulationMatrix &getModulationMatrix() { return modMatrix; }
    const ModulationMatrix &getModulationMatrix() const { return modMatrix; }
    FXEngine &getFXEngine() { return fxEngine; }
    const FXEngine &getFXEngine() const { return fxEngine; }
    Arpeggiator &getArpeggiator() { return arpeggiator; }
    const Arpeggiator &getArpeggiator() const { return arpeggiator; }
    ControlSequencer &getControlSequencer() { return controlSequencer; }
    const ControlSequencer &getControlSequencer() const { return controlSequencer; }

    void setArpGateBase(float gate) { arpGateBase = std::clamp(gate, 0.0f, 1.0f); }
    const abd::synth::BlockBuffer<float> &getControlSeqBuffer() const { return controlSeqBuffer; }
    const abd::synth::BlockBuffer<uint8_t> &getControlSeqTriggerBuffer() const { return controlSeqTriggerBuffer; }

    void setAnalogOutputFilterEnabled(bool enabled) noexcept { analogOutputFilterEnabled = enabled; }
    bool isAnalogOutputFilterEnabled() const noexcept { return analogOutputFilterEnabled; }
    void setAnalogOutputFilterCutoff(double hz) noexcept
    {
        analogOutputCutoffHz = hz;
        analogOutputFilter[0].setCutoff(hz);
        analogOutputFilter[1].setCutoff(hz);
    }
    double getAnalogOutputFilterCutoff() const noexcept { return analogOutputCutoffHz; }

    void setAnalogOutputAcFilterEnabled(bool enabled) noexcept { analogOutputAcFilterEnabled = enabled; }
    bool isAnalogOutputAcFilterEnabled() const noexcept { return analogOutputAcFilterEnabled; }
    void setAnalogOutputAcFilterCutoff(double hz) noexcept
    {
        analogOutputAcCutoffHz = hz;
        analogOutputAcFilter[0].setCutoff(hz);
        analogOutputAcFilter[1].setCutoff(hz);
    }
    double getAnalogOutputAcFilterCutoff() const noexcept { return analogOutputAcCutoffHz; }

    void setGlobalHpfCutoff(float hz) { globalHpfCutoffHz = hz; }
    void setGlobalHpfBassBoost(bool on) { globalHpfBassBoost = on; }
    float getGlobalHpfCutoff() const { return globalHpfCutoffHz; }

    // Test/diagnostic hooks
    void setVoiceMode(int mode);
    void setUnisonDetune(float detune);
    void setVcaPanSpread(float spread);
    void setVcfModel(int model);
    void setVcfOversample(int oversample);
    void setVcfCutoff(float cutoff);
    void setEnv1Times(float attack, float decay, float sustain, float release);
    int loadPatchBytes(const std::uint8_t *patch242, FlatParamStore &store);
    void panic();
    void resetMidiControllers();
    bool isVoiceActive(int voiceIndex) const { return voiceIndex >= 0 && voiceIndex < kNumVoices ? voices[voiceIndex].isActive() : false; }
    EngineDiagnosticSnapshot getDiagnosticSnapshot() const;

    const CalibrationSpec &getCalibration() const { return calibrationBuffers[activeCalibrationIndex.load(std::memory_order_acquire)]; }
    static CalibrationSpec getFactoryDefaults() { return CalibrationSpec::factoryDefaults(); }

    void setHostBpm(float bpm) noexcept { hostBpm = bpm; }
    float getHostBpm() const noexcept { return hostBpm; }
    void setHostTransport(float bpm, bool isPlaying, double ppqPos = 0.0) noexcept
    {
        hostBpm = bpm;
        if (!hostIsPlaying && isPlaying && controlSequencer.isEnabled())
            controlSequencer.reset();
        hostIsPlaying = isPlaying;
        hostPpqPosition = ppqPos;
    }
    bool isHostPlaying() const noexcept { return hostIsPlaying; }
    double getHostPpqPosition() const noexcept { return hostPpqPosition; }
    static float lfoArpSyncHzFromRate(float rateNorm, float bpm);

    abd::scope::ScopeTap &getMasterScopeTap() noexcept { return masterScopeTap; }
    const abd::scope::ScopeTap &getMasterScopeTap() const noexcept { return masterScopeTap; }
    abd::scope::ScopeTap &getPreFxScopeTap() noexcept { return preFxScopeTap; }
    const abd::scope::ScopeTap &getPreFxScopeTap() const noexcept { return preFxScopeTap; }
    const abd::synth::AudioThreadSnapshot &getSharedSnapshot() const noexcept { return telemetryBuffers[activeTelemetryIndex.load(std::memory_order_acquire)].sharedSnapshot; }
    const abd::synth::AudioThreadSnapshot &getSnapshot() const noexcept { return getSharedSnapshot(); }

    void setDiagnosticTone(int point, float freqHz = 440.0f, float level = 0.25f) noexcept
    {
        diagTonePoint_.store(static_cast<DiagnosticTonePoint>(std::clamp(point, 0, 5)), std::memory_order_relaxed);
        testToneFrequency_.store(std::clamp(freqHz, 1.0f, 20000.0f), std::memory_order_relaxed);
        testToneLevel_.store(std::clamp(level, 0.0f, 1.0f), std::memory_order_relaxed);
    }
    int getDiagnosticTonePoint() const noexcept { return static_cast<int>(diagTonePoint_.load(std::memory_order_relaxed)); }
    void setTestToneEnabled(bool enabled) noexcept { setDiagnosticTone(enabled ? static_cast<int>(DiagnosticTonePoint::PostMasterVolume) : 0, 440.0f, 0.25f); }

    void setEngineConfig(const DeepMindEngineConfig &cfg) noexcept;
    [[nodiscard]] const DeepMindEngineConfig &getEngineConfig() const noexcept { return engineConfig_; }

  private:
    static constexpr int kMaxVoices = 12;
    static constexpr int kNumVoices = kMaxVoices;
    DeepMindEngineConfig engineConfig_ {};
    int activeVoiceLimit_ {kMaxVoices};
    SynthVoice voices[kNumVoices];
    abd::synth::VoiceAllocator<static_cast<size_t>(kNumVoices)> voiceAlloc;
    std::array<abd::synth::StealHint, static_cast<size_t>(kNumVoices)> stealHints {};
    ModulationMatrix modMatrix;
    FXEngine fxEngine;

    mutable TelemetryBuffer telemetryBuffers[2];
    mutable std::atomic<int> activeTelemetryIndex {0};
    CalibrationSpec calibrationBuffers[2] {CalibrationSpec::factoryDefaults(), CalibrationSpec::factoryDefaults()};
    std::atomic<int> activeCalibrationIndex {0};
    CalibrationSpec activeCalibration {CalibrationSpec::factoryDefaults()};
    mutable abd::synth::SpinLock calibrationLock;
    void updateVoiceSnapshot();

    double sampleRate = 44100.0;
    int samplesPerBlock = 512;

    int voiceMode = 0;  // 0=Poly..12=Poly8
    float unisonDetuneBase = 0.0f, unisonDetune = 0.0f, vcaPanSpread = 0.0f;
    static int getVoicesPerNote(int mode);
    void getUnisonParams(int voiceInGroup, int totalInGroup, float &detuneSemitones, float &panPosition) const;

    bool chordEnable = false, polyChordEnable = false;
    int chordKey = 0, chordType = 0;
    static const int *getChordIntervals(int type, int &numNotes);
    static constexpr int kMaxChordNotes = 12;
    int polyChordHeldNotes[kMaxChordNotes] = {}, polyChordNoteCount = 0;

    int transposeSemitones = 0;
    float globalTuneCents = 0.0f;
    float globalPortamentoTime = 0.0f;
    int portaMode = 0;
    float portaOscBal = 0.0f;
    int notePriority = 0;
    int monoHeldNotes[12] = {}, monoHeldNoteCount = 0;

    int findFreeVoice(int incomingNote);
    void syncVoiceAllocatorHints();
    void commitAllocation(int slotIndex, int midiNote);
    void markSlotReleased(int slotIndex);
    void triggerNote(int midiNoteNumber, float velocity);
    void triggerChordForRoot(int rootNote, int numChordNotes, const int *intervals, float velocity);
    void releaseNote(int midiNoteNumber);

    int sustainLatchedNotes[128] = {}, sustainLatchCount = 0;
    bool isSustainLatched(int midiNoteNumber) const;
    void releaseSustainLatchedNotes();

    LFO globalLfo1, globalLfo2;
    float lfo1MonoMode = 0.0f, lfo2MonoMode = 0.0f;
    bool lfo1ExtMode = false, lfo2ExtMode = false;
    bool lfo1TempoSync = false, lfo2TempoSync = false;
    int lfo1KeySyncMode = 0, lfo2KeySyncMode = 0;
    bool lfo1Bipolar = true, lfo2Bipolar = true;
    abd::synth::BlockBuffer<float> globalLfo1Buffer, globalLfo2Buffer;
    std::array<abd::synth::BlockBuffer<float>, 4> fxLevelMod;
    float fxParamMod[4] = {};
    float arpClockHz = 1.0f;
    bool arpSyncActive = false;
    float masterBpm = 120.0f, hostBpm = 0.0f;
    bool hostIsPlaying = false;
    double hostPpqPosition = 0.0;
    float arpGateBase = 0.5f;
    Arpeggiator arpeggiator;
    ControlSequencer controlSequencer;
    abd::synth::BlockBuffer<float> controlSeqBuffer;
    abd::synth::BlockBuffer<uint8_t> controlSeqTriggerBuffer;
    int lastAllocatedVoiceIndex = 0;
    float globalLfo1ArpSyncHz = 1.0f, globalLfo2ArpSyncHz = 1.0f;

    float globalVolume = 0.8f, lastGlobalVolume = 0.8f;
    bool globalVolumeInitialized = false;
    HPF globalHpf[2];
    float globalHpfMinHz = 40.0f, globalHpfMaxHz = 2000.0f, globalHpfModScaleHz = 18000.0f;
    float globalHpfCutoffHz = 38.6f, lastGlobalHpfCutoffHz = -1.0f;
    bool globalHpfBassBoost = false;
    float globalHpfBassBoostGain = 1.0f;

    abd::dsp::FilterTpt analogOutputFilter[2];
    bool analogOutputFilterEnabled = true;
    double analogOutputCutoffHz = 16000.0;
    abd::dsp::FilterTpt analogOutputAcFilter[2];
    bool analogOutputAcFilterEnabled = true;
    double analogOutputAcCutoffHz = 15.0;

    bool masterSoftclipBypass = false;
    float masterSoftclipHeadroom = 0.85f;

    float currentPitchBend = 0.0f, currentModWheel = 0.0f, currentAftertouch = 0.0f;
    float currentSustainPedal = 0.0f, currentFootController = 0.0f;
    float currentBreathController = 0.0f, currentExpressionPedal = 0.0f;
    float currentCC_X = 0.0f, currentCC_Y = 0.0f, currentCC_Z = 0.0f;
    float currentPeakLevel = 0.0f;

    static constexpr int kAudioCaptureSize = 512;
    float audioCaptureBuffer[kAudioCaptureSize * 2] = {0.0f};
    std::atomic<int> audioCaptureWritePos {0};
    abd::scope::ScopeTap masterScopeTap {"Master Out", abd::scope::ScopeTapType::StereoAudio, 4096, "master-out"};
    abd::scope::ScopeTap preFxScopeTap {"Pre FX", abd::scope::ScopeTapType::StereoAudio, 4096, "pre-fx"};
    std::atomic<DiagnosticTonePoint> diagTonePoint_ {DiagnosticTonePoint::Disabled};
    std::atomic<float> testToneFrequency_ {440.0f};
    std::atomic<float> testToneLevel_ {0.25f};
    abd::synth::PhaseReal testTonePhase_ {static_cast<abd::synth::PhaseReal>(0.0)};

    void processSubBlock(abd::synth::AudioBlockView &buffer,
                         const abd::synth::MidiEvent *midiEvents,
                         int numMidiEvents,
                         int chunkStart,
                         int totalBlockSamples,
                         bool isLastChunk);
    void fillLeadVoiceSources(float *sources) const noexcept;
    void injectBusTone(abd::synth::AudioBlockView &buffer,
                       int numSamples,
                       DiagnosticTonePoint diagPoint,
                       DiagnosticTonePoint targetPoint,
                       float diagFreq,
                       float diagLevel) noexcept;
    void processSubBlockPostVoiceBus(abd::synth::AudioBlockView &buffer,
                                     int numSamples,
                                     DiagnosticTonePoint diagPoint,
                                     float diagFreq,
                                     float diagLevel,
                                     int &outActiveCount);
    void processSubBlockOutputBus(abd::synth::AudioBlockView &buffer,
                                  int numSamples,
                                  DiagnosticTonePoint diagPoint,
                                  float diagFreq,
                                  float diagLevel,
                                  int activeCount);

    void readCommonSynthParams(const abd::synth::ParamReadContext &ctx, SynthVoice::VoiceParams &commonParams);
    void updateEnvAndLfoParameters(const abd::synth::ParamReadContext &ctx, LfoBlockSyncState &syncState);
    void updateVoiceGlobalAndArpSeqParameters(const abd::synth::ParamReadContext &ctx,
                                              const SynthVoice::VoiceParams &commonParams,
                                              const LfoBlockSyncState &syncState);
    void syncExtendedLfosToTransport(int chunkStart) noexcept;
    void updateModMatrixAndFxParameters(const abd::synth::ParamReadContext &ctx);
    static ModSource mapHwSourceToModSource(int hwSrc) noexcept;
    static ModDestination mapHwDestToModDestination(int hwDest) noexcept;

    friend class SynthEngineUnitTests;
    friend class SynthEngineArpSeqUnitTests;
    friend class SynthEngineLfoExtendedTests;

    mutable abd::synth::SpinLock engineProcessSpinLock;
    std::atomic<bool> pendingPanic {false};
    std::atomic<bool> pendingResetControllers {false};

    std::array<CachedModSlot, ModulationMatrix::kNumSlots> lastModSlots {};
    std::array<CachedEnvRaw, 3> lastEnvs {};
    bool envCacheInitialized = false;
    std::atomic<int> pendingNoteOnNote {-1};
    std::atomic<float> pendingNoteOnVel {0.0f};
    std::atomic<int> pendingNoteOffNote {-1};
};

using SynthEngineCore = SynthEngine;
}  // namespace ABD
