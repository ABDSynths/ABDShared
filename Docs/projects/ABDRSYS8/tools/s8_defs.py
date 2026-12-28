#!/usr/bin/env python3
"""SYSTEM-8 clean-room patch definitions and helpers for the measurement campaign."""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402

# The 75 CCs of MIDI Implementation Chart 1.02
CC_NAMES = {
    0: "Bank Select MSB", 1: "Mod Wheel", 3: "Cutoff", 5: "Portamento", 9: "Resonance",
    11: "Pedal Control (Expression)", 12: "Effects Depth", 13: "Delay/Chorus Time",
    14: "LFO Variation", 15: "LFO Trig Env", 16: "Mixer OSC1", 17: "Mixer OSC2",
    18: "Mixer OSC3/Sub", 19: "Mixer Noise", 20: "OSC1 Coarse Tune", 21: "OSC1 Fine Tune",
    22: "Pitch Env Amount", 23: "Pitch Attack", 24: "Pitch Decay", 25: "OSC3 Color",
    26: "LFO Pitch", 27: "LFO Fade Time", 28: "LFO Filter", 29: "LFO Rate", 30: "LFO Amp",
    32: "Bank Select LSB", 35: "LFO Wave", 41: "Bend Range", 46: "OSC1 Wave",
    47: "OSC1 Octave", 48: "OSC3 Tune", 49: "Bend Gain", 50: "OSC1 Color",
    51: "Filter Variation", 52: "OSC1 Cross Mod", 53: "Filter Velocity Sens",
    54: "Amp Velocity Sens", 55: "OSC2 Color", 56: "OSC2 Fine Tune", 60: "OSC1 Mod",
    61: "OSC2 Wave", 62: "OSC2 Octave", 63: "OSC2 Mod", 64: "Pedal Hold",
    68: "Bend Sens Pitch", 69: "Amp Tone", 70: "Effects Type", 71: "Effects Tone",
    72: "Delay/Chorus Type", 73: "Reverb Type", 74: "Reverb Time", 75: "Bend Sens Filter",
    79: "HPF Cutoff", 80: "Mod Sens Pitch", 81: "Filter Env", 82: "Filter Key Track",
    83: "Filter Attack", 84: "Filter Decay", 85: "Filter Sustain", 86: "Filter Release",
    87: "OSC2 Coarse Tune", 89: "Amp Attack", 90: "Amp Decay", 91: "Reverb Level",
    94: "Delay/Chorus Level", 96: "Amp Sustain", 97: "Amp Release", 103: "OSC1 Variation",
    104: "OSC2 Variation", 107: "OSC3 Wave", 108: "Filter Type", 109: "Mod Sens Filter",
    110: "Amp Level", 111: "OSC2 Ring", 112: "OSC2 Sync", 114: "Mixer Noise Type",
    116: "Legato", 117: "LFO Key Trig", 118: "Tempo Sync", 119: "Mono/Unison/Poly",
}
assert len(CC_NAMES) == 80

# Clean Init patch vector (all 75 CCs). Filter LPF -24 open, Amp ADSR 0/0/127/0,
# FX off, LFO/Pitch depths centered, velocity sens 0. Amp Level 80 avoids clipping.
INIT = {
    0: 0, 1: 0, 3: 127, 5: 0, 9: 0, 11: 127, 12: 0, 13: 64, 14: 0, 15: 0,
    16: 127, 17: 0, 18: 0, 19: 0, 20: 64, 21: 64, 22: 64, 23: 0, 24: 0, 25: 0,
    26: 64, 27: 0, 28: 64, 29: 42, 30: 64, 32: 0, 35: 0, 41: 61, 46: 0, 47: 76,
    48: 64, 49: 0, 50: 0, 51: 0, 52: 0, 53: 0, 54: 0, 55: 0, 56: 64, 60: 0,
    61: 0, 62: 76, 63: 0, 64: 0, 68: 127, 69: 64, 70: 0, 71: 64, 72: 0, 73: 102,
    74: 90, 75: 127, 79: 0, 80: 0, 81: 64, 82: 64, 83: 0, 84: 0, 85: 0, 86: 0,
    87: 64, 89: 0, 90: 0, 91: 0, 94: 0, 96: 127, 97: 0, 103: 0, 104: 0, 107: 25,
    108: 0, 109: 0, 110: 64, 111: 0, 112: 0, 114: 127, 116: 0, 117: 0, 118: 0, 119: 0,
}
assert len(INIT) == 80


