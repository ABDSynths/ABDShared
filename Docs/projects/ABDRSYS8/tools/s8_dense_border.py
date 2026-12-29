#!/usr/bin/env python3
"""Border check of the OSC variation band CC 8..23 (model index 1, "variación 2").

Tests CC103 (OSC1) / CC104 (OSC2) at the band borders CC 8 and CC 23 plus the middle
CC 15, for the 6 waves (CC46/CC61 scaled 0..5) and 3 Color points (CC50/CC55 0, 64, 127),
with both oscillators alone (OSC1 via patch, OSC2 via osc2_only). 3 x 6 x 3 x 2 = 108 takes,
C3 vel 100, 96 kHz, 0.65 s (window 0.15-0.55 s). Names: o{1,2}cb_v{cc}_w{wave}_c{color}.
Reference: the existing f6 dense takes at CC 16 (o{1,2}cd_i1_w{wave}_c{color}).

Usage: S8_INSTANCE=f6 python s8_dense_border.py capture analyze
Writes _state/01_oscillators_f6b_{takes,results}.json, _state/analysis_dense_border.json,
_state/tables_dense_border.md.
"""
from __future__ import annotations
import json
import math
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

SR = 96000
PHASE = "01_oscillators"
PHASE_ID = "01_oscillators_f6b"
PHASE_DIR = L.CAP / PHASE
STATE = L.CAP / "_state"
RAW_ROOT = L.CAP / "_raw"
VAR_CCS = (8, 15, 23)
WAVES = range(6)
COLORS = (0, 64, 127)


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


def border_takes():
    takes = []
    sc = D.sc
    for osc in (1, 2):
        for vcc in VAR_CCS:
            for wave in WAVES:
                wave_cc = sc(wave, 0, 5)
                for c in COLORS:
                    name = f"o{osc}cb_v{vcc}_w{wave}_c{c}"
                    if osc == 1:
                        p = D.patch({103: vcc, 46: wave_cc, 50: c})
                    else:
                        p = D.osc2_only({104: vcc, 61: wave_cc, 55: c})
                    D.add_take(takes, name, PHASE, p, sr=SR, dur=0.65, pre=0.3,
                               notes=[(0.0, 0.55, 48, 100)],
                               extra_meta={"osc": osc, "var_cc": vcc, "model_idx": 1,
                                           "band": "var2", "osc_wave": wave, "wave_cc": wave_cc,
                                           "color_cc": c, "note": 48, "vel": 100})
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
    (STATE / f"{PHASE_ID}_takes.json").write_text(json.dumps(meta), encoding="utf-8")
    res = [results.get(t["name"], {"name": t["name"], "phase": t["phase"], "ok": False, "error": "missing raw"})
           for t in takes]
    (STATE / f"{PHASE_ID}_results.json").write_text(json.dumps(res), encoding="utf-8")


def capture():
    takes = border_takes()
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
    print(f"border: have={have} todo={len(todo)}", flush=True)
    batch = 30
    t0 = time.time()
    for bi in range(0, len(todo), batch):
        part = todo[bi:bi + batch]
        tag = f"{PHASE_ID}_r{bi // batch:02d}"
        rawdir = RAW_ROOT / tag
        for attempt in range(2):
            before = reaper_pids()
            res, info = L.run_batch(part, rawdir, plugin=L.PLUGIN_VST2, log_tag=tag, reuse=True, timeout=600)
            time.sleep(1.5)
            kill_new(before)
            if info["done"]:
                break
            print(f"  batch {tag} NOT DONE (attempt {attempt + 1})", flush=True)
            time.sleep(3.0)
        for tk in part:
            p = res.get(tk["name"])
            if p is None:
                results[tk["name"]] = {"name": tk["name"], "phase": tk["phase"], "ok": False, "error": "missing raw"}
                continue
            out = PHASE_DIR / (tk["name"] + ".wav")
            try:
                L.trim_raw(p, out, tk["pre"], tk["sr"], tk["dur"])
                results[tk["name"]] = measure(tk, out)
            except Exception as e:
                results[tk["name"]] = {"name": tk["name"], "phase": tk["phase"], "ok": False, "error": str(e)}
        for f in rawdir.glob("*.wav"):
            try:
                f.unlink()
            except Exception:
                pass
        save(takes, results)
        nok = sum(1 for t in takes if results.get(t["name"], {}).get("ok"))
        print(f"[{tag}] done {bi + len(part)}/{len(todo)} ok_total={nok}/{len(takes)} elapsed={time.time() - t0:.0f}s", flush=True)
    save(takes, results)
    nok = sum(1 for t in takes if results.get(t["name"], {}).get("ok"))
    print(f"COMPLETE ok={nok}/{len(takes)}", flush=True)


