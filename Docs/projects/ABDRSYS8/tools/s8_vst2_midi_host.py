#!/usr/bin/env python3
"""Host VST2 minimo para SYSTEM-8 (VST2) con puerto MIDI de Windows.

Carga el DLL VST2, abre un puerto MIDI virtual de Windows (p. ej. loopMIDI) con
winmm, envia tramas DT1/RQ1 por ese puerto y escucha lo que devuelve el plugin
(por el mismo puerto) y por eventos del host (audioMasterProcessEvents).

Uso:
  python s8_vst2_midi_host.py --list
  python s8_vst2_midi_host.py --port loopMIDI --dt1 "03 00 00 3A=00 00" --wait 3
  python s8_vst2_midi_host.py --port loopMIDI --rq1 "03 00 00 3A=02" --wait 3
  python s8_vst2_midi_host.py --port loopMIDI --raw "F0 41 10 00 00 7E 11 03 00 00 3A 02 67 F7"
  python s8_vst2_midi_host.py --port loopMIDI --editor --dt1 "03 00 00 3A=00 00" --wait 20

Requisito: el plugin debe tener seleccionados los mismos puertos MIDI (IN y OUT)
en su pagina SYSTEM/MIDI (usa --editor para abrir la ventana y elegirlos).
"""
import argparse
import ctypes
import ctypes.wintypes as wt
import os
import sys
import threading
import time

DLL = r"C:\Program Files\Roland VS\SYSTEM-8\SYSTEM-8(VST2 64bit).dll"
winmm = ctypes.WinDLL("winmm")
user32 = ctypes.WinDLL("user32")

MMSYSERR_NOERROR = 0
CALLBACK_NULL = 0
CALLBACK_FUNCTION = 0x00030000
MIM_DATA = 0x3C3
MIM_LONGDATA = 0x3C4
MIM_LONGERROR = 0x3C6
MHDR_DONE = 0x00000001
MHDR_PREPARED = 0x00000002


class MIDIINCAPS(ctypes.Structure):
    _fields_ = [("wMid", wt.WORD), ("wPid", wt.WORD), ("vDriverVersion", wt.UINT),
                ("szPname", wt.WCHAR * 32), ("dwSupport", wt.DWORD)]


class MIDIOUTCAPS(ctypes.Structure):
    _fields_ = [("wMid", wt.WORD), ("wPid", wt.WORD), ("vDriverVersion", wt.UINT),
                ("szPname", wt.WCHAR * 32), ("wTechnology", wt.WORD),
                ("wVoices", wt.WORD), ("wNotes", wt.WORD), ("wChannelMask", wt.WORD),
                ("dwSupport", wt.DWORD)]


class MIDIHDR(ctypes.Structure):
    _fields_ = [("lpData", ctypes.c_void_p), ("dwBufferLength", wt.DWORD),
                ("dwBytesRecorded", wt.DWORD), ("dwUser", ctypes.c_void_p),
                ("dwFlags", wt.DWORD), ("lpNext", ctypes.c_void_p),
                ("reserved", ctypes.c_void_p), ("dwOffset", wt.DWORD),
                ("dwReserved", ctypes.c_void_p * 8)]


def list_ports():
    ins, outs = [], []
    n = winmm.midiInGetNumDevs()
    for i in range(n):
        c = MIDIINCAPS()
        if winmm.midiInGetDevCapsW(i, ctypes.byref(c), ctypes.sizeof(c)) == 0:
            ins.append((i, c.szPname))
    n = winmm.midiOutGetNumDevs()
    for i in range(n):
        c = MIDIOUTCAPS()
        if winmm.midiOutGetDevCapsW(i, ctypes.byref(c), ctypes.sizeof(c)) == 0:
            outs.append((i, c.szPname))
    return ins, outs


def find_port(name):
    ins, outs = list_ports()
    i_in = next((i for i, n in ins if name.lower() in n.lower()), None)
    i_out = next((i for i, n in outs if name.lower() in n.lower()), None)
    return i_in, i_out, ins, outs


INCB = ctypes.WINFUNCTYPE(None, ctypes.c_void_p, wt.UINT, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p)
OUTCB = ctypes.WINFUNCTYPE(None, ctypes.c_void_p, wt.UINT, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p)


