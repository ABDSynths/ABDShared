#!/usr/bin/env python3
"""Clean-room A/B benchmark presets for SYSTEM-8 (Phase 5) and baseline (Phase 6).

All presets are 100% original and expressed as complete CC vectors (0..127).
Choice parameters use linear 7-bit scaling of the model range:
  variation 0..3 -> CC 0,42,85,127; wave/type 0..5 -> 0,25,51,76,102,127;
  filter variation 0..7 -> 0,18,36,54,73,91,109,127; mono 0..2 -> 0,64,127.
"""
from __future__ import annotations
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_defs as D  # noqa: E402

sc = D.sc

P01 = {**D.INIT, **{
    16: 127, 17: 100, 46: 0, 61: 0, 21: 70, 56: 58,
    51: 0, 108: 0, 3: 74, 9: 45, 81: 105, 83: 6, 84: 40, 85: 45, 86: 25, 82: 85,
    89: 7, 90: 35, 96: 105, 97: 30,
    72: sc(3, 0, 5), 13: 64, 94: 85, 73: sc(2, 0, 5), 74: 80, 91: 65,
}}
P02 = {**D.INIT, **{
    119: sc(1, 0, 2), 116: 127, 5: 30,
    16: 127, 17: 0, 18: 90, 19: 0, 46: sc(1, 0, 5), 103: 0, 107: sc(1, 0, 5),
    51: 0, 108: 0, 3: 28, 9: 108, 81: 115, 83: 0, 84: 45, 85: 28, 86: 28, 82: 60,
    70: sc(0, 0, 5), 71: 85, 12: 95,
    89: 0, 90: 70, 96: 100, 97: 20,
}}
P03 = {**D.INIT, **{
    119: sc(1, 0, 2), 116: 127, 5: 12,
    16: 127, 17: 110, 46: 0, 103: 0, 61: 0, 104: 0,
    112: 127, 52: 85, 87: sc(16, 0, 22), 56: 70,
    22: 92, 23: 0, 24: 55, 26: 82, 29: 80, 27: 15, 14: 0, 35: 0,
    51: 0, 108: 0, 3: 72, 9: 58,
    72: sc(1, 0, 5), 13: 80, 94: 82,
    89: 0, 90: 70, 96: 100, 97: 35,
}}
P04 = {**D.INIT, **{
    16: 127, 17: 105, 103: sc(1, 0, 3), 46: sc(2, 0, 5),
    104: sc(1, 0, 3), 61: sc(3, 0, 5), 111: 127, 52: 35,
    50: 70, 55: 95,
    51: 0, 108: sc(2, 0, 5), 3: 104, 9: 35, 79: 55,
    73: sc(4, 0, 5), 74: 90, 91: 80,
    89: 0, 90: 85, 96: 30, 97: 75,
}}
P05 = {**D.INIT, **{
    16: 112, 17: 100, 46: sc(3, 0, 5), 50: 110, 61: 0, 55: 90,
    21: 66, 56: 61,
    51: 0, 108: 0, 3: 82, 9: 42, 82: 80,
    14: sc(1, 0, 2), 28: 80, 30: 75, 29: 38, 27: 45, 35: 0,
    72: sc(5, 0, 5), 13: 70, 94: 82, 73: sc(3, 0, 5), 74: 100, 91: 88,
    89: 48, 90: 80, 96: 112, 97: 95,
}}
P06 = {**D.INIT, **{
    16: 55, 17: 0, 19: 95, 114: 127,
    51: sc(1, 0, 7), 108: sc(2, 0, 5), 3: 72, 9: 82, 79: 20,
    14: 127, 29: 62, 28: 85, 30: 55, 27: 30,
    70: sc(5, 0, 5), 71: 72, 12: 92, 72: sc(0, 0, 5), 94: 0,
    73: sc(1, 0, 5), 74: 70, 91: 62,
    89: 30, 90: 80, 96: 102, 97: 65,
}}
P07 = {**D.INIT, **{
    16: 127, 17: 95, 46: sc(1, 0, 5), 50: 80, 61: 0, 55: 70, 21: 64,
    51: sc(4, 0, 7), 108: 0, 3: 80, 9: 38, 79: 42,
    14: 0, 28: 72, 30: 66, 29: 45, 27: 35, 35: 0,
    72: sc(2, 0, 5), 13: 60, 94: 84, 73: sc(2, 0, 5), 74: 75, 91: 58,
    89: 35, 90: 78, 96: 110, 97: 72,
}}
P08 = {**D.INIT, **{
    16: 127, 17: 92, 46: 0, 61: 0, 21: 68, 56: 60,
    51: 0, 108: 0, 3: 56, 9: 52, 81: 102, 83: 0, 84: 30, 85: 18, 86: 22, 82: 74,
    53: 100, 54: 110,
    70: sc(4, 0, 5), 71: 72, 12: 92,
    89: 0, 90: 38, 96: 0, 97: 18,
    73: sc(0, 0, 5), 74: 60, 91: 68,
}}

