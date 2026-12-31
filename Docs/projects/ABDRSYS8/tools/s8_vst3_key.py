#!/usr/bin/env python3
"""VST3 v1.4.1 key points vs VST2 v1.3.3 corpus (MEASUREMENTS §13).

Points (96 kHz, C3 vel 100, same recipes as VST2 corpus):
- Borders CC103/CC104: CC 23, 24, 39, 40 x 6 waves x 3 colors x 2 osc = 144 takes.
- Band centres (OSC1, CC 16/32/48/64/79/95/111/127): waves 0,1,4,5 x colors 0,64,127
  (+ 9-color sweep for waves 1/4 in idx 1,2,4 for PWM) = 132 takes.
- CC109 Mod Sens Filter: v {0,64,127} x mw {0,127} = 6 takes.
Total 282 takes, plugin VST3 "SYSTEM-8 (Roland)" in REAPER.

Usage: S8_INSTANCE=v3 python s8_vst3_key.py capture [max_takes]
       S8_INSTANCE=v3 python s8_vst3_key.py analyze
Writes _state/vst3_key_{takes,results}.json, _state/analysis_vst3_key.json,
_state/tables_vst3_key.md; WAVs in _captures/SYSTEM-8/vst3_key/.
"""
from __future__ import annotations

import json
import math
import re
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

SR = 96000
PHASE = "vst3_key"
PHASE_DIR = L.CAP / PHASE
STATE = L.CAP / "_state"
RAW_ROOT = L.CAP / "_raw"
PLUGIN = L.PLUGIN_VST3

WAVES = range(6)
COLORS = (0, 64, 127)
COL9 = [0, 16, 32, 48, 64, 80, 96, 112, 127]
BORDER_CCS = (23, 24, 39, 40)
REF_CC = {1: 16, 2: 32, 3: 48, 4: 64, 5: 79, 6: 95, 7: 111, 8: 127}
V3_CENTER_WAVES = (0, 1, 4, 5)


def reaper_pids():
    try:
        out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq reaper.exe", "/FO", "CSV", "/NH"],
                             capture_output=True, text=True, timeout=20).stdout
    except Exception:
        return set()
    pids = set()
    for line in out.splitlines():
        parts = [p.strip('"') for p in line.split('","')]
        if parts and parts[0].lower() == "reaper.exe":
            try:
                pids.add(int(parts[1]))
            except Exception:
                pass
    return pids


def kill_new(before):
    for pid in reaper_pids() - before:
        subprocess.run(["taskkill", "/F", "/PID", str(pid)], capture_output=True, text=True)


def key_takes():
    takes = []
    sc = D.sc
    # 1. Borders 23/24 and 39/40, both oscillators, 6 waves, 3 colors.
    for osc in (1, 2):
        for vcc in BORDER_CCS:
            for wave in WAVES:
                wave_cc = sc(wave, 0, 5)
                for c in COLORS:
                    nm = (f"v3_o{osc}cb_v{vcc}_w{wave}_c{c}" if vcc == 23
                          else f"v3_o{osc}ce_v{vcc}_w{wave}_c{c}")
                    if osc == 1:
                        p = D.patch({103: vcc, 46: wave_cc, 50: c})
                    else:
                        p = D.osc2_only({104: vcc, 61: wave_cc, 55: c})
                    D.add_take(takes, nm, PHASE, p, sr=SR, dur=0.65, pre=0.3,
                               notes=[(0.0, 0.55, 48, 100)], plugin="vst3",
                               extra_meta={"osc": osc, "var_cc": vcc, "osc_wave": wave,
                                           "wave_cc": wave_cc, "color_cc": c,
                                           "kind": "border", "note": 48, "vel": 100})
    # 2. Band centres, OSC1 (centroids + PWM at 3 colors; 9-color PWM sweep for w1/w4 in idx 1,2,4).
    for idx in range(1, 9):
        vcc = REF_CC[idx]
        for wave in V3_CENTER_WAVES:
            wave_cc = sc(wave, 0, 5)
            cols = COL9 if (idx in (1, 2, 4) and wave in (1, 4)) else COLORS
            for c in cols:
                nm = f"v3_o1cd_i{idx}_w{wave}_c{c}"
                p = D.patch({103: vcc, 46: wave_cc, 50: c})
                D.add_take(takes, nm, PHASE, p, sr=SR, dur=0.65, pre=0.3,
                           notes=[(0.0, 0.55, 48, 100)], plugin="vst3",
                           extra_meta={"osc": 1, "model_idx": idx, "var_cc": vcc,
                                       "osc_wave": wave, "wave_cc": wave_cc, "color_cc": c,
                                       "kind": "band_center", "note": 48, "vel": 100})
    # 3. CC109 = Mod Sens Filter (same recipe as s8_modsens.py).
    base = D.patch({3: 127, 81: 0, 29: 64})
    for v in (0, 64, 127):
        for mw in (0, 127):
            nm = f"v3_mx_cc109_v{v}_mw{mw}"
            p = dict(base); p[109] = v
            ccs = [(0.0, 1, mw)] if mw else None
            D.add_take(takes, nm, PHASE, p, sr=SR, dur=1.6, pre=0.3,
                       notes=[(0.0, 1.2, 48, 100)], ccs=ccs, plugin="vst3",
                       extra_meta={"cand_cc": 109, "cand_value": v, "mod_wheel": mw,
                                   "kind": "cc109", "note": 48, "vel": 100})
    return takes


