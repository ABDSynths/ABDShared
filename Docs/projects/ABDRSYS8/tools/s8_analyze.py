#!/usr/bin/env python3
"""Analysis of the SYSTEM-8 capture corpus (phases 0-6), manifest and recipes.

Usage: python s8_analyze.py [0] [1] [2] [3] [4] [5] [6] [manifest] [recipes]
Writes _state/analysis_<phase>.json, _state/tables_<phase>.md, _captures/SYSTEM-8/manifest.json
and ABDShared/Docs/projects/ABDRSYS8/PRESET_BENCHMARK_RECIPES.json.
"""
from __future__ import annotations
import json
import math
import re
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import s8_capture_lib as L  # noqa: E402
import s8_defs as D  # noqa: E402

STATE = L.CAP / "_state"
DOCS = HERE.parent

_P5 = [0, 32, 64, 96, 127]
_cache = {}


def load(name):
    if name in _cache:
        return _cache[name]
    path = STATE / "_wavpath.tmp"
    rs = _results()
    if name in rs:
        p = rs[name]["wav"]
    else:
        p = None
    w = L.read_wav(p)
    sr = w["sr"]
    ch = w["ch"]
    a = np.frombuffer(w["data"].tobytes(), dtype=np.float32).astype(np.float64).reshape(-1, ch)
    d = {"a": a, "L": a[:, 0], "R": a[:, 1] if ch > 1 else a[:, 0], "sr": sr, "n": len(a),
         "M": 0.5 * (a[:, 0] + a[:, 1]) if ch > 1 else a[:, 0]}
    _cache[name] = d
    return d


_ALL_RES = {}


def _results():
    if not _ALL_RES:
        for f in sorted(STATE.glob("*_results.json")):
            try:
                for r in json.loads(f.read_text()):
                    if r.get("wav"):
                        _ALL_RES[r["name"]] = r
            except Exception:
                pass
    return _ALL_RES


def db(x):
    return float(20.0 * math.log10(max(float(x), 1e-12)))


def rms(x):
    return float(np.sqrt(np.mean(np.square(x)))) if len(x) else 0.0


def seg(d, t0, t1, mono=True):
    sr = d["sr"]
    a = d["M"] if mono else d["a"]
    i0 = max(0, int(t0 * sr)); i1 = min(d["n"], int(t1 * sr))
    return a[i0:i1]


def fft_mag(x, sr, n=None):
    n = n or (1 << int(math.ceil(math.log2(max(len(x) * 2, 2048)))))
    w = np.hanning(len(x))
    sp = np.abs(np.fft.rfft(x * w, n)) * 2.0 / (w.sum() + 1e-20)
    fr = np.fft.rfftfreq(n, 1.0 / sr)
    return fr, sp


def centroid(d, t0=None, t1=None):
    x = d["M"] if t0 is None else seg(d, t0, t1)
    if rms(x) < 1e-6:
        return 0.0
    fr, sp = fft_mag(x, d["sr"])
    return float((fr * sp).sum() / (sp.sum() + 1e-20))


def f0_ac(x, sr, fmin=35.0, fmax=4000.0):
    """FFT autocorrelation pitch estimate."""
    if len(x) < int(sr * 0.05) or rms(x) < 1e-5:
        return 0.0
    x = x - x.mean()
    n = len(x)
    N = 1 << int(math.ceil(math.log2(2 * n)))
    X = np.fft.rfft(x * np.hanning(n), N)
    r = np.fft.irfft(np.abs(X) ** 2, N)[:n]
    r = r / (r[0] + 1e-20)
    lo = int(sr / fmax); hi = min(int(sr / fmin), n - 2)
    if hi <= lo + 2:
        return 0.0
    rr = r[lo:hi]
    mx = float(rr.max())
    if mx <= 0.15:
        return 0.0
    # local maxima only; first local max that reaches 0.9 of the best one
    lm = [i for i in range(1, len(rr) - 1)
          if r[lo + i] > r[lo + i - 1] and r[lo + i] >= r[lo + i + 1] and r[lo + i] >= 0.9 * mx]
    if not lm:
        return 0.0
    k = lo + lm[0]
    a, b, c = r[k - 1], r[k], r[k + 1]
    den = a - 2 * b + c
    delta = 0.5 * (a - c) / den if abs(den) > 1e-12 else 0.0
    delta = max(-0.5, min(0.5, delta))
    return float(sr / (k + delta))


def harm_db(x, sr, f0, nh=8):
    if f0 <= 0 or rms(x) < 1e-6:
        return [None] * nh
    n = 1 << int(math.ceil(math.log2(max(len(x) * 2, 4096))))
    w = np.hanning(len(x))
    sp = np.abs(np.fft.rfft(x * w, n)) * 2.0 / (w.sum() + 1e-20)
    fr = np.fft.rfftfreq(n, 1.0 / sr)
    out = []
    for k in range(1, nh + 1):
        fk = k * f0
        if fk > sr * 0.45:
            out.append(None); continue
        m = (fr >= fk * 0.97) & (fr <= fk * 1.03)
        v = float(sp[m].max()) if m.any() else 0.0
        out.append(round(db(v), 2))
    return out


def welch(x, sr, nfft=8192):
    w = np.hanning(nfft)
    hop = nfft // 2
    if len(x) < nfft:
        x = np.pad(x, (0, nfft - len(x)))
    acc = None
    cnt = 0
    for i in range(0, len(x) - nfft + 1, hop):
        s = x[i:i + nfft] * w
        P = np.abs(np.fft.rfft(s)) ** 2
        acc = P if acc is None else acc + P
        cnt += 1
    P = acc / (cnt * sr * np.sum(w * w))
    fr = np.fft.rfftfreq(nfft, 1.0 / sr)
    return fr, 10 * np.log10(P + 1e-30)


def smooth_db(fr, dbp, fmin, fmax, width_oct=0.08):
    """Median smoothing in log-frequency bands."""
    out = np.empty_like(dbp)
    for i in range(len(fr)):
        f = fr[i]
        if f <= 0:
            out[i] = dbp[i]; continue
        m = (fr >= f * 2 ** (-width_oct)) & (fr <= f * 2 ** width_oct)
        out[i] = np.median(dbp[m]) if m.any() else dbp[i]
    return out


def _percentile_freq(fr, dbp, p, lo=20.0, hi=18000.0):
    m = (fr >= lo) & (fr <= hi)
    P = 10 ** (dbp[m] / 10.0)
    c = np.cumsum(P)
    c = c / (c[-1] + 1e-30)
    return float(np.interp(p, c, fr[m]))


def lpf_stats(fr, dbp):
    """Percentile frequencies of the integrated PSD (f50 ~ median energy frequency) plus
    resonance peak height measured against the lowest octave band."""
    f10 = _percentile_freq(fr, dbp, 0.10)
    f50 = _percentile_freq(fr, dbp, 0.50)
    f90 = _percentile_freq(fr, dbp, 0.90)
    sm = smooth_db(fr, dbp, 100, 16000)
    ab = (fr >= 30) & (fr <= 18000)
    ipk = int(np.argmax(np.where(ab, sm, -999)))
    peak_f = float(fr[ipk])
    ref_m = (fr >= 20) & (fr <= max(45.0, min(60.0, 0.4 * f50)))
    ref = float(np.median(dbp[ref_m])) if ref_m.any() else float(np.median(dbp[:8]))
    peak_boost = float(sm[ipk] - ref)
    f1 = max(2.0 * f50, f90)
    ms = (fr >= f1) & (fr <= min(16000, fr[-1]))
    slope = float(np.polyfit(np.log2(fr[ms]), np.minimum(dbp[ms], 200), 1)[0]) if (ms.sum() > 8 and f1 < 16000) else float("nan")
    return {"f10Hz": round(f10, 1), "f50Hz": round(f50, 1), "f90Hz": round(f90, 1), "refDb": round(ref, 2),
            "peakHz": round(peak_f, 1), "peakBoostDb": round(peak_boost, 2), "slopeDbOct": round(slope, 2)}


def hpf_stats(fr, dbp):
    m = (fr >= 8000) & (fr <= 16000)
    ref = float(np.median(dbp[m]))
    sm = smooth_db(fr, dbp, 40, 16000)
    idx = np.where((fr >= 30) & (fr <= 16000) & (sm >= ref - 3.0))[0]
    corner = float(fr[idx[0]]) if len(idx) else float("nan")
    ms = (fr >= 25) & (fr <= max(corner * 0.6, 40.0)) if np.isfinite(corner) else (fr >= 25) & (fr <= 200)
    slope = float(np.polyfit(np.log2(fr[ms]), dbp[ms], 1)[0]) if ms.sum() > 8 else float("nan")
    return {"refDb": round(ref, 2), "cornerHz": round(corner, 1), "slopeBelowCornerDbOct": round(slope, 2)}


def band_db(fr, dbp, f1, f2):
    m = (fr >= f1) & (fr <= f2)
    return float(10 * np.log10(np.mean(10 ** (dbp[m] / 10.0)))) if m.any() else -240.0


def env_db(d, t0=0.0, t1=None, hop=0.004, win=0.008):
    x = d["M"]
    sr = d["sr"]
    t1 = t1 if t1 is not None else d["n"] / sr
    i0 = int(t0 * sr); i1 = min(d["n"], int(t1 * sr))
    h = max(1, int(hop * sr)); w = max(2, int(win * sr))
    seg_ = x[i0:i1]
    if len(seg_) < w:
        return np.array([]), np.array([])
    # sliding RMS via cumsum
    c = np.cumsum(np.concatenate(([0.0], seg_ * seg_)))
    idx = np.arange(0, len(seg_) - w, h)
    ms = (c[idx + w] - c[idx]) / w
    t = t0 + (idx + w / 2.0) / sr
    return t, 10 * np.log10(ms + 1e-24)


def t_cross(t, y, level, start=0, rising=False, end=None):
    """First time (from index start) where y crosses level (rising: below->above)."""
    end = len(y) if end is None else end
    for i in range(start + 1, end):
        if rising and y[i - 1] < level <= y[i]:
            return float(t[i - 1] + (level - y[i - 1]) / (y[i] - y[i - 1] + 1e-12) * (t[i] - t[i - 1]))
        if (not rising) and y[i - 1] > level >= y[i]:
            return float(t[i - 1] + (y[i - 1] - level) / (y[i - 1] - y[i] + 1e-12) * (t[i] - t[i - 1]))
    return None


def tables_md(title, rows, cols=None, headers=None):
    if not rows:
        return ""
    cols = cols or list(rows[0].keys())
    headers = headers or cols
    out = [f"### {title}", "", "| " + " | ".join(headers) + " |", "|" + "|".join(["---"] * len(cols)) + "|"]
    for r in rows:
        vals = []
        for c in cols:
            v = r.get(c)
            if isinstance(v, float):
                vals.append(f"{v:.2f}" if abs(v) < 1000 else f"{v:.1f}")
            elif v is None:
                vals.append("—")
            else:
                vals.append(str(v))
        out.append("| " + " | ".join(vals) + " |")
    return "\n".join(out) + "\n"


def nm(take):
    short = take
    for p in ("05_complex_presets", "01_oscillators", "02_filters", "03_envelopes_lfo", "04_effects", "00_probe"):
        if short.startswith(p):
            short = short[len(p) + 1:]
    return short


def rs(name):
    return _results()[name]


