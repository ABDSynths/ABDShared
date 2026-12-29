#!/usr/bin/env python3
"""Build AB_COMPARISON_SYSTEM8.md from _captures/SYSTEM-8/_state/ab_results.json."""
from __future__ import annotations
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
DOCS = HERE.parent
STATE = Path(r"D:\desarrollos\ABDSynths\_captures\SYSTEM-8\_state")

a = json.loads((STATE / "ab_results.json").read_text(encoding="utf-8"))
rows = a["takes"]
S = a["summary"]

HEAD = """# Comparación A/B ABDRSYS8 vs SYSTEM-8 VST2 v1.3.3 — P01–P08, V0_Base/V1_Dry, N1–N3

> **Tipo:** Informe de comparación A/B · **Alcance:** motor `ABDRSYS8` frente al corpus VST2 v1.3.3 (`05_complex_presets`) · **Autor:** Freebuff · **Fecha:** 2026-12-29 · **Estado:** primera tanda de 48 tomas; pendientes en §6
>
> **Convención:** **[M]** medido en esta tanda. Referencia = VST2 v1.3.3 en REAPER (corpus, 48 kHz 32-bit float). DUT = motor ABDRSYS8 (48 kHz, bloque 64). El VST2 no es determinista en fase → no se compara forma de onda; solo métricas de nivel, espectro y envolvente. Nada verificado contra hardware.

## 1. Método

- **DUT:** `ABDRSYS8_AbBenchmark.exe` (build `build-headless` Release; `prepare(48000, 64)`, `reset()`, CC/notas del `manifest.json` por `handleRawMidi`). Se añadió el flag `--dump-dut <dir>` en `ABDRSYS8/Tests/ABDRSYS8AbBenchmark.cpp` (sin commitear) para guardar la salida float32 del motor.
- **REF:** WAV de `_captures/SYSTEM-8/05_complex_presets/` (VST2 v1.3.3). **DUT:** `_captures/SYSTEM-8/_ab/05_complex_presets/` (160 tomas renderizadas; aquí se usan 48).
- **Selección:** `P01..P08` × `N1_Low` (C2, vel 100), `N2_Mid` (C3), `N3_High` (C5), gate 1.5 s, 3.0 s × `V0_Base` (con FX) y `V1_Dry` (`CC12=CC94=CC91=0`) = **48 tomas**. El motor recibe el mismo vector de 80 CC del Init y del preset y la misma nota del manifiesto.
- **Métricas (idéntico código para REF y DUT, `tools/s8_ab_compare.py`):** RMS mono y pico (toda la toma); centroide espectral (toda la toma, ventana Hann); 9 bandas logarítmicas de 20 Hz a 16 kHz (dB); correlación estéreo; envolvente RMS en tramas de 10 ms → `envCorr` (correlación de Pearson de la envolvente lineal), `envAbs` (|ΔdB| medio en tramas activas, hasta 45 dB bajo el pico), tiempos de onset (−30 dB) y de pico de envolvente.

## 2. Resumen global (48 tomas) [M]

| métrica | valor medio |
|---|---|
| abs ΔRMS | **3.56 dB** (ΔRMS firmado medio −2.14 dB: el DUT suena más bajo en la mayoría) |
| ratio de centroide (DUT/REF) | **0.84** |
| abs Δ medio por banda | **12.54 dB** |
| similitud de bandas (coseno) | **0.8227** |
| correlación de envolvente `envCorr` | **0.8699** |
| abs Δ medio de envolvente `envAbs` | **5.46 dB** |
| NaN/Inf en DUT | 0 |

- **[M] `V1_Dry` concuerda mejor que `V0_Base`** en todas las métricas: `envCorr` 0.899 vs 0.841, coseno de bandas 0.862 vs 0.784, `envAbs` 4.62 vs 6.29 dB. La mayor parte de la brecha está en la ruta de efectos (anchura estéreo y cola) y no solo en la síntesis.
- **[M] Estéreo en `V1_Dry`:** REF y DUT dan correlación 1.00 (mono). En `V0_Base` la REF es mucho más ancha (corr 0.04–0.60) que el DUT (0.57–0.98) en P01, P03, P05 y P07; en P04 y P08 coinciden (0.93–0.98).
- **[M] Nivel en float:** REF y DUT superan 0 dBFS en float en P07 sin recorte (pico máx. REF +5.94 dB en P07_N3_High_V0_Base; DUT +4.42 dB en la misma toma). Los WAV son 32-bit float.
- **[M] Tamaño del error por nota:** `N1_Low` |ΔRMS| 3.45 dB / bandas 11.58 dB; `N2_Mid` 3.56 / 12.16; `N3_High` 3.68 / 13.90. El error crece algo con la altura de la nota (más bandas altas involucradas).

### 2.1 Agregado por preset

| preset | n | abs ΔRMS dB | ΔRMS dB | ratio centroide | abs Δ banda media | abs Δ banda máx. | coseno bandas | envCorr | envAbs dB |
|---|---|---|---|---|---|---|---|---|---|
"""


