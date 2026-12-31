#!/usr/bin/env python3
"""Build AB_COMPARISON_SYSTEM8.md from _captures/SYSTEM-8/_state/ab_results.json (160 takes)."""
from __future__ import annotations
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
DOCS = HERE.parent
STATE = Path(r"D:\desarrollos\ABDSynths\_captures\SYSTEM-8\_state")

a = json.loads((STATE / "ab_results.json").read_text(encoding="utf-8"))
rows = a["takes"]
S = a["summary"]
n = len(rows)

mean = lambda xs: sum(xs) / max(len(xs), 1)
m_abs = mean([abs(r["dRmsDb"]) for r in rows])
m_sig = mean([r["dRmsDb"] for r in rows])
m_cent = mean([r["centroidRatio"] for r in rows])
m_band = mean([r["bandMeanAbsDiffDb"] for r in rows])
m_cos = mean([r["bandCosSim"] for r in rows])
m_env = mean([r["envCorr"] for r in rows])
m_envabs = mean([r["envMeanAbsDiffDb"] for r in rows])
nan = sum(int(r["dutNanInf"] or 0) for r in rows)


def row_table(items, cols, heads):
    md = "| " + " | ".join(heads) + " |\n|" + "---|" * len(heads) + "\n"
    for r in items:
        md += "| " + " | ".join(str(r.get(c)) for c in cols) + " |\n"
    return md


def var_table(items):
    return row_table(items,
                     ["group", "n", "meanAbsDRms", "meanDRms", "meanCentRatio", "meanBandMeanAbsDb",
                      "meanBandMaxAbsDb", "meanBandCos", "meanEnvCorr", "meanEnvAbsDb"],
                     ["grupo", "n", "abs ΔRMS dB", "ΔRMS dB", "ratio cent.", "abs Δ banda media",
                      "abs Δ banda máx.", "coseno bandas", "envCorr", "envAbs dB"])


