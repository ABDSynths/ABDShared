#!/usr/bin/env python3
"""Calibrate the ABDRSYS8 oscillator morph laws (OSC Variation bands, Law A/B/C)
against MEASUREMENTS_SYSTEM8.md tables (analysis_dense.json, VST2 v1.3.3 [M]).

Model fitted here matches the C++ morph renderer (Sys8VoiceState.h) through the
open filter chain: self-FM wave -> optional added 2nd harmonic (signed amp + phase,
PWM law for w1/w4) -> linear gain, with the engine ladder (22 kHz effective) used
as a fixed approximation when matching measured centroid and RMS targets.

Calibration v2.3 A/B overlay: for Law C high Color only, extra altIdx/altGain
columns store the preset-A/B correction. They do not replace the measured SYSTEM-8
base columns (fmI/gain/h2Amp/h2Phase); 0 means no overlay.

Targets per (law, wave, color): measured spectral centroid (window 0.15-0.55 s, Hann FFT as in
s8_analyze.centroid), measured RMS dB and measured PWM% (s8_analyze formula) for w1/w4.

Law A = band CC 8..23 (model idx 1, "variación 2"), Law B = CC 24..39 (idx 2),
Law C = CC 40..127 (idx 4 representative of idx 3..8).

Writes ABDRSYS8/Source/Engine/Sys8MorphTables.h.
"""
from __future__ import annotations
import json
import math
from pathlib import Path

import numpy as np

CAP = Path(r"D:\desarrollos\ABDSynths\_captures\SYSTEM-8")
OUT = Path(r"D:\desarrollos\ABDSynths\ABDRSYS8\Source\Engine\Sys8MorphTables.h")
COLS = [0, 16, 32, 48, 64, 80, 96, 112, 127]
SR = 96000
F0 = 130.8128
N = 38400  # 0.40 s window (0.15-0.55 s of the take)
FM_I_MAX = 240.0  # self-FM index sweep bound
LADDER_FC = 22000.0  # effective engine ladder cutoff at max cutoff (probe-fitted)
K_LIN = 0.414  # linear engine chain gain (oscillator -> output, probe-trimmed)
NFFT = 131072
WIN = np.hanning(N)
FR = np.fft.rfftfreq(NFFT, 1.0 / SR)
_N = np.arange(N)
_TH = 2.0 * np.pi * F0 * _N / SR
_FREQ_LP = np.fft.rfftfreq(N, 1.0 / SR)
_E = np.exp(-2j * np.pi * _FREQ_LP / SR)
_E2 = np.exp(-2j * np.pi * (2.0 * F0) * _N / SR)


def spectrum(x):
    return np.abs(np.fft.rfft(x * WIN, NFFT)) * 2.0 / (WIN.sum() + 1e-20)


def centroid(x):
    sp = spectrum(x)
    return float((FR * sp).sum() / (sp.sum() + 1e-20))


def lp4(x, fc):
    fc = min(fc, 0.45 * SR)
    a = 1.0 - math.exp(-2.0 * math.pi * fc / SR)
    b = 1.0 - a
    h = a / (1.0 - b * _E)
    return np.fft.irfft(np.fft.rfft(x) * (h ** 4), N)


def ladder(x):
    return lp4(x, min(LADDER_FC, 0.44 * SR))


def h12(x):
    c1 = 2.0 * np.mean(x * np.exp(-1j * _TH))
    c2 = 2.0 * np.mean(x * _E2)
    return c1, c2


def fm_wave(I):
    return np.sin(_TH + I * np.sin(_TH))


# Precompute base centroid(I) through the engine ladder for inversion.
_I_GRID = np.linspace(0.0, FM_I_MAX, 241)
_C_GRID = np.array([centroid(ladder(fm_wave(I))) for I in _I_GRID])
_C_GRID = np.maximum.accumulate(_C_GRID)


def build(I, r_ratio):
    xf = fm_wave(I)
    amp = 0.0
    phase = 0.0
    if r_ratio is not None:
        c1, c2 = h12(xf)
        target = r_ratio * abs(c1)
        m2 = abs(c2)
        unit = (c2 / m2) if m2 > 1e-12 else np.exp(1j * (-0.5 * math.pi))
        delta = target * unit - c2
        amp = float(abs(delta))
        phase = float(np.angle(delta))
        x = xf + amp * np.cos(2.0 * _TH + phase)
    else:
        x = xf
    return x, amp, phase