class MidiSniffer:
    """Abre un puerto de entrada winmm y registra todo lo que llegue (SysEx y cortos)."""

    def __init__(self, dev_in):
        self.h = ctypes.c_void_p()
        self.buffers = []
        self.headers = []
        self.lock = threading.Lock()
        self.messages = []
        self.callback = INCB(self._cb)
        rc = winmm.midiInOpen(ctypes.byref(self.h), dev_in, self.callback, None, CALLBACK_FUNCTION)
        if rc != 0:
            raise RuntimeError(f"midiInOpen error {rc}")
        for _ in range(16):
            buf = ctypes.create_string_buffer(4096)
            hdr = MIDIHDR()
            hdr.lpData = ctypes.cast(buf, ctypes.c_void_p)
            hdr.dwBufferLength = 4096
            self.buffers.append(buf)
            self.headers.append(hdr)
            winmm.midiInPrepareHeader(self.h, ctypes.byref(hdr), ctypes.sizeof(hdr))
            winmm.midiInAddBuffer(self.h, ctypes.byref(hdr), ctypes.sizeof(hdr))
        winmm.midiInStart(self.h)

    def _cb(self, hmidi, msg, inst, p1, p2):
        if msg == MIM_LONGDATA and p1:
            hdr = MIDIHDR.from_address(p1)
            try:
                if hdr.dwBytesRecorded:
                    data = ctypes.string_at(hdr.lpData, hdr.dwBytesRecorded)
                    with self.lock:
                        self.messages.append((time.time(), "in-sysex", data))
            finally:
                winmm.midiInAddBuffer(self.h, ctypes.byref(hdr), ctypes.sizeof(hdr))
        elif msg == MIM_DATA:
            data = bytes([(p1 or 0) & 0xFF, ((p1 or 0) >> 8) & 0xFF, ((p1 or 0) >> 16) & 0xFF])
            with self.lock:
                self.messages.append((time.time(), "in-short", data))

    def close(self):
        try:
            winmm.midiInStop(self.h)
            winmm.midiInReset(self.h)
            for hdr in self.headers:
                winmm.midiInUnprepareHeader(self.h, ctypes.byref(hdr), ctypes.sizeof(hdr))
            winmm.midiInClose(self.h)
        except Exception:
            pass


class MidiSender:
    def __init__(self, dev_out):
        self.h = ctypes.c_void_p()
        rc = winmm.midiOutOpen(ctypes.byref(self.h), dev_out, None, None, CALLBACK_NULL)
        if rc != 0:
            raise RuntimeError(f"midiOutOpen error {rc}")

    def send(self, data: bytes):
        buf = ctypes.create_string_buffer(bytes(data), len(data))
        hdr = MIDIHDR()
        hdr.lpData = ctypes.cast(buf, ctypes.c_void_p)
        hdr.dwBufferLength = len(data)
        winmm.midiOutPrepareHeader(self.h, ctypes.byref(hdr), ctypes.sizeof(hdr))
        rc = winmm.midiOutLongMsg(self.h, ctypes.byref(hdr), ctypes.sizeof(hdr))
        t0 = time.time()
        while not (hdr.dwFlags & MHDR_DONE) and time.time() - t0 < 2:
            time.sleep(0.005)
        winmm.midiOutUnprepareHeader(self.h, ctypes.byref(hdr), ctypes.sizeof(hdr))
        return rc

    def close(self):
        try:
            winmm.midiOutClose(self.h)
        except Exception:
            pass


def checksum(addr, data):
    return (128 - ((sum(addr) + sum(data)) % 128)) % 128


def build_sysex(cmd, addr, data, dev=0x10, model=0x00):
    """cmd: 0x12 DT1, 0x11 RQ1. addr/data: listas de bytes (4 y N)."""
    body = [0xF0, 0x41, dev & 0x7F, 0x00, model & 0x7F, 0x7E, cmd] + list(addr) + list(data)
    body.append(checksum(addr, data))
    body.append(0xF7)
    return bytes(body)


def parse_hex(s):
    s = s.replace(",", " ").strip()
    return [int(x, 16) for x in s.split()]


def parse_frame(args):
    out = []
    for a in args.dt1 or []:
        left, right = a.split("=")
        addr = parse_hex(left)
        data = parse_hex(right)
        out.append(("DT1", build_sysex(0x12, addr, data, args.dev)))
    for a in args.rq1 or []:
        left, right = a.split("=")
        addr = parse_hex(left)
        size = parse_hex(right)
        out.append(("RQ1", build_sysex(0x11, addr, size, args.dev)))
    for a in args.raw or []:
        out.append(("RAW", bytes(parse_hex(a))))
    return out


