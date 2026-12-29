#!/usr/bin/env python3
"""Dense Color sweep (CC50 OSC1 / CC55 OSC2, 9 points) for the OSC Variation bands
of the Phase 1 grid (MEASUREMENTS §3.3 / §11.1):
- model indices 1..8 (CC103/CC104 bands; idx = round(CC*8/127))
- first run (f6, 2026-12-29): indices 1, 2, 4, 6, 7 = 540 takes
- completed 2026-12-29: indices 3, 5, 8 added (CC 48, 80, 127) = +324 takes
6 waves x 9 colors x 8 indices x 2 oscillators (OSC1 via CC103/CC46/CC50,
OSC2 alone via CC104/CC61/CC55) = 864 takes, C3, vel 100, 96 kHz, 0.65 s.
Names: o1cd_i{idx}_w{wave}_c{colorcc} / o2cd_i{idx}_w{wave}_c{colorcc}.
"""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

sc = D.sc
COL9 = [0, 16, 32, 48, 64, 80, 96, 112, 127]
IDX = [1, 2, 3, 4, 5, 6, 7, 8]
SR = 96000


def dense_takes():
    takes = []
    ph = "01_oscillators"
    for osc in (1, 2):
        for idx in IDX:
            var_cc = sc(idx, 0, 8)
            for wave in range(6):
                wave_cc = sc(wave, 0, 5)
                for c in COL9:
                    name = f"o{osc}cd_i{idx}_w{wave}_c{c}"
                    if osc == 1:
                        p = D.patch({103: var_cc, 46: wave_cc, 50: c})
                    else:
                        p = D.osc2_only({104: var_cc, 61: wave_cc, 55: c})
                    D.add_take(takes, name, ph, p, sr=SR, dur=0.65, pre=0.3,
                               notes=[(0.0, 0.55, 48, 100)],
                               extra_meta={"osc": osc, "model_idx": idx,
                                           "band": "var2" if idx == 1 else f"idx{idx}",
                                           "var_cc": var_cc, "osc_wave": wave,
                                           "wave_cc": wave_cc, "color_cc": c,
                                           "note": 48, "vel": 100})
    return takes


if __name__ == "__main__":
    D.run_and_store(dense_takes(), L.CAP / "01_oscillators", "01_oscillators_f6",
                    L.CAP / "_state", chunk=60, plugin=L.PLUGIN_VST2)
