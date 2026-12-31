#!/usr/bin/env python3
"""Border check of the remaining OSC variation bands of CC103 (OSC1) / CC104 (OSC2).

Bands of the model index round(CC*8/127): 0..7, 8..23, 24..39, 40..55, 56..71, 72..87,
88..103, 104..119, 120..127. The band 8..23 was checked in s8_dense_border.py (cb_*).
Here: lower/upper edges of bands 2..8 plus the midpoint CC 63 of band 4 (56..71):
24, 39, 40, 55, 56, 63, 71, 72, 87, 88, 103, 104, 119, 120 (14 CCs) x 6 waves
(CC46/CC61 scaled 0..5) x 3 Color points (CC50/CC55 0, 64, 127) x 2 oscillators =
504 takes, C3 vel 100, 96 kHz, 0.65 s (window 0.15-0.55 s). Names:
o{1,2}ce_v{cc}_w{wave}_c{color}. References: the f6 dense takes at the band centre
(CC 16, 32, 48, 64, 79, 95, 111, 127 = o{1,2}cd_i{idx}_w{wave}_c{color}) and, for the
23/24 boundary, the cb take at CC 23 (o{1,2}cb_v23_w{wave}_c{color}).

Usage: S8_INSTANCE=f6 python s8_dense_border2.py capture analyze
Writes _state/01_oscillators_f6c_{takes,results}.json, _state/analysis_dense_border2.json,
_state/tables_dense_border2.md.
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
PHASE_ID = "01_oscillators_f6c"
PHASE_DIR = L.CAP / PHASE
STATE = L.CAP / "_state"
RAW_ROOT = L.CAP / "_raw"
NEW_CCS = (24, 39, 40, 55, 56, 63, 71, 72, 87, 88, 103, 104, 119, 120)
REF_CC = {1: 16, 2: 32, 3: 48, 4: 64, 5: 79, 6: 95, 7: 111, 8: 127}
WAVES = range(6)
COLORS = (0, 64, 127)
BOUNDARIES = ((23, 24), (39, 40), (55, 56), (71, 72), (87, 88), (103, 104), (119, 120))


def band_idx(cc):
    return max(0, min(8, int(round(cc * 8 / 127.0))))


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
        for vcc in NEW_CCS:
            for wave in WAVES:
                wave_cc = sc(wave, 0, 5)
                for c in COLORS:
                    name = f"o{osc}ce_v{vcc}_w{wave}_c{c}"
                    if osc == 1:
                        p = D.patch({103: vcc, 46: wave_cc, 50: c})
                    else:
                        p = D.osc2_only({104: vcc, 61: wave_cc, 55: c})
                    D.add_take(takes, name, PHASE, p, sr=SR, dur=0.65, pre=0.3,
                               notes=[(0.0, 0.55, 48, 100)],
                               extra_meta={"osc": osc, "var_cc": vcc, "model_idx": band_idx(vcc),
                                           "band": "var2" if band_idx(vcc) == 1 else f"idx{band_idx(vcc)}",
                                           "osc_wave": wave, "wave_cc": wave_cc,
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
    print(f"border2: have={have} todo={len(todo)}", flush=True)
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
        return {"name": name, "osc": osc, "varCC": cc, "bandIdx": band_idx(cc), "wave": wave, "colorCC": c,
                "f0Hz": round(f, 1), "rmsDb": round(A.db(A.rms(x)), 2),
                "centroidHz": round(A.centroid(d, 0.15, 0.55), 0),
                "h2relDb": rel[1], "h3relDb": rel[2], "pwmPct": pwm,
                "stereoCorr": round(m["stereoCorr"], 4)}

    rows = []
    for osc in (1, 2):
        for vcc in NEW_CCS:
            for wave in WAVES:
                for c in COLORS:
                    nm = f"o{osc}ce_v{vcc}_w{wave}_c{c}"
                    if nm in names:
                        rows.append(row(nm, osc, vcc, wave, c))
    refs = {}
    for osc in (1, 2):
        for idx in range(1, 9):
            for wave in WAVES:
                for c in COLORS:
                    nm = f"o{osc}cd_i{idx}_w{wave}_c{c}"
                    if nm in names:
                        refs[(osc, idx, wave, c)] = row(nm, osc, REF_CC[idx], wave, c)
    cmps = []
    for r in rows:
        ref = refs.get((r["osc"], r["bandIdx"], r["wave"], r["colorCC"]))
        if ref is None:
            continue
        cmps.append({"name": r["name"], "osc": r["osc"], "bandIdx": r["bandIdx"], "varCC": r["varCC"],
                     "wave": r["wave"], "colorCC": r["colorCC"],
                     "centroidHz": r["centroidHz"], "refCentroidHz": ref["centroidHz"],
                     "dCentHz": round(abs(r["centroidHz"] - ref["centroidHz"]), 0),
                     "rmsDb": r["rmsDb"], "refRmsDb": ref["rmsDb"],
                     "dRmsDb": round(abs(r["rmsDb"] - ref["rmsDb"]), 2),
                     "f0Hz": r["f0Hz"], "refF0Hz": ref["f0Hz"], "dF0Hz": round(abs(r["f0Hz"] - ref["f0Hz"]), 1),
                     "h2relDb": r["h2relDb"], "refH2relDb": ref["h2relDb"],
                     "pwmPct": r["pwmPct"], "refPwmPct": ref["pwmPct"]})
    # per-CC summary vs its band centre reference
    cc_summary = []
    for vcc in NEW_CCS:
        cr = [c for c in cmps if c["varCC"] == vcc]
        cr04 = [c for c in cr if c["wave"] in (0, 1, 2, 3, 4)]
        cc_summary.append({"varCC": vcc, "bandIdx": band_idx(vcc), "refCC": REF_CC[band_idx(vcc)], "n": len(cr),
                           "dCentMaxHz": max(c["dCentHz"] for c in cr),
                           "dCentMeanHz": round(sum(c["dCentHz"] for c in cr) / len(cr), 1),
                           "dRmsMaxDb": max(c["dRmsDb"] for c in cr),
                           "dRmsMaxW04Db": max(c["dRmsMax"] if False else c["dRmsDb"] for c in cr04),
                           "dRmsMeanDb": round(sum(c["dRmsDb"] for c in cr) / len(cr), 3),
                           "dF0MaxHz": max(c["dF0Hz"] for c in cr),
                           "pwmMaxDiffPct": max((abs(c["pwmPct"] - c["refPwmPct"]) for c in cr
                                                 if c["pwmPct"] is not None and c["refPwmPct"] is not None), default=None)})
    # per-band summary (all CCs of the band)
    band_summary = []
    for idx in range(2, 9):
        cr = [c for c in cmps if c["bandIdx"] == idx]
        cr04 = [c for c in cr if c["wave"] in (0, 1, 2, 3, 4)]
        band_summary.append({"bandIdx": idx, "refCC": REF_CC[idx], "ccs": [v for v in NEW_CCS if band_idx(v) == idx],
                             "n": len(cr),
                             "dCentMaxHz": max(c["dCentHz"] for c in cr),
                             "dCentMeanHz": round(sum(c["dCentHz"] for c in cr) / len(cr), 1),
                             "dRmsMaxDb": max(c["dRmsDb"] for c in cr),
                             "dRmsMaxW04Db": max(c["dRmsDb"] for c in cr04),
                             "dF0MaxHz": max(c["dF0Hz"] for c in cr),
                             "pwmMaxDiffPct": max((abs(c["pwmPct"] - c["refPwmPct"]) for c in cr
                                                   if c["pwmPct"] is not None and c["refPwmPct"] is not None), default=None)})

    # boundary checks: lo (upper edge of idx k) vs hi (lower edge of idx k+1)
    def get_row(osc, cc, wave, c):
        if cc in NEW_CCS:
            return next((r for r in rows if r["osc"] == osc and r["varCC"] == cc and r["wave"] == wave
                         and r["colorCC"] == c), None)
        if cc == 23:
            nm = f"o{osc}cb_v23_w{wave}_c{c}"
            if nm in names:
                return row(nm, osc, 23, wave, c)
        return None

    boundary_checks = []
    for lo, hi in BOUNDARIES:
        i_lo, i_hi = band_idx(lo), band_idx(hi)
        pts = []
        for osc in (1, 2):
            for wave in WAVES:
                for c in COLORS:
                    rlo = get_row(osc, lo, wave, c)
                    rhi = get_row(osc, hi, wave, c)
                    rfl = refs.get((osc, i_lo, wave, c))
                    rfh = refs.get((osc, i_hi, wave, c))
                    if not (rlo and rhi and rfl and rfh):
                        continue
                    dlo_l = abs(rlo["centroidHz"] - rfl["centroidHz"])
                    dlo_h = abs(rlo["centroidHz"] - rfh["centroidHz"])
                    dhi_h = abs(rhi["centroidHz"] - rfh["centroidHz"])
                    dhi_l = abs(rhi["centroidHz"] - rfl["centroidHz"])
                    pts.append({"osc": osc, "wave": wave, "colorCC": c,
                                "loCentHz": rlo["centroidHz"], "hiCentHz": rhi["centroidHz"],
                                "refLoCentHz": rfl["centroidHz"], "refHiCentHz": rfh["centroidHz"],
                                "loToOwnHz": round(dlo_l, 0), "loToNextHz": round(dlo_h, 0),
                                "hiToOwnHz": round(dhi_h, 0), "hiToPrevHz": round(dhi_l, 0),
                                "loOwnBetter": bool(dlo_l < dlo_h), "hiOwnBetter": bool(dhi_h < dhi_l)})
        if not pts:
            continue
        boundary_checks.append({
            "loCC": lo, "hiCC": hi, "idxLo": i_lo, "idxHi": i_hi, "n": len(pts),
            "loOwnBetter": sum(1 for p in pts if p["loOwnBetter"]),
            "hiOwnBetter": sum(1 for p in pts if p["hiOwnBetter"]),
            "loToOwnMeanHz": round(sum(p["loToOwnHz"] for p in pts) / len(pts), 1),
            "loToOwnMaxHz": max(p["loToOwnHz"] for p in pts),
            "hiToOwnMeanHz": round(sum(p["hiToOwnHz"] for p in pts) / len(pts), 1),
            "hiToOwnMaxHz": max(p["hiToOwnHz"] for p in pts),
            "loHiDistMeanHz": round(sum(abs(p["loCentHz"] - p["hiCentHz"]) for p in pts) / len(pts), 1),
            "refLoHiDistMeanHz": round(sum(abs(p["refLoCentHz"] - p["refHiCentHz"]) for p in pts) / len(pts), 1),
            "loHiDistMinHz": min(abs(p["loCentHz"] - p["hiCentHz"]) for p in pts),
            "refLoHiDistMinHz": min(abs(p["refLoCentHz"] - p["refHiCentHz"]) for p in pts),
        })

    # wave distinctness at each tested CC and Color: spread across the 6 waves
    all_by_key = {(r["osc"], r["varCC"], r["wave"], r["colorCC"]): r for r in rows}
    for k, r in refs.items():
        all_by_key.setdefault((r["osc"], r["varCC"], r["wave"], r["colorCC"]), r)
    wave_distinct = []
    for vcc in list(NEW_CCS) + [REF_CC[i] for i in range(2, 9)]:
        for c in COLORS:
            for osc in (1, 2):
                cs = [all_by_key[(osc, vcc, w, c)]["centroidHz"] for w in WAVES
                      if (osc, vcc, w, c) in all_by_key]
                if len(cs) == 6:
                    wave_distinct.append({"varCC": vcc, "bandIdx": band_idx(vcc), "colorCC": c, "osc": osc,
                                          "waveCentMinHz": min(cs), "waveCentMaxHz": max(cs)})
    out = {"tables": {"border2_rows": rows, "border2_vs_ref": cmps, "border2_cc_summary": cc_summary,
                      "border2_band_summary": band_summary, "border2_boundary_checks": boundary_checks,
                      "border2_wave_distinct": wave_distinct},
           "counts": {"takes": len(rows), "expected": len(NEW_CCS) * 6 * 3 * 2,
                      "ok": sum(1 for r in rows if A.rs(r["name"]).get("ok")),
                      "nanInf": sum(1 for r in rows if (A.rs(r["name"])["metrics"].get("nanInfCount") or 0) != 0)}}
    (STATE / "analysis_dense_border2.json").write_text(json.dumps(out, indent=1), encoding="utf-8")

    def md_table(title, rows_, cols):
        s = f"### {title}\n\n| " + " | ".join(cols) + " |\n|" + "---|" * len(cols) + "\n"
        for r in rows_:
            s += "| " + " | ".join(str(r[c]) for c in cols) + " |\n"
        return s + "\n"

    md = ""
    md += md_table("border2_rows", rows, ["name", "osc", "varCC", "bandIdx", "wave", "colorCC", "f0Hz",
                                          "rmsDb", "centroidHz", "h2relDb", "h3relDb", "pwmPct", "stereoCorr"])
    md += md_table("border2_vs_ref", cmps, ["name", "osc", "bandIdx", "varCC", "wave", "colorCC", "centroidHz",
                                            "refCentroidHz", "dCentHz", "rmsDb", "refRmsDb", "dRmsDb", "f0Hz",
                                            "refF0Hz", "dF0Hz", "h2relDb", "refH2relDb", "pwmPct", "refPwmPct"])
    md += md_table("border2_cc_summary", cc_summary, ["varCC", "bandIdx", "refCC", "n", "dCentMaxHz", "dCentMeanHz",
                                                      "dRmsMaxDb", "dRmsMaxW04Db", "dRmsMeanDb", "dF0MaxHz", "pwmMaxDiffPct"])
    md += md_table("border2_band_summary", band_summary, ["bandIdx", "refCC", "ccs", "n", "dCentMaxHz",
                                                          "dCentMeanHz", "dRmsMaxDb", "dRmsMaxW04Db", "dF0MaxHz",
                                                          "pwmMaxDiffPct"])
    md += md_table("border2_boundary_checks", boundary_checks, ["loCC", "hiCC", "idxLo", "idxHi", "n",
                                                                "loOwnBetter", "hiOwnBetter", "loToOwnMeanHz",
                                                                "loToOwnMaxHz", "hiToOwnMeanHz", "hiToOwnMaxHz",
                                                                "loHiDistMeanHz", "refLoHiDistMeanHz",
                                                                "loHiDistMinHz", "refLoHiDistMinHz"])
    md += md_table("border2_wave_distinct", wave_distinct, ["varCC", "bandIdx", "colorCC", "osc",
                                                            "waveCentMinHz", "waveCentMaxHz"])
    (STATE / "tables_dense_border2.md").write_text(md, encoding="utf-8")
    print("counts", out["counts"])
    print("cc_summary:")
    for s in cc_summary:
        print(" ", s)
    print("band_summary:")
    for s in band_summary:
        print(" ", s)
    print("boundary_checks:")
    for s in boundary_checks:
        print(" ", s)
    return out


if __name__ == "__main__":
    if "capture" in sys.argv:
        capture()
    if "analyze" in sys.argv:
        analyze()