# ---------------------------------------------------------------- Phase 0
def analyze0():
    out = {"tables": {}, "notes": []}
    t_ref = "00_transport_vst2"
    rows = []
    for k, r in rs_all("00_transport_vst2"):
        m = r["metrics"]
        rows.append({"take": k, "rmsDb": round(r["rmsDb"], 2), "peakDb": round(r["peakDb"], 2),
                     "centroidHz": round(m["spectralCentroidHz"], 0), "rolloff95Hz": round(m["spectralRolloff95Hz"], 0),
                     "stereoCorr": round(m["stereoCorr"], 3)})
    out["tables"]["transport_vst2"] = rows
    rows = []
    for k, r in rs_all("00_transport_vst3"):
        m = r["metrics"]
        rows.append({"take": k, "rmsDb": round(r["rmsDb"], 2), "peakDb": round(r["peakDb"], 2),
                     "centroidHz": round(m["spectralCentroidHz"], 0), "rolloff95Hz": round(m["spectralRolloff95Hz"], 0),
                     "stereoCorr": round(m["stereoCorr"], 3)})
    out["tables"]["transport_vst3"] = rows
    rows = []
    for k, r in rs_all("00_probe"):
        m = r["metrics"]
        rows.append({"take": k, "rmsDb": round(r["rmsDb"], 2), "centroidHz": round(m["spectralCentroidHz"], 0),
                     "rolloff95Hz": round(m["spectralRolloff95Hz"], 0)})
    out["tables"]["probe"] = rows
    return out


def rs_all(phase):
    pref = phase + "_"
    out = []
    for name, r in sorted(_results().items()):
        if r.get("phase", "").startswith(pref) or (STATE / (phase + "_results.json")).exists() and name in _names(phase):
            out.append((name, r))
    return out


def _names(phase):
    p = STATE / (phase + "_results.json")
    if not p.exists():
        return set()
    return {x["name"] for x in json.loads(p.read_text())}