def row_table(items, cols, heads):
    md = "| " + " | ".join(heads) + " |\n|" + "---|" * len(heads) + "\n"
    for r in items:
        md += "| " + " | ".join(str(r.get(c)) for c in cols) + " |\n"
    return md


out = HEAD
out += row_table(S["byPreset"],
                 ["group", "n", "meanAbsDRms", "meanDRms", "meanCentRatio", "meanBandMeanAbsDb",
                  "meanBandMaxAbsDb", "meanBandCos", "meanEnvCorr", "meanEnvAbsDb"],
                 ["preset", "n", "abs ΔRMS dB", "ΔRMS dB", "ratio cent.", "abs Δ banda media", "abs Δ banda máx.", "coseno bandas", "envCorr", "envAbs dB"])
out += "\n### 2.2 Agregado por variación\n\n"
out += row_table(S["byVariation"],
                 ["group", "n", "meanAbsDRms", "meanDRms", "meanCentRatio", "meanBandMeanAbsDb",
                  "meanBandMaxAbsDb", "meanBandCos", "meanEnvCorr", "meanEnvAbsDb"],
                 ["variación", "n", "abs ΔRMS dB", "ΔRMS dB", "ratio cent.", "abs Δ banda media", "abs Δ banda máx.", "coseno bandas", "envCorr", "envAbs dB"])
out += "\n### 2.3 Agregado por nota\n\n"
out += row_table(S["byNote"],
                 ["group", "n", "meanAbsDRms", "meanDRms", "meanCentRatio", "meanBandMeanAbsDb",
                  "meanBandMaxAbsDb", "meanBandCos", "meanEnvCorr", "meanEnvAbsDb"],
                 ["nota", "n", "abs ΔRMS dB", "ΔRMS dB", "ratio cent.", "abs Δ banda media", "abs Δ banda máx.", "coseno bandas", "envCorr", "envAbs dB"])
