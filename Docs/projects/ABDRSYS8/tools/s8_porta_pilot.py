#!/usr/bin/env python3
"""Pilot: clean portamento measurement. Fresh plugin instance per take (reuse=False),
note1 C3 settles first, note2 G3 arrives at t0_leg, then hold until target is reached.
Prints f0 track. Output goes to TEMP only (not the corpus)."""
from __future__ import annotations
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

OUT = Path(os.environ.get("TEMP", r"C:\Users\ajaba\AppData\Local\Temp")) / "s8_pilot_porta"


def mk():
    takes = []
    for v, dur, leg in ((96, 20.0, 2.5), (112, 35.0, 2.5), (127, 55.0, 2.5)):
        p = D.patch({119: D.sc(1, 0, 2), 5: v})
        notes = [(0.0, leg + 0.25, 48, 100), (leg, dur - 0.05, 55, 100)]
        tk = L.mk_take(f"pilot_porta_{v}", "pilot", dur=dur, pre=0.5, sr=96000, base=p,
                       notes=notes, plugin="vst2")
        takes.append(tk)
    # single-note control: does the first note glide on a fresh instance?
    p = D.patch({119: D.sc(1, 0, 2), 5: 127})
    tk = L.mk_take("pilot_one_127", "pilot", dur=6.0, pre=0.5, sr=96000, base=p,
                   notes=[(0.0, 5.9, 48, 100)], plugin="vst2")
    takes.append(tk)
    return takes


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for tk in mk():
        raw = OUT / "raw"
        res, info = L.run_batch([tk], raw, plugin=L.PLUGIN_VST2, log_tag=f"s8_porta_{tk['name']}",
                                reuse=False, timeout=600)
        p = res.get(tk["name"])
        if not p:
            print(tk["name"], "FAILED", info["done"], info["missing"])
            continue
        out = OUT / (tk["name"] + ".wav")
        L.trim_raw(p, out, tk["pre"], tk["sr"], tk["dur"])
        print("rendered", out, out.stat().st_size)