# ---------------------------------------------------------------- Phase 1
def analyze1():
    out = {"tables": {}}
    # OSC1 var x wave x notes
    rows = []
    for var in range(1, 5):
        for wave in range(6):
            for note in (36, 45, 48, 69):
                name = f"o1_v{var}_w{wave}_n{note}"
                if name not in _results():
                    continue
                d = load(name)
                x = seg(d, 0.15, 0.55)
                f = f0_ac(x, d["sr"])
                h = harm_db(x, d["sr"], f, 6)
                pwm = None
                if wave in (1, 4) and h[0] is not None and h[1] is not None and f > 0:
                    ratio = 10 ** ((h[1] - h[0]) / 20.0)
                    if ratio <= 4.0:
                        pwm = round(100.0 * math.acos(min(1.0, ratio / 4.0)) / math.pi, 1)
                rows.append({"var": var, "wave": wave, "note": note, "f0Hz": round(f, 1),
                             "rmsDb": round(db(rms(x)), 2), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                             "h1db": h[0], "h2db": h[1], "h3db": h[2], "h4db": h[3], "pwmPct": pwm})
    out["tables"]["o1_var_wave_note"] = rows
    # Color sweep
    rows = []
    for name, var, wave, c in _parse("o1col_v([1-4])_w([0-5])_c([0-9]+)", "01_oscillators"):
        if name not in _results():
            continue
        d = load(name)
        x = seg(d, 0.15, 0.55)
        f = f0_ac(x, d["sr"])
        h = harm_db(x, d["sr"], f, 5)
        rows.append({"var": int(var), "wave": int(wave), "colorCC": int(c), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "h2relDb": (round(h[1] - h[0], 2) if h[0] is not None and h[1] is not None else None),
                     "h3relDb": (round(h[2] - h[0], 2) if h[0] is not None and h[2] is not None else None),
                     "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["o1_color"] = rows
    # OSC2 var x wave
    rows = []
    for name, var, wave in _parse("o2_v([1-4])_w([0-5])", "01_oscillators"):
        if name not in _results():
            continue
        d = load(name)
        x = seg(d, 0.15, 0.55)
        f = f0_ac(x, d["sr"])
        h = harm_db(x, d["sr"], f, 6)
        pwm = None
        if int(wave) in (1, 4) and h[0] is not None and h[1] is not None:
            ratio = 10 ** ((h[1] - h[0]) / 20.0)
            if ratio <= 4.0:
                pwm = round(100.0 * math.acos(min(1.0, ratio / 4.0)) / math.pi, 1)
        rows.append({"var": int(var), "wave": int(wave), "f0Hz": round(f, 1), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "h1db": h[0], "h2db": h[1], "h3db": h[2], "pwmPct": pwm, "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["o2_var_wave"] = rows
    # Cross-Mod
    rows = []
    for name, kind, cc in _parse("xmod_(var1|fm)_([0-9]+)", "01_oscillators"):
        if name not in _results():
            continue
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, sp = fft_mag(x, d["sr"])
        # spectral spread: std of frequency weighted by magnitude
        m = fr >= 40
        w = sp[m]
        f = fr[m]
        mean = (f * w).sum() / (w.sum() + 1e-20)
        spread = math.sqrt(((f - mean) ** 2 * w).sum() / (w.sum() + 1e-20))
        idx = np.where(m)[0][np.argmax(sp[m])]
        rows.append({"kind": kind, "cc52": int(cc), "f0peakHz": round(float(fr[idx]), 1), "spreadHz": round(spread, 0),
                     "centroidHz": round(centroid(d, 0.15, 0.55), 0), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["xmod"] = rows
    # Ring
    rows = []
    for name in ("ring_off", "ring_on"):
        if name not in _results():
            continue
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, sp = fft_mag(x, d["sr"])
        m = fr >= 40
        fm = fr[m]; sm = sp[m]
        pk = []
        for _ in range(3):
            i = int(np.argmax(sm))
            pk.append((round(float(fm[i]), 1), round(db(float(sm[i])), 2)))
            lo = max(0, i - 12); hi = min(len(sm), i + 13)
            sm[lo:hi] = 0.0
        rows.append({"take": name, "topPeak1Hz": pk[0][0], "topPeak1Db": pk[0][1], "topPeak2Hz": pk[1][0],
                     "topPeak2Db": pk[1][1], "topPeak3Hz": pk[2][0], "topPeak3Db": pk[2][1],
                     "centroidHz": round(centroid(d, 0.15, 0.55), 0), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["ring"] = rows
    # Sync
    rows = []
    for name in ("sync_off_c64",) + tuple(f"sync_on_c{m}" for m in (11, 16, 22)):
        if name not in _results():
            continue
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, sp = fft_mag(x, d["sr"])
        m = fr >= 40
        pk = fr[m][np.argmax(sp[m])]
        rows.append({"take": name, "f0peakHz": round(float(pk), 1), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["sync"] = rows
    # OSC3 waves / tune / color
    rows = []
    for name, w in _parse("o3_w([0-5])$", "01_oscillators"):
        d = load(name)
        x = seg(d, 0.15, 0.55)
        f = f0_ac(x, d["sr"])
        fr, sp = fft_mag(x, d["sr"])
        m = fr >= 30
        pk = float(fr[m][np.argmax(sp[m])])
        rows.append({"wave": int(w), "f0Hz": round(f, 1), "f0peakHz": round(pk, 1), "ratioToC3": round(pk / 130.81, 3),
                     "centroidHz": round(centroid(d, 0.15, 0.55), 0), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["osc3_wave"] = rows
    rows = []
    for name, c in _parse("o3tune_([0-9]+)$", "01_oscillators"):
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, sp = fft_mag(x, d["sr"])
        m = fr >= 30
        pk = float(fr[m][np.argmax(sp[m])])
        rows.append({"tuneCC": int(c), "f0peakHz": round(pk, 1), "centsVsCC64": None})
    ref = next((r["f0peakHz"] for r in rows if r["tuneCC"] == 64), None)
    for r in rows:
        r["centsVsCC64"] = round(1200 * math.log2(r["f0peakHz"] / ref), 1) if ref else None
    out["tables"]["osc3_tune"] = rows
    rows = []
    for name, c in _parse("o3col_([0-9]+)$", "01_oscillators"):
        d = load(name)
        x = seg(d, 0.15, 0.55)
        h = harm_db(x, d["sr"], 130.81, 4)
        rows.append({"colorCC": int(c), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "h2relDb": (round(h[1] - h[0], 2) if h[1] is not None and h[0] is not None else None),
                     "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["osc3_color"] = rows
    # Fine / coarse
    for key, pref in (("fine1", "fine1_"), ("fine2", "fine2_")):
        rows = []
        base = None
        for name in sorted(_results(), key=_tail_int):
            if not name.startswith(pref) or _results()[name].get("phase") != "01_oscillators":
                continue
            d = load(name)
            x = seg(d, 0.15, 0.55)
            fr, sp = fft_mag(x, d["sr"])
            m = fr >= 30
            pk = float(fr[m][np.argmax(sp[m])])
            if base is None and pk > 100:
                base = pk
            rows.append({"cc": _tail_int(name), "f0Hz": round(pk, 1), "cents": None})
        ref = next((r["f0Hz"] for r in rows if r["cc"] == 64), rows[0]["f0Hz"] if rows else 0)
        for r in rows:
            r["cents"] = round(1200 * math.log2(r["f0Hz"] / ref), 1) if ref else None
        out["tables"][key] = rows
    # Coarse (from phase-0 probe: p_coarse1_*, p_coarse2_*)
    rows = []
    for name in sorted(_results()):
        if name.startswith("p_coarse1_") or name.startswith("p_coarse2_"):
            d = load(name)
            x = seg(d, 0.15, 0.55)
            fr, sp = fft_mag(x, d["sr"])
            m = fr >= 30
            pk = float(fr[m][np.argmax(sp[m])])
            rows.append({"which": "osc1" if name.startswith("p_coarse1") else "osc2", "cc": _tail_int(name),
                         "f0Hz": round(pk, 1)})
    out["tables"]["coarse"] = rows
    # Mixer
    for src, pref in (("osc1", "mix_o1_"), ("osc2", "mix_o2_"), ("osc3", "mix_o3_"), ("noise", "mix_noise_")):
        rows = []
        for name in sorted(_results()):
            if name.startswith(pref) and _results()[name].get("phase") == "01_oscillators":
                d = load(name)
                x = seg(d, 0.15, 0.55)
                rows.append({"cc": _tail_int(name), "rmsDb": round(db(rms(x)), 2), "peakDb": round(db(np.max(np.abs(x))), 2)})
        out["tables"]["mixer_" + src] = rows
    rows = []
    for name in ("mix_sum_o1o2", "mix_sum_o1o2o3", "mix_sum_all", "mix_sum_all_lvl127"):
        if name in _results():
            d = load(name)
            x = seg(d, 0.15, 0.55)
            rows.append({"take": name, "rmsDb": round(db(rms(x)), 2), "peakDb": round(db(np.max(np.abs(x))), 2),
                         "crestDb": round(db(np.max(np.abs(x))) - db(rms(x)), 2),
                         "clipSamples": int((np.abs(d["a"]) >= 0.999).sum())})
    out["tables"]["mixer_sum"] = rows
    rows = []
    for name in ("noise_white", "noise_pink"):
        if name in _results():
            d = load(name)
            x = seg(d, 0.15, 0.55)
            fr, dbp = welch(x, d["sr"], 8192)
            ms = (fr >= 200) & (fr <= 8000)
            slope = float(np.polyfit(np.log2(fr[ms]), dbp[ms], 1)[0])
            rows.append({"take": name, "centroidHz": round(centroid(d, 0.15, 0.55), 0), "slopeDbOct": round(slope, 2),
                         "rmsDb": round(db(rms(x)), 2), "corr": round(rs(name)["metrics"]["stereoCorr"], 3)})
    out["tables"]["noise"] = rows
    return out


def _tail_int(name):
    m = re.search(r"_?(\d+)$", name)
    return int(m.group(1)) if m else 0


def _sorted_with(phase):
    names = sorted(_results())
    return [n for n in names if n in _names(phase) or _results()[n].get("phase") == phase]


def _parse(pattern, phase):
    out = []
    rx = re.compile(pattern)
    for n in _sorted_with(phase) if phase != "01_oscillators" else sorted(_results()):
        if _results()[n].get("phase") != phase and n not in _names(phase):
            continue
        m = rx.fullmatch(n)
        if m:
            out.append((n,) + m.groups())
    return out


# ---------------------------------------------------------------- Phase 2
def analyze2():
    out = {"tables": {}}
    rows = []
    for name, src, c, r in _parse("flt_(noise|saw)_lp24_c([0-9]+)_r([0-9]+)", "02_filters"):
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, dbp = welch(x, d["sr"], 8192)
        st = lpf_stats(fr, dbp)
        rows.append({"src": src, "cutoffCC": int(c), "resoCC": int(r), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "f10Hz": st["f10Hz"], "f50Hz": st["f50Hz"], "f90Hz": st["f90Hz"], "peakHz": st["peakHz"],
                     "peakBoostDb": st["peakBoostDb"], "slopeDbOct": st["slopeDbOct"],
                     "bass40_100Db": round(band_db(fr, dbp, 40, 100), 2), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["cutoff_res"] = rows
    # auto-osc
    rows = []
    for name, r, c in _parse("flt_autoosc_r([0-9]+)_c([0-9]+)", "02_filters"):
        d = load(name)
        x = seg(d, 0.3, 0.95)
        fr, sp = fft_mag(x, d["sr"])
        m = fr >= 30
        pk = float(fr[m][np.argmax(sp[m])])
        rows.append({"resoCC": int(r), "cutoffCC": int(c), "peakHz": round(pk, 1), "rmsDb": round(db(rms(x)), 2),
                     "centroidHz": round(centroid(d, 0.3, 0.95), 0)})
    out["tables"]["autoosc"] = rows
    # keytrack
    rows = []
    for name, k, n in _parse("flt_key_k([0-9]+)_n([0-9]+)", "02_filters"):
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, dbp = welch(x, d["sr"], 8192)
        st = lpf_stats(fr, dbp)
        rows.append({"keyCC": int(k), "note": int(n), "f50Hz": st["f50Hz"], "peakHz": st["peakHz"],
                     "centroidHz": round(centroid(d, 0.15, 0.55), 0), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["keytrack"] = rows
    # variations x types x cutoff (saw)
    rows = []
    for name, v, t, c in _parse("flt_v([1-8])_t([0-5])_c([0-9]+)", "02_filters"):
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, dbp = welch(x, d["sr"], 8192)
        st = lpf_stats(fr, dbp)
        rows.append({"var": int(v), "typeIdx": int(t), "cutoffCC": int(c), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "f50Hz": st["f50Hz"], "peakHz": st["peakHz"], "peakBoostDb": st["peakBoostDb"],
                     "slopeDbOct": st["slopeDbOct"],
                     "bass40_100Db": round(band_db(fr, dbp, 40, 100), 2), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["var_type_cutoff"] = rows
    # HPF
    rows = []
    for name, c in _parse("hpf_c([0-9]+)", "02_filters"):
        d = load(name)
        x = seg(d, 0.15, 0.55)
        fr, dbp = welch(x, d["sr"], 8192)
        st = hpf_stats(fr, dbp)
        rows.append({"hpfCC": int(c), "cornerHz": st["cornerHz"], "slopeBelowCornerDbOct": st["slopeBelowCornerDbOct"],
                     "centroidHz": round(centroid(d, 0.15, 0.55), 0), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["hpf"] = rows
    return out


# ---------------------------------------------------------------- Phase 3
def _cent_frame(x, sr):
    if rms(x) < 1e-5:
        return 0.0
    fr, sp = fft_mag(x, sr)
    return float((fr * sp).sum() / (sp.sum() + 1e-20))


def _cent_track(d, t0, t1, hop=0.01, win=0.03):
    sr = d["sr"]
    ts = []; cs = []
    tt = t0
    tlim = min(t1, d["n"] / sr - 0.002)
    while tt + win <= tlim:
        cs.append(_cent_frame(seg(d, tt, tt + win), sr))
        ts.append(tt + win / 2.0)
        tt += hop
    return np.array(ts), np.array(cs)


def _f0_track(d, t0, t1, hop=0.01, win=0.15, fmin=22.0, fmax=6000.0):
    sr = d["sr"]
    ts = []; fs = []
    tt = t0
    tlim = min(t1, d["n"] / sr - 0.002)
    while tt + win <= tlim:
        fs.append(f0_ac(seg(d, tt, tt + win), sr, fmin, fmax))
        ts.append(tt + win / 2.0)
        tt += hop
    ts = np.array(ts); fs = np.array(fs)
    m = fs > 0
    if m.sum() >= 2:
        fs = np.interp(ts, ts[m], fs[m])
    for _ in range(2):
        if len(fs) >= 5:
            g = fs.copy()
            for i in range(2, len(fs) - 2):
                g[i] = np.median(fs[i - 2:i + 3])
            fs = g
    return ts, fs


def analyze3():
    out = {"tables": {}}
    ENV = [0, 16, 32, 48, 64, 80, 96, 112, 127]
    P5L = [0, 32, 64, 96, 127]

    def T(prefix, v):
        n = f"f3_{prefix}_{v}"
        return n if n in _results() else f"{prefix}_{v}"

    # ---- Amp ADSR
    rows = []
    for v in ENV:
        nm = T("amp_a", v); d = load(nm)
        gate = 2.5 if nm.startswith("f3_") else 0.8
        t, e = env_db(d, 0.0, gate + 0.05, hop=0.002, win=0.004)
        m = t <= gate
        pk = float(e[m].max()); idx = np.where(m)[0]
        ipk = int(idx[np.argmax(e[m])])
        capped = bool(ipk >= idx[-1] - int(0.02 / 0.002))
        if v == 0:
            a = 0.0
        else:
            t10 = t_cross(t, e, pk - 20.0, 0, True, ipk + 1)
            t90 = t_cross(t, e, pk - 0.915, 0, True, ipk + 1)
            a = round((t90 - t10) * 1000.0, 1) if (t10 is not None and t90 is not None) else None
        rows.append({"stage": "attack", "cc": v, "peakDb": round(pk, 2), "attack10_90ms": a,
                     "cappedAtGate": capped})
    for v in ENV:
        nm = T("amp_d", v); d = load(nm)
        gate = 3.6 if nm.startswith("f3_") else 0.3
        t, e = env_db(d, 0.0, gate + 0.02, hop=0.004, win=0.008)
        m = t <= gate
        idx = np.where(m)[0]
        seg_i = idx[t[idx] <= min(0.2, gate)]
        pk = float(e[seg_i].max()); ipk = int(seg_i[np.argmax(e[seg_i])])
        t20 = t_cross(t, e, pk - 20.0, ipk, False, int(idx[-1]) + 1)
        t40 = t_cross(t, e, pk - 40.0, ipk, False, int(idx[-1]) + 1)
        rows.append({"stage": "decay", "cc": v, "peakDb": round(pk, 2),
                     "decayTo20ms": round((t20 - t[ipk]) * 1000.0, 1) if t20 is not None else None,
                     "decayTo40ms": round((t40 - t[ipk]) * 1000.0, 1) if t40 is not None else None,
                     "cappedAtGate": bool(t20 is None or (t20 - t[ipk]) > gate - 0.06)})
    for v in ENV:
        d = load(f"amp_s_{v}")
        t, e = env_db(d, 0.0, 0.85, hop=0.004, win=0.008)
        sus = float(np.median(e[int(0.45 / 0.004):int(0.62 / 0.004)]))
        rows.append({"stage": "sustain", "cc": v, "sustainAbsDb": round(sus, 2)})
    for v in ENV:
        d = load(f"amp_r_{v}")
        gate = 0.3
        t, e = env_db(d, 0.0, min(d["n"] / d["sr"], 2.95), hop=0.004, win=0.008)
        i0 = int((gate + 0.01) / 0.004)
        lvl = float(np.median(e[max(0, i0 - 10):i0]))
        if v == 0:
            rows.append({"stage": "release", "cc": v, "noteOffDb": round(lvl, 2),
                         "releaseTo20ms": 0.0, "releaseTo60ms": 0.0, "cappedAtEnd": False})
            continue
        t20 = t_cross(t, e, lvl - 20.0, i0, False)
        t60 = t_cross(t, e, lvl - 60.0, i0, False)
        rows.append({"stage": "release", "cc": v, "noteOffDb": round(lvl, 2),
                     "releaseTo20ms": round((t20 - gate) * 1000.0, 1) if t20 is not None else None,
                     "releaseTo60ms": round((t60 - gate) * 1000.0, 1) if t60 is not None else None,
                     "cappedAtEnd": bool(t60 is None or (t60 - gate) > 2.5)})
    out["tables"]["amp_adsr"] = rows

    # ---- Filter ADSR (spectral-centroid envelope)
    frows = []
    for v in ENV:
        d = load(f"fenv_a_{v}")
        gate = 0.8
        ts, cs = _cent_track(d, 0.0, gate - 0.01)
        base = float(np.median(cs[(ts >= 0.01) & (ts <= 0.04)]))
        m = (ts >= 0.04) & (ts <= gate - 0.03)
        idx = np.where(m)[0]
        pk = float(cs[idx].max()); ipk = int(idx[np.argmax(cs[idx])])
        c10 = t_cross(ts, cs, base + 0.1 * (pk - base), 0, True, ipk + 1)
        c90 = t_cross(ts, cs, base + 0.9 * (pk - base), 0, True, ipk + 1)
        frows.append({"stage": "attack", "cc": v, "cBaseHz": round(base, 0), "cPeakHz": round(pk, 0),
                      "t10_90ms": round((c90 - c10) * 1000.0, 1) if (c10 is not None and c90 is not None) else None,
                      "cappedAtGate": bool(ts[ipk] >= gate - 0.05)})
    for v in ENV:
        d = load(f"fenv_d_{v}")
        gate = 0.3
        ts, cs = _cent_track(d, 0.0, gate - 0.005)
        pk = float(np.median(cs[(ts >= 0.008) & (ts <= 0.035)]))
        end = float(np.median(cs[(ts >= gate - 0.06) & (ts <= gate - 0.012)]))
        i0 = int(np.searchsorted(ts, 0.04))
        t50 = t_cross(ts, cs, end + 0.5 * (pk - end), i0, False)
        t10 = t_cross(ts, cs, end + 0.1 * (pk - end), i0, False)
        frows.append({"stage": "decay", "cc": v, "cPeakHz": round(pk, 0), "cEndHz": round(end, 0),
                      "t50ms": round((t50 - ts[i0]) * 1000.0, 1) if t50 is not None else None,
                      "t90ms": round((t10 - ts[i0]) * 1000.0, 1) if t10 is not None else None,
                      "cappedAtGate": bool(t10 is None)})
    for v in ENV:
        d = load(f"fenv_s_{v}")
        ts, cs = _cent_track(d, 0.0, 0.63)
        pk = float(np.median(cs[(ts >= 0.008) & (ts <= 0.035)]))
        sus = float(np.median(cs[(ts >= 0.45) & (ts <= 0.62)]))
        frows.append({"stage": "sustain", "cc": v, "cPeakHz": round(pk, 0), "cSustainHz": round(sus, 0)})
    for v in ENV:
        nm = T("fenv_r", v); d = load(nm)
        gate = 0.3
        ts, cs = _cent_track(d, 0.0, min(d["n"] / d["sr"], 3.5) - 0.01)
        off = float(np.median(cs[(ts >= gate - 0.09) & (ts <= gate - 0.01)]))
        end = float(np.median(cs[ts >= ts[-1] - 0.2]))
        i0 = int(np.searchsorted(ts, gate + 0.01))
        if off - end > 20:
            l50 = end + 0.5 * (off - end)
            l15 = end + 0.15 * (off - end)
            t50 = t_cross(ts, cs, l50, i0, False)
            t15 = t_cross(ts, cs, l15, i0, False)
        else:
            t50 = None; t15 = None
        frows.append({"stage": "release", "cc": v, "cNoteOffHz": round(off, 0), "cEndHz": round(end, 0),
                      "t50ms": round((t50 - gate) * 1000.0, 0) if t50 is not None else None,
                      "t85ms": round((t15 - gate) * 1000.0, 0) if t15 is not None else None,
                      "cappedAtEnd": bool(t15 is None)})
    out["tables"]["filter_adsr_centroid"] = frows

    rows = []
    for v in P5L:
        d = load(f"fenv_depth_{v}")
        ts, cs = _cent_track(d, 0.0, 0.68)
        pk = float(cs[(ts >= 0.05) & (ts <= 0.25)].max()) if ((ts >= 0.05) & (ts <= 0.25)).any() else 0.0
        hold = float(np.median(cs[(ts >= 0.35) & (ts <= 0.62)]))
        rows.append({"depthCC": v, "cPeakHz": round(pk, 0), "cHoldHz": round(hold, 0)})
    out["tables"]["fenv_depth"] = rows

    # ---- Pitch env (short-time FFT peak; 40 ms window)
    def fft_peak_track(d, t0, t1, win=0.04, hop=0.01):
        sr = d["sr"]; ts = []; fs = []
        tt = t0
        lim = min(t1, d["n"] / sr - 0.01)
        while tt + win <= lim:
            x = seg(d, tt, tt + win)
            if rms(x) < 1e-5:
                f = 0.0
            else:
                fr, sp = fft_mag(x, sr, 16384)
                m = (fr >= 20) & (fr <= 5000)
                fm = fr[m]; sm = sp[m]
                i = int(np.argmax(sm))
                if 0 < i < len(sm) - 1:
                    a, b, c = sm[i - 1], sm[i], sm[i + 1]
                    den = a - 2 * b + c
                    dl = 0.5 * (a - c) / den if abs(den) > 1e-20 else 0.0
                    f = float(fm[i] + dl * (fm[1] - fm[0]))
                else:
                    f = float(fm[i])
            ts.append(tt + win / 2.0); fs.append(f); tt += hop
        ts = np.array(ts); fs = np.array(fs)
        st = np.where(fs > 0, 100.0 * np.log2(np.maximum(fs, 1.0) / 130.81) * (12.0 / 12.0), 0.0) * (12.0 / 12.0)
        st = 12.0 * np.log2(np.maximum(fs, 1.0) / 130.81)
        return ts, fs, st

    rows = []
    for v in P5L:
        d = load(f"penv_amt_{v}")
        ts, fs, st = fft_peak_track(d, 0.005, 0.70, win=0.04, hop=0.01)
        m = ts <= 0.25
        if m.any() and float(np.max(np.abs(st[m]))) > 0:
            im = int(np.argmax(np.abs(np.where(m, st, 0.0))))
            pk = float(st[im]); pkf = float(fs[im])
        else:
            pk = None; pkf = None
        late = st[(ts >= 0.40) & (ts <= 0.62)]
        rows.append({"stage": "amt", "cc": v, "peakSemitones": round(pk, 1) if pk is not None else None,
                     "f0AtPeakHz": round(pkf, 1) if pkf is not None else None,
                     "semitonesAt0_5s": round(float(np.median(late)), 1) if len(late) else None})
    for v in P5L:
        d = load(f"penv_a_{v}")
        ts, fs, st = fft_peak_track(d, 0.005, 0.70, win=0.04, hop=0.005)
        pk = float(st.max()); ipk = int(np.argmax(st))
        t90 = t_cross(ts, st, 0.9 * pk, 0, True, ipk + 1) if pk > 0 else None
        rows.append({"stage": "attack", "cc": v, "peakSemitones": round(pk, 1),
                     "attackTo90ms": round((t90 - 0.025) * 1000.0, 0) if t90 is not None else None,
                     "cappedAtGate": bool(pk <= 0 or ipk >= len(ts) - 3)})
    for v in P5L:
        d = load(f"penv_d_{v}")
        ts, fs, st = fft_peak_track(d, 0.005, 0.70, win=0.04, hop=0.005)
        pk = float(st.max()); ipk = int(np.argmax(st))
        t50 = t_cross(ts, st, 0.5 * pk, ipk, False) if pk > 0 else None
        t10 = t_cross(ts, st, 0.1 * pk, ipk, False) if pk > 0 else None
        rows.append({"stage": "decay", "cc": v, "peakSemitones": round(pk, 1),
                     "decayTo50ms": round((t50 - ts[ipk]) * 1000.0, 0) if t50 is not None else None,
                     "decayTo10ms": round((t10 - ts[ipk]) * 1000.0, 0) if t10 is not None else None,
                     "cappedAtGate": bool(pk > 0 and t10 is None)})
    out["tables"]["pitch_env"] = rows

    # ---- LFO rate (amp tremolo; RMS window = one signal period, hysteresis crossings)
    rows = []
    for var in (1, 2, 3):
        for v in ENV:
            nm = f"lfo_rate_v{var}_{v}"
            if var == 1 and f"f3_lfo_rate_v1_{v}" in _results():
                nm = f"f3_lfo_rate_v1_{v}"
            if nm not in _results():
                continue
            d = load(nm)
            gate = 13.8 if nm.startswith("f3_") else 1.85
            sr = d["sr"]
            x = d["M"][int(0.15 * sr):int((gate - 0.02) * sr)]
            hop = 0.001
            h = int(hop * sr); w = int(round(sr / 130.81))
            c = np.cumsum(np.concatenate(([0.0], x * x)))
            idx = np.arange(0, len(x) - w, h)
            e = np.sqrt((c[idx + w] - c[idx]) / w)
            e = e / (np.max(e) + 1e-12)
            depth = float(np.percentile(e, 95) - np.percentile(e, 5))
            y = e - np.median(e)
            rate = None; jit = None; ncyc = 0
            if depth >= 0.08:
                thr = 0.3 * depth; state = 0; ups = []
                for i in range(len(y)):
                    if state <= 0 and y[i] > thr:
                        ups.append(i); state = 1
                    elif state == 1 and y[i] < -thr:
                        state = 0
                ncyc = max(0, len(ups) - 1)
                if ncyc >= 2:
                    per = np.diff(np.array(ups)) * hop
                    rate = round(1.0 / float(np.median(per)), 2)
                    jit = round(float(np.std(per) / np.median(per)), 3)
            rows.append({"lfoVar": var, "rateCC": v, "rateHz": rate, "ampDepthRel": round(depth, 3),
                         "cycles": ncyc, "periodJitterRel": jit, "durationS": round(gate - 0.17, 2)})
    out["tables"]["lfo_rate"] = rows

    # ---- LFO fade (tremolo depth growth, sliding 0.3 s windows while gate is held)
    rows = []
    for v in ENV:
        d = load(f"lfo_fade_{v}")
        t, e = env_db(d, 0.1, 2.72, hop=0.005, win=0.01)
        win = int(0.3 / 0.005)
        step = int(0.05 / 0.005)
        dep = []
        for i in range(0, len(e) - win, step):
            w = e[i:i + win]
            dep.append((t[i + win // 2], float(np.percentile(w, 95) - np.percentile(w, 5))))
        fin = float(np.median([x[1] for x in dep[-5:]])) if dep else 0.0
        tf = next((x[0] - 0.15 for x in dep if x[1] >= 0.9 * fin), None) if dep else None
        rows.append({"fadeCC": v, "finalDepthDb": round(fin, 2),
                     "fadeTo90pctMs": round((tf - 0.1) * 1000.0, 0) if tf is not None else None,
                     "firstWinDepthDb": round(dep[0][1], 2) if dep else None})
    mfin = max([r["finalDepthDb"] for r in rows] or [1.0])
    for r in rows:
        r["cappedAtGate"] = bool(r["finalDepthDb"] < 0.8 * mfin)
    out["tables"]["lfo_fade"] = rows

    # ---- LFO depths (bipolar, CC64 = center = no modulation)
    rows = []
    for v in P5L:
        d = load(f"lfo_dep_pitch_{v}")
        sr = d["sr"]
        x = seg(d, 0.15, 1.55)
        n = 1 << int(np.ceil(np.log2(len(x) * 2)))
        w_ = np.hanning(len(x))
        sp = np.abs(np.fft.rfft(x * w_, n)) ** 2
        fr = np.fft.rfftfreq(n, 1.0 / sr)
        tot = float(sp[(fr >= 20) & (fr <= 15000)].sum())
        band = np.zeros(len(sp), dtype=bool)
        for k in range(1, 80):
            fk = k * 130.81
            if fk > 15000:
                break
            band |= (fr >= fk * 0.96) & (fr <= fk * 1.04)
        tf = float(sp[band].sum() / (tot + 1e-30))
        rows.append({"target": "pitch", "depthCC": v, "tonalEnergyFrac": round(tf, 3)})
    for v in P5L:
        d = load(T("lfo_dep_filter", v))
        ts, cs = _cent_track(d, 0.15, 1.60, hop=0.004, win=0.020)
        cs = cs[cs > 0]
        rows.append({"target": "filter", "depthCC": v,
                     "centroidMinHz": round(float(np.percentile(cs, 5)), 0) if len(cs) else None,
                     "centroidMaxHz": round(float(np.percentile(cs, 95)), 0) if len(cs) else None})
    for v in P5L:
        d = load(f"lfo_dep_amp_{v}")
        t, e = env_db(d, 0.15, 1.60, hop=0.004, win=0.012)
        rows.append({"target": "amp", "depthCC": v,
                     "ampMinDb": round(float(np.percentile(e, 5)), 2),
                     "ampMaxDb": round(float(np.percentile(e, 95)), 2),
                     "ampDepthDb": round(float(np.percentile(e, 95) - np.percentile(e, 5)), 2)})
    out["tables"]["lfo_depth"] = rows

    # ---- Portamento
    # Short takes porta_* for CC5 0..80 (legacy method: note2 G3 at 0.5 s, window 0.4..1.25 s,
    # shared plugin instance). Clean long takes f3p_porta_* for CC5 96/112/127: fresh plugin
    # instance per take, note1 C3 held 0..2.75 s (settles at 130.81 Hz by ~2.0-2.8 s), note2 G3
    # on at 2.5 s (legato onset) held to the end. Times below are measured from the legato
    # note-on (0.5 s for short, 2.5 s for clean long takes).
    F_START = 130.81
    F_TARGET = 196.0
    rows = []
    long_rows = []
    for v in ENV:
        lname = f"f3p_porta_{v}"
        long_mode = lname in _results()
        name = lname if long_mode else f"porta_{v}"
        d = load(name)
        sr = d["sr"]
        dur = d["n"] / sr
        leg = 2.5 if long_mode else 0.5
        ts = []; fs = []
        tt = (leg - 0.2) if long_mode else 0.40
        t_lim = (dur - 0.06) if long_mode else 1.25
        step = 0.01 if long_mode else 0.005
        while tt + 0.05 <= t_lim:
            fs.append(f0_ac(seg(d, tt, tt + 0.05), sr, 60.0, 500.0))
            ts.append(tt + 0.025)
            tt += step
        ts = np.array(ts); fs = np.array(fs)
        m = fs > 0
        if m.sum() >= 3:
            fs = np.interp(ts, ts[m], fs[m])

        def first_cross(ff):
            if len(fs) == 0:
                return None
            for i in range(len(fs)):
                if fs[i] >= ff and all(fs[j] >= ff for j in range(i, min(len(fs), i + 3))):
                    return float(ts[i])
            return None

        def f_at(tq):
            sel = fs[(ts >= tq - 0.05) & (ts <= tq + 0.05)]
            return round(float(np.median(sel)), 1) if len(sel) else None

        t5 = first_cross(0.95 * F_TARGET)
        if long_mode:
            f590 = f_at(leg + 0.09)
            f1100 = f_at(leg + 0.6)
        else:
            f590 = round(float(np.median(fs[(ts >= 0.55) & (ts <= 0.63)])), 1) if len(fs) else None
            f1100 = round(float(np.median(fs[-6:])), 1) if len(fs) else None
        row = {"portaCC": v, "source": name,
               "timeToTarget5pctMs": round((t5 - leg) * 1000.0, 0) if t5 is not None else None,
               "f0At590ms": f590,
               "f0At1100ms": f1100}
        rows.append(row)
        if long_mode:
            def span(frac):
                return F_START + frac * (F_TARGET - F_START)

            def tc(ff):
                t = first_cross(ff)
                return round((t - leg) * 1000.0, 0) if t is not None else None

            far = np.where(np.abs(fs - F_TARGET) > 0.3)[0]
            settle_t = (float(ts[far[-1] + 1]) if len(far) and far[-1] + 1 < len(ts)
                        else (float(ts[0]) if len(far) == 0 else None))
            lr = {"portaCC": v, "take": name, "takeDurMs": round(dur * 1000.0, 0),
                  "legatoAtMs": round(leg * 1000.0, 0),
                  "preLegatoF0Hz": f_at(leg - 0.06),
                  "timeTo50pctSpanMs": tc(span(0.50)), "timeTo90pctSpanMs": tc(span(0.90)),
                  "timeTo95pctSpanMs": tc(span(0.95)), "timeTo99pctSpanMs": tc(span(0.99)),
                  "timeTo95pctTargetHzMs": row["timeToTarget5pctMs"],
                  "timeTo99pctTargetHzMs": tc(0.99 * F_TARGET),
                  "settleMs": (round((settle_t - leg) * 1000.0, 0) if settle_t is not None else None),
                  "f0AtLeg90ms": f590, "f0AtLeg600ms": f1100,
                  "f0AtLeg1s": f_at(leg + 1.0), "f0AtLeg1_5s": f_at(leg + 1.5),
                  "f0AtLeg2s": f_at(leg + 2.0), "f0AtLeg3s": f_at(leg + 3.0),
                  "f0AtLeg5s": f_at(leg + 5.0), "f0EndHz": round(float(np.median(fs[-6:])), 1) if len(fs) else None,
                  "cappedAtEnd": bool(len(fs) == 0 or fs[-1] < 0.95 * F_TARGET),
                  "nanInfCount": int(rs(name)["metrics"].get("nanInfCount") or 0)}
            long_rows.append(lr)
    out["tables"]["portamento"] = rows
    if long_rows:
        out["tables"]["long_portamento"] = long_rows

    # ---- Velocity sens
    rows = []
    for target, pref in (("filter", "vel_flt"), ("amp", "vel_amp")):
        for sens in (0, 64, 127):
            for vel in (32, 64, 96, 127):
                d = load(f"{pref}_s{sens}_v{vel}")
                x = seg(d, 0.15, 0.45)
                rows.append({"target": target, "sensCC": sens, "velocity": vel,
                             "rmsDb": round(db(rms(x)), 2), "centroidHz": round(centroid(d, 0.15, 0.45), 0)})
    out["tables"]["velocity"] = rows

    # ---- Long takes (f3l_*): cells capped by the short windows
    if "f3l_amp_a_96" in _results():
        # 30 ms RMS window (~4 periods of C3): the 4 ms window of the short takes ripples +-3 dB
        # against the 130.8 Hz carrier and biases the near-peak timing (peakDb/attack) for slow attacks.
        rows = []
        for v in (96, 112, 127):
            d = load(f"f3l_amp_a_{v}")
            gate = 9.5
            t, e = env_db(d, 0.0, gate + 0.05, hop=0.004, win=0.030)
            m = t <= gate
            pk = float(e[m].max()); idx = np.where(m)[0]
            ipk = int(idx[np.argmax(e[m])])
            plat = float(np.median(e[m & (t >= gate - 0.5)]))
            t10 = t_cross(t, e, pk - 20.0, 0, True, ipk + 1)
            t90 = t_cross(t, e, pk - 0.915, 0, True, ipk + 1)
            t99 = t_cross(t, e, pk - 0.09, 0, True, ipk + 1)
            a = round((t90 - t10) * 1000.0, 1) if (t10 is not None and t90 is not None) else None
            rows.append({"stage": "attack", "cc": v, "gateS": gate, "plateauDb": round(plat, 2),
                         "attack10_90ms": a,
                         "timeTo99pctMs": round(t99 * 1000.0, 0) if t99 is not None else None,
                         "cappedAtGate": bool(t99 is None)})
        out["tables"]["long_amp_attack"] = rows

        rows = []
        for v in (96, 112, 127):
            d = load(f"f3l_amp_d_{v}")
            gate = 20.0
            t, e = env_db(d, 0.0, gate + 0.02, hop=0.004, win=0.008)
            m = t <= gate
            idx = np.where(m)[0]
            seg_i = idx[t[idx] <= 0.2]
            pk = float(e[seg_i].max()); ipk = int(seg_i[np.argmax(e[seg_i])])
            t20 = t_cross(t, e, pk - 20.0, ipk, False, int(idx[-1]) + 1)
            t40 = t_cross(t, e, pk - 40.0, ipk, False, int(idx[-1]) + 1)
            t60 = t_cross(t, e, pk - 60.0, ipk, False, int(idx[-1]) + 1)
            rows.append({"stage": "decay", "cc": v, "gateS": gate, "peakDb": round(pk, 2),
                         "decayTo20ms": round((t20 - t[ipk]) * 1000.0, 1) if t20 is not None else None,
                         "decayTo40ms": round((t40 - t[ipk]) * 1000.0, 1) if t40 is not None else None,
                         "decayTo60ms": round((t60 - t[ipk]) * 1000.0, 1) if t60 is not None else None,
                         "cappedAtGate": bool(t60 is None or (t60 - t[ipk]) > gate - 0.06)})
        out["tables"]["long_amp_decay"] = rows

        rows = []
        for v, dur in ((80, 8.0), (96, 16.0), (112, 24.0), (127, 30.0)):
            d = load(f"f3l_amp_r_{v}")
            gate = 0.3
            t, e = env_db(d, 0.0, min(d["n"] / d["sr"], dur - 0.05), hop=0.004, win=0.008)
            i0 = int((gate + 0.01) / 0.004)
            lvl = float(np.median(e[max(0, i0 - 10):i0]))
            t20 = t_cross(t, e, lvl - 20.0, i0, False)
            t40 = t_cross(t, e, lvl - 40.0, i0, False)
            t60 = t_cross(t, e, lvl - 60.0, i0, False)
            rows.append({"stage": "release", "cc": v, "wavS": dur, "noteOffDb": round(lvl, 2),
                         "releaseTo20ms": round((t20 - gate) * 1000.0, 1) if t20 is not None else None,
                         "releaseTo40ms": round((t40 - gate) * 1000.0, 1) if t40 is not None else None,
                         "releaseTo60ms": round((t60 - gate) * 1000.0, 1) if t60 is not None else None,
                         "cappedAtEnd": bool(t60 is None)})
        out["tables"]["long_amp_release"] = rows

        rows = []
        for v in (96, 112, 127):
            d = load(f"f3l_fenv_a_{v}")
            gate = 8.0
            ts, cs = _cent_track(d, 0.0, gate - 0.02)
            base = float(np.median(cs[(ts >= 0.01) & (ts <= 0.04)]))
            m = (ts >= 0.04) & (ts <= gate - 0.05)
            idx = np.where(m)[0]
            pk = float(cs[idx].max()); ipk = int(idx[np.argmax(cs[idx])])
            hold = float(np.median(cs[ts >= gate - 1.0]))
            c10 = t_cross(ts, cs, base + 0.1 * (pk - base), 0, True, ipk + 1)
            c90 = t_cross(ts, cs, base + 0.9 * (pk - base), 0, True, ipk + 1)
            rows.append({"stage": "attack", "cc": v, "gateS": gate, "cBaseHz": round(base, 0),
                         "cPeakHz": round(pk, 0), "cHoldHz": round(hold, 0),
                         "t10_90ms": round((c90 - c10) * 1000.0, 1) if (c10 is not None and c90 is not None) else None,
                         "timeToPeakMs": round(ts[ipk] * 1000.0, 0),
                         "cappedAtGate": bool(c90 is None or ts[ipk] >= gate - 0.08)})
        out["tables"]["long_filter_attack"] = rows

        rows = []
        for v in (64, 80, 96, 112, 127):
            d = load(f"f3l_fenv_d_{v}")
            gate = 8.0
            ts, cs = _cent_track(d, 0.0, gate - 0.02)
            pk = float(np.median(cs[(ts >= 0.008) & (ts <= 0.035)]))
            floor = float(np.median(cs[ts >= gate - 0.5]))
            prev = float(np.median(cs[(ts >= gate - 1.5) & (ts <= gate - 0.5)]))
            i0 = int(np.searchsorted(ts, 0.04))
            if pk - floor > 20:
                t50 = t_cross(ts, cs, floor + 0.5 * (pk - floor), i0, False)
                t10 = t_cross(ts, cs, floor + 0.1 * (pk - floor), i0, False)
            else:
                t50 = None; t10 = None
            rows.append({"stage": "decay", "cc": v, "gateS": gate, "cPeakHz": round(pk, 0),
                         "cFloorHz": round(floor, 0), "cFloorMinus1sHz": round(prev, 0),
                         "t50ms": round((t50 - ts[i0]) * 1000.0, 1) if t50 is not None else None,
                         "t90ms": round((t10 - ts[i0]) * 1000.0, 1) if t10 is not None else None,
                         "cappedAtGate": bool(t10 is None)})
        out["tables"]["long_filter_decay"] = rows

        rows = []
        for v in (96, 112, 127):
            d = load(f"f3l_fenv_r_{v}")
            gate = 0.3
            ts, cs = _cent_track(d, 0.0, min(d["n"] / d["sr"], 14.0) - 0.01)
            off = float(np.median(cs[(ts >= gate - 0.09) & (ts <= gate - 0.01)]))
            end = float(np.median(cs[ts >= ts[-1] - 0.2]))
            prev = float(np.median(cs[(ts >= ts[-1] - 1.2) & (ts <= ts[-1] - 0.2)]))
            i0 = int(np.searchsorted(ts, gate + 0.01))
            if off - end > 20:
                t50 = t_cross(ts, cs, end + 0.5 * (off - end), i0, False)
                t15 = t_cross(ts, cs, end + 0.15 * (off - end), i0, False)
            else:
                t50 = None; t15 = None
            settled = abs(prev - end) < 5.0
            rows.append({"stage": "release", "cc": v, "cNoteOffHz": round(off, 0), "cEndHz": round(end, 0),
                         "cEndMinus1sHz": round(prev, 0),
                         "t50ms": round((t50 - gate) * 1000.0, 0) if t50 is not None else None,
                         "t85ms": round((t15 - gate) * 1000.0, 0) if t15 is not None else None,
                         "settledAtEnd": settled, "cappedAtEnd": bool(t15 is None or not settled)})
        out["tables"]["long_filter_release"] = rows

        # Pitch env long takes (FFT peak track, 40 ms window)
        rows = []
        for v in (64, 96, 127):
            d = load(f"f3l_penv_a_{v}")
            gate = 10.0
            ts, fs, st = fft_peak_track(d, 0.005, gate - 0.03, win=0.04, hop=0.02)
            pk = float(st.max()); ipk = int(np.argmax(st))
            t90 = t_cross(ts, st, 0.9 * pk, 0, True, ipk + 1) if pk > 0 else None
            rows.append({"stage": "attack", "cc": v, "gateS": gate, "peakSemitones": round(pk, 1),
                         "f0AtPeakHz": round(float(fs[ipk]), 1),
                         "attackTo90ms": round((t90 - 0.025) * 1000.0, 0) if t90 is not None else None,
                         "timeToPeakMs": round((ts[ipk] - 0.025) * 1000.0, 0),
                         "cappedAtGate": bool(t90 is None)})
        out["tables"]["long_pitch_attack"] = rows

        rows = []
        for v in (64, 96, 127):
            d = load(f"f3l_penv_d_{v}")
            gate = 12.0
            ts, fs, st = fft_peak_track(d, 0.005, gate - 0.03, win=0.04, hop=0.02)
            pk = float(st.max()); ipk = int(np.argmax(st))
            t50 = t_cross(ts, st, 0.5 * pk, ipk, False) if pk > 0 else None
            t10 = t_cross(ts, st, 0.1 * pk, ipk, False) if pk > 0 else None
            rows.append({"stage": "decay", "cc": v, "gateS": gate, "peakSemitones": round(pk, 1),
                         "decayTo50ms": round((t50 - ts[ipk]) * 1000.0, 0) if t50 is not None else None,
                         "decayTo10ms": round((t10 - ts[ipk]) * 1000.0, 0) if t10 is not None else None,
                         "cappedAtGate": bool(t10 is None)})
        out["tables"]["long_pitch_decay"] = rows

        rows = []
        for v in (96, 112, 127):
            d = load(f"f3l_lfo_fade_{v}")
            gate = 13.8
            t, e = env_db(d, 0.1, gate - 0.08, hop=0.005, win=0.010)
            win = int(0.3 / 0.005)
            step = int(0.05 / 0.005)
            dep = []
            for i in range(0, len(e) - win, step):
                w = e[i:i + win]
                dep.append((t[i + win // 2], float(np.percentile(w, 95) - np.percentile(w, 5))))
            fin = float(np.median([x[1] for x in dep[-5:]])) if dep else 0.0
            tf = next((x[0] - 0.15 for x in dep if x[1] >= 0.9 * fin), None) if dep else None
            at5 = min(dep, key=lambda x: abs(x[0] - 5.0)) if dep else None
            rows.append({"fadeCC": v, "gateS": gate, "finalDepthDb": round(fin, 2),
                         "fadeTo90pctMs": round((tf - 0.15) * 1000.0, 0) if tf is not None else None,
                         "depthAt5sDb": round(at5[1], 2) if at5 is not None else None,
                         "firstWinDepthDb": round(dep[0][1], 2) if dep else None})
        mfin = max([r["finalDepthDb"] for r in rows] or [1.0])
        for r in rows:
            r["cappedAtGate"] = bool(r["finalDepthDb"] < 0.8 * mfin)
        out["tables"]["long_lfo_fade"] = rows
    return out


def analyze4():
    out = {"tables": {}}

    def T4(prefix, *parts):
        n = "f4_" + prefix + "_" + "_".join(str(x) for x in parts)
        if n in _results():
            return n
        return prefix + "_" + "_".join(str(x) for x in parts)

    rows = []
    for v in _P5:
        nm = f"amp_tone_{v}"
        d = load(nm)
        x = seg(d, 0.15, 0.55)
        fr, dbp = welch(x, d["sr"], 8192)
        ms = (fr >= 500) & (fr <= 8000)
        slope = float(np.polyfit(np.log2(fr[ms]), dbp[ms], 1)[0])
        rows.append({"toneCC": v, "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "slope500_8kDbOct": round(slope, 2), "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["amp_tone"] = rows

    # Effects pedals (CC70 scaled 0..5)
    rows = []
    ref = rs("fx_off")["rmsDb"] if "fx_off" in _results() else None
    for ty in range(6):
        for tone in (32, 64, 96):
            for depth in (64, 127):
                nm = T4("fx", ty, f"t{tone}", f"d{depth}")
                if nm not in _results():
                    continue
                d = load(nm)
                x = seg(d, 0.15, 0.55)
                r = round(db(rms(x)), 2)
                rows.append({"typeIdx": ty, "toneCC": tone, "depthCC": depth, "rmsDb": r,
                             "gainVsOffDb": round(r - ref, 2) if ref is not None else None,
                             "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                             "crestDb": round(db(np.max(np.abs(x))) - r, 2)})
    out["tables"]["fx"] = rows

    # Delay / Chorus
    rows = []
    for ty in range(6):
        for tm in (0, 32, 64, 96, 127):
            nm = T4("dch", ty, f"t{tm}")
            if nm not in _results():
                continue
            d = load(nm)
            sr = d["sr"]
            gate = 0.2
            t, e = env_db(d, 0.0, min(d["n"] / sr, 1.45), hop=0.005, win=0.02)
            m = (t >= gate + 0.05) & (t <= 1.40)
            if m.any():
                idx = np.where(m)[0]
                i = int(idx[np.argmax(e[m])])
                epk = round(float(t[i]) * 1000.0, 0)
                rel = round(float(e[i] - np.median(e[m])), 2)
            else:
                epk = None; rel = None
            mm = (t >= 0.30) & (t <= 1.30)
            mdep = float(np.percentile(e[mm], 95) - np.percentile(e[mm], 5)) if mm.any() else 0.0
            rows.append({"typeIdx": ty, "timeCC": tm, "echoPeakMs": epk, "echoPeakRelDb": rel,
                         "envModDepthDb": round(mdep, 2),
                         "tailRmsDb": round(db(rms(seg(d, 0.30, 1.30))), 2),
                         "stereoCorr": round(rs(nm)["metrics"]["stereoCorr"], 3),
                         "centroidHz": round(centroid(d, 0.05, 0.25), 0)})
    out["tables"]["delay_chorus"] = rows
    rows = []
    for lv in _P5:
        nm = f"dch_lvl_{lv}"
        if nm not in _results():
            continue
        d = load(nm)
        rows.append({"levelCC": lv, "tailRmsDb": round(db(rms(seg(d, 0.05, 0.25))), 2),
                     "lateRmsDb": round(db(rms(seg(d, 0.30, 1.30))), 2),
                     "stereoCorr": round(rs(nm)["metrics"]["stereoCorr"], 3)})
    out["tables"]["dch_level"] = rows

    # Reverb
    def rt60(d, gate=0.15):
        t, e = env_db(d, gate, d["n"] / d["sr"], hop=0.01, win=0.02)
        if len(e) < 10:
            return None, None, None, None
        pk = float(e[:5].max())
        i0 = int(np.argmax(e[:10]))
        m = (e <= pk - 5) & (e >= pk - 25) & (np.arange(len(e)) > i0)
        if m.sum() < 5:
            m = (e <= pk - 3) & (e >= pk - 15) & (np.arange(len(e)) > i0)
        if m.sum() < 4:
            return None, None, round(pk, 1), None
        tt = t[m]; ee = e[m]
        slope, ic = np.polyfit(tt, ee, 1)
        pred = slope * tt + ic
        ss_res = float(np.sum((ee - pred) ** 2)); ss_tot = float(np.sum((ee - ee.mean()) ** 2)) + 1e-12
        r2 = 1 - ss_res / ss_tot
        rt = -60.0 / slope if slope < 0 else None
        late = float(np.median(e[-5:]))
        return (round(rt, 2) if rt else None), round(r2, 3), round(pk, 1), round(late, 1)

    rows = []
    for ty in range(6):
        for tm in (0, 64, 127):
            nm = T4("rev", ty, f"t{tm}")
            if nm not in _results():
                continue
            d = load(nm)
            rt, r2, pk, late = rt60(d)
            rows.append({"typeIdx": ty, "timeCC": tm, "rt60EstSec": rt, "rt60FitR2": r2,
                         "tailPeakDb": pk, "tailEndDb": late,
                         "stereoCorr": round(rs(nm)["metrics"]["stereoCorr"], 3),
                         "centroidHz": round(centroid(d, 0.2, 1.2), 0)})
    out["tables"]["reverb"] = rows
    rows = []
    for lv in _P5:
        nm = f"rev_lvl_{lv}"
        if nm not in _results():
            continue
        d = load(nm)
        rt, r2, pk, late = rt60(d)
        rows.append({"levelCC": lv, "rt60EstSec": rt, "rt60FitR2": r2, "tailPeakDb": pk,
                     "tailEndDb": late, "rmsDb": round(rs(nm)["rmsDb"], 2),
                     "stereoCorr": round(rs(nm)["metrics"]["stereoCorr"], 3)})
    out["tables"]["reverb_level"] = rows
    return out


# ---------------------------------------------------------------- Phases 5-6
def analyze56():
    out = {"tables": {}}
    rows = []
    for name in _sorted_with("05_complex_presets"):
        r = rs(name)
        m = r["metrics"]
        parts = name.split("_")
        rows.append({"preset": parts[0], "note": "_".join(parts[1:-2]), "variation": "_".join(parts[-2:]),
                     "rmsDb": round(r["rmsDb"], 2), "peakDb": round(r["peakDb"], 2),
                     "centroidHz": round(m["spectralCentroidHz"], 0), "rolloff95Hz": round(m["spectralRolloff95Hz"], 0),
                     "stereoCorr": round(m["stereoCorr"], 3), "ok": r["ok"]})
    out["tables"]["complex_presets"] = rows
    # aggregate by preset x variation
    agg = {}
    for r in rows:
        k = (r["preset"], r["variation"])
        agg.setdefault(k, []).append(r)
    rows2 = []
    for (p, v), lst in sorted(agg.items()):
        rows2.append({"preset": p, "variation": v, "n": len(lst),
                      "rmsDbMean": round(float(np.mean([x["rmsDb"] for x in lst])), 2),
                      "centroidHzMean": round(float(np.mean([x["centroidHz"] for x in lst])), 0),
                      "stereoCorrMean": round(float(np.mean([x["stereoCorr"] for x in lst])), 3)})
    out["tables"]["complex_agg"] = rows2
    rows = []
    for name in _sorted_with("06_baseline_4take"):
        r = rs(name)
        m = r["metrics"]
        rows.append({"take": name, "rmsDb": round(r["rmsDb"], 2), "peakDb": round(r["peakDb"], 2),
                     "centroidHz": round(m["spectralCentroidHz"], 0), "stereoCorr": round(m["stereoCorr"], 3), "ok": r["ok"]})
    out["tables"]["baseline"] = rows
    return out


# ---------------------------------------------------------------- Dense Color sweep (f6)
def analyze_dense():
    """Dense Color sweep for OSC variation idx 1 (band CC 8..23 = "var 2") and 2/4/6/7."""
    out = {"tables": {}}
    rows = []
    for name, osc, idx, wave, c in _parse("o([12])cd_i([0-9]+)_w([0-5])_c([0-9]+)", "01_oscillators"):
        if name not in _results():
            continue
        d = load(name)
        x = seg(d, 0.15, 0.55)
        f = f0_ac(x, d["sr"])
        h = harm_db(x, d["sr"], f, 6)
        h1 = h[0]
        rel = [round(v - h1, 2) if (v is not None and h1 is not None) else None for v in h]
        pwm = None
        if int(wave) in (1, 4) and h[0] is not None and h[1] is not None:
            ratio = 10 ** ((h[1] - h[0]) / 20.0)
            if ratio <= 4.0:
                pwm = round(100.0 * math.acos(min(1.0, ratio / 4.0)) / math.pi, 1)
        m = rs(name)["metrics"]
        rows.append({"name": name, "osc": int(osc), "idx": int(idx), "wave": int(wave), "colorCC": int(c),
                     "f0Hz": round(f, 1), "rmsDb": round(db(rms(x)), 2),
                     "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                     "rolloff95Hz": round(m["spectralRolloff95Hz"], 0),
                     "harmRelDb": rel, "h2relDb": rel[1], "h3relDb": rel[2],
                     "pwmPct": pwm, "stereoCorr": round(m["stereoCorr"], 4)})
    rows.sort(key=lambda r: (r["osc"], r["idx"], r["wave"], r["colorCC"]))
    out["tables"]["o1_color_dense"] = [r for r in rows if r["osc"] == 1]
    out["tables"]["o2_color_dense"] = [r for r in rows if r["osc"] == 2]

    def pt(rows_, key):
        return {(r["osc"], r["idx"], r["wave"], r["colorCC"]): r[key] for r in rows_}

    cent = pt(rows, "centroidHz"); rmsd = pt(rows, "rmsDb"); h2 = pt(rows, "h2relDb")
    colors = sorted({r["colorCC"] for r in rows})
    idxs = sorted({r["idx"] for r in rows})
    waves = sorted({r["wave"] for r in rows})
    # Pivot: centroid / rms per osc x idx x wave (rows) x color (cols)
    pivot = []
    for osc in (1, 2):
        for idx in idxs:
            for w in waves:
                row = {"osc": osc, "idx": idx, "wave": w}
                for c in colors:
                    row[f"c{c}"] = cent.get((osc, idx, w, c))
                    row[f"rms{c}"] = rmsd.get((osc, idx, w, c))
                    row[f"h2rel{c}"] = h2.get((osc, idx, w, c))
                pivot.append(row)
    out["tables"]["dense_pivot"] = pivot
    # Spread across indices 2/4/6/7 (and vs idx 1) for every osc x wave x color
    cmp_rows = []
    for osc in (1, 2):
        for w in waves:
            for c in colors:
                vals = [cent[(osc, i, w, c)] for i in idxs if (osc, i, w, c) in cent]
                rv = [rmsd[(osc, i, w, c)] for i in idxs if (osc, i, w, c) in rmsd]
                vals_hi = [cent[(osc, i, w, c)] for i in (2, 3, 4, 5, 6, 7, 8) if (osc, i, w, c) in cent]
                rv_hi = [rmsd[(osc, i, w, c)] for i in (2, 3, 4, 5, 6, 7, 8) if (osc, i, w, c) in rmsd]
                v358 = [cent[(osc, i, w, c)] for i in (3, 5, 8) if (osc, i, w, c) in cent]
                v467 = [cent[(osc, i, w, c)] for i in (4, 6, 7) if (osc, i, w, c) in cent]
                r358 = [rmsd[(osc, i, w, c)] for i in (3, 5, 8) if (osc, i, w, c) in rmsd]
                r467 = [rmsd[(osc, i, w, c)] for i in (4, 6, 7) if (osc, i, w, c) in rmsd]
                d358_467 = None
                if v358 and v467:
                    d358_467 = round(max(abs(a - b) for a in v358 for b in v467), 0)
                dr358_467 = None
                if r358 and r467:
                    dr358_467 = round(max(abs(a - b) for a in r358 for b in r467), 2)
                cmp_rows.append({"osc": osc, "wave": w, "colorCC": c,
                                 "centSpreadAll": round(max(vals) - min(vals), 0),
                                 "rmsSpreadAll": round(max(rv) - min(rv), 2),
                                 "centSpreadMorph": round(max(vals_hi) - min(vals_hi), 0) if vals_hi else None,
                                 "rmsSpreadMorph": round(max(rv_hi) - min(rv_hi), 2) if rv_hi else None,
                                 "centSpread358": round(max(v358) - min(v358), 0) if v358 else None,
                                 "centSpread467": round(max(v467) - min(v467), 0) if v467 else None,
                                 "centDiff358_467": d358_467,
                                 "rmsDiff358_467": dr358_467})
    out["tables"]["dense_idx_spread"] = cmp_rows
    summary = []
    for osc in (1, 2):
        for idx in idxs:
            rs_ = [r for r in rows if r["osc"] == osc and r["idx"] == idx]
            per_c = {}
            for c in colors:
                cs = [r["centroidHz"] for r in rs_ if r["colorCC"] == c]
                per_c[c] = round(sum(cs) / len(cs), 0) if cs else None
            summary.append({"osc": osc, "idx": idx, "takes": len(rs_),
                            "centMeanByColor": per_c,
                            "centMinHz": min(r["centroidHz"] for r in rs_),
                            "centMaxHz": max(r["centroidHz"] for r in rs_),
                            "rmsMinDb": min(r["rmsDb"] for r in rs_),
                            "rmsMaxDb": max(r["rmsDb"] for r in rs_)})
    out["tables"]["dense_summary"] = summary
    out["counts"] = {"takes": len(rows), "colors": colors, "indices": idxs,
                     "osc1": sum(1 for r in rows if r["osc"] == 1),
                     "osc2": sum(1 for r in rows if r["osc"] == 2),
                     "nanInf": sum(1 for r in rows if (rs(r["name"])["metrics"].get("nanInfCount") or 0) != 0),
                     "ok": sum(1 for r in rows if rs(r["name"]).get("ok"))}
    return out


# ---------------------------------------------------------------- manifest
def midi_events(tk):
    sr = tk["sr"]
    ch = tk.get("chan", 0) + 1
    ev = []

    def add(t, d):
        d = dict(d)
        d["t"] = round(float(t), 6)
        d["sample"] = int(round(float(t) * sr))
        d["channel"] = ch
        ev.append(d)

    for t, cc, val in tk.get("ccs", []):
        add(t, {"type": "cc", "cc": int(cc), "value": int(val)})
    for a, b, n, v in tk.get("notes", []):
        add(a, {"type": "noteOn", "note": int(n), "velocity": int(v)})
        add(b, {"type": "noteOff", "note": int(n), "velocity": 0})
    for t, v in tk.get("bend", []):
        v = int(v)
        add(t, {"type": "pitchBend", "value": v, "lsb": v & 127, "msb": v >> 7})
    for t, v in tk.get("at", []):
        add(t, {"type": "channelAftertouch", "value": int(v)})
    for t, v in tk.get("pc", []):
        add(t, {"type": "programChange", "program": int(v)})
    ev.sort(key=lambda e: (e["sample"], {"cc": 0, "noteOff": 1, "noteOn": 2}.get(e["type"], 3)))
    return ev


def build_manifest():
    meta = {
        "suite": "ABDRSYS8 SYSTEM-8 capture corpus",
        "generated": "2026-12-29",
        "captureHost": "REAPER v7.86 (C:\\Program Files\\REAPER (x64)\\reaper.exe), offline render, waveOut/Null audio",
        "plugin": {"name": "SYSTEM-8 (Roland Cloud) VST2 64-bit", "version": "1.3.3",
                   "path": "C:\\Program Files\\Roland VS\\SYSTEM-8\\SYSTEM-8(VST2 64bit).dll"},
        "pluginVst3": {"name": "SYSTEM-8 (Roland) VST3", "version": "1.4.1",
                       "path": "C:\\Program Files\\Roland\\SYSTEM-8\\SYSTEM-8.vst3"},
        "sampleRate": "per take: 96000 Hz phases 1-4; 48000 Hz phases 0, 5, 6",
        "blockSize": 64,
        "midiChannel": 1,
        "preRoll": {"drySec": 0.35, "wetSec": 3.0, "note": "silence before note used for reset/drain; trimmed out of final WAV"},
        "resetSequence": [[123, 0], [121, 0], [120, 0]],
        "determinism": "Plugin is NOT phase-deterministic between renders; compare with RMS/spectral/envelope metrics, not sample-exact diff.",
        "files": "WAV paths are relative to D:\\desarrollos\\ABDSynths\\_captures\\SYSTEM-8\\",
    }
    takes = []
    seen = set()
    for tf in sorted(STATE.glob("*_takes.json")):
        phase = tf.name[:-len("_takes.json")]
        tks = json.loads(tf.read_text())
        for tk in tks:
            name = tk["name"]
            if name in seen:
                continue
            r = _results().get(name, {})
            seen.add(name)
            wav = r.get("wav", "")
            try:
                wav_rel = str(Path(wav).relative_to(L.CAP)).replace("\\", "/") if wav else None
            except Exception:
                wav_rel = wav
            takes.append({
                "id": name, "phase": tk["phase"], "plugin": tk.get("plugin", "vst2"),
                "wav": wav_rel, "sr": r.get("sr", tk["sr"]), "bits": 32, "channels": 2,
                "frames": r.get("frames"), "sha256": r.get("sha256"),
                "ok": bool(r.get("ok", False)),
                "rmsDb": round(r["rmsDb"], 3) if "rmsDb" in r else None,
                "peakDb": round(r["peakDb"], 3) if "peakDb" in r else None,
                "ccState": tk.get("cc_state", {}),
                "ccBase": tk.get("base", {}), "ccVariation": tk.get("variation", {}),
                "midiEvents": midi_events(tk),
                "metrics": r.get("metrics"),
                "notes": tk.get("meta", {}).get("desc", {}),
            })
    counts = {}
    for t in takes:
        counts[t["phase"]] = counts.get(t["phase"], 0) + 1
    man = {"meta": meta, "counts": counts, "totalTakes": len(takes), "takes": takes}
    p = L.CAP / "manifest.json"
    p.write_text(json.dumps(man, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    return {"manifest": str(p), "takes": len(takes), "counts": counts,
            "ok": sum(1 for t in takes if t["ok"]), "sizeMB": round(p.stat().st_size / 1e6, 2)}


# ---------------------------------------------------------------- Extra phase 0
def analyze_extra():
    out = {"tables": {}}
    names = set(_sorted_with("00_extra"))
    if not names:
        return out

    def f0_semi(d, t0, t1, fmin=50.0, fmax=1000.0):
        x = seg(d, t0, t1)
        f = f0_ac(x, d["sr"], fmin, fmax)
        return f, (12.0 * math.log2(f / 130.81) if f > 0 else None)

    rows = []
    for i in (1, 2, 3):
        nm = f"x_det_base{i}"
        if nm not in names:
            continue
        d = load(nm)
        rows.append({"take": nm, "rmsDb": round(db(rms(seg(d, 0.1, 0.7))), 3),
                     "centroidHz": round(centroid(d, 0.1, 0.7), 1)})
    if len(rows) == 3:
        a = seg(load("x_det_base1"), 0.1, 0.7)
        b = seg(load("x_det_base2"), 0.1, 0.7)
        c = seg(load("x_det_base3"), 0.1, 0.7)
        n = min(len(a), len(b), len(c))
        a, b, c = a[:n], b[:n], c[:n]

        def corr(p, q):
            return float(np.corrcoef(p, q)[0, 1]) if (np.std(p) > 0 and np.std(q) > 0) else 0.0

        out["determinism"] = {
            "corr12": round(corr(a, b), 6), "corr13": round(corr(a, c), 6),
            "maxAbsDiff12": round(float(np.max(np.abs(a - b))), 8),
            "maxAbsDiff13": round(float(np.max(np.abs(a - c))), 8),
            "rmsDbDiff12": round(db(rms(b)) - db(rms(a)), 4),
            "rmsDbDiff13": round(db(rms(c)) - db(rms(a)), 4),
        }
    out["tables"]["determinism"] = rows
    rows = []
    for nm, lab in (("x_bend_center", "center"), ("x_bend_up", "up"), ("x_bend_down", "down")):
        if nm not in names:
            continue
        d = load(nm)
        f, st = f0_semi(d, 0.2, 0.7)
        rows.append({"take": lab, "f0Hz": round(f, 1), "semitones": round(st, 2) if st is not None else None})
    for m in (0, 6, 11, 17, 23):
        nm = f"x_bend_up_r{m}"
        if nm not in names:
            continue
        d = load(nm)
        f0, _ = f0_semi(d, 0.2, 0.45)
        f1, st1 = f0_semi(d, 0.58, 0.76)
        rows.append({"take": f"bendUp_range{m}", "f0BeforeHz": round(f0, 1), "f0AfterHz": round(f1, 1),
                     "semitonesAfter": round(st1, 2) if st1 is not None else None})
    out["tables"]["pitch_bend"] = rows
    rows = []
    for nm in ("x_mod_sens0", "x_mod_pitch127", "x_mod_filter127", "x_rev_default_init", "x_chorus_init"):
        if nm not in names:
            continue
        d = load(nm)
        r = rs(nm)
        rows.append({"take": nm, "rmsDb": round(db(rms(seg(d, 0.1, 0.7))), 2),
                     "centroidHz": round(centroid(d, 0.1, 0.7), 0),
                     "stereoCorr": round(r["metrics"]["stereoCorr"], 3),
                     "tailRmsDb": round(db(rms(seg(d, 0.75, d["n"] / d["sr"]))), 2)})
    out["tables"]["mod_fx"] = rows
    rows = []
    for osc, pref in (("osc1", "v_osc1var_"), ("osc2", "v_osc2var_")):
        for cc in list(range(0, 9)) + [16, 32, 48, 64, 80, 96, 112, 127]:
            nm = f"{pref}{cc}"
            if nm not in names:
                continue
            d = load(nm)
            x = seg(d, 0.15, 0.55)
            f = f0_ac(x, d["sr"])
            h = harm_db(x, d["sr"], f, 5)
            rows.append({"osc": osc, "varCC": cc, "f0Hz": round(f, 1), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                         "h1db": h[0], "h2db": h[1], "h3db": h[2], "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["osc_variation_scale"] = rows
    rows = []
    for ccv in (42, 85):
        for w in range(6):
            nm = f"v_osc1v{ccv}_w{w}"
            if nm not in names:
                continue
            d = load(nm)
            x = seg(d, 0.15, 0.55)
            f = f0_ac(x, d["sr"])
            h = harm_db(x, d["sr"], f, 5)
            rows.append({"varCC": ccv, "wave": w, "f0Hz": round(f, 1), "centroidHz": round(centroid(d, 0.15, 0.55), 0),
                         "h2db": h[1], "h3db": h[2], "rmsDb": round(db(rms(x)), 2)})
    out["tables"]["osc_wave_at_var42_85"] = rows
    rows = []
    for osc, pref in (("osc1", "f5_var1_"), ("osc2", "f5_var2_")):
        for cc in range(0, 41):
            nm = f"{pref}{cc}"
            if nm not in _results():
                continue
            d = load(nm)
            x = seg(d, 0.12, 0.42)
            f = f0_ac(x, d["sr"])
            h = harm_db(x, d["sr"], f, 4)
            rows.append({"osc": osc, "varCC": cc, "centroidHz": round(centroid(d, 0.12, 0.42), 0),
                         "rmsDb": round(db(rms(x)), 2), "h1db": h[0], "h2db": h[1], "h3db": h[2]})
    out["tables"]["osc_variation_fine"] = rows
    bands = []
    for osc in ("osc1", "osc2"):
        rr = [r for r in rows if r["osc"] == osc]
        cur = None
        for r in rr:
            if cur is None or abs(r["centroidHz"] - cur["c1"]) / max(cur["c1"], 1) > 0.05 or abs(r["rmsDb"] - cur["r1"]) > 0.3:
                if cur:
                    bands.append(cur)
                cur = {"osc": osc, "ccFrom": r["varCC"], "ccTo": r["varCC"], "c1": r["centroidHz"], "r1": r["rmsDb"]}
            else:
                cur["ccTo"] = r["varCC"]
        if cur:
            bands.append(cur)
    out["tables"]["osc_variation_bands"] = [{"osc": b["osc"], "ccFrom": b["ccFrom"], "ccTo": b["ccTo"]} for b in bands]
    return out


def build_recipes():
    import s8_presets as PR
    meta = {
        "suite": "ABDRSYS8 PRESET_BENCHMARK_RECIPES",
        "version": "1.0",
        "date": "2026-12-28",
        "cleanRoom": "All presets are original and expressed only as MIDI CC vectors (0..127) plus standard MIDI events.",
        "source": "Measured on SYSTEM-8 VST2 v1.3.3 (Roland Cloud) in REAPER v7.86; CC table from SYSTEM-8 MIDI Implementation Chart 1.02.",
        "ccScaling": "Choice/categorical model values m in [lo,hi] map to CC = round((m-lo)*127/(hi-lo)). See choiceCCs.",
        "resetSequence": [{"cc": 123, "value": 0}, {"cc": 121, "value": 0}, {"cc": 120, "value": 0}],
        "captureProtocol": {
            "preRollDrySec": 0.35, "preRollWetSec": 3.0,
            "drainRule": ">=0.5 s dry; >=3.0 s after Delay/Reverb before the rendered take",
            "sending": "At pre-roll start: reset sequence + full 80-CC patch vector. With FX, the same vector is re-sent at t=-0.05 s with CC12=CC91=CC94=0 for the first preroll, then the full vector is restored at -0.05 s.",
            "reporting": "MIDI event times in the recipes are relative to the start of the final WAV (t=0 == note start).",
            "validation": "Reject takes with NaN/Inf, unexpected silence, or maxAbsDiff==0 on an active parameter change; do NOT use maxAbsDiff==0 as a determinism check (the plugin is not phase-deterministic).",
        },
        "choiceCCs": {
            "osc1_var_CC103": {"range": [0, 3], "cc": [0, 42, 85, 127]},
            "osc2_var_CC104": {"range": [0, 3], "cc": [0, 42, 85, 127]},
            "osc_wave_CC46_CC61_CC107": {"range": [0, 5], "cc": [0, 25, 51, 76, 102, 127]},
            "filter_var_CC51": {"range": [0, 7], "cc": [0, 18, 36, 54, 73, 91, 109, 127]},
            "filter_type_CC108": {"range": [0, 5], "cc": [0, 25, 51, 76, 102, 127]},
            "fx_type_CC70_dch_type_CC72_rev_type_CC73": {"range": [0, 5], "cc": [0, 25, 51, 76, 102, 127]},
            "lfo_var_CC14": {"range": [0, 2], "cc": [0, 64, 127]},
            "mono_CC119": {"range": [0, 2], "cc": [0, 64, 127]},
            "octave_range_CC47_CC62": {"range": [0, 5], "cc": [0, 25, 51, 76, 102, 127]},
            "coarse_CC20_CC87": {"range": [0, 22], "cc": ["round(m*127/22)"]},
            "bend_range_CC41": {"range": [0, 23], "cc": ["round(m*127/23)"]},
            "noise_type_CC114": {"values": {"127": "white", "0": "pink"}},
        },
        "initPatch": {str(k): {"name": D.CC_NAMES.get(k, ""), "value": v} for k, v in sorted(D.INIT.items())},
        "presets": {},
        "variations": {
            "V0_Base": {"description": "Full preset with effects"},
            "V1_Dry": {"description": "Preset with FX bypassed", "ccOverrides": {"12": 0, "94": 0, "91": 0}},
            "V2_FilterSweep": {"description": "Preset with a 2-step cutoff/resonance ramp at the note middle",
                               "rule": "At t1=t_mid: CC3=max(0,c-45), CC9=max(0,r-35); at t2=t_mid+0.5: CC3=min(127,c+30), CC9=min(127,r+35). t_mid=0.55 s (N1-N4) or 1.3 s (N5); t2=1.05 s or 2.6 s."},
            "V3_AltVar": {"description": "Preset with alternate variations/color", "ccOverridesPerPreset": {k: {str(a): b for a, b in v.items()} for k, v in PR.ALT_VAR.items()}},
        },
        "notes": PR.NOTES,
        "noteMatrix": {k: {"dur": v["dur"], "notes": [{"start": n[0], "end": n[1], "note": n[2], "velocity": n[3]} for n in v["notes"]],
                           "pitchBend": [{"t": b[0], "value": b[1]} for b in v["bend"]],
                           "cc": [{"t": c[0], "cc": c[1], "value": c[2]} for c in v["ccs"]]} for k, v in PR.NOTES.items()},
        "baseline4take": {"script": PR.BASELINE_SCRIPT, "patches": {"bs_init": "initPatch", "bs_P01": "P01_Analog_Brass_Poly",
                                                                   "bs_P02": "P02_Acid_Reso_Bass", "bs_P03": "P03_Sync_XMod_Lead"}},
    }
    for pname, p in PR.PRESETS.items():
        meta["presets"][pname] = {str(k): int(v) for k, v in sorted(p.items())}
    out = DOCS / "PRESET_BENCHMARK_RECIPES.json"
    out.write_text(json.dumps(meta, ensure_ascii=False, indent=1), encoding="utf-8")
    return {"recipes": str(out), "sizeKB": round(out.stat().st_size / 1024, 1), "presets": len(PR.PRESETS)}


def main():
    args = sys.argv[1:] or ["0", "1", "2", "3", "4", "5", "6", "manifest", "recipes"]
    if "0" in args:
        a = analyze0(); (STATE / "analysis_0.json").write_text(json.dumps(a, indent=1))
        md = ""
        for k, rows in a["tables"].items():
            if k == "probe":
                continue
            md += tables_md("Fase 0 " + k, rows)
        (STATE / "tables_0.md").write_text(md); print("phase 0 done")
    if "1" in args:
        a = analyze1(); (STATE / "analysis_1.json").write_text(json.dumps(a, indent=1))
        md = "".join(tables_md(k, rows) for k, rows in a["tables"].items())
        (STATE / "tables_1.md").write_text(md); print("phase 1 done", {k: len(v) for k, v in a["tables"].items()})
    if "2" in args:
        a = analyze2(); (STATE / "analysis_2.json").write_text(json.dumps(a, indent=1))
        md = "".join(tables_md(k, rows) for k, rows in a["tables"].items())
        (STATE / "tables_2.md").write_text(md); print("phase 2 done", {k: len(v) for k, v in a["tables"].items()})
    if "3" in args:
        a = analyze3(); (STATE / "analysis_3.json").write_text(json.dumps(a, indent=1))
        md = "".join(tables_md(k, rows) for k, rows in a["tables"].items())
        (STATE / "tables_3.md").write_text(md); print("phase 3 done", {k: len(v) for k, v in a["tables"].items()})
    if "4" in args:
        a = analyze4(); (STATE / "analysis_4.json").write_text(json.dumps(a, indent=1))
        md = "".join(tables_md(k, rows) for k, rows in a["tables"].items())
        (STATE / "tables_4.md").write_text(md); print("phase 4 done", {k: len(v) for k, v in a["tables"].items()})
    if "5" in args or "6" in args:
        a = analyze56(); (STATE / "analysis_56.json").write_text(json.dumps(a, indent=1))
        md = "".join(tables_md(k, rows) for k, rows in a["tables"].items())
        (STATE / "tables_56.md").write_text(md); print("phase 5/6 done", {k: len(v) for k, v in a["tables"].items()})
    if "dense" in args:
        a = analyze_dense(); (STATE / "analysis_dense.json").write_text(json.dumps(a, indent=1))
        md = ""
        for k in ("o1_color_dense", "o2_color_dense", "dense_pivot", "dense_summary", "dense_idx_spread"):
            md += tables_md(k, a["tables"][k])
        (STATE / "tables_dense.md").write_text(md); print("dense done", a["counts"])
    if "extra" in args:
        a = analyze_extra(); (STATE / "analysis_extra.json").write_text(json.dumps(a, indent=1))
        md = "".join(tables_md(k, rows) for k, rows in a["tables"].items())
        (STATE / "tables_extra.md").write_text(md); print("extra done", {k: len(v) for k, v in a["tables"].items()}, a.get("determinism"))
    if "manifest" in args:
        print("manifest", build_manifest())
    if "recipes" in args:
        print("recipes", build_recipes())


if __name__ == "__main__":
    main()
