#include "DmFXSlot.h"
#include <algorithm>

namespace ABD
{
FXSlot::FXSlot()
{
    std::fill(std::begin(params), std::end(params), 0.5f);
    for (int t = 1; t <= kMaxEffectType; ++t)
        effectPool[static_cast<size_t>(t)] = createEffect(t, fxProfile_);
}

void FXSlot::setFxProfile(DeepMindFxProfile profile) noexcept
{
    fxProfile_ = profile;
    if (type != 0 && createEffect(type, fxProfile_) == nullptr)
        effect = nullptr;
}

void FXSlot::prepare(double newSampleRate, int samplesPerBlock)
{
    lastSampleRate = (std::isfinite(newSampleRate) && newSampleRate > 1000.0) ? newSampleRate : 44100.0;
#if defined(ABD_EMBEDDED_STATIC)
    const int preallocSamples = std::clamp(samplesPerBlock, 1, ABD_EMBEDDED_MAX_BLOCK_SIZE);
#else
    const int preallocSamples = std::max(samplesPerBlock, 4096);
#endif
    lastSamplesPerBlock = preallocSamples;
    for (int t = 1; t <= kMaxEffectType; ++t)
    {
        if (effectPool[static_cast<size_t>(t)] != nullptr)
            effectPool[static_cast<size_t>(t)]->prepare(lastSampleRate, lastSamplesPerBlock);
    }
    if (effect != nullptr)
        syncParameters();
    buffersPrepared = false;
    prepareBuffers(2, lastSamplesPerBlock);
}

void FXSlot::prepareBuffers(int numChannels, int numSamples)
{
    if (buffersPrepared && wetBuffer.getNumSamples() >= numSamples && wetBuffer.getNumChannels() >= numChannels)
        return;  // Ya preparado y suficientemente grande

#if defined(ABD_EMBEDDED_STATIC)
    const int targetSamples = std::clamp(numSamples, 1, ABD_EMBEDDED_MAX_BLOCK_SIZE);
#else
    const int targetSamples = std::max(numSamples, 4096);
#endif
    wetBuffer.setSize(numChannels, targetSamples, false, true, true);
    buffersPrepared = true;
}

void FXSlot::setType(int newType)
{
    newType = std::clamp(newType, 0, 56);
    if (newType == type && ((newType == 0 && effect == nullptr) || (newType != 0 && effect != nullptr)))
        return;  // Mismo tipo, no recrear

    type = newType;

    if (type == 0 || fxProfile_ == DeepMindFxProfile::Bypass)
    {
        effect = nullptr;  // Bypass (sin liberar el pool en el hilo de audio)
        return;
    }

    if (fxProfile_ == DeepMindFxProfile::ClassicLite && type != 1 && type != 2 && type != 3 && type != 4 && type != 5
        && type != 6 && type != 13 && type != 22 && type != 26 && type != 27 && type != 28 && type != 36)
    {
        effect = nullptr;
        return;
    }

    effect = effectPool[static_cast<size_t>(type)].get();
    if (effect != nullptr)
    {
        effect->reset();
        syncParameters();
    }
}

void FXSlot::setParameter(int index, float value)
{
    if (index >= 0 && index < 12)
    {
        const float clamped = std::clamp(value, 0.0f, 1.0f);
        if (std::abs(params[index] - clamped) > 1.0e-6f)
        {
            params[index] = clamped;
            if (effect && index < effect->getNumParameters())
                effect->setParameter(index, clamped);
        }
    }
}

void FXSlot::setGain(float newGain)
{
    gain = std::clamp(newGain, 0.0f, 1.5f);
}

void FXSlot::setMix(float newMix)
{
    mix = std::clamp(newMix, 0.0f, 1.0f);
}

void FXSlot::process(abd::synth::AudioBlockView buffer, int numSamples)
{
    if (!isActive() || numSamples <= 0)
        return;

    int numChannels = std::min(buffer.getNumChannels(), 2);
    if (numChannels == 0)
        return;

    // Pre-alocar unicamente si prepare() no se llamo o si faltan canales
    if (!buffersPrepared || wetBuffer.getNumChannels() < numChannels)
#if defined(ABD_EMBEDDED_STATIC)
        prepareBuffers(numChannels, std::clamp(numSamples, 1, ABD_EMBEDDED_MAX_BLOCK_SIZE));
#else
        prepareBuffers(numChannels, std::max(numSamples, 4096));
#endif

    // `Fx N Parameters`: los parametros que el EFECTO declara modulables,
    // con la cantidad de la matriz. Va ANTES de procesar, porque el efecto
    // recibe un bloque entero de una vez.
    //
    // Y POR QUE ES UNA CONSTANTE POR BLOQUE Y NO MUESTRA A MUESTRA. Porque
    // `FXBase::process` recibe el bloque entero: aplicar el parametro dentro
    // del bucle de mezcla llegaria tarde (el efecto ya ha leido sus
    // parametros) y aplicarlo antes, en cada muestra, solo haria que el
    // ultimo valor valiera para todo el bloque. Con bloques de 128 muestras
    // a 48 kHz son 2,7 ms, un 1,3% del periodo de un LFO de 5 Hz: no se
    // oye. Si algun dia hace falta muestra a muestra, el sitio es un
    // virtual de `FXBase` que sume la modulacion dentro del efecto, no
    // esto.
    //
    // Y EL VALOR BASE NO SE TOCA. Se escribe en el efecto, no en `params[]`:
    // si se escribiera en `params[]`, la modulacion se acumularia bloque a
    // bloque y el parametro se iria de la mano.
    //
    // Y SE ESCRIBE SIEMPRE, TAMBIEN CON CANTIDAD CERO. Esto no es
    // optimizar de mas, es lo que hace que SOLTAR la modulacion devuelva el
    // sonido a donde estaba: con la cantidad a cero lo que se escribe es
    // `params[idx]`, o sea el valor base, y el efecto vuelve a el. La
    // version anterior solo escribia cuando habia cantidad, asi que al
    // bajar la profundidad a cero --o al borrar la ruta-- el efecto se
    // quedaba clavado en el ultimo valor modulated que vio, que es un
    // mando que ya no responde a nada.
    //
    // Con un efecto que no declara nada el bucle no llega a correr: lo
    // unico que se paga es la llamada virtual, una por bloque.
    if (effect)
    {
        int indices[8] = {};
        const int n = effect->getModulationParams(indices, 8);

        for (int i = 0; i < n; ++i)
        {
            const int idx = indices[i];

            if (idx >= 0 && idx < 12)
                effect->setParameter(idx, std::clamp(params[idx] + paramMod, 0.0f, 1.0f));
        }
    }

    // Aplicar ganancia y mezcla wet/dry.
    // Delay (type 13) sigue la ley TC Electronic verificada en hardware DM12D:
    // al 50% de Mix tanto Dry como Echo 1 mantienen ganancia unitaria (1.0x) (verificado en C3_DELAY_T25..T75),
    // mientras que por encima de Mix=50 el Dry cae rápidamente (~ -9.3 dB en Mix=65,
    // verificado con stage_diff en DIFF_S3_DELAY_N36/N60).
    // Las reverbs TC Electronic (type 1..6, ej. HallRev en A007 con Mix=50, Gain=50) mantienen
    // ganancia wet unitaria desde el centro (min(1, mix*2)) y atenuación cuadrática dry ((1-mix)^2),
    // verificado con stage_diff en DIFF_S4_REVERB_N36/N60 (dryFeedthroughDb ~ -18.9 dB, wetToDryDb ~ +7.8 dB).
    const bool isReverbMix = (type >= 1 && type <= 6);
    const bool unityCenterWet = (type == 13) || isReverbMix;
    const float delayDryLin = std::min(1.0f, (1.0f - mix) * 2.0f);
    const float dryMixGain = (type == 13)  ? (delayDryLin * delayDryLin * delayDryLin)
                             : isReverbMix ? ((1.0f - mix) * (1.0f - mix))
                                           : (1.0f - mix);
    const float wetMixGain = unityCenterWet ? std::min(1.0f, mix * 2.0f) : mix;
    const float gainLin = (gain > 1.0f) ? (1.0f + (gain - 1.0f) * 2.0f) : gain;

    const int maxChunk = std::max(1, wetBuffer.getNumSamples());
    for (int offset = 0; offset < numSamples; offset += maxChunk)
    {
        const int chunkLen = std::min(maxChunk, numSamples - offset);
        wetBuffer.clear(0, chunkLen);

        const float *inL = buffer.getReadPointer(0, offset);
        const float *inR = (numChannels > 1) ? buffer.getReadPointer(1, offset) : buffer.getReadPointer(0, offset);
        float *outL = wetBuffer.getWritePointer(0);
        float *outR = (numChannels > 1) ? wetBuffer.getWritePointer(1) : wetBuffer.getWritePointer(0);

        effect->process(inL, inR, outL, outR, chunkLen);

        const float *chunkLevelMod =
            (levelMod != nullptr && offset + chunkLen <= levelModSamples) ? (levelMod + offset) : nullptr;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float *dry = buffer.getReadPointer(ch, offset);
            float *wet = wetBuffer.getWritePointer(ch);
            float *out = buffer.getWritePointer(ch, offset);

            for (int s = 0; s < chunkLen; ++s)
            {
                // `Fx N Level` entra AQUI, y no antes, porque este es el punto
                // donde el nivel se aplica de verdad. Va muestra a muestra, que
                // es lo que hace que un LFO en la ganancia no de escalones: el
                // mismo bucle que ya recorre el bloque, sin trabajo nuevo.
                const float nivel = gainLin * (1.0f + (chunkLevelMod != nullptr ? chunkLevelMod[s] : 0.0f));
                const float wetSample = std::isfinite(wet[s]) ? wet[s] : 0.0f;

                out[s] = (dry[s] * dryMixGain + wetSample * wetMixGain) * std::max(0.0f, nivel);
            }
        }
    }
}

void FXSlot::setModulatorInput(const float *modL, const float *modR, int numSamples)
{
    if (effect)
        effect->setModulatorInput(modL, modR, numSamples);
}

void FXSlot::setMatrixModulation(const float *level, float paramAmount, int numSamples)
{
    // El puntero se guarda, no se copia: el motor lo rellena en su propio
    // bucle muestra a muestra, y copiarlo aqui seria trabajar en el hilo de
    // audio por algo que ya existe. El llamante garantiza que `level` tiene
    // al menos `numSamples` elementos, que es lo mismo que garantiza ya con
    // `setModulatorInput`.
    levelMod = level;
    levelModSamples = numSamples;
    paramMod = paramAmount;
}

void FXSlot::reset()
{
    if (effect)
        effect->reset();
}

void FXSlot::syncParameters()
{
    if (!effect)
        return;
    int numParams = std::min(12, effect->getNumParameters());
    for (int i = 0; i < numParams; ++i)
        effect->setParameter(i, params[i]);
}

}  // namespace ABD
