# Metodología de Modelado ACB (`Analog Circuit Behavior`)

> **Tipo:** Metodología DSP · **Alcance:** Modelado ACB en `ABDShared` (motores `Sys1m` y futuros) · **Estado:** Borrador (`2026-12-28`), pendiente de revisión

## 1. Qué significa ACB en esta suite

ACB es reproducir el comportamiento del circuito analógico
original mediante leyes empíricas medidas en el hardware,
implementadas como C++20 determinista (`0 %` JUCE, `0` heap en
render, WASM-safe). No es imitar de oído ni estimar curvas:
cada ley tiene detrás una medida con valor, punto de medida y
fuente. Una ley sin medida no existe: el parámetro queda
marcado pendiente, no se inventa.

> **Nota histórica:** la palabra `ACB` no aparecía en ningún
> documento de `Docs/` antes de este documento (verificado
> `2026-12-28` sobre `691095f`: `0` ocurrencias). El método
> vivía solo en código: `Code/SynthEngines/Sys1m/Sys1mCurves.h`,
> `Code/DspCore/DspSys1mAcbFilter.h` y
> `Code/SynthEngines/Sys1m/Sys1mEngine.h`. Este documento lo
> pone por escrito por primera vez.

## 2. La cadena completa

La cadena ACB tiene cuatro eslabones, en este orden. Saltarse
uno rompe la trazabilidad y la baseline deja de significar nada.

```text
capturas a 96 kHz -> leyes empíricas -> curvas y LUTs -> baselines doradas
```

### 2.1 Capturas a 96 kHz

La medida se hace con `ABDAudioLab` según
`Docs/projects/ABDAudioLab/HARDWARE_CAPTURE_AND_EXCITATION_PROTOCOLS.md`
(48 líneas): control MIDI CC, operador manual, respaldo FSK y
secuencias de excitación con reseteo determinista y pacing
DIN-5. El corpus (WAV 96 kHz y JSON de análisis) vive fuera de
Git en `<SuiteWorkspaceRoot>/_captures/<Modelo>/`; dentro del
repo solo van informes resumidos y el fixture mínimo
`Tests/fixtures/golden_audio.json` (`< 50 KB`).

### 2.2 Leyes empíricas

Una ley es una fórmula con sus puntos de medida. Ejemplos
reales del SYSTEM-1m, todos en
`Code/SynthEngines/Sys1m/Sys1mCurves.h`:

- PWM de la cuadrada frente a Color: medido `50.34 %` con CC0
  y `96.19 %` con CC127; ley `0.5034 + 0.4585 * color`,
  limitada a `[0.50, 0.965]` (`Sys1mCurves.h:18`).
- Detune supersaw: meseta de hardware en torno a `28 cents`
  subiendo al final hasta unos `136 cents` con Color al 100 %;
  ley `28.0 + 108.0 * u^4` (`Sys1mCurves.h:24`).
- Mezcla `mix_osc1`: calibrada a la medida `-62.11 dB` en 0 y
  `-16.52 dB` en 127 (`Sys1mCurves.h:37`).
- Bloque de leyes calibradas con hardware a 96 kHz
  (`audit_fixups2_20261226`, `Sys1mCurves.h:71`).

Cada ley nueva se escribe igual: comentario con la medida y
la fórmula debajo. Sin comentario de medida, la ley no se
acepta en revisión.

### 2.3 Curvas y LUTs

Las leyes se materializan como curvas (`*Curves.h`) o tablas
(`Sys1mLutTables.gen.h`, generado). En el contrato, una ley
implementada como tabla o tramos se declara `"Lut"` o
`"PiecewiseLinear"`, nunca `"Exp"` falso (invariante del
router, `Docs/00_LLM_ROUTER.md` §1, `CddParamTranslator.h`
`kParamLaws`). La traducción Wire/Normalizado/Dominio físico
vive en `*ParamSpecs.js` con paridad N/N.

### 2.4 Baselines doradas

La baseline es la prueba de que el modelo suena igual que
ayer: `audio:baseline` captura 4 tomas fijas a 48 kHz y las
compara con umbrales `0.10 dB` y `0.999`. Procedimiento y
criterios en `Docs/dsp/AUDIO_BASELINE_METHODOLOGY.md`. Un
cambio de ley es un cambio de DSP: obliga a recapturar la
baseline de forma deliberada, nunca silenciosa.

## 3. Bloques canónicos ACB del SYSTEM-1m

