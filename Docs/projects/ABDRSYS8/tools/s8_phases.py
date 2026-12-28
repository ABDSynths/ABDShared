#!/usr/bin/env python3
"""Takes for phases 1-4 (96 kHz, 32-bit float)."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

sc = D.sc
COL9 = [0, 16, 32, 48, 64, 80, 96, 112, 127]
RES6 = [0, 32, 64, 96, 112, 127]
ENV9 = [0, 16, 32, 48, 64, 80, 96, 112, 127]
P5 = [0, 32, 64, 96, 127]
SR = 96000


def _add(takes, name, ph, p, *, var=None, notes=None, dur=0.7, pre=0.3, ccs=None,
         gate=0.55, note=48, vel=100, bend=None, pre_wet=3.0, extra=None):
    if notes is None:
        notes = [(0.0, gate, note, vel)]
    D.add_take(takes, name, ph, p, variation=var, sr=SR, dur=dur, pre=pre, notes=notes,
               ccs=ccs, bend=bend, pre_wet=pre_wet, extra_meta=extra or {})


def phase1_takes():
    takes = []
    ph = "01_oscillators"
    # A) OSC1 var x wave x notes
    for var in range(4):
        for wave in range(6):
            for note in (36, 45, 48, 69):
                p = D.patch({103: sc(var, 0, 3), 46: sc(wave, 0, 5)})
                _add(takes, f"o1_v{var+1}_w{wave}_n{note}", ph, p, note=note,
                     extra={"osc1_var": var + 1, "osc1_wave": wave, "note": note})
    # B) Color sweep CC50: 9 points (var1 & var2, all waves); 3 points (var3 & var4)
    for var in (0, 1):
        for wave in range(6):
            for c in COL9:
                p = D.patch({103: sc(var, 0, 3), 46: sc(wave, 0, 5), 50: c})
                _add(takes, f"o1col_v{var+1}_w{wave}_c{c}", ph, p, dur=0.65,
                     extra={"osc1_var": var + 1, "osc1_wave": wave, "color_cc": c})
    for var in (2, 3):
        for wave in range(6):
            for c in (0, 64, 127):
                p = D.patch({103: sc(var, 0, 3), 46: sc(wave, 0, 5), 50: c})
                _add(takes, f"o1col_v{var+1}_w{wave}_c{c}", ph, p, dur=0.65,
                     extra={"osc1_var": var + 1, "osc1_wave": wave, "color_cc": c})
    # C) OSC2 var x wave at C3
    for var in range(4):
        for wave in range(6):
            p = D.osc2_only({104: sc(var, 0, 3), 61: sc(wave, 0, 5)})
            _add(takes, f"o2_v{var+1}_w{wave}", ph, p, extra={"osc2_var": var + 1, "osc2_wave": wave})
    # D) Cross-Mod
    for cc in [0, 32, 64, 96, 104, 127]:
        _add(takes, f"xmod_var1_{cc}", ph, D.patch({16: 127, 17: 127, 52: cc}), extra={"cc52": cc})
        p = D.patch({16: 127, 17: 127, 103: sc(1, 0, 3), 46: sc(2, 0, 5), 52: cc})
        _add(takes, f"xmod_fm_{cc}", ph, p, extra={"cc52": cc})
    # E) Ring and Sync
    for on in (0, 127):
        _add(takes, f"ring_{'on' if on else 'off'}", ph, D.patch({16: 127, 17: 127, 111: on}))
    _add(takes, "sync_off_c64", ph, D.patch({16: 127, 17: 127, 87: sc(11, 0, 22), 112: 0}))
    for m in (11, 16, 22):
        _add(takes, f"sync_on_c{m}", ph, D.patch({16: 127, 17: 127, 87: sc(m, 0, 22), 112: 127}),
             extra={"osc2_coarse_model": m})
    # F) OSC3
    for w in range(6):
        _add(takes, f"o3_w{w}", ph, D.osc3_only({107: sc(w, 0, 5)}), extra={"osc3_wave": w})
    for c in COL9:
        _add(takes, f"o3col_{c}", ph, D.osc3_only({107: 0, 25: c}))
    for c in P5:
        _add(takes, f"o3tune_{c}", ph, D.osc3_only({48: c}))
    # G) Fine tune
    for c in P5:
        _add(takes, f"fine1_{c}", ph, D.patch({21: c}))
        _add(takes, f"fine2_{c}", ph, D.osc2_only({56: c}))
    # H) Mixer levels
    for c in COL9:
        _add(takes, f"mix_o1_{c}", ph, D.patch({16: c, 17: 0, 18: 0, 19: 0}))
    for c in COL9:
        _add(takes, f"mix_o2_{c}", ph, D.patch({16: 0, 17: c, 18: 0, 19: 0}))
    for c in COL9:
        _add(takes, f"mix_o3_{c}", ph, D.patch({16: 0, 17: 0, 18: c, 19: 0, 107: 0}))
    for c in COL9:
        _add(takes, f"mix_noise_{c}", ph, D.patch({16: 0, 17: 0, 18: 0, 19: c, 114: 127}))
    _add(takes, "mix_sum_o1o2", ph, D.patch({16: 127, 17: 127}))
    _add(takes, "mix_sum_o1o2o3", ph, D.patch({16: 127, 17: 127, 18: 127, 107: 0}))
    _add(takes, "mix_sum_all", ph, D.patch({16: 127, 17: 127, 18: 127, 19: 127, 107: 0, 114: 127}))
    _add(takes, "mix_sum_all_lvl127", ph, D.patch({16: 127, 17: 127, 18: 127, 19: 127, 107: 0, 114: 127, 110: 127}),
         extra={"note": "amp level 127 to probe headroom"})
    # I) Noise type (measured: CC114=127 white, CC114=0 pink)
    _add(takes, "noise_white", ph, D.patch({16: 0, 17: 0, 18: 0, 19: 127, 114: 127}))
    _add(takes, "noise_pink", ph, D.patch({16: 0, 17: 0, 18: 0, 19: 127, 114: 0}))
    return takes


def phase2_takes():
    takes = []
    ph = "02_filters"
    # A) cutoff x res grid on var1 type0 LPF-24 (white noise + saw C2)
    for src, base_fn in (("noise", D.noise_only), ("saw", D.patch)):
        for c in COL9:
            for r in RES6:
                p = base_fn({3: c, 9: r})
                _add(takes, f"flt_{src}_lp24_c{c}_r{r}", ph, p, note=36, dur=0.7, gate=0.55,
                     extra={"src": src, "cutoff_cc": c, "reso_cc": r})
    # B) auto-oscillation (no oscillator input)
    for r in (112, 127):
        for c in (0, 32, 64, 96, 127):
            p = D.patch({16: 0, 17: 0, 18: 0, 19: 0, 3: c, 9: r})
            _add(takes, f"flt_autoosc_r{r}_c{c}", ph, p, note=36, dur=1.0, gate=0.8)
    # C) key tracking
    for kc in P5:
        for note in (36, 48, 60, 72):
            p = D.patch({3: 64, 9: 32, 82: kc})
            _add(takes, f"flt_key_k{kc}_n{note}", ph, p, note=note, dur=0.7, gate=0.55)
    # D) variations x types x cutoff sweep (res 64, saw C2)
    for var in range(8):
        for ty in range(6):
            for c in (0, 48, 96, 127):
                p = D.patch({51: sc(var, 0, 7), 108: sc(ty, 0, 5), 3: c, 9: 64})
                _add(takes, f"flt_v{var+1}_t{ty}_c{c}", ph, p, note=36, dur=0.65, gate=0.5,
                     extra={"filter_var": var + 1, "filter_type_idx": ty, "cutoff_cc": c})
    # E) HPF cutoff with white noise
    for c in COL9:
        p = D.noise_only({79: c, 3: 127, 9: 0})
        _add(takes, f"hpf_c{c}", ph, p, note=36, dur=0.7, gate=0.55)
    return takes


def phase3_takes():
    takes = []
    ph = "03_envelopes_lfo"
    # Amp ADSR
    for v in ENV9:
        _add(takes, f"amp_a_{v}", ph, D.patch({89: v, 90: 0, 96: 127, 97: 0}), dur=1.6, gate=0.8)
    for v in ENV9:
        _add(takes, f"amp_d_{v}", ph, D.patch({89: 0, 90: v, 96: 0, 97: 0}), dur=3.0, gate=0.3)
    for v in ENV9:
        _add(takes, f"amp_s_{v}", ph, D.patch({89: 0, 90: 0, 96: v, 97: 0}), dur=0.9, gate=0.65)
    for v in ENV9:
        _add(takes, f"amp_r_{v}", ph, D.patch({89: 0, 90: 0, 96: 127, 97: v}), dur=3.0, gate=0.3)
    # Filter ADSR
    fbase = {**D.INIT, **{3: 30, 9: 50, 81: 105}}
    for v in ENV9:
        _add(takes, f"fenv_a_{v}", ph, {**fbase, **{83: v, 84: 0, 85: 127, 86: 0}}, note=36, dur=1.6, gate=0.8)
    for v in ENV9:
        _add(takes, f"fenv_d_{v}", ph, {**fbase, **{83: 0, 84: v, 85: 0, 86: 0}}, note=36, dur=3.0, gate=0.3)
    for v in ENV9:
        _add(takes, f"fenv_s_{v}", ph, {**fbase, **{83: 0, 84: 0, 85: v, 86: 0}}, note=36, dur=0.9, gate=0.65)
    for v in ENV9:
        _add(takes, f"fenv_r_{v}", ph, {**fbase, **{83: 0, 84: 0, 85: 127, 86: v}}, note=36, dur=3.0, gate=0.3)
    for v in P5:
        p = D.patch({3: 30, 9: 50, 83: 0, 84: 64, 85: 64, 86: 32, 81: v})
        _add(takes, f"fenv_depth_{v}", ph, p, note=36, dur=1.2, gate=0.7)
    # Pitch env
    for v in P5:
        _add(takes, f"penv_amt_{v}", ph, D.patch({22: v, 23: 0, 24: 64}), dur=1.2, gate=0.7)
    for v in P5:
        _add(takes, f"penv_a_{v}", ph, D.patch({22: 127, 23: v, 24: 64}), dur=2.0, gate=0.7)
    for v in P5:
        _add(takes, f"penv_d_{v}", ph, D.patch({22: 127, 23: 0, 24: v}), dur=2.0, gate=0.7)
    # LFO rate x variation (amp tremolo)
    for var in range(3):
        for v in ENV9:
            p = D.patch({14: sc(var, 0, 2), 30: 127, 29: v, 35: 0, 26: 64})
            _add(takes, f"lfo_rate_v{var+1}_{v}", ph, p, dur=2.0, gate=1.85,
                 extra={"lfo_var": var + 1, "rate_cc": v})
    # LFO fade
    for v in ENV9:
        _add(takes, f"lfo_fade_{v}", ph, D.patch({30: 127, 29: 64, 27: v, 35: 0}), dur=3.0, gate=2.8)
    # LFO depths
    for v in P5:
        _add(takes, f"lfo_dep_pitch_{v}", ph, D.patch({26: v, 29: 80, 35: 0, 30: 64, 28: 64}), dur=1.8, gate=1.65)
    for v in P5:
        _add(takes, f"lfo_dep_filter_{v}", ph, D.patch({28: v, 29: 80, 35: 0, 3: 45, 9: 40}), dur=1.8, gate=1.65)
    for v in P5:
        _add(takes, f"lfo_dep_amp_{v}", ph, D.patch({30: v, 29: 80, 35: 0, 26: 64, 28: 64}), dur=1.8, gate=1.65)
    # Portamento
    for v in ENV9:
        p = D.patch({119: sc(1, 0, 2), 5: v})
        notes = [(0.0, 0.75, 48, 100), (0.5, 1.3, 55, 100)]
        _add(takes, f"porta_{v}", ph, p, notes=notes, dur=1.8, gate=0.8)
    # Velocity sens
    for sens in (0, 64, 127):
        for vel in (32, 64, 96, 127):
            _add(takes, f"vel_flt_s{sens}_v{vel}", ph, D.patch({3: 40, 53: sens}), note=48, dur=0.7, gate=0.5, vel=vel)
            _add(takes, f"vel_amp_s{sens}_v{vel}", ph, D.patch({54: sens}), note=48, dur=0.7, gate=0.5, vel=vel)
    return takes


def phase4_takes():
    takes = []
    ph = "04_effects"
    # Amp Tone with white noise
    for v in P5:
        _add(takes, f"amp_tone_{v}", ph, D.noise_only({69: v}), note=36, dur=0.7, gate=0.55)
    # Effects pedals
    _add(takes, "fx_off", ph, D.INIT, dur=0.7, gate=0.55)
    for ty in range(6):
        for tone in (32, 64, 96):
            for depth in (64, 127):
                p = D.patch({70: sc(ty, 0, 5), 71: tone, 12: depth})
                _add(takes, f"fx_{ty}_t{tone}_d{depth}", ph, p, dur=0.7, gate=0.55,
                     extra={"fx_type": ty, "tone_cc": tone, "depth_cc": depth})
    # Delay / Chorus
    for ty in range(6):
        for tm in (0, 32, 64, 96, 127):
            p = D.patch({72: sc(ty, 0, 5), 13: tm, 94: 127, 91: 0, 12: 0})
            _add(takes, f"dch_{ty}_t{tm}", ph, p, dur=1.5, gate=0.2, pre_wet=1.5,
                 extra={"dch_type": ty, "time_cc": tm})
    for lv in P5:
        p = D.patch({72: 0, 13: 64, 94: lv, 91: 0, 12: 0})
        _add(takes, f"dch_lvl_{lv}", ph, p, dur=1.5, gate=0.2, pre_wet=1.5)
    # Reverb
    for ty in range(6):
        for tm in (0, 64, 127):
            p = D.patch({73: sc(ty, 0, 5), 74: tm, 91: 127, 94: 0, 12: 0})
            _add(takes, f"rev_{ty}_t{tm}", ph, p, dur=3.0, gate=0.15, pre_wet=3.0,
                 extra={"rev_type": ty, "time_cc": tm})
    for lv in P5:
        p = D.patch({73: 2, 74: 64, 91: lv, 94: 0, 12: 0})
        _add(takes, f"rev_lvl_{lv}", ph, p, dur=2.5, gate=0.15, pre_wet=3.0)
    return takes


PHASES = {
    "1": ("01_oscillators", "01_oscillators", phase1_takes, 90),
    "2": ("02_filters", "02_filters", phase2_takes, 90),
    "3": ("03_envelopes_lfo", "03_envelopes_lfo", phase3_takes, 60),
    "4": ("04_effects", "04_effects", phase4_takes, 35),
}

if __name__ == "__main__":
    which = sys.argv[1:] or list(PHASES)
    CAP = L.CAP
    STATE = CAP / "_state"
    for k in which:
        if k == "5":
            import s8_presets as PR
            D.run_and_store(PR.phase5_takes(), CAP / "05_complex_presets", "05_complex_presets", STATE,
                            chunk=40, plugin=L.PLUGIN_VST2)
        elif k == "6":
            import s8_presets as PR
            D.run_and_store(PR.phase6_takes(), CAP / "06_baseline_4take", "06_baseline_4take", STATE,
                            chunk=10, plugin=L.PLUGIN_VST2)
        else:
            outdir, pid, fn, chunk = PHASES[k]
            D.run_and_store(fn(), CAP / outdir, pid, STATE, chunk=chunk, plugin=L.PLUGIN_VST2)
