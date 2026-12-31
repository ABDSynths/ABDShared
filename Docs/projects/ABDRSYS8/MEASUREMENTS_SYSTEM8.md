# Mediciones ACB y corpus A/B del Roland SYSTEM-8

> **Tipo:** Mediciones empíricas DSP/LUT + corpus A/B · **Alcance:** leyes del VST2 v1.3.3 (prioritario) y contraste VST3 v1.4.1 · **Autor:** Freebuff · **Fecha:** 2026-12-28 (barrido denso de Color f6 completo, bordes de las bandas 8..23 y 24..127, portamento limpio CC5 ≥96 y CC109 = Mod Sens Filter añadidos 2026-12-29; borde CC 7/8 añadido 2026-12-30; puntos clave VST3 v1.4.1 añadidos 2026-12-31) · **Encargo:** `ENCARGO_FREEBUFF_MEDICIONES_SYSTEM8.md` · **Estado:** ejecutado; pendientes anotados en §11
>
> **Sala limpia:** este documento contiene solo hechos medidos (frecuencias, RMS, tiempos, mapas CC→modelo) y rutas/versiones de los binarios. No copia código, DSP, muestras ni presets propietarios. Todas las recetas de §8 son originales (vectores CC completos, 8 presets `P01..P08`, `PRESET_BENCHMARK_RECIPES.json`).
>
> **Convención de evidencia (Protocolo 13):**
> - **[M]** medido en este corpus (VST2 v1.3.3 vía REAPER salvo indicación; 1 fuente de audio + Script.xml/Chart/Manual cuando coincide → "verificado" solo si coincide con 2 fuentes).
> - **[H]** hipótesis/inferido (1 fuente o sin confirmar).
> - Hardware SYSTEM-8: **no** se midió (no hay unidad conectada); nada de este documento está verificado contra hardware.

---

## 1. Resumen ejecutivo

