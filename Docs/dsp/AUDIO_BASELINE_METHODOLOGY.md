# Metodología de Baselines de Audio Dorado (`audio:baseline`)

> **Tipo:** Metodología de test · **Alcance:** `audio:baseline` y `Tier1Gate` en toda la suite · **Estado:** Borrador (`2026-12-28`), pendiente de revisión

## 1. Qué es una baseline

Una baseline es la referencia dorada del sonido de un motor:
4 tomas MIDI fijas renderizadas a 48 kHz durante 1.5 s, con
sus métricas y su `pcmSha256` guardados en JSON. Su función
es detectar regresiones de DSP: si el motor suena distinto,
la baseline lo dice con un número, no con una opinión.

Implementación: `Code/Testing/AudioBaselineSuite.h` ("Fixed-MIDI
4-take audio baseline capture & regression check (48 kHz,
1.5 s)"). Antes de este documento, `Docs/` solo mencionaba las
baselines de pasada en 3 sitios sin describir el procedimiento
(`Docs/dsp/ANALOG_FILTERS_DESIGN_AND_INTEGRATION.md:234`,
`Docs/factory/12_ROADMAP_EXCELENCIA_TIER1_INFRAESTRUCTURA.md:47`,
`Docs/integration/SCRIPTS_AND_TOOLING_GUIDE.md:24`).

## 2. Las 4 tomas (exactas)

`runBaselineSuite` renderiza siempre estas 4 tomas, en este
orden, con `prepare` a 48 kHz, bloque de 64 muestras y 1125
bloques (72000 muestras = 1.5 s):

| Toma | `presetIndex` | Variante de respaldo |
| :--- | :--- | :--- |
| `init` | `-1` (sin preset) | `0` |
| `factory_0` | `0` | `0` |
| `factory_1` | `1` | `1` |
| `factory_2` | `2` | `2` |

El guion MIDI es fijo para las 4 tomas:

- Bloque 0: `noteOn` 60 (vel. 0.90), 64 (vel. 0.72) y 67
  (vel. 0.55).
- Bloque 150: pitch bend hacia arriba.
- Bloque 300: `noteOn` 72 (vel. 0.95) + aftertouch de canal 96.
- Bloque 450: pitch bend al centro + aftertouch 0.
- Bloque 650: `noteOff` de 60, 64, 67 y 72.

Si un preset de fábrica no carga, se aplica el respaldo:
se mueven los 2 primeros parámetros continuos no ocultos a
fracciones del rango. Variante 1: `0.35` y `0.65`. Variantes
0 y 2: `0.70` y `0.25`.

Métricas por toma: `rmsL`, `rmsR`, `rmsMono`, `peakL`,
`peakR`, `spectralCentroidHz`, `nanInfCount`, `pcmSha256` y
`spectrum32` (32 bandas).

## 3. Formato del JSON

`Tests/fixtures/audio_baseline.json` (o `tests/fixtures/`,
según el repo; lo resuelve `resolveBaselineJsonPath` en
`Scripts/audit/audio_baseline.mjs`):

```json
{
  "schemaVersion": 1,
  "schema": "abd.audioBaseline.v1",
  "engineId": "sys1m_synth",
  "sampleRate": 48000,
  "blockSize": 64,
  "durationSec": 1.5,
  "thresholds": { "maxRmsDiffDb": 0.1, "minSpectralCorrelation": 0.999 },
  "takes": [ "... 4 tomas con sus métricas y pcmSha256 ..." ]
}
```

Los WAV por toma son artefactos de captura, no se
commitean: en el clon hay `0` ficheros `.wav` (verificado
`2026-12-28`). El JSON es el artefacto versionado.

## 4. Criterios de aceptación

`verifyBaselineSuite` compara toma a toma contra el JSON
guardado y falla al primer incumplimiento:

1. El número de tomas debe coincidir.
2. `nanInfCount > 0` falla ("non-finite samples").
3. Si la toma esperada es silencio (`rmsMono <= 1e-5`), la
   real debe ser silencio también (`rmsMono <= 1e-4`).
4. En caso contrario: diferencia RMS en mono `<= 0.10 dB`
   (`kBaselineMaxRmsDiffDb = 0.10`) y correlación espectral
   `>= 0.999` (`kBaselineMinSpectralCorr = 0.999`).

No hay tolerancia negociable por sinte: los umbrales son los
mismos para toda la flota.

## 5. Comandos

Registrado como `audio:baseline` (categoría `audit`) en
`Scripts/abd-tools.mjs:49`, implementado en
`Scripts/audit/audio_baseline.mjs`:

```text
node Scripts/abd-tools.mjs audio:baseline --check    # verifica contra el JSON guardado
node Scripts/abd-tools.mjs audio:baseline --capture  # recaptura el JSON (acto deliberado)
```

Por debajo, ambos delegan en el binario `Tier1Gate`
(`--check-baseline` / `--capture-baseline` en
`Code/Testing/SynthTier1GateMain.cpp`).

`synth:certify` ejecuta la comprobación de baseline cuando
existen el JSON y el binario `Tier1Gate`, y falla la
certificación si la baseline falla
(`Scripts/audit/synth_certify.mjs:103-111`). Matiz: si el
JSON no existe o no hay binario, la comprobación se omite,
no falla. `audio:baseline --check`, en cambio, devuelve
código 1 si falta el JSON (`missing_baseline`) o si la
comparación falla. Para un sinte con baseline, ambos deben
estar en verde.

## 6. Cuándo recapturar

Solo cuando el DSP cambia de forma intencionada (nueva ley
ACB, nuevo bloque, corrección de sonido). La recaptura es un
acto deliberado: se ejecuta `--capture`, se revisa el diff
del JSON (los nuevos `pcmSha256` y métricas) y se commitea
con el cambio de DSP que lo justifica. Nunca se edita el
JSON a mano y nunca se recaptura para hacer pasar un `--check`
en rojo sin entender el cambio de sonido.

## 7. Estado actual

En el Paso 0.1 se capturaron baselines para 19 sintes
(verificado `2026-12-28` en clones frescos: 19 ficheros
`audio_baseline.json`). Todo cambio de DSP posterior (Fase 5,
núcleo versionado, DOC-002, UnitKit) se verificó contra
ellas sin recapturar: los JSON siguen idénticos a los del
Paso 0.1.

## 8. Referencias

- `Code/Testing/AudioBaselineSuite.h` (tomas, umbrales,
  verificación)
- `Code/Testing/AudioBaselineMath.h` (matemática de
  comparación)
- `Code/Testing/SynthTier1GateMain.cpp` (driver `--check-baseline`)
- `Scripts/audit/audio_baseline.mjs` (CLI `audio:baseline`)
- `Scripts/audit/synth_certify.mjs` (gate en certificación)
- `Docs/factory/09_CHECKLIST_CREACION_Y_MIGRACION_ZERO_JUCE.md`
  (paso 7: baseline, WASM y certificación)
- `Docs/dsp/ACB_MODELING_METHODOLOGY.md` (qué cambia el sonido)
