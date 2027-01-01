# Encargo: mediciones ACB y comparativa A/B de ABDOMtrx6k frente a matrix-6000

> **Tipo:** Encargo de medicion ACB y corpus A/B · **Alcance:** Leyes DSP CEM3396/Matrix-1000 y tomas de referencia `matrix-6000` para `ABDOMtrx6k` · **Estado:** Pendiente de ejecucion por Freebuff · **Fecha:** 2027-01-01

## 1. Objetivo

1. **Medir empiricamente las curvas, envolventes, modulaciones y respuestas del filtro/oscilador** del simulador de referencia en `D:\desarrollos\ABDSynths\_RESOURCES\oberheim\matrix-6000` (GPL-3.0, compilado localmente **fuera de Git** como oraculo de caja negra) y compararlas 1:1 contra nuestro plugin `ABDOMtrx6k.vst3` (100 % MIT clean-room) usando `ABDAudioLab_Cli.exe`.
2. **Aislar discrepancias numericas concretas** (centroides espectrales, dB por banda, tiempos ADSR `10-90 %`, caida de graves por resonancia, curvas de amplitud de matriz y parches complejos) para calibrar `ABDShared/Code/SynthEngines/Matrix6k/Matrix6kCurves.h` y `Matrix6kVoice.cpp` sin copiar una sola linea de codigo GPL.
3. **Conservar el corpus WAV y el host auxiliar fuera de Git** en `D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\`.

---

## 2. Material de partida y herramientas

- **Oraculo de referencia (solo lectura, `GPL-3.0-only`):**
  - `D:\desarrollos\ABDSynths\_RESOURCES\oberheim\matrix-6000\app\engine\` (`mx_synth.c`, `mx_cem.c`, `mx_board.c`, `os.c`, `os_voice.c`, `os_tables.c`)
  - `D:\desarrollos\ABDSynths\_RESOURCES\oberheim\matrix-6000\app\host\hostio.c` (escritor WAV 16-bit PCM)
  - No requiere ROM de Oberheim: `mx_synth_init(&s, NULL, NULL)` + `os_ram_power_on(&s.m)` + `mx_synth_start(&s)` arranca el OS abierto del proyecto a `MX_RATE = 44100.0f`.
- **DUT (`ABDOMtrx6k.vst3`):**
  - `D:\desarrollos\ABDSynths\ABDOMtrx6k\build-dry\Release\ABDOMtrx6k.vst3`
  - Incluye receptor RT-safe de tramas SysEx Oberheim (`0x01` / `0x0D` 275 bytes, `0x06` Remote Parameter Edit, `0x0B` Matrix Bus Edit) via `handleRawMidi` y `Matrix6kFxRack` en bypass por defecto.
- **Herramienta metrologica:**
  - `ABDAudioLab_Cli.exe`: `D:\desarrollos\ABDSynths\ABDAudioLab\build\ABDAudioLab_Cli_artefacts\Release\ABDAudioLab_Cli.exe` (`v2.1.0`, soporta `vst3 render --sysex`, `compare --align`, `--manifest`, `pitch`, `self_osc`, `keytrack`, `filter --submode psd`, `envelope`, `modulation`, `knob_law`).
- **Metodologia de la suite:**
  - `D:\desarrollos\ABDSynths\ABDShared\Docs\dsp\ACB_MODELING_METHODOLOGY.md`
  - `D:\desarrollos\ABDSynths\ABDShared\Docs\dsp\AUDIO_BASELINE_METHODOLOGY.md`

---

## 3. Compilacion del oraculo de referencia (fuera de Git)

Todo el codigo auxiliar del host de referencia y el binario compilado deben crearse exclusivamente en:
`D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\ref_host\`

### 3.1 Trampas criticas al compilar `matrix-6000` en Windows

1. **No usar comodin `engine/*.c`:** `engine/mx_board.c` ya hace `#include` de `m6809.c`, `pit8254.c` y `mx_machine.c`. Compilar esos tres ficheros por separado provoca errores de simbolos duplicados. Compilar **unicamente** estas 6 unidades del motor mas `hostio.c` y tu driver `ref_render_syx.c`:
   - `engine\mx_synth.c`
   - `engine\mx_cem.c`
   - `engine\mx_board.c`
   - `engine\os.c`
   - `engine\os_voice.c`
   - `engine\os_tables.c`
   - `host\hostio.c`
2. **Temporizacion del puerto ACIA (`os.c`):** el OS emulado lee bytes MIDI a `BYTE_CYCLES = 160` ciclos sobre reloj de `2 MHz` (`12.500 bytes/s`). Una trama `.syx` de 275 bytes tarda `~22 ms` en drenarse y recompilar `OS_EDIT`. Tu driver `ref_render_syx.c` debe:
   - Enviar los bytes de `.syx` con `mx_midi_put(&s.m, byte)`
   - Renderizar **al menos `0.25 s`** (`44 * 256 = 11264` muestras a `44100 Hz`) antes de enviar `NoteOn`, para garantizar que la trama completa y el recompilado de voz hayan terminado.
3. **Frecuencia de muestreo comun (`44100 Hz`):** el oraculo corre fijo a `MX_RATE = 44100.0f`. Pasa `--sr 44100` a `ABDAudioLab_Cli.exe vst3 render` para comparar ambos motores sin resampleo.
4. **Nivel de salida:** si `ref_render_syx.c` exporta 32-bit float o 16-bit PCM via `wav_write`, usa `--normalize-gain` solo cuando el ensayo compare forma espectral/envolvente y conserva el delta RMS bruto sin normalizar para calibrar ganancia (`VCA1`, `dco_mix`, `masterVolume`).

### 3.2 Comando de compilacion MSVC (`x64 Native Tools` / `vcvars64.bat`)

```powershell
$REF_APP = "D:\desarrollos\ABDSynths\_RESOURCES\oberheim\matrix-6000\app"
$OUT_DIR = "D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\ref_host"
cl /nologo /O2 /std:c11 /fp:precise /D_CRT_SECURE_NO_WARNINGS `
  /I"$REF_APP\engine" /I"$REF_APP\host" `
  "$OUT_DIR\ref_render_syx.c" `
  "$REF_APP\host\hostio.c" `
  "$REF_APP\engine\mx_synth.c" `
  "$REF_APP\engine\mx_cem.c" `
  "$REF_APP\engine\mx_board.c" `
  "$REF_APP\engine\os.c" `
  "$REF_APP\engine\os_voice.c" `
  "$REF_APP\engine\os_tables.c" `
  /Fe:"$OUT_DIR\ref_matrix6k_render.exe"
```

---

## 4. Convenciones de almacenamiento y formato

- **Directorio de corpus (siempre fuera de Git):** `D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\`
  - `syx\` — estimulos `.syx` de 275 bytes (`F0 10 06 0D 00 ... F7`) compartidos entre REF y DUT
  - `ref_host\` — `ref_render_syx.c` + `ref_matrix6k_render.exe`
  - `00_transport\` — prueba de puerta `.syx` + determinismo
  - `01_oscillators/` — DCO1/DCO2, Shape, PW, Detune, Mix, Sync, Noise
  - `02_filters/` — VCF Cutoff, Resonance, Self-Osc, Keytrack, VCF FM
  - `03_envelopes_lfo/` — DADSR, LFO 1/2, Ramps, Portamento
  - `04_vca_matrix/` — VCA1, VCA2, y las 4 curvas de profundidad de matriz
  - `05_complex_presets/` — 8 patches musicales de sala limpia x 4 estimulos MIDI (32 tomas)
  - `manifest.json` — indice maestro compatible con `ABDAudioLab_Cli.exe --manifest`

---

## 5. Fases de medicion A/B (`F0` a `F5`)

Cada estimulo de `F0..F5` se genera como un `.syx` de **275 bytes** (opcode `0x0D`, Edit Buffer) usando un generador Python limpio que empaqueta los 134 bytes de patch en nibbles LSB/MSB + checksum 7-bit, alimentando exactamente el mismo fichero `.syx` a `ref_matrix6k_render.exe` y a `ABDAudioLab_Cli.exe vst3 render --plugin ABDOMtrx6k.vst3 --sr 44100 --warmup-sec 0.25 --sysex <file.syx>`.

### Fase 0 — Puerta de transporte y afinacion base

1. Generar `init_saw_a4.syx` (DCO1 Saw, `dco1_freq=0`, `vcf_freq=127`, `vcf_res=0`, `vca1_level=63`, `env2` gate plano `0/0/63/0`).
2. Renderizar nota `69` (`A4`, vel `100`, `note-off-sec 1.0`, `dur-sec 1.3`) en REF y DUT.
3. Verificar con `ABDAudioLab_Cli --mode pitch --midi-note 69` que ambos dan `~440.0 Hz` (`|cents| < 5`).
4. Generar `init_vcf_closed.syx` (`vcf_freq=25`) y verificar con `compare` que DUT responde al `.syx` con fuerte caida de agudos y RMS respecto a `init_saw_a4.syx`.

### Fase 1 — Osciladores CEM3396 y Wave Converter (`01_oscillators/`)

- **Pitch tracking:** `C1..C7` (MIDI `24, 36, 48, 60, 72, 84, 96`) -> `--mode pitch`.
- **Waveshape Saw -> Tri:** `dco1_shape` en `0, 16, 32, 48, 63` (Pulse off, Saw on) -> relacion `even/odd` y centroide.
- **Pulse Width (`dco1_pw`):** `4, 16, 31, 48, 60` (Pulse on, Saw off) -> `dutyCyclePercent` y `--mode knob_law`.
- **DCO2 Detune (`dco2_detune`):** `-31, -16, -4, 0, +4, +16, +31` con ambos DCOs al 50 % -> frecuencia de batido (`--mode modulation` / FFT).
- **DCO Mix (`dco_mix`):** `0, 16, 31, 48, 63` (DCO1 vs DCO2 diferentes octavas) -> balance espectral y curva en dB.
- **Sync (`sync_mode` 0..3):** `Off, Soft, Medium, Hard` con `dco2_freq = +7` semitonos.
- **Noise (`dco2_waves` bit noise):** espectro plano/color del ruido del `os`/`mx_cem`.

### Fase 2 — Filtro CEM3396 4-Polos y VCF FM (`02_filters/`)

- **Barrido Cutoff (`vcf_freq`):** 17 puntos (`0, 8, 16, ..., 127`) con `vcf_keyb=0`, `vcf_res=0`, usando DCO2 Noise (o DCO1 Saw `C2`) -> `--mode filter --submode psd` y ajuste `knob_law` (`Hz` vs `vcf_freq`).
- **Resonancia y caida de graves (`vcf_res`):** `0, 16, 32, 48, 56, 63` en `vcf_freq=55` (`C2` Saw) -> caida de fundamental (bass drop) y Q de pico.
- **Auto-oscilacion:** ambos DCOs apagados (`dco_mix` / waves off), `vcf_res=63`, `vcf_freq` en `40, 60, 80, 100` -> `--mode self_osc` (umbral y afinacion en Hz).
- **Keytracking (`vcf_keyb` = `0, 1, 2`):** notas `C2, C3, C4, C5` -> `--mode keytrack`.
- **VCF FM (`vcf_fm`):** `0, 16, 32, 48, 63` con DCO1 Saw `C3` y filtro cerrado a mitad -> bandas laterales y centroide.

### Fase 3 — Envolventes DADSR, LFOs, Ramps y Portamento (`03_envelopes_lfo/`)

- **Attack / Decay / Release:** puntos `0, 8, 16, 24, 32, 44, 56, 63` en Env2 (VCA) y Env1 (VCF) -> `--mode envelope` (`attackMs`, `decayMs`, `releaseMs`, `sustainDb`) + `--mode knob_law`.
- **Sustain (`0, 16, 32, 48, 63`)** y **Delay (`0, 16, 32, 48`)**.
- **Modos de disparo:** `DADR` y `Free Run`.
- **LFO1/LFO2 Speed (`0, 16, 32, 48, 63`)** y ondas (`Tri, Up Saw, Dn Saw, Sqr, Rand, Noise, Sampled`) -> `--mode modulation` (`rateHz`).
- **Portamento (`porta_rate` `16, 32, 48`)** y `lag_mode` (`Const Speed, Const Time, Expo 1, Expo 2`) en salto `C2 -> C4`.

### Fase 4 — Doble VCA y Curvas de Matriz de Modulacion (`04_vca_matrix/`)

- **VCA1 (`vca1_level`):** `0, 8, 16, 24, 32, 40, 48, 56, 63` -> ganancia relativa en dB (`--mode gain_snr` + `--mode knob_law`).
- **4 curvas de profundidad de matriz (`amount` = `4, 12, 24, 36, 45, 54, 63` y signos negativos):**
  - `AMT_PITCH`: Env3 (o LFO constante) -> DCO1 Pitch
  - `AMT_VCF`: Env3 -> VCF Cutoff
  - `AMT_SHAPE_PW`: Env3 -> DCO1 PW / Shape
  - `AMT_OTHER`: Env3 -> VCA1 / DCO Mix

### Fase 5 — Bateria de 8 Patches Complejos A/B (`05_complex_presets/`)

Disenar 8 patches originales en sala limpia (`.syx` de 275 bytes):
1. `P01_Brass_Poly` — Dos saws desafinadas, filtro barrido por Env1 + Keytrack
2. `P02_Deep_Bass` — Unison/Mono o grave rotativo, filtro resonante, decay rapido
3. `P03_Sync_Lead` — Hard Sync + Env1 barriendo DCO2 Pitch
4. `P04_VCF_FM_Bell` — DCO1 -> VCF FM alto + envolvente percusiva
5. `P05_PWM_Strings` — DCO1+DCO2 PWM cruzado por LFO1/LFO2 + ataque lento
6. `P06_SelfOsc_Zap` — Auto-oscilacion VCF + Pitch/Filter Env rapido
7. `P07_SampleHold_Seq` — LFO Sampled/Random modulando VCF + Shape
8. `P08_Ramp_Pad` — Ramp1/Ramp2 modulando mezcla y filtro

Estímulos MIDI por patch (`4` tomas x `8` patches = `32` tomas):
- `N1_Low` (`C2` = 36, vel 100, gate 1.5 s, total 2.8 s)
- `N2_Mid` (`C3` = 48, vel 100, gate 1.5 s, total 2.8 s)
- `N3_High` (`C5` = 72, vel 100, gate 1.5 s, total 2.8 s)
- `N4_Chord` (`C3+E3+G3+B3`, vel 75/90/105/115, gate 1.5 s, total 3.0 s)

Comparar las 32 parejas con `ABDAudioLab_Cli.exe --manifest` ejecutando `compare --align` (registrando `esrDb`, `spectralCorrelation`, `bands5Db`, `dominantBandIssue` y delta RMS bruto).

---

## 6. Entregables esperados de Freebuff

1. Corpus WAV + `ref_host/` + `manifest.json` en `D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\` (**fuera de Git**).
2. `D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDOMtrx6k\MEASUREMENTS_MATRIX6K.md`: tablas numericas de `F0..F4`, expresiones `knob_law` candidatas y discrepancias encontradas frente a `Matrix6kCurves.h`.
3. `D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDOMtrx6k\AB_COMPARISON_MATRIX6K.md`: tabla A/B completa de las 32 tomas de `F5` con ranking de prioridades para la siguiente pasada de calibracion.

## 7. Reglas de sala limpia

- **0 % codigo GPL en repositorios:** prohibido copiar codigo, tablas, constantes o parches desde `_RESOURCES\oberheim\matrix-6000` hacia `ABDShared` o `ABDOMtrx6k`. Toda calibracion posterior en `Matrix6kCurves.h` debe expresarse como leyes fisicas/matematicas ajustadas a partir de mediciones de caja negra (p. ej. regresiones `knob_law` de `ABDAudioLab_Cli`).
- **0 WAVs ni binarios de referencia en Git.**
- **No tocar ficheros de `Sys8` ni otros proyectos en `ABDShared`.**