out += "\n## 3. Diferencias por preset [M]\n\n"
out += """- **P01 Analog Brass Poly:** ΔRMS −2.9 dB (DUT más bajo); centroide 0.82× (DUT más oscuro); coseno de bandas 0.964 (dry 0.992); envCorr 0.888. Bandas de 2–8 kHz entre 11 y 16 dB por debajo en `N2_Mid V1_Dry`, y 20–26 dB por debajo en `N3_High V1_Dry` (bandas máx. 26–31 dB). En `V0_Base` el coro+reverb del DUT quedan casi mono (corr 0.57–0.72 vs 0.04–0.11 de la REF). El pico de envolvente en `N3_High V1_Dry` llega a 70 ms en la REF y a 1050 ms en el DUT.
- **P02 Acid Reso Bass:** la mayor brecha espectral. Centroide 0.51× (REF 313–824 Hz vs DUT 92–230 Hz en V0; en dry REF 134–384 vs DUT 92–228 Hz), coseno de bandas 0.631 (V0 0.469), |ΔRMS| 5.67 dB (hasta −7.71 dB en `N3_High V0_Base`). En `N2_Mid V1_Dry` las bandas de 500 Hz a 16 kHz están 11–46 dB por debajo. El Overdrive sí actúa: sube +12.7 dB en el DUT frente a +11.5 dB en la REF, pero el resultado queda mucho más oscuro y flojo. Revisar resonancia/cutoff del LPF y el nivel de la sub/sierra.
- **P03 Sync XMod Lead:** la mejor concordancia espectral (centroide 0.97×, coseno 0.93, envCorr 0.91, bandas 7.6 dB); ΔRMS −3.27 dB (mejor en dry: −0.3 a −3.5 dB). En `V0_Base` el Delay PAN del DUT es casi mono (corr 0.86–0.87 vs 0.33–0.36 de la REF).
- **P04 RingMod FM Bell:** centroide 0.57× (REF 4.2–6.8 kHz vs DUT 2.4–3.9 kHz); en `N2_Mid V1_Dry` las bandas de 1–16 kHz caen 25–33 dB; coseno de bandas 0.56; |ΔRMS| 5.4 dB (dry −3.1 a −7.9 dB); la envolvente coincide (envCorr 0.980). Falta contenido de alta frecuencia del Ring/FM (índice o nivel de modulación).
- **P05 Supersaw Pad Stereo:** nivel y espectro muy próximos (|ΔRMS| 1.29 dB, coseno 0.993, dry 0.998, centroide 1.22×), pero la **envolvente falla** (envCorr 0.62; V0 0.51–0.62, V1 0.60–0.73): pico de envolvente en REF 960–1920 ms vs DUT 230–1040 ms en V0; onset del DUT 8–9 ms vs 21–46 ms de la REF. LFO dual (filtro/amp) y ataque lento no coinciden en tiempo/fase. Banda de 2–4 kHz +10 dB en `N1_Low V1_Dry`.
- **P06 SideBand Formant Tex:** el DUT suena **+5.1 dB más alto** (hasta +8.52 dB en `N3_High V0_Base`) y mucho más oscuro: centroide 0.29× (REF 9.0–9.4 kHz vs DUT 2.4–2.9 kHz), coseno de bandas 0.71; bandas de 250–1000 Hz +11/+13 dB y 8–16 kHz −11/−18 dB en `N2_Mid V1_Dry`. La variación de filtro SideBand/Formant/Harmonics no reproduce el pico brillante de la REF.
- **P07 Vintage Plugout Strings:** el DUT es **1.7× más brillante** (REF 881–1263 Hz vs DUT 1489–2171 Hz), con bandas de 1–8 kHz +4 a +10 dB; ΔRMS −3.55 dB (hasta −7.83 dB en `N3_High V1_Dry`); envCorr 0.864; en V0 corr estéreo 0.79 vs 0.51 de la REF. Revisar HPF/cutoff o el PWM del JUNO/JUPITER.
- **P08 Percussive Pluck Crush:** nivel y envolvente muy buenos (|ΔRMS| 1.25 dB, envCorr 0.959, dry 0.984) pero en dry el centroide es 0.64× (REF 911–1932 Hz vs DUT 344–679 Hz) y las bandas de 1–16 kHz caen 17–40 dB (coseno 0.943 → 0.918–0.998); con el Crusher (`V0_Base`) el centroide coincide (0.81–1.04×) pero el coseno de bandas baja a 0.55 en `N3_High V0_Base`.

## 4. Tomas con mayor desviación [M]

| grupo | tomas |
|---|---|
| mayor abs ΔRMS | `P06_N3_High_V0_Base` +8.52 dB · `P04_N1_Low_V1_Dry` −7.90 · `P07_N3_High_V1_Dry` −7.83 · `P02_N3_High_V0_Base` −7.71 · `P04_N1_Low_V0_Base` −7.15 · `P02_N2_Mid_V1_Dry` −7.02 |
| menor `envCorr` | `P05_N2_Mid_V0_Base` 0.508 · `P05_N1_Low_V0_Base` 0.561 · `P05_N1_Low_V1_Dry` 0.604 · `P05_N3_High_V0_Base` 0.615 · `P02_N3_High_V0_Base` 0.731 |
| menor coseno de bandas | `P02_N3_High_V0_Base` 0.286 · `P02_N1_Low_V0_Base` 0.434 · `P04_N2_Mid_V0_Base` 0.508 · `P04_N1_Low_V1_Dry` 0.549 · `P08_N3_High_V0_Base` 0.550 |
| centroide más lejano | `P07_N3_High_V1_Dry` 1.98× · `P07_N2_Mid_V0_Base` 1.84× · `P06_N3_High_V0_Base` 0.27× · `P02_N3_High_V0_Base` 0.28× · `P02_N1_Low_V0_Base` 0.29× · `P06_N1_Low_V0_Base` 0.29× |
| mejor centroide | `P05_N3_High_V0_Base` 1.004× · `P01_N1_Low_V0_Base` 1.006× · `P05_N3_High_V1_Dry` 1.008× · `P03_N3_High_V0_Base` 0.990× |

## 5. Tabla por toma (48) [M]

"""