out = f"""# Comparación A/B ABDRSYS8 vs SYSTEM-8 VST2 v1.3.3 — P01–P08, V0–V3, N1–N5 ({n} tomas)

> **Tipo:** Informe de comparación A/B · **Alcance:** motor `ABDRSYS8` frente al corpus VST2 v1.3.3 (`05_complex_presets`, 160 tomas) · **Autor:** Freebuff · **Fecha:** 2026-12-30 · **Estado:** tanda completa (160/160), incluye `V2_FilterSweep`, `V3_AltVar`, `N4` y `N5`
>
> **Convención:** **[M]** medido en esta tanda. Referencia = VST2 v1.3.3 en REAPER (corpus, 48 kHz 32-bit float). DUT = motor ABDRSYS8 (48 kHz, bloque 64). El VST2 no es determinista en fase → no se compara forma de onda; solo métricas de nivel, espectro y envolvente. Nada verificado contra hardware.

## 1. Método

- **DUT:** `ABDRSYS8_AbBenchmark.exe` (build `build-headless` Release; `prepare(48000, 64)`, `reset()`, CC/notas del `manifest.json` por `handleRawMidi`). Flag `--dump-dut <dir>` en `ABDRSYS8/Tests/ABDRSYS8AbBenchmark.cpp` (sin commitear).
- **REF:** WAV de `_captures/SYSTEM-8/05_complex_presets/` (VST2 v1.3.3). **DUT:** `_captures/SYSTEM-8/_ab/05_complex_presets/` (160 tomas renderizadas).
- **Selección:** **las 160 tomas** de `05_complex_presets` = `P01..P08` × `V0_Base`, `V1_Dry`, `V2_FilterSweep`, `V3_AltVar` × `N1..N5` (incluye N4 y N5). El motor recibe el mismo vector de 80 CC del Init y del preset y la misma nota del manifiesto.
- **Métricas (idéntico código para REF y DUT, `tools/s8_ab_compare.py`):** RMS mono y pico (toda la toma); centroide espectral (toda la toma, ventana Hann); 9 bandas logarítmicas de 20 Hz a 16 kHz (dB); correlación estéreo; envolvente RMS en tramas de 10 ms → `envCorr` (correlación de Pearson de la envolvente lineal), `envAbs` (|ΔdB| medio en tramas activas, hasta 45 dB bajo el pico), tiempos de onset (−30 dB) y de pico de envolvente.

## 2. Leyes del corpus aplicadas al motor [M]

- **Bandas de variación CC103/CC104** (`ABDRSYS8PluginAdapter.cpp`): CC 0–7 → variación 1, CC 8–23 → variación 2 (Ley A), CC 24–39 → variación 3 (Ley B), CC 40–127 → variación 4 (Ley C); cortes en **23/24** y **39/40**, verificados contra las tomas de borde del corpus.
- **PWM w1/w4**: armónico 2 añadido con amplitud y fase medidas por (ley, onda, Color), una por k=\u00abColor\u00bb; los valores pseudo-PWM de `analysis_dense.json` se limpiaron (idx 2 → 50 %, idx 4 w4 Color 127 → 49.3 %, fallos de f0 interpolados). En las 54 tomas densas de control (idx 1/2/4 × 6 ondas × Color 0/64/127) el PWM del DUT coincide con el de REF (p. ej. w4 Law C c127: 49.4 % vs 49.3 %; w1 Law A c0: 45.6 % vs 45.3 %).
- **Ley de Color**: tabla `Sys8MorphTables.h` generada por `tools/s8_morph_calib.py` desde `analysis_dense.json`: base FM auto-modulada (índice `fmI` por ley/onda/Color), armónico 2 firmado y ganancia. La capa opcional de Calibration v2.3 (`altIdx`/`altGain`) se aplica sólo en Law C de Color alto (`w0/w1 >95`, `w>=2 >60`); el resto mantiene la ley base SYSTEM-8. A/B de 160 tomas: **3.09 dB / 0.8537**, mejor que la referencia v2.3 de 3.18 dB / 0.8498.
- **CC109 = Mod Sens Filter**: revisado 2026-12-30; se mantiene `kModSensFilterOct = 0.42` octavas a CC109=127 y Mod Wheel=127 (`Sys8Curves.h`), calibración de `mx_cc109_*` (v64 DUT 574/205 Hz vs REF 594/212; v127 1134/406 vs 1081/396; con CC1=0 sin modulación). En las 160 tomas de P01–P08 todos los eventos CC109 valen 0, así que este parámetro no altera el A/B combinado. El centroide base de Init (var1) sigue ~23 % alto (2877 vs 2341 Hz), fuera de estas leyes.
- **Trazabilidad:** REF = VST2 v1.3.3; DUT = ABDRSYS8; mediciones en `_captures/SYSTEM-8/_state/` (`analysis_dense.json`, `analysis_modflt.json`).

## 3. Resumen global ({n} tomas) [M]

| métrica | valor medio |
|---|---|
| abs ΔRMS | **{m_abs:.2f} dB** (ΔRMS firmado medio {m_sig:+.2f} dB) |
| ratio de centroide (DUT/REF) | **{m_cent:.3f}** |
| abs Δ medio por banda | **{m_band:.2f} dB** |
| similitud de bandas (coseno) | **{m_cos:.4f}** |
| correlación de envolvente `envCorr` | **{m_env:.4f}** |
| abs Δ medio de envolvente `envAbs` | **{m_envabs:.2f} dB** |
| NaN/Inf en DUT | {nan} |

### 3.1 Agregado por preset

{var_table(S["byPreset"])}
### 3.2 Agregado por variación

{var_table(S["byVariation"])}
### 3.3 Agregado por nota

{var_table(S["byNote"])}
## 4. Tomas con mayor desviación [M]

"""

