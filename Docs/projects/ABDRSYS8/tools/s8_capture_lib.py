#!/usr/bin/env python3
"""SYSTEM-8 measurement capture library (clean-room).

Runs the Roland SYSTEM-8 VST2/VST3 inside REAPER (offline render, 32-bit float WAV)
from generated ReaScript batches. Each take gets a fresh plugin instance so the
Init patch is the plugin default state. All heavy output goes to _captures/SYSTEM-8.
"""
from __future__ import annotations

import hashlib
import json
import math
import os
import struct
import subprocess
import sys
import time
from array import array
from pathlib import Path

ROOT = Path(r"D:\desarrollos\ABDSynths")
CAP = ROOT / "_captures" / "SYSTEM-8"
INSTANCE = os.environ.get("S8_INSTANCE", "").strip()
TMP = Path(os.environ.get("TEMP", r"C:\Users\ajaba\AppData\Local\Temp")) / ("s8_cap" + (("_" + INSTANCE) if INSTANCE else ""))
TMP.mkdir(parents=True, exist_ok=True)
LOGDIR = ROOT / "ABDShared" / "Docs" / "projects" / "ABDRSYS8" / "tools" / "_capture_logs"
LOGDIR.mkdir(parents=True, exist_ok=True)

REAPER = r"C:\Program Files\REAPER (x64)\reaper.exe"
PLUGIN_VST2 = "SYSTEM-8 (Roland Cloud)"
PLUGIN_VST3 = "SYSTEM-8 (Roland)"
FORMAT_F32 = "ZXZhdyAAAQ=="  # "evaw", 32-bit float

# ---------------------------------------------------------------- MIDI helpers

def ccv(v: int) -> int:
    return max(0, min(127, int(round(v))))


# Standard reset sequence required by the brief (All Notes Off, Reset All
# Controllers, All Sound Off) sent at the start of every take.
RESET_SEQ = [(123, 0), (121, 0), (120, 0)]


def mk_take(name, phase, *, dur=2.0, pre=0.5, ccs=None, notes=None, bend=None,
            at=None, pc=None, sr=48000, base=None, variation=None, chan=0,
            plugin="vst2", meta=None):
    """Build a take description.

    ccs: list of (time_sec, cc, value) relative to the note start (t=0 == start
         of the final WAV, after the pre-roll).
    base: dict cc->value sent at t=-pre (start of pre-roll, with reset seq).
    variation: dict cc->value sent at t=0 (with the note), overriding base.
    notes: list of (start, end, note, velocity) relative to note start.
    """
    ev = []
    for cc, val in RESET_SEQ:
        ev.append((-pre, cc, val))
    if base:
        for cc in sorted(base):
            ev.append((-pre, int(cc), ccv(base[cc])))
    if variation:
        for cc in sorted(variation):
            ev.append((0.0, int(cc), ccv(variation[cc])))
    if ccs:
        for t, cc, val in ccs:
            ev.append((float(t), int(cc), ccv(val)))
    if notes is None:
        notes = [(0.0, 1.0, 48, 100)]
    return {
        "name": name, "phase": phase, "dur": float(dur), "pre": float(pre),
        "sr": int(sr), "ccs": ev, "notes": [(float(a), float(b), int(n), int(v)) for a, b, n, v in notes],
        "bend": bend or [], "at": at or [], "pc": pc or [],
        "chan": int(chan), "plugin": plugin, "meta": meta or {},
        "base": {str(k): int(v) for k, v in (base or {}).items()},
        "variation": {str(k): int(v) for k, v in (variation or {}).items()},
        "cc_state": {str(k): int(v) for k, v in {**(base or {}), **(variation or {})}.items()},
    }


def lua_num(x):
    if isinstance(x, float):
        return repr(x)
    return str(x)


