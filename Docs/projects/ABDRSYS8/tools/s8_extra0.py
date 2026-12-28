#!/usr/bin/env python3
"""Extra phase-0 takes: determinism check and expression tests with the corrected Init patch."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402


def extra0_takes():
    takes = []
    ph = "00_extra"
    sr, dur, pre = 48000, 1.0, 0.4

    def t(name, p=None, **kw):
        D.add_take(takes, name, ph, p if p is not None else D.INIT, sr=sr, dur=dur, pre=pre,
                   notes=[(0.0, 0.8, 48, 100)], **kw)

    # repeatability: three identical renders of the same patch
    for i in (1, 2, 3):
        t(f"x_det_base{i}")
    # pitch bend with corrected Init (bend range 11 = model value; sens pitch/filter 255)
    t("x_bend_center", bend=[(0.0, 8192)])
    t("x_bend_up", bend=[(0.0, 16383)])
    t("x_bend_down", bend=[(0.0, 0)])
    for m in (0, 6, 11, 17, 23):
        t(f"x_bend_up_r{m}", D.patch({41: D.sc(m, 0, 23)}), bend=[(0.5, 16383)])
    # mod wheel with Mod Sens Pitch > 0 (CC80) and Mod Sens Filter > 0 (CC81)
    t("x_mod_sens0", D.patch({80: 0, 81: 0, 68: 127}), ccs=[(0.1, 1, 127)])
    t("x_mod_pitch127", D.patch({80: 127, 81: 0, 68: 127}), ccs=[(0.1, 1, 127)])
    t("x_mod_filter127", D.patch({80: 0, 81: 127, 68: 127, 3: 40}), ccs=[(0.1, 1, 127)])
    # stereo / FX sanity with corrected Init
    t("x_rev_default_init", D.patch({91: 127}))
    t("x_chorus_init", D.patch({94: 127}))
    # OSC variation CC103/CC104 scale discovery (Script.xml says model range 0..8, 4 perceptible models)
    for cc in list(range(0, 9)) + [16, 32, 48, 64, 80, 96, 112, 127]:
        t(f"v_osc1var_{cc}", D.patch({103: cc, 46: 0}))
    for cc in list(range(0, 9)) + [16, 32, 48, 64, 80, 96, 112, 127]:
        t(f"v_osc2var_{cc}", D.osc2_only({104: cc, 61: 0}))
    # wave sweep inside OSC variation CC103=42 and 85 (does wave still act?)
    for ccv in (42, 85):
        for w in range(6):
            t(f"v_osc1v{ccv}_w{w}", D.patch({103: ccv, 46: D.sc(w, 0, 5)}))
    return takes


if __name__ == "__main__":
    D.run_and_store(extra0_takes(), L.CAP / "00_extra", "00_extra", L.CAP / "_state", chunk=20, plugin=L.PLUGIN_VST2)