def measure(tk, wav):
    w = L.read_wav(wav)
    m = L.metrics(w)
    return {"name": tk["name"], "phase": tk["phase"], "ok": m["nanInfCount"] == 0, "wav": str(wav),
            "sr": w["sr"], "bits": w["bits"], "ch": w["ch"], "frames": w["n"],
            "sha256": L.sha256_file(wav), "metrics": m, "rmsDb": m["rmsMono"], "peakDb": m["peakDb"]}


def save(takes, results):
    meta = [{"name": t["name"], "phase": t["phase"], "dur": t["dur"], "pre": t["pre"], "sr": t["sr"],
             "notes": t["notes"], "ccs": t["ccs"], "bend": t["bend"], "at": t["at"], "pc": t["pc"],
             "chan": t["chan"], "plugin": t["plugin"], "meta": t["meta"],
             "base": t["base"], "variation": t["variation"], "cc_state": t["cc_state"]} for t in takes]
    STATE.mkdir(parents=True, exist_ok=True)
    (STATE / f"{PHASE}_takes.json").write_text(json.dumps(meta), encoding="utf-8")
    res = [results.get(t["name"], {"name": t["name"], "phase": t["phase"], "ok": False, "error": "missing raw"})
           for t in takes]
    (STATE / f"{PHASE}_results.json").write_text(json.dumps(res), encoding="utf-8")


def capture(max_takes=None):
    takes = key_takes()
    results = {}
    have = 0
    for tk in takes:
        out = PHASE_DIR / (tk["name"] + ".wav")
        if out.exists():
            try:
                results[tk["name"]] = measure(tk, out)
                have += 1
            except Exception:
                pass
    todo = [t for t in takes if t["name"] not in results]
    if max_takes is not None:
        todo = todo[:max_takes]
    print(f"vst3_key: total={len(takes)} have={have} todo={len(todo)}", flush=True)
    batch = 24
    t0 = time.time()
    for bi in range(0, len(todo), batch):
        part = todo[bi:bi + batch]
        tag = f"{PHASE}_r{bi // batch:02d}"
        rawdir = RAW_ROOT / tag
        for attempt in range(3):
            before = reaper_pids()
            res, info = L.run_batch(part, rawdir, plugin=PLUGIN, log_tag=tag, reuse=True, timeout=600)
            time.sleep(1.5)
            kill_new(before)
            if info["done"] and len(res) == len(part):
                break
            print(f"  batch {tag} incomplete (attempt {attempt + 1}) done={info['done']} res={len(res)}", flush=True)
            time.sleep(3.0)
        for tk in part:
            p = res.get(tk["name"])
            if p is None:
                results[tk["name"]] = {"name": tk["name"], "phase": tk["phase"], "ok": False,
                                       "error": "missing raw"}
                continue
            out = PHASE_DIR / (tk["name"] + ".wav")
            try:
                L.trim_raw(p, out, tk["pre"], tk["sr"], tk["dur"])
                results[tk["name"]] = measure(tk, out)
            except Exception as e:
                results[tk["name"]] = {"name": tk["name"], "phase": tk["phase"], "ok": False,
                                       "error": str(e)}
        for f in rawdir.glob("*.wav"):
            try:
                f.unlink()
            except Exception:
                pass
        save(takes, results)
        nok = sum(1 for t in takes if results.get(t["name"], {}).get("ok"))
        print(f"[{tag}] done {bi + len(part)}/{len(todo)} ok_total={nok}/{len(takes)} "
              f"elapsed={time.time() - t0:.0f}s", flush=True)
    save(takes, results)
    nok = sum(1 for t in takes if results.get(t["name"], {}).get("ok"))
    print(f"COMPLETE ok={nok}/{len(takes)}", flush=True)


