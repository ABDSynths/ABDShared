#!/usr/bin/env python3
"""Long takes (6-30 s) for the Phase 3 cells that were capped in the earlier windows:
Amp Attack/Decay/Release >= 96 (and Release 80), Filter Release >= 96, LFO Fade 96/112/127.
96 kHz, prefix f3l_; analysis in s8_analyze.py analyze3() (tables long_*)."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

SR = 96000


def long3_takes():
    takes = []
    ph = "03_envelopes_lfo"

    def add(name, p, *, dur, gate, notes=None, note=48):
        if notes is None:
            notes = [(0.0, gate, note, 100)]
        D.add_take(takes, name, ph, p, sr=SR, dur=dur, pre=0.3, notes=notes)

    # Amp attack >= 96: gate 9.5 s (earlier window 2.5 s capped at 96/112)
    for v in (96, 112, 127):
        add(f"f3l_amp_a_{v}", D.patch({89: v, 90: 0, 96: 127, 97: 0}), dur=10.0, gate=9.5)
    # Amp decay >= 96: gate 20 s (earlier window 3.6 s; t40/t60 not reached)
    for v in (96, 112, 127):
        add(f"f3l_amp_d_{v}", D.patch({89: 0, 90: v, 96: 0, 97: 0}), dur=22.0, gate=20.0)
    # Amp release: gate 0.3 s, long tail (earlier tail 2.95 s capped from CC80)
    for v, dur in ((80, 8.0), (96, 16.0), (112, 24.0), (127, 30.0)):
        add(f"f3l_amp_r_{v}", D.patch({89: 0, 90: 0, 96: 127, 97: v}), dur=dur, gate=0.3)
    # Filter env: attack >= 96 (gate 8 s), decay 64..127 (gate 8 s),
    # release >= 96 with slow amp release (CC97=127 keeps it audible, tail 14 s)
    fbase = {**D.INIT, **{3: 30, 9: 50, 81: 105}}
    for v in (96, 112, 127):
        add(f"f3l_fenv_a_{v}", {**fbase, 83: v, 84: 0, 85: 127, 86: 0},
            note=36, dur=9.0, gate=8.0)
    for v in (64, 80, 96, 112, 127):
        add(f"f3l_fenv_d_{v}", {**fbase, 83: 0, 84: v, 85: 0, 86: 0},
            note=36, dur=9.0, gate=8.0)
    for v in (96, 112, 127):
        add(f"f3l_fenv_r_{v}", {**fbase, 83: 0, 84: 0, 85: 127, 86: v, 97: 127},
            note=36, dur=14.0, gate=0.3)
    # Pitch env: attack 64/96/127 (gate 10 s) and decay 64/96/127 (gate 12 s)
    for v in (64, 96, 127):
        add(f"f3l_penv_a_{v}", D.patch({22: 127, 23: v, 24: 64}), dur=11.0, gate=10.0)
    for v in (64, 96, 127):
        add(f"f3l_penv_d_{v}", D.patch({22: 127, 23: 0, 24: v}), dur=13.0, gate=12.0)
    # LFO fade 96 (control) / 112 / 127: gate 13.8 s (earlier window 2.8 s capped at 112/127)
    for v in (96, 112, 127):
        add(f"f3l_lfo_fade_{v}", D.patch({30: 127, 29: 64, 27: v, 35: 0}), dur=14.0, gate=13.8)
    return takes


if __name__ == "__main__":
    D.run_and_store(long3_takes(), L.CAP / "03_envelopes_lfo", "03_envelopes_lfo_f3l",
                    L.CAP / "_state", chunk=20, plugin=L.PLUGIN_VST2)