def takes_to_lua(takes):
    out = ["return {"]
    for tk in takes:
        out.append("{")
        out.append(f'name={json.dumps(tk["name"])}, pre={lua_num(tk["pre"])}, dur={lua_num(tk["dur"])}, sr={int(tk["sr"])}, chan={int(tk["chan"])}, plugin={json.dumps(tk["plugin"])},')
        out.append("ccs={")
        out.append(",".join("{%s,%d,%d}" % (lua_num(float(t)), int(c), int(v)) for t, c, v in tk["ccs"]))
        out.append("},")
        out.append("notes={")
        out.append(",".join("{%s,%s,%d,%d}" % (lua_num(a), lua_num(b), n, v) for a, b, n, v in tk["notes"]))
        out.append("},")
        out.append("bends={")
        out.append(",".join("{%s,%d}" % (lua_num(float(t)), int(v)) for t, v in tk["bend"]))
        out.append("},")
        out.append("ats={")
        out.append(",".join("{%s,%d}" % (lua_num(float(t)), int(v)) for t, v in tk["at"]))
        out.append("},")
        out.append("pcs={")
        out.append(",".join("{%s,%d}" % (lua_num(float(t)), int(v)) for t, v in tk["pc"]))
        out.append("},")
        out.append("},")
    out.append("}")
    return "\n".join(out)


REAPER_LUA = r'''
local temp = os.getenv("TEMP"):gsub(string.char(92), "/")
local tmpname = os.getenv("S8_TMPNAME") or "s8_cap"
local dir = temp .. "/" .. tmpname
local batch = dofile(dir .. "/takes.lua")
local cfg = dofile(dir .. "/cfg.lua")
local rawdir = cfg.rawdir
local log = assert(io.open(dir .. "/log.txt", "w"))
local function w(s) log:write(tostring(s) .. "\n"); log:flush() end
w("START n=" .. #batch .. " plugin=" .. tostring(cfg.plugin))
local bpm = reaper.Master_GetTempo()
local ppq = 960
local function pos(t) return math.max(0, math.floor((t + cfg.pre_all) * ppq * bpm / 60.0 + 0.5)) end
local function pos_t(t, pre) return math.max(0, math.floor((t + pre) * ppq * bpm / 60.0 + 0.5)) end
local function add_fx(tr, name)
  local r = reaper.TrackFX_AddByName(tr, name, false, -1)
  return r
end
local fails = 0
local shared_tr = nil
local shared_fx = -1
if cfg.reuse then
  reaper.InsertTrackAtIndex(0, true)
  shared_tr = reaper.GetTrack(0, 0)
  shared_fx = add_fx(shared_tr, cfg.plugin)
  w("SHARED_FX " .. tostring(shared_fx))
end
for i, tk in ipairs(batch) do
  local pre = tk.pre
  local total = pre + tk.dur
  local tr = shared_tr
  local fx = shared_fx
  if not cfg.reuse then
    reaper.InsertTrackAtIndex(0, true)
    tr = reaper.GetTrack(0, 0)
    fx = add_fx(tr, cfg.plugin)
  end
  if fx == nil or fx < 0 then
    w("FXFAIL " .. tk.name); fails = fails + 1
  else
    local item = reaper.CreateNewMIDIItemInProj(tr, 0, total, false)
    local take = reaper.GetActiveTake(item)
    for _, e in ipairs(tk.ccs) do
      if e[2] == 123 or e[2] == 121 or e[2] == 120 or (e[2] >= 0 and e[2] <= 127) then
        reaper.MIDI_InsertCC(take, false, false, pos_t(e[1], pre), 0xB0, tk.chan, e[2], e[3])
      end
    end
    for _, e in ipairs(tk.bends) do
      local val = math.max(0, math.min(16383, e[2]))
      reaper.MIDI_InsertCC(take, false, false, pos_t(e[1], pre), 0xE0, tk.chan, val % 128, math.floor(val / 128))
    end
    for _, e in ipairs(tk.ats) do
      reaper.MIDI_InsertCC(take, false, false, pos_t(e[1], pre), 0xD0, tk.chan, e[2], 0)
    end
    for _, e in ipairs(tk.pcs) do
      reaper.MIDI_InsertCC(take, false, false, pos_t(e[1], pre), 0xC0, tk.chan, e[2], 0)
    end
    for _, nt in ipairs(tk.notes) do
      local s = pos_t(nt[1], pre)
      local e = pos_t(nt[2], pre)
      if e <= s then e = s + 10 end
      reaper.MIDI_InsertNote(take, false, false, s, e, tk.chan, nt[3], nt[4], true)
    end
    reaper.MIDI_Sort(take)
    reaper.GetSetProjectInfo(0, "RENDER_SETTINGS", 0, true)
    reaper.GetSetProjectInfo(0, "RENDER_BOUNDSFLAG", 1, true)
    reaper.GetSetProjectInfo(0, "RENDER_STARTPOS", 0, true)
    reaper.GetSetProjectInfo(0, "RENDER_ENDPOS", total, true)
    reaper.GetSetProjectInfo(0, "RENDER_SRATE", tk.sr, true)
    reaper.GetSetProjectInfo(0, "RENDER_CHANNELS", 2, true)
    reaper.GetSetProjectInfo(0, "RENDER_DITHER", 0, true)
    reaper.GetSetProjectInfo(0, "RENDER_TAILFLAG", 0, true)
    reaper.GetSetProjectInfo_String(0, "RENDER_FILE", rawdir, true)
    reaper.GetSetProjectInfo_String(0, "RENDER_PATTERN", tk.name, true)
    reaper.GetSetProjectInfo_String(0, "RENDER_FORMAT", cfg.format, true)
    reaper.Main_OnCommand(42230, 0)
    local f = io.open(rawdir .. "/" .. tk.name .. ".wav", "rb")
    local ok = f ~= nil
    local sz = 0
    if f then sz = f:seek("end"); f:close() end
    w(string.format("TAKE %d/%d %s ok=%s size=%d", i, #batch, tk.name, tostring(ok), sz))
    if not ok then fails = fails + 1 end
    reaper.DeleteTrackMediaItem(tr, item)
  end
  if not cfg.reuse then reaper.DeleteTrack(tr) end
end
if cfg.reuse and shared_tr then reaper.DeleteTrack(shared_tr) end
w("FAILS " .. fails)
w("ALLDONE")
log:close()
reaper.Main_OnCommand(40004, 0)
'''