def analyze():
    import numpy as np
    import s8_analyze as A
    names = set(A._results().keys())

    def osc_row(name):
        d = A.load(name)
        x = A.seg(d, 0.15, 0.55)
        f = A.f0_ac(x, d["sr"])
        h = A.harm_db(x, d["sr"], f, 6)
        h1 = h[0]
        rel = [round(v - h1, 2) if (v is not None and h1 is not None) else None for v in h]
        pwm = None
        if h[0] is not None and h[1] is not None:
            ratio = 10 ** ((h[1] - h[0]) / 20.0)
            if ratio <= 4.0:
                pwm = round(100.0 * math.acos(min(1.0, ratio / 4.0)) / math.pi, 1)
        return {"name": name, "f0Hz": round(f, 1), "rmsDb": round(A.db(A.rms(x)), 2),
                "centroidHz": round(A.centroid(d, 0.15, 0.55), 0),
                "h2relDb": rel[1], "h3relDb": rel[2], "pwmPct": pwm}

    def modsens_metrics(name):
        d = A.load(name)
        mono = d["M"]; sr = d["sr"]
        win = int(0.03 * sr); hop = int(0.01 * sr)
        cs = []; es = []
        t = 0.05
        while t + 0.03 <= 1.15:
            x = mono[int(t * sr):int(t * sr) + win]
            x = x - x.mean()
            e = float(np.sqrt(np.mean(x * x)) + 1e-20)
            sp = np.abs(np.fft.rfft(x * np.hanning(len(x))))
            fr = np.fft.rfftfreq(len(x), 1.0 / sr)
            cs.append(float((sp * fr).sum() / (sp.sum() + 1e-20)))
            es.append(20.0 * math.log10(e + 1e-12))
            t += hop / sr
        cs = np.array(cs)
        f0 = []
        t = 0.10
        while t + 0.06 <= 1.15:
            f0.append(A.f0_ac(mono[int(t * sr):int(t * sr) + int(0.06 * sr)], sr, 60.0, 500.0))
            t += 0.02
        f0 = np.array([v for v in f0 if v > 0])
        return {"rmsDb": round(A.db(A.rms(mono)), 2),
                "centroidMeanHz": round(float(cs.mean()), 0),
                "centroidStdHz": round(float(cs.std()), 0),
                "centroidP95P5Hz": round(float(np.percentile(cs, 95) - np.percentile(cs, 5)), 0),
                "f0MeanHz": round(float(f0.mean()), 1) if len(f0) else None,
                "f0StdHz": round(float(f0.std()), 1) if len(f0) else None}

    # ---------- VST3 oscillator rows
    v3_rows = []
    for nm in sorted(names):
        if not (nm.startswith("v3_o1") or nm.startswith("v3_o2")):
            continue
        r = osc_row(nm); r["name"] = nm
        mb = re.match(r"v3_o(\d)(?:cb|ce)_v(\d+)_w(\d+)_c(\d+)$", nm)
        mc = re.match(r"v3_o1cd_i(\d+)_w(\d+)_c(\d+)$", nm)
        if mb:
            # v3_o{osc}cb_v{cc}_w{w}_c{c} / v3_o{osc}ce_v{cc}_w{w}_c{c}
            r["osc"] = int(mb.group(1)); r["varCC"] = int(mb.group(2))
            r["wave"] = int(mb.group(3)); r["colorCC"] = int(mb.group(4))
            r["kind"] = "border"
        elif mc:
            # v3_o1cd_i{idx}_w{w}_c{c}
            r["osc"] = 1; r["idx"] = int(mc.group(1))
            r["varCC"] = REF_CC[r["idx"]]; r["wave"] = int(mc.group(2))
            r["colorCC"] = int(mc.group(3)); r["kind"] = "band_center"
        v3_rows.append(r)

    # ---------- VST2 references
    dense = {}
    ad = json.loads((STATE / "analysis_dense.json").read_text(encoding="utf-8"))["tables"]
    for tab, osc in (("o1_color_dense", 1), ("o2_color_dense", 2)):
        for r in ad.get(tab, []):
            dense[(osc, r["idx"], r["wave"], r["colorCC"])] = r
    borders = {}
    ab = json.loads((STATE / "analysis_dense_border.json").read_text(encoding="utf-8"))["tables"]
    for r in ab["border_rows"]:
        borders[(r["osc"], r["varCC"], r["wave"], r["colorCC"])] = r
    ab2 = json.loads((STATE / "analysis_dense_border2.json").read_text(encoding="utf-8"))["tables"]
    for r in ab2["border2_rows"]:
        borders[(r["osc"], r["varCC"], r["wave"], r["colorCC"])] = r

    # ---------- Border comparisons (VST3 vs VST2 at CC 23/24/39/40)
    border_cmp = []
    for r in v3_rows:
        if r["kind"] != "border":
            continue
        ref = borders.get((r["osc"], r["varCC"], r["wave"], r["colorCC"]))
        if not ref:
            continue
        border_cmp.append({
            "name": r["name"], "osc": r["osc"], "varCC": r["varCC"], "wave": r["wave"],
            "colorCC": r["colorCC"],
            "centroidV3": r["centroidHz"], "centroidV2": ref["centroidHz"],
            "dCent": round(r["centroidHz"] - ref["centroidHz"], 0),
            "rmsV3": r["rmsDb"], "rmsV2": ref["rmsDb"],
            "dRms": round(r["rmsDb"] - ref["rmsDb"], 2),
            "f0V3": r["f0Hz"], "f0V2": ref["f0Hz"],
            "pwmV3": r["pwmPct"], "pwmV2": ref["pwmPct"],
            "h2V3": r["h2relDb"], "h2V2": ref["h2relDb"]})
    border_summary = []
    for lo, hi in ((23, 24), (39, 40)):
        for osc in (1, 2):
            rows = [x for x in border_cmp if x["osc"] == osc]
            lo_rows = {(x["wave"], x["colorCC"]): x for x in rows if x["varCC"] == lo}
            hi_rows = {(x["wave"], x["colorCC"]): x for x in rows if x["varCC"] == hi}
            keys = sorted(set(lo_rows) & set(hi_rows))
            if not keys:
                continue
            jumps_v3 = [abs(hi_rows[k]["centroidV3"] - lo_rows[k]["centroidV3"]) for k in keys]
            jumps_v2 = [abs(hi_rows[k]["centroidV2"] - lo_rows[k]["centroidV2"]) for k in keys]
            dlo = [abs(lo_rows[k]["dCent"]) for k in keys]
            dhi = [abs(hi_rows[k]["dCent"]) for k in keys]
            rms_diffs = [abs(lo_rows[k]["dRms"]) for k in keys] + [abs(hi_rows[k]["dRms"]) for k in keys]
            border_summary.append({
                "loCC": lo, "hiCC": hi, "osc": osc, "n": len(keys),
                "jumpV3MeanHz": round(float(np.mean(jumps_v3)), 0),
                "jumpV2MeanHz": round(float(np.mean(jumps_v2)), 0),
                "loDV2MeanHz": round(float(np.mean(dlo)), 0), "loDV2MaxHz": max(dlo),
                "hiDV2MeanHz": round(float(np.mean(dhi)), 0), "hiDV2MaxHz": max(dhi),
                "rmsDiffMeanDb": round(float(np.mean(rms_diffs)), 2),
                "rmsDiffMaxDb": round(max(rms_diffs), 2)})

    # ---------- Band-centre centroid comparison (OSC1, common points VST3 vs VST2 dense)
    band_cmp = []
    for r in v3_rows:
        if r["kind"] != "band_center":
            continue
        ref = dense.get((1, r["idx"], r["wave"], r["colorCC"]))
        if not ref:
            continue
        band_cmp.append({
            "name": r["name"], "idx": r["idx"], "varCC": r["varCC"], "wave": r["wave"],
            "colorCC": r["colorCC"],
            "centroidV3": r["centroidHz"], "centroidV2": ref["centroidHz"],
            "dCent": round(r["centroidHz"] - ref["centroidHz"], 0),
            "relDiff": round(abs(r["centroidHz"] - ref["centroidHz"]) / max(ref["centroidHz"], 1.0), 3),
            "rmsV3": r["rmsDb"], "rmsV2": ref["rmsDb"],
            "dRms": round(r["rmsDb"] - ref["rmsDb"], 2),
            "f0V3": r["f0Hz"], "f0V2": ref["f0Hz"],
            "pwmV3": r["pwmPct"], "pwmV2": ref["pwmPct"],
            "h2V3": r["h2relDb"], "h2V2": ref["h2relDb"]})
    band_summary = []
    for idx in range(1, 9):
        rows = [x for x in band_cmp if x["idx"] == idx]
        if not rows:
            continue
        band_summary.append({
            "idx": idx, "varCC": REF_CC[idx], "n": len(rows),
            "centV3MeanHz": round(float(np.mean([x["centroidV3"] for x in rows])), 0),
            "centV2MeanHz": round(float(np.mean([x["centroidV2"] for x in rows])), 0),
            "dCentMeanHz": round(float(np.mean([abs(x["dCent"]) for x in rows])), 0),
            "dCentMaxHz": max(abs(x["dCent"]) for x in rows),
            "relDiffMean": round(float(np.mean([x["relDiff"] for x in rows])), 4),
            "relDiffMax": max(x["relDiff"] for x in rows),
            "rmsDiffMeanDb": round(float(np.mean([abs(x["dRms"]) for x in rows])), 2),
            "rmsDiffMaxDb": round(max(abs(x["dRms"]) for x in rows), 2)})
    band_centroid_table = []
    for idx in range(1, 9):
        row = {"idx": idx, "varCC": REF_CC[idx]}
        for c in COLORS:
            rows = [x for x in band_cmp if x["idx"] == idx and x["colorCC"] == c]
            row[f"c{c}_v3"] = round(float(np.mean([x["centroidV3"] for x in rows])), 0) if rows else None
            row[f"c{c}_v2"] = round(float(np.mean([x["centroidV2"] for x in rows])), 0) if rows else None
        band_centroid_table.append(row)

    # ---------- PWM comparison (w1/w4 common points)
    pwm_cmp = []
    for x in border_cmp + band_cmp:
        if x["wave"] not in (1, 4) or x["pwmV3"] is None or x["pwmV2"] is None:
            continue
        pwm_cmp.append({"name": x["name"], "wave": x["wave"],
                        "pwmV3": x["pwmV3"], "pwmV2": x["pwmV2"],
                        "dPwm": round(x["pwmV3"] - x["pwmV2"], 1),
                        "h2V3": x["h2V3"], "h2V2": x["h2V2"]})
    pwm_summary = {
        "n": len(pwm_cmp),
        "meanAbsDiffPct": round(float(np.mean([abs(x["dPwm"]) for x in pwm_cmp])), 2) if pwm_cmp else None,
        "maxAbsDiffPct": round(max((abs(x["dPwm"]) for x in pwm_cmp), default=0.0), 1),
        "nDiffGt1Pct": sum(1 for x in pwm_cmp if abs(x["dPwm"]) > 1.0),
    }

    # ---------- CC109
    ref_mod = {r["take"]: r for r in
               json.loads((STATE / "analysis_modflt.json").read_text(encoding="utf-8"))["tables"]["modflt"]
               if r["candCC"] == 109}
    mxsens_cmp = []
    for v in (0, 64, 127):
        for mw in (0, 127):
            nm = f"v3_mx_cc109_v{v}_mw{mw}"
            if nm not in names:
                continue
            r = modsens_metrics(nm)
            v2 = ref_mod.get(f"mx_cc109_v{v}_mw{mw}", {})
            mxsens_cmp.append({
                "name": nm, "v": v, "mw": mw,
                "v3": r,
                "v2": {k: v2.get(k) for k in ("rmsDb", "centroidMeanHz", "centroidStdHz",
                                              "centroidP95P5Hz", "f0MeanHz", "f0StdHz")}})

    # ---------- Overall (all oscillator common points)
    all_cmp = border_cmp + band_cmp
    overall = {
        "oscPoints": len(all_cmp),
        "centMeanRelDiff": round(float(np.mean([abs(x["dCent"]) / max(x["centroidV2"], 1.0) for x in all_cmp])), 4) if all_cmp else None,
        "centMeanAbsDiffHz": round(float(np.mean([abs(x["dCent"]) for x in all_cmp])), 0) if all_cmp else None,
        "rmsMeanAbsDiffDb": round(float(np.mean([abs(x["dRms"]) for x in all_cmp])), 2) if all_cmp else None,
        "rmsMaxAbsDiffDb": round(max((abs(x["dRms"]) for x in all_cmp), default=0.0), 2),
        "f0MeanAbsDiffHz": round(float(np.mean([abs(x["f0V3"] - x["f0V2"]) for x in all_cmp])), 1) if all_cmp else None,
    }

    key_names = [r["name"] for r in v3_rows] + [x["name"] for x in mxsens_cmp]
    out = {"tables": {
        "v3_rows": v3_rows,
        "border_cmp": border_cmp,
        "border_summary": border_summary,
        "band_cmp": band_cmp,
        "band_summary": band_summary,
        "band_centroid_table": band_centroid_table,
        "pwm_cmp": pwm_cmp,
        "pwm_summary": pwm_summary,
        "cc109_cmp": mxsens_cmp,
        "overall": overall,
    },
        "counts": {"vst3_takes": len(v3_rows) + len(mxsens_cmp),
                   "ok": sum(1 for n in key_names if A.rs(n).get("ok")),
                   "nanInf": sum(1 for n in key_names if
                                 (A.rs(n)["metrics"].get("nanInfCount") or 0) != 0)}}
    (STATE / "analysis_vst3_key.json").write_text(json.dumps(out, indent=1), encoding="utf-8")

    def md_table(title, rows_, cols):
        s = f"### {title}\n\n| " + " | ".join(cols) + " |\n|" + "---|" * len(cols) + "\n"
        for r in rows_:
            s += "| " + " | ".join(str(r.get(c)) for c in cols) + " |\n"
        return s + "\n"

    md = "# VST3 v1.4.1 key points vs VST2 v1.3.3\n\n"
    md += f"counts: {out['counts']}\n\n"
    md += md_table("overall", [overall], list(overall.keys()))
    md += md_table("border_summary", border_summary, list(border_summary[0].keys()) if border_summary else [])
    md += md_table("band_summary", band_summary, list(band_summary[0].keys()) if band_summary else [])
    md += md_table("band_centroid_table", band_centroid_table,
                   ["idx", "varCC", "c0_v2", "c0_v3", "c64_v2", "c64_v3", "c127_v2", "c127_v3"])
    md += md_table("pwm_summary", [pwm_summary], list(pwm_summary.keys()))
    md += md_table("border_cmp", border_cmp,
                   ["name", "osc", "varCC", "wave", "colorCC", "centroidV2", "centroidV3", "dCent",
                    "rmsV2", "rmsV3", "dRms", "f0V2", "f0V3", "pwmV2", "pwmV3", "h2V2", "h2V3"])
    md += md_table("band_cmp", band_cmp,
                   ["name", "idx", "varCC", "wave", "colorCC", "centroidV2", "centroidV3", "dCent",
                    "relDiff", "rmsV2", "rmsV3", "dRms", "f0V2", "f0V3", "pwmV2", "pwmV3", "h2V2", "h2V3"])
    md += md_table("pwm_cmp", pwm_cmp, ["name", "wave", "pwmV2", "pwmV3", "dPwm", "h2V2", "h2V3"])
    mx_rows = []
    for x in mxsens_cmp:
        mx_rows.append({"name": x["name"], "v": x["v"], "mw": x["mw"],
                        "rmsV2": x["v2"]["rmsDb"], "rmsV3": x["v3"]["rmsDb"],
                        "meanV2": x["v2"]["centroidMeanHz"], "meanV3": x["v3"]["centroidMeanHz"],
                        "stdV2": x["v2"]["centroidStdHz"], "stdV3": x["v3"]["centroidStdHz"],
                        "swingV2": x["v2"]["centroidP95P5Hz"], "swingV3": x["v3"]["centroidP95P5Hz"],
                        "f0V2": x["v2"]["f0MeanHz"], "f0V3": x["v3"]["f0MeanHz"],
                        "f0stdV2": x["v2"]["f0StdHz"], "f0stdV3": x["v3"]["f0StdHz"]})
    md += md_table("cc109_cmp", mx_rows, list(mx_rows[0].keys()) if mx_rows else [])
    (STATE / "tables_vst3_key.md").write_text(md, encoding="utf-8")
    print("counts", out["counts"])
    print("overall", overall)
    print("border_summary:")
    for s in border_summary:
        print(" ", s)
    print("band_summary:")
    for s in band_summary:
        print(" ", s)
    print("band_centroid_table:")
    for s in band_centroid_table:
        print(" ", s)
    print("pwm_summary", pwm_summary)
    print("cc109:")
    for r in mx_rows:
        print(" ", r)
    return out


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else "capture"
    if what == "capture":
        mx = int(sys.argv[2]) if len(sys.argv) > 2 else None
        capture(mx)
    elif what == "analyze":
        analyze()
