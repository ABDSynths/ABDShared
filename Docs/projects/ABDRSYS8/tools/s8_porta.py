#!/usr/bin/env python3
"""Clean long Portamento takes for CC5 >= 96 (96/112/127), 96 kHz, 32-bit float.

Patch: Init mono (CC119 = sc(1,0,2) = 64), CC5 = v, LPF open, Amp ADSR 0/0/127/0.
Each take runs in a FRESH plugin instance (reuse=False). The plugin glides on the very
first note from its internal default pitch (~70 Hz on a fresh instance, measured in
tools/s8_porta_pilot.py), so the take is primed:
  note 1: C3 (48, vel 100) on at 0 s, off at 2.75 s (settles at 130.8 Hz by ~2.0-2.8 s)
  note 2: G3 (55, vel 100) on at 2.5 s (legato onset), held to the end of the take
Durations 12/16/20 s (glide to 196.0 Hz completes in ~2.5 s after legato; the tail
shows the settled pitch). Names: f3p_porta_{96,112,127}.
"""
from __future__ import annotations
import json
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

SR = 96000
LEG = 2.5
DUR = {96: 12.0, 112: 16.0, 127: 20.0}
PHASE = "03_envelopes_lfo"
PID = "03_envelopes_lfo_f3p"


def porta_takes():
    takes = []
    for v, dur in DUR.items():
        p = D.patch({119: D.sc(1, 0, 2), 5: v})
        notes = [(0.0, LEG + 0.25, 48, 100), (LEG, dur - 0.05, 55, 100)]
        D.add_take(takes, f"f3p_porta_{v}", PHASE, p, sr=SR, dur=dur, pre=0.5, notes=notes,
                   extra_meta={"porta_cc": v, "note_from": 48, "note_to": 55, "vel": 100,
                               "gate1": LEG + 0.25, "legatoAt": LEG, "targetHz": 196.0,
                               "freshInstance": True})
    return takes


def main():
    cap = L.CAP
    phase_dir = cap / PHASE
    state_dir = cap / "_state"
    raw_root = cap / "_raw"
    takes = porta_takes()
    results = []
    t0 = time.time()
    for tk in takes:
        rawdir = raw_root / f"{PID}_{tk['name']}"
        res, info = L.run_batch([tk], rawdir, plugin=L.PLUGIN_VST2, log_tag=f"{PID}_{tk['name']}",
                                reuse=False, timeout=600)
        p = res.get(tk["name"])
        if p is None:
            results.append({"name": tk["name"], "phase": tk["phase"], "ok": False, "error": "missing raw"})
            continue
        out = phase_dir / (tk["name"] + ".wav")
        L.trim_raw(p, out, tk["pre"], tk["sr"], tk["dur"])
        w = L.read_wav(out)
        m = L.metrics(w)
        results.append({"name": tk["name"], "phase": tk["phase"], "ok": m["nanInfCount"] == 0,
                        "wav": str(out), "sr": w["sr"], "bits": w["bits"], "ch": w["ch"], "frames": w["n"],
                        "sha256": L.sha256_file(out), "metrics": m, "rmsDb": m["rmsMono"], "peakDb": m["peakDb"]})
        for f in rawdir.glob("*.wav"):
            try:
                f.unlink()
            except Exception:
                pass
        print(f"[{PID}] {tk['name']} ok={results[-1]['ok']} {time.time() - t0:.0f}s", flush=True)
    meta = [{"name": t["name"], "phase": t["phase"], "dur": t["dur"], "pre": t["pre"], "sr": t["sr"],
             "notes": t["notes"], "ccs": t["ccs"], "bend": t["bend"], "at": t["at"], "pc": t["pc"],
             "chan": t["chan"], "plugin": t["plugin"], "meta": t["meta"],
             "base": t["base"], "variation": t["variation"], "cc_state": t["cc_state"]} for t in takes]
    state_dir.mkdir(parents=True, exist_ok=True)
    (state_dir / f"{PID}_takes.json").write_text(json.dumps(meta), encoding="utf-8")
    (state_dir / f"{PID}_results.json").write_text(json.dumps(results), encoding="utf-8")
    print(f"[{PID}] COMPLETE ok={sum(1 for r in results if r.get('ok'))}/{len(results)} elapsed={time.time() - t0:.0f}s")


if __name__ == "__main__":
    main()