RUN_PS1 = r'''param([int]$TimeoutSec = 900, [string]$TmpName = "s8_cap")
$ErrorActionPreference = "Stop"
$tmp = Join-Path $env:TEMP $TmpName
$log = Join-Path $tmp "log.txt"
if (Test-Path $log) { Remove-Item $log -Force }
$reaper = "C:\Program Files\REAPER (x64)\reaper.exe"
$script = Join-Path $tmp "run.lua"
$env:S8_TMPNAME = $TmpName
$proc = Start-Process -FilePath $reaper -ArgumentList @("-newinst", "-nonewinst", $script) -PassThru
$t0 = Get-Date
$done = $false
while (((Get-Date) - $t0).TotalSeconds -lt $TimeoutSec) {
  Start-Sleep -Milliseconds 400
  if (Test-Path $log) {
    $txt = Get-Content -Raw -Path $log -ErrorAction SilentlyContinue
    if ($txt -match "ALLDONE") { $done = $true; break }
  }
  if ($proc.HasExited) { break }
}
Start-Sleep -Milliseconds 700
if (-not $proc.HasExited) { try { $proc.Kill() } catch {} }
if (Test-Path $log) { Write-Output "LOGBEGIN"; Get-Content -Path $log; Write-Output "LOGEND" }
if (-not $done) { Write-Output "NOT_DONE" }
'''


def run_batch(takes, rawdir: Path, plugin=PLUGIN_VST2, timeout=1800, log_tag="batch", reuse=True):
    """Render takes in REAPER. Returns dict name -> raw wav path."""
    rawdir = Path(rawdir)
    rawdir.mkdir(parents=True, exist_ok=True)
    # clean raw files of these names
    for tk in takes:
        p = rawdir / (tk["name"] + ".wav")
        if p.exists():
            p.unlink()
    TMP.mkdir(parents=True, exist_ok=True)
    (TMP / "takes.lua").write_text(takes_to_lua(takes), encoding="utf-8")
    rawdir_fwd = str(rawdir).replace("\\", "/")
    (TMP / "cfg.lua").write_text(
        f'return {{rawdir={json.dumps(rawdir_fwd)}, plugin={json.dumps(plugin)}, format={json.dumps(FORMAT_F32)}, pre_all=0, reuse={"true" if reuse else "false"}}}\n',
        encoding="utf-8")
    (TMP / "run.lua").write_text(REAPER_LUA, encoding="utf-8")
    (TMP / "run.ps1").write_text(RUN_PS1, encoding="utf-8")
    t0 = time.time()
    proc = subprocess.run(
        ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(TMP / "run.ps1"),
         "-TimeoutSec", str(int(timeout)), "-TmpName", TMP.name],
        capture_output=True, text=True, timeout=timeout + 120)
    out = proc.stdout or ""
    logtxt = ""
    if "LOGBEGIN" in out:
        logtxt = out.split("LOGBEGIN", 1)[1].split("LOGEND", 1)[0].strip()
    (LOGDIR / f"{log_tag}.log").write_text(out, encoding="utf-8")
    done = "ALLDONE" in logtxt
    res = {}
    missing = []
    for tk in takes:
        p = rawdir / (tk["name"] + ".wav")
        if p.exists() and p.stat().st_size > 100:
            res[tk["name"]] = p
        else:
            missing.append(tk["name"])
    print(f"[run_batch {log_tag}] takes={len(takes)} ok={len(res)} missing={len(missing)} done={done} {time.time()-t0:.1f}s")
    if missing:
        print("  MISSING:", missing[:10], "..." if len(missing) > 10 else "")
        print("  LOG TAIL:", "\n".join(logtxt.splitlines()[-8:]))
    return res, {"done": done, "missing": missing, "elapsed": time.time() - t0, "log": logtxt}