- **Host:** REAPER v7.86 (`C:\Program Files\REAPER (x64)\reaper.exe`, render offline con `-newinst -nonewinst <script.lua>`), plugin VST2 `SYSTEM-8 (Roland Cloud)` v1.3.3 (`C:\Program Files\Roland VS\SYSTEM-8\SYSTEM-8(VST2 64bit).dll`). REAPER no admite dos instancias a la vez → captura secuencial.
- **Corpus:** `D:\desarrollos\ABDSynths\_captures\SYSTEM-8\` — **3391 WAV** 32-bit float estéreo (2585.3 MB) + `manifest.json` (25.5 MB). **0 tomas con NaN/Inf, 0 `ok=false`, 0 SHA-256 ausente.** Fases 1–4 a **96 kHz**; fases 0, 5 y 6 a **48 kHz**; `vst3_key` a **96 kHz** (VST3 v1.4.1). Contiene las 3109 tomas VST2 v1.3.3: 1564 originales + 864 del barrido denso de Color `f6` completo (§4.2.1: 540 de la primera tanda + 324 de los índices 3/5/8) + 108 de bordes de la banda 8..23 (`cb_*`, §4.2.2) + 504 de bordes de las demás bandas (`ce_*`, §4.2.3) + 3 tomas largas limpias de portamento `f3p_porta_*` (§6.5) + 30 del test de Mod Sens Filter `mx_*` (§3.2.1) + 36 del borde CC 7/8 (`o{1,2}cb_v7_*`, §4.2.4); más **282 puntos clave VST3 v1.4.1** (`vst3_key`, §13).
- **Transporte CC:** **VST2 y VST3 responden a los CC por eventos del host** en REAPER (no hace falta puerto MIDI virtual). Fase 0 y todo el corpus de leyes usan VST2; VST3 v1.4.1 se midió en Fase 0 (8 tomas) y en los puntos clave de §13 (282 tomas).
- **No determinismo en fase:** 3 renders idénticos del mismo Init dan correlación de forma de onda 0.84 y −0.58 con ΔRMS ≤ 0.04 dB → **no usar `maxAbsDiff == 0`**; comparar con RMS, centroide, bandas y envolvente.
- **Escalado CC:** los parámetros de selección usan **escalado lineal 0..127 → rango del modelo** (verificado con OSC Wave `CC46`, Bend Range `CC41`, OSC3 Wave `CC107`, Reverb Time `CC74`, LFO Rate `CC29`, todos coherentes con `Script.xml`). **Excepción medida:** `CC103/CC104` (Variación OSC1/OSC2) usa bandas `0–7`, `8–23`, `24–39`, `40–127` (§3.3, §4.2): `round(CC*8/127)`.
- **Hallazgo principal de osciladores [M] (actualizado con el barrido denso f6, §4.2):** con `CC103/CC104` hay **tres leyes distintas** según la banda:
  - **Índice 1 (`CC 8..23`, variación 2):** cada una de las 6 ondas tiene su propia curva de Color (p. ej. sierra: centroide 4039→2974 Hz; triángulo: 164→4112 Hz; `w5` es casi muda a Color ≤48, −75.8 dB, y sube hasta −19.0 dB a Color 127).
  - **Índice 2 (`CC 24..39`):** morph suave y propio (centroide 164 → 471/657/823/1534/5544 Hz a Color 127 según onda; `w5` casi plano 909→983 Hz).
  - **Índices 3–8 (`CC 40..127`):** **una sola ley morph** (Δcentroide ≤ 323 Hz entre los 6 índices, ΔRMS ≤ 0.01 dB): centroide 164 Hz a Color 0 → 6515–8384 Hz a Color 127 según onda. Comprobados los bordes de cada banda (CC 40/55/56/63/71/72/87/88/103/104/119/120, §4.2.3): dentro de cada banda todos los CC dan el mismo timbre que su centro (ΔRMS ≤ 0.01 dB, Δcentroide medio 27–44 Hz) y no hay salto entre los índices 3–8.
  - **Bordes de banda (§4.2.2, §4.2.3, §4.2.4):** no hay discontinuidad dentro de ninguna banda 2..8 (108 tomas `cb_*` + 504 `ce_*`); las fronteras reales con salto de timbre son CC 7/8 (variación 1 → variación 2; salto medio 1808/1836 Hz en OSC1/OSC2 con las 6 ondas y 3 colores, §4.2.4), CC 23/24 (variación 2 → índice 2; distancia media 2464 Hz, igual que entre referencias) y CC 39/40 (índice 2 → ley C; 2963 Hz).
- **Metadatos (DRAFT_NOTES #17–22):** `Script.xml` de ambos VST extraído a `_state/cleanroom_metadata.json` (defaults reales del patch Init usados en todo el corpus); `TextCodeTable.dat` (VST2 9315 B / VST3 8829 B, 147 entradas) contiene solo mensajes de UI/error/URLs, **sin** etiquetas de tipos de FX (§9).

---

## 2. Método

- **Directorio de corpus:** `_captures/SYSTEM-8/{00_transport,00_extra,00_probe,01_oscillators,02_filters,03_envelopes_lfo,04_effects,05_complex_presets,06_baseline_4take,vst3_key}`; estados/análisis en `_captures/SYSTEM-8/_state/` (`*_takes.json`, `*_results.json`, `analysis_*.json`, `tables_*.md`, `cleanroom_metadata.json`; los puntos clave VST3 están en `vst3_key_{takes,results}.json`, `analysis_vst3_key.json` y `tables_vst3_key.md`; el barrido denso f6 está en `01_oscillators_f6_{takes,results}.json`, `analysis_dense.json` y `tables_dense.md`; los bordes de bandas están en `01_oscillators_f6b_{takes,results}.json`/`analysis_dense_border.json`/`tables_dense_border.md` (8..23) y `01_oscillators_f6c_{takes,results}.json`/`analysis_dense_border2.json`/`tables_dense_border2.md` (bandas 2..8); el portamento largo está en `03_envelopes_lfo_f3p_{takes,results}.json`; el test de Mod Sens Filter está en `00_extra_modflt_{takes,results}.json`, `analysis_modflt.json` y `tables_modflt.md`; el borde CC 7/8 está en `01_oscillators_f6d_{takes,results}.json`, `analysis_border78.json` y `tables_border78.md`).
- **WAV:** estéreo, 32-bit float PCM. Fases 1–4: 96 kHz. Fases 0/5/6: 48 kHz. Nombres y parámetros exactos por toma: `manifest.json` (`id`, `phase`, `plugin`, `wav`, `sha256`, `sr`, `frames`, `ok`, `rmsDb`, `peakDb`, `ccState` completo, `ccBase`, `ccVariation`, `midiEvents` en segundos y samples, `metrics`, `notes`).
- **Reseteo entre tomas:** `CC123=0 → CC121=0 → CC120=0` al inicio del pre-roll; luego vector completo de CC del parche base (80 CC de `INIT`, `_state/cleanroom_metadata.json`); las variaciones se envían en t=0 (inicio de la nota). Pre-roll: 0.3 s (0.4 s en `00_extra`, 0.35 s en fases 5/6) sin FX; 1.5 s en delay/chorus; 3.0 s con efectos/reverb (drenaje). El pre-roll se recorta del WAV final: **t=0 del WAV = inicio de la nota**.
- **Init (`D.INIT`, `s8_defs.py`; 80 CC, valores 0..127):** valores distintos de 0: `3=127, 11=127, 13=64, 16=127, 20=64, 21=64, 22=64, 26=64, 28=64, 29=42, 30=64, 41=61, 47=76, 48=64, 56=64, 62=76, 68=127, 69=64, 71=64, 73=102, 74=90, 75=127, 81=64, 82=64, 87=64, 96=127, 107=25, 110=64, 114=127`; los otros 51 CC = 0. Claves: `41=61` → Bend Range 11; `29=42` → LFO Rate 84/255; `47/62=76` → octava 8' en OSC1/OSC2; `73=102` → Reverb Type 4; `74=90` → Reverb Time 180; `107=25` → OSC3 Wave 1; `3=127` → Cutoff abierto; `96=127` → Amp Sustain a tope; `16=127` → Mixer OSC1 a tope (en `Script.xml` el default es 128/255, CC 64: el Init del corpus lo sube a 127; `11=127` no corresponde a ninguno de los parámetros identificados en `Script.xml`, [H] parámetro de apoyo). Este es el Init real de todas las tomas del corpus. Las tomas de `00_transport` se grabaron antes de fijar `D.INIT` y usan una base previa (CC68=0, 75=0, 80=64, 110=80, 114=0, 107=0, 73=0, 74=64).
- **Métricas por toma (`metrics`):** `rmsMono`, `rmsL`, `rmsR`, `peak`, `peakDb`, `spectralCentroidHz`, `spectralRolloff95Hz`, `bandsDb` (9 bandas), `stereoCorr`, `dc`, `nanInfCount`; `clipSamples` sólo existe en las tablas de análisis (`mixer_sum`). Análisis por fase: `tools/s8_analyze.py` (`python s8_analyze.py 0 1 2 3 4 5 6 extra manifest recipes`).
- **Leyendas de análisis:** `f50Hz` = frecuencia mediana de la energía integrada de la PSD (útil como "corte efectivo"); `peakBoostDb` = altura del pico resonante respecto a la banda baja; `slopeDbOct` = pendiente de la PSD por encima de `max(2·f50, f90)`; `attack10_90ms`/`decayTo20ms`/`releaseTo20ms` sobre envolvente RMS en dB de la señal monofónica.
- **Validación:** toda toma se rechaza si `nanInfCount != 0`; las variaciones activas se comprobaron por métricas (no hay tomas duplicadas por fallo de transporte: p. ej. `CC3` 0/64/127 cambia RMS y centroide en VST2 y VST3).

---

## 3. Fase 0 — Puerta de transporte, expresión y metadatos de oscilador

### 3.1 Respuesta a CC (nota C3=48, vel 100, Init) — `00_transport` (48 kHz)

| toma | rmsDb | peakDb | centHz | corr |
|---|---|---|---|---|
| VST2 base | −14.43 | −7.52 | 2327 | 1.00 |
| VST2 CC3=0 (Cutoff mín) | **−42.08** | −11.99 | 171 | 1.00 |
| VST2 CC3=64 | −16.31 | −9.28 | 319 | 1.00 |
| VST2 CC3=127 | −14.44 | −7.52 | 2336 | 1.00 |
| VST2 CC9=127 (Reso máx) | −25.55 | −14.88 | 5017 | 1.00 |
| VST2 CC91=127 (Reverb máx) | −17.17 | −4.26 | 2453 | **0.212** |
| VST2 CC46=1..5 (crudo) | −14.43/−14.44 | −7.52 | 2279–2338 | 1.00 |
| VST2 CC51=1..7 (crudo) | −14.43 | −7.52 | 2327–2351 | 1.00 |
| VST2 PC0 / PC1 / Bank0+PC0 / Bank0+PC1 | −14.44 | −7.52 | 2300–2346 | 1.00 |
| VST2 Pitch Bend arriba (CC41=default) | −14.44 | −7.52 | 2294 | 1.00 |
| VST3 base | −14.44 | −7.52 | 2344 | 1.00 |
| VST3 CC3=0 | **−33.85** | −16.74 | 170 | 1.00 |
| VST3 CC3=127 | −14.44 | −7.52 | 2356 | 1.00 |
| VST3 CC46=1 / CC51=1 (crudos) | −14.44 | −7.52 | 2339–2349 | 1.00 |
| VST3 CC91=127 | −17.16 | −4.38 | 2443 | **0.216** |
| VST3 PC0 / PC1 | −14.44 | −7.52 | 2276–2330 | 1.00 |

- **[M]** Ambos plugins aplican CC enviados por el host (CC3, CC9, CC91); con valores **crudos** 1..7 en `CC46`/`CC51` no cambia nada porque el modelo los cuantiza al índice 0 → **hay que escalar** (§2). `Program Change`/`Bank Select` no tienen efecto sobre el patch base en ninguno de los dos. En `v2_bend_up` el Pitch Bend no desvía la altura porque la base de `00_transport` tiene `CC68=0` (sensibilidad a bend a 0); con `D.INIT` (`CC68=127`) el bend sí actúa (§3.2).
- **[M]** Diferencia VST2 vs VST3 observada: con `CC3=0` el VST3 queda 8.2 dB por encima del VST2 (−33.85 vs −42.08 dB RMS) con la misma forma espectral (centroide 170 vs 171 Hz, rolloff 712 vs 717 Hz; pico −16.74 vs −11.99 dB) → la revisión VST3 atenúa menos en el extremo bajo; el resto de tomas comparadas coinciden (±0.01–0.02 dB, corr 1.00).
- **[M]** Los eventos SysEx no se probaron por MIDI virtual (sin loopMIDI en la máquina); `vst3 inspect`/host propio ya documentaron que el VST ignora SysEx por eventos del host (`DRAFT_NOTES`).

### 3.2 Determinismo, Pitch Bend y Mod Wheel — `00_extra` (62 tomas, 48 kHz)

- **Repetibilidad [M]:** `x_det_base1/2/3` (Init, C3; 3 tomas idénticas): correlación de forma de onda (canal L) **0.841 / −0.584**, `maxAbsDiff` 0.55 / 0.37, ΔRMS +0.001 / −0.036 dB en la ventana 0.15–0.55 s (−0.001 / −0.026 dB en la toma completa); centroide 2536.8 / 2530.4 / 2533.8 Hz. → **misma energía y espectro, fase distinta**. [H] El motor usa aleatoriedad en la fase inicial de osciladores/unison.
- **Pitch Bend [M]:** CC41 (Bend Range 0..23) → **semitonos = valor del modelo + 1**: rango 0→+1 st, 6→+7, 11→+12, 17→+18, 23→+24 (f0 medido 138.6/196.0/261.6/369.9/523.1 Hz desde C3=130.8). Default CC41=61 → modelo 11 → ±12 st (bend arriba 261.6 Hz, abajo 65.4 Hz). La sensibilidad depende de `CC68`: con `CC68=0` (base de `00_transport`) el bend no desvía la nota; con `CC68=127` (`D.INIT`) actúa (±12 st).
- **Mod Wheel (CC1=127) [M]:** con `CC80=127` (y `CC81=0`, `CC68=127`) el centroide baja de 2484 a 2251 Hz con igual RMS (−14.86 vs −14.88 dB); con `CC80=0` no hay cambio → [M] CC80 actúa como profundidad de modulación de pitch [H nombre: `MOD SENS PITCH` del `Script.xml`]. La toma `x_mod_filter127` cambió `CC81` (que el inventario asigna a Filter Env Depth) y `CC3=40`, no la sensibilidad de filtro → **no es un control válido de Mod Sens Filter**; el CC correcto se identificó después: **CC109 = MOD SENS FILTER** (§3.2.1).
- **FX con Init [M]:** `CC91=127` (reverb): corr estéreo 0.455, cola −18.4 dB; `CC94=127` (Delay/Chorus, tipo por defecto DLY): corr 1.0 (mono), ligera caída de centroide (2084 vs 2484 Hz).

#### 3.2.1 MOD SENS FILTER = **CC109** — `00_extra` (30 tomas `mx_*`, 96 kHz) [M]

- **Pregunta:** ¿qué CC es `MOD SENS FILTER`? `PARAMETER_INVENTORY.md` (#102, `Script.xml` byte 03 00 03 78) lo asigna a **CC109** sin verificar contra audio; CC80 ya estaba verificado como `MOD SENS PITCH` (§3.2, medido con `x_mod_*` a 48 kHz) y CC68 (`Bend Sens Pitch`) y CC75 (`Bend Sens Filter`) son parámetros de Pitch Bend.
- **Receta (`tools/s8_modsens.py`):** parche `D.INIT` con **Cutoff `CC3=127`** (alto), **Filter Env Depth `CC81=0`** y LFO Rate `CC29=64` (7.81 Hz medido, §6.4); LFO wave 0; LFO Filter depth `CC28=64` (sin modulación LFO→filtro por sí sola). Nota C3=48 vel 100, gate 1.2 s, toma 1.6 s, pre-roll 0.3 s, 96 kHz, 32-bit float, VST2 v1.3.3. **Mod Wheel `CC1=127`** enviado en t=0 con la nota (variante `mw127`) frente a `CC1=0` (`mw0`). Candidatos: `CC49` Bend Gain, `CC68` Bend Sens Pitch, `CC75` Bend Sens Filter, `CC80` Mod Sens Pitch (control positivo de pitch) y `CC109` Mod Sens Filter; cada uno a valores 0, 64 y 127 → 5 × 3 × 2 = **30 tomas** (`mx_cc{C}_v{V}_mw{M}`), 30/30 `ok=true`, 0 NaN/Inf, sin REAPER abierto al terminar. Tamaño: 30 WAV, 36.9 MB.
- **Métricas por toma:** RMS total (dB); centroide espectral en tramas de 30 ms, salto 10 ms, ventana 0.05–1.15 s → media, desviación típica (`centStd`) y recorrido p95−p5 (`swing`); f0 por autocorrelación en tramas de 60 ms → media, desviación típica y ratio p95/p5; desviación típica de la envolvente RMS por tramas; correlación estéreo. Todo en `_state/analysis_modflt.json` y `_state/tables_modflt.md`.

**Resultado — tablas (las 15 tomas con `CC1=127`; las 15 con `CC1=0` son todas iguales a la base):**

| candidato CC | valor | CC1 | RMS dB | centMean Hz | centStd Hz | swing Hz | f0Mean Hz | f0Std Hz | f0 p95/p5 | rmsFrameStd dB |
|---|---|---|---|---|---|---|---|---|---|---|
| — (base, sin candidato) | 0 | 0 y 127 | −16.12 | 2340–2341 | 8 | 23–25 | 130.8 | 0.0 | 1.0001 | 0.06 |
| 49 Bend Gain | 0 / 64 / 127 | 127 | −16.12 | 2341 | 8 | 23–25 | 130.8 | 0.0 | 1.0001 | 0.06 |
| 68 Bend Sens Pitch | 0 / 64 / 127 | 127 | −16.12..−16.13 | 2341 | 8 | 23–25 | 130.8 | 0.0 | 1.0001–1.0002 | 0.06 |
| 75 Bend Sens Filter | 0 / 64 / 127 | 127 | −16.12..−16.13 | 2341 | 8 | 23–25 | 130.8 | 0.0 | 1.0001 | 0.06 |
| 80 Mod Sens Pitch (control) | 0 | 127 | −16.12 | 2340 | 8 | 25 | 130.8 | 0.0 | 1.0001 | 0.06 |
| 80 Mod Sens Pitch (control) | 64 | 127 | −16.12 | 2363 | **167** | 500 | 136.6 | **31.1** | **1.894** | 0.17 |
| 80 Mod Sens Pitch (control) | 127 | 127 | −16.14 | 2342 | **296** | 882 | 150.6 | **68.9** | **3.641** | 0.22 |
| **109 Mod Sens Filter** | 0 | 127 | −16.12 | 2341 | 8 | 23 | 130.8 | 0.0 | 1.0001 | 0.06 |
| **109 Mod Sens Filter** | **64** | **127** | −16.12 | 2319 | **212** | **594** | **130.8** | **0.0** | 1.0009 | 0.07 |
| **109 Mod Sens Filter** | **127** | **127** | −16.14 | 2274 | **396** | **1081** | **130.8** | **0.1** | 1.0018 | 0.07 |

- **[M] Identificación: el CC de `MOD SENS FILTER` es `CC109`.** Con `CC109=127` y `CC1=127` el centroide oscila 1081 Hz p95−p5 (std 396 Hz, media 2341→2274 Hz) mientras f0 queda en 130.8 Hz (std 0.1 Hz), RMS no cambia (−16.14 vs −16.12 dB) y la envolvente queda plana (std 0.07 dB) → **modulación de filtro, no de pitch ni de amplitud**. Con `CC109=64` el efecto es intermedio (swing 594 Hz, std 212 Hz).
- **[M] La interacción con Mod Wheel es obligatoria:** `CC109=127` con `CC1=0` no hace nada (centStd 8 Hz, swing 25 Hz, idéntico a la base), y con `CC1=127` y `CC109=0` tampoco (centStd 8 Hz). → CC109 es la **profundidad** de la modulación de filtro aplicada por la Mod Wheel; sin Mod Wheel no actúa. El nombre coincide con `PARAMETER_INVENTORY.md` #102 (`Mod Sens Filter`, 0..255) y `Script.xml`, y el rango medido es monotónico 0 → 64 → 127.
- **[M] Control positivo:** `CC80` con `CC1=127` modula **pitch** (f0 130.8 → 136.6 Hz con std 31.1 a valor 64; 150.6 Hz con std 68.9 a valor 127) y también mueve el centroide (std 296 Hz), sin cambiar RMS (−16.14 dB); a `CC80=0` o con `CC1=0` no hay efecto. Así, la firma de CC80 (f0 variable) se separa de la de CC109 (f0 fija, centroide variable).
- **[M] Descartados en esta prueba (con Mod Wheel):** `CC49` (Bend Gain), `CC68` (Bend Sens Pitch) y `CC75` (Bend Sens Filter) no muestran efecto con `CC1=127` al variar 0→127 (todo idéntico a la base dentro del no-determinismo); son parámetros de Pitch Bend y requieren un bend activo, que no se envió.
- **Límite:** la prueba cubre los 5 CC de la familia Bend/Mod sens + los controles; no se barrió la lista completa de 75 CC. `CC109` es el único candidato que produce modulación de filtro con Mod Wheel y coincide con el inventario. No se midió el rango 0..255 del modelo (CC de 7 bits) ni la forma exacta de la modulación (profundidad en octavas/Hz vs CC109); no hay verificación en hardware.

### 3.3 Escala de Variación de Oscilador CC103 / CC104 — `00_extra` + `01_oscillators_f5` (barrido fino 0..40)

| CC103 (OSC1) / CC104 (OSC2) | banda | comportamiento medido (C3, Color CC50=0, Wave CC46=0) |
|---|---|---|
| **0..7** | Variación 1 | Onda base seleccionable con `CC46`/`CC61` (6 formas, §4.1). Centroide 2428–2497 Hz, h1 −13.58/−13.60 dB, rms −14.85..−14.90 dB. |
| **8..23** | Variación 2 | Con Wave 0/Color 0: centroide 3719–3998 Hz (h1..h3 como la sierra: −13.45..−13.69 / −20.75..−20.94 / −24.39..−24.67 dB), rms −14.81..−14.86 dB. **Sí cambia de onda** con `CC46`/`CC61` escalado (6 formas, cada una con su curva de Color; §4.2.1 ley A, §4.2.2); con `CC46` crudo 1..5 no cambia porque se cuantiza a 0 (§3.1). |
| **24..127** | Variaciones 3–9 | Modelo "morph": centroide 163–164 Hz, h1 −10.53..−10.55, h2 ≈ −100..−105, h3 −33.0, rms −13.43 dB. |

- **[M]** Idéntico para OSC1 (`CC103`) y OSC2 (`CC104`, barrido 0..40 + 48/64/85/112/127). La frontera exacta es CC=8 y CC=24 en ambos. El índice del modelo se obtiene como `round(CC*8/127)`: 0..7→0, 8..23→1, 24..39→2, 40..55→3, 56..71→4, 72..87→5, 88..103→6, 104..119→7, 120..127→8. Con Color=0/Wave=0 se midieron los índices 2..8 (CC 24..40, 48, 64, 85, 96, 112, 127) y todos dan el mismo timbre (163–164 Hz). En el grid Color {0, 64, 127} × 6 ondas sólo se probaron CC103 = 42 (índice 3), 85 (índice 5) y 127 (índice 8), con resultados iguales entre sí dentro de ±2–4 % de centroide (§4.2).
- **[M] Barrido denso f6 completo (2026-12-29, `01_oscillators_f6`, 864 tomas, 96 kHz):** `CC103/CC104` en un punto por banda (índices 1..8 → CC 16, 32, 48, 64, 79, 95, 111, 127) × 6 ondas × Color `CC50`/`CC55` en 9 puntos (`0, 16, 32, 48, 64, 80, 96, 112, 127`) × OSC1/OSC2. Resultado: **el índice 2 no es igual a los índices 3–8** (la extrapolación anterior queda refutada); los índices 3, 4, 5, 6, 7 y 8 son la misma ley (Δcentroide máximo 323 Hz entre los 6 índices, media 74 Hz sobre centroides de 164–8366 Hz; ΔRMS ≤ 0.01 dB); el índice 1 (variación 2) tiene una curva de Color distinta por onda. Detalle y tablas en §4.2.
- **[M] Bordes de la banda 8..23 (2026-12-29, `01_oscillators_f6b`, 108 tomas, 96 kHz):** `CC103/CC104` = 8, 15 y 23 × 6 ondas × Color {0, 64, 127} × OSC1/OSC2. Los tres CC dan la misma variación 2 en las 6 ondas (frente a CC 16: Δcentroide medio 32–40 Hz, máx. 271 Hz; ΔRMS ≤ 0.15 dB en ondas 0–4; sólo `w5`, casi muda a Color ≤64, difiere 1.4–2.0 dB) → detalle en §4.2.2.
- **[M] Bordes de las demás bandas (2026-12-29, `01_oscillators_f6c`, 504 tomas, 96 kHz):** `CC103/CC104` = 24, 39, 40, 55, 56, 63, 71, 72, 87, 88, 103, 104, 119, 120 × 6 ondas × Color {0, 64, 127} × OSC1/OSC2. Cada CC da el mismo timbre que el centro de su banda (ΔRMS ≤ 0.01 dB en los 504 puntos; Δcentroide medio 3–44 Hz, máx. 299 Hz; Δf0 ≤ 0.1 Hz) → las bandas 2..8 son uniformes en toda su extensión y los índices 3–8 comparten ley también en sus bordes; sólo hay salto en CC 23/24 y CC 39/40 → detalle en §4.2.3.
- **[M] Borde CC 7/8 (2026-12-30, `01_oscillators_f6d`, 36 tomas nuevas de CC 7 + 36 de CC 8 ya existentes, 96 kHz):** `CC103/CC104` = 7, 8 × 6 ondas × Color {0, 64, 127} × OSC1/OSC2. CC 7 coincide con la variación 1 (referencia CC 103/104 = 0: Δcentroide medio 82 Hz en OSC1, máx. 560 Hz en `w5` Color 64; en OSC2 Color 0, 62/286 Hz) y CC 8 con la variación 2 (CC 16: Δcentroide medio 36–37 Hz, máx. 175 Hz; 36/36 puntos en su propia banda). El salto CC 7→8 es grande en ambos osciladores (Δcentroide medio 1808/1836 Hz, máx. 4879/4940 Hz; ΔRMS hasta 63.7 dB en `w5` Color 0) → el borde real está entre CC 7 y CC 8; detalle en §4.2.4.

---

## 4. Fase 1 — Osciladores y mezclador (96 kHz, 436 tomas + 864 densas f6 + 108 de bordes 8..23 + 504 de bordes de bandas 2..8 + 36 del borde CC 7/8)

### 4.1 Formas de onda, Variación 1 (CC103=0), C3, Color=0 [M]

Centroide medido en [0.15, 0.55] s; armónicos relativos al pico de la fundamental (dB).

| wave (CC46) | etiqueta de trabajo [H] | rmsDb | centHz | h1 | h2 | h3 | h4 | PWM % |
|---|---|---|---|---|---|---|---|---|
| 0 (0) | SAW | −14.90 | 2500 | −13.58 | −20.67 | −24.45 | −27.08 | — |
| 1 (25) | SQR | −11.21 | 2199 | −9.14 | −35.73 | −18.75 | −35.88 | **49.6** |
| 2 (51) | TRI | −14.81 | 207 | −11.90 | −112.7 | −38.97 | −124.1 | — |
| 3 (76) | SAW2 | −17.94 | 3352 | −19.70 | −25.79 | −22.44 | −23.68 | — |
| 4 (102) | SQR2 | −12.05 | 2244 | −9.46 | −91.45 | −23.15 | −90.40 | **50.0** |
| 5 (127) | TRI2 | −12.19 | 253 | −9.42 | −110.0 | −23.63 | −109.8 | — |

- **[M]** Las formas 1 y 4 (cuadradas) tienen ~50 % de ciclo de trabajo; las 2 y 5 son triangulares (h2 ≈ −110 dB); 0 y 3 son sierras (la 3 es 3.0 dB más floja que la 0 y tiene h2/h3/h4 más altos). Los armónicos relativos se mantienen en C2/A2/C3/A4 (f0 65.4/110.0/130.8/440.0 Hz; p. ej. SAW w0: h2 −20.75/−20.72/−20.67/−20.77 dB). Las etiquetas SAW2/SQR2/TRI2 son de trabajo [H] (el Manual describe la var. 1 como SAW, SQR, TRI, SAW2, SQR2, TRI2).
- **OSC2 con `osc2_only()` [M]:** wave 0..5 equivalentes a OSC1 (rms −14.89/−11.21/−14.81/−17.00/−12.53/−12.09; cent 2484/2221/207/3552/2130/263); diferencias ≤1 dB con OSC1 (SAW2 −17.00 vs −17.94, SQR2 −12.53 vs −12.05). Para variación ≥2, ver §3.3/§4.2 (mismo patrón que OSC1).

### 4.2 Color CC50

- **Variación 1 [M]:** cambia el timbre y el nivel de forma dependiente de la onda. Ejemplos (C3, var1):
  - SAW (w0): CC 0→16→32→48→64→80→96→112→127: rms −14.89/−14.94/−15.12/−15.52/−16.15/−16.93/−17.94/−19.06/−19.83 dB; centroide 2465→2865 Hz (mín. 1867 en c16; máx. 2865 en c127); h2 rel −7.1 → +10.1 dB (c127).
  - SQR (w1): rms −11.21 (c0) → −24.13 (c127); h2 rel −26.6 → −0.02 dB (la fundamental y el 2.º armónico quedan iguales → pulso muy estrecho, [H] PWM → ~0 %); centroide 2211→2916 Hz.
  - TRI (w2): centroide 207 → 1001 Hz (c127), rms −14.81→−18.71.
  - SAW2 (w3): centroide 2900 (c0) → 3502 (c48) → 3875 (c64) → 3162 (c112) → 3006 (c127); rms −15.28 (c0) .. −17.08 (c112), mínimo −14.16 en c80.
- **Grid antiguo de 3 puntos (CC103 42/85/127 = índices 3/5/8; Color {0, 64, 127} × 6 ondas) [M]:** centroide 164 Hz en c0 → 3882–5005 Hz en c64 → 6480–8331 Hz en c127 (sierra w0: 164 / 5003 / 8325; rms −13.43 → −17.90 en c127). CC103 = 42, 85 y 127 dan los mismos valores (±2–4 % de centroide). Este grid queda **subsumido y confirmado** por el barrido denso f6 completo (§4.2.1): los índices 3, 5 y 8 siguen la ley C junto con 4/6/7.

### 4.2.1 Barrido denso de Color f6 (2026-12-29) — `01_oscillators_f6` [M]

**Diseño:** C3 (MIDI 48), vel 100, 96 kHz, 0.65 s (ventana 0.15–0.55 s), parche Init con OSC1 solo (`CC46`, `CC50`, `CC103`) u OSC2 solo (`CC61`, `CC55`, `CC104`). 8 índices de modelo (1..8) × 6 ondas (CC 0/25/51/76/102/127) × 9 valores de Color (`0, 16, 32, 48, 64, 80, 96, 112, 127`) × 2 osciladores = **864 tomas** (`o1cd_i{idx}_w{wave}_c{color}`, `o2cd_...`; CC de variación: idx 1→16, 2→32, 3→48, 4→64, 5→79, 6→95, 7→111, 8→127; el índice es `round(CC*8/127)`). Primera tanda (f6, 2026-12-29): índices 1, 2, 4, 6, 7 = 540 tomas. Segunda tanda (2026-12-29): índices 3, 5, 8 = **324 tomas nuevas** (`o{1,2}cd_i{3,5,8}_w{0-5}_c{...}.wav`, 499 244 B cada una, 161.8 MB). Total 864/864 `ok=true`, 0 NaN/Inf, ningún REAPER abierto al terminar. Tablas completas: `_state/tables_dense.md` y `_state/analysis_dense.json` (`o1_color_dense`, `o2_color_dense`, `dense_pivot`, `dense_summary`, `dense_idx_spread` con `centSpreadMorph`, `centSpread358`, `centSpread467`, `centDiff358_467`). OSC1 y OSC2 dan la misma curva (Δcentroide ≤ 104 Hz en idx1, ≤ 221 Hz en idx 4/6/7 y ≤ 288 Hz en idx 5 (116/288/164 Hz máx. en idx 3/5/8); ΔRMS ≤ 0.42 dB sólo en la zona casi muda de `w5` idx1, ≤ 0.01 dB en el resto) → **las tablas siguientes valen para los dos osciladores**.

**Ley A — índice 1 (`CC 8..23`, "variación 2"): una curva por onda.** Centroide (Hz) por Color CC 0→16→32→48→64→80→96→112→127 (OSC1):

| onda | c0 | c16 | c32 | c48 | c64 | c80 | c96 | c112 | c127 |
|---|---|---|---|---|---|---|---|---|---|
| w0 | 4039 | 3714 | 3540 | 3415 | 3305 | 3213 | 3167 | 3100 | 2974 |
| w1 | 3878 | 3489 | 3879 | 4305 | 4794 | 5239 | 5577 | 6072 | 6394 |
| w2 | 164 | 168 | 186 | 205 | 264 | 431 | 988 | 1911 | 4112 |
| w3 | 191 | 1458 | 1202 | 1284 | 1119 | 1053 | 1697 | 2355 | 3129 |
| w4 | 2976 | 3737 | 3904 | 2924 | 2332 | 3064 | 3827 | 3196 | 2460 |
| w5 | 5187 | 5152 | 5193 | 4984 | 3563 | 2609 | 2761 | 2869 | 2874 |

- **[M]** Nivel RMS (dB) por Color en idx1: w0 casi constante −14.82..−14.86; w1 −12.92 (c0) → −12.30 (c16) → −13.13 (c127) con PWM ≈ 49 % de c32 a c127; w2 −13.44..−15.34; w3 −13.37..−14.54; w4 oscila −13.33..−18.73 (mínimo en c16 y c64); **w5 es casi muda con Color 0–48 (−75.8 dB), empieza a sonar en c64 (−66.1 dB) y sube hasta −18.97 dB en c127**.

**Ley B — índice 2 (`CC 24..39`): morph suave propio.** Centroide (Hz) (OSC1):

| onda | c0 | c16 | c32 | c48 | c64 | c80 | c96 | c112 | c127 |
|---|---|---|---|---|---|---|---|---|---|
| w0 | 164 | 201 | 251 | 335 | 372 | 361 | 385 | 417 | 471 |
| w1 | 164 | 203 | 249 | 300 | 376 | 450 | 501 | 590 | 657 |
| w2 | 164 | 228 | 290 | 362 | 474 | 667 | 865 | 803 | 823 |
| w3 | 164 | 320 | 479 | 647 | 845 | 1038 | 1168 | 1359 | 1534 |
| w4 | 164 | 1047 | 1822 | 2546 | 3379 | 4129 | 4451 | 5040 | 5544 |
| w5 | 909 | 957 | 955 | 955 | 956 | 952 | 952 | 967 | 983 |

- **[M]** RMS de idx2: −11.88..−15.13 (w0 y w2 varían con Color; w1, w3 y w5 quedan planos en −13.43..−13.49 dB).

**Ley C — índices 3, 4, 5, 6, 7 y 8 (`CC 40..127`; representantes 48/64/79/95/111/127): morph único, idénticos entre sí.** Centroide (Hz) por Color (OSC1; OSC2 igual ±288 Hz):

| onda | c0 | c16 | c32 | c48 | c64 | c80 | c96 | c112 | c127 |
|---|---|---|---|---|---|---|---|---|---|
| w0 | 164 | 1318 | 2715 | 4167 | 5043 | 6236 | 7239 | 7927 | 8321 |
| w1 | 164 | 1151 | 1464 | 2475 | 4020 | 5070 | 6722 | 6854 | 7334 |
| w2 | 164 | 732 | 2013 | 2799 | 4442 | 5165 | 6281 | 6947 | 7079 |
| w3 | 164 | 1177 | 1666 | 2863 | 3897 | 5240 | 6406 | 6736 | 6616 |
| w4 | 164 | 1095 | 1984 | 3067 | 4434 | 5631 | 6843 | 7018 | 7090 |
| w5 | 164 | 2222 | 2644 | 3575 | 4090 | 4917 | 5440 | 5898 | 6557 |

- **[M]** Dispersión dentro de la ley C en los 108 puntos (2 osc × 6 ondas × 9 colores): índices 4/6/7 → Δcentroide máximo 286 Hz (media 49 Hz); índices 3/5/8 → máximo 307 Hz (media 46 Hz); entre 3/5/8 y 4/6/7 → Δcentroide máximo 323 Hz (media de la diferencia de medias por punto 20.6 Hz, máx. 123 Hz); en el conjunto 3–8 → máximo 323 Hz (media 74 Hz, sobre centroides de 164–8366 Hz). ΔRMS máximo 0.01 dB en todos los casos → **misma ley**. RMS de la ley C: en c0 = −13.43 dB en las 6 ondas; a c127 va de −17.90 (w0) a −14.49 (w5); w0 cae monótono −13.43→−17.90. Rango total −17.90..−12.52 dB.
- **[M] Contraste con el grid antiguo:** los índices 3, 5 y 8 (`CC103` 42/85/127) coinciden con la ley C (frente a idx4: Δcentroide medio 34/37/41 Hz y máx. 142/196/168 Hz; ΔRMS ≤ 0.01 dB) → los índices 3–8 colapsan en una sola ley (C); el índice 2 (ley B) es el único distinto dentro de `CC 24..127`.

**Barrido denso completado — índices 3, 5 y 8 (CC 48, 79 y 127): 324 tomas nuevas [M]** (`o1cd_i{3,5,8}_w{0-5}_c{...}`, `o2cd_...`; 96 kHz, C3, ventana 0.15–0.55 s, 54 tomas por índice y oscilador). Centroide (Hz) de OSC1 por Color:

| índice / onda | c0 | c16 | c32 | c48 | c64 | c80 | c96 | c112 | c127 |
|---|---|---|---|---|---|---|---|---|---|
| i3 (CC48) w0 | 164 | 1330 | 2659 | 4168 | 4964 | 6426 | 7337 | 7986 | 8334 |
| i3 (CC48) w1 | 164 | 1153 | 1478 | 2483 | 4033 | 5123 | 6557 | 6845 | 7333 |
| i3 (CC48) w2 | 164 | 730 | 2026 | 2785 | 4449 | 5132 | 6305 | 6971 | 7108 |
| i3 (CC48) w3 | 164 | 1183 | 1669 | 2815 | 3959 | 5261 | 6396 | 6731 | 6685 |
| i3 (CC48) w4 | 164 | 1103 | 1990 | 3073 | 4415 | 5652 | 6893 | 7019 | 7135 |
| i3 (CC48) w5 | 164 | 2171 | 2690 | 3621 | 4124 | 4798 | 5402 | 5867 | 6540 |
| i5 (CC79) w0 | 164 | 1318 | 2663 | 4176 | 4962 | 6229 | 7276 | 8008 | 8366 |
| i5 (CC79) w1 | 164 | 1152 | 1493 | 2499 | 4033 | 5123 | 6547 | 6926 | 7281 |
| i5 (CC79) w2 | 164 | 732 | 2019 | 2788 | 4413 | 5112 | 6159 | 6990 | 7096 |
| i5 (CC79) w3 | 164 | 1191 | 1663 | 2822 | 3966 | 5244 | 6400 | 7038 | 6609 |
| i5 (CC79) w4 | 164 | 1089 | 1984 | 3072 | 4431 | 5641 | 6832 | 7069 | 7219 |
| i5 (CC79) w5 | 164 | 2189 | 2696 | 3627 | 4123 | 4808 | 5364 | 5915 | 6524 |
| i8 (CC127) w0 | 164 | 1314 | 2662 | 4174 | 5058 | 6237 | 7333 | 7913 | 8293 |
| i8 (CC127) w1 | 164 | 1146 | 1477 | 2471 | 4018 | 5122 | 6532 | 6967 | 7356 |
| i8 (CC127) w2 | 164 | 731 | 2015 | 2801 | 4394 | 5185 | 6262 | 7002 | 7187 |
| i8 (CC127) w3 | 164 | 1180 | 1659 | 2803 | 3937 | 5256 | 6427 | 6758 | 6546 |
| i8 (CC127) w4 | 164 | 1106 | 1975 | 3082 | 4448 | 5651 | 6820 | 7096 | 7159 |
| i8 (CC127) w5 | 164 | 2152 | 2653 | 3610 | 4054 | 4816 | 5345 | 5901 | 6602 |

- **[M]** Los índices 3, 5 y 8 reproducen la ley C (tabla anterior, medida en 4/6/7): dispersión interna 3/5/8 ≤ 307 Hz (media 46 Hz), diferencia 3/5/8 frente a 4/6/7 ≤ 323 Hz por punto (media de medias 20.6 Hz; por onda el máximo va de 125 Hz en w5 a 323 Hz en w3), ΔRMS ≤ 0.01 dB. Las mayores diferencias caen en centroides altos (4–8 kHz, ~4 %), compatibles con el no-determinismo de fase y la cuantización de 1/3 de octava del modelo; no hay una ley propia para 3/5/8. RMS a Color 0/64/127 por onda (media 3/5/8 y ambos osciladores): w0 −13.43/−13.64/−17.90; w1 −13.43/−13.54/−15.97; w2 −13.43/−14.02/−15.70; w3 −13.43/−13.84/−15.41; w4 −13.43/−14.24/−16.02; w5 −13.43/−13.76/−14.49 dB. n=54 tomas por índice y oscilador (6 ondas × 9 colores). Las 324 filas están en `_state/tables_dense.md` y `_state/analysis_dense.json`.
- **Límite:** el barrido denso de Color usa un representante por banda; los bordes de todas las bandas 2..8 se comprobaron aparte con Color {0, 64, 127} (§4.2.2 y §4.2.3). No hay verificación en hardware.

### 4.2.2 Bordes de la banda 8..23 de CC103/CC104 (variación 2) — `01_oscillators_f6b` (108 tomas, 96 kHz) [M]

**Diseño:** C3 (MIDI 48), vel 100, 96 kHz, 0.65 s (ventana 0.15–0.55 s), parche Init con OSC1 solo (`CC46`, `CC50`, `CC103`) u OSC2 solo (`CC61`, `CC55`, `CC104`). `CC103/CC104` = **8** (borde inferior), **15** (centro) y **23** (borde superior) × 6 ondas × Color `CC50`/`CC55` = {0, 64, 127} × 2 osciladores = **108 tomas** nuevas (`o{1,2}cb_v{8,15,23}_w{0-5}_c{0,64,127}.wav`, 499 244 B cada una, 53.9 MB). Referencia: las tomas f6 de CC 16 con la misma onda, oscilador y Color (`o{1,2}cd_i1_w{wave}_c{color}`). 108/108 `ok=true`, 0 NaN/Inf, 0 REAPER abiertos al terminar. Tablas completas: `_state/analysis_dense_border.json` y `_state/tables_dense_border.md`.

**Centroide (Hz) por onda y Color — media de OSC1 y OSC2; v8/v15/v23 = CC 8/15/23, ref16 = CC 16 (f6):**

| onda | c0 v8 | c0 v15 | c0 v23 | c0 ref16 | c64 v8 | c64 v15 | c64 v23 | c64 ref16 | c127 v8 | c127 v15 | c127 v23 | c127 ref16 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| w0 | 4008 | 4014 | 4004 | 4032 | 3272 | 3282 | 3274 | 3300 | 2964 | 2946 | 3004 | 2990 |
| w1 | 3885 | 3932 | 3890 | 3878 | 4694 | 4724 | 4706 | 4790 | 6384 | 6402 | 6503 | 6364 |
| w2 | 164 | 164 | 164 | 164 | 263 | 264 | 264 | 264 | 4136 | 4132 | 4124 | 4106 |
| w3 | 189 | 187 | 190 | 190 | 1119 | 1118 | 1124 | 1126 | 3092 | 3130 | 3139 | 3104 |
| w4 | 2988 | 3028 | 2984 | 2980 | 2303 | 2300 | 2281 | 2319 | 2496 | 2491 | 2488 | 2458 |
| w5 | 5172 | 5194 | 5167 | 5183 | 3675 | 3611 | 3682 | 3554 | 2712 | 2816 | 2818 | 2878 |

- **[M] Diferencia frente a CC 16 (36 puntos por CC: 6 ondas × 3 colores × 2 osc):** CC 8 → Δcentroide máximo 175 Hz, medio 36.6 Hz; CC 15 → 110 Hz / 32.3 Hz; CC 23 → 271 Hz / 40.3 Hz. ΔRMS máximo 1.73 / 1.67 / 2.01 dB y medio 0.19 / 0.11 / 0.12 dB, pero **todo el ΔRMS grande está en `w5`** (casi muda a Color ≤64): en ondas 0–4 el ΔRMS máximo es 0.13 / 0.15 / 0.06 dB y el Δcentroide máximo 107 / 82 / 271 Hz. Δf0 ≤ 0.3 Hz en las 108 tomas (130.5–131.2 Hz en ondas 0–4).
- **[M] Dispersión entre CC 8, 15, 16 y 23 en el mismo punto (72 puntos: 2 osc × 6 ondas × 3 colores):** Δcentroide máximo 271 Hz (medio 63.4 Hz, sobre 164–6606 Hz); ΔRMS máximo 2.29 dB, también sólo en `w5` (Color 64/127). Dentro de las ondas 0–4 el ΔRMS máximo es 0.15 dB. La mayor diferencia de centroide es `o2cb_v23_w1_c127` (6606 vs 6335 Hz de CC 16, 4.3 %), compatible con el no-determinismo de fase y la cuantización espectral del modelo.
- **[M] `w5` (casi muda a Color ≤64):** Color 0 → −75.79 dB en los 3 CC (igual que CC 16, −75.8 dB); Color 64 → −67.9 / −66.9 / −67.5 dB (CC 8/15/23) frente a −66.1 dB (CC 16); Color 127 → −17.56 / −18.31 / −18.57 dB frente a −18.97 dB. Son diferencias de 1.4–2.0 dB en una zona de nivel muy bajo (< −66 dB), no un cambio de curva (en los 3 CC el centroide sigue 5170→3670→2800 Hz).
- **[M] Las 6 ondas siguen presentes y distintas en cada CC y Color:** p. ej. a Color 127 (OSC1) el rango de centroides entre ondas es 2490–6428 Hz (CC 8), 2464–6386 (CC 15), 2499–6400 (CC 23), 2460–6394 (CC 16); a Color 0, w2/w3 quedan en 164/187–193 Hz y w0/w1/w4/w5 en 2.9–5.2 kHz. Las cuadrado-símil `w1`/`w4` mantienen el ciclo de trabajo medido (PWM 49.2 % / 41.8 % a Color 127 en los 3 CC) y los armónicos relativos coinciden con la referencia.
- **[M] Conclusión:** dentro de la banda **8..23** la variación 2 se comporta igual en los 3 CC probados (8, 15, 23) y para las **6 ondas** y los 2 osciladores; no hay discontinuidad en los bordes. Con la referencia CC 16 forman una sola variación. Los bordes con las bandas vecinas (CC 7 → variación 1 y CC 24 → índice 2) se midieron antes con Wave 0/Color 0 (`osc_variation_fine`, §3.3); este test no repite CC 7/24 con las 6 ondas.
- **Límite:** un solo valor de Color por zona (0, 64, 127 de los 9 del barrido) y un representante por fuera de la banda; no hay verificación en hardware.

### 4.2.3 Bordes de las demás bandas de CC103/CC104 (índices 2..8) — `01_oscillators_f6c` (504 tomas, 96 kHz) [M]

**Diseño:** C3 (MIDI 48), vel 100, 96 kHz, 0.65 s (ventana 0.15–0.55 s), parche Init con OSC1 solo (`CC46`, `CC50`, `CC103`) u OSC2 solo (`CC61`, `CC55`, `CC104`). `CC103/CC104` = **24, 39, 40, 55, 56, 63, 71, 72, 87, 88, 103, 104, 119, 120** (bordes inferior y superior de las bandas 2..8, más el centro CC 63 de la banda 4) × 6 ondas × Color `CC50`/`CC55` = {0, 64, 127} × 2 osciladores = **504 tomas** nuevas (`o{1,2}ce_v{cc}_w{0-5}_c{0,64,127}.wav`, 499 244 B cada una, 251.6 MB). Referencia de cada banda: las tomas f6 del centro (`o{1,2}cd_i{idx}_w{wave}_c{color}`, CC 32, 48, 64, 79, 95, 111, 127 = índices 2..8); para el borde 23/24 se usan las tomas `cb_*` de CC 23 (§4.2.2). 504/504 `ok=true`, 0 NaN/Inf, 0 REAPER abiertos al terminar. Tablas completas: `_state/analysis_dense_border2.json` y `_state/tables_dense_border2.md`.

**Diferencia frente al centro de la propia banda (36 puntos por CC: 6 ondas × 3 colores × 2 osc):**

| banda (idx) | CC probados | ref | Δcentroide máx Hz | Δcentroide medio Hz | ΔRMS máx dB | Δf0 máx Hz | ΔPWM máx % |
|---|---|---|---|---|---|---|---|
| 2 | 24, 39 | 32 | 44 | 3.1 | 0.00 | 0.1 | 0.0 |
| 3 | 40, 55 | 48 | 196 | 29.5 | 0.00 | 0.0 | 0.4 |
| 4 | 56, 63, 71 | 64 | 299 | 37.6 | 0.00 | 0.0 | 0.8 |
| 5 | 72, 87 | 79 | 120 | 29.2 | 0.00 | 0.0 | 0.2 |
| 6 | 88, 103 | 95 | 137 | 28.5 | 0.00 | 0.0 | 0.5 |
| 7 | 104, 119 | 111 | 238 | 37.1 | 0.00 | 0.0 | 0.3 |
| 8 | 120 | 127 | 267 | 36.7 | 0.00 | 0.0 | 0.3 |

- **[M] Dentro de cada banda:** todos los CC probados de una banda dan el mismo timbre que el centro de esa banda en las 6 ondas, los 3 colores y los 2 osciladores. ΔRMS ≤ 0.01 dB en los 504 puntos (máximo medido 0.00 dB), Δf0 ≤ 0.1 Hz y ΔPWM ≤ 0.8 puntos porcentuales (w1 37.0–37.9 %, w4 49.3 %, constantes en todos los CC). Δcentroide máximo global **299 Hz** (`o1ce_v56_w2_c127`, 7378 vs 7079 Hz, 4.2 %), medio por CC 3–44 Hz, sobre centroides de 164–8384 Hz; los mayores Δ caen en centroides altos (> 6.5 kHz) → compatible con el no-determinismo de fase y la cuantización del modelo, no con un cambio de ley. (El estimador de f0 da submúltiplos en algunas ondas ricas en armónicos, igual en la toma y en su referencia; el centroide y los armónicos no se ven afectados.)

**Centroide (Hz) por CC y onda — media de OSC1 y OSC2. Color CC 64:**

| banda (idx) y CC | w0 | w1 | w2 | w3 | w4 | w5 |
|---|---|---|---|---|---|---|
| idx2 CC 24 | 372 | 376 | 474 | 847 | 3376 | 956 |
| idx2 CC 39 | 372 | 376 | 473 | 846 | 3384 | 956 |
| idx2 CC 32 (ref) | 372 | 376 | 474 | 846 | 3376 | 956 |
| idx3 CC 40 | 4966 | 4024 | 4420 | 3935 | 4394 | 4103 |
| idx3 CC 55 | 4965 | 4038 | 4424 | 3920 | 4412 | 4104 |
| idx3 CC 48 (ref) | 4970 | 4037 | 4448 | 3935 | 4414 | 4133 |
| idx4 CC 56 | 4984 | 4034 | 4434 | 3918 | 4386 | 4076 |
| idx4 CC 63 | 5012 | 4038 | 4432 | 3903 | 4418 | 4196 |
| idx4 CC 71 | 5026 | 4018 | 4429 | 3926 | 4413 | 4194 |
| idx4 CC 64 (ref) | 5041 | 4014 | 4412 | 3926 | 4413 | 4104 |
| idx5 CC 72 | 4974 | 4020 | 4426 | 3938 | 4395 | 4102 |
| idx5 CC 87 | 4980 | 4026 | 4412 | 3986 | 4400 | 4128 |
| idx5 CC 79 (ref) | 5020 | 4030 | 4435 | 3963 | 4426 | 4096 |
| idx6 CC 88 | 4974 | 4013 | 4398 | 3930 | 4395 | 4142 |
| idx6 CC 103 | 4980 | 4109 | 4432 | 3925 | 4436 | 4120 |
| idx6 CC 95 (ref) | 4960 | 4042 | 4399 | 3922 | 4405 | 4061 |
| idx7 CC 104 | 4977 | 4022 | 4420 | 3951 | 4384 | 4109 |
| idx7 CC 119 | 5058 | 4003 | 4419 | 3916 | 4401 | 4207 |
| idx7 CC 111 (ref) | 4960 | 4030 | 4419 | 3940 | 4430 | 4080 |
| idx8 CC 120 | 4970 | 4020 | 4414 | 3911 | 4404 | 4197 |
| idx8 CC 127 (ref) | 5024 | 4016 | 4406 | 3932 | 4450 | 4074 |

**Centroide (Hz) por CC y onda — media de OSC1 y OSC2. Color CC 127:**

| banda (idx) y CC | w0 | w1 | w2 | w3 | w4 | w5 |
|---|---|---|---|---|---|---|
| idx2 CC 24 | 471 | 658 | 820 | 1532 | 5512 | 982 |
| idx2 CC 39 | 470 | 658 | 820 | 1533 | 5520 | 981 |
| idx2 CC 32 (ref) | 471 | 658 | 821 | 1534 | 5516 | 983 |
| idx3 CC 40 | 8286 | 7349 | 7220 | 6527 | 7152 | 6608 |
| idx3 CC 55 | 8334 | 7402 | 7162 | 6571 | 7138 | 6546 |
| idx3 CC 48 (ref) | 8309 | 7302 | 7128 | 6634 | 7158 | 6550 |
| idx4 CC 56 | 8336 | 7260 | 7270 | 6572 | 7156 | 6518 |
| idx4 CC 63 | 8332 | 7394 | 7159 | 6575 | 7168 | 6516 |
| idx4 CC 71 | 8308 | 7456 | 7175 | 6613 | 7124 | 6550 |
| idx4 CC 64 (ref) | 8362 | 7386 | 7120 | 6576 | 7158 | 6539 |
| idx5 CC 72 | 8280 | 7292 | 7153 | 6528 | 7162 | 6521 |
| idx5 CC 87 | 8336 | 7330 | 7142 | 6568 | 7276 | 6504 |
| idx5 CC 79 (ref) | 8338 | 7326 | 7121 | 6606 | 7188 | 6524 |
| idx6 CC 88 | 8356 | 7344 | 7188 | 6600 | 7184 | 6502 |
| idx6 CC 103 | 8298 | 7344 | 7154 | 6580 | 7142 | 6540 |
| idx6 CC 95 (ref) | 8346 | 7362 | 7172 | 6574 | 7168 | 6560 |
| idx7 CC 104 | 8360 | 7270 | 7285 | 6602 | 7156 | 6518 |
| idx7 CC 119 | 8290 | 7402 | 7160 | 6590 | 7157 | 6560 |
| idx7 CC 111 (ref) | 8328 | 7302 | 7214 | 6546 | 7158 | 6484 |
| idx8 CC 120 | 8322 | 7375 | 7194 | 6664 | 7142 | 6534 |
| idx8 CC 127 (ref) | 8304 | 7368 | 7208 | 6573 | 7150 | 6584 |

- **[M] Color 0:** índice 2 → w0–w4 en 164 Hz y w5 en 908–909 Hz en CC 24, 32 y 39; índices 3–8 → las 6 ondas en 164 Hz en todos sus CC.

**Límites entre bandas vecinas (36 puntos por par: 6 ondas × 3 colores × 2 osc):**

| par CC | idx | puntos que se parecen más a su ref (bajo / alto) | distancia media entre lados Hz | misma distancia entre refs Hz |
|---|---|---|---|---|
| 23/24 | 1→2 | 34/36 y 34/36 | 2464.4 | 2456.9 |
| 39/40 | 2→3 | 26/36 y 26/36 | 2963.2 | 2965.6 |
| 55/56 | 3→4 | 16/36 y 6/36 | 29.1 | 29.7 |
| 71/72 | 4→5 | 13/36 y 13/36 | 40.0 | 28.8 |
| 87/88 | 5→6 | 15/36 y 10/36 | 22.4 | 23.2 |
| 103/104 | 6→7 | 9/36 y 14/36 | 36.5 | 24.3 |
| 119/120 | 7→8 | 7/36 y 11/36 | 46.3 | 23.3 |

- **[M] Fronteras reales (23/24 y 39/40):** en 23/24, CC 23 (variación 2) dista 40.3 Hz de media (máx 271 Hz) de su referencia CC 16 y CC 24 (índice 2) dista 3.0 Hz (máx 36 Hz) de CC 32; la distancia media entre 23 y 24 es **2464 Hz**, igual que entre sus referencias (2457 Hz) → hay salto de timbre en la frontera, con 34/36 puntos clasificados bien a cada lado (los 2 restantes son Color 0, donde var2 e índice 2 coinciden en 164 Hz). En 39/40, CC 39 (índice 2) dista 3.2 Hz (máx 44 Hz) de CC 32 y CC 40 (ley C) dista 26.9 Hz (máx 159 Hz) de CC 48; la distancia media entre 39 y 40 es **2963 Hz** (refs 2966 Hz), con 26/36 puntos correctos a cada lado y los otros 10 son empates en Color 0 (centroide 164 Hz en las dos bandas para w0–w4).
- **[M] Fronteras entre las bandas de la ley C (55/56, 71/72, 87/88, 103/104, 119/120):** no hay salto. La distancia media entre los dos lados (22–46 Hz) es igual o menor que la distancia entre sus referencias (23–30 Hz) y cada lado dista de su propia referencia 27–44 Hz de media → **los índices 3–8 comparten la misma ley también en sus bordes**; la frontera administrativa entre bandas no cambia el timbre (confirma §4.2.1 ley C).
- **[M] Las 6 ondas siguen presentes y distintas en todos los CC:** rango de centroides entre ondas (ambos osciladores): Color 127 → índice 2: 470–5544 Hz (rango 5017–5073 Hz por CC); índices 3–8: 6515–8384 Hz (rango 1718–1884 Hz por CC). Color 64 → índice 2: 371–3393 Hz (rango 2988–3021 Hz); índices 3–8: 3911–4989 Hz (rango 952–1188 Hz por CC). Color 0 → índice 2: 164–909 Hz (rango 744–745 Hz); índices 3–8: 164 Hz en las 6 ondas. Las cuentas w1/w4 mantienen PWM 37.0–37.9 % / 49.3 % a Color 127 en todos los CC de la ley C; `w5` de la ley C mantiene RMS −13.43 / −13.76 / −14.49 dB en Color 0/64/127 y `w5` de índice 2 −13.45 / −13.46 / −13.49 dB.
- **[M] Conclusión:** las bandas 2..8 de `CC103/CC104` se comportan igual en todos sus CC probados (bordes, centro y CC 63 en la banda 4) para las 6 ondas y los 2 osciladores. No hay discontinuidad dentro de ninguna banda; las fronteras con salto de timbre son **CC 23/24** (variación 2 → índice 2) y **CC 39/40** (índice 2 → ley C). Los índices 3–8 (CC 40..127) no muestran frontera entre ellos. La ley de bandas `round(CC*8/127)` queda confirmada en toda la extensión.
- **Límite:** Color {0, 64, 127} de los 9 del barrido y 2–3 CC por banda; el borde CC 7/8 (variación 1 → variación 2) con las 6 ondas se midió en §4.2.4 (frontera en CC 8); no hay verificación en hardware.

### 4.2.4 Borde CC 7/8 de CC103/CC104 (variación 1 → variación 2) — `01_oscillators_f6d` (36 tomas nuevas, 96 kHz) [M]

**Diseño:** C3 (MIDI 48), vel 100, 96 kHz, 0.65 s (ventana 0.15–0.55 s), parche Init con OSC1 solo (`CC46`, `CC50`, `CC103`) u OSC2 solo (`CC61`, `CC55`, `CC104`). `CC103/CC104` = **7** (36 tomas nuevas: `o{1,2}cb_v7_w{0-5}_c{0,64,127}.wav`, 499 244 B cada una, 18.0 MB) y **8** (las 36 tomas `o{1,2}cb_v8_*` de §4.2.2, mismo parche y receta) × 6 ondas × Color `CC50`/`CC55` = {0, 64, 127} × 2 osciladores = **72 puntos**. Referencias: variación 1 = `o1col_v1_w{wave}_c{color}` (CC103=0; OSC1, 18 puntos) y `o2_v1_w{wave}` (CC104=0; OSC2 Color 0, 6 puntos; no hay barrido de Color de var1 para OSC2 en el corpus); variación 2 (índice 1) = `o{1,2}cd_i1_w{wave}_c{color}` (CC 16, 36 puntos). 36/36 tomas nuevas `ok=true`, 0 NaN/Inf, 0 REAPER abiertos al terminar. Tablas completas: `_state/analysis_border78.json` y `_state/tables_border78.md`; manifiesto actualizado (3109 tomas, 3109/3109 `ok=true`).

**Centroide (Hz) por onda y Color — OSC1; CC7/CC8 = tomas nuevas/existentes, var1 = CC103 0, var2 = CC 16 (índice 1). OSC2 coincide con OSC1 (diferencias ≤ 81 Hz excepto en `w3`: 116 Hz a Color 0 y 406 Hz a Color 64 —3266 vs 3150 y 4310 vs 3904 Hz—, misma dispersión que en f6):**

| onda | c0 CC7 | c0 CC8 | c0 var1 | c0 var2 | c64 CC7 | c64 CC8 | c64 var1 | c64 var2 | c127 CC7 | c127 CC8 | c127 var1 | c127 var2 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| w0 | 2463 | 4032 | 2465 | 4039 | 2528 | 3255 | 2502 | 3305 | 2877 | 2990 | 2865 | 2974 |
| w1 | 2206 | 3882 | 2211 | 3878 | 2087 | 4687 | 2079 | 4794 | 2870 | 6428 | 2916 | 6394 |
| w2 | 207 | 164 | 207 | 164 | 306 | 263 | 308 | 264 | 995 | 4134 | 1001 | 4112 |
| w3 | 3150 | 190 | 2900 | 191 | 3904 | 1117 | 3875 | 1119 | 3074 | 3097 | 3006 | 3129 |
| w4 | 2141 | 2990 | 2226 | 2976 | 3874 | 2309 | 4207 | 2332 | 3281 | 2490 | 3279 | 2460 |
| w5 | 262 | 5141 | 262 | 5187 | 585 | 3651 | 1145 | 3563 | 549 | 2699 | 503 | 2874 |

- **[M] CC 7 pertenece a la variación 1:** frente a la referencia CC 0, Δcentroide medio **82 Hz** (máx. 560 Hz, `o1cb_v7_w5_c64` 585 vs 1145 Hz) en los 18 puntos de OSC1; 17/18 puntos quedan más cerca de var1 que de var2. La excepción es `o1cb_v7_w3_c127` (CC7 3074 Hz vs var1 3006 / var2 3129 Hz; 68 vs 55 Hz, 2 %), dentro de la dispersión de esa onda. En OSC2 (Color 0) Δcentroide medio **62 Hz**, máx. 286 Hz (`w3`: 3266 vs 3552 Hz), 6/6 puntos en var1. Frente a var2, CC 7 está a 2.1–4.9 kHz (`w0` 1569, `w1` 1676–3558, `w5` 2150–4879 Hz).
- **[M] CC 8 pertenece a la variación 2 (índice 1):** frente a CC 16, Δcentroide medio **36 Hz** (máx. 175 Hz) en OSC1 y **37 Hz** (máx. 158 Hz) en OSC2; 36/36 puntos coinciden con var2 (Δ ≤ 175 Hz) y, en los 24 puntos con referencia var1 disponible (18 de OSC1 + 6 de OSC2 Color 0), CC 8 queda más cerca de var2 que de var1. ΔRMS entre CC 8 y CC 16 ≤ 0.15 dB en ondas 0–4 (sólo `w5` a Color ≤64, casi muda, difiere 1.3–1.9 dB), igual que en §4.2.2.
- **[M] Salto CC 7 → CC 8:** Δcentroide medio **1808 Hz** (OSC1) y **1836 Hz** (OSC2); mínimo 23/6 Hz (coincidencia de centroide en `w3` Color 127, pero con ΔRMS 3.5 dB) y máximo **4879/4940 Hz** (`w5` Color 0). ΔRMS medio 8.96/8.95 dB y máximo **63.7 dB** en `w5` Color 0 (CC7 −12.09 dB activo frente a CC8 −75.79 dB mudo); también `w1` Color 127 (10.9 dB), `w5` Color 64 (49.5 dB). El cambio de variación se ve en todas las ondas y colores.
- **[M] PWM (w1/w4) cambia con la variación:** CC 7 → w1 49.6 / 44.5 / 42.0 % y w4 50.0 / 50.0 / 50.0 % (Color 0/64/127); CC 8 → w1 45.3 / 49.1 / 49.2 % y w4 43.4 / 47.4 / 41.8 %. ΔPWM máximo 7.2 puntos (w1 Color 127) y 8.2 puntos (w4 Color 127) en ambos osciladores.
- **[M] f0:** 130.6–131.0 Hz en las 36 tomas de CC 7 (sin cambio de pitch). armónicos relativos y RMS de CC 7 coinciden con la variación 1 (p. ej. `w2` Color 0: h2 ≈ −110 dB, centroide 207 Hz; `w4` Color 0 PWM 50.0 %).
- **[M] Conclusión:** el borde entre variación 1 y variación 2 está exactamente entre **CC 7 y CC 8** para `CC103` (OSC1) y `CC104` (OSC2), en las 6 ondas y los 3 colores; confirma el reparto `0..7` → variación 1 y `8..23` → variación 2 de §3.3. La única diferencia grande de CC 7 frente a la referencia var1 es `w5` Color 64 (zona de nivel bajo, −18.3 dB; 560 Hz), compatible con dispersión de fase/medida, no con un cambio de banda.
- **Límite:** 3 puntos de Color (0, 64, 127 de los 9 del barrido), referencia var1 de OSC2 sólo medida a Color 0, sin verificación en hardware.

### 4.3 Modulación de osciladores, OSC3, afinación y ruido [M]

- **Cross-Mod (CC52, OSC1+OSC2 a nivel 127):**
  - "FM" (OSC1 CC103=42 [índice 3: morph], CC46=51, OSC1+OSC2 a nivel 127; OSC2 var 1 SAW): CC52 0/32/64/96/104/127 → centroide 2380/2008/2229/4212/4305/4464 Hz; `spread` (ancho de banda) 3630/3585/3286/5053/5119/5418 Hz; pico f0 en 131.1 Hz salvo 32/64 (161.1/120.8).
  - Var1 (SAW+SAW): CC52 0→127: centroide 2276→3693 Hz; spread 3680→4575 Hz, monótono creciente.
- **Ring (CC111):** Off → picos 131.1 / 785.2 / 654.1 Hz; On → 131.1 / 261.5 / 392.6 Hz (contenido en suma/diferencia de 2·f0, 3·f0); rms −13.43→−15.04 dB.
- **Sync (CC112=On, OSC2 Coarse CC87=sc(m,0,22)):** con m=11 (CC87=64) f0peak 131.1 Hz (igual que Off; sólo cambia el timbre: centroide 2451→2604, rms −13.17→−12.45); con m=16 (CC87=91) f0peak sigue en 131.1 Hz (centroide 2895); con m=22 (CC87=127, OSC2 al máximo) f0peak sube a **261.5 Hz** (×2) y centroide 2946 Hz → el maestro de sync es OSC2 y su "coarse" arrastra la fundamental efectiva. `sync_off_c64` (CC112=0, CC87=64 → modelo 11): f0 131.1, cent 2451.
- **OSC3/Sub (`CC107` 0..5, `osc3_only`, C3):** ratio respecto a C3 y forma: wave 0 → 0.25× (33 Hz, cent 51), 1 → 0.5× (65.2, cent 89), 2 → 1.0× (131.1, cent 164), 3 → 1.0× (131.1, cent 211), 4 → 0.5× (65.2, cent 119), 5 → 0.25× (33 Hz, cent 72). rms −13.5..−15.0 dB.
  - Tune `CC48` (con OSC3 wave 1 por defecto, 65.2 Hz en el centro): CC 0→33.0, 32→47.6, 64→65.2, 96→90.8, 127→131.1 Hz → **−11.8 / −5.4 / 0 / +5.7 / +12.1 st** respecto a CC64 (≈ ±12 semitonos).
  - Color `CC25`: centroide 51 (c0) → 65 Hz (c127), monótono; h2 rel −0.9 dB (c0) → −45.9 (c16) → −20.5 (c127); rms −13.53 → −14.54.
- **Fine Tune `CC21` (OSC1) y `CC56` (OSC2):** CC 0→123.8 Hz (−99.2 cents), 32→127.4 (−49.6), 64→131.1 (0), 96→134.8 (+48.2), 127→138.4 (+93.8) → **≈ ±100 cents** (−99.2 a +93.8 medidos), ≈ 1.5 cents/CC.
- **Coarse `CC20` (OSC1) / `CC87` (OSC2)** (tomas `p_coarse1_*`/`p_coarse2_*` de `00_probe`, con `sc(m,0,22)` → CC 0 / 64 / 127 para modelo m = 0 / 11 / 22): 69.6 / 131.1 / 246.8 Hz → **−10.9 / 0 / +10.9 st** (modelo 0..22, centro 11 = CC 64).
- **Noise (`CC114`):** 127 = **white** (tilt −0.59 dB/oct, centroide 7727 Hz) vs 0 = **pink** (tilt −4.96 dB/oct, centroide 4027 Hz). (En Init CC114=127.)

### 4.4 Mezclador (CC16..19) y headroom [M]

RMS en dB con una sola fuente activa (CC del mezclador), C3/Init:

| CC | 0 | 16 | 32 | 48 | 64 | 80 | 96 | 112 | 127 |
|---|---|---|---|---|---|---|---|---|---|
| OSC1 (CC16) | −75.8 | −39.58 | −33.56 | −30.08 | −27.53 | −23.42 | −19.12 | −16.26 | −14.87 |
| OSC2 (CC17) | −75.8 | −39.58 | −33.56 | −30.08 | −27.53 | −23.42 | −19.12 | −16.29 | −14.85 |
| OSC3 (CC18) | −75.8 | −37.94 | −31.93 | −28.47 | −25.93 | −21.82 | −17.54 | −14.81 | −13.53 |
| Noise (CC19) | −75.8 | −44.28 | −38.18 | −34.73 | −32.29 | −28.09 | −23.55 | −20.76 | −19.34 |

**Ley aproximada [H]:** ganancia ≈ lineal en dB, ~0.22 dB/CC entre 16 y 127 (pendiente medida por mínimos cuadrados); CC=0 no es silencio matemático: −75.8 dB RMS en la ventana de análisis (−76.8 dB en la toma completa, pico −68.6 dBFS; resto de fuga/redondeo del motor).

- **Suma y saturación:** OSC1+OSC2 a 127+127 → rms −13.05 dB (+1.8 dB sobre una sola fuente, no +6: limitación/saturación en el bus); triplete −12.67; las 4 fuentes a 127 → rms −0.91 dB, **pico +1.83 dBFS con 49 932 muestras saturadas** (clip). → El bus mezclador satura de forma audible al sumar fuentes a tope; los WAV 32f conservan el exceso sobre 0 dBFS.
- **Headroom de presets (fase 5):** ningún preset clipa (0 tomas con `clipSamples>0`), pero `P07` llega a pico +5.96 dBFS y `bs_init` (baseline) a **+0.63 dBFS** (float, sin recorte; al comparar con implementaciones en punto fijo hay que escalar).

---

## 5. Fase 2 — Filtros (96 kHz, 339 tomas: 8 variaciones × 6 tipos × cutoffs)

### 5.1 LPF -24 dB (variación 1, tipo 0), ruido blanco, barrido Cutoff CC3 × Resonancia CC9 [M]

`f50` = frecuencia mediana de energía; `peak`/`boost` = pico resonante (Hz / dB sobre la banda baja); `slope` = dB/oct por encima de `max(2·f50, f90)`; `bass` = energía 40–100 Hz.

| Cutoff CC | r=0: f50 Hz | r=0: slope | r=0: bass dB | r=64: f50 | r=64: boost | r=127: f50 | r=127: peak | r=127: boost | r=127: bass |
|---|---|---|---|---|---|---|---|---|---|
| 0 | 23.4 | −7.9 | −109.1 | 23.4 | −8.2 | 23.4 | 35 | −8.2 | −105.8 |
| 16 | 23.4 | −8.6 | −83.5 | 24.2 | −0.5 | 26.5 | 35 | +0.8 | −74.3 |
| 32 | 40.7 | −10.7 | −68.6 | 61.4 | +6.7 | 74.8 | 82 | +13.7 | −62.9 |
| 48 | 85.8 | −15.5 | −63.6 | 148.8 | +4.8 | 190.4 | 199 | +10.9 | −71.2 |
| 64 | 199 | −21.1 | −62.9 | 412.6 | +5.5 | 508.3 | 516 | **+16.9** | −72.1 |
| 80 | 423 | −22.3 | −63.0 | 1043 | +5.4 | 1261 | 1277 | +14.3 | −71.6 |
| 96 | 994 | −19.4 | −63.7 | 2676 | +8.4 | 3145 | 3258 | +13.4 | −73.7 |
| 112 | 2529 | −14.4 | −64.0 | 6532 | +7.0 | 7746 | 8180 | +11.3 | −73.4 |
| 127 | 5190 | −9.9 | −63.7 | 11572 | +5.2 | 12802 | 17906 | +7.1 | −75.1 |

- **[M]** La resonancia sube el corte efectivo (`f50` ×1.8–3.2 para c32–c127; p. ej. c64: 199→508 Hz) y añade un pico de hasta **+16.9 dB** (CC9=127 en c64); la banda 40–100 Hz baja **7.5–11.4 dB** al pasar r=0→127 para c48–c127 (c64: −62.9 → −72.1 dB) y a c≤32 apenas cambia o sube (c32: −68.6 → −62.9). La pendiente r=0 pasa de ~−15.5 (c48) a −22.3 dB/oct (c80) → **aprox. 24 dB/oct** con escalado de Q; a cutoffs altos la PSD se queda sin banda por encima de f90 (slopes menos negativos = artefacto de rango).
- **Sierra C2 (`flt_saw_lp24_*`):** mismos cortes (pico en f50 del ruido); `bass` de la sierra a c127 r127 −49.1 dB vs r0 −37.3 dB; tabla completa en `tables_2.md` (`cutoff_res`).

### 5.2 Auto-oscilación (osciladores a 0, CC9=112/127) [M]

| Cutoff CC | 0 | 32 | 64 | 96 | 127 |
|---|---|---|---|---|---|
| r112: peak Hz / rms dB | 30 (piso) / −76.9 | 90.8 / −31.3 | 588.9 / −28.7 | 3739.7 / −28.7 | 21684 / −49.2 |
| r127: peak Hz / rms dB | 30 / −76.9 | 87.2 / −26.4 | 570.6 / −26.4 | 3621.8 / −26.4 | 21712 / −40.8 |

→ **[M]** Con reso ≥112 el filtro auto-oscila (rms −26..−31 dB, 31–37 dB sobre el piso) a una frecuencia ~1 Hz/CC en la zona media (87→571→3622 Hz) y satura cerca de Nyquist en c127; con r≤96 no hay auto-oscilación.

### 5.3 Key Tracking CC82 (`flt_key_*`, sierra, c=64, r=64) [M]

- `f50` sigue a la nota con CC82=127 (100 % tracking): notas 36/48/60/72 → 61/126/256/519 Hz (proporción de octava mantenida) y RMS −20.5/−20.4/−20.4/−20.3 dB.
- Con CC82=0 el filtro queda fijo: el RMS de la nota 72 cae a −39.6 dB (atenuada) frente a −20.3 dB con tracking al 100 %.
- Tabla completa de los 5 valores de CC82 × 4 notas en `tables_2.md` (`keytrack`).

### 5.4 Variación × Tipo de filtro (`flt_v{1..8}_t{0..5}_c{0,48,96,127}`) [M]

- **Resumen:** hay 8 variaciones (CC51 = `sc(v-1, 0, 7)` → 0,18,36,54,73,91,109,127) y 6 tipos (CC108 = `sc(t, 0, 5)` → 0,25,51,76,102,127 = LPF −24, LPF −18, LPF −12, HPF −12, HPF −18, HPF −24; [H] orden coherente con el Manual y con el patrón de CA/FC de `p_filttype_*`).
- **[M]** Las variaciones producen respuestas distintas (a c127, r50: v1 t0–t2 → f50 67 Hz, rms −23.1 dB, boost +22.8..+31.0 dB; v5 → f50 966 Hz (t0 y t3), 504 Hz (t1 y t4), 254 Hz (t2 y t5), rms −14.0/−14.1/−11.9 dB; v8 → f50 65 Hz t0–t2 rms −20.8, t3 109 Hz). En v5 **las parejas (t0,t3), (t1,t4), (t2,t5) coinciden en f50** → [H] el tipo LPF/HPF opuesto comparte la misma frecuencia de resonancia. La tabla íntegra (192 filas: variación × tipo × 4 cutoffs) está en `_state/tables_2.md` (`var_type_cutoff`); **no se comprime a una ley aquí** porque cada variación es una LUT de 4 puntos × 6 tipos; usar la tabla como LUT candidata para ABDRSYS8.
- Casos límite [M]: v1 con t3–t5 (HPF) a c127: rms −55.7/−61.8/−66.9 dB (casi silencio, f50 12.6–15.4 kHz); v2 a c0 t0: rms −16.1 dB (más caliente que v1 c0 −51.2 dB). v1 t0: c0 f50 54, c127 f50 67 (filtro casi cerrado en ambos extremos → LPF de v1 con rango de corte estrecho); pendiente validar con hardware.

### 5.5 HPF `CC79` (ruido blanco) [M]

Corner (‑3 dB): CC 0/16/32/48 → **35 Hz** (filtro mínimo), 64 → 59 Hz, 80 → 129 Hz, 96 → 410 Hz, 112 → 1852 Hz, 127 → 4605 Hz. Pendiente bajo el corner (sólo medible cuando corner>90 Hz): 96 → 4.07 dB/oct; 112 → 2.97; 127 → 2.10 (aproximación con banda limitada). RMS globales: −19.4 (≤64) → −25.7 dB (127).

---

## 6. Fase 3 — Envolventes, LFO y expresión (96 kHz, 242 tomas: 212 + 30 largas `f3l_*`)

### 6.1 Amp ADSR (CC89 Attack, CC90 Decay, CC96 Sustain, CC97 Release) [M]

| CC | Attack 10–90 % (ms) | Decay a −20 dB (ms) | Decay a −40 dB (ms) | Sustain (dB) | Release a −20 dB (ms) | Release a −60 dB (ms) |
|---|---|---|---|---|---|---|
| 0 | 0 | 1.2 | 2.3 | −240 (silencio) | 0 | 0 |
| 16 | 47.1 | 58.7 | 120.9 | −45.56 | 60.2 | 199.1 |
| 32 | 92.4 | 118.9 | 245.4 | −35.48 | 119.6 | 399.9 |
| 48 | 176.5 | 226.3 | 470.1 | −29.35 | 229.4 | 777.5 |
| 64 | 466.3 | 612.5 | 1259.9 | −24.89 | 615.5 | 2094.8 |
| 80 | 1040.2 | 1361.8 | 2829.5 | −21.56 | 1371.1 | 4692* |
| 96 | 1831.3* | 2431.1 | 8326* | −18.86 | 2446.7* | 8328* |
| 112 | 2670.3* | 3527.1* | 7328* | −16.66 | 3567.7* | 12191* |
| 127 | 3316.5* | 4359.8* | 9091* | −14.88 | 4411.8* | 15099* |

\* De la toma larga `f3l_*` (§6.6); el resto, de `f3_*`. Antes del 2026-12-28 las celdas de CC 80–127 estaban capadas con la ventana corta (2.5–3.6 s).

- **[M]** Attack/Decay/Release son **exponenciales crecientes** por CC (×2 cada ~16 CC hasta 48; luego ×1.4–×1.9 por +16 CC) y **no tienen techo hasta CC127**: Attack 10–90 % = 3.32 s; Decay y Release a −60 dB = 15.1 s. Las celdas que la ventana corta dejaba capadas se midieron en las tomas largas `f3l_*` (§6.6, 6–30 s): **ninguna celda de la tabla queda capada**. Sustain es una **LUT de ganancia** claramente no lineal (0 → silencio; 127 → −14.88 dB; los escalones bajan de +10.1 dB entre CC16→32 a +1.8 dB entre CC112→127): usar la columna como LUT (9 puntos).
- **Nivel de salida:** la meseta de la envolvente es constante (−14.87 dB en las tomas largas con ventana RMS de 30 ms, CC96–127, §6.6) → la forma de ataque escala el tiempo, no el nivel. El antiguo −12.72 dB y la aparente caída a CC112/127 (−15.78/−17.89 dB) eran el máximo del rizado de la ventana de 4 ms contra la portadora de 130.8 Hz.

### 6.2 Filter ADSR (CC83..86) + Depth CC81, sobre sierra C2 con LP24 (c=30, r=50) [M, semi-cuantitativo]

El seguimiento se hace por **centroide espectral** (ventana 30 ms); los tiempos son orientativos (±30 ms), salvo sustain que es una LUT limpia.

- **Sustain (centroide Hz por CC85):** 0→69, 16→77, 32→95, 48→113, 64→140, 80→171, 96→209, 112→265, 127→321 (≈ LUT exponencial; buena fuente para la curva de sustain del filtro).
- **Attack 10–90 % (centroide):** 0→~2 ms, 16→31, 32→78, 48→174, 64→499, 80→563, 96→2000, 112→2902, 127→3590 ms (tomas largas `f3l_fenv_a_*`, gate 8 s; pico 331 Hz y hold 322 Hz en los tres, igual que el sustain de CC85=127 = 321 Hz). Misma curva que Amp Attack hasta CC64 (466 vs 499 ms: ±30 ms por el método); en la zona alta el filtro va ~1.1–1.2× más lento que el amp (2000/2902/3590 vs 1831/2670/3317 ms).
- **Decay (centroide; t50/t90 = tiempo a recorrer el 50/90 % de la caída desde el pico hasta el piso, ms):** 0→1.5/24.2, 16→—/41.9, 32→24.0/115.6, 48→25.4/136.5; con CC≥64 la ventana corta de 0.3 s no completaba la caída (cEnd 152–268 Hz). En tomas largas `f3l_fenv_d_*` (gate 8 s, pico 283–311 Hz, piso 68–73 Hz): 64→127.9/641.9, 80→315.9/1379.1, 96→587.3/2409.4, 112→778.9/3489.8, 127→1049.1/4109.5 ms.
- **Release (CC86, con amp release largo CC97=127 para ver la cola del filtro):** t50/t85 (ms): 0→inmediato (sin t50/t85 medibles; cae al piso en la primera ventana), 16→15/45, 32→34/97, 48→53/187, 64→143/482, 80→331/1103, 96→564/1924, 112→785/2715, 127→1054/3535. Los valores de 96/112/127 son de las tomas largas `f3l_fenv_r_*` (14 s, §6.6): la curva llega al piso real del filtro (67–68 Hz, estable en el último segundo); la ventana corta de 3.5 s subestimaba (532/1513, 712/1754, 693/1904 ms) porque su «final» aún era 87–116 Hz. → **[M]** misma ley creciente exponencial, sin techo hasta CC127.
- **Depth CC81 (sostenido):** centroide en hold: CC0→25 Hz, 32→63, 64→68, 96→127, 127→1331 Hz (pico 2901 Hz). CC81 escala lineal 0..127 → modelo 0..255 (default 128 = CC 64): los datos son compatibles con un control **bipolar** centrado en CC64 (apenas modula con CC64: hold 68 Hz) que abre el filtro hacia CC127 (hold 1331 Hz) y lo cierra hacia CC0 (hold 25 Hz); [H] la mitad CC<64 correspondería al lado negativo. Con la base de esta prueba (cutoff 30) el efecto en CC0 es cerrar casi del todo, no silencio.

### 6.3 Pitch Env (CC22 Amount, CC23 Attack, CC24 Decay) [M]

- **Amount bipolar (centro CC64):** pico de desviación (semitonos, ventana FFT 40 ms al inicio): CC32 → **−17.8 st** (f0 46.8 Hz), CC64 → 0, CC96 → **+17.6 st** (362.5 Hz), CC127 → **+35.0 st** (988.8 Hz); CC0 → ≤ −29.8 st (f0 en el piso de medida de 23 Hz: [H] simétrico ≈ −35 st). A los 0.5 s la desviación se ha reducido ~50 % (CC32 −8.9; CC96 +9.0; CC127 +18.0) con Decay CC24=64 → el envelope es A/D sin sustain: pico al inicio y caída lenta. [H] Rango total ≈ ±3 octavas (≈ ±35 st).
- **Attack (CC23, con Amount 127):** CC0→inmediato (pico 35.0 st sin tiempo 10–90 medible), CC32→150 ms (alcanza 35.7 st); CC64→897 ms, CC96→2936 ms, CC127→4185 ms hasta el 90 % del pico (35.9 st, f0 1038–1043 Hz; al pico: 1.14/3.72/5.30 s) — tomas largas `f3l_penv_a_*`, gate 10 s (§6.6). La ventana corta de 0.7 s sólo veía picos parciales (27.2/11.3/8.3 st).
- **Decay (CC24, Amount 127, Attack 0):** CC0→2 ms; CC32→97 ms (t50) / 321 ms (t10); CC64→503/1671 ms (t50/t10), CC96→1610/5349 ms, CC127→2289/7605 ms (`f3l_penv_d_*`, gate 12 s).

### 6.4 LFO: Rate CC29, Fade CC27, Depth CC26/28/30, Variación CC14 [M]

- **Rate (variación 1, CC14=0; amplitud de tremolo CC30=127; medida por cruces de envolvente RMS):**

| CC29 | 0 | 16 | 32 | 48 | 64 | 80 | 96 | 112 | 127 |
|---|---|---|---|---|---|---|---|---|---|
| Hz | <0.07 (sin ciclo en 13.6 s) | <0.07 | **0.36** | **1.77** | **7.81** | **25.0** | **52.6** | **≈87*** | no medible* |
| Método | ventana 13.6 s | ventana 13.6 s | ventana 13.6 s | 1.7 s | 1.7 s | 1.7 s | 1.7 s | espectro de envolvente | — |

\* Con la ventana RMS de 1 periodo (7.6 ms) el análisis da 43.5 Hz para 112 y 0 ciclos para 127 (`analysis_3.json`): por encima de ~50 Hz el método infravalora o pierde la modulación. Re-medido sobre los WAV (`lfo_rate_v1_112/127`) con el espectro de la envolvente RMS (ventanas 1–2 ms): 112 → pico en **86.8 Hz**; 127 → sin pico de modulación distinto de la portadora (el pico cae en 130.8 y 261.7 Hz, residuo de la nota) → **[H] rate ≳ 124 Hz, fuera del alcance de la medida.** **[H] LUT no lineal (aprox. ×2 cada 16 CC en la zona 32–96).** Comparar con el dominio SysEx de SYSTEM-1M (0.05..196 Hz, `ParameterRegistry.gen.h`): mismo orden de magnitud, **no verificado** como idéntico en SYSTEM-8.
- **LFO Variation (CC14 = 0, 64, 127 → modelo 0..2):** en variaciones 2 y 3 (CC14=64/127) las tasas medidas coinciden con la variación 1 donde el tremolo es visible (48→1.77, 64→7.87, 80→25.0, 96→52.6 Hz), pero **la profundidad de tremolo se anula** (`ampDepthRel` ≤0.03 con CC29 ≤32 y ≥112; 0.37 con 80; 0.09 con 96) frente a 0.9–1.0 de la variación 1. → [H] Las variaciones 2/3 cambian la forma/objetivo del LFO (posible S&H o ruteo distinto); **pendiente de barrido de forma de onda CC35 y de destino (pitch/filter)**. Conclusión provisional: **usar variación 1 (CC14=0) como LUT de rate.**
- **Fade Time CC27 (tremolo CC30=127, rate CC64; tiempo a 90 % de la profundidad final):** CC 0→≤5 ms, 16→≤5, 32→105, 48→355, 64→455, 80→955, 96→1805 (toma larga; 1855 en la de 3 s), 112→**4105**, 127→**7405** (`f3l_lfo_fade_*`, gate 13.8 s, §6.6). Profundidad final 67.9–69.3 dB en todos los casos: el antiguo «sin fade visible en 2.6 s» para CC127 era la ventana corta (a 5 s sólo lleva 25.7 dB de 67.9).
- **Depth bipolar (centro = CC64 = 0):**

| CC profundidad | 0 | 32 | 64 | 96 | 127 |
|---|---|---|---|---|---|
| Pitch (CC26): fracción de energía tonal `tonalEnergyFrac` (1.0 = sin modulación) | 0.119 | 0.745 | **1.000** | 0.740 | 0.121 |
| Filter (CC28): centroide mínimo/máximo (Hz, hold) | 97/203 | 114/163 | 132/134 | 113/163 | 98/204 |
| Amp (CC30): rango de amplitud (dB, p95−p5) | 32.2 | 14.3 | **1.85** | 14.8 | 31.1 |

→ **[M]** Simétrico y bipolar: CC64 = sin modulación; ±32 ≈ 50 % (aprox.); ±63 = 100 % (profundidad máxima; en pitch la energía sale totalmente de los armónicos exactos → desviación grande, [H] ±2–3 octavas).

### 6.5 Portamento CC5 y Velocity Sens CC53/CC54 [M]

- **Portamento (modo mono, `CC119=64` por `sc(1,0,2)`; salto C3→G3 48→55):** tiempo al 95 % del objetivo (f0 ≥ 186.2 Hz = 0.95×196.0): CC5 0→5 ms, 16→25, 32→35, 48→110, 64→290, 80→535; **CC5 96→955 ms, 112→1315 ms, 127→1535 ms** (medidos con las tomas largas limpias `f3p_porta_*`, §6.5.1). Curva creciente y monótona. Los valores CC5 0–80 son del método antiguo (tomas cortas `porta_*`, nota 2 a 0.5 s, instancia de plugin compartida entre tomas) y no se re-midieron en esta tanda.

#### 6.5.1 Portamento CC5 ≥96 con tomas largas limpias (`f3p_porta_{96,112,127}`, 96 kHz) [M]

**Hallazgo de método [M]:** el plugin hace *glide* ya en la **primera nota** de cada toma desde una afinación interna por defecto (≈70 Hz en una instancia nueva; medido con `s8_porta_pilot.py`, fuera del corpus). En las tomas cortas `porta_*` la nota 2 entraba a 0.5 s sin que la nota 1 (C3) hubiera llegado a su altura, así que la medida de ≥96 dependía del estado previo. **Captura limpia:** instancia de plugin nueva por toma (`reuse=False`), nota 1 C3 (vel 100) de 0 a 2.75 s (se asienta en 130.8 Hz sobre los 2.0–2.8 s), nota 2 G3 (vel 100) a los 2.5 s en legato y sostenida; duración 12/16/20 s para 96/112/127 (el glide termina en ~2.5 s y la cola muestra la afinación asentada). f0 por autocorrelación en ventanas de 50 ms cada 10 ms; tiempos desde el *note-on* de la nota 2 (2.5 s).

| CC5 | f0 antes del legato (Hz) | 50 % del tramo (163.4 Hz) | 90 % (189.5 Hz) | 95 % del tramo (192.7 Hz) | 99 % del tramo (195.4 Hz) | 95 % del objetivo (186.2 Hz) | 99 % del objetivo (194.0 Hz) | asentado ±0.3 Hz | f0 a +0.6 s | f0 a +1.0 s | f0 a +2.0 s | f0 final |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 96 | 130.8 | 375 ms | 1145 ms | 1365 ms | 1645 ms | **955 ms** | 1475 ms | 1755 ms | 175.6 | 187.2 | 195.9 | 196.0 |
| 112 | 130.3 | 515 ms | 1575 ms | 1825 ms | 2155 ms | **1315 ms** | 1945 ms | 2265 ms | 167.4 | 180.3 | 194.6 | 196.0 |
| 127 | 128.5 | 615 ms | 1845 ms | 2105 ms | 2435 ms | **1535 ms** | 2225 ms | 2555 ms | 163.0 | 176.2 | 191.4 | 196.0 |

- **[M]** f0 por autocorrelación en ventanas de 50 ms cada 10 ms; resultados en `analysis_3.json` → `tables.portamento` (95 % del objetivo) y `tables.long_portamento` (resto); tabla completa en `_state/tables_3.md`. `tramo` = intervalo C3→G3 en Hz lineales (`130.81 + frac·(196.0−130.81)`). `asentado` = último instante en que |f0−196.0| > 0.3 Hz + un paso; `cappedAtEnd=false` en las 3 tomas, 0 NaN/Inf y 0 muestras recortadas. **CC5 96, 112 y 127 llegan al objetivo en 0.96/1.32/1.54 s (95 % de 196.0 Hz) y quedan asentados en 1.76/2.27/2.56 s**; f0 final 196.0 Hz en las tres. A +0.6 s del legato aún van por 175.6/167.4/163.0 Hz y a +1.0 s por 187.2/180.3/176.2 Hz → el glide es lento al principio y se acelera en Hz (en cents es más regular).
- **[H]** La nota 1 a CC5=127 aún está en 128.5 Hz a los 2.44 s (31 cents por debajo de C3) → el tiempo real de glide desde C3 exacta sería ~1–2 % menor; el error es menor que la resolución de la ventana (50 ms).
- **Trazabilidad:** las 3 tomas `f3p_porta_*` están en `03_envelopes_lfo` con `ccState`/`ccBase` completos (80 CC: `CC5`=96/112/127, `CC119`=64, Init); las tomas cortas antiguas `porta_96/112/127` siguen en el corpus pero ya no se usan en `tables.portamento`.
- **Velocity → Filter (CC53) y Amp (CC54) con vel 32/64/96/127:**

| Sens CC | target | vel 32 | vel 64 | vel 96 | vel 127 |
|---|---|---|---|---|---|
| 0 | filter (cent Hz) | 147 | 147 | 147 | 147 |
| 64 | filter (cent Hz / rms) | 120 / −41.6 | 147 / −26.8 | 179 / −19.5 | 243 / −16.8 |
| 127 | filter (cent Hz / rms) | 47 / −53.0 | 147 / −26.8 | 243 / −16.8 | 558 / −15.3 |
| 0 | amp (rms dB) | −14.88 | −14.89 | −14.88 | −14.89 |
| 64 | amp (rms dB) | −20.57 | −18.98 | −15.45 | −10.86 |
| 127 | amp (rms dB) | −40.52 | −26.80 | −15.99 | −8.22 |

→ **[M]** Sens 0 = sin dependencia de velocidad; Sens 127: el amp mueve 32 dB de rango (vel 32..127); el filtro abre el cutoff monótonamente con la velocidad (centroide 47 → 558 Hz). La ley por CC de sensibilidad no se midió (sólo 0/64/127): [H] interpolación proporcional.

### 6.6 Tomas largas `f3l_*` (30 tomas, 96 kHz, 6–30 s) — celdas antes capadas [M]

Diseño (`tools/s8_long3.py`; mismos parches que `f3_*`, prefijo `f3l_`): Amp Attack CC96/112/127 (gate 9.5 s); Amp Decay 96/112/127 (gate 20 s); Amp Release 80/96/112/127 (gate 0.3 s, cola 8/16/24/30 s); Filter Attack 96/112/127 y Filter Decay 64/80/96/112/127 (gate 8 s); Filter Release 96/112/127 con `CC97=127` (cola 14 s); Pitch Env Attack 64/96/127 (gate 10 s) y Decay 64/96/127 (gate 12 s); LFO Fade 96/112/127 (gate 13.8 s). 30/30 `ok=true`, NaN/Inf=0, 308.7 MB de WAV; `cappedAtGate`/`cappedAtEnd`=false en todas las celdas (tablas `long_*` en `analysis_3.json` / `tables_3.md`).

**Amp Attack (CC89)** — ventana RMS de 30 ms (~4 periodos de C3): la ventana de 4 ms de las tomas cortas rizaba ±3 dB contra la portadora de 130.8 Hz y sesgaba el ataque lento (meseta y tiempo al pico).

| CC | Attack 10–90 % (ms) | Tiempo a 99 % (ms) | Meseta (dB) |
|---|---|---|---|
| 96 | 1831.3 | 2469 | −14.87 |
| 112 | 2670.3 | 3594 | −14.87 |
| 127 | 3316.5 | 4461 | −14.87 |

**Amp Decay (CC90, sustain 0) y Amp Release (CC97)** — tiempos a −20/−40/−60 dB (ms):

| CC | Decay −20 | Decay −40 | Decay −60 | Release −20 | Release −40 | Release −60 |
|---|---|---|---|---|---|---|
| 80 | — | — | — | 1363.8 | 2831.1 | 4691.7 |
| 96 | 2403.8 | 5004.0 | 8326.0 | 2446.7 | 5047.0 | 8327.8 |
| 112 | 3527.1 | 7327.9 | 12151.9 | 3567.7 | 7367.6 | 12191.0 |
| 127 | 4359.8 | 9091.3 | 15047.3 | 4411.8 | 9143.3 | 15099.5 |

**Filter Env (CC83 Attack, CC84 Decay, CC86 Release)** — centroide espectral, sierra C2 con LP24 (c=30, r=50, depth 105).

Attack (gate 8 s; pico 331 Hz y hold 322 Hz en los tres CC):

| CC | 10–90 % (ms) |
|---|---|
| 96 | 2000.1 |
| 112 | 2901.5 |
| 127 | 3589.9 |

Decay (gate 8 s; pico 283–311 Hz → piso 68–73 Hz):

| CC | t50 (ms) | t90 (ms) | cFloor (Hz) |
|---|---|---|---|
| 64 | 127.9 | 641.9 | 68 |
| 80 | 315.9 | 1379.1 | 68 |
| 96 | 587.3 | 2409.4 | 68 |
| 112 | 778.9 | 3489.8 | 69 |
| 127 | 1049.1 | 4109.5 | 73 |

Release (cola 14 s, amp release 127):

| CC | cNoteOff (Hz) | cEnd (Hz) | t50 (ms) | t85 (ms) |
|---|---|---|---|---|
| 96 | 323 | 68 | 564 | 1924 |
| 112 | 326 | 68 | 785 | 2715 |
| 127 | 320 | 67 | 1054 | 3535 |

**Pitch Env (CC23 Attack, CC24 Decay; Amount 127)** — pico de f0 1038–1043 Hz (35.9 st):

| CC | Attack a 90 % (ms) | Attack al pico (ms) | Decay a 50 % (ms) | Decay a 10 % (ms) |
|---|---|---|---|---|
| 64 | 897 | 1140 | 503 | 1671 |
| 96 | 2936 | 3720 | 1610 | 5349 |
| 127 | 4185 | 5300 | 2289 | 7605 |

**LFO Fade (CC27, tremolo CC30=127, rate CC64, gate 13.8 s):**

| CC | Profundidad final (dB) | Tiempo a 90 % (ms) | Profundidad a 5 s (dB) |
|---|---|---|---|
| 96 | 69.29 | 1805 | 67.73 |
| 112 | 68.90 | 4105 | 63.83 |
| 127 | 67.91 | 7405 | 25.69 |

- **[M]** Amp Attack no hace meseta a 1.8 s: sigue creciendo hasta CC127 (10–90 %: 1831/2670/3317 ms; 99 %: 2.47/3.59/4.46 s). CC96 coincide con la ventana antigua de 4 ms (1820 ms), pero el pico caía a CC112/127 por el rizado; con 30 ms la meseta es constante (−14.87 dB).
- **[M]** Amp Decay y Release comparten curva y son casi iguales a igual CC (Δ ≤ 2 %: CC127 4360 vs 4412 ms a −20 dB; 15.05 vs 15.10 s a −60 dB). Cada tramo de −20 dB multiplica el tiempo por ≈2.08 (96 y 112) y ≈1.65 el segundo; al subir de CC crece ×1.45–1.47 (96→112) y ×1.24 (112→127).
- **[M]** Filter Env: Attack 10–90 % = 2.00/2.90/3.59 s (96/112/127), ~1.1–1.2× el Amp Attack; llega a 331 Hz (hold 322 Hz = sustain de CC85=127). Decay a 90 % de 0.64 s (64) a 4.11 s (127); Release t85 de 1.92 s (96) a 3.54 s (127) hasta 67–68 Hz.
- **[M]** Pitch Env: Attack a 90 % del pico = 0.90/2.94/4.19 s (64/96/127); Decay a 10 % = 1.67/5.35/7.61 s. La ventana corta de 0.7 s sólo veía picos parciales (27.2/11.3/8.3 st), de ahí el falso «meseta».
- **[M]** LFO Fade: tiempo a 90 % = 1.81 s (96, control; 1.86 s en la toma de 3 s), 4.11 s (112) y 7.41 s (127); la profundidad final (67.9–69.3 dB) se alcanza dentro de los 13.8 s. A 5 s, CC127 lleva 25.7 dB de 67.9.

---

## 7. Fase 4 — Efectos y Amp Tone (96 kHz, 184 tomas: 100 base + 84 con tipos escalados)

### 7.1 Amp Tone CC69 (ruido blanco) [M]

| CC69 | 0 | 32 | 64 | 96 | 127 |
|---|---|---|---|---|---|
| rmsDb | −17.44 | −18.44 | −19.30 | −13.46 | −9.66 |
| centroide Hz | 7047 | 7305 | 7824 | 8876 | 9048 |
| pendiente 0.5–8 kHz (dB/oct) | −1.65 | −1.08 | −0.59 | +1.33 | +2.16 |

→ CC69 central (64) es el más oscuro en nivel; hacia 127 sube +9.6 dB y pendiente positiva (brillo). [H] Amp Tone = shelf/brillo con ganancia.

### 7.2 Effects pedals (CC70 tipo 0..5 escalado, CC71 Tone, CC12 Depth) [M]

"Gain vs off" = dB respecto a `fx_off` (Init sin efecto, rms −15.93 dB). Tipos: 0=OD, 1=DS, 2=MT, 3=FZ, 4=CR, 5=PH (Manual). Valores `gain (cent Hz)`:

| tipo | tone 32, d64 | tone 32, d127 | tone 64, d64 | tone 64, d127 | tone 96, d64 | tone 96, d127 |
|---|---|---|---|---|---|---|
| 0 OD | +4.60 (689) | **+11.80** (617) | −0.75 (914) | +4.74 (959) | −0.31 (1212) | +4.81 (1460) |
| 1 DS | +7.97 (854) | +9.18 (1672) | +0.55 (1541) | +1.88 (2555) | +0.60 (2528) | +2.00 (3960) |
| 2 MT | +6.78 (1057) | +10.69 (1814) | −0.19 (1542) | +3.62 (2597) | +0.07 (2177) | +4.03 (3749) |
| 3 FZ | +6.61 (656) | +6.74 (1939) | −0.64 (1041) | −0.28 (2960) | −0.57 (1573) | +0.02 (4437) |
| 4 CR | +1.42 (795) | +1.27 (648) | +0.71 (2082) | +0.73 (1858) | +0.70 (4441) | +0.60 (3972) |
| 5 PH | +2.11 (2310) | +3.10 (1787) | +2.60 (2255) | +3.18 (1759) | +2.87 (2460) | +3.64 (1874) |

- **[M]** OD gana hasta +11.8 dB con Tone bajo y Depth 127, con caída de centroide (distorsión + filtro paso bajo dependiente de Tone); FZ sólo "engancha" a Tone 32 (a 64/96 casi sin ganancia) y suena con mucho crest (compuerta); CR (crush) casi no cambia RMS (crest alto 14–16 dB) y sí el espectro; PH (phaser) +2–3.6 dB y crest alto. Salida completa 36 filas en `tables_4.md` (`fx`).
- Nota: las tomas `fx_*` originales usaban `CC70` crudo 0..5 (equivalente a tipo 0); el análisis usa las tomas `f4_fx_*` con tipos escalados; ambas están en el corpus.

### 7.3 Delay/Chorus (CC72 tipo 0..5 escalado, CC13 Time, CC94 Level) [M]

| tipo | comportamiento medido |
|---|---|
| 0 DLY | mono (corr 1.0). Time=0 → sin salida (cola −102.7 dB). Eco: Time 127 → pico en ~980 ms; Time 96 → ~440 ms; Time 32/64 → eco muy corto que se solapa con la nota (pico no resuelto a 250 ms). Cola (0.3–1.3 s) a Time 127: −21.9 dB. |
| 1 PAN | ping-pong estéreo: corr −0.26 (Time 0) → −0.15 (32) → 0.02 (64) → 0.27 (96) → 0.37 (127); picos de eco 0.325/0.475/0.830 s para Time 64/96/127. |
| 2 CH1 | coro: sin cola tras la nota (tail ≤ −169 dB); corr 0.51–0.82; centroide 2310–2932 Hz. |
| 3 CH2 | coro más ancho: corr −0.03..0.82 (variable con Time); centroide 2208–2990 Hz. |
| 4 FL | flanger: sin cola medible tras la nota (tail −94 a −205 dB); corr 1.0 (mono); centroide 2025–2707 Hz. |
| 5 DLY+CH | delay + chorus: picos de eco 380/570/980 ms para Time 64/96/127; corr 0.61–0.90; cola −19 a −21 dB (Time ≥64). |

- **Level CC94 (tipo DLY, Time 64):** CC0 → sin efecto/cola (−240 dB); 32 → cola tardía −35.3 dB; 64 → −29.3; 96 → −25.8; 127 → −23.5 dB (señal seca 0.05–0.25 s ≈ −15.0 dB constante) → **[M]** CC94 es el nivel de la señal procesada (wet); el seco no cambia.

### 7.4 Reverb (CC73 tipo 0..5 escalado, CC74 Time, CC91 Level) [M]

`rt60Est` ajustado por regresión sobre la cola (r² 0.80–0.97; **extrapolado**, la cola de 3.5 s no contiene un rt60 completo para los tiempos largos):

| tipo (nombre del Manual [H] el orden) | rt60 (Time 64) | rt60 (Time 127) | corr est. (T64 / T127) | cola final T127 (dB) |
|---|---|---|---|---|
| 0 AMBI | 0.43 s | 8.58 s | 0.85 / −0.27 | −41.9 |
| 1 ROOM | 0.50 s | 3.10 s | 0.92 / 0.75 | −83.1 |
| 2 HALL1 | 1.54 s | 6.85 s | 0.82 / 0.59 | −50.5 |
| 3 HALL2 | 1.83 s | 8.24 s | 0.81 / 0.55 | −46.7 |
| 4 PLATE | 2.05 s | 8.99 s | 0.79 / 0.53 | −43.6 |
| 5 MOD | 1.97 s | 8.65 s | 0.80 / 0.54 | −45.3 |

- **[M]** Time CC74=0 → tipos 0–1 sin cola medible; tipos 2–5 rt60 ≈ 0.24–0.27 s (cola muy corta, muere dentro de la ventana). CC74=64 → rt60 ~0.4–2.0 s según tipo; CC74=127 → 3.1–9.0 s. El tipo 1 (ROOM) es el más corto en ambos ajustes; los tipos 2–5 dan 6.9–9.0 s al máximo. La correlación estéreo baja con la cola (hasta −0.27 en el tipo 0 a tiempo máximo → decorrelación fuerte).
- **Level CC91 (tipo 2, Time 64):** CC0 → solo seco (cola −240 dB); 32 → tailPeak −34.1 dB; 64 → −29.0; 96 → −28.9; 127 → −22.0 dB; corr estéreo 1.0 → 0.198 al subir Level; el RMS total apenas cambia (−27.0 → −28.7 dB) → **[M]** Level es inyección wet (no sustituye al seco).

---

## 8. Fases 5 y 6 — Corpus A/B de presets complejos y baseline

### 8.1 Presets complejos (`05_complex_presets`, 160 tomas, 48 kHz)

- **Diseño [definido en `tools/s8_presets.py` y publicado en `PRESET_BENCHMARK_RECIPES.json`]:** 8 presets originales `P01..P08` × 5 notas `N1_Low (C2)`, `N2_Mid (C3)`, `N3_High (C5)`, `N4_Chord_Dyn (Do mayor, 4 velocidades)`, `N5_Phrase_Expr (9 notas + pitch bend + CC1)` × 4 variaciones `V0_Base`, `V1_Dry (CC12=CC94=CC91=0)`, `V2_FilterSweep (rampa CC3/CC9 a mitad de nota)`, `V3_AltVar (cambia Filter Variation, Variación OSC1, Color y CC55)`.
- Cada receta incluye el **vector CC completo** (80+ CC), las notas, bend y CCs en segundos relativos a t=0 (inicio de la nota). Todos los WAV son 48 kHz/32-bit float con `pre=0.35 s` recortado (o pre-wet 3.0 s cuando el preset lleva FX).
- **Resumen por preset y variación (media de las 5 notas):** rms dB / centroide Hz / corr estéreo (tabla completa en `_state/tables_56.md`):

| preset | V0_Base | V1_Dry | V2_FilterSweep | V3_AltVar |
|---|---|---|---|---|
| P01 Analog Brass Poly | −23.5 / 1278 / 0.05 | −23.8 / 1319 / 1.00 | −24.8 / 3817 / 0.04 | −27.1 / 2674 / 0.01 |
| P02 Acid Reso Bass | −13.6 / 803 / 1.00 | −26.9 / 421 / 1.00 | −13.9 / 1986 / 1.00 | −15.8 / 4750 / 1.00 |
| P03 Sync XMod Lead | −22.6 / 654 / 0.35 | −25.6 / 660 / 1.00 | −25.6 / 1989 / 0.36 | −23.2 / 908 / 0.33 |
| P04 RingMod FM Bell | −23.5 / 5390 / 0.95 | −23.6 / 5401 / 1.00 | −26.4 / 8528 / 0.94 | −16.5 / 2102 / 0.95 |
| P05 Supersaw Pad Stereo | −19.7 / 968 / 0.48 | −23.2 / 968 / 1.00 | −22.2 / 3780 / 0.47 | −18.3 / 1825 / 0.50 |
| P06 SideBand Formant Tex | −29.5 / 9127 / 1.00 | −30.4 / 9392 / 1.00 | −29.3 / 9233 / 1.00 | −20.5 / 4968 / 0.99 |
| P07 Vintage Plugout Strings | −7.3 / 1127 / 0.49 | −7.4 / 1012 / 1.00 | −7.1 / 1215 / 0.49 | −23.7 / 2709 / 0.49 |
| P08 Percussive Pluck Crush | −38.3 / 2758 / 0.98 | −38.5 / 1825 / 1.00 | −38.2 / 2579 / 0.99 | −29.0 / 2907 / 0.98 |

- **[M] Tipos de efecto (2026-12-28, `sc(tipo,0,5)`):** los tipos `CC70/CC72/CC73` de P01–P08 se envían ya escalados (`0,25,51,76,102,127` = índices 0..5; `PRESET_BENCHMARK_RECIPES.json` → `choiceCCs.fx_type_CC70_dch_type_CC72_rev_type_CC73`). Tipos efectivos (sólo suenan los que tienen nivel > 0: `CC12` FX, `CC94` Delay/Chorus, `CC91` Reverb): P01 CH2 + HALL1 (`72=76`, `73=51`); P02 OD (`70=0`; DLY/PLATE con nivel 0); P03 PAN (`72=25`; `73=102` PLATE con `CC91=0`); P04 PLATE (`73=102`); P05 DLY+CH + HALL2 (`72=127`, `73=76`); P06 PH + ROOM (`70=127`, `73=25`); P07 CH1 + HALL1 (`72=51`, `73=51`); P08 CR + AMBI (`70=102`, `73=0`). Los tipos que el preset no fija heredan del Init (`70=0` OD, `72=0` DLY, `73=102` PLATE), ya en escala lineal.
- **[M]** V1_Dry (`CC12=CC94=CC91=0`) quita el wet: sube la correlación estéreo a 1.00 en todos los presets que tenían wet estéreo (P01 0.05→1.00, P03 0.35→1.00, P04 0.95→1.00, P05 0.48→1.00, P06 0.995→1.00 (ya casi mono), P07 0.49→1.00, P08 0.98→1.00; P02 ya era 1.00) y baja el nivel (más en P02 −13.3 dB, P05 −3.5 dB y P03 −3.0 dB; apenas en P01, P04, P07 y P08, Δ −0.1..−0.2 dB). V2_FilterSweep sube el centroide frente a V1_Dry en todos salvo P06 (9392→9233 Hz): P01 1319→3817, P02 421→1986, P03 660→1989, P04 5401→8528, P05 968→3780, P07 1012→1215, P08 1825→2579. V3_AltVar frente a V0 cambia el timbre sobre todo en P07 (rms −7.3→−23.7), P06 (−29.5→−20.5, cent 9127→4968), P04 (−23.5→−16.5, cent 5390→2102) y P08 (−38.3→−29.0); P02 sólo sube centroide (803→4750). Niveles: P08 es el más flojo (rms medio −38.3 dB) y P07 el más caliente (−7.3 dB). **22 de las 160 tomas superan 0 dBFS en float** (máx. +5.98 dBFS en P07; P04 +5.42, P06 +4.16, P08 +2.72, P05 +2.27); no hay recorte de cuantización porque los WAV son 32-bit float, pero al reproducir en punto fijo habría que atenuar.
- **Coherencia del re-render [M]:** frente a las tomas antiguas (tipos crudos → tipo 0), P02 (sin cambio de tipo efectivo) coincide con ΔRMS ≤ 0.01 dB y Δcentroide ≤ 5 Hz; P01, P03–P08 cambian sólo en V0/V2/V3 (wet), con ΔRMS de +1.8 dB (P05) a −16.1 dB (P08) en V0; V1_Dry queda igual dentro del no determinismo (±0.7 dB).

### 8.2 Baseline de 4 tomas (`06_baseline_4take`, 48 kHz, 72 000 frames = 1.5 s, bloque 64)

Guion fijo de `AUDIO_BASELINE_METHODOLOGY.md`: acorde 60/64/67 (vel 114/91/70) en t=0; bend 16383 en 0.20 s; nota 72 (vel 121) + aftertouch 96 en 0.40 s; bend 8192 + aftertouch 0 en 0.60 s; note-off de todo en 0.8667 s. Parches: Init, P01, P02, P03.

| toma | rmsDb | peakDb | centHz | corr |
|---|---|---|---|---|
| bs_init | −11.44 | **+0.64** | 3209 | 1.00 |
| bs_P01 | −19.41 | −2.49 | 2664 | 0.012 |
| bs_P02 | −14.48 | −4.68 | 1127 | 1.00 |
| bs_P03 | −22.06 | −8.10 | 1086 | 0.353 |

→ **[M]** `bs_init` supera 0 dBFS en float (+0.64 dB, sin clip): la comparativa 1:1 con ABDRSYS8 debe hacerse en float o con −6 dB de margen para no recortar. Con los tipos escalados, P01 (CH2 + HALL1) y P03 (PAN) tienen wet estéreo (corr 0.012 y 0.353) y P02 (OD) e Init son mono.

---

## 9. Metadatos de recursos y DRAFT_NOTES #17–22 (extracción limpia, `tools/s8_meta.py`)

Salida: `_captures/SYSTEM-8/_state/cleanroom_metadata.json` (solo nombres, rangos y defaults leídos de `Script.xml`; sin código).

| Nota | Qué aporta esta campaña |
|---|---|
| **#17** (mapa SysEx, `sysexAddressVerified: false`) | No cambia: la verificación contra hardware sigue pendiente. Sí se confirma que el audio responde a los CC y no a PC/Bank; SysEx por MIDI virtual sigue sin probar (sin loopMIDI). |
| **#18** (dominio/Defaults del patch Init) | **Extractor `Script.xml` hecho:** defaults reales del VST2 y VST3 para 12 structs (`LFO, OSC1, OSC2, MIX, PIT, FLT, AMP, EFX, CTRL, EXTEND, PAT_NAME2, PAT_NAME3`). Los más relevantes: LFO Rate 84/255 (CC 42), LFO Wave 0, Pitch/Filter/Amp Depth 128 (CC 64 = centro), OSC1 Wave 0, OSC1 Range 3 (8'), OSC1/2 MOD 0, OSC2 Fine 128 (CC 64), OSC2 Coarse 11, Mixer OSC1 128/255 (CC 64), OSC2/3/Noise 0, Noise Type 1, Filter Cutoff 255 (CC 127), Reso 0, Filter Key Follow 128 (CC 64), Filter Env 128 (CC 64), Amp Sustain 255 (CC 127), Effect Depth 0, Delay Time 128 (CC 64), Delay/Rev Level 0, Portamento 0, Bend Range 11 (CC 61), Mod Assign 0, Tempo Sync 0, Patch Level 128, Reverb Type 4 (CC 102), Reverb Time 180 (CC 90), OSC3 Wave 1 (CC 25), Filter Type 0, Effect Type 0, Delay Type 0, LFO Variation 0. `D.INIT` (`s8_defs.py`, usado en todo el corpus) reproduce estos defaults escalados a CC (modelo 0..255 → `round(m*127/255)`, rango 0..N → `round(m*127/N)`), con un ajuste conocido: `CC16` (Mixer OSC1) = 127 en lugar de 64 (`CC11=127` no se ha podido mapear a los 12 structs del `Script.xml`). El rango SysEx 0..255 vs CC 0..127 (7 bits) y las variaciones "0..8" del recurso vs 1..8/1..3 del manual siguen pendientes de reconciliar (la medición §3.3/§4.2 da la ley real de CC para variaciones de oscilador). |
| **#19 / #20** (Seq Step Data, áreas de sistema) | No tocadas (fuera del alcance de audio). |
| **#21** (conflictos VST2 vs VST3) | **`Script.xml` de ambas revisiones difiere exactamente en 4 hojas** (en los 12 structs): `CTRL (MOD ASIGN) 0..127 def 0` [VST2] vs `CTRL PORTA TYPE 0..1 def 0` [VST3]; `EXTEND (OSC1 EXTEND) 0..1 def 0` [VST2] vs `EXTEND CIRCUIT MOD 0..255 def 0` [VST3]. Resto de hojas idénticas en nombre/rango/default. La consecuencia sonora se midió en Fase 0: diferencia en la respuesta a `CC3=0` (VST2 −42.08 dB vs VST3 −33.85 dB RMS, misma forma espectral) y coincidencia en el resto de tomas VST2/VST3 comparadas (±0.01–0.02 dB; `CC91=127`: −17.17 vs −17.16 dB, corr 0.212 vs 0.216). La correspondencia SysEx (`03 00 00 68` / `03 00 00 7C`) sigue sin verificar contra hardware. |
| **#22** (77 filas de apoyo fuera de inventario) | No ampliado; los parámetros MFX/assign/CV/SCATTER siguen fuera del inventario de 189. |

- **`TextCodeTable.dat` (limpio):** VST2 9315 B, VST3 8829 B; 147 cadenas cada uno, 24/22 URLs. Contenido: mensajes de error/UI (apertura de ficheros, conexión PLUG-OUT, manual PDF, activación, diálogos), **ninguna etiqueta de tipos de FX/parámetros** → no sirve para la decisión #18 (etiquetas de menús FX). Queda descartado como fuente.

---

## 10. Trazabilidad VST2 v1.3.3 vs VST3 v1.4.1 vs hardware

| Fuente | Qué cubre aquí | Estado |
|---|---|---|
| **VST2 v1.3.3** (REAPER, offline) | Todas las mediciones de fases 1–6 + 00_extra + 00_probe + barrido denso f6 completo (864) + bordes de banda 8..23 `cb_*` (108) + bordes de bandas 2..8 `ce_*` (504) + borde CC 7/8 `cb_v7_*` (36) + portamento limpio f3p + test Mod Sens Filter `mx_*` (3101 tomas) | **Medido** [M] |
| **VST3 v1.4.1** (REAPER, offline) | Fase 0: 8 tomas (base, CC3 0/127, CC46=1, CC51=1, CC91=127, PC0/1) + §13: 282 puntos clave (bordes CC103/104, centros de banda OSC1, PWM y CC109) | **Medido** [M]; coincide con VST2 en que responde a CC y en PC sin efecto; difiere en CC3=0 (§3.1); en §13 coincide con VST2 en centros (0.5 % medio), RMS (0.02 dB medio), PWM y CC109, y reproduce los mismos saltos CC 23/24 y 39/40 |
| `Script.xml` VST2 + VST3 (recursos instalados) | Defaults/hojas de parámetros (§9) | **Leído** [M] (2 revisiones) |
| Manual de referencia v1.30, Chart MIDI 1.02, `PARAMETER_INVENTORY.md` | Nombres y rangos de CC, orden de tipos de filtro/FX/OSC | **Coincide** con lo medido en los casos comprobables (nombres de tipo FX/reverb, rango 0..255, variaciones 1..8) |
| Hardware SYSTEM-8 | Nada | **No medido** |

- **Criterio:** lo marcado [M] es 1 fuente de audio VST2; se considera **verificado (2 fuentes)** cuando coincide con el Manual/Chart/`Script.xml` (todos los rangos 0..255, Wave 0..5, Filter Type 0..5, FX Type 0..5, Bend Range 0..23, nomenclatura). Lo demás es **inferido** [H] y queda listado en §11.
- Comparaciones 1:1 futuras contra `ABDRSYS8` deben usar VST2 (o VST3 si se re-mide la fase 0 con más casos) y métricas RMS/centroide/bandas/envolvente, nunca igualdad muestra a muestra (§3.2).

---

## 11. Anomalías, límites de medida y pendientes

1. **OSC variaciones (resuelto 2026-12-29, barrido denso f6 completo, 864 tomas, §4.2.1):** el índice 1 (CC 8..23) tiene 6 curvas de Color; el índice 2 (CC 24..39) es una ley morph suave propia; los índices 3–8 (CC 40..127) colapsan en una sola ley (Δcentroide ≤ 323 Hz entre los 6 índices, media 74 Hz; ΔRMS ≤ 0.01 dB), con el barrido de 9 puntos de Color × 6 ondas × 2 osciladores ya completo también para 3/5/8. Los bordes de la banda 8..23 (CC 8, 15, 23) se comprobaron el 2026-12-29 para las 6 ondas y los 2 osciladores (§4.2.2, 108 tomas): misma variación 2 que CC 16 (Δcentroide medio 32–40 Hz, máx. 271 Hz; ΔRMS ≤ 0.15 dB en ondas 0–4). **Bordes de las demás bandas resueltos 2026-12-29 (§4.2.3, 504 tomas `ce_*`):** CC103/CC104 = 24, 39, 40, 55, 56, 63, 71, 72, 87, 88, 103, 104, 119, 120 con 6 ondas × Color {0, 64, 127} × 2 osciladores; cada CC coincide con el centro de su banda (ΔRMS ≤ 0.01 dB, Δcentroide medio 3–44 Hz, máx. 299 Hz) y hay salto real en CC 23/24 y CC 39/40, pero no entre los índices 3–8. **Borde CC 7/8 resuelto 2026-12-30 (§4.2.4, 36 tomas nuevas `cb_v7_*` + 36 existentes `cb_v8_*`):** con las 6 ondas × Color {0, 64, 127} × 2 osciladores, CC 7 = variación 1 (Δcentroide medio 82 Hz frente a var1 en OSC1, 36/36 puntos de CC 8 en var2; salto CC 7→8 medio 1808/1836 Hz) → el borde real está entre 7 y 8. Queda pendiente la confirmación en hardware.
2. **LFO variaciones 2 y 3** (CC14=64/127): profundidad de tremolo anulada o reducida en la mayoría de CC29; no se ha aislado el porqué (forma/objetivo/trigger). Usar var. 1 como LUT provisional.
3. **LFO Rate > ~50 Hz:** el método de envolvente por periodo subestima (CC96 52.6 bien; CC112 43.5, mal); re-medido con espectro de envolvente: CC112 ≈ 87 Hz. CC127 no es medible con envolvente (la modulación se confunde con la portadora a 130.8 Hz) → [H] ≳ 124 Hz. Falta un método de demodulación para el extremo alto.
4. **Filtros:** la respuesta variación × tipo se entrega como LUT de 4 puntos × 6 tipos (192 tomas) sin comprimir a fórmula; los tipos HPF x variación se reducen casi a silencio en varios casos (v1 t3–t5); el orden exacto de tipos LPF/HPF se asume del Manual/Chart [H]. Depth CC81 (`f3_fenv_d*`) y Filter Env (`f3_fenv_*`) se midieron sólo con 5 valores de CC (0/32/64/96/127) sobre la base cutoff 30: falta una rejilla fina y otra base de cutoff.
5. **Tiempos largos de Fase 3 (resuelto 2026-12-28, `f3l_*`):** 30 tomas largas (6–30 s, 96 kHz, §6.6) desbloquean todas las celdas capadas de la fase: Amp Attack/Decay/Release, Filter Attack/Decay/Release, Pitch Env Attack/Decay y LFO Fade; `cappedAtGate`/`cappedAtEnd`=false en todas. El único `cappedAtEnd` que queda en `analysis_3.json` es `filter_adsr_centroid` release CC0, que no es un tope: con CC86=0 el filtro cae al piso en la primera ventana (no hay t50/t85 que medir). **Portamento ≥96 resuelto 2026-12-29:** 3 tomas largas limpias `f3p_porta_{96,112,127}` (instancia nueva por toma, nota 1 asentada antes del legato; §6.5.1) dan 955/1315/1535 ms al 95 % del objetivo y asentamiento 1755/2265/2555 ms; `cappedAtEnd=false`. Queda pendiente re-medir CC5 0–80 con el mismo método limpio (las tomas cortas `porta_*` usan nota 2 a 0.5 s con la nota 1 aún sin asentar).
6. **Filtro Env tiempos:** medidos por centroide espectral (ventana 30 ms) → ±30 ms. El Decay con CC≥64, que quedaba incompleto en la ventana de 0.3 s, se midió en `f3l_fenv_d_*` (gate 8 s; 0.64–4.11 s a 90 %, piso 68–73 Hz). El Sustain (LUT centroide→CC85), el Attack (`f3l_fenv_a_*`) y el Release (`f3_fenv_r_*` + `f3l_fenv_r_*`) son fiables.
7. **Mod Wheel → Filter (resuelto 2026-12-29, §3.2.1):** el CC de `MOD SENS FILTER` es **CC109** [M]. Con `CC1=127`, `CC3=127` y `CC81=0`, `CC109=64/127` produce oscilación de centroide (std 212/396 Hz; swing 594/1081 Hz) con f0 fija en 130.8 Hz y RMS sin cambio; con `CC1=0` o `CC109=0` no hay efecto. Descartados con Mod Wheel: CC49, CC68, CC75. Control positivo: `CC80` modula pitch (f0 std 68.9 Hz a 127). Queda pendiente la forma exacta de la profundidad (octavas/Hz vs CC109), el rango completo del parámetro del modelo (0..255) y la prueba en hardware. Sigue medido que `CC68` controla la sensibilidad de pitch bend (0 = bend sin efecto; 127 = ±12 st).
8. **Tipos de efecto en presets P01–P08 (resuelto 2026-12-28):** antes escritos como índice crudo (tipo efectivo 0). Ahora `s8_presets.py` usa `sc(tipo,0,5)` y se re-renderizaron las 160 tomas de `05_complex_presets` y las 4 de `06_baseline_4take` (el baseline usa P01–P03), con `manifest.json`, `analysis_56.json`, `tables_56.md` y `PRESET_BENCHMARK_RECIPES.json` regenerados (160/160 ok, NaN/Inf=0). Límite que queda: P02 (DLY/PLATE) y P03 (PLATE) tienen `CC94/CC91=0`, así que en esos dos presets sólo suenan OD y PAN; FL, DS, MT, FZ y MOD no aparecen en ningún preset (sí en la Fase 4).
9. **Tomadas originales de Fase 4 (100) y Fase 3–1 parciales:** se conservan en el corpus con sus nombres originales (`fx_*`, `dch_*`, `rev_*`, `lfo_rate_*`, etc.) pero el análisis usa las versiones corregidas (`f3_*`, `f4_*`, `f5_*`, `00_extra`). No mezclar: nombres `f3_/f4_/f5_` = series definitivas.
10. **Determinismo:** no se puede exigir igualdad muestra a muestra entre renders; el umbral de aceptación A/B debe basarse en métricas (p. ej. |ΔRMS| ≤ 0.1 dB, Δcentroide ≤ 3 %, correlación de envolvente y distancia espectral).
11. **Hardware:** ninguna cifra verificada contra SYSTEM-8 real; SysEx/DT1/RQ1 sin probar (falta loopMIDI o interfaz MIDI).
12. **Alcance VST3 v1.4.1 (§13):** los 282 puntos clave (bordes CC103/104, centros de banda OSC1, PWM y CC109) coinciden con VST2 v1.3.3 (centroide medio 0.5 %, |ΔRMS| medio 0.02 dB, PWM 0.03 pp, CC109 idéntico). Diferencias locales: |ΔRMS| máximo 1.4 dB en `o1cb_v23_w5_c127` (y 0.82–1.35 dB en `w5` de `idx1`/Color 64–127, señales de −67 dB); Δcentroide máximo 309 Hz (4.2 %, `i6_w1_c127`). Queda pendiente ampliar VST3 a filtros, FX, envolventes/LFO y corpus A/B completo, además de la confirmación en hardware.

---

## 12. Reproducción y ficheros

- **Toma completa:** `manifest.json` (25.5 MB, 3391 tomas; incluye 3109 VST2 y 282 VST3 de `vst3_key`; el campo `wav` es la ruta relativa a `_captures/SYSTEM-8/`, p. ej. `01_oscillators/o1_v1_w0_n48.wav`; campos `ccState`, `midiEvents` con sample exacto para REAPER/DAW; `sha256` por WAV; 3391/3391 WAV presentes, 3391/3391 `ok=true`). Las tomas f6 (`o1cd_*`, `o2cd_*`) están en la fase `01_oscillators` con `ccState`/`ccBase` completos (80 CC) y `notes` con `osc`, `model_idx`, `band`, `var_cc`, `osc_wave`, `wave_cc`, `color_cc`. Las tomas `f3p_porta_*` están en `03_envelopes_lfo` con `ccState`/`ccBase` completos y `notes` con `porta_cc`, `note_from`, `note_to`, `legatoAt`, `targetHz`, `freshInstance`.
- **Tablas completas:** `_captures/SYSTEM-8/_state/tables_{0,1,2,3,4,56,extra,dense,dense_border,dense_border2}.md` + JSON `analysis_*.json` (todos los valores por toma, incluidas las celdas no reproducidas en este resumen).
- **Recetas A/B:** `ABDShared/Docs/projects/ABDRSYS8/PRESET_BENCHMARK_RECIPES.json` (8 presets × 5 notas × 4 variaciones, vectores CC completos, eventos MIDI con tiempos y samples, reglas de V1/V2/V3).
- **Scripts:** `tools/s8_capture_lib.py` (render REAPER→Lua, recorte, métricas), `s8_defs.py` (80 CC, INIT, `sc`, `patch`), `s8_phases.py` (fases 1–4), `s8_presets.py` (fases 5–6), `s8_extra0.py` (fase 0 extra: determinismo, bend, mod, escala variación), `s8_fix3.py` / `s8_fix4.py` / `s8_fix5.py` (series corregidas), `s8_long3.py` (tomas largas `f3l_*` de la Fase 3), `s8_dense.py` + `s8_dense_resume.py` (barrido denso de Color `f6`: 864 tomas, índices 1–8; `s8_dense_resume.py` mide las ya presentes y renderiza las que faltan en lotes de 30), `s8_dense_border.py` (bordes de la banda 8..23 `cb_*`: captura y análisis; `S8_INSTANCE=f6 python s8_dense_border.py capture analyze`), `s8_dense_border2.py` (bordes de las demás bandas 2..8 `ce_*`: captura y análisis; `S8_INSTANCE=f6 python s8_dense_border2.py capture analyze`), `s8_porta.py` (portamento limpio `f3p_porta_*`; el piloto de método fue `s8_porta_pilot.py`, sus WAV se borraron y no están en el corpus), `s8_modsens.py` (captura y análisis del test Mod Sens Filter: `S8_INSTANCE=f6 python s8_modsens.py capture analyze`), `s8_border78.py` (borde CC 7/8: 36 tomas nuevas `cb_v7_*` y análisis frente a CC 8/var1/var2; `S8_INSTANCE=f6 python s8_border78.py capture analyze`), `s8_analyze.py` (análisis + manifest + recipes; `dense` genera `analysis_dense.json`/`tables_dense.md`), `s8_vst3_key.py` (puntos clave VST3 v1.4.1 frente a VST2: 282 tomas; `S8_INSTANCE=v3 python s8_vst3_key.py capture analyze`), `s8_meta.py` (metadatos `Script.xml`/`TextCodeTable.dat`).
- **Comandos:**
  - `S8_INSTANCE=a python s8_phases.py 1 2 3 4 6 5` (núcleo; una instancia REAPER a la vez)
  - `S8_INSTANCE=b python s8_fix3.py` · `S8_INSTANCE=c python s8_extra0.py` · `S8_INSTANCE=d python s8_fix4.py` · `S8_INSTANCE=e python s8_fix5.py` · `S8_INSTANCE=a python s8_long3.py` (tomas largas de Fase 3)
  - `S8_INSTANCE=f6 python s8_dense.py` (barrido denso f6; si un lanzamiento de REAPER queda vivo y bloquea el siguiente lote: `S8_INSTANCE=f6 python s8_dense_resume.py`)
  - `S8_INSTANCE=f6 python s8_dense_border.py capture analyze` (108 tomas `cb_*`; `analyze` solo regenera `analysis_dense_border.json`/`tables_dense_border.md`)
  - `S8_INSTANCE=f6 python s8_dense_border2.py capture analyze` (504 tomas `ce_*`; `analyze` solo regenera `analysis_dense_border2.json`/`tables_dense_border2.md`)
  - `S8_INSTANCE=f6 python s8_modsens.py capture analyze` (30 tomas `mx_*`; `analyze` solo regenera `analysis_modflt.json`/`tables_modflt.md`)
  - `S8_INSTANCE=f6 python s8_border78.py capture analyze` (36 tomas nuevas `cb_v7_*`; `analyze` solo regenera `analysis_border78.json`/`tables_border78.md`)
  - `python s8_analyze.py 0 1 2 3 4 5 6 extra dense manifest recipes`
- **Tamaño y limpieza:** `_captures/SYSTEM-8` ocupa ~2.7 GB (WAV + manifest + `_ab`), fuera de Git; `_raw` y los temporales `%TEMP%\s8_cap*` se borraron tras validar. No se han hecho commits ni se ha tocado `ABDShared/Contracts/`.
- **Re-render 2026-12-28:** `05_complex_presets` (160 WAV, 490 s), `06_baseline_4take` (4 WAV, 17 s), `03_envelopes_lfo` (30 tomas largas `f3l_*`, 308.7 MB de WAV, 154 s), `manifest.json` (1564 tomas, 10.76 MB), `_state/analysis_{3,56}.json`, `_state/tables_{3,56}.md`, `_state/03_envelopes_lfo_f3l_{takes,results}.json`, `_state/05_complex_presets_{takes,results}.json`, `_state/06_baseline_4take_{takes,results}.json` y `PRESET_BENCHMARK_RECIPES.json` (23.4 KB) regenerados. Los WAV anteriores de fases 5/6 se sustituyeron.
- **Añadido 2026-12-29 — portamento limpio CC5 ≥96:** 3 WAV nuevos en `03_envelopes_lfo` (`f3p_porta_96.wav` 12 s, `f3p_porta_112.wav` 16 s, `f3p_porta_127.wav` 20 s; 36.9 MB en total), `_state/03_envelopes_lfo_f3p_{takes,results}.json`, `analysis_3.json` y `tables_3.md` regenerados (claves `portamento` y `long_portamento`), `manifest.json` regenerado (2107 tomas, 15.14 MB) y §6.5/§6.5.1/§11.5 actualizadas. Las tomas `f3l_porta_*` de la primera prueba (método contaminado: la nota 1 no llegaba a C3 antes del legato y el estado venía de la toma anterior) se borraron del corpus antes de grabar las `f3p_porta_*`.
- **Añadido 2026-12-29 — bordes de la banda 8..23 (`cb_*`):** 108 WAV nuevos en `01_oscillators` (`o{1,2}cb_v{8,15,23}_w{0-5}_c{0,64,127}.wav`, 499 244 B cada uno, 53.9 MB en total; 96 kHz, 0.65 s, C3 vel 100), `_state/01_oscillators_f6b_{takes,results}.json`, `_state/analysis_dense_border.json`, `_state/tables_dense_border.md`, `manifest.json` regenerado (2569 tomas, 18.87 MB, 2569/2569 `ok=true`) y §1/§3.3/§4/§4.2.1/§4.2.2/§10/§11.1/§12 actualizadas. Render en 4 lotes (160 s); el proceso REAPER de cada lote se cerró al terminar (0 procesos vivos).
- **Añadido 2026-12-29 — bordes de las demás bandas (`ce_*`):** 504 WAV nuevos en `01_oscillators` (`o{1,2}ce_v{24,39,40,55,56,63,71,72,87,88,103,104,119,120}_w{0-5}_c{0,64,127}.wav`, 499 244 B cada uno, 251.6 MB en total; 96 kHz, 0.65 s, C3 vel 100), `_state/01_oscillators_f6c_{takes,results}.json`, `_state/analysis_dense_border2.json`, `_state/tables_dense_border2.md`, `manifest.json` regenerado (3073 tomas, 22.93 MB, 3073/3073 `ok=true`) y §1/§2/§3.3/§4/§4.2.1/§4.2.3/§10/§11.1/§12 actualizadas. Render en 17 lotes (867 s); el proceso REAPER de cada lote se cerró al terminar (0 procesos vivos).
- **Añadido 2026-12-29 — barrido denso de Color completo (índices 3/5/8):** 324 WAV nuevos en `01_oscillators` (`o{1,2}cd_i{3,5,8}_w{0-5}_c{0,16,32,48,64,80,96,112,127}.wav`, 499 244 B cada uno, 161.8 MB en total; 96 kHz, 0.65 s, C3 vel 100), `_state/01_oscillators_f6_{takes,results}.json` reescritos con las 864 tomas (las 540 previas se re-midieron desde disco, mismas WAV), `_state/analysis_dense.json` (864 tomas, 864/864 ok, 0 NaN/Inf; `dense_idx_spread` con `centSpreadMorph`/`centSpread358`/`centSpread467`/`centDiff358_467`), `_state/tables_dense.md`, `manifest.json` regenerado (2461 tomas, 18.0 MB, 2461/2461 `ok=true`) y §1/§3.3/§4/§4.2/§4.2.1/§10/§11.1/§12 actualizadas. Render en 11 lotes de 30 tomas (573 s); el proceso REAPER de cada lote se cerró al terminar (0 procesos vivos).
- **Añadido 2026-12-29 — MOD SENS FILTER = CC109 (`mx_*`):** 30 WAV nuevos en `00_extra` (`mx_cc{49,68,75,80,109}_v{0,64,127}_mw{0,127}.wav`, 1.229 MB cada uno, 36.9 MB en total; 96 kHz, 1.6 s, C3 vel 100), `_state/00_extra_modflt_{takes,results}.json`, `_state/analysis_modflt.json`, `_state/tables_modflt.md`, `manifest.json` regenerado (2137 tomas, 15.38 MB, 2137/2137 `ok=true`) y §1/§3.2.1/§10/§11.7/§12 actualizadas. El proceso REAPER del lote se cerró al terminar (0 procesos vivos).
- **Añadido 2026-12-29 — barrido denso de Color f6:** 540 WAV nuevos en `01_oscillators` (`o1cd_i{1,2,4,6,7}_w{0-5}_c{...}.wav`, `o2cd_...`, 0.499 MB cada uno), `_state/01_oscillators_f6_{takes,results}.json`, `_state/analysis_dense.json`, `_state/tables_dense.md`, `manifest.json` regenerado (2104 tomas, 15.12 MB) y las tablas de §3.3/§4.2.1 de este documento. Nota de captura: REAPER dejó un proceso vivo tras el primer lote y los 8 lotes siguientes arrancaron vacíos (1.6 s, log sin `ALLDONE`); se cerró ese proceso y `s8_dense_resume.py` re-midió las 60 tomas ya hechas y renderizó las 480 restantes en lotes de 30 cerrando el proceso de REAPER de cada lote (540/540 `ok=true`, 0 NaN/Inf, ningún REAPER abierto al terminar).
- **Añadido 2026-12-30 — borde CC 7/8 (`cb_v7_*`):** 36 WAV nuevos en `01_oscillators` (`o{1,2}cb_v7_w{0-5}_c{0,64,127}.wav`, 499 244 B cada uno, 18.0 MB en total; 96 kHz, 0.65 s, C3 vel 100), `_state/01_oscillators_f6d_{takes,results}.json`, `_state/analysis_border78.json`, `_state/tables_border78.md`, `manifest.json` regenerado (3109 tomas, 23.22 MB, 3109/3109 `ok=true`) y §1/§2/§3.3/§4/§4.2.4/§10/§11.1/§12 actualizadas. Render en 2 lotes (55 s); 0 NaN/Inf, 0 REAPER abiertos al terminar.
---

## 13. VST3 v1.4.1 — puntos clave frente a VST2 v1.3.3 (2026-12-31, 282 tomas, 96 kHz) [M]

- **Objetivo:** contrastar el plugin VST3 `SYSTEM-8 (Roland)` v1.4.1 frente a las referencias VST2 v1.3.3 de §4.2.1–§4.2.3 y §3.2.1 en los puntos que definen la respuesta a CC.
- **Recetas:** idénticas al corpus VST2 (C3 vel 100, 96 kHz, 0.65 s; CC109 1.6 s): 144 tomas de bordes CC103/CC104 ∈ {23, 24, 39, 40} × 6 ondas × Color {0, 64, 127} × 2 osciladores; 132 tomas de centros OSC1 (CC103 ∈ {16, 32, 48, 64, 79, 95, 111, 127}, ondas 0/1/4/5 × Color {0, 64, 127}, más barrido de 9 colores en ondas 1/4 para PWM en índices 1/2/4); 6 tomas de CC109 (valor {0, 64, 127} × Mod Wheel {0, 127}).
- **Captura:** REAPER offline, VST3 `SYSTEM-8 (Roland)` v1.4.1, 12 lotes (24, último 18), 550 s; **282/282 `ok=true`, 0 NaN/Inf, 0 REAPER vivos al terminar**.
- **Resultado global (276 puntos comunes de oscilador: 144 bordes + 132 centros):**

| Métrica | VST3 vs VST2 |
|---|---|
| Diferencia relativa media de centroide | **0.5 %** |
| Diferencia absoluta media de centroide | **22 Hz** |
| Diferencia media de |ΔRMS| | **0.02 dB** |
| Diferencia máxima de |ΔRMS| | 1.4 dB (`o1cb_v23_w5_c127`) |
| Diferencia media de f0 | 0.0 Hz |

### 13.1 Bordes CC103/CC104 (CC 23/24 y 39/40) [M]

| Borde | Osc | n | Salto V3 (Hz) | Salto V2 (Hz) | CC bajo: media/máx Δ vs V2 (Hz) | CC alto: media/máx Δ vs V2 (Hz) | |ΔRMS| medio/máx (dB) |
|---|---|---|---|---|---|---|---|
| 23→24 | 1 | 18 | 2454 | 2454 | 27 / 108 | 3 / 31 | 0.07 / 1.40 |
| 23→24 | 2 | 18 | 2454 | 2475 | 31 / 115 | 3 / 30 | 0.04 / 0.85 |
| 39→40 | 1 | 18 | 2957 | 2957 | 2 / 9 | 20 / 81 | 0.00 / 0.00 |
| 39→40 | 2 | 18 | 2949 | 2970 | 2 / 15 | 27 / 186 | 0.00 / 0.00 |

→ **[M]** VST3 reproduce las mismas fronteras que VST2: salto nulo/pequeño dentro de cada banda y salto grande exactamente al cruzar CC 23/24 y CC 39/40 (salto medio V3 2454 y 2949–2957 Hz, igual al VST2).

### 13.2 Centros de banda OSC1 (CC 16..127) y centroide medio por Color [M]

| Índice | CC | n | Centroide V3/V2 (Hz) | Δ medio / máx (Hz) | Δ relativo medio / máx | |ΔRMS| medio / máx (dB) |
|---|---|---|---|---|---|---|
| 1 | 16 | 24 | 3918 / 3916 | 39 / 115 | 1.13 % / 3.0 % | 0.11 / 1.35 |
| 2 | 32 | 24 | 1478 / 1478 | 8 / 77 | 0.28 % / 2.3 % | 0.00 / 0.00 |
| 3 | 48 | 12 | 3981 / 3961 | 30 / 222 | 0.46 % / 3.0 % | 0.00 / 0.00 |
| 4 | 64 | 24 | 4040 / 4038 | 37 / 171 | 0.74 % / 3.0 % | 0.00 / 0.00 |
| 5 | 79 | 12 | 3952 / 3966 | 33 / 145 | 0.58 % / 2.0 % | 0.00 / 0.00 |
| 6 | 95 | 12 | 3990 / 3960 | 46 / 309 | 0.73 % / 4.2 % | 0.00 / 0.00 |
| 7 | 111 | 12 | 3960 / 3951 | 22 / 92 | 0.40 % / 1.3 % | 0.00 / 0.00 |
| 8 | 127 | 12 | 3991 / 3970 | 35 / 272 | 0.54 % / 3.7 % | 0.00 / 0.00 |

| Índice | CC | Color 0 V2/V3 (Hz) | Color 64 V2/V3 (Hz) | Color 127 V2/V3 (Hz) |
|---|---|---|---|---|
| 1 | 16 | 4020 / 4021 | 3498 / 3481 | 3676 / 3666 |
| 2 | 32 | 350 / 350 | 1271 / 1290 | 1914 / 1906 |
| 3 | 48 | 164 / 164 | 4384 / 4394 | 7336 / 7384 |
| 4 | 64 | 164 / 164 | 4397 / 4362 | 7326 / 7324 |
| 5 | 79 | 164 / 164 | 4387 / 4380 | 7348 / 7313 |
| 6 | 95 | 164 / 164 | 4364 / 4396 | 7353 / 7411 |
| 7 | 111 | 164 / 164 | 4386 / 4394 | 7304 / 7322 |
| 8 | 127 | 164 / 164 | 4394 / 4394 | 7352 / 7415 |

- **[M]** Diferencias ≥ 0.05 dB en centros: sólo `idx1/w5/c64` (+1.35 dB) y `idx1/w5/c127` (+1.15 dB); el resto ≤ 0.04 dB. Mayor Δcentroide: `i6_w1_c127` (+309 Hz, 4.2 %); `i8_w1_c127` (+272 Hz, 3.7 %); `i3_w1_c127` (+222 Hz, 3.0 %).
- **PWM (ondas 1 y 4, 110 puntos comunes):** ver §13.3.

### 13.3 PWM de las ondas 1 y 4 (110 puntos comunes) [M]

| Grupo | n | Δ media absoluta (pp) | Δ máxima absoluta (pp) | Puntos > 1 pp |
|---|---|---|---|---|
| Onda 1 (cuadrada) | 60 | 0.05 | 0.6 | 0 |
| Onda 4 (cuadrada) | 50 | 0.01 | 0.2 | 0 |
| **Total** | **110** | **0.03** | **0.6** | **0** |

- **[M]** El máximo está en `v3_o1ce_v40_w1_c127`: PWM V2 37.4 % / V3 38.0 % (+0.6 pp), con h2 +3.74 / +3.36 dB. En onda 4 el máximo es `v3_o1cd_i1_w4_c48`: 30.6 % / 30.8 % (+0.2 pp).
- **[M]** VST3 v1.4.1 reproduce el ancho de pulso de VST2 v1.3.3 en bordes (CC 23/24/39/40) y centros de banda (Color 0/64/127 y barrido de 9 colores en índices 1/2/4), sin ningún punto con diferencia > 1 pp.

### 13.4 CC109 = Mod Sens Filter [M]

| CC109 | Mod Wheel | RMS V2 / V3 (dB) | Centroide medio V2 / V3 (Hz) | Std V2 / V3 (Hz) | Swing P95−P5 V2 / V3 (Hz) | f0 V2 / V3 (Hz) |
|---|---|---|---|---|---|---|
| 0 | 0 | −16.12 / −16.13 | 2341 / 2341 | 8 / 8 | 24 / 24 | 130.8 / 130.8 |
| 0 | 127 | −16.12 / −16.13 | 2341 / 2341 | 8 / 8 | 23 / 23 | 130.8 / 130.8 |
| 64 | 0 | −16.13 / −16.13 | 2341 / 2340 | 8 / 8 | 23 / 24 | 130.8 / 130.8 |
| 64 | 127 | −16.12 / −16.13 | 2319 / 2317 | 212 / 211 | 594 / 590 | 130.8 / 130.8 |
| 127 | 0 | −16.12 / −16.12 | 2341 / 2340 | 8 / 8 | 25 / 25 | 130.8 / 130.8 |
| 127 | 127 | −16.14 / −16.13 | 2274 / 2274 | 396 / 395 | 1081 / 1078 | 130.8 / 130.8 |

→ **[M]** CC109 se comporta igual en VST3 y VST2: sin modulación con CC109=0 o Mod Wheel=0; con Mod Wheel=127 la oscilación de centroide crece con CC109 (std 211 Hz a v64, 395 Hz a v127; swing 590/1078 Hz) con f0 fija y RMS sin cambio.

### 13.5 Ficheros y reproducción [M]

- **WAV:** `_captures/SYSTEM-8/vst3_key/*.wav` — 282 WAV float32 estéreo 96 kHz (139 MB).
- **Estado y análisis:** `_captures/SYSTEM-8/_state/vst3_key_{takes,results}.json`, `analysis_vst3_key.json`, `tables_vst3_key.md`; logs `ABDShared/Docs/projects/ABDRSYS8/tools/_capture_logs/vst3_key_r00..r11.log`; `manifest.json` regenerado (3391 tomas, 3391/3391 `ok=true`).
- **Verificación de reanudación (2026-12-31):** 282/282 WAV presentes, 282/282 resultados `ok=true`, 0 NaN/Inf; `S8_INSTANCE=v3 python s8_vst3_key.py analyze` regeneró `analysis_vst3_key.json` y `tables_vst3_key.md` con los mismos valores.
- **Script:** `ABDShared/Docs/projects/ABDRSYS8/tools/s8_vst3_key.py`:
  `S8_INSTANCE=v3 python s8_vst3_key.py capture` y `S8_INSTANCE=v3 python s8_vst3_key.py analyze`.
  El piloto previo quedó cortado tras 7 tomas del primer lote (sin estado); la campaña actual se ejecutó completa en 12 lotes.