# ---------------- VST2 host ----------------
class VstTimeInfo(ctypes.Structure):
    _fields_ = [("samplePos", ctypes.c_double), ("sampleRate", ctypes.c_double),
                ("nanoSeconds", ctypes.c_double), ("ppqPos", ctypes.c_double),
                ("tempo", ctypes.c_double), ("barStartPos", ctypes.c_double),
                ("cycleStartPos", ctypes.c_double), ("cycleEndPos", ctypes.c_double),
                ("timeSigNumerator", ctypes.c_int32), ("timeSigDenominator", ctypes.c_int32),
                ("smpteOffset", ctypes.c_int32), ("smpteRate", ctypes.c_int32),
                ("tempoSamples", ctypes.c_int32), ("timeSigSamples", ctypes.c_int32),
                ("flags", ctypes.c_int32), ("reserved", ctypes.c_int32)]


TI = VstTimeInfo()
TI.sampleRate = 48000.0
TI.tempo = 120.0
TI.timeSigNumerator = 4
TI.timeSigDenominator = 4
TI.flags = 0x7F

HOSTEVENTS = []


@ctypes.WINFUNCTYPE(ctypes.c_longlong, ctypes.c_void_p, ctypes.c_int32, ctypes.c_int32,
                    ctypes.c_longlong, ctypes.c_void_p, ctypes.c_float)
def host_callback(effect, opcode, index, value, ptr, opt):
    if opcode == 1:
        return 2400
    if opcode == 6:
        return 1
    if opcode == 7:
        return ctypes.addressof(TI)
    if opcode == 8:
        if ptr:
            try:
                n = ctypes.c_int32.from_address(ptr).value
                ev = ctypes.c_void_p.from_address(ptr + 8)
                for i in range(max(0, min(n, 64))):
                    HOSTEVENTS.append(hex(ev[i] or 0))
            except Exception:
                pass
        return 1
    if opcode == 16:
        return 48000
    if opcode == 17:
        return 512
    if opcode == 23:
        return 2
    if opcode == 24:
        return 1
    if opcode == 32:
        if ptr:
            ctypes.memmove(ptr, b"FreebuffHost", 13)
        return 1
    if opcode == 33:
        if ptr:
            ctypes.memmove(ptr, b"s8_midi_host", 13)
        return 1
    if opcode == 34:
        return 1
    if opcode == 37:
        s = ctypes.string_at(ptr).decode("latin1") if ptr else ""
        return 1 if s in ("sendVstEvents", "sendVstMidiEvent", "sendVstTimeInfo", "supplyIdle",
                          "openWindow", "closeWindow", "startStopProcess", "receiveVstEvents",
                          "receiveVstMidiEvent") else 0
    if opcode == 38:
        return 1
    return 0


DISPATCH = ctypes.WINFUNCTYPE(ctypes.c_longlong, ctypes.c_void_p, ctypes.c_int32, ctypes.c_int32,
                              ctypes.c_longlong, ctypes.c_void_p, ctypes.c_float)
PROCESS = ctypes.WINFUNCTYPE(None, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p),
                             ctypes.POINTER(ctypes.c_void_p), ctypes.c_int32)


class Vst2Plugin:
    def __init__(self, dll=DLL):
        os.add_dll_directory(os.path.dirname(dll))
        self.lib = ctypes.CDLL(dll)
        self.lib.VSTPluginMain.restype = ctypes.c_void_p
        self.lib.VSTPluginMain.argtypes = [ctypes.c_void_p]
        self.aeff = self.lib.VSTPluginMain(ctypes.cast(host_callback, ctypes.c_void_p))
        if not self.aeff:
            raise RuntimeError("VSTPluginMain devolvio NULL")
        disp_ptr = ctypes.c_void_p.from_address(self.aeff + 8).value
        self.disp = DISPATCH(disp_ptr)
        self.proc = PROCESS(ctypes.c_void_p.from_address(self.aeff + 16).value)
        for op, idx, val in [(0, 0, 0), (10, 0, 48000), (11, 0, 512), (12, 0, 1)]:
            self.disp(self.aeff, op, idx, val, None, 0.0)

    def idle(self):
        self.disp(self.aeff, 19, 0, 0, None, 0.0)

    def edit_open(self, hwnd):
        return self.disp(self.aeff, 14, 0, 0, ctypes.c_void_p(hwnd), 0.0)

    def edit_close(self):
        self.disp(self.aeff, 15, 0, 0, None, 0.0)

    def close(self):
        self.disp(self.aeff, 1, 0, 0, None, 0.0)

    def render_block(self, nframes=512):
        out0 = (ctypes.c_float * nframes)()
        out1 = (ctypes.c_float * nframes)()
        outs = (ctypes.c_void_p * 2)(ctypes.cast(out0, ctypes.c_void_p),
                                     ctypes.cast(out1, ctypes.c_void_p))
        ins = (ctypes.c_void_p * 2)(None, None)
        self.proc(self.aeff, ins, outs, nframes)


