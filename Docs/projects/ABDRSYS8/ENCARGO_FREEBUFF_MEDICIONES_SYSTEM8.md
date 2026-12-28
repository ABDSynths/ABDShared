# Encargo: mediciones ACB y corpus A/B del Roland SYSTEM-8

> **Tipo:** Encargo de medición ACB y corpus A/B · **Alcance:** Leyes DSP/LUTs y tomas de referencia del Roland SYSTEM-8 para `ABDRSYS8` · **Estado:** Pendiente de ejecución por Freebuff · **Fecha:** 2026-12-28

## Objetivo

1. **Medir empíricamente las curvas y LUTs reales del Roland SYSTEM-8** (siguiendo `ABDShared/Docs/dsp/ACB_MODELING_METHODOLOGY.md`: capturas 96 kHz -> leyes empíricas -> curvas/LUTs -> baselines), usando **prioritariamente el VST2 v1.3.3** (`C:\Program Files\Roland VS\SYSTEM-8\SYSTEM-8(VST2 64bit).dll` con el host VST2 propio de Freebuff) si el VST3 v1.4.1 (`C:\Program Files\Roland\SYSTEM-8\SYSTEM-8.vst3`) sigue dando problemas, o ambos si el VST3 responde correctamente a MIDI CC.
2. **Grabar y conservar todas las tomas WAV sin pérdida + `manifest.json`** fuera de Git en `D:\desarrollos\ABDSynths\_captures\SYSTEM-8\`, incluyendo una **batería de presets complejos reproducibles en múltiples notas y variaciones** (Dry/Wet, barridos de filtro y cambios de variación) para ejecutar exactamente las mismas pruebas sobre `ABDRSYS8` y comparar audio, espectro y envolvente 1:1 para cazar errores y mejoras.

## Material de partida (en este PC)

- Documentación del proyecto en `D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDRSYS8\`:
  - `SYSEX_MAP.md` (mapa SysEx 114/189, hallazgos VST2 v1.3.3 vs VST3 v1.4.1)
  - `PARAMETER_INVENTORY.md` (189 parámetros con nombre, sección, rango y CC)
  - `DRAFT_NOTES.md` (v0.2.0, decisiones pendientes 17–22)
  - `S8P_LAYOUT.md` (formato de bancos `.s8p`)
  - `SYSTEM-8_MIDI_Implementation_Chart_1.02.pdf` y `SYSTEM-8_Reference_Manual_v130_eng04.pdf`
- Metodología de la suite:
  - `D:\desarrollos\ABDSynths\ABDShared\Docs\dsp\ACB_MODELING_METHODOLOGY.md`
  - `D:\desarrollos\ABDSynths\ABDShared\Docs\dsp\AUDIO_BASELINE_METHODOLOGY.md`
  - `D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDAudioLab\HARDWARE_CAPTURE_AND_EXCITATION_PROTOCOLS.md`
- Binarios y herramientas:
  - VST2 v1.3.3: `C:\Program Files\Roland VS\SYSTEM-8\SYSTEM-8(VST2 64bit).dll`
  - VST3 v1.4.1: `C:\Program Files\Roland\SYSTEM-8\SYSTEM-8.vst3`
  - `ABDAudioLab_Cli.exe`: `D:\desarrollos\ABDSynths\ABDAudioLab\build-dry\Release\ABDAudioLab_Cli.exe`
- Banco `.s8p` de referencia local:
  - `D:\desarrollos\ABDSynths\_RESOURCES\roland\system-8\SYSTEM-8_Sound_Bank_For_V120\S8_V120_Pat.s8p`

## Convenciones de almacenamiento y formato de captura

- **Directorio de corpus (siempre fuera de Git):** `D:\desarrollos\ABDSynths\_captures\SYSTEM-8\`
  - `00_transport/` — pruebas de puerta VST2 vs VST3
  - `01_oscillators/` — osciladores y mixer (96 kHz)
  - `02_filters/` — filtros y HPF (96 kHz)
  - `03_envelopes_lfo/` — envolventes, LFO y expresión (96 kHz)
  - `04_effects/` — efectos y Amp Tone (96 kHz)
  - `05_complex_presets/` — batería de presets complejos A/B (48 kHz)
  - `06_baseline_4take/` — baseline de 4 tomas (48 kHz)
  - `manifest.json` — índice maestro con: `plugin`, `version`, `sampleRate`, `blockSize`, `midiChannel`, y por cada toma: `id`, `phase`, `wav`, `sha256`, `ccState` completo (o referencia de preset), `midiEvents` exactos en segundos/samples, `rmsDb`, `peakDb` y `metrics`.
- **Formatos WAV:**
  - Fases 1–4 (leyes DSP/LUTs): WAV estéreo **96 kHz, 32-bit float**.
  - Fases 5–6 (presets complejos A/B y baseline): WAV estéreo **48 kHz, 32-bit float** (alineado 1:1 con `Tier1Gate` / `audio:baseline` sin resampleo; opcionalmente también copia a 96 kHz si no complica la campaña).
- **Reseteo determinista entre ensayos:**
  1. `CC123` (All Notes Off) -> `CC121` (Reset All Controllers) -> `CC120` (All Sound Off).
  2. Envío explícito del vector completo de CCs del parche base.
  3. Drenaje de silencio suficiente (`>= 0.5 s` en tomas dry; `>= 3.0 s` tras Delay/Reverb).
- **Validación automática de tomas:** rechazar y reintentar cualquier toma con muestras `NaN`/`Inf`, silencio inesperado o `maxAbsDiff == 0` al variar un parámetro activo.

## Fases de medición

### Fase 0 — Puerta de transporte (VST2 prioritario vs VST3)

1. Verificar si `SYSTEM-8(VST2 64bit).dll` y/o `SYSTEM-8.vst3` responden a los **75 MIDI CC** de la Chart 1.02.
   - Prueba mínima: nota `C3` (MIDI 48, vel 100) con `CC3` (Cutoff) a `0`, `64` y `127`; `CC46` (OSC1 Wave); `CC51` (Filter Variation); `CC91` (Reverb Level). Comprobar que `maxAbsDiff > 0` respecto a la toma base.
2. Comprobar si aceptan `Program Change` / `Bank Select` (`CC0`/`CC32` + PC) o chunks VST2 (`effSetChunk`), y anotar cualquier diferencia de comportamiento o parámetro entre VST2 v1.3.3 y VST3 v1.4.1 (en particular `03 00 00 7C` `CIRCUIT MOD`/Condition y `03 00 00 68` `PORTA TYPE`, documentados en `SYSEX_MAP.md` §11).
3. **Regla de parada:** si ninguno de los dos plugins responde a MIDI CC por eventos del host, documentar el resultado negativo y la vía alternativa (p. ej. puerto MIDI virtual `winmm` / Reaper) antes de grabar barridos inválidos.

### Fase 1 — Osciladores y Mixer (96 kHz)

- **Parche Init limpio de partida:** LPF `-24 dB` abierto (`CC3=127`, `CC9=0`, `CC79=0`), Amp ADSR `0/0/127/0`, FX a `0`, profundidades de LFO y Pitch Env en centro (`64`), Velocity Sens a `0`.
- **OSC1 (`CC103` Var 1..4 × `CC46` Wave 0..5):** capturas en notas `C2` (36), `A2` (45), `C3` (48) y `A4` (69) + barrido de **Color** (`CC50`: `0, 16, 32, 48, 64, 80, 96, 112, 127`). Medir PWM %, detune de SuperSaw/SuperSqr/SuperTri, ratios e índice FM (Var 2/3/4), formantes/Vowel/Cowbell/Logic, espectro y RMS.
- **OSC2 (`CC104` × `CC61`):** ondas/variaciones + **Cross-Mod** (`CC52`: `0, 32, 64, 96, 127`), **Ring** (`CC111`: Off/On) y **Sync** (`CC112`: Off/On con `OSC2 Coarse` `CC87` desplazado).
- **OSC3/Sub (`CC107`: 0..5, `CC25` Color, `CC48` Tune en `0, 32, 64, 96, 127`)** y **Fine Tune** (`CC21`, `CC56` en `0, 32, 64, 96, 127`) para fijar el rango exacto en cents.
- **Mixer (`CC16..19` en 9 puntos: `0, 16, 32, 48, 64, 80, 96, 112, 127`):** medir curva de ganancia en dB y headroom/saturación al sumar osciladores.
- **Noise Type (`CC114`):** Pink vs White.

### Fase 2 — Filtros (8 variaciones × 6 tipos + HPF, 96 kHz)

- **Barrido Cutoff (`CC3`: `0, 16, 32, 48, 64, 80, 96, 112, 127`) × Resonance (`CC9`: `0, 32, 64, 96, 112, 127`):**
  - Con ruido blanco y sierra `C2`: frecuencia de corte real (Hz vs CC) y caída de graves (*bass drop*) con resonancia.
  - Con osciladores a `0` y `CC9=127/112`: umbral y frecuencia de **auto-oscilación**.
  - **Filter Key Tracking (`CC82`: `0, 32, 64, 96, 127`):** medido en `C2`, `C3`, `C4`, `C5`.
- **Las 8 Filter Variations (`CC51`: 1..8):** SYSTEM-1/8, JUNO-106, JUPITER-8, JX-3P, Side Band (`SBF1–6`), Formant, Harmonics, etc. × los **6 Filter Types (`CC108`: LPF -24/-18/-12, HPF -12/-18/-24)**.
- **HPF Cutoff (`CC79`: 9 puntos)** con ruido blanco: frecuencia (Hz vs CC) y pendiente real.

### Fase 3 — Envolventes, LFO y Expresión (96 kHz)

- **Amp ADSR (`CC89/90/96/97`):** 9 puntos por etapa; medir tiempo `10–90 %` (Attack), `-20/-60 dB` (Decay/Release), nivel de Sustain (dB) y forma de curva.
- **Filter ADSR (`CC83..86`) + Depth (`CC81`: `0, 32, 64, 96, 127`)** y **Pitch Env (`CC22/23/24`):** bipolaridad, rango máximo (octavas/semitonos) y tiempos.
- **LFO Rate (`CC29`: 9 puntos)** en Hz reales + **3 LFO Variations (`CC14`: 1..3)** + **Fade Time (`CC27`)** + profundidades **Pitch/Filter/Amp (`CC26/28/30`)**.
- **Portamento (`CC5`)** y **Velocity Sens (`CC53` Filter, `CC54` Amp)** con velocidades `32, 64, 96, 127`.

### Fase 4 — Efectos y Amp Tone (96 kHz)

- **Amp Tone (`CC69`: `0, 32, 64, 96, 127`)** con ruido blanco.
- **Effects (`CC70`: OD, DS, MT, FZ, CR, PH)** × `Tone` (`CC71`) × `Depth` (`CC12`: `0, 64, 127`).
- **Delay/Chorus (`CC72`: DLY, PAN, CH1, CH2, FL, DLY+CH)** × `Time` (`CC13`: `0, 32, 64, 96, 127`) × `Level` (`CC94`): retardo en ms, feedback por defecto y modulación estéreo.
- **Reverb (`CC73`: AMBI, ROOM, HALL1, HALL2, PLATE, MOD)** × `Time` (`CC74`: `0, 64, 127`) × `Level` (`CC91`): impulso corto -> `RT60`, pre-delay y espectro.

### Fase 5 — Batería de Presets Complejos A/B (múltiples notas y variaciones, 48 kHz)

Diseñar y grabar **8 presets complejos de sala limpia**, expresados al 100 % como vectores CC completos en `PRESET_BENCHMARK_RECIPES.json` (para reproducir exactamente el mismo estado en `ABDRSYS8` sin depender de presets con copyright):

1. `P01_Analog_Brass_Poly` — 2× Saw desafinadas, LPF -24 dB Var 1 + Filter Env + KeyTrack + Chorus `CH2` + `HALL1`
2. `P02_Acid_Reso_Bass` — Mono/Legato, Portamento, SQR + Sub OSC3, alta resonancia casi auto-oscilando + Overdrive `OD`
3. `P03_Sync_XMod_Lead` — OSC2 Sync ON + Cross-Mod + Pitch Env + LFO Pitch + Delay `PAN`
4. `P04_RingMod_FM_Bell` — OSC Var 2/3 FM + Ring ON + HPF/LPF -12 dB + Reverb `PLATE`
5. `P05_Supersaw_Pad_Stereo` — SuperSaw Color alto + OSC2 + LFO Dual sobre Filter/Amp + `DLY+CH` + `HALL2`
6. `P06_SideBand_Formant_Tex` — Filter Var Side Band / Formant / Harmonics + Noise Pink + LFO Resonanced Pulse + Phaser `PH`
7. `P07_Vintage_Plugout_Strings` — Filter Var JUNO-106 / JUPITER-8 + HPF Cutoff + PWM modulado por LFO + Chorus `CH1`/`CH2`
8. `P08_Percussive_Pluck_Crush` — Envolventes ultrarrápidas, Velocity Sens alto en Filter+Amp + Crusher `CR` + Reverb `AMBI`

*(Opcional)* Si el VST2/VST3 permite cargar patches concretos del banco local `S8_V120_Pat.s8p` o de fábrica, grabar también 3–4 patches adicionales únicamente en `_captures/SYSTEM-8/` (fuera de Git), anotando su índice para contrastar con el parser `.s8p`.

**Matriz de notas y frases MIDI por preset** (idéntica para comparar 1:1 con `ABDRSYS8`):
- `N1_Low`: `C2` (MIDI 36), vel `100`, gate `1.5 s`, total `3.0 s`
- `N2_Mid`: `C3` (MIDI 48), vel `100`, gate `1.5 s`, total `3.0 s`
- `N3_High`: `C5` (MIDI 72), vel `100`, gate `1.5 s`, total `3.0 s`
- `N4_Chord_Dyn`: acorde `C3+E3+G3+B3`, velocidades `60/85/100/120`, gate `1.5 s`, total `3.5 s`
- `N5_Phrase_Expr`: frase legato/staccato rápida con Pitch Bend, Mod Wheel (`CC1`) y dinámica de velocidad (`4.0 s`)

**Variaciones por preset** (para aislar diferencias bloque a bloque en el A/B):
- `V0_Base`: preset completo con efectos
- `V1_Dry`: mismo preset con `CC12=0`, `CC94=0`, `CC91=0` (aísla síntesis frente a FX)
- `V2_FilterSweep`: mismo preset con 2–3 puntos o rampa de `CC3` Cutoff y `CC9` Resonance
- `V3_AltVar`: cambiando `Filter Variation` (`CC51`) u `OSC Variation` (`CC103`/`CC104`) + `Color` (`CC50`/`CC55`)

### Fase 6 — Baseline 4 tomas + Metadatos de sala limpia (`DRAFT_NOTES.md` #17–22)

1. Grabar las **4 tomas MIDI exactas** de `AUDIO_BASELINE_METHODOLOGY.md` (48 kHz, 1.5 s) en Init + 3 presets de la Fase 5.
2. Extraer en sala limpia las tablas de etiquetas de menú desde `TextCodeTable.dat` (si existe en la carpeta de instalación del VST) y los valores por defecto del parche Init del VST para ayudar a cerrar las decisiones 17–22 de `DRAFT_NOTES.md`.

## Entregables esperados de Freebuff

1. Corpus WAV + `manifest.json` en `D:\desarrollos\ABDSynths\_captures\SYSTEM-8\` (**fuera de Git**).
2. `D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDRSYS8\MEASUREMENTS_SYSTEM8.md`: tablas numéricas medidas, fórmulas/puntos candidatos para LUTs, anomalías y cobertura VST2 vs VST3.
3. `D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDRSYS8\PRESET_BENCHMARK_RECIPES.json`: recetas CC + guiones MIDI reproducibles para automatizar la comparación A/B contra `ABDRSYS8`.

## Reglas (sala limpia y Protocolo 13)

- **Prohibido commitear WAVs o JSON masivos** al repositorio (todo el corpus pesado va en `_captures/SYSTEM-8/`).
- **Sala limpia:** prohibido copiar código, muestras o presets propietarios de Roland a Git; las recetas de Fase 5 deben ser originales y expresadas en CCs.
- **Trazabilidad (Protocolo 13):** distinguir explícitamente qué se midió en VST2 v1.3.3 frente a VST3 v1.4.1 (y qué sigue pendiente de hardware físico).
- **No tocar `ABDShared\Contracts\`** salvo indicación expresa.
