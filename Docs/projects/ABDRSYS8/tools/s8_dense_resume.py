#!/usr/bin/env python3
"""Resume runner for s8_dense.py (f6 dense Color sweep).

Chunk b00 (60 takes) rendered, then REAPER launches for b01..b08 exited at once with
an empty log (a REAPER process from the previous launch was still alive). This
runner keeps the 60 finished WAVs, re-measures them from disk, and renders the
remaining takes in batches of 30, cleaning up any REAPER process spawned by each
batch before launching the next one. It writes the same state files as
D.run_and_store (01_oscillators_f6_takes.json / _results.json).
"""
from __future__ import annotations
import json
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402
import s8_dense as X  # noqa: E402

CAP = L.CAP
PHASE_DIR = CAP / "01_oscillators"
STATE = CAP / "_state"
RAW_ROOT = CAP / "_raw"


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
    after = reaper_pids() - before
    for pid in after:
        subprocess.run(["taskkill", "/F", "/PID", str(pid)], capture_output=True, text=True)


def measure(tk, wav):
    w = L.read_wav(wav)
    m = L.metrics(w)
    return {"name": tk["name"], "phase": tk["phase"], "ok": m["nanInfCount"] == 0, "wav": str(wav),
            "sr": w["sr"], "bits": w["bits"], "ch": w["ch"], "frames": w["n"],
            "sha256": L.sha256_file(wav), "metrics": m, "rmsDb": m["rmsMono"], "peakDb": m["peakDb"]}


def main():
    takes = X.dense_takes()
    results = {}
    have = []
    todo = []
    for tk in takes:
        out = PHASE_DIR / (tk["name"] + ".wav")
        if out.exists():
            try:
                results[tk["name"]] = measure(tk, out)
                have.append(tk)
            except Exception:
                todo.append(tk)
        else:
            todo.append(tk)
    print(f"resume: have={len(have)} todo={len(todo)}", flush=True)

    def save():
        meta = [{"name": t["name"], "phase": t["phase"], "dur": t["dur"], "pre": t["pre"], "sr": t["sr"],
                 "notes": t["notes"], "ccs": t["ccs"], "bend": t["bend"], "at": t["at"], "pc": t["pc"],
                 "chan": t["chan"], "plugin": t["plugin"], "meta": t["meta"],
                 "base": t["base"], "variation": t["variation"], "cc_state": t["cc_state"]} for t in takes]
        STATE.mkdir(parents=True, exist_ok=True)
        (STATE / "01_oscillators_f6_takes.json").write_text(json.dumps(meta), encoding="utf-8")
        res = [results.get(t["name"], {"name": t["name"], "phase": t["phase"], "ok": False,
                                       "error": "missing raw"}) for t in takes]
        (STATE / "01_oscillators_f6_results.json").write_text(json.dumps(res), encoding="utf-8")

    batch = 30
    t0 = time.time()
    for bi in range(0, len(todo), batch):
        part = todo[bi:bi + batch]
        tag = f"01_oscillators_f6_r{bi // batch:02d}"
        rawdir = RAW_ROOT / tag
        before = reaper_pids()
        res, info = L.run_batch(part, rawdir, plugin=L.PLUGIN_VST2, log_tag=tag, reuse=True, timeout=600)
        time.sleep(1.5)
        kill_new(before)
        if not info["done"]:
            print(f"  batch {tag} NOT DONE; retrying once", flush=True)
            time.sleep(3.0)
            before = reaper_pids()
            res, info = L.run_batch(part, rawdir, plugin=L.PLUGIN_VST2, log_tag=tag, reuse=True, timeout=600)
            time.sleep(1.5)
            kill_new(before)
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
        save()
        nok = sum(1 for t in takes if results.get(t["name"], {}).get("ok"))
        print(f"[{tag}] done {bi + len(part)}/{len(todo)} ok_total={nok}/{len(takes)} elapsed={time.time() - t0:.0f}s", flush=True)
    save()
    nok = sum(1 for t in takes if results.get(t["name"], {}).get("ok"))
    print(f"COMPLETE ok={nok}/{len(takes)}", flush=True)


if __name__ == "__main__":
    main()
