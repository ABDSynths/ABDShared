#!/usr/bin/env python3
"""Border CC 7/8 of OSC variation CC103/CC104 (variation 1 -> variation 2).

Measures CC 7 (new, 36 takes: 2 osc x 6 waves x Color {0,64,127}) with the same recipe
as the f6b border takes; CC 8 already exists in the corpus (o{1,2}cb_v8_*, 36 takes).
Compares CC 7 vs CC 8 and each side against its own band reference:
- CC 7 (variation 1) vs o1col_v1_w{w}_c{c} (OSC1, all colors) and o2_v1_w{w} (OSC2, Color 0);
- CC 8 (variation 2, model index 1) vs o{1,2}cd_i1_w{w}_c{c} (CC 16).

Usage: S8_INSTANCE=f6 python s8_border78.py capture analyze
Writes _state/01_oscillators_f6d_{takes,results}.json, _state/analysis_border78.json,
_state/tables_border78.md; WAVs in _captures/SYSTEM-8/01_oscillators/o{1,2}cb_v7_w*_c*.wav.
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
PHASE_ID = "01_oscillators_f6d"
PHASE_DIR = L.CAP / PHASE
STATE = L.CAP / "_state"
RAW_ROOT = L.CAP / "_raw"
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


def takes78():
    takes = []
    sc = D.sc
    for osc in (1, 2):
        for wave in WAVES:
            wave_cc = sc(wave, 0, 5)
            for c in COLORS:
                nm = f"o{osc}cb_v7_w{wave}_c{c}"
                if osc == 1:
                    p = D.patch({103: 7, 46: wave_cc, 50: c})
                else:
                    p = D.osc2_only({104: 7, 61: wave_cc, 55: c})
                D.add_take(takes, nm, PHASE, p, sr=SR, dur=0.65, pre=0.3,
                           notes=[(0.0, 0.55, 48, 100)],
                           extra_meta={"osc": osc, "var_cc": 7, "model_idx": 0,
                                       "band": "var1", "osc_wave": wave, "wave_cc": wave_cc,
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
    takes = takes78()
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
    print(f"border78: total={len(takes)} have={have} todo={len(todo)}", flush=True)
    batch = 18
    t0 = time.time()
    for bi in range(0, len(todo), batch):
        part = todo[bi:bi + batch]
        tag = f"{PHASE_ID}_r{bi // batch:02d}"
        rawdir = RAW_ROOT / tag
        for attempt in range(3):
            before = reaper_pids()
            res, info = L.run_batch(part, rawdir, plugin=L.PLUGIN_VST2, log_tag=tag, reuse=True, timeout=600)
            time.sleep(1.5)
            kill_new(before)
            if info["done"] and len(res) == len(part):
                break
            print(f"  batch {tag} incomplete (attempt {attempt + 1}) done={info['done']} res={len(res)}", flush=True)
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
        print(f"[{tag}] done {bi + len(part)}/{len(todo)} ok_total={nok}/{len(takes)} elapsed={time.time() - t0:.0f}s",
              flush=True)
    save(takes, results)
    nok = sum(1 for t in takes if results.get(t["name"], {}).get("ok"))
    print(f"COMPLETE ok={nok}/{len(takes)}", flush=True)


def analyze():
    import numpy as np
    import s8_analyze as A
    names = set(A._results().keys())

    def row(name, wave=None):
        d = A.load(name)
        x = A.seg(d, 0.15, 0.55)
        f = A.f0_ac(x, d["sr"])
        h = A.harm_db(x, d["sr"], f, 6)
        h1 = h[0]
        rel = [round(v - h1, 2) if (v is not None and h1 is not None) else None for v in h]
        pwm = None
        if wave in (1, 4) and h[0] is not None and h[1] is not None:
            ratio = 10 ** ((h[1] - h[0]) / 20.0)
            if ratio <= 4.0:
                pwm = round(100.0 * math.acos(min(1.0, ratio / 4.0)) / math.pi, 1)
        return {"name": name, "f0Hz": round(f, 1), "rmsDb": round(A.db(A.rms(x)), 2),
                "centroidHz": round(A.centroid(d, 0.15, 0.55), 0),
                "h2relDb": rel[1], "h3relDb": rel[2], "pwmPct": pwm}

    def get_row(osc, cc, wave, c):
        if cc == 7:
            return row(f"o{osc}cb_v7_w{wave}_c{c}", wave)
        if cc == 8:
            ref = border_rows.get((osc, 8, wave, c))
            return dict(ref) if ref else None
        if cc == 16:
            d = dense[(osc, 1, wave, c)]
            return {"name": d["name"], "f0Hz": d["f0Hz"], "rmsDb": d["rmsDb"],
                    "centroidHz": d["centroidHz"], "h2relDb": d["h2relDb"],
                    "h3relDb": d["h3relDb"], "pwmPct": d["pwmPct"]}
        return None

    ab = json.loads((STATE / "analysis_dense_border.json").read_text(encoding="utf-8"))["tables"]
    border_rows = {(r["osc"], r["varCC"], r["wave"], r["colorCC"]): r for r in ab["border_rows"]}
    ad = json.loads((STATE / "analysis_dense.json").read_text(encoding="utf-8"))["tables"]
    dense = {}
    for tab, osc in (("o1_color_dense", 1), ("o2_color_dense", 2)):
        for r in ad.get(tab, []):
            dense[(osc, r["idx"], r["wave"], r["colorCC"])] = r

    rows = []
    for osc in (1, 2):
        for cc in (7, 8):
            for wave in WAVES:
                for c in COLORS:
                    if cc == 7 and f"o{osc}cb_v7_w{wave}_c{c}" not in names:
                        continue
                    r = get_row(osc, cc, wave, c)
                    if not r:
                        continue
                    r = dict(r)
                    r.update({"osc": osc, "varCC": cc, "wave": wave, "colorCC": c})
                    rows.append(r)
    by_key = {(r["osc"], r["varCC"], r["wave"], r["colorCC"]): r for r in rows}

    # Jump CC7 -> CC8
    jumps = []
    for osc in (1, 2):
        for wave in WAVES:
            for c in COLORS:
                r7 = by_key.get((osc, 7, wave, c))
                r8 = by_key.get((osc, 8, wave, c))
                if not (r7 and r8):
                    continue
                jumps.append({
                    "osc": osc, "wave": wave, "colorCC": c,
                    "cent7Hz": r7["centroidHz"], "cent8Hz": r8["centroidHz"],
                    "dCentHz": round(r8["centroidHz"] - r7["centroidHz"], 0),
                    "absDCentHz": round(abs(r8["centroidHz"] - r7["centroidHz"]), 0),
                    "rms7Db": r7["rmsDb"], "rms8Db": r8["rmsDb"],
                    "dRmsDb": round(r8["rmsDb"] - r7["rmsDb"], 2),
                    "pwm7": r7["pwmPct"], "pwm8": r8["pwmPct"],
                    "dPwm": (round(r8["pwmPct"] - r7["pwmPct"], 1)
                             if (r7["pwmPct"] is not None and r8["pwmPct"] is not None) else None)})

    # Ownership: CC7 vs var1 ref, CC8 vs var2 ref (CC16 idx1); compare both sides to both refs when possible.
    def var1_ref(osc, wave, c):
        if osc == 1:
            nm = f"o1col_v1_w{wave}_c{c}"
            if nm in names:
                return row(nm, wave)
        elif c == 0:
            nm = f"o2_v1_w{wave}"
            if nm in names:
                return row(nm, wave)
        return None

    ownership = []
    for osc in (1, 2):
        for wave in WAVES:
            for c in COLORS:
                r7 = by_key.get((osc, 7, wave, c))
                r8 = by_key.get((osc, 8, wave, c))
                v1 = var1_ref(osc, wave, c)
                v2 = get_row(osc, 16, wave, c)
                if not (r7 and r8 and v2):
                    continue
                rec = {"osc": osc, "wave": wave, "colorCC": c,
                       "cent7Hz": r7["centroidHz"], "cent8Hz": r8["centroidHz"],
                       "centVar1Hz": v1["centroidHz"] if v1 else None,
                       "centVar2Hz": v2["centroidHz"],
                       "d7Var1Hz": round(abs(r7["centroidHz"] - v1["centroidHz"]), 0) if v1 else None,
                       "d7Var2Hz": round(abs(r7["centroidHz"] - v2["centroidHz"]), 0),
                       "d8Var1Hz": round(abs(r8["centroidHz"] - v1["centroidHz"]), 0) if v1 else None,
                       "d8Var2Hz": round(abs(r8["centroidHz"] - v2["centroidHz"]), 0),
                       "rms7Db": r7["rmsDb"], "rms8Db": r8["rmsDb"],
                       "rmsVar1Db": v1["rmsDb"] if v1 else None, "rmsVar2Db": v2["rmsDb"],
                       "pwm7": r7["pwmPct"], "pwm8": r8["pwmPct"],
                       "pwmVar1": v1["pwmPct"] if v1 else None, "pwmVar2": v2["pwmPct"]}
                if v1 is not None:
                    rec["cc7OwnVar1"] = bool(rec["d7Var1Hz"] < rec["d7Var2Hz"])
                    rec["cc8OwnVar2"] = bool(rec["d8Var2Hz"] < rec["d8Var1Hz"])
                ownership.append(rec)

    summary = []
    for osc in (1, 2):
        jr = [j for j in jumps if j["osc"] == osc]
        own = [o for o in ownership if o["osc"] == osc]
        own_v1 = [o for o in own if o.get("cc7OwnVar1") is not None]
        summary.append({
            "osc": osc, "n": len(jr),
            "jumpMeanHz": round(float(np.mean([j["absDCentHz"] for j in jr])), 0),
            "jumpMinHz": min(j["absDCentHz"] for j in jr),
            "jumpMaxHz": max(j["absDCentHz"] for j in jr),
            "cc8ToVar2MeanHz": round(float(np.mean([o["d8Var2Hz"] for o in own])), 0),
            "cc8ToVar2MaxHz": max(o["d8Var2Hz"] for o in own),
            "cc7ToVar1N": len(own_v1),
            "cc7ToVar1MeanHz": round(float(np.mean([o["d7Var1Hz"] for o in own_v1])), 0) if own_v1 else None,
            "cc7ToVar1MaxHz": max((o["d7Var1Hz"] for o in own_v1), default=None),
            "cc7OwnVar1Count": sum(1 for o in own_v1 if o["cc7OwnVar1"]),
            "cc8OwnVar2Count": sum(1 for o in own_v1 if o["cc8OwnVar2"]),
            "rmsJumpMeanDb": round(float(np.mean([abs(j["dRmsDb"]) for j in jr])), 2),
            "rmsJumpMaxDb": round(max(abs(j["dRmsDb"]) for j in jr), 2),
            "pwmJumpMaxPct": max((abs(j["dPwm"]) for j in jr if j["dPwm"] is not None), default=None)})

    out = {"tables": {"border78_rows": rows, "border78_jumps": jumps,
                      "border78_ownership": ownership, "border78_summary": summary},
           "counts": {"takes": len(rows), "expected": 72,
                      "ok": sum(1 for r in rows if A.rs(r["name"]).get("ok")),
                      "nanInf": sum(1 for r in rows if (A.rs(r["name"])["metrics"].get("nanInfCount") or 0) != 0)}}
    (STATE / "analysis_border78.json").write_text(json.dumps(out, indent=1), encoding="utf-8")

    def md_table(title, rows_, cols):
        s = f"### {title}\n\n| " + " | ".join(cols) + " |\n|" + "---|" * len(cols) + "\n"
        for r in rows_:
            s += "| " + " | ".join(str(r.get(c)) for c in cols) + " |\n"
        return s + "\n"

    md = "# CC 7/8 border of CC103/CC104 (variation 1 -> variation 2)\n\n"
    md += f"counts: {out['counts']}\n\n"
    md += md_table("border78_summary", summary, list(summary[0].keys()))
    md += md_table("border78_jumps", jumps, list(jumps[0].keys()))
    md += md_table("border78_ownership", ownership, list(ownership[0].keys()))
    md += md_table("border78_rows", rows, ["name", "osc", "varCC", "wave", "colorCC", "f0Hz",
                                           "rmsDb", "centroidHz", "h2relDb", "h3relDb", "pwmPct"])
    (STATE / "tables_border78.md").write_text(md, encoding="utf-8")
    print("counts", out["counts"])
    print("summary:")
    for s in summary:
        print(" ", s)
    print("jumps:")
    for j in jumps:
        print(" ", j)
    print("ownership:")
    for o in ownership:
        print(" ", o)
    return out


if __name__ == "__main__":
    if "capture" in sys.argv:
        capture()
    if "analyze" in sys.argv:
        analyze()