PRESETS = {
    "P01_Analog_Brass_Poly": P01,
    "P02_Acid_Reso_Bass": P02,
    "P03_Sync_XMod_Lead": P03,
    "P04_RingMod_FM_Bell": P04,
    "P05_Supersaw_Pad_Stereo": P05,
    "P06_SideBand_Formant_Tex": P06,
    "P07_Vintage_Plugout_Strings": P07,
    "P08_Percussive_Pluck_Crush": P08,
}

ALT_VAR = {
    "P01_Analog_Brass_Poly": {51: sc(2, 0, 7), 103: sc(1, 0, 3), 50: 90, 55: 80},
    "P02_Acid_Reso_Bass": {51: sc(1, 0, 7), 103: sc(2, 0, 3), 50: 64, 55: 64},
    "P03_Sync_XMod_Lead": {51: sc(2, 0, 7), 103: sc(1, 0, 3), 50: 96, 55: 48},
    "P04_RingMod_FM_Bell": {51: sc(5, 0, 7), 103: sc(0, 0, 3), 50: 96, 55: 40},
    "P05_Supersaw_Pad_Stereo": {51: sc(3, 0, 7), 104: sc(0, 0, 3), 50: 45, 55: 64},
    "P06_SideBand_Formant_Tex": {51: sc(5, 0, 7), 108: sc(0, 0, 5), 50: 80, 55: 64},
    "P07_Vintage_Plugout_Strings": {51: sc(3, 0, 7), 103: sc(1, 0, 3), 50: 100, 55: 96},
    "P08_Percussive_Pluck_Crush": {51: sc(4, 0, 7), 104: sc(1, 0, 3), 50: 70, 55: 90},
}

# Note matrix (relative to note start)
NOTES = {
    "N1_Low": {"dur": 3.0, "notes": [(0.0, 1.5, 36, 100)], "bend": [], "ccs": []},
    "N2_Mid": {"dur": 3.0, "notes": [(0.0, 1.5, 48, 100)], "bend": [], "ccs": []},
    "N3_High": {"dur": 3.0, "notes": [(0.0, 1.5, 72, 100)], "bend": [], "ccs": []},
    "N4_Chord_Dyn": {"dur": 3.5, "notes": [(0.0, 1.5, 48, 60), (0.0, 1.5, 52, 85),
                                           (0.0, 1.5, 55, 100), (0.0, 1.5, 59, 120)],
                     "bend": [], "ccs": []},
    "N5_Phrase_Expr": {
        "dur": 4.0,
        "notes": [(0.0, 0.30, 48, 80), (0.35, 0.65, 52, 105), (0.70, 1.00, 55, 120),
                  (1.05, 1.35, 59, 95), (1.40, 1.90, 60, 110), (1.95, 2.25, 67, 70),
                  (2.30, 2.60, 65, 90), (2.65, 3.10, 60, 60), (3.15, 3.60, 64, 100)],
        "bend": [(0.0, 8192), (0.9, 12000), (1.8, 8192), (2.5, 5000), (3.2, 8192)],
        "ccs": [(0.0, 1, 0), (0.5, 1, 90), (1.5, 1, 127), (2.5, 1, 45), (3.5, 1, 0)],
    },
}

