#!/usr/bin/env python3
"""A/B comparison ABDRSYS8 (DUT) vs SYSTEM-8 VST2 v1.3.3 corpus (REF) for P01..P08.

Input:
  - reference WAVs: _captures/SYSTEM-8/05_complex_presets/{take}.wav (48 kHz, 32-bit float)
  - DUT WAVs:      _captures/SYSTEM-8/_ab/05_complex_presets/{take}.wav
                   (rendered by ABDRSYS8_AbBenchmark --phase 05_complex_presets --dump-dut <dir>)
Selection: P01..P08 x (V0_Base, V1_Dry) x (N1_Low, N2_Mid, N3_High) = 48 takes.
Metrics: RMS (mono), peak, spectral centroid (whole take), 9 log bands (dB), stereo
correlation, RMS envelope (10 ms frames): correlation, mean |dB diff|, onset lag.
Outputs: _state/ab_results.json, _state/tables_ab.md.
"""
from __future__ import annotations
import json
import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402

CAP = L.CAP
STATE = CAP / "_state"
DUT_DIR = CAP / "_ab" / "05_complex_presets"
REF_DIR = CAP / "05_complex_presets"
BAND_EDGES = [20, 60, 120, 250, 500, 1000, 2000, 4000, 8000, 16000]


def load_mono(path):
    w = L.read_wav(path)
    a = np.frombuffer(w["data"].tobytes(), dtype=np.float32).astype(np.float64).reshape(-1, w["ch"])
    mono = 0.5 * (a[:, 0] + a[:, 1]) if a.shape[1] > 1 else a[:, 0]
    return w, mono, a