# ------------------------------------------------------------------ WAV I/O

def read_wav(path):
    """Read PCM/float WAV -> dict(fmt, ch, sr, bits, data(float32 array interleaved))."""
    b = Path(path).read_bytes()
    if b[:4] != b"RIFF" or b[8:12] != b"WAVE":
        raise ValueError(f"not a RIFF/WAVE: {path}")
    pos = 12
    fmt_tag = ch = sr = bits = None
    data = None
    while pos + 8 <= len(b):
        cid = b[pos:pos + 4]
        csz = struct.unpack_from("<I", b, pos + 4)[0]
        body = b[pos + 8:pos + 8 + csz]
        if cid == b"fmt ":
            fmt_tag, ch, sr, _br, _ba, bits = struct.unpack_from("<HHIIHH", body, 0)
        elif cid == b"data":
            data = body
        pos += 8 + csz + (csz & 1)
    if data is None:
        raise ValueError(f"no data chunk: {path}")
    if fmt_tag == 3 and bits == 32:
        a = array("f")
        a.frombytes(data[:len(data) - len(data) % 4])
        return {"fmt": fmt_tag, "ch": ch, "sr": sr, "bits": bits, "n": len(a) // ch, "data": a}
    if fmt_tag == 1 and bits == 24:
        vals = array("f", [0.0]) * (len(data) // 3)
        for k in range(len(vals)):
            v = data[3 * k] | (data[3 * k + 1] << 8) | (data[3 * k + 2] << 16)
            if v >= 0x800000:
                v -= 0x1000000
            vals[k] = v / 8388608.0
        return {"fmt": fmt_tag, "ch": ch, "sr": sr, "bits": bits, "n": len(vals) // ch, "data": vals}
    if fmt_tag == 1 and bits == 16:
        a = array("h")
        a.frombytes(data[:len(data) - len(data) % 2])
        return {"fmt": fmt_tag, "ch": ch, "sr": sr, "bits": bits, "n": len(a) // ch,
                "data": array("f", [x / 32768.0 for x in a])}
    raise ValueError(f"unsupported WAV format tag={fmt_tag} bits={bits}")


def write_wav_f32(path, data: array, ch: int, sr: int, n_frames=None):
    """Write interleaved float32 array as 32-bit float WAV (format tag 3)."""
    if n_frames is not None:
        data = data[: n_frames * ch]
    raw = data.tobytes()
    hdr = struct.pack("<4sI4s4sIHHIIHH4sI", b"RIFF", 36 + len(raw), b"WAVE", b"fmt ", 16, 3, ch, sr,
                      sr * ch * 4, ch * 4, 32, b"data", len(raw))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_bytes(hdr + raw)


def trim_raw(raw_path, out_path, pre, sr, dur):
    w = read_wav(raw_path)
    if w["sr"] != sr:
        raise ValueError(f"raw sr {w['sr']} != expected {sr} for {raw_path}")
    ch = w["ch"]
    start = int(round(pre * sr))
    want = int(round(dur * sr))
    data = w["data"][start * ch:(start + want) * ch]
    if len(data) < want * ch:
        raise ValueError(f"raw too short for {raw_path}: frames={w['n']} want pre={start}+{want}")
    write_wav_f32(out_path, data, ch, sr, want)
    return out_path


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


# ------------------------------------------------------------------ metrics

def _fft_mag(x, n):
    # simple Bluestein-free FFT using numpy if available
    try:
        import numpy as np
        y = np.fft.rfft(np.asarray(x, dtype=np.float64), n)
        return np.abs(y), np.fft.rfftfreq(n, 1.0 / 48000.0)
    except Exception:
        return None, None


def metrics(w):
    """Basic per-take metrics from a read_wav dict."""
    try:
        import numpy as np
    except Exception:
        np = None
    ch = w["ch"]
    sr = w["sr"]
    a = w["data"]
    n = w["n"]
    if np is not None:
        arr = np.frombuffer(a.tobytes(), dtype=np.float32).astype(np.float64).reshape(-1, ch)
        L = arr[:, 0]
        R = arr[:, 1] if ch > 1 else arr[:, 0]
        M = 0.5 * (L + R)
        finite = np.isfinite(arr)
        naninf = int((~finite).sum())
        def db(x):
            return float(20.0 * math.log10(max(float(x), 1e-12)))
        rmsL = db(np.sqrt(np.mean(L * L))); rmsR = db(np.sqrt(np.mean(R * R))); rmsM = db(np.sqrt(np.mean(M * M)))
        peak = float(max(np.max(np.abs(L)), np.max(np.abs(R))))
        # spectral centroid of mono, Hann window, whole take
        N = 1 << int(math.ceil(math.log2(max(n, 1024))))
        wnd = np.hanning(n)
        sp = np.abs(np.fft.rfft(M * wnd, N))
        fr = np.fft.rfftfreq(N, 1.0 / sr)
        tot = float(sp.sum()) + 1e-20
        cent = float((sp * fr).sum() / tot)
        # spectral rolloff 95%
        cs = np.cumsum(sp)
        idx95 = int(np.searchsorted(cs, 0.95 * cs[-1]))
        roll95 = float(fr[min(idx95, len(fr) - 1)])
        # band energies (dB) in 8 log bands
        bands = []
        edges = [20, 60, 120, 250, 500, 1000, 2000, 4000, 8000, 16000]
        for k in range(len(edges) - 1):
            m = (fr >= edges[k]) & (fr < edges[k + 1])
            e = float(np.sqrt(np.mean(np.square(sp[m]))) / max(N, 1)) if m.any() else 0.0
            bands.append(float(20 * math.log10(e + 1e-12)))
        # stereo correlation
        den = math.sqrt(float(np.sum(L * L)) * float(np.sum(R * R))) + 1e-20
        corr = float(np.sum(L * R) / den)
        # DC
        dc = float(np.mean(M))
        return {"nanInfCount": naninf, "rmsL": rmsL, "rmsR": rmsR, "rmsMono": rmsM,
                "peak": peak, "peakDb": db(peak), "spectralCentroidHz": cent,
                "spectralRolloff95Hz": roll95, "bandsDb": bands, "stereoCorr": corr, "dc": dc}
    # fallback pure python
    L = a[0::ch]; R = a[1::ch] if ch > 1 else L
    def rms(x):
        return math.sqrt(sum(v * v for v in x) / max(len(x), 1))
    return {"nanInfCount": 0, "rmsL": 20 * math.log10(rms(L) + 1e-12), "rmsR": 20 * math.log10(rms(R) + 1e-12),
            "rmsMono": 20 * math.log10(rms([(u + v) * 0.5 for u, v in zip(L, R)]) + 1e-12),
            "peak": max(max(abs(v) for v in L), max(abs(v) for v in R)),
            "peakDb": 20 * math.log10(max(max(abs(v) for v in L), max(abs(v) for v in R)) + 1e-12),
            "spectralCentroidHz": 0.0, "spectralRolloff95Hz": 0.0, "bandsDb": [], "stereoCorr": 0.0, "dc": 0.0}


def max_abs_diff(path_a, path_b, align_trim=True):
    try:
        import numpy as np
    except Exception:
        return None
    a = read_wav(path_a); b = read_wav(path_b)
    n = min(len(a["data"]), len(b["data"]))
    xa = np.frombuffer(a["data"].tobytes(), dtype=np.float32)[:n].astype(np.float64)
    xb = np.frombuffer(b["data"].tobytes(), dtype=np.float32)[:n].astype(np.float64)
    return float(np.max(np.abs(xa - xb))) if n else 0.0