def main():
    ap = argparse.ArgumentParser(description="Host VST2 SYSTEM-8 con MIDI de Windows")
    ap.add_argument("--list", action="store_true", help="listar puertos MIDI de Windows y salir")
    ap.add_argument("--port", help="nombre (o parte) del puerto MIDI virtual (ej. loopMIDI)")
    ap.add_argument("--dev", type=lambda s: int(s, 0), default=0x10, help="device ID SysEx (def. 0x10)")
    ap.add_argument("--dt1", action="append", help='direccion=datos, ej. "03 00 00 3A=00 00"')
    ap.add_argument("--rq1", action="append", help='direccion=tamano, ej. "03 00 00 3A=02"')
    ap.add_argument("--raw", action="append", help="trama SysEx completa en hex")
    ap.add_argument("--wait", type=float, default=3.0, help="segundos escuchando tras enviar (def. 3)")
    ap.add_argument("--editor", action="store_true", help="abrir la ventana del plugin (para elegir los puertos MIDI)")
    ap.add_argument("--editor-hold", type=float, default=15.0, help="segundos que la ventana queda abierta")
    args = ap.parse_args()

    ins, outs = list_ports()
    print("Puertos MIDI de entrada:")
    for i, n in ins:
        print(f"  in  {i}: {n}")
    print("Puertos MIDI de salida:")
    for i, n in outs:
        print(f"  out {i}: {n}")
    if args.list:
        return 0

    if not args.port:
        print("ERROR: falta --port (nombre del puerto MIDI virtual).", file=sys.stderr)
        return 2
    dev_in, dev_out, _, _ = find_port(args.port)
    if dev_in is None or dev_out is None:
        print(f"ERROR: no hay puerto MIDI virtual que coincida con '{args.port}'.", file=sys.stderr)
        print("Instala loopMIDI (u otro cable MIDI virtual), crea un puerto y repite.", file=sys.stderr)
        return 3

    frames = parse_frame(args)
    plugin = Vst2Plugin()
    print("Plugin VST2 cargado.")

    sniffer = MidiSniffer(dev_in)
    sender = MidiSender(dev_out)
    print(f"Puerto MIDI abierto: in={dev_in} out={dev_out} ('{args.port}')")

    def send_all():
        for kind, frame in frames:
            rc = sender.send(frame)
            print(f"TX {kind}: {' '.join(f'{b:02X}' for b in frame)} (rc={rc})")

    try:
        if args.editor:
            import tkinter as tk
            root = tk.Tk()
            root.title("SYSTEM-8 VST2 - host")
            root.geometry("1000x700+60+60")
            root.update_idletasks()
            hwnd = user32.GetParent(root.winfo_id())
            print("effEditOpen:", plugin.edit_open(hwnd))
            t0 = time.time()
            sent = [False]
            log_pos = [0]

            def tick():
                plugin.idle()
                plugin.render_block()
                if not sent[0] and time.time() - t0 > 2.0:
                    send_all()
                    sent[0] = True
                while log_pos[0] < len(sniffer.messages):
                    ts, kind, data = sniffer.messages[log_pos[0]]
                    log_pos[0] += 1
                    print(f"RX {kind} ({len(data)} B): {' '.join(f'{b:02X}' for b in data)}")
                if time.time() - t0 > max(args.wait + 2.0, args.editor_hold):
                    print("effEditClose:", plugin.edit_close())
                    root.destroy()
                    return
                root.after(50, tick)

            root.after(50, tick)
            root.mainloop()
        else:
            send_all()
            t0 = time.time()
            log_pos = 0
            while time.time() - t0 < args.wait:
                plugin.render_block()
                time.sleep(0.01)
                while log_pos < len(sniffer.messages):
                    ts, kind, data = sniffer.messages[log_pos]
                    log_pos += 1
                    print(f"RX {kind} ({len(data)} B): {' '.join(f'{b:02X}' for b in data)}")
        if HOSTEVENTS:
            print("Eventos del host recibidos del plugin:", HOSTEVENTS[:20])
        print("Total mensajes MIDI recibidos del plugin:", len(sniffer.messages))
        if not sniffer.messages:
            print("El plugin no ha enviado nada por el puerto MIDI (revisa que IN/OUT del plugin sean este puerto).")
    finally:
        sniffer.close()
        sender.close()
        plugin.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