VARIATIONS = ["V0_Base", "V1_Dry", "V2_FilterSweep", "V3_AltVar"]


def phase5_takes():
    takes = []
    ph = "05_complex_presets"
    for pname, preset in PRESETS.items():
        for nname, nspec in NOTES.items():
            for vname in VARIATIONS:
                name = f"{pname[:3]}_{nname}_{vname}"
                p = dict(preset)
                ccs = list(nspec["ccs"])
                bend = list(nspec["bend"])
                if vname == "V1_Dry":
                    p.update({12: 0, 94: 0, 91: 0})
                elif vname == "V2_FilterSweep":
                    c = p[3]; r = p[9]
                    c_low = max(0, c - 45); c_high = min(127, c + 30)
                    r_low = max(0, r - 35); r_high = min(127, r + 35)
                    p[3] = c_low; p[9] = r_low
                    ts = (1.3, 2.6) if nname == "N5_Phrase_Expr" else (0.55, 1.05)
                    ccs += [(ts[0], 3, c), (ts[0], 9, r), (ts[1], 3, c_high), (ts[1], 9, r_high)]
                elif vname == "V3_AltVar":
                    p.update(ALT_VAR[pname])
                D.add_take(takes, name, ph, p, sr=48000, dur=nspec["dur"], pre=0.35,
                           notes=nspec["notes"], bend=bend, ccs=ccs,
                           extra_meta={"preset": pname, "note": nname, "variation": vname})
    return takes


# ---- Phase 6: fixed 4-take baseline MIDI script (AUDIO_BASELINE_METHODOLOGY.md)
# 48 kHz, block = 64 samples, 1125 blocks = 72000 samples = 1.5 s.
BLOCK = 64 / 48000.0
BASELINE_NOTES_ON = [(0.0, 60, 114), (0.0, 64, 91), (0.0, 67, 70)]  # vel 0.90/0.72/0.55
BASELINE_NOTE_OFF_T = 650 * BLOCK  # 0.8667 s
BASELINE_SCRIPT = {
    "blockSize": 64, "sampleRate": 48000, "blocks": 1125, "durationSec": 1.5,
    "events": [
        {"block": 0, "t": 0.0, "type": "noteOn", "notes": [60, 64, 67], "velocities": [114, 91, 70]},
        {"block": 150, "t": 150 * BLOCK, "type": "pitchBend", "value": 16383},
        {"block": 300, "t": 300 * BLOCK, "type": "noteOn", "notes": [72], "velocities": [121]},
        {"block": 300, "t": 300 * BLOCK, "type": "channelAftertouch", "value": 96},
        {"block": 450, "t": 450 * BLOCK, "type": "pitchBend", "value": 8192},
        {"block": 450, "t": 450 * BLOCK, "type": "channelAftertouch", "value": 0},
        {"block": 650, "t": 650 * BLOCK, "type": "noteOff", "notes": [60, 64, 67, 72]},
    ],
}


def phase6_takes():
    takes = []
    ph = "06_baseline_4take"
    notes = [(0.0, BASELINE_NOTE_OFF_T, 60, 114), (0.0, BASELINE_NOTE_OFF_T, 64, 91),
             (0.0, BASELINE_NOTE_OFF_T, 67, 70), (300 * BLOCK, BASELINE_NOTE_OFF_T, 72, 121)]
    bend = [(150 * BLOCK, 16383), (450 * BLOCK, 8192)]
    at = [(300 * BLOCK, 96), (450 * BLOCK, 0)]
    items = [("bs_init", D.INIT), ("bs_P01", P01), ("bs_P02", P02), ("bs_P03", P03)]
    for name, p in items:
        D.add_take(takes, name, ph, p, sr=48000, dur=1.5, pre=0.35, notes=notes, bend=bend, at=at,
                   extra_meta={"patch": name})
    return takes
