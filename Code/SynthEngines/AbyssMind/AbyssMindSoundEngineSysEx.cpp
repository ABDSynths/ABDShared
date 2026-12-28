#include "AbyssMindSoundEngine.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace abd::engines
{

bool AbyssMindSoundEngine::loadDeepMindSysEx(const std::uint8_t* data, std::size_t size) noexcept
{
    if (data == nullptr)
        return false;

    std::array<std::uint8_t, 242> raw {};
    if (size == 242)
    {
        std::copy_n(data, 242, raw.begin());
    }
    else if (size >= 288 && data[0] == 0xF0 && data[1] == 0x00 && data[2] == 0x20
             && data[3] == 0x32 && data[4] == 0x20 && data[size - 1] == 0xF7)
    {
        const std::size_t offset = (data[6] == 0x02 && size >= 291) ? 10u : ((data[6] == 0x04) ? 8u : 0u);
        if (offset == 0u || offset + 278u > size - 1u)
            return false;
        std::size_t writeIdx = 0;
        for (std::size_t i = 0; i < 278u && writeIdx < 242u; i += 8u)
        {
            const std::uint8_t msbFlags = data[offset + i];
            for (std::size_t k = 1u; k < 8u && (i + k) < 278u && writeIdx < 242u; ++k)
            {
                std::uint8_t val = data[offset + i + k];
                if ((msbFlags & (1u << (k - 1u))) != 0u)
                    val |= 0x80u;
                raw[writeIdx++] = val;
            }
        }
    }
    else
    {
        return false;
    }

    auto norm = [&](std::size_t idx) noexcept { return static_cast<float>(raw[idx]) / 255.0f; };
    auto expTime = [](float n, float minS, float maxS) noexcept { return minS * std::pow(maxS / minS, std::clamp(n, 0.0f, 1.0f)); };

    patch_ = AbyssMindPatchState {};
    patch_.lfoRate = 0.05f + norm(0) * 19.95f;
    patch_.lfo1Shape = std::clamp<int>(raw[2], 0, 6);
    patch_.lfo1ArpSync = (raw[4] != 0u);
    patch_.lfo2Rate = 0.05f + norm(7) * 19.95f;
    patch_.lfo2Shape = std::clamp<int>(raw[9], 0, 6);
    patch_.lfo2ArpSync = (raw[11] != 0u);
    patch_.osc1Range = std::clamp<int>(raw[14], 0, 2);
    patch_.osc2Range = std::clamp<int>(raw[15], 0, 2);
    patch_.osc1PwmSource = std::clamp<int>(raw[16], 0, 5);
    patch_.osc2TpmSource = std::clamp<int>(raw[17], 0, 5);
    patch_.osc1Pulse = (raw[18] != 0u);
    patch_.osc1Saw = (raw[19] != 0u);
    patch_.oscSync = (raw[20] != 0u);
    patch_.osc1PitchMod = norm(21);
    patch_.osc1PmSource = std::clamp<int>(raw[22], 0, 6);
    patch_.pulseWidth = 0.05f + norm(25) * 0.90f;
    patch_.osc2Level = norm(26);
    patch_.osc2Pitch = norm(27) * 24.0f - 12.0f;
    patch_.osc2ToneMod = norm(28);
    patch_.osc2PitchMod = norm(29);
    patch_.osc2PmSource = std::clamp<int>(raw[32], 0, 6);
    patch_.noiseLevel = norm(33);
    patch_.portaTimeMs = norm(34) * 2000.0f;
    patch_.portaMode = std::clamp<int>(raw[35], 0, 9);
    patch_.pitchBendUp = norm(36) * 24.0f;
    patch_.pitchBendDown = norm(37) * 24.0f;
    patch_.osc1PmMode = std::clamp<int>(raw[38], 0, 1);
    patch_.cutoffHz = std::clamp(20.0f * std::exp2(norm(39) * 10.0f), 20.0f, 20000.0f);
    patch_.hpfCutoffHz = expTime(norm(40), 38.6f, 2383.1f);
    patch_.resonance = norm(41);
    patch_.filterEnvOct = norm(42) * 4.0f * (raw[50] == 0u ? -1.0f : 1.0f);
    patch_.vcfEnvVel = norm(43);
    patch_.vcfPitchBend = norm(44);
    patch_.lfoDepth = norm(45);
    patch_.vcfLfoSelect = std::clamp<int>(raw[46], 0, 1);
    patch_.vcfKeyTrack = norm(49);
    patch_.vcfPoleMode = (raw[51] != 0u) ? 1 : 0;
    patch_.hpfBassBoost = (raw[52] != 0u);
    patch_.attack = expTime(norm(53), 0.001f, 5.0f);
    patch_.decay = expTime(norm(54), 0.005f, 5.0f);
    patch_.sustain = norm(55);
    patch_.release = expTime(norm(56), 0.01f, 8.0f);
    patch_.env1TriggerMode = std::clamp<int>(raw[57], 0, 4);
    patch_.env2Attack = expTime(norm(62), 0.001f, 5.0f);
    patch_.env2Decay = expTime(norm(63), 0.005f, 5.0f);
    patch_.env2Sustain = norm(64);
    patch_.env2Release = expTime(norm(65), 0.01f, 8.0f);
    patch_.env2TriggerMode = std::clamp<int>(raw[66], 0, 4);
    patch_.env3Attack = expTime(norm(71), 0.001f, 5.0f);
    patch_.env3Decay = expTime(norm(72), 0.005f, 5.0f);
    patch_.env3Sustain = norm(73);
    patch_.env3Release = expTime(norm(74), 0.01f, 8.0f);
    patch_.env3TriggerMode = std::clamp<int>(raw[75], 0, 4);
    patch_.levelDb = (raw[80] <= 1u) ? -60.0f : std::clamp(20.0f * std::log10(norm(80)), -60.0f, 0.0f);
    patch_.vcaEnvDepth = norm(81);
    patch_.vcaVelSens = norm(82);
    patch_.pan = norm(83) * 2.0f - 1.0f;
    patch_.triggerMode = std::clamp<int>(raw[86], 0, 3);
    patch_.voiceDrift = norm(88);
    patch_.paramDrift = norm(89);
    patch_.driftRate = norm(90);
    patch_.portaOscBal = std::clamp(static_cast<float>(static_cast<int>(raw[91]) - 128), -128.0f, 127.0f);
    patch_.oscKeyReset = (raw[92] != 0u);

    const int syxSlots = std::min(kModSlotCount, kSysexModSlotCount);
    for (int i = 0; i < syxSlots; ++i)
    {
        const std::size_t b = 93u + static_cast<std::size_t>(i) * 3u;
        auto& s = modSlots_[static_cast<std::size_t>(i)];
        s.source = std::clamp<int>(raw[b], 0, static_cast<int>(ABD::ModSource::kMaxSources) - 1);
        s.destination = std::clamp<int>(raw[b + 1u], 0, static_cast<int>(ABD::ModDestination::kMaxDestinations) - 1);
        s.depth = std::clamp(static_cast<float>(static_cast<int>(raw[b + 2u]) - 128), -128.0f, 127.0f);
        modMatrix_.setRoute(i, static_cast<ABD::ModSource>(s.source), static_cast<ABD::ModDestination>(s.destination), std::clamp(s.depth / 127.0f, -1.0f, 1.0f));
    }
    for (int i = syxSlots; i < kModSlotCount; ++i)
    {
        modSlots_[static_cast<std::size_t>(i)] = {};
        modMatrix_.setRoute(i, ABD::ModSource::kNone, ABD::ModDestination::kNone, 0.0f);
    }

    seqState_.enabled = (raw[117] != 0u);
    seqState_.clockDiv = std::clamp<int>(raw[118], 0, 15);
    seqState_.length = std::clamp<int>(static_cast<int>(raw[119]) + 1, 1, 32);
    seqState_.swingPct = 50.0f + static_cast<float>(std::clamp<int>(raw[120], 0, 25));
    seqState_.keySync = std::clamp<int>(raw[121], 0, 2);
    seqState_.slewRaw = static_cast<float>(raw[122]);
    for (int i = 0; i < 32; ++i)
        seqState_.steps[static_cast<std::size_t>(i)] = std::clamp(static_cast<float>(static_cast<int>(raw[123u + static_cast<std::size_t>(i)]) - 128), -128.0f, 127.0f);
    syncControlSeq();
    controlSeq_.reset();
    lastSeqStep_ = -1;

    fxRack_.loadFromDeepMindRaw242(raw.data());
    fxTailSilentBlocks_ = kMaxFxTailSilentBlocks;

    char nameBuf[17] {};
    for (int i = 0; i < 16; ++i)
    {
        const std::uint8_t c = raw[223u + static_cast<std::size_t>(i)];
        nameBuf[i] = (c >= 32u && c <= 126u) ? static_cast<char>(c) : ' ';
    }
    int end = 15;
    while (end >= 0 && nameBuf[end] == ' ') nameBuf[end--] = '\0';
    setPresetName(nameBuf[0] != '\0' ? nameBuf : "SysEx Patch");
    syncVoices();
    return true;
}

} // namespace abd::engines
