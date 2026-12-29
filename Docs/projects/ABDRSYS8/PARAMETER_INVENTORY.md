# Inventario de parámetros del Roland System-8 — PARAMETER_INVENTORY.md

> **Tipo:** Inventario · **Alcance:** Roland SYSTEM-8 (189 parámetros del contrato) · **Estado:** Borrador (2026-12-28)

Primera lista para el contrato ABDRSYS8 (`roland_system8_parameter_spec.json` +
`roland_system8.json`). Fecha: 2026-12-28.

## Reglas de verificación

- **Manual oficial**: existencia y rango confirmados en el Owner's Manual (F1) o el
  Reference Manual v1.30 (F2) de Roland.
- **Chart 1.02**: CC confirmado en la MIDI Implementation Chart 1.02 (F3).
- **RE comunitaria**: dirección SysEx o índice virtual del hilo/preset Electra One
  (F6/F7). **Todo lo RE va como SIN VERIFICAR** para el contrato, aunque el autor lo
  haya observado funcionar: no hay confirmación de Roland ni medición propia.
- **Sin verificar**: sin fuente para esa columna (hueco explícito).

Columnas SysEx: **SysEx (bytes)** = dirección de 4 bytes en el dump; **Índice virtual
Electra** = índice del par-array del preset (no es una dirección de bytes; la
correspondencia índice <-> dirección de bytes no está documentada).

## 1. OSC 1

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 1 | OSC1 Wave | 6 opciones (según variación; ver notas) | — | 19 | 46 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 2 | OSC1 Variation | 1-4 | — | 535 | 103 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 3 | OSC1 Octave | 64 / 32 / 16 / 8 / 4 / 2 (feet) | — | 25 | 47 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 4 | OSC1 Coarse Tune | -11 - 0 - +11 semitonos | — | 543 | 20 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 5 | OSC1 Fine Tune | -128 - 0 - +127 | — | 551 | 21 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 6 | OSC1 Color | 0-255 | — | — | 50 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 7 | OSC1 Mod | MAN / LFO / P.ENV / F.ENV / A.ENV / OSC3 | — | 21 | 60 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 8 | OSC1 Cross Mod | 0-255 (solo OSC1) | — | — | 52 | Manual oficial + Chart 1.02; SysEx sin verificar |

Variaciones OSC 1/2 (F2): var. 1: SAW, SQR, TRI, SAW2, SQR2, TRI2. Var. 2: NOISE SAW,
LOGIC OPERATION, FM, FM SYNC, VOWEL, COWBELL. Var. 3 (FM 2 operadores): FM 1:1, 1:1.5,
1:2, 1:3.5, 1:15, 6:1. Var. 4 (FM 5 operadores): Type A-F.

## 2. OSC 2

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 9 | OSC2 Wave | 6 opciones (según variación) | — | 29 | 61 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 10 | OSC2 Variation | 1-4 | — | 559 | 104 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 11 | OSC2 Octave | 64 / 32 / 16 / 8 / 4 / 2 (feet) | — | — | 62 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 12 | OSC2 Coarse Tune | -11 - 0 - +11 semitonos | — | 39 | 87 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 13 | OSC2 Fine Tune | -128 - 0 - +127 | — | — | 56 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 14 | OSC2 Color | 0-255 | — | — | 55 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 15 | OSC2 Mod | MAN / LFO / P.ENV / F.ENV / A.ENV / OSC3 | — | 31 | 63 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 16 | OSC2 Ring | on/off (solo OSC2) | — | 35 | 111 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 17 | OSC2 Sync | on/off (solo OSC2) | — | 37 | 112 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |

Nota RE (F6): OSC2 Coarse tiene 23 opciones en SYSTEM-8, 73 si el plug-out es
Jupiter-8 (parámetro virtual 1002 = selector de plug-out).