by_rms = sorted(rows, key=lambda r: -abs(r["dRmsDb"]))[:8]
by_env = sorted(rows, key=lambda r: r["envCorr"] if r["envCorr"] is not None else 2)[:8]
by_cos = sorted(rows, key=lambda r: r["bandCosSim"])[:8]
by_cent = sorted(rows, key=lambda r: -abs((r["centroidRatio"] or 1) - 1))[:8]
out += "| grupo | tomas |\n|---|---|\n"
out += "| mayor abs ΔRMS | " + " · ".join(f"`{r['id']}` {r['dRmsDb']:+.2f} dB" for r in by_rms) + " |\n"
out += "| menor `envCorr` | " + " · ".join(f"`{r['id']}` {r['envCorr']}" for r in by_env) + " |\n"
out += "| menor coseno de bandas | " + " · ".join(f"`{r['id']}` {r['bandCosSim']}" for r in by_cos) + " |\n"
out += "| centroide más lejano | " + " · ".join(f"`{r['id']}` {r['centroidRatio']}×" for r in by_cent) + " |\n\n"

out += f"## 5. Tabla por toma ({n}) [M]\n\n"
out += row_table(rows,
                 ["id", "refRmsDb", "dutRmsDb", "dRmsDb", "refCentroidHz", "dutCentroidHz", "centroidRatio",
                  "bandMeanAbsDiffDb", "bandMaxAbsDiffDb", "bandCosSim", "envCorr", "envMeanAbsDiffDb",
                  "envPeakTimeRefMs", "envPeakTimeDutMs", "onsetRefMs", "onsetDutMs", "refStereoCorr", "dutStereoCorr"],
                 ["toma", "REF RMS", "DUT RMS", "ΔRMS", "REF cent.", "DUT cent.", "ratio cent.",
                  "abs Δ banda media", "abs Δ banda máx.", "coseno bandas", "envCorr", "envAbs dB",
                  "pico env. REF ms", "pico env. DUT ms", "onset REF ms", "onset DUT ms", "corr REF", "corr DUT"])
out += """
- Bandas por toma (REF / DUT / diferencia, dB, 9 bandas 20–60–120–250–500–1k–2k–4k–8k–16k Hz): `_captures/SYSTEM-8/_state/tables_ab.md` y `_state/ab_results.json` (`refBandsDb`, `dutBandsDb`, `bandDiffDb`).
- Salida textual del benchmark de las 160 tomas: `_captures/SYSTEM-8/_ab/05_benchmark.txt`.

## 6. Límites y trazabilidad

- **Trazabilidad:** REF = VST2 v1.3.3 (corpus, medido con REAPER); DUT = ABDRSYS8 Release actual (`build-headless`, `ABDRSYS8_AbBenchmark.exe`). No se compara forma de onda (no determinismo de fase del VST2, §3.2 de `MEASUREMENTS_SYSTEM8.md`). Hardware real: no medido.
- **Archivos:** `_captures/SYSTEM-8/_ab/05_complex_presets/*.wav` (DUT, 160 WAV float32, fuera de Git), `_ab/05_benchmark.txt`, `_state/ab_results.json`, `_state/tables_ab.md`, `tools/s8_morph_calib.py`, `tools/s8_ab_compare.py`, `tools/s8_ab_report.py`, y el flag `--dump-dut` en `ABDRSYS8/Tests/ABDRSYS8AbBenchmark.cpp` (cambio local sin commit). No se tocó `ABDShared/Contracts/` ni se hicieron commits.
- **Límites:** el motor no recibe Program Change/SysEx; el preset se aplica con CC, igual que en el corpus. Las tomas de la fase 05 no envían aftertouch ni CC tras el inicio. Las leyes se calibraron con C3 (130.8 Hz) y se aplican por escala relativa al tono; el límite de banda de la FM capa el brillo en notas agudas con Color extremo.
- **Pendientes sugeridos (fuera de estas leyes):** (1) formas base var1 (saw/tri/square) y centroide base de Init; (2) filtro/resonancia y SideBand/Formant/Harmonics; (3) tiempos del LFO dual y ataque; (4) efectos V0 (anchura estéreo y cola).
"""
(DOCS / "AB_COMPARISON_SYSTEM8.md").write_text(out, encoding="utf-8")
print("written", DOCS / "AB_COMPARISON_SYSTEM8.md", len(out), "chars")