def envelope_db(mono, sr, frame_ms=10.0):
    n = int(round(sr * frame_ms / 1000.0))
    m = (len(mono) // n) * n
    if m == 0:
        return np.zeros(0)
    e = np.sqrt(np.mean(mono[:m].reshape(-1, n) ** 2, axis=1) + 1e-20)
    return 20.0 * np.log10(e + 1e-12)


def corr(a, b):
    a = np.asarray(a, float); b = np.asarray(b, float)
    n = min(len(a), len(b))
    if n < 2:
        return None
    a = a[:n]; b = b[:n]
    a = a - a.mean(); b = b - b.mean()
    d = math.sqrt(float(np.sum(a * a)) * float(np.sum(b * b)))
    return float(np.sum(a * b) / d) if d > 1e-15 else None


def onset_ms(mono, sr, rel_db=-30.0):
    n = int(sr * 0.001)
    e = np.sqrt(np.mean(mono[: (len(mono) // n) * n].reshape(-1, n) ** 2, axis=1) + 1e-20)
    db = 20.0 * np.log10(e + 1e-12)
    pk = float(db.max())
    idx = np.where(db >= pk + rel_db)[0]
    return float(idx[0]) if len(idx) else None


def compare_take(tid):
    refp = REF_DIR / (tid + ".wav")
    dutp = DUT_DIR / (tid + ".wav")
    if not refp.exists() or not dutp.exists():
        return None
    wr, mr, ar = load_mono(refp)
    wd, md, ad = load_mono(dutp)
    sr = wr["sr"]
    mr_metrics = L.metrics(wr)
    md_metrics = L.metrics(wd)
    env_r = envelope_db(mr, sr)
    env_d = envelope_db(md, sr)
    n = min(len(env_r), len(env_d))
    env_r = env_r[:n]; env_d = env_d[:n]
    li_r = 10.0 ** (env_r / 20.0); li_d = 10.0 ** (env_d / 20.0)
    thr = max(float(env_r.max()), float(env_d.max())) - 45.0
    act = (env_r > thr) | (env_d > thr)
    env_abs = np.abs(env_d - env_r)[act] if act.any() else np.array([0.0])
    br = np.array(mr_metrics["bandsDb"]); bd = np.array(md_metrics["bandsDb"])
    band_diff = bd - br
    # cosine similarity of linear band amplitudes
    lr = 10.0 ** (br / 20.0); ld = 10.0 ** (bd / 20.0)
    band_cos = float(np.sum(lr * ld) / (math.sqrt(float(np.sum(lr * lr)) * float(np.sum(ld * ld))) + 1e-20))
    cr = mr_metrics["spectralCentroidHz"]; cd = md_metrics["spectralCentroidHz"]
    parts = tid.split("_")
    preset = parts[0]; note = "_".join(parts[1:-2]); var = "_".join(parts[-2:])
    return {
        "id": tid, "preset": preset, "note": note, "variation": var,
        "refRmsDb": round(mr_metrics["rmsMono"], 2), "dutRmsDb": round(md_metrics["rmsMono"], 2),
        "dRmsDb": round(md_metrics["rmsMono"] - mr_metrics["rmsMono"], 2),
        "refPeakDb": round(mr_metrics["peakDb"], 2), "dutPeakDb": round(md_metrics["peakDb"], 2),
        "refCentroidHz": round(cr, 0), "dutCentroidHz": round(cd, 0),
        "centroidRatio": round(cd / cr, 3) if cr > 0 else None,
        "refStereoCorr": round(mr_metrics["stereoCorr"], 3), "dutStereoCorr": round(md_metrics["stereoCorr"], 3),
        "refBandsDb": [round(float(x), 2) for x in br], "dutBandsDb": [round(float(x), 2) for x in bd],
        "bandDiffDb": [round(float(x), 2) for x in band_diff],
        "bandMeanAbsDiffDb": round(float(np.mean(np.abs(band_diff))), 2),
        "bandMaxAbsDiffDb": round(float(np.max(np.abs(band_diff))), 2),
        "bandCosSim": round(band_cos, 4),
        "envCorr": round(corr(li_r, li_d), 4) if corr(li_r, li_d) is not None else None,
        "envCorrDb": round(corr(env_r, env_d), 4) if corr(env_r, env_d) is not None else None,
        "envMeanAbsDiffDb": round(float(np.mean(env_abs)), 2),
        "envelopeRefPeakDb": round(float(env_r.max()), 2), "envelopeDutPeakDb": round(float(env_d.max()), 2),
        "envPeakTimeRefMs": round(float(np.argmax(env_r)) * 10.0, 0), "envPeakTimeDutMs": round(float(np.argmax(env_d)) * 10.0, 0),
        "onsetRefMs": onset_ms(mr, sr), "onsetDutMs": onset_ms(md, sr),
        "refNanInf": mr_metrics["nanInfCount"], "dutNanInf": md_metrics["nanInfCount"],
        "refFrames": wr["n"], "dutFrames": wd["n"], "sr": sr,
    }


def main():
    m = json.load(open(CAP / "manifest.json", encoding="utf-8"))
    ids = []
    for t in m["takes"]:
        if t["phase"] != "05_complex_presets":
            continue
        tid = t["id"]
        p = tid.split("_")
        if p[0] not in {f"P{i:02d}" for i in range(1, 9)}:
            continue
        if not tid.endswith(("_V0_Base", "_V1_Dry")):
            continue
        if "_N1_Low_" not in tid and "_N2_Mid_" not in tid and "_N3_High_" not in tid:
            continue
        ids.append(tid)
    ids = sorted(set(ids))
    rows = [r for r in (compare_take(t) for t in ids) if r]
    print("compared", len(rows), "of", len(ids), "takes")
    STATE.mkdir(parents=True, exist_ok=True)
    out = {"selection": "P01-P08 x {V0_Base,V1_Dry} x {N1_Low,N2_Mid,N3_High}",
           "reference": "SYSTEM-8 VST2 v1.3.3 corpus 05_complex_presets (48 kHz 32-bit float)",
           "dut": "ABDRSYS8 engine (ABDRSYS8_AbBenchmark, sampleRate 48000, block 64, Init + manifest midiEvents)",
           "bandsEdgesHz": BAND_EDGES, "takes": rows}
    (STATE / "ab_results.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
    # markdown tables
    def tbl(title, rows_, cols, headers):
        md = f"### {title}\n\n| " + " | ".join(headers) + " |\n|" + "---|" * len(headers) + "\n"
        for r in rows_:
            md += "| " + " | ".join(str(r.get(c)) for c in cols) + " |\n"
        return md + "\n"
    md = "# ABDRSYS8 vs SYSTEM-8 VST2 — P01..P08, V0_Base/V1_Dry, N1..N3\n\n"
    md += tbl("Per take (48)", rows,
              ["id", "refRmsDb", "dutRmsDb", "dRmsDb", "refCentroidHz", "dutCentroidHz", "centroidRatio",
               "bandMeanAbsDiffDb", "bandMaxAbsDiffDb", "bandCosSim", "envCorr", "envMeanAbsDiffDb",
               "refStereoCorr", "dutStereoCorr"],
              ["take", "refRMS dB", "dutRMS dB", "dRMS", "refCentHz", "dutCentHz", "centRatio",
               "bandMean|d|dB", "bandMax|d|dB", "bandCos", "envCorr", "envMean|d|dB", "refCorr", "dutCorr"])
    # group summaries
    def agg(keyf, label):
        g = {}
        for r in rows:
            g.setdefault(r[keyf], []).append(r)
        outr = []
        for k in sorted(g):
            lst = g[k]
            outr.append({"group": k, "n": len(lst),
                         "meanAbsDRms": round(float(np.mean([abs(x["dRmsDb"]) for x in lst])), 2),
                         "meanDRms": round(float(np.mean([x["dRmsDb"] for x in lst])), 2),
                         "meanCentRatio": round(float(np.mean([x["centroidRatio"] for x in lst])), 3),
                         "meanBandMeanAbsDb": round(float(np.mean([x["bandMeanAbsDiffDb"] for x in lst])), 2),
                         "meanBandMaxAbsDb": round(float(np.mean([x["bandMaxAbsDiffDb"] for x in lst])), 2),
                         "meanBandCos": round(float(np.mean([x["bandCosSim"] for x in lst])), 4),
                         "meanEnvCorr": round(float(np.mean([x["envCorr"] for x in lst])), 4),
                         "meanEnvAbsDb": round(float(np.mean([x["envMeanAbsDiffDb"] for x in lst])), 2)})
        return outr
    by_preset = agg("preset", "preset"); by_var = agg("variation", "variation"); by_note = agg("note", "note")
    md += tbl("By preset", by_preset, list(by_preset[0].keys()), list(by_preset[0].keys()))
    md += tbl("By variation", by_var, list(by_var[0].keys()), list(by_var[0].keys()))
    md += tbl("By note", by_note, list(by_note[0].keys()), list(by_note[0].keys()))
    # band detail
    md += "### Band dB (ref / dut / diff) per take\n\n"
    md += "| take | " + " | ".join(f"{BAND_EDGES[i]}-{BAND_EDGES[i+1]}" for i in range(len(BAND_EDGES) - 1)) + " |\n|" + "---|" * (len(BAND_EDGES)) + "\n"
    for r in rows:
        cells = []
        for a, b in zip(r["refBandsDb"], r["dutBandsDb"]):
            cells.append(f"{a:.1f}/{b:.1f}/{b - a:+.1f}")
        md += f"| {r['id']} | " + " | ".join(cells) + " |\n"
    (STATE / "tables_ab.md").write_text(md, encoding="utf-8")
    out["summary"] = {"byPreset": by_preset, "byVariation": by_var, "byNote": by_note}
    (STATE / "ab_results.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
    print("overall: mean |dRMS|", round(float(np.mean([abs(r["dRmsDb"]) for r in rows])), 2),
          "mean centRatio", round(float(np.mean([r["centroidRatio"] for r in rows])), 3),
          "mean bandMeanAbs", round(float(np.mean([r["bandMeanAbsDiffDb"] for r in rows])), 2),
          "mean bandCos", round(float(np.mean([r["bandCosSim"] for r in rows])), 4),
          "mean envCorr", round(float(np.mean([r["envCorr"] for r in rows])), 4),
          "mean envAbs", round(float(np.mean([r["envMeanAbsDiffDb"] for r in rows])), 2))
    for r in by_preset:
        print(r)
    for r in by_var:
        print(r)
    for r in by_note:
        print(r)


if __name__ == "__main__":
    main()
