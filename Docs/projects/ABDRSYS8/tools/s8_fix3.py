#!/usr/bin/env python3
"""Re-renders with better excitation windows for Phase 3 (long attack/decay gates,
filter release with slow amp release, filter-depth LFO at higher cutoff, low LFO rates)."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

ENV9 = [0, 16, 32, 48, 64, 80, 96, 112, 127]
P5 = [0, 32, 64, 96, 127]
SR = 96000


def fix3_takes():
    takes = []
    ph = "03_envelopes_lfo"

    def add(name, p, *, dur, gate, notes=None, note=48):
        if notes is None:
            notes = [(0.0, gate, note, 100)]
        D.add_take(takes, name, ph, p, sr=SR, dur=dur, pre=0.3, notes=notes)

    for v in ENV9:
        add(f"f3_amp_a_{v}", D.patch({89: v, 90: 0, 96: 127, 97: 0}), dur=3.2, gate=2.5)
    for v in ENV9:
        add(f"f3_amp_d_{v}", D.patch({89: 0, 90: v, 96: 0, 97: 0}), dur=4.2, gate=3.6)
    fbase = {**D.INIT, **{3: 30, 9: 50, 81: 105}}
    for v in ENV9:
        # slow amp release (CC97=127) keeps signal audible while the filter env releases
        add(f"f3_fenv_r_{v}", {**fbase, 83: 0, 84: 0, 85: 127, 86: v, 97: 127},
            note=36, dur=3.6, gate=0.3)
    for v in P5:
        add(f"f3_ldep_filter_{v}", D.patch({28: v, 29: 80, 35: 0, 3: 70, 9: 50}), dur=1.8, gate=1.65)
    for cc in (0, 16, 32, 40):
        add(f"f3_lfo_rate_v1_{cc}", D.patch({14: 0, 30: 127, 29: cc, 35: 0, 26: 64}),
            dur=14.0, gate=13.8)
    return takes


if __name__ == "__main__":
    D.run_and_store(fix3_takes(), L.CAP / "03_envelopes_lfo", "03_envelopes_lfo_f3",
                    L.CAP / "_state", chunk=40, plugin=L.PLUGIN_VST2)