def analyze():
    import s8_analyze as A
    names = set(A._results().keys())

    def row(name, osc, cc, wave, c):
        d = A.load(name)
        x = A.seg(d, 0.15, 0.55)
        f = A.f0_ac(x, d["sr"])
        h = A.harm_db(x, d["sr"], f, 6)
        h1 = h[0]
        rel = [round(v - h1, 2) if (v is not None and h1 is not None) else None for v in h]
        pwm = None
        if int(wave) in (1, 4) and h[0] is not None and h[1] is not None:
            ratio = 10 ** ((h[1] - h[0]) / 20.0)
            if ratio <= 4.0:
                pwm = round(100.0 * math.acos(min(1.0, ratio / 4.0)) / math.pi, 1)
        m = A.rs(name)["metrics"]
        return {"name": name, "osc": osc, "varCC": cc, "wave": wave, "colorCC": c,
                "f0Hz": round(f, 1), "rmsDb": round(A.db(A.rms(x)), 2),
                "centroidHz": round(A.centroid(d, 0.15, 0.55), 0),
                "h2relDb": rel[1], "h3relDb": rel[2], "pwmPct": pwm,
                "stereoCorr": round(m["stereoCorr"], 4)}
    rows = []
    for osc in (1, 2):
        for vcc in VAR_CCS:
            for wave in WAVES:
                for c in COLORS:
                    nm = f"o{osc}cb_v{vcc}_w{wave}_c{c}"
                    if nm in names:
                        rows.append(row(nm, osc, vcc, wave, c))
    refs = {}
    for osc in (1, 2):
        for wave in WAVES:
            for c in COLORS:
                nm = f"o{osc}cd_i1_w{wave}_c{c}"
                if nm in names:
                    refs[(osc, wave, c)] = row(nm, osc, 16, wave, c)
    cmps = []
    for r in rows:
        ref = refs.get((r["osc"], r["wave"], r["colorCC"]))
        if ref is None:
            continue
        cmps.append({"name": r["name"], "osc": r["osc"], "varCC": r["varCC"], "wave": r["wave"], "colorCC": r["colorCC"],
                     "centroidHz": r["centroidHz"], "refCentroidHz": ref["centroidHz"],
                     "dCentHz": round(abs(r["centroidHz"] - ref["centroidHz"]), 0),
                     "rmsDb": r["rmsDb"], "refRmsDb": ref["rmsDb"], "dRmsDb": round(abs(r["rmsDb"] - ref["rmsDb"]), 2),
                     "f0Hz": r["f0Hz"], "dF0Hz": round(abs(r["f0Hz"] - ref["f0Hz"]), 1),
                     "h2relDb": r["h2relDb"], "refH2relDb": ref["h2relDb"],
                     "pwmPct": r["pwmPct"], "refPwmPct": ref["pwmPct"]})
    # per-CC summary vs CC16
    summary = []
    for vcc in VAR_CCS:
        cr = [c for c in cmps if c["varCC"] == vcc]
        summary.append({"varCC": vcc, "n": len(cr),
                        "dCentMaxHz": max(c["dCentHz"] for c in cr), "dCentMeanHz": round(sum(c["dCentHz"] for c in cr) / len(cr), 1),
                        "dRmsMaxDb": max(c["dRmsDb"] for c in cr), "dRmsMeanDb": round(sum(c["dRmsDb"] for c in cr) / len(cr), 3),
                        "dF0MaxHz": max(c["dF0Hz"] for c in cr),
                        "pwmMaxDiffPct": max((abs(c["pwmPct"] - c["refPwmPct"]) for c in cr if c["pwmPct"] is not None and c["refPwmPct"] is not None), default=None)})
    # per-wave summary at each CC (centroid, mean of OSC1/OSC2)
    wavesum = []
    for wave in WAVES:
        rec = {"wave": wave}
        for vcc in VAR_CCS:
            for c in COLORS:
                cs = [r["centroidHz"] for r in rows if r["wave"] == wave and r["varCC"] == vcc and r["colorCC"] == c]
                rs = [r["rmsDb"] for r in rows if r["wave"] == wave and r["varCC"] == vcc and r["colorCC"] == c]
                rec[f"c{c}_cent_v{vcc}"] = round(sum(cs) / len(cs), 0) if cs else None
                rec[f"c{c}_rms_v{vcc}"] = round(sum(rs) / len(rs), 2) if rs else None
                ref = refs.get((1, wave, c))
                ref2 = refs.get((2, wave, c))
                if ref and ref2:
                    rec[f"c{c}_cent_ref16"] = round((ref["centroidHz"] + ref2["centroidHz"]) / 2, 0)
        wavesum.append(rec)
    # cross-CC spread at fixed osc/wave/color among 8,15,23,16
    allrows = {(r["osc"], r["varCC"], r["wave"], r["colorCC"]): r for r in rows + list(refs.values())}
    spread = []
    for osc in (1, 2):
        for wave in WAVES:
            for c in COLORS:
                cs = [allrows[(osc, v, wave, c)]["centroidHz"] for v in (8, 15, 16, 23) if (osc, v, wave, c) in allrows]
                rs = [allrows[(osc, v, wave, c)]["rmsDb"] for v in (8, 15, 16, 23) if (osc, v, wave, c) in allrows]
                if len(cs) == 4:
                    spread.append({"osc": osc, "wave": wave, "colorCC": c,
                                   "centSpreadHz": round(max(cs) - min(cs), 0),
                                   "rmsSpreadDb": round(max(rs) - min(rs), 2)})
    # distinctness of the 6 waves at each var CC and color: spread of centroid across waves vs CC16
    wdist = []
    for vcc in (8, 15, 16, 23):
        for c in COLORS:
            for osc in (1, 2):
                cs = [allrows[(osc, vcc, w, c)]["centroidHz"] for w in WAVES if (osc, vcc, w, c) in allrows]
                if len(cs) == 6:
                    wdist.append({"varCC": vcc, "colorCC": c, "osc": osc,
                                  "waveCentMinHz": min(cs), "waveCentMaxHz": max(cs)})
    out = {"tables": {"border_rows": rows, "border_vs_cc16": cmps, "border_summary": summary,
                      "border_wave_summary": wavesum, "border_spread": spread, "border_wave_distinct": wdist},
           "counts": {"takes": len(rows), "expected": 108, "ok": sum(1 for r in rows if A.rs(r["name"]).get("ok")),
                      "nanInf": sum(1 for r in rows if (A.rs(r["name"])["metrics"].get("nanInfCount") or 0) != 0)}}
    (STATE / "analysis_dense_border.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
    # tables md
    def md_table(title, rows_, cols):
        s = f"### {title}\n\n| " + " | ".join(cols) + " |\n|" + "---|" * len(cols) + "\n"
        for r in rows_:
            s += "| " + " | ".join(str(r[c]) for c in cols) + " |\n"
        return s + "\n"
    md = ""
    md += md_table("border_rows", rows, ["name", "osc", "varCC", "wave", "colorCC", "f0Hz", "rmsDb", "centroidHz", "h2relDb", "h3relDb", "pwmPct", "stereoCorr"])
    md += md_table("border_vs_cc16", cmps, ["name", "osc", "varCC", "wave", "colorCC", "centroidHz", "refCentroidHz", "dCentHz", "rmsDb", "refRmsDb", "dRmsDb", "f0Hz", "dF0Hz", "h2relDb", "refH2relDb", "pwmPct", "refPwmPct"])
    md += md_table("border_summary", summary, ["varCC", "n", "dCentMaxHz", "dCentMeanHz", "dRmsMaxDb", "dRmsMeanDb", "dF0MaxHz", "pwmMaxDiffPct"])
    md += md_table("border_wave_summary", wavesum, ["wave", "c0_cent_v8", "c0_cent_v15", "c0_cent_v23", "c0_cent_ref16", "c0_rms_v8", "c0_rms_v15", "c0_rms_v23", "c64_cent_v8", "c64_cent_v15", "c64_cent_v23", "c64_cent_ref16", "c64_rms_v8", "c64_rms_v15", "c64_rms_v23", "c127_cent_v8", "c127_cent_v15", "c127_cent_v23", "c127_cent_ref16", "c127_rms_v8", "c127_rms_v15", "c127_rms_v23"])
    md += md_table("border_spread", spread, ["osc", "wave", "colorCC", "centSpreadHz", "rmsSpreadDb"])
    md += md_table("border_wave_distinct", wdist, ["varCC", "colorCC", "osc", "waveCentMinHz", "waveCentMaxHz"])
    (STATE / "tables_dense_border.md").write_text(md, encoding="utf-8")
    print("counts", out["counts"])
    print("summary:")
    for s in summary:
        print(" ", s)
    print("spread max cent", max(x["centSpreadHz"] for x in spread), "mean", round(sum(x["centSpreadHz"] for x in spread) / len(spread), 1), "rms max", max(x["rmsSpreadDb"] for x in spread))
    print("wavesum:")
    for w in wavesum:
        print(" ", w)
    return out


if __name__ == "__main__":
    if "capture" in sys.argv:
        capture()
    if "analyze" in sys.argv:
        analyze()