def solve(target_cent, r_ratio):
    I0 = float(np.interp(target_cent, _C_GRID, _I_GRID))
    lo = max(0.0, I0 - 8.0)
    hi = min(FM_I_MAX, I0 + 8.0)
    def f(I):
        x, _, _ = build(I, r_ratio)
        return centroid(ladder(x))
    # search bracket with sign change; fall back to best sample
    bestI, bestD = I0, 1e30
    prevI, prevC = None, None
    for I in np.linspace(lo, hi, 17):
        c = f(I)
        d = abs(c - target_cent)
        if d < bestD:
            bestD, bestI = d, I
        if prevC is not None and (prevC - target_cent) * (c - target_cent) <= 0:
            lo, hi = prevI, I
            break
        prevI, prevC = I, c
    else:
        I = bestI
        x, amp, phase = build(I, r_ratio)
        return I, x, amp, phase
    for _ in range(20):
        mid = 0.5 * (lo + hi)
        if f(mid) < target_cent:
            lo = mid
        else:
            hi = mid
    I = 0.5 * (lo + hi)
    x, amp, phase = build(I, r_ratio)
    return I, x, amp, phase


def load_tables():
    d = json.load(open(CAP / "_state" / "analysis_dense.json", encoding="utf-8"))["tables"]
    return d["o1_color_dense"], d["o2_color_dense"]


def get_targets(rows, idx, wave):
    by = {}
    for r in rows:
        if r["idx"] == idx and r["wave"] == wave and r["colorCC"] in COLS:
            by[r["colorCC"]] = r
    return [by[c]["centroidHz"] for c in COLS], [by[c]["rmsDb"] for c in COLS], by


def pwm_target(idx, wave, rows):
    """Measured pseudo-PWM% (s8_analyze formula), cleaned of f0-estimator failures."""
    if wave not in (1, 4):
        return None
    _, _, by = get_targets(rows, idx, wave)
    vals = []
    for c in COLS:
        r = by[c]
        p = r["pwmPct"]
        f0ok = r["f0Hz"] and 124.0 <= r["f0Hz"] <= 138.0
        vals.append(p if (p is not None and f0ok) else None)
    if idx == 2:
        vals = [v if v is not None else 50.0 for v in vals]
        vals = [50.0 if abs(v - 50.0) > 6.0 else v for v in vals]
    if idx == 4 and wave == 4:
        vals[8] = 49.3  # measured at Color 127 across Law C borders (f6c, §4.2.3)
    out = []
    for i in range(len(COLS)):
        if vals[i] is not None:
            out.append(vals[i]); continue
        li = next((j for j in range(i - 1, -1, -1) if vals[j] is not None), None)
        ri = next((j for j in range(i + 1, len(COLS)) if vals[j] is not None), None)
        if li is None and ri is None:
            out.append(50.0)
        elif li is None:
            out.append(vals[ri])
        elif ri is None:
            out.append(vals[li])
        else:
            t = (i - li) / (ri - li)
            out.append(vals[li] + t * (vals[ri] - vals[li]))
    return out


K_BASE_LAW_C = {0: 5.2, 1: 5.8, 2: 4.6, 3: 6.2, 4: 5.5, 5: 4.8}
CAL_W01_MIN_CC = 95
CAL_W2_MIN_CC = 60
# wave: (min Color CC, altIdx factor, altGain factor)
CAL_LAW_C = {
    0: (CAL_W01_MIN_CC, 1.4, 1.6),
    1: (CAL_W01_MIN_CC, 1.4, 1.6),
    2: (CAL_W2_MIN_CC, 1.96, 2.0),
    3: (CAL_W2_MIN_CC, 1.96, 2.0),
    4: (CAL_W2_MIN_CC, 1.96, 2.0),
    5: (CAL_W2_MIN_CC, 1.96, 2.0),
}