out += row_table(rows,
                 ["id", "refRmsDb", "dutRmsDb", "dRmsDb", "refCentroidHz", "dutCentroidHz", "centroidRatio",
                  "bandMeanAbsDiffDb", "bandMaxAbsDiffDb", "bandCosSim", "envCorr", "envMeanAbsDiffDb",
                  "envPeakTimeRefMs", "envPeakTimeDutMs", "onsetRefMs", "onsetDutMs", "refStereoCorr", "dutStereoCorr"],
                 ["toma", "REF RMS", "DUT RMS", "ΔRMS", "REF cent.", "DUT cent.", "ratio cent.",
                  "abs Δ banda media", "abs Δ banda máx.", "coseno bandas", "envCorr", "envAbs dB",
                  "pico env. REF ms", "pico env. DUT ms", "onset REF ms", "onset DUT ms", "corr REF", "corr DUT"])
out += """
- Bandas por toma (REF / DUT / diferencia, dB, en 9 bandas 20–60–120–250–500–1k–2k–4k–8k–16k Hz): `_captures/SYSTEM-8/_state/tables_ab.md` y `_state/ab_results.json` (`refBandsDb`, `dutBandsDb`, `bandDiffDb`).
- Salida textual del benchmark (`RMS`, `dRMS`, `EnvCorr`, `corr` de las 160 tomas de la fase 05): `_captures/SYSTEM-8/_ab/05_benchmark.txt` (media de las 160: |ΔRMS| 3.36 dB, EnvCorr 0.808; V2_FilterSweep y V3_AltVar quedan fuera de esta primera tanda).

## 6. Límites, trazabilidad y pendientes

- **Trazabilidad:** REF = VST2 v1.3.3 (corpus, medido con REAPER); DUT = ABDRSYS8 Release actual (`build-headless`, `ABDRSYS8_AbBenchmark.exe` recompilado con `--dump-dut`); la comparación de forma de onda no es posible (no determinismo de fase del VST2, §3.2 de `MEASUREMENTS_SYSTEM8.md`). Hardware real: no medido.
- **Archivos:** `_captures/SYSTEM-8/_ab/05_complex_presets/*.wav` (DUT, 160 WAV float32, fuera de Git), `_ab/05_benchmark.txt`, `_state/ab_results.json`, `_state/tables_ab.md`, `tools/s8_ab_compare.py`, `tools/s8_ab_report.py`, y el flag `--dump-dut` en `ABDRSYS8/Tests/ABDRSYS8AbBenchmark.cpp` (cambio local sin commit). No se tocó `ABDShared/Contracts/` ni se hicieron commits.
- **Límites de esta tanda:** solo V0_Base y V1_Dry en N1–N3 (48 de 160 tomas). `V2_FilterSweep` y `V3_AltVar` y las notas N4/N5 no están en este informe. El motor no recibe Program Change/SysEx; el preset se aplica con CC, igual que en el corpus. El benchmark no envía aftertouch ni CC tras el inicio en estas 48 tomas (solo hay notas y CC de pre-roll), así que N1–N3 son comparables 1:1.
- **Pendientes sugeridos (orden por impacto):** (1) P02/P04/P08 V1 → leyes de filtro (cutoff/resonancia), nivel y contenido armónico del oscilador; (2) P06 → filtro SideBand/Formant/Harmonics; (3) P05 → tiempos del LFO dual y ataque; (4) P07 → exceso de brillo (HPF/cutoff/PWM); (5) efectos en V0 → anchura estéreo y cola de Chorus/Delay/Reverb; (6) extender a V2/V3 y N4/N5 cuando (1)–(5) mejoren.
"""
(DOCS / "AB_COMPARISON_SYSTEM8.md").write_text(out, encoding="utf-8")
print("written", DOCS / "AB_COMPARISON_SYSTEM8.md", len(out), "chars")
