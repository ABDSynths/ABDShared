#!/usr/bin/env python3
"""Identify the CC of MOD SENS FILTER on the SYSTEM-8 VST2 v1.3.3.

Candidates: CC49 (Bend Gain), CC68 (Bend Sens Pitch), CC75 (Bend Sens Filter),
CC80 (Mod Sens Pitch, positive control), CC109 (inventory mapping for Mod Sens Filter).
Base patch: Init with Cutoff CC3=127 (high), Filter Env Depth CC81=0, LFO rate CC29=64
(7.81 Hz measured, MEASUREMENTS §6.2), LFO wave 0, LFO Filter depth CC28=64 (no LFO->filter
modulation by itself). Mod Wheel CC1=0 or 127 sent at t=0 with the note. Each candidate CC
is set to 0, 64 and 127. Grid: 5 candidates x 3 values x 2 MW = 30 takes, C3 vel 100,
gate 1.2 s, dur 1.6 s, 96 kHz, 32-bit float.

Analysis (modflt_analyze): RMS, mean/std of spectral centroid (30 ms frames, 10 ms hop,
0.05..1.15 s), centroid swing, f0 mean/std, RMS std, harmonic tilt (h2/h1), energy in
the upper bands vs time. Writes _state/analysis_modflt.json and _state/tables_modflt.md.
"""
from __future__ import annotations
import json
import math
import sys
import time
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

SR = 96000
PHASE = "00_extra"
PID = "00_extra_modflt"
CANDS = {49: "Bend Gain", 68: "Bend Sens Pitch", 75: "Bend Sens Filter",
         80: "Mod Sens Pitch", 109: "Mod Sens Filter (inventario)"}
VALS = (0, 64, 127)
MWS = (0, 127)


def base_patch():
    # Init + cutoff high (127) + Filter Env Depth 0 + LFO rate 64 (7.8 Hz). CC81 = 0 in INIT.
    return D.patch({3: 127, 81: 0, 29: 64})


def modflt_takes():
    takes = []
    for cc, name in CANDS.items():
        for val in VALS:
            for mw in MWS:
                p = base_patch()
                p[cc] = val
                nm = f"mx_cc{cc}_v{val}_mw{mw}"
                ccs = [(0.0, 1, mw)] if mw else None
                D.add_take(takes, nm, PHASE, p, sr=SR, dur=1.6, pre=0.3,
                           notes=[(0.0, 1.2, 48, 100)], ccs=ccs,
                           extra_meta={"cand_cc": cc, "cand_name": name, "cand_value": val,
                                       "mod_wheel": mw, "cutoff_cc": 127, "filter_env_depth": 0,
                                       "lfo_rate_cc": 64, "note": 48, "vel": 100})
    return takes


def capture():
    cap = L.CAP
    phase_dir = cap / PHASE
    state_dir = cap / "_state"
    takes = modflt_takes()
    results = {}
    raw_root = cap / "_raw"
    rawdir = raw_root / PID
    before = L.run_batch  # noqa
    res, info = L.run_batch(takes, rawdir, plugin=L.PLUGIN_VST2, log_tag=PID, reuse=True, timeout=1200)
    time.sleep(1.5)
    # close any REAPER left alive by this batch
    import subprocess
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq reaper.exe", "/FO", "CSV", "/NH"],
                         capture_output=True, text=True).stdout
    for line in out.splitlines():
        parts = [p.strip('"') for p in line.split('","')]
        if parts and parts[0].lower() == "reaper.exe":
            try:
                subprocess.run(["taskkill", "/F", "/PID", parts[1]], capture_output=True)
            except Exception:
                pass
    rows = []
    for tk in takes:
        p = res.get(tk["name"])
        if p is None:
            rows.append({"name": tk["name"], "phase": tk["phase"], "ok": False, "error": "missing raw"})
            results[tk["name"]] = rows[-1]
            continue
        out_wav = phase_dir / (tk["name"] + ".wav")
        L.trim_raw(p, out_wav, tk["pre"], tk["sr"], tk["dur"])
        w = L.read_wav(out_wav)
        m = L.metrics(w)
        r = {"name": tk["name"], "phase": tk["phase"], "ok": m["nanInfCount"] == 0, "wav": str(out_wav),
             "sr": w["sr"], "bits": w["bits"], "ch": w["ch"], "frames": w["n"],
             "sha256": L.sha256_file(out_wav), "metrics": m, "rmsDb": m["rmsMono"], "peakDb": m["peakDb"]}
        rows.append(r); results[tk["name"]] = r
    for f in rawdir.glob("*.wav"):
        try:
            f.unlink()
        except Exception:
            pass
    meta = [{"name": t["name"], "phase": t["phase"], "dur": t["dur"], "pre": t["pre"], "sr": t["sr"],
             "notes": t["notes"], "ccs": t["ccs"], "bend": t["bend"], "at": t["at"], "pc": t["pc"],
             "chan": t["chan"], "plugin": t["plugin"], "meta": t["meta"],
             "base": t["base"], "variation": t["variation"], "cc_state": t["cc_state"]} for t in takes]
    state_dir.mkdir(parents=True, exist_ok=True)
    (state_dir / f"{PID}_takes.json").write_text(json.dumps(meta), encoding="utf-8")
    (state_dir / f"{PID}_results.json").write_text(json.dumps(rows), encoding="utf-8")
    print(f"[{PID}] ok={sum(1 for r in rows if r.get('ok'))}/{len(rows)} done={info['done']}")
    return rows