El motor de referencia es `Code/SynthEngines/Sys1m/` (20
ficheros). Sus bloques:

- **Oscilador** (`Sys1mOscillator.h:2`): 12 ondas ACB (6
  estándar + 6 extendidas + divisor de sub), supersaw de 7
  voces (`kNumSuperVoices = 7`), sync como fase esclava.
- **Filtro** (`Code/DspCore/DspSys1mAcbFilter.h:2`): HPF de 1
  polo (`6 dB/oct`) en serie + LPF ladder OTA de 4 polos
  ZDF/TPT con oversampling 2x (`-24/-12 dB`). Alias promovido
  en `Code/SynthEngines/Sys1m/Sys1mFilter.h`.
- **Voz** (`Sys1mVoice.h`): una voz analógica virtual ACB por
  nota, `0` heap, WASM-safe.
- **Scatter** (`Sys1mScatter.h`): rebanador AIRA de 16 pasos
  sincronizado a tempo (stutter/reverse).
- **Curvas** (`Sys1mCurves.h`): leyes medidas del §2.2.

La cobertura documental del SYSTEM-1m era mínima (solo 3
menciones en `Docs/`); el precedente es código, no relato.
Este documento y `Docs/projects/ABDRSYS8/RESEARCH_BRIEF.md`
empiezan a corregirlo.

## 4. Ejemplo trabajado: JUNO-106 (KR106)

`Docs/projects/ABDJUNiO601/ANALOG_MODELING_RESEARCH_KR106.md`
(938 líneas) es el único documento que muestra el método
completo para un sinte: §1 hallazgos DSP y fórmulas (DCO,
VCF OTA, ADSR dual, chorus BBD), §4 inversión de SysEx, §5
preservación de calibración y §6 fórmulas y trucos (VCF con
keytracking, ADSR emulando la CPU uPD7811G, resolutor
Newton-Raphson de saturación OTA).

Su cabecera advierte lo que hay que advertir: "no verificada
contra hardware en esta revisión". Un estudio sin verificar
es un punto de partida, no una ley. Su documento hermano
`Docs/projects/ABDJUNiO601/HARDWARE_CALIBRATION_REFERENCE.md`
se autodefine como catálogo de parámetros, no como guía de
modelado, y deja pendiente fijar el método (interpolador PCHIP
entre puntos medidos) y la deuda de oversampling (1x por
defecto).

## 5. Reglas duras

1. Ninguna ley sin medida (valor, punto de medida, fuente).
2. Lo no medido se marca pendiente; no se estima ni se copia
   de otro modelo sin decirlo.
3. Todo bloque ACB nuevo es C++20, RT-safe, `0` heap en
   render, `0 %` JUCE, WASM-safe, `< 300` líneas por archivo.
4. Todo cambio de ley recaptura la baseline y se revisa el
   nuevo `pcmSha256` (nunca se edita el JSON a mano).
5. La spec SysEx del modelo es la plantilla de verdad del
   mapa de parámetros (ver
   `Docs/factory/13_NEW_MODEL_RESEARCH_PROTOCOL.md`).

## 6. Checklist para un bloque ACB nuevo

- [ ] Medida registrada (valor, punto, fuente, fecha).
- [ ] Ley con comentario de medida en `*Curves.h`.
- [ ] Curva o LUT generada; contrato con `"Lut"` o
      `"PiecewiseLinear"` donde toque.
- [ ] Test C++ del bloque (notas, silencio, serialización).
- [ ] Baseline recapturada y en verde.
- [ ] Fila en este documento si el bloque es canónico.

## 7. Referencias

- `Code/SynthEngines/Sys1m/Sys1mCurves.h` (leyes medidas)
- `Code/DspCore/DspSys1mAcbFilter.h` (filtro ACB)
- `Code/SynthEngines/Sys1m/Sys1mOscillator.h` (oscilador ACB)
- `Docs/dsp/AUDIO_BASELINE_METHODOLOGY.md` (baselines)
- `Docs/factory/13_NEW_MODEL_RESEARCH_PROTOCOL.md`
  (hardware -> spec de modelo)
- `Docs/projects/ABDJUNiO601/ANALOG_MODELING_RESEARCH_KR106.md`
  (ejemplo trabajado Juno-106)
- `Docs/projects/ABDAudioLab/HARDWARE_CAPTURE_AND_EXCITATION_PROTOCOLS.md`
  (capturas)
- `Docs/integration/SYNTH_ENGINE_INTEGRATION_GUIDE.md`
  (Definition of Done de 10 pasos)