## 3. OSC 3 / SUB OSC

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 18 | OSC3 Wave | 6 opciones: seno -2oct / -1oct / 0, triángulo -2oct / -1oct / 0 | — | 567 | 107 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 19 | OSC3 Color | 0-255 | — | 575 | 25 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 20 | OSC3 Tune | -1200 - +1200 cents | — | 583 | 48 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |

## 4. MIXER

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 21 | Mixer OSC1 Level | 0-255 | — | — | 16 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 22 | Mixer OSC2 Level | 0-255 | — | — | 17 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 23 | Mixer OSC3 Level | 0-255 | — | — | 18 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 24 | Mixer Noise Level | 0-255 | — | — | 19 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 25 | Mixer Noise Type | white (lit) / pink (unlit) | — | 51 | 114 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |

## 5. PITCH (envolvente de pitch)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 26 | Pitch Env Amount | -128 - 0 - +127 | — | — | 22 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 27 | Pitch Env Attack | 0-255 | — | — | 23 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 28 | Pitch Env Decay | 0-255 | — | — | 24 | Manual oficial + Chart 1.02; SysEx sin verificar |

## 6. LFO

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 29 | LFO Wave | 6 opciones (según variación; ver notas) | — | 1 | 35 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 30 | LFO Variation | 1-3 | — | 519 | 14 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 31 | LFO Rate | 0-255 | — | — | 29 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 32 | LFO Pitch | -128 - 0 - +127 | — | — | 26 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 33 | LFO Filter | -128 - 0 - +127 | — | — | 28 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 34 | LFO Amp | -128 - 0 - +127 | — | — | 30 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 35 | LFO Fade Time | 0-255 | — | — | 27 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 36 | LFO Key Trig | on/off | — | 13 | 117 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 37 | LFO Trig Env | on/off | — | 15 (y 527, duplicado) | 15 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |

Variaciones LFO (F2): var. 1 Single: SIN, TRI, SAW, SQR, S&H, RND. Var. 2 Dual
(mismas x2; segundo LFO seno 5 octavas más grave). Var. 3 Resonanced Pulse: TYPE 1-6.
Solo modelo SYSTEM-8 (var. 2-3 no existen en plug-outs).