def sc(m, lo, hi):
    """CC value (0..127) for a model value m in [lo,hi] (linear 7-bit scaling)."""
    return max(0, min(127, int(round((m - lo) * 127.0 / (hi - lo)))))


def patch(_d=None, **kw):
    """INIT patched with a dict ({3:64}) and/or c-prefixed kwargs (c3=64)."""
    p = dict(INIT)
    if _d:
        for k, v in _d.items():
            p[int(k)] = int(v)
    for k, v in kw.items():
        kk = int(k[1:]) if isinstance(k, str) and k.startswith("c") else int(k)
        p[kk] = int(v)
    return p


# ---- note frequencies / MIDI helpers
NOTE = {"C2": 36, "A2": 45, "C3": 48, "E3": 52, "G3": 55, "B3": 59, "C4": 60, "C5": 72, "A4": 69}


def osc1_only(_d=None, **kw):
    p = patch(_d, **kw)
    p.update({16: 127, 17: 0, 18: 0, 19: 0})
    return p


def osc2_only(_d=None, **kw):
    p = patch(_d, **kw)
    p.update({16: 0, 17: 127, 18: 0, 19: 0})
    return p


def osc3_only(_d=None, **kw):
    p = patch(_d, **kw)
    p.update({16: 0, 17: 0, 18: 127, 19: 0})
    return p


def noise_only(_d=None, **kw):
    p = patch(_d, **kw)
    p.update({16: 0, 17: 0, 18: 0, 19: 127, 114: 127})
    return p


# FX types (0-based CC values)
FX_TYPES = ["OD", "DS", "MT", "FZ", "CR", "PH"]
DCH_TYPES = ["DLY", "PAN", "CH1", "CH2", "FL", "DLY+CH"]
REV_TYPES = ["AMBI", "ROOM", "HALL1", "HALL2", "PLATE", "MOD"]
FILTER_VARS = ["LPF_HPF", "SBF", "SYSTEM1", "JUPITER8", "JUNO106", "FORMANT2", "FORMANT3", "HARMONICS"]
FILTER_TYPES = ["LPF-24", "LPF-18", "LPF-12", "HPF-12", "HPF-18", "HPF-24"]


def wet_base(p):
    """Mark whether a patch has FX that require a long pre-roll flush."""
    return any(p.get(cc, 0) > 0 for cc in (12, 91, 94))


def add_take(takes, name, phase, p, *, variation=None, sr=96000, dur=1.2, pre=0.35,
             gate=1.0, notes=None, ccs=None, bend=None, at=None, pc=None, extra_meta=None,
             pre_wet=3.0, plugin="vst2", base_late=True):
    """Create a take from full patch p with optional variation override dict."""
    fx_on = wet_base(p) or (variation and wet_base({**p, **variation}))
    pre_use = pre_wet if fx_on else pre
    if notes is None:
        notes = [(0.0, min(gate, dur - 0.02), 48, 100)]
    tk = L.mk_take(name, phase, dur=dur, pre=pre_use, sr=sr, base=p, variation=variation,
                   ccs=ccs, notes=notes, bend=bend, at=at, pc=pc, plugin=plugin,
                   meta={"patch": {str(k): v for k, v in (p if variation is None else {**p, **variation}).items()},
                         "desc": extra_meta or {}})
    if base_late and fx_on:
        # re-send the patch vector just before the note so FX levels apply only to the take
        pre_use = tk["pre"]
        off = {12: 0, 91: 0, 94: 0}
        tk["ccs"] = [(-pre_use, 123, 0), (-pre_use, 121, 0), (-pre_use, 120, 0)]
        for cc, val in sorted(off.items()):
            tk["ccs"].append((-pre_use, cc, val))
        for cc in sorted(p):
            tk["ccs"].append((-0.05, int(cc), L.ccv(p[cc])))
        if variation:
            for cc in sorted(variation):
                tk["ccs"].append((0.0, int(cc), L.ccv(variation[cc])))
        if ccs:
            for t, cc, val in ccs:
                tk["ccs"].append((float(t), int(cc), L.ccv(val)))
    takes.append(tk)
    return tk


