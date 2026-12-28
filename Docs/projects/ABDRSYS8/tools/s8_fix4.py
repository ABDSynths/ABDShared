#!/usr/bin/env python3
"""Re-renders Phase 4 effect type sweeps with linearly scaled choice CCs
(CC70 Effects Type, CC72 Delay/Chorus Type, CC73 Reverb Type: 0..5 -> 0,25,51,76,102,127)."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

sc = D.sc
SR = 96000


def fix4_takes():
    takes = []
    ph = "04_effects"

    def add(name, p, *, dur=0.7, gate=0.55, pre=0.3, pre_wet=3.0):
        D.add_take(takes, name, ph, p, sr=SR, dur=dur, pre=pre, pre_wet=pre_wet,
                   notes=[(0.0, gate, 36, 100)])

    for ty in range(6):
        for tone in (32, 64, 96):
            for depth in (64, 127):
                add(f"f4_fx_{ty}_t{tone}_d{depth}", D.patch({70: sc(ty, 0, 5), 71: tone, 12: depth}))
    for ty in range(6):
        for tm in (0, 32, 64, 96, 127):
            add(f"f4_dch_{ty}_t{tm}", D.patch({72: sc(ty, 0, 5), 13: tm, 94: 127, 91: 0, 12: 0}),
                dur=1.5, gate=0.2, pre_wet=1.5)
    for ty in range(6):
        for tm in (0, 64, 127):
            add(f"f4_rev_{ty}_t{tm}", D.patch({73: sc(ty, 0, 5), 74: tm, 91: 127, 94: 0, 12: 0}),
                dur=3.0, gate=0.15, pre_wet=3.0)
    return takes


if __name__ == "__main__":
    D.run_and_store(fix4_takes(), L.CAP / "04_effects", "04_effects_f4",
                    L.CAP / "_state", chunk=40, plugin=L.PLUGIN_VST2)