## 7. FILTER

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 38 | Filter Variation | 1-8 (ver notas) | — | 591 | 51 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 39 | Filter Type | 6 opciones (según variación; ver notas) | — | 599 | 108 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 40 | Filter Cutoff | 0-255 | **03 00 00 3A** | — | 3 | Manual oficial + Chart 1.02; **dirección RE — SIN VERIFICAR** (observada por el autor con valores 0 y 59) |
| 41 | Filter Resonance | 0-255 | **03 00 00 3B** | — | 9 | Manual oficial + Chart 1.02; **dirección RE — SIN VERIFICAR** (post #6, "perhaps") |
| 42 | Filter Env | -128 - 0 - +127 | — | — | 81 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 43 | Filter Key | -128 - 0 - +127 | — | — | 82 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 44 | Filter Velocity Sens | 0-255 | — | — | 53 | Manual oficial + Chart 1.02; SysEx sin verificar (en la lista "sin encontrar" del autor del preset) |
| 45 | Filter Attack | 0-255 | — | — | 83 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 46 | Filter Decay | 0-255 | — | — | 84 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 47 | Filter Sustain | 0-255 | — | — | 85 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 48 | Filter Release | 0-255 | — | — | 86 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 49 | HPF Cutoff | 0-255 | — | — | 79 | Manual oficial + Chart 1.02; SysEx sin verificar |

Variaciones de filtro (F2): 1 LPF/HPF; 2 SBF (Side Band Filter); 3 SYSTEM-1 (LPF);
4 JUPITER-8 (HPF+VCF); 5 JUNO-106 (HPF+VCF); 6 FORMANT 2; 7 FORMANT 3; 8 HARMONICS.
TYPE: var. 1: LPF -24/-18/-12 dB, HPF -12/-18/-24 dB; var. 2: SBF1-SBF6; var. 3/4/5:
LPF -24/-18/-12 dB; var. 6: u-a, u-e, u-i, o-a, o-e, o-i; var. 7: u-i-a, u-e-a, u-i-e,
o-i-a, o-e-a, o-i-e; var. 8: 64/32/16/8/4/2 FEET. CUTOFF = Formant (var. 6/7),
Harmonics (var. 8), Band Interval (var. 2). RESO = ancho de banda (var. 2), feedback
(var. 8). HPF CUTOFF actúa como LPF/HPF en var. 8.

## 8. AMP

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 50 | Amp Velocity Sens | 0-255 | — | — | 54 | Manual oficial + Chart 1.02; SysEx sin verificar (en la lista "sin encontrar" del autor del preset) |
| 51 | Amp Tone | -128 - 0 - +127 | — | — | 69 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 52 | Amp Level | 0-255 | — | — | 110 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 53 | Amp Attack | 0-255 | — | — | 89 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 54 | Amp Decay | 0-255 | — | — | 90 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 55 | Amp Sustain | 0-255 | — | — | 96 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 56 | Amp Release | 0-255 | — | — | 97 | Manual oficial + Chart 1.02; SysEx sin verificar |

## 9. EFFECTS (panel)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 57 | Effects Type | OD / DS / MT / FZ / CR / PH | — | 607 | 70 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 58 | Effects Tone | 0-255 | — | 615 | 71 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 59 | Effects Depth | OFF, 1-255 | — | — | 12 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 60 | Delay/Chorus Type | DLY / PAN / CH1 / CH2 / FL / DLY+CH | — | 623 | 72 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 61 | Delay/Chorus Time | 0-255 | — | — | 13 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 62 | Delay/Chorus Level | OFF, 1-255 | — | — | 94 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 63 | Reverb Type | AMBI / ROOM / HALL1 / HALL2 / PLATE / MOD | — | 631 | 73 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 64 | Reverb Time | 0-255 | — | 639 | 74 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 65 | Reverb Level | 0-255 | — | — | 91 | Manual oficial + Chart 1.02; SysEx sin verificar |

## 10. PATCH EFFECTS (menú, pp. 15-16 del Reference Manual)

Los parámetros 57, 58, 60, 63 reaparecen aquí con sus valores de menú (Type/Tone
0-255, Depth OFF/1-255, Time 0-255, Level 0-255). Los siguientes son solo de menú,
**sin CC en el chart y sin dirección SysEx conocida** (la mayoría están en la lista
"sin encontrar" del autor del preset F7):

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 66 | DlyFeedback | 0-255 | — | — | — | Manual oficial; SysEx sin verificar |
| 67 | DlyHiCut | 630 Hz - 12.5 kHz + FLAT | — | — | — | Manual oficial; SysEx sin verificar |
| 68 | DlyHDmp | 0.0 - -40.0 dB (pasos 0.5 dB) + -INF | — | — | — | Manual oficial; SysEx sin verificar |
| 69 | DlyHDmpF | lista de frecuencias (630 Hz - 12.5 kHz) | — | — | — | Manual oficial; SysEx sin verificar |
| 70 | DlyLDmp | 0.0 - -40.0 dB (pasos 0.5 dB) + -INF | — | — | — | Manual oficial; SysEx sin verificar |
| 71 | DlyLDmpF | 80 Hz - 800 Hz | — | — | — | Manual oficial; SysEx sin verificar |
| 72 | DlyDirLev | 0-255 | — | — | — | Manual oficial; SysEx sin verificar |
| 73 | Tap Time | 0-100 % (solo PAN) | — | — | — | Manual oficial; SysEx sin verificar |
| 74 | ChPreDly | 0.0 - 40.0 ms (pasos 0.5 ms) | — | — | — | Manual oficial; SysEx sin verificar |
| 75 | ChLoCut | FLAT, 20 Hz - 800 Hz | — | — | — | Manual oficial; SysEx sin verificar |
| 76 | ChHiCut | 630 Hz - 12.5 kHz + FLAT | — | — | — | Manual oficial; SysEx sin verificar |
| 77 | FlManual | 0-255 | — | — | — | Manual oficial; SysEx sin verificar |
| 78 | FlReso | 0-255 | — | — | — | Manual oficial; SysEx sin verificar |
| 79 | FlLoCut | FLAT, 20 Hz - 800 Hz | — | — | — | Manual oficial; SysEx sin verificar |
| 80 | Reverb Pre Delay | 0-100 ms | — | — | — | Manual oficial; SysEx sin verificar |
| 81 | Reverb Low Cut | FLAT, 20 Hz - 800 Hz | — | — | — | Manual oficial; SysEx sin verificar |
| 82 | Reverb High Cut | 630 Hz - 12.5 kHz + FLAT | — | — | — | Manual oficial; SysEx sin verificar |
| 83 | Reverb Density | 0-10 | — | — | — | Manual oficial; SysEx sin verificar |
| 84 | Reverb Direct Level | 0-255 | — | — | — | Manual oficial; SysEx sin verificar |

## 11. PATCH EDIT / COMMON (parámetros de patch)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 85 | Patch Name | texto (nombre del patch) | — | — | — | Manual oficial; SysEx sin verificar (en la lista "sin encontrar" del autor del preset) |
| 86 | Bend Range | 1-24 semitonos (hasta 2 octavas) | — | 103 | 41 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 87 | Bend Gain | x1 / x2 / x3 / x4 (24 x x4 = 8 octavas) | — | 479 | 49 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 88 | Condition | -128 - 0 - +127 (defecto 0; simulación de envejecimiento; se guarda en el patch) | — | — | — | Manual oficial; SysEx sin verificar (en la lista "sin encontrar" del autor del preset) |
| 89 | Patch Tempo | 40.0-300.0 BPM | — | — | — | Manual oficial; SysEx sin verificar |
| 90 | Tempo Sync | on/off | — | 107 | 118 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 91 | Mono | on/off (MONO/UNISON/POLY en panel) | — | 101 | 119 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 92 | Legato | on/off | — | 99 | 116 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 93 | Portamento Time | OFF, 1-255 | — | — | 5 | Manual oficial + Chart 1.02; SysEx sin verificar |
| 94 | Octave Shift | -3 - 0 - +3 | — | — | — | Manual oficial; SysEx sin verificar |
| 95 | Transpose | -5 - 0 - +6 semitonos | — | — | — | Manual oficial; SysEx sin verificar (en la lista "sin encontrar" del autor del preset) |
| 96 | Velocity Off | on/off | — | — | — | Manual oficial; SysEx sin verificar |
| 97 | Chord Memory | on/off | — | — | — | Manual oficial; SysEx sin verificar |
| 98 | Master Tune | 430.0 - 440.0 - 450.0 Hz (ajuste de sistema, no de patch) | — | — | — | Manual oficial; SysEx sin verificar |

## 12. PITCH BEND / MODULATION (sensibilidades)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 99 | Bend Sens Pitch | 0-255 | — | 487 | 68 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 100 | Bend Sens Filter | 0-255 | — | 495 | 75 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 101 | Mod Sens Pitch | 0-255 | — | 503 | 80 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |
| 102 | Mod Sens Filter | 0-255 | — | 511 | 109 | Manual oficial + Chart 1.02; índice RE — SIN VERIFICAR |

## 13. ARPEGGIO (guardado en el patch)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 103 | Arp On/Off | on/off | — | — | — | Manual oficial; SysEx sin verificar |
| 104 | Arp Type | 1 OCT UP / U+D / DOWN, 2 OCT UP / U+D / DOWN | — | — | — | Manual oficial; SysEx sin verificar |
| 105 | Arp Step | 1/4, 1/8, 1/16, 1/4T, 1/8T, 1/16T | — | — | — | Manual oficial; SysEx sin verificar |
| 106 | Key Hold | on/off | — | — | — | Manual oficial; SysEx sin verificar |

Hueco: el par-array Electra reserva el bloque virtual 271-319 impares (25 entradas)
para ARP, pero los nombres no están mapeados en el hilo. Ver "Huecos" al final.

## 14. STEP SEQUENCER (guardado en el patch; 1 pista por patch, 2 en performance)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 107 | Seq Scale | 1/8, 1/16, 1/32, 1/4T, 1/8T, 1/16T | — | — | — | Manual oficial; SysEx sin verificar |
| 108 | Seq Play Mode | FWD / REV / FWD&REV / INVERT / RND / KEY TRIG | — | — | — | Manual oficial; SysEx sin verificar |
| 109 | Seq Gate | -128 - 0 - +127 | — | — | — | Manual oficial; SysEx sin verificar |
| 110 | Seq Shuffle | -128 - 0 - +127 | — | — | — | Manual oficial; SysEx sin verificar |
| 111 | Seq Step Length | 1-64 pasos | — | — | — | Manual oficial; SysEx sin verificar |
| 112 | Seq First Step | 1 - longitud | — | — | — | Manual oficial; SysEx sin verificar |
| 113 | Seq Last Step | 1 - longitud | — | — | — | Manual oficial; SysEx sin verificar |
| 114 | Seq Default Gate | 1-100 (defecto 50; NO se guarda, se inicializa al apagar) | — | — | — | Manual oficial; no aplica SysEx |
| 115 | Seq Step Data | por paso: notas (hasta 8, acordes), mute, tie, rest; hasta 4 operaciones de knob por paso | — | — | — | Manual oficial; SysEx sin verificar |
| 116 | Seq Transpose (playback) | ±1 octava (teclas C3-C5; C4 cancela) | — | — | — | Manual oficial; SysEx sin verificar |
| 117 | Seq Part Mute | on/off por parte (solo performance) | — | — | — | Manual oficial; SysEx sin verificar |

## 15. PERFORMANCE (PERFORM EDIT; 64 performances A-1 - H-8)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 118 | Perf Name | texto | — | — | — | Manual oficial; SysEx sin verificar |
| 119 | Perf Mode | DUAL (4 notas por parte) / SINGLE (8 notas en la parte tocada) | — | — | — | Manual oficial; SysEx sin verificar |
| 120 | Perf Level | -INF, -53.0 - 0.0 - +10.0 dB | — | — | — | Manual oficial; SysEx sin verificar |
| 121 | Part Balance | LW64 - 0 - UP63 | — | — | — | Manual oficial; SysEx sin verificar |
| 122 | Tempo Src | KNOB / PERF | — | — | — | Manual oficial; SysEx sin verificar |
| 123 | Perf Tempo | 40.0-300.0 BPM | — | — | — | Manual oficial; SysEx sin verificar |
| 124 | Arp Src | LOWER / UPPER | — | — | — | Manual oficial; SysEx sin verificar |
| 125 | Arp Dst | LOWER / UPPER / UP&LW | — | — | — | Manual oficial; SysEx sin verificar |
| 126 | Prm Src (INPUT) | SYSTEM / PERFORM | — | — | — | Manual oficial; SysEx sin verificar |
| 127 | Ref Note | C0 - C4 | — | — | — | Manual oficial; SysEx sin verificar |
| 128 | CV/GATE Out Src | ALL, KBD L/U/U&L, STEP SEQ L/U, PATCH L/U, USB OMNI/CH1-16, MIDI IN OMNI/CH1-16 | — | — | — | Manual oficial; SysEx sin verificar |
| 129 | Bend Range (perf) | 1-24 | — | — | — | Manual oficial; SysEx sin verificar |
| 130 | Portamento (perf) | OFF / ALWAYS / LEGATO | — | — | — | Manual oficial; SysEx sin verificar |
| 131 | PortTime (perf) | 0-127 | — | — | — | Manual oficial; SysEx sin verificar |
| 132 | INPUT (Voc) Carrier | parte usada como carrier del vocoder | — | — | — | Manual oficial; SysEx sin verificar |

## 16. PART EDIT (por parte: UPPER / LOWER; x2)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 133 | Part Patch | modelo + banco-número (SYS8/PLG1-3, A1-H8) | — | — | — | Manual oficial; SysEx sin verificar |
| 134 | Part Level | -INF, -53.0 - 0.0 - +10.0 dB | — | — | — | Manual oficial; SysEx sin verificar |
| 135 | Part Pan | L5 - CENTER - R5 | — | — | — | Manual oficial; SysEx sin verificar |
| 136 | Part Range Lower | C - G9 | — | — | — | Manual oficial; SysEx sin verificar |
| 137 | Part Range Upper | C - G9 | — | — | — | Manual oficial; SysEx sin verificar |
| 138 | Part Octave | -3 - 0 - +3 | — | — | — | Manual oficial; SysEx sin verificar |
| 139 | Part Transpose | -12 - 0 - +12 | — | — | — | Manual oficial; SysEx sin verificar |
| 140 | Part Fine Tune | -100 - 0 - +100 | — | — | — | Manual oficial; SysEx sin verificar |
| 141 | Part Rx Bend | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 142 | Part Rx Mod | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 143 | Part Rx Hold | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 144 | Part Rx Express | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |

## 17. SYSTEM (pp. 25-28 del Reference Manual; ajustes globales, no de patch)

| # | Parámetro | Rango / valores | SysEx (bytes) | Índice virtual Electra | CC | Verificación |
|---|---|---|---|---|---|---|
| 145 | LCD Contrast | 1-10 | — | — | — | Manual oficial; SysEx sin verificar |
| 146 | Knob LED | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 147 | LED Bright | 1-10 | — | — | — | Manual oficial; SysEx sin verificar |
| 148 | Auto Off | OFF / 30min / 240min | — | — | — | Manual oficial; SysEx sin verificar |
| 149 | Startup | PATCH / PERFORM | — | — | — | Manual oficial; SysEx sin verificar |
| 150 | StartupPAT | MANUAL, SYS8 A1-H8, PLG1 A1-H8 | — | — | — | Manual oficial; SysEx sin verificar |
| 151 | StartupPRF | A-1 - H-8 | — | — | — | Manual oficial; SysEx sin verificar |
| 152 | Knob Mode | DIRECT / CATCH | — | — | — | Manual oficial; SysEx sin verificar |
| 153 | LED Demo | OFF / 1-10 min | — | — | — | Manual oficial; SysEx sin verificar |
| 154 | Fixed Velo | 1-127 | — | — | — | Manual oficial; SysEx sin verificar |
| 155 | Velo Crv | LIGHT / MEDIUM / HEAVY | — | — | — | Manual oficial; SysEx sin verificar |
| 156 | Velo Offset | -10 - 0 - +10 | — | — | — | Manual oficial; SysEx sin verificar |
| 157 | Hold Polarity | STD / RVS | — | — | — | Manual oficial; SysEx sin verificar |
| 158 | Exp Polarity | STD / RVS | — | — | — | Manual oficial; SysEx sin verificar |
| 159 | Local Sw | OFF / ON / SURFACE | — | — | — | Manual oficial; SysEx sin verificar |
| 160 | Boost Mode | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 161 | Output Gain | -12 - 0 - +12 dB | — | — | — | Manual oficial; SysEx sin verificar |
| 162 | Patch Tempo (system) | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 163 | TempoSync | AUTO / MIDI / USB / INT | — | — | — | Manual oficial; SysEx sin verificar |
| 164 | Rx StartStop | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 165 | Sync Output | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 166 | Device ID | 17-32 | — | — | — | Manual oficial; SysEx sin verificar |
| 167 | Remote Kbd | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 168 | Omni Mode | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 169 | Patch Ch | 1-16 | — | — | — | Manual oficial; SysEx sin verificar |
| 170 | Perf Ch | OFF / 1-16 | — | — | — | Manual oficial; SysEx sin verificar |
| 171 | Upper Ch | 1-16 | — | — | — | Manual oficial; SysEx sin verificar |
| 172 | Lower Ch | 1-16 | — | — | — | Manual oficial; SysEx sin verificar |
| 173 | USBMIDI Thru | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 174 | Soft Thru | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 175 | Tx/Rx Prog Chg | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 176 | Tx/Rx Bank Sel | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 177 | Tx/Rx Edit Data | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 178 | CV/GATE Scale | -100 - 0 - +100 | — | — | — | Manual oficial; SysEx sin verificar |
| 179 | CV/GATE Fine Tune | -100 - 0 - +100 | — | — | — | Manual oficial; SysEx sin verificar |
| 180 | CV/GATE Ref Note | C0 - C4 | — | — | — | Manual oficial; SysEx sin verificar |
| 181 | CV/GATE Src | ALL, KBD L/U/U&L, STEP SEQ L/U, PATCH L/U, USB OMNI/CH1-16, MIDI IN OMNI/CH1-16 | — | — | — | Manual oficial; SysEx sin verificar |
| 182 | CV/GATE Bend Range | 1-24 | — | — | — | Manual oficial; SysEx sin verificar |
| 183 | CV/GATE Portamento | OFF / ALWAYS / LEGATO | — | — | — | Manual oficial; SysEx sin verificar |
| 184 | CV/GATE PortTime | 0-127 | — | — | — | Manual oficial; SysEx sin verificar |
| 185 | Input Gain | -20 / -10 / 0 / +10 dB | — | — | — | Manual oficial; SysEx sin verificar |
| 186 | Input Tempo Sync | OFF / ON | — | — | — | Manual oficial; SysEx sin verificar |
| 187 | Input (Voc) Formant | 0-255 | — | — | — | Manual oficial; SysEx sin verificar |
| 188 | Input (Voc) Consonant | -40 - 0 - +40 dB | — | — | — | Manual oficial; SysEx sin verificar |
| 189 | Input (Voc) Balance | D128 - 0 - W127 | — | — | — | Manual oficial; SysEx sin verificar |

Nota: INPUT (Dly) e INPUT (Rev) comparten los parámetros de Delay/Reverb del patch
(§10); no se cuentan aparte. El botón VOCODER on/off no se guarda en el patch (F2,
p. 38); en performance se recuerda solo si Prm Src = PERFORM.

## Resumen de cobertura

| Métrica | Nº |
|---|---|
| Parámetros inventariados | **189** (#1-189) |
| Con existencia + rango verificados por manual oficial (F1/F2) | 189 |
| Con CC asignado (Chart 1.02, F3) | 75 |
| Con dirección SysEx en bytes (RE comunitaria) | 2 (Cutoff `03 00 00 3A`, Resonance `03 00 00 3B`) |
| Con índice virtual Electra (RE comunitaria) | 37 entradas en 36 filas (36 parámetros únicos; LFO Trig Env con índice duplicado 15 y 527) |
| Con alguna referencia SysEx (bytes o virtual) | 38 |
| **Sin ninguna referencia SysEx** | **151** |
| **Sin verificar para el contrato (ninguna dirección SysEx confirmada por Roland, VST o hardware propio)** | **189 (todos)** |

Desglose por sección: OSC1 8, OSC2 9, OSC3 3, Mixer 5, Pitch 3, LFO 9, Filter 12,
Amp 7, Effects panel 9, Patch Effects menú 19, Patch Edit/Common 14, Bend/Mod sens 4,
Arpegio 4, Step Sequencer 11, Performance 15, Part Edit 12, System 45. Total: 189.

## Inconsistencias y huecos detectados (no forzar reconciliación)

1. **Cutoff/Resonance no encajan en el esquema del par-array.** Las direcciones de
   bytes `03 00 00 3A/3B` no se corresponden limpiamente con los índices impares del
   par-array Electra (las direcciones decodificadas del dump van 1-159 impares para
   patch). Se registran tal como las da el hilo, sin forzar la reconciliación.
2. **LFO Trig Env duplicado** en el par-array: índice 15 y 527, mismo CC 15.
3. **Bloque ARP virtual 271-319 impares (25 entradas) sin nombres asignados.** Solo se
   conocen los 4 parámetros de arpegio del panel; el resto del bloque es hueco.
4. **Bloque virtual 455-471 impares (9 entradas) sin nombres asignados.**
5. **Excel del hilo Electra One no localizado** (prometido en el mensaje #22).
6. **Fichero del preset Electra One (`.epr`) no descargado**: vive en app.electra.one y
   el enlace directo no quedó expuesto en el texto del foro.
7. **Parámetros con CC pero sin índice virtual** (p. ej. OSC1 Color CC50, OSC2 Octave
   CC62, OSC2 Fine CC56, OSC2 Color CC55, Mixer Levels CC16-19, Pitch Env CC22-24,
   LFO Rate/Pitch/Filter/Amp/Fade CC26-30, Filter Env/Key/Velo/A/D/S/R CC53/81-86,
   HPF CC79, Amp CC54/69/89/90/96/97/110, FX Depth/Time/Level CC12/13/91/94,
   Portamento CC5): su dirección SysEx es hueco.
8. **~25 parámetros "sin encontrar" según el autor del preset** (F7): sobre todo
   parámetros de FX del menú (§10), Condition, Patch Name, ARP, Transpose,
   Filter/Amp velocity sens.
9. **Plug-outs (JUPITER-8 / JUNO-106 / JX-3P):** el inventario cubre el modelo
   SYSTEM-8. Los plug-outs tienen conjuntos de parámetros distintos (p. ej. OSC2
   Coarse con 73 opciones en Jupiter-8); sus mapas no están inventariados aquí.
10. **Estructura del dump de patch:** petición desde `03 00 00 00`, longitud
    `00 00 04 7F`, 108 peticiones; el System-8 responde en partes más pequeñas y no
    devuelve partes sin usar. El layout de bytes del patch completo (qué offset
    corresponde a cada parámetro) no está documentado: es el hueco principal.
11. **Formato de los archivos `.s8p` / `.s8f` / `.bin` de la SD:** no documentado en
    ninguna fuente consultada.

## Qué falta para cerrar el contrato

1. **Salida de `vst3 inspect` del VST del System-8 instalado por el usuario**
   (pendiente de llegada): nombres, rangos y CC del plugin; contraste directo con
   este inventario. Es el siguiente insumo previsto por el protocolo 13.
2. **Hardware (o capturas SysEx del hardware):** dumps DT1 reales de un patch
   conocido para verificar las 2 direcciones en bytes y resolver la correspondencia
   índice virtual <-> dirección de bytes; verificar el bloque ARP y los parámetros
   de FX del menú; medir el layout completo del patch.
3. **Excel del hilo Electra One** (si el autor lo publica) y/o **fichero `.epr` del
   preset** (app.electra.one): completarían los ~114 parámetros virtuales sin nombre
   asignado.
4. **Contraste de plug-outs:** mapas de parámetros de JUPITER-8 / JUNO-106 / JX-3P
   (los layouts V2 del preset los cubren parcialmente).
5. **Formato `.s8p`/`.s8f`:** necesario solo si el contrato debe cubrir
   importación/exportación por SD; de momento fuera del alcance del contrato de
   parámetros.