def run_and_store(takes, phase_dir, phase_id, state_dir, *, chunk=80, sr_tag=None, plugin=L.PLUGIN_VST2,
                  raw_root=None):
    """Render takes in chunks, trim to final WAVs in phase_dir, save state JSON with metrics."""
    import json, time
    phase_dir = Path(phase_dir); phase_dir.mkdir(parents=True, exist_ok=True)
    raw_root = Path(raw_root) if raw_root else (L.CAP / "_raw")
    all_ok = True
    results = []
    t0 = time.time()
    for ci in range(0, len(takes), chunk):
        part = takes[ci:ci + chunk]
        tag = f"{phase_id}_b{ci // chunk:02d}"
        rawdir = raw_root / tag
        res, info = L.run_batch(part, rawdir, plugin=plugin, log_tag=tag, reuse=True, timeout=1800)
        if not info["done"]:
            all_ok = False
        for tk in part:
            p = res.get(tk["name"])
            if p is None:
                results.append({"name": tk["name"], "phase": tk["phase"], "ok": False, "error": "missing raw"})
                continue
            out = phase_dir / (tk["name"] + ".wav")
            try:
                L.trim_raw(p, out, tk["pre"], tk["sr"], tk["dur"])
                w = L.read_wav(out)
                m = L.metrics(w)
                ok = m["nanInfCount"] == 0
                results.append({"name": tk["name"], "phase": tk["phase"], "ok": ok, "wav": str(out),
                                "sr": w["sr"], "bits": w["bits"], "ch": w["ch"], "frames": w["n"],
                                "sha256": L.sha256_file(out), "metrics": m,
                                "rmsDb": m["rmsMono"], "peakDb": m["peakDb"]})
            except Exception as e:
                results.append({"name": tk["name"], "phase": tk["phase"], "ok": False, "error": str(e)})
        # remove raw wavs of this chunk to save temp space
        for f in rawdir.glob("*.wav"):
            try:
                f.unlink()
            except Exception:
                pass
        print(f"[{phase_id}] chunk {ci//chunk+1}/{(len(takes)+chunk-1)//chunk} done {time.time()-t0:.0f}s", flush=True)
    state_dir = Path(state_dir); state_dir.mkdir(parents=True, exist_ok=True)
    meta = [{"name": t["name"], "phase": t["phase"], "dur": t["dur"], "pre": t["pre"], "sr": t["sr"],
             "notes": t["notes"], "ccs": t["ccs"], "bend": t["bend"], "at": t["at"], "pc": t["pc"],
             "chan": t["chan"], "plugin": t["plugin"], "meta": t["meta"]} for t in takes]
    (state_dir / f"{phase_id}_takes.json").write_text(json.dumps(meta), encoding="utf-8")
    (state_dir / f"{phase_id}_results.json").write_text(json.dumps(results), encoding="utf-8")
    nok = sum(1 for r in results if r.get("ok"))
    print(f"[{phase_id}] COMPLETE ok={nok}/{len(results)} elapsed={time.time()-t0:.0f}s", flush=True)
    return results