def calib(trim_db=0.0, save_json=None):
    o1, o2 = load_tables()
    laws = [(1, 0), (2, 1), (4, 2)]
    table = []
    report = []
    for idx, law in laws:
        law_rows = []
        for wave in range(6):
            c1, r1, _ = get_targets(o1, idx, wave)
            c2, r2, _ = get_targets(o2, idx, wave)
            cent = [0.5 * (a + b) for a, b in zip(c1, c2)]
            rms = [0.5 * (a + b) for a, b in zip(r1, r2)]
            pw = pwm_target(idx, wave, o1)
            rows = []
            for i, c in enumerate(COLS):
                r_ratio = None
                if pw is not None:
                    r_ratio = max(0.0, 4.0 * math.cos(math.pi * max(0.0, min(50.0, pw[i])) / 100.0))
                fmI, x, amp, phase = solve(cent[i] * 0.935, r_ratio)  # pre-compensate bus saturation centroid shift
                y = ladder(x)
                r_out = math.sqrt(float(np.mean(y * y)))
                target_amp = 10.0 ** (rms[i] / 20.0)
                gain = target_amp / (max(r_out, 1e-12) * K_LIN) * (10.0 ** (trim_db / 20.0))
                alt_idx = 0.0
                alt_gain = 0.0
                if law == 2:
                    min_cc, idx_factor, gain_factor = CAL_LAW_C[wave]
                    if c > min_cc:
                        alt_idx = K_BASE_LAW_C[wave] * idx_factor
                        alt_gain = gain * gain_factor
                rows.append((fmI, gain, amp, phase, alt_idx, alt_gain))
                report.append({"law": "ABC"[law], "idx": idx, "wave": wave, "colorCC": c,
                               "targetCent": round(cent[i], 1), "modelCent": round(centroid(y), 1),
                               "targetRms": round(rms[i], 2), "fmI": round(fmI, 2),
                               "gain": round(gain, 4), "h2Amp": round(amp, 5),
                               "h2Phase": round(phase, 4),
                               "altIdx": round(alt_idx, 4), "altGain": round(alt_gain, 6),
                               "pw": (None if pw is None else round(pw[i], 1))})
            law_rows.append(rows)
        table.append(law_rows)
    if save_json:
        Path(save_json).write_text(json.dumps(report, indent=1), encoding="utf-8")
    return table, report


def write_header(table):
    lines = [
        "#pragma once",
        "// GENERATED by tools/s8_morph_calib.py from _captures/SYSTEM-8/_state/analysis_dense.json",
        "// [M] SYSTEM-8 VST2 v1.3.3 (dense Color f6 sweep, 2026-12-29; borders f6b/f6c).",
        "// Law A = OSC Variation band CC 8..23 (model idx 1); Law B = CC 24..39 (idx 2);",
        "// Law C = CC 40..127 (idx 3..8, identical). Per (law, wave, color knot):",
        "// Base columns = measured SYSTEM-8 laws (self-FM index, gain, 2nd-harmonic PWM phasor).",
        "// altIdx/altGain = optional Calibration v2.3 A/B overlay (0 = base law only);",
        "// active only on Law C high Color (w0/w1 > kSys8CalibLawCMinW01, w>=2 > kSys8CalibLawCMinW2).",
        "#include <array>",
        "",
        "namespace abd::abdrsys8::plugin::curves",
        "{",
        "inline constexpr float kSys8CalibLawCMinW01 = 95.0f;",
        "inline constexpr float kSys8CalibLawCMinW2 = 60.0f;",
        "struct Sys8MorphPoint { float fmI; float gain; float h2Amp; float h2Phase; float altIdx; float altGain; };",
        "",
        "inline constexpr std::array<float, 9> kSys8MorphColorCC { 0.0f, 16.0f, 32.0f, 48.0f, 64.0f, 80.0f, 96.0f, 112.0f, 127.0f };",
                "",
        "inline constexpr Sys8MorphPoint kSys8MorphTable[3][6][9] = {",
    ]
    for law in range(3):
        lines.append("    { // Law " + "ABC"[law])
        for wave in range(6):
            def flit(v, digits):
                t = f"{v:.{digits}g}"
                return t + ("f" if ("." in t or "e" in t or "E" in t) else ".0f")
            pts = ", ".join(f"{{ {r:.4f}f, {g:.6g}f, {a:.5f}f, {p:.4f}f, {ai:.4f}f, {flit(ag, 6)} }}" for (r, g, a, p, ai, ag) in table[law][wave])
            lines.append(f"        {{ {pts} }}, // w{wave}")
        lines.append("    },")
    lines += ["};", "} // namespace abd::abdrsys8::plugin::curves", ""]
    OUT.write_text("\n".join(lines), encoding="utf-8")
    print("written", OUT, len("\n".join(lines)), "chars", flush=True)


if __name__ == "__main__":
    import sys
    trim = float(sys.argv[1]) if len(sys.argv) > 1 else 0.0
    tab, rep = calib(trim, save_json=str(CAP / "_state" / "morph_calib_report.json"))
    write_header(tab)
    print("done", len(rep), "points", flush=True)