def analyze():
    import s8_analyze as A
    state = L.CAP / "_state"
    res = {r["name"]: r for r in json.loads((state / f"{PID}_results.json").read_text())}
    meta = {t["name"]: t for t in json.loads((state / f"{PID}_takes.json").read_text())}
    rows = []
    for cc, cname in CANDS.items():
        for val in VALS:
            for mw in MWS:
                nm = f"mx_cc{cc}_v{val}_mw{mw}"
                if nm not in res:
                    continue
                w = L.read_wav(res[nm]["wav"])
                a = np.frombuffer(w["data"].tobytes(), dtype=np.float32).astype(np.float64).reshape(-1, w["ch"])
                mono = 0.5 * (a[:, 0] + a[:, 1])
                sr = w["sr"]
                # frame centroid 30 ms, hop 10 ms
                win = int(0.03 * sr); hop = int(0.01 * sr)
                cs = []; es = []; ts = []
                t = 0.05
                while t + 0.03 <= 1.15:
                    x = mono[int(t * sr):int(t * sr) + win]
                    x = x - x.mean()
                    e = float(np.sqrt(np.mean(x * x)) + 1e-20)
                    sp = np.abs(np.fft.rfft(x * np.hanning(len(x))))
                    fr = np.fft.rfftfreq(len(x), 1.0 / sr)
                    cen = float((sp * fr).sum() / (sp.sum() + 1e-20))
                    cs.append(cen); es.append(20.0 * math.log10(e + 1e-12)); ts.append(t)
                    t += hop / sr
                cs = np.array(cs); es = np.array(es)
                # f0 track 60 ms, hop 20 ms
                f0 = []
                t = 0.10
                while t + 0.06 <= 1.15:
                    f0.append(A.f0_ac(mono[int(t * sr):int(t * sr) + int(0.06 * sr)], sr, 60.0, 500.0))
                    t += 0.02
                f0 = np.array([v for v in f0 if v > 0])
                # spectral centroid mean, std, p5-p95 swing; also ratio of high band (2-8k) energy to total over time
                md = L.metrics(w)
                rows.append({"candCC": cc, "candName": cname, "candValue": val, "modWheel": mw, "take": nm,
                             "rmsDb": round(md["rmsMono"], 2), "peakDb": round(md["peakDb"], 2),
                             "centroidMeanHz": round(float(cs.mean()), 0), "centroidStdHz": round(float(cs.std()), 0),
                             "centroidP95P5Hz": round(float(np.percentile(cs, 95) - np.percentile(cs, 5)), 0),
                             "centroidMinHz": round(float(cs.min()), 0), "centroidMaxHz": round(float(cs.max()), 0),
                             "rmsFrameStdDb": round(float(es.std()), 2),
                             "f0MeanHz": round(float(f0.mean()), 1) if len(f0) else None,
                             "f0StdHz": round(float(f0.std()), 1) if len(f0) else None,
                             "f0P95P5Ratio": round(float(np.percentile(f0, 95) / np.percentile(f0, 5)), 4) if len(f0) > 4 else None,
                             "stereoCorr": round(md["stereoCorr"], 3)})
    (state / "analysis_modflt.json").write_text(json.dumps({"tables": {"modflt": rows}}, indent=1), encoding="utf-8")
    cols = ["candCC", "candName", "candValue", "modWheel", "rmsDb", "centroidMeanHz", "centroidStdHz",
            "centroidP95P5Hz", "f0MeanHz", "f0StdHz", "f0P95P5Ratio", "rmsFrameStdDb", "stereoCorr"]
    md = "### modflt\n\n| " + " | ".join(cols) + " |\n|" + "---|" * len(cols) + "\n"
    for r in rows:
        md += "| " + " | ".join(str(r[c]) for c in cols) + " |\n"
    (state / "tables_modflt.md").write_text(md, encoding="utf-8")
    for r in rows:
        print(r["take"], r["rmsDb"], "cent", r["centroidMeanHz"], "std", r["centroidStdHz"], "swing", r["centroidP95P5Hz"],
              "f0", r["f0MeanHz"], "f0std", r["f0StdHz"], "rmsStd", r["rmsFrameStdDb"])
    return rows


if __name__ == "__main__":
    if "capture" in sys.argv:
        capture()
    if "analyze" in sys.argv:
        analyze()
