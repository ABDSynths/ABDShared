#!/usr/bin/env python3
"""Fase 0: puerta de transporte VST2 vs VST3 + sonda de semantica CC."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

CAP = L.CAP
STATE = CAP / "_state"


def transport_takes():
    takes = []
    ph = "00_transport"
    sr, dur, pre, gate = 96000, 2.0, 0.5, 1.0
    notes = [(0.0, gate, 48, 100)]

    def t(name, variation=None, ccs=None, bend=None, pc=None, plugin="vst2", base=None):
        D.add_take(takes, name, ph, base or D.INIT, variation=variation, sr=sr, dur=dur, pre=pre,
                   notes=notes, ccs=ccs, bend=bend, pc=pc, plugin=plugin)

    for v in (0, 64, 127):
        t(f"v2_cc3_{v}", variation={3: v})
    for v in range(1, 6):
        t(f"v2_cc46_{v}", variation={46: v})
    for v in range(1, 8):
        t(f"v2_cc51_{v}", variation={51: v})
    t("v2_cc91_127", variation={91: 127})
    t("v2_cc9_127", variation={9: 127})
    t("v2_cc1_127", variation={1: 127})
    t("v2_bend_up", bend=[(0.0, 16383)])
    t("v2_pc0", pc=[(0.0, 0)])
    t("v2_pc1", pc=[(0.0, 1)])
    t("v2_bank0_pc0", ccs=[(0.0, 0, 0), (0.0, 32, 0)], pc=[(0.0, 0)])
    t("v2_bank0_pc1", ccs=[(0.0, 0, 0), (0.0, 32, 0)], pc=[(0.0, 1)])
    takes.append(L.mk_take("v2_base", ph, dur=dur, pre=pre, sr=sr, base=D.INIT, notes=notes))
    # VST3 in REAPER
    for name, var in [("v3_base", None), ("v3_cc3_0", {3: 0}), ("v3_cc3_127", {3: 127}),
                      ("v3_cc46_1", {46: 1}), ("v3_cc51_1", {51: 1}), ("v3_cc91_127", {91: 127})]:
        D.add_take(takes, name, ph, D.INIT, variation=var, sr=sr, dur=dur, pre=pre, notes=notes, plugin="vst3")
    D.add_take(takes, "v3_pc0", ph, D.INIT, sr=sr, dur=dur, pre=pre, notes=notes, pc=[(0.0, 0)], plugin="vst3")
    D.add_take(takes, "v3_pc1", ph, D.INIT, sr=sr, dur=dur, pre=pre, notes=notes, pc=[(0.0, 1)], plugin="vst3")
    return takes


def probe_takes():
    takes = []
    ph = "00_probe"
    sr, dur, pre = 48000, 1.0, 0.4
    notes = [(0.0, 0.8, 48, 100)]

    def t(name, base, variation=None, **kw):
        D.add_take(takes, name, ph, base, variation=variation, sr=sr, dur=dur, pre=pre,
                   notes=kw.pop("notes", notes), **kw)

    # linear CC scaling: model range [lo,hi] -> CC round((m-lo)*127/(hi-lo))
    def sweep(name, base, cc, lo, hi, ms=None):
        for m in (ms if ms is not None else range(lo, hi + 1)):
            t(f"{name}_{m}", base, {cc: D.sc(m, lo, hi)})

    sweep("p_oct1", D.INIT, 47, 0, 5)
    sweep("p_oct2", D.osc2_only(), 62, 0, 5)
    sweep("p_osc1wave", D.INIT, 46, 0, 5)
    sweep("p_osc2wave", D.osc2_only(), 61, 0, 5)
    sweep("p_osc2var", D.osc2_only(), 104, 0, 3)
    sweep("p_osc1var", D.INIT, 103, 0, 3)
    sweep("p_osc3wave", D.osc3_only(), 107, 0, 5)
    sweep("p_filtvar", D.INIT, 51, 0, 7)
    sweep("p_filttype", D.INIT, 108, 0, 5)
    sweep("p_fxtype", D.patch(c12=127, c71=64), 70, 0, 5)
    sweep("p_dchtype", D.patch(c94=127, c13=64), 72, 0, 5)
    sweep("p_revtype", D.patch(c91=127, c74=64), 73, 0, 5)
    sweep("p_lfovar", D.patch(c26=127, c29=64), 14, 0, 2)
    sweep("p_lfowave", D.patch(c30=127), 35, 0, 5)
    sweep("p_mono", D.INIT, 119, 0, 2, ms=[0, 1, 2])
    for v in (0, 11, 23):
        t(f"p_bendrange_{v}", D.INIT, {41: D.sc(v, 0, 23)}, bend=[(0.0, 16383)])
    for m in (0, 128, 255):
        t(f"p_fine1_{m}", D.INIT, {21: D.sc(m, 0, 255)})
        t(f"p_fine2_{m}", D.osc2_only(), {56: D.sc(m, 0, 255)})
        t(f"p_osc3tune_{m}", D.osc3_only(), {48: D.sc(m, 0, 255)})
    for m in (0, 11, 22):
        t(f"p_coarse1_{m}", D.INIT, {20: D.sc(m, 0, 22)})
        t(f"p_coarse2_{m}", D.osc2_only(), {87: D.sc(m, 0, 22)})
    for m in (0, 1):
        t(f"p_noise_{m}", D.noise_only(), {114: D.sc(m, 0, 1)})
    for m in (0, 128, 255):
        t(f"p_c25_{m}", D.osc3_only(), {25: D.sc(m, 0, 255)})
    return takes


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else "all"
    if what in ("transport", "all"):
        tr = transport_takes()
        v2 = [t for t in tr if t["plugin"] == "vst2"]
        v3 = [t for t in tr if t["plugin"] == "vst3"]
        D.run_and_store(v2, CAP / "00_transport", "00_transport_vst2", STATE, chunk=40, plugin=L.PLUGIN_VST2)
        D.run_and_store(v3, CAP / "00_transport", "00_transport_vst3", STATE, chunk=20, plugin=L.PLUGIN_VST3)
    if what in ("probe", "all"):
        pr = probe_takes()
        D.run_and_store(pr, CAP / "00_transport" / "probe", "00_probe", STATE, chunk=50, plugin=L.PLUGIN_VST2)
