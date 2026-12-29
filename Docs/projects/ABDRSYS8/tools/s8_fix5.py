#!/usr/bin/env python3
"""Fine sweep of OSC1/OSC2 Variation CC (0..40 step 1) to locate variation band boundaries."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402


def fix5_takes():
    takes = []
    ph = "01_oscillators"
    for cc in range(0, 41):
        D.add_take(takes, f"f5_var1_{cc}", ph, D.patch({103: cc, 46: 0}), sr=96000, dur=0.6, pre=0.3,
                   notes=[(0.0, 0.5, 48, 100)])
    for cc in range(0, 41):
        D.add_take(takes, f"f5_var2_{cc}", ph, D.osc2_only({104: cc, 61: 0}), sr=96000, dur=0.6, pre=0.3,
                   notes=[(0.0, 0.5, 48, 100)])
    return takes


if __name__ == "__main__":
    D.run_and_store(fix5_takes(), L.CAP / "01_oscillators", "01_oscillators_f5",
                    L.CAP / "_state", chunk=45, plugin=L.PLUGIN_VST2)
