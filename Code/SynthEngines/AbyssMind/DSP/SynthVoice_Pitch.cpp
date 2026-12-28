#include <cmath>
#include "SynthVoice.h"

namespace ABD
{

float SynthVoice::processOscillatorSection(const ModulationMatrix &matrix,
                                           int sampleIndex,
                                           const float *globalLfo1,
                                           const float *globalLfo2,
                                           float driftOsc1,
                                           float driftOsc2,
                                           float &freq1,
                                           float &freq2)
{
    (void) matrix;
    (void) sampleIndex;
    (void) globalLfo1;
    (void) globalLfo2;
    // 1. Resolver modulaciones de Pitch (matriz + vibrato dedicado)
    float osc1PitchMod = 0.0f;
    float osc2PitchMod = 0.0f;
    computeOscPitchModulations(osc1PitchMod, osc2PitchMod);

    // 2. Pitch base de la nota + Pitch Bend externo (rango asimétrico configurable)
    // Nota: pitch_bend_down en APVTS se almacena en [-24..0] (o [0..24] en SynthVoice directo);
    // usamos std::abs() para que rawPitchBend < 0 siempre baje el tono.
    float rawPitchBend = modSources[(int) ModSource::kPitchBend];  // -1..1
    float pitchBendAmount = (rawPitchBend >= 0.0f) ? rawPitchBend * std::abs(params.pitchBendUp)
                                                   : rawPitchBend * std::abs(params.pitchBendDown);

    // Drift analógico: convertir cents drift a semitonos (100 cents = 1 semitono)
    float osc1DriftSemitones = driftOsc1 / 100.0f;
    float osc2DriftSemitones = driftOsc2 / 100.0f;

    // Global Tune (cents → semitonos) aplicado a ambos osciladores
    float globalTuneSemitones = globalTuneCents / 100.0f;

    // Unison Detune modulado por matriz (HW Dest 64 -> kUnisonDetune)
    const float unisonDetuneMod = getDestMod(ModDestination::kUnisonDetune);
    const float effectiveUnisonDetuneSt = unisonDetuneSemitones * std::max(0.0f, 1.0f + unisonDetuneMod);

    // Almacenar valores modulados instantáneos para el DebugPanel
    lastModOsc1DetuneSemitones =
        pitchBendAmount + osc1PitchMod + osc1DriftSemitones + effectiveUnisonDetuneSt + globalTuneSemitones;
    const float rawOsc2Pitch = (params.osc2Pitch >= 0.0f) ? (128.0f + params.osc2Pitch * (127.0f / 12.0f))
                                                          : (128.0f + params.osc2Pitch * (128.0f / 12.0f));
    float effectiveOsc2PitchSt = 0.0f;
    if (rawOsc2Pitch <= 120.0f)
        effectiveOsc2PitchSt = (rawOsc2Pitch - 120.0f) * 0.1f;
    else if (rawOsc2Pitch < 135.0f)
        effectiveOsc2PitchSt = (rawOsc2Pitch - 128.0f) * 0.01f;
    else
        effectiveOsc2PitchSt = (rawOsc2Pitch - 135.0f) * 0.1f;

    lastModOsc2DetuneSemitones = pitchBendAmount + effectiveOsc2PitchSt + osc2PitchMod + osc2DriftSemitones
                                 + effectiveUnisonDetuneSt + globalTuneSemitones;

    // 3. Portamento / Glide: interpolar pitch nota a nota
    portaBasePitch = (float) currentMidiNote;
    if (portaActive)
    {
        float interval = std::abs(targetPortaPitch - currentPortaPitch);
        const float effectivePortaTime =
            std::clamp(params.portaTime + getDestMod(ModDestination::kPortaTime), 0.0f, 1.0f);
        float glideRate = calcGlideRate(effectivePortaTime, params.portaMode, interval, (float) sampleRate);

        bool isFixRate =
            (params.portaMode == 2 || params.portaMode == 3 || (params.portaMode >= 6 && params.portaMode <= 13));

        if (isFixRate)
        {
            const float diffBefore = targetPortaPitch - currentPortaPitch;
            const float direction = (diffBefore >= 0.0f) ? 1.0f : -1.0f;
            currentPortaPitch += direction * glideRate;
            if ((targetPortaPitch - currentPortaPitch) * diffBefore <= 0.0f)
            {
                currentPortaPitch = targetPortaPitch;
                portaActive = false;
            }
        }
        else
        {
            currentPortaPitch += (targetPortaPitch - currentPortaPitch) * glideRate;
        }

        if (std::abs(currentPortaPitch - targetPortaPitch) < 0.001f)
        {
            currentPortaPitch = targetPortaPitch;
            portaActive = false;
        }
        portaBasePitch = currentPortaPitch;
    }
    else
    {
        currentPortaPitch = targetPortaPitch;
    }

    // Oscillator balance during glide (porta_osc_bal en APVTS: [-128.0, 127.0])
    float balNorm = std::clamp(params.portaOscBal / 127.0f, -1.0f, 1.0f);
    float osc1GlideAmount = (balNorm + 1.0f) * 0.5f;
    float osc2GlideAmount = 1.0f - osc1GlideAmount;

    auto manualLerp = [](float a, float b, float t) { return a + (b - a) * t; };

    float osc1EffectivePitch =
        portaActive ? manualLerp(targetPortaPitch, portaBasePitch, osc1GlideAmount) : (float) currentMidiNote;
    float osc2EffectivePitch =
        portaActive ? manualLerp(targetPortaPitch, portaBasePitch, osc2GlideAmount) : (float) currentMidiNote;

    float osc1Note = osc1EffectivePitch + lastModOsc1DetuneSemitones;
    float osc2Note = osc2EffectivePitch + lastModOsc2DetuneSemitones;

    // Ajuste de rango (16', 8', 4')
    if (params.osc1Range == 0)
        osc1Note -= 12.0f;
    else if (params.osc1Range == 2)
        osc1Note += 12.0f;

    if (params.osc2Range == 0)
        osc2Note -= 12.0f;
    else if (params.osc2Range == 2)
        osc2Note += 12.0f;

    // Frecuencia final en Hz (acotada a rango seguro bajo Nyquist para evitar overflow/NaN y aliasing)
    osc1Note = std::clamp(osc1Note, -36.0f, 160.0f);
    osc2Note = std::clamp(osc2Note, -36.0f, 160.0f);
    const float maxOscHz = static_cast<float>((sampleRate > 0.0) ? (sampleRate * 0.49) : 21600.0);
    freq1 = std::clamp(440.0f * ABD::DSP::fastExp2((osc1Note - 69.0f) / 12.0f), 0.1f, maxOscHz);
    freq2 = std::clamp(440.0f * ABD::DSP::fastExp2((osc2Note - 69.0f) / 12.0f), 0.1f, maxOscHz);

    lastCalculatedFreq1 = freq1;

    osc1.setFrequency(freq1);
    osc2.setFrequency(freq2);

    // 4-5. Modulación PWM en OSC1 y Tone Mod en OSC2
    updateOscPwmAndToneMod();

    // 6. Configurar actividad de osciladores y generar muestras
    osc1.setSawActive(params.osc1SawEnable);
    osc1.setSquareActive(params.osc1PulseEnable);

    float osc1VolMod = getDestMod(ModDestination::kOsc1Level);
    float osc2VolMod = getDestMod(ModDestination::kOsc2Level);
    float noiseVolMod = getDestMod(ModDestination::kNoiseLevel);
    float subVolMod = getDestMod(ModDestination::kSubOscLevel);

    float osc1Sample = osc1.nextSample() * std::clamp(1.0f + osc1VolMod, 0.0f, 1.0f);

    // Hard Sync sub-sample: evaluar el wrap de OSC1 (Master) ANTES de avanzar OSC2 (Slave)
    // para que el esclavo se reinicie en la muestra exacta y conserve el desplazamiento
    // fraccional intra-muestra (frac = osc1Phase / osc1Dt).
    using PR = abd::synth::PhaseReal;
    if (params.oscSync)
    {
        const PR osc1Phase = osc1.getPhase();
        if (osc1.didWrap() || osc1Phase < prevOsc1Phase)
        {
            const PR masterDt = osc1.getPhaseInc();
            const PR slaveDt =
                std::clamp(static_cast<PR>(freq2) * invSampleRate, static_cast<PR>(0.0), static_cast<PR>(0.49));
            const PR frac = (masterDt > static_cast<PR>(1.0e-9))
                                ? std::clamp(osc1Phase / masterDt, static_cast<PR>(0.0), static_cast<PR>(1.0))
                                : static_cast<PR>(0.0);
            // Pre-posicionar la fase de OSC2 en (frac - 1) * slaveDt para que al sumar slaveDt
            // dentro de osc2.nextSample() quede exactamente en frac * slaveDt.
            osc2.syncPhase((frac - static_cast<PR>(1.0)) * slaveDt);
        }
        prevOsc1Phase = osc1Phase;
    }
    else
    {
        prevOsc1Phase = osc1.getPhase();
    }

    float osc2Sample = osc2.nextSample() * std::clamp(params.osc2Level + osc2VolMod, 0.0f, 1.0f);

    // Sub Oscillator: onda cuadrada 1 octava abajo con PolyBLEP en ambos flancos
    const PR subDt = std::clamp(
        static_cast<PR>(freq1) * static_cast<PR>(0.5) * invSampleRate, static_cast<PR>(0.0), static_cast<PR>(0.49));
    subPhase += subDt;
    if (!std::isfinite(subPhase))
        subPhase = static_cast<PR>(0.0);
    if (subPhase >= static_cast<PR>(1.0) || subPhase < static_cast<PR>(0.0))
        subPhase -= std::floor(subPhase);
    const float subPhaseF = static_cast<float>(subPhase);
    const float subBlepDt = static_cast<float>(subDt);
    float subSample = (subPhase < static_cast<PR>(0.5)) ? 1.0f : -1.0f;
    subSample += DSP::polyBlep2(subPhaseF, subBlepDt);
    float subDistFromHalf = subPhaseF - 0.5f;
    if (subDistFromHalf < 0.0f)
        subDistFromHalf += 1.0f;
    subSample -= DSP::polyBlep2(subDistFromHalf, subBlepDt);
    subSample *= std::clamp(params.subLevel + subVolMod, 0.0f, 1.0f);

    // Generador de ruido simple (LCG determinista por voz, sin std::rand() global)
    noiseSeed = noiseSeed * 1664525u + 1013904223u;
    float digitalWhiteNoise = -1.0f + 2.0f * ((float) (noiseSeed & 0xFFFF) / 65535.0f);

    // HW forensic (Fase 8): 2-pole noise rolloff calibrated to DM12D (-3.17 dB @ 5 kHz, -14.77 dB @ 10 kHz, -19.2 dBFS)
    static constexpr float kNoiseRolloffAlpha = 0.85f;
    static constexpr float kNoiseMakeupGain = 1.85f;
    noiseFilterState += kNoiseRolloffAlpha * (digitalWhiteNoise - noiseFilterState);
    noiseFilterState2 += kNoiseRolloffAlpha * (noiseFilterState - noiseFilterState2);

    float noiseSample =
        (noiseFilterState2 * kNoiseMakeupGain) * std::clamp(params.noiseLevel + noiseVolMod, 0.0f, 1.0f);

    return osc1Sample + osc2Sample + subSample + noiseSample;
}

}  // namespace ABD
