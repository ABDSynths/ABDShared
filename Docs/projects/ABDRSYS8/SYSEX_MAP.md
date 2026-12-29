# Mapa SysEx del Roland System-8 — SYSEX_MAP.md

> **Tipo:** Mapa de referencia · **Alcance:** Roland SYSTEM-8 (SysEx, VST2/VST3, firmware 1.32) · **Estado:** Borrador (2026-12-28) — sin verificar contra hardware

Fecha: 2026-12-28. Encargo: `ENCARGO_FREEBUFF_SYSEX_SYSTEM8.md`.
Fuentes: recursos `Script.xml` del VST3 instalado (Roland SYSTEM-8 v1.4.1.0) y del VST2
instalado (v1.3.3, 20-ene-2020), binario `SYSTEM-8.vst3` analizado con Ghidra 12.1.4,
inspección estática y host propio para el DLL VST2, Excel de la comunidad (hilo Electra
One, post #24), inventario `PARAMETER_INVENTORY.md` y firmware v1.32 (`SYSTEM8_UP.BIN`).
Sala limpia: este documento contiene solo direcciones, rangos y codificaciones; no se
copia código, DSP, muestras ni presets.

## 1. Resumen ejecutivo

1. **Mapa completo del motor SYSTEM-8 (modelo `fm`) extraído del recurso que carga el
   VST**: `C:\Program Files\Roland\SYSTEM-8\Script\Script.xml` (181 KB) describe la
   memoria del modelo con direcciones SysEx de 4 bytes (base 128). 8.360 hojas en total
   (5.558 no reservadas). El VST las usa: el binario referencia `Script.xml`
   (`FUN_1805af970`), un cargador "Koa Script" (`FUN_180283f30`) y la propia tabla de
   tipos de valor `int1x7..int8x4 / stringNx7 / stringNx4` (`0x180b29e98`, usada por
   `FUN_1802b4d80` / `FUN_1802b4a10`). La revisión del VST2 (v1.3.3, 20-ene-2020,
   `C:\Program Files\Roland VS\SYSTEM-8\Script\Script.xml`, 8.436 hojas) coincide en
   dirección y tipo con la del VST3 en todas las hojas comunes salvo dos nombres
   (§11): el mapa queda confirmado por **dos revisiones independientes** del recurso.
2. **Áreas del mapa** (primer byte de la dirección): `00` y `02` = sistema/synth
   globales; `03` = patch (edit buffer; 03 00 00 00..03 00 04 7F); `05` = PATCH2
   (extensión del patch: Velo Sens, Patch Tempo, Delay/Chorus/Flanger/Reverb de menú,
   MFX, Chord Memory); `06` = PATCH3 (secuenciador de 64 pasos); `01` = SETUP
   (`SETUP.COM` en `01 50 00 00`..`01 50 02 48`, hallado solo en el binario VST2;
   `ARP`/`SCAT` DUMMY en el Script.xml); `20/28/48` = copias de usuario (`usrX`, `usr2X`, `usr3X`, mismo layout);
   `7F 7F 00 00` = `vm` (modelo virtual de plug-outs, no desarrollado aquí).
3. **Corrección al mapa comunitario**: la dirección de Cutoff es `03 00 00 3A` (2 bytes:
   `03 00 00 3A..3B`) y la de Resonance es `03 00 00 3E` (2 bytes: `03 00 00 3E..3F`),
   no `03 00 00 3B`. El `3B` del post #6 es el segundo byte de Cutoff; el Excel del post
   #24 ya daba `3B`/`3F` como *último* byte de cada ranura (`3A`/`3E` base).
4. **Huecos del Excel comunitario resueltos**: el bloque `05 …` (filas 114-141 tenían
   el nombre pero ninguna dirección), el secuenciador `06 …` (filas 104-113 en blanco),
   el nombre de patch (16 caracteres en `03 00 01 00..1F`) y los patrones de arpegio,
   CV y sensibilidad (`03 00 02` y `03 00 03`).
5. **Prueba funcional con los VST (negativa)**: los renders por `ABDAudioLab_Cli vst3
   render --sysex` son idénticos al render base en las 23 variantes DT1/RQ1 probadas
   (Cutoff/Resonance/Release/LFO Rate a 0 y 255; device IDs 0x00..0x1F, 0x7F; modelo
   0x7E/0x7F; dirección base y dirección «último byte»; handshake previo `70 00 02 00`).
   El plugin recibe el frame (`sysexEmittedFrames:1`, 15 bytes) pero no cambia el audio.
   El VST3 no expone parámetros VST3 (`vst3 inspect`: 0). El VST2 (v1.3.3) se ha probado
   con un host VST2 propio: `numParams = 0`, audio determinista idéntico con/sin DT1
   (Cutoff 0/255, Resonance 127) y 0 eventos SysEx de salida; el DLL usa `winmm`
   (`midiInOpen`), así que su vía SysEx es un puerto MIDI de Windows, no eventos del
   host (§5.1). No se ha podido verificar empíricamente ninguna dirección contra los VST.
6. **Firmware v1.32**: sin mapa extraíble en esta sesión. Los 6 binarios del tar están
   empaquetados/codificados (entropía 6,97-8,0 en el modelo y la app; 4,4-4,6 en los
   plug-outs; cabeceras propietarias; sin `03 00 00 3A` ni `7E 12` interpretables).
   Queda pendiente (ver §7).
7. **Ajustes de sistema y performance**: los binarios (VST2 y VST3) traen la lista de
   nombres `fm.*` (1.428 hojas, p. ej. `fm.SYSTEM.COM.MIDI Device ID`), que no está en
   ningún `Script.xml`. Ghidra sobre el VST2 localiza la tabla nombre→dirección que usa
   el plugin (`FUN_180092ce0`: 744 pares, §11.1): confirma las direcciones del
   `Script.xml`, añade **`fm.SETUP.COM.*`** (`01 50 00 00`..`01 50 02 48`; 21 campos con
   nombre y 39 reservas) y **no da dirección a ningún `fm.PERFORM.*` ni a los demás
   `fm.SYSTEM.COM.*`** (solo Local SW `00 00 00 00`, Master Tune `00 00 00 01` y
   MASTER TUNE `00 00 00 02`, los tres ya en el `Script.xml`). Los 75 parámetros del
   inventario sin dirección siguen sin ella (§8, §11).

## 2. Formato de trama y codificación

Trama (coincide con el hilo, el Excel y el parser del VST):

```
F0 41 <dev> 00 00 7E <cmd> <a0> <a1> <a2> <a3> <datos…> <chk> F7
```

- `dev` = Device ID (17-32 en el panel = 0x11..0x20; el hilo y el VST usan también
  `0x10`; el binario compara `dev` con el ajuste `InRolandMessageDeviceId`).
- `00 00 7E` = Model ID SYSTEM-8. `cmd`: `0x12` = DT1 (datos), `0x11` = RQ1 (petición).
- Dirección: 4 bytes de 7 bits, base 128 (`a0` es el byte más significativo; el área es
  `a0`; índice lineal = `a0·128³ + a1·128² + a2·128 + a3`).
- Checksum Roland: `chk = (128 − (suma de a0..a3 + datos) mod 128) mod 128`.
- RQ1: tras `0x11`, 4 bytes de dirección + 4 bytes de longitud (base 128) + checksum.
  El hilo (#20) pide desde `03 00 00 00` longitudes de `00 00 03 00` y el SYSTEM-8
  responde en trozos (12 respuestas; no envía las zonas reservadas).
- Evidencia en el binario del VST (Ghidra): despachador `FUN_18028d6d0` (valida
  `F0 41`, modelo `0x7E`/`0x7F`, device ID; casos `06 01`), parser `FUN_1805e95a0`,
  extracción de dirección `FUN_1805e9340`, byte de modelo `FUN_1805e9460`
  (`ML::CRolandMessage`, `ML::CLongMessage`, `ML::CShortMessage`; cadena
  `broken Roland message.`).

### Codificación de valores (tipos del `Script.xml`)

| Tipo | Bytes en bus | Bits de valor | Codificación |
|---|---|---|---|
| `int1x7` | 1 | 8 (0..127 en bus) | byte 7 bits |
| `int2x7`..`int5x7` | 2..5 | 14..35 | entero big-endian en bytes 7 bits |
| `int2x4` | 2 | 8 | 2 nibbles big-endian: `valor = b0·16 + b1` (cada byte 0..15) |
| `int3x4` | 3 | 12 | 3 nibbles big-endian |
| `int4x4` | 4 | 16 | 4 nibbles big-endian |
| `int5x4`..`int7x4` | 5..7 | 20..28 | N nibbles big-endian |
| `int8x4` | 8 | 32 | 8 nibbles big-endian; valor de 32 bits (float IEEE-754 en los parámetros «H»/continuos, p. ej. `1.0f = 0x3F800000` = `03 0F 08 00 00 00 00 00`; entero en Patch Tempo) |
| `stringNx7` / `stringNx4` | `<size>` | — | texto; `NAME0` = 16 caracteres × 2 bytes (4 nibbles) en `03 00 01 00..1F`; `comment` = 80 bytes en `05 01 10 00..4F` |

- Valores con signo: el rango del `Script.xml` es el valor de bus (0..255, 0..22, …) y
  corresponde a la escala con signo del manual con un desplazamiento (`-128..+127` =
  bus − 128; `-11..+11` = bus − 11; `-3..+3` = bus − 3; `1..24` = bus + 1). **Inferido**
  a partir de rangos y valores por defecto; no verificado con hardware.
- Ejemplo verificado por el hilo: Cutoff 59 = `03 0B` (dos nibbles) en `03 00 00 3A`.
- Los tipos `int8x4` de `Script.xml` ocupan 8 bytes de bus por ranura (paso 8 en la
  dirección); la comunidad los direcciona por el último byte del slot.

## 3. Tablas del modelo `fm` (fuente: `Script.xml` del VST)

Estado: **verificada** = dos fuentes independientes o más: el `Script.xml` del VST2
(v1.3.3) y el del VST3 (v1.4.1) coinciden en dirección, último byte y tipo, y en 84
filas coincide además el Excel comunitario (79 + 5 con nombre distinto) o, en 26 filas
del secuenciador, el inventario; **inferida** = una sola fuente (hojas que solo están en
el `Script.xml` del VST3 v1.4.1: `PATCH2.EXTEND.rating` y `NAME.comment`). Ninguna
dirección está verificada contra hardware ni contra los VST en ejecución (ver §5, §7).

### 3.1 Área `03` — PATCH (edit buffer), `03 00 00 00`..`03 00 04 7F`

| #Inv | Parámetro (Script.xml) | Dirección (base-fin) | Codificación | Rango | Defecto | Estado | Contraste |
|---|---|---|---|---|---|---|---|
| 29 | LFO.LFO WAVE | `03 00 00 00-03 00 00 01` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 2 |
| 35 | LFO.LFO FADE TIME | `03 00 00 02-03 00 00 03` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 3 |
| 31 | LFO.LFO RATE | `03 00 00 04-03 00 00 05` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 84 | verificada (VST2 + VST3 + Excel) | Excel fila 4 |
| 32 | LFO.LFO PITCH DEPTH | `03 00 00 06-03 00 00 07` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 5 |
| 33 | LFO.LFO FILTER DEPTH | `03 00 00 08-03 00 00 09` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 6 |
| 34 | LFO.LFO AMP DEPTH | `03 00 00 0A-03 00 00 0B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 7 |
| 36 | LFO.LFO KEY TRIG | `03 00 00 0C-03 00 00 0D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 8 |
| 1 | OSC1.OSC1 WAVE | `03 00 00 0E-03 00 00 0F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 9 |
| 6 | OSC1.OSC1 COLOR | `03 00 00 10-03 00 00 11` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 10 |
| 7 | OSC1.OSC1 MOD | `03 00 00 12-03 00 00 13` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 11 |
| 3 | OSC1.OSC1 RANGE | `03 00 00 14-03 00 00 15` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..5 | 3 | verificada (VST2 + VST3 + Excel) | Excel fila 12 |
| 8 | OSC1.OSC1 CROSS MOD | `03 00 00 16-03 00 00 17` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 13 |
| 9 | OSC2.OSC2 WAVE | `03 00 00 18-03 00 00 19` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 14 |
| 14 | OSC2.OSC2 COLOR | `03 00 00 1A-03 00 00 1B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 15 |
| 15 | OSC2.OSC2 MOD | `03 00 00 1C-03 00 00 1D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 16 |
| 11 | OSC2.OSC2 RANGE | `03 00 00 1E-03 00 00 1F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..5 | 3 | verificada (VST2 + VST3 + Excel) | Excel fila 17 |
| 13 | OSC2.OSC2 FINE TUNE | `03 00 00 20-03 00 00 21` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 18 |
| 16 | OSC2.OSC2 RING | `03 00 00 22-03 00 00 23` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 19 |
| 17 | OSC2.OSC2 SYNC | `03 00 00 24-03 00 00 25` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 20 |
| 12 | OSC2.OSC2 COARSE TUNE | `03 00 00 26-03 00 00 27` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..22 | 11 | verificada (VST2 + VST3 + Excel) | Excel fila 21 |
| 21 | MIX.MIXER OSC1 | `03 00 00 28-03 00 00 29` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 22 |
| 22 | MIX.MIXER OSC2 | `03 00 00 2A-03 00 00 2B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 23 |
| 23 | MIX.MIXER OSC3 / SUB OSC | `03 00 00 2C-03 00 00 2D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 24 |
| 24 | MIX.MIXER NOISE | `03 00 00 2E-03 00 00 2F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 25 |
| — | MIX.(MIXER SUB OSC TYPE) | `03 00 00 30-03 00 00 31` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..0 | 0 | verificada (VST2 + VST3) |  |
| 25 | MIX.MIXER NOISE TYPE | `03 00 00 32-03 00 00 33` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 1 | verificada (VST2 + VST3 + Excel) | Excel fila 26 |
| 26 | PIT.PITCH ENV | `03 00 00 34-03 00 00 35` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 27 |
| 27 | PIT.PITCH ATTACK | `03 00 00 36-03 00 00 37` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 28 |
| 28 | PIT.PITCH DECAY | `03 00 00 38-03 00 00 39` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 29 |
| 40 | FLT.FILTER CUTOFF | `03 00 00 3A-03 00 00 3B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 255 | verificada (VST2 + VST3 + Excel) | Excel fila 30 |
| — | FLT.(FILTER TYPE) | `03 00 00 3C-03 00 00 3D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..0 | 0 | verificada (VST2 + VST3) |  |
| 41 | FLT.FILTER RESONANCE | `03 00 00 3E-03 00 00 3F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 31 |
| 49 | FLT.FILTER HPF CUTOFF | `03 00 00 40-03 00 00 41` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 32 |
| 42 | FLT.FILTER ENV | `03 00 00 42-03 00 00 43` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 33 |
| 45 | FLT.FILTER ATTACK | `03 00 00 44-03 00 00 45` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 34 |
| 46 | FLT.FILTER DECAY | `03 00 00 46-03 00 00 47` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 35 |
| 47 | FLT.FILTER SUSTAIN | `03 00 00 48-03 00 00 49` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 36 |
| 48 | FLT.FILTER RELEASE | `03 00 00 4A-03 00 00 4B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 37 |
| 43 | FLT.FILTER KEY FOLLOW | `03 00 00 4C-03 00 00 4D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 38 |
| 53 | AMP.AMP ATTACK | `03 00 00 4E-03 00 00 4F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 39 |
| 54 | AMP.AMP DECAY | `03 00 00 50-03 00 00 51` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 40 |
| 55 | AMP.AMP SUSTAIN | `03 00 00 52-03 00 00 53` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 255 | verificada (VST2 + VST3 + Excel) | Excel fila 41 |
| 56 | AMP.AMP RELEASE | `03 00 00 54-03 00 00 55` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 42 |
| 51 | AMP.AMP TONE | `03 00 00 56-03 00 00 57` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 43 |
| 59 | EFX.EFFECT DEPTH | `03 00 00 58-03 00 00 59` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 44 |
| 65 | EFX.REVERB LEVEL | `03 00 00 5A-03 00 00 5B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 45 |
| 62 | EFX.DELAY LEVEL | `03 00 00 5C-03 00 00 5D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 46 |
| 61 | EFX.DELAY TIME | `03 00 00 5E-03 00 00 5F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 47 |
| 93 | CTRL.PORTAMENTO | `03 00 00 60-03 00 00 61` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 48 |
| 92 | CTRL.LEGATO | `03 00 00 62-03 00 00 63` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 49 |
| 91 | CTRL.MONO SW | `03 00 00 64-03 00 00 65` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..2 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 50 |
| 86 | CTRL.BEND RANGE | `03 00 00 66-03 00 00 67` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..23 | 11 | verificada (VST2 + VST3 + Excel) | Excel fila 51 |
| — | CTRL.PORTA TYPE | `03 00 00 68-03 00 00 69` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 0 | verificada (VST2 + VST3) |  |
| 90 | CTRL.TEMPO SYNC | `03 00 00 6A-03 00 00 6B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 52 |
| — | EXTEND.(MOD ID 1) | `03 00 00 6C-03 00 00 6D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | EXTEND.(MOD ID 2) | `03 00 00 6E-03 00 00 6F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | EXTEND.(MOD ID 3) | `03 00 00 70-03 00 00 71` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | EXTEND.(MOD PRM 1) | `03 00 00 72-03 00 00 73` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | EXTEND.(MOD PRM 2) | `03 00 00 74-03 00 00 75` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | EXTEND.(MOD PRM 3) | `03 00 00 76-03 00 00 77` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| 52 | EXTEND.AMP LEVEL | `03 00 00 78-03 00 00 79` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 53 |
| — | EXTEND.PATCH LEVEL SW | `03 00 00 7A-03 00 00 7B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 1 | verificada (VST2 + VST3) |  |
| — | EXTEND.CIRCUIT MOD | `03 00 00 7C-03 00 00 7D` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3 + Excel, nombre distinto) | Excel fila 54 "Jup-8 VCO-1 Bend Sw"; el recurso VST lo llama CIRCUIT MOD |
| — | EXTEND.(OSC2 EXTEND) | `03 00 00 7E-03 00 00 7F` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..1 | 0 | verificada (VST2 + VST3 + Excel, nombre distinto) | Excel fila 55 "Jup-8 VCO-2 Bend Sw"; el recurso VST lo llama (OSC2 EXTEND) |
| 85 | NAME0.name (16 chars) | `03 00 01 00-03 00 01 1F` | texto en bytes × 4 bits | — | ---------------- | verificada (VST2 + VST3 + Excel) | Excel filas 56-71 (últimos bytes 01..1F) |
| — | PAT_NAME1.INPUT JACK USING | `03 00 02 00-03 00 02 07` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..65535 | 0 | verificada (VST2 + VST3) |  |
| 103 | PAT_NAME1.ARP SW | `03 00 02 08-03 00 02 0F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 72 |
| 104 | PAT_NAME1.ARP TYPE | `03 00 02 10-03 00 02 17` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 73 |
| 105 | PAT_NAME1.ARP STEP | `03 00 02 18-03 00 02 1F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 74 |
| — | PAT_NAME1.SCATTER TYPE | `03 00 02 20-03 00 02 27` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..9 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.SCATTER DEPTH | `03 00 02 28-03 00 02 2F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | -5..5 | 0 | verificada (VST2 + VST3) |  |
| 94 | PAT_NAME1.OCTAVE SHIFT | `03 00 02 30-03 00 02 37` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | -3..3 | 0 | verificada (VST2 + VST3 + Excel, nombre distinto) | Excel filas 75-78 "Transpose" sobre los bytes 31/33/35/37 del slot; el recurso VST lo llama OCTAVE SHIFT |
| 106 | PAT_NAME1.KEY HOLD | `03 00 02 38-03 00 02 3F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 79 |
| — | PAT_NAME1.LFO CV IN | `03 00 02 40-03 00 02 47` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.LFO RING IN | `03 00 02 48-03 00 02 4F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.LFO PITCH IN | `03 00 02 50-03 00 02 57` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.LFO FILTER IN | `03 00 02 58-03 00 02 5F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.LFO AMP IN | `03 00 02 60-03 00 02 67` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.OSC1 X-MOD IN | `03 00 02 68-03 00 02 6F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.OSC2 SYNC IN | `03 00 02 70-03 00 02 77` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME1.OSC2 RING IN | `03 00 02 78-03 00 02 7F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| 30 | PAT_NAME3.LFO VARIATION | `03 00 04 00-03 00 04 07` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..8 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 88 |
| 37 | PAT_NAME3.LFO TRIG ENV | `03 00 04 08-03 00 04 0F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..1 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 89 |
| 2 | PAT_NAME3.OSC1 VARIATION | `03 00 04 10-03 00 04 17` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..8 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 90 |
| 4 | PAT_NAME3.OSC1 COARSE TUNE | `03 00 04 18-03 00 04 1F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..22 | 11 | verificada (VST2 + VST3 + Excel) | Excel fila 91 |
| 5 | PAT_NAME3.OSC1 FINE TUNE | `03 00 04 20-03 00 04 27` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 92 |
| 10 | PAT_NAME3.OSC2 VARIATION | `03 00 04 28-03 00 04 2F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..8 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 93 |
| 18 | PAT_NAME3.OSC3 WAVE | `03 00 04 30-03 00 04 37` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..5 | 1 | verificada (VST2 + VST3 + Excel) | Excel fila 94 |
| 19 | PAT_NAME3.OSC3 COLOR | `03 00 04 38-03 00 04 3F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 95 |
| 20 | PAT_NAME3.OSC3 TUNE | `03 00 04 40-03 00 04 47` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 96 |
| 38 | PAT_NAME3.FILTER VARIATION | `03 00 04 48-03 00 04 4F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..8 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 97 |
| 39 | PAT_NAME3.FILTER TYPE | `03 00 04 50-03 00 04 57` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 98 |
| 57 | PAT_NAME3.EFFECT TYPE | `03 00 04 58-03 00 04 5F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 99 |
| 58 | PAT_NAME3.EFFECT TONE | `03 00 04 60-03 00 04 67` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 100 |
| 60 | PAT_NAME3.DELAY TYPE | `03 00 04 68-03 00 04 6F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..5 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 101 |
| 63 | PAT_NAME3.REVERB TYPE | `03 00 04 70-03 00 04 77` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..5 | 4 | verificada (VST2 + VST3 + Excel) | Excel fila 102 |
| 64 | PAT_NAME3.REVERB TIME | `03 00 04 78-03 00 04 7F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 180 | verificada (VST2 + VST3 + Excel) | Excel fila 103 |
| — | PAT_NAME2.OSC3 EXT IN | `03 00 03 00-03 00 03 07` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.P ENV GATE IN | `03 00 03 08-03 00 03 0F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.PITCH ENV IN | `03 00 03 10-03 00 03 17` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.F ENV GATE IN | `03 00 03 18-03 00 03 1F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.FILTER ENV IN | `03 00 03 20-03 00 03 27` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.A ENV GATE IN | `03 00 03 28-03 00 03 2F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.AMP ENV IN | `03 00 03 30-03 00 03 37` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 0 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.LFO CV GAIN | `03 00 03 38-03 00 03 3F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 128 | verificada (VST2 + VST3) |  |
| — | PAT_NAME2.F ENV VARIATION | `03 00 03 40-03 00 03 47` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2 | 1 | verificada (VST2 + VST3 + Excel, nombre distinto) | Excel fila 80 "Jup-8 Env1 Key Follow"; el recurso VST lo llama F ENV VARIATION |
| — | PAT_NAME2.A ENV VARIATION | `03 00 03 48-03 00 03 4F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2 | 1 | verificada (VST2 + VST3 + Excel, nombre distinto) | Excel fila 81 "Jup-8 Env2 Key Follow"; el recurso VST lo llama A ENV VARIATION |
| 88 | PAT_NAME2.CONDITION | `03 00 03 50-03 00 03 57` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 128 | verificada (VST2 + VST3 + Excel) | Excel fila 82 |
| 87 | PAT_NAME2.BEND GAIN | `03 00 03 58-03 00 03 5F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..3 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 83 |
| 99 | PAT_NAME2.BEND SENS PITCH | `03 00 03 60-03 00 03 67` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 255 | verificada (VST2 + VST3 + Excel) | Excel fila 84 |
| 100 | PAT_NAME2.BEND SENS FILTER | `03 00 03 68-03 00 03 6F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 255 | verificada (VST2 + VST3 + Excel) | Excel fila 85 |
| 101 | PAT_NAME2.MOD SENS PITCH | `03 00 03 70-03 00 03 77` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 86 |
| 102 | PAT_NAME2.MOD SENS FILTER | `03 00 03 78-03 00 03 7F` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..255 | 0 | verificada (VST2 + VST3 + Excel) | Excel fila 87 |

Notas §3.1: `(FILTER TYPE)` en `03 00 00 3C` es una ranura antigua con rango 0..0 (el
tipo real está en `FILTER TYPE` de `PAT_NAME3`, `03 00 04 50`); `(MIXER SUB OSC TYPE)`
en `03 00 00 30` también está a rango 0..0; `(MOD ID 1..3)` y `(MOD PRM 1..3)` son la
extensión de modulación; `CIRCUIT MOD` (`03 00 00 7C`) y `(OSC2 EXTEND)` (`03 00 00 7E`)
son los que el Excel llama «Jup-8 VCO-1/VCO-2 Bend Sw»; `OCTAVE SHIFT` (`03 00 02 30`)
es el «Transpose» de las filas 75-78 del Excel (allí desglosado en 4 bytes 31/33/35/37).


### 3.2 Área `05` — PATCH2 (extensión), `05 00 00 00`..`05 02 00 07`

Contiene los parámetros que faltaban en el Excel (sensibilidades de velocidad, Patch
Tempo, Delay/Chorus/Flanger/Reverb de menú, MFX, Chord Memory) más valores de alta
resolución (`… H`, float de 32 bits) y reservas.

| #Inv | Parámetro (Script.xml) | Dirección (base-fin) | Codificación | Rango | Defecto | Estado | Contraste |
|---|---|---|---|---|---|---|---|
| 44 | PAT2_FLT.FILTER VELOCITY SENS | `05 00 50 00-05 00 50 01` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) | Excel fila 114 |
| 50 | PAT2_AMP.AMP VELOCITY SENS | `05 00 60 00-05 00 60 01` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) | Excel fila 115 |
| 89 | PAT2_CTRL.Patch Tempo | `05 01 00 00-05 01 00 07` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2600 | 800 | verificada (VST2 + VST3) | Excel fila 122 |
| 73 | PAT2_DLY.DELAY TAP TIME | `05 01 20 00` | 1 byte, 7 bits | 0..100 | 50 | verificada (VST2 + VST3) | Excel fila 123 |
| 66 | PAT2_DLY.DELAY FEEDBACK | `05 01 20 01-05 01 20 02` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 120 | verificada (VST2 + VST3) | Excel fila 124 |
| 67 | PAT2_DLY.DELAY HIGH CUT | `05 01 20 03` | 1 byte, 7 bits | 0..14 | 7 | verificada (VST2 + VST3) | Excel fila 125 |
| 72 | PAT2_DLY.DELAY DIRECT LEVEL | `05 01 20 04-05 01 20 05` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 255 | verificada (VST2 + VST3) | Excel fila 130 |
| 70 | PAT2_DLY.DELAY LF DAMP | `05 01 20 06-05 01 20 0D` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..81 | 0 | verificada (VST2 + VST3) | Excel fila 128 |
| 71 | PAT2_DLY.DELAY LF DAMP FREQ | `05 01 20 0E-05 01 20 15` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..10 | 0 | verificada (VST2 + VST3) | Excel fila 129 |
| 68 | PAT2_DLY.DELAY HF DAMP | `05 01 20 16-05 01 20 1D` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..81 | 0 | verificada (VST2 + VST3) | Excel fila 126 |
| 69 | PAT2_DLY.DELAY HF DAMP FREQ | `05 01 20 1E-05 01 20 25` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..13 | 13 | verificada (VST2 + VST3) | Excel fila 127 |
| 74 | PAT2_CHO.CHORUS PRE DELAY | `05 01 30 00` | 1 byte, 7 bits | 0..80 | 20 | verificada (VST2 + VST3) | Excel fila 131 |
| 75 | PAT2_CHO.CHORUS LOW CUT | `05 01 30 01` | 1 byte, 7 bits | 0..17 | 2 | verificada (VST2 + VST3) | Excel fila 132 |
| 76 | PAT2_CHO.CHORUS HIGH CUT | `05 01 30 02` | 1 byte, 7 bits | 0..14 | 13 | verificada (VST2 + VST3) | Excel fila 133 |
| — | PAT2_CHO.CHORUS_LFO SOURCE | `05 01 30 03` | 1 byte, 7 bits | 0..1 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_CHO.CHORUS LFO EXT GAIN | `05 01 30 04-05 01 30 05` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 64 | verificada (VST2 + VST3) |  |
| — | PAT2_CHO.CHORUS LFO EXT OFFSET | `05 01 30 06-05 01 30 07` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3) |  |
| 77 | PAT2_FL.FLANGER MANUAL | `05 01 40 00-05 01 40 01` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3) | Excel fila 134 |
| 78 | PAT2_FL.FLANGER RESONANCE | `05 01 40 02-05 01 40 03` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 230 | verificada (VST2 + VST3) | Excel fila 135 |
| — | PAT2_FL.FLANGER SEPARATIOIN | `05 01 40 04-05 01 40 05` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3) |  |
| 79 | PAT2_FL.FLANGER LOW CUT | `05 01 40 06` | 1 byte, 7 bits | 0..17 | 2 | verificada (VST2 + VST3) | Excel fila 136 |
| — | PAT2_FL.FLANGER LFO SOURCE | `05 01 40 07` | 1 byte, 7 bits | 0..1 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_FL.FLANGER LFO EXT GAIN | `05 01 40 08-05 01 40 09` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 64 | verificada (VST2 + VST3) |  |
| — | PAT2_FL.FLANGER LFO EXT OFFSET | `05 01 40 0A-05 01 40 0B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX TYPE | `05 01 50 00-05 01 50 01` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX ASSIGN 1 TARGET | `05 01 50 02` | 1 byte, 7 bits | 0..15 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX ASSIGN 1 RANGE MIN | `05 01 50 03-05 01 50 04` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX ASSIGN 1 RANGE MAX | `05 01 50 05-05 01 50 06` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 255 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX ASSIGN 2 TARGET | `05 01 50 07` | 1 byte, 7 bits | 0..15 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX ASSIGN 2 RANGE MIN | `05 01 50 08-05 01 50 09` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX ASSIGN 2 RANGE MAX | `05 01 50 0A-05 01 50 0B` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 255 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX LFO SOURCE | `05 01 50 0C` | 1 byte, 7 bits | 0..1 | 0 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX LFO EXT GAIN | `05 01 50 0D-05 01 50 0E` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 64 | verificada (VST2 + VST3) |  |
| — | PAT2_MFX.MFX LFO EXT OFFSET | `05 01 50 0F-05 01 50 10` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3) |  |
| 80 | PAT2_REV.REVERB PRE DELAY | `05 01 60 00` | 1 byte, 7 bits | 0..100 | 20 | verificada (VST2 + VST3) | Excel fila 137 |
| 81 | PAT2_REV.REVERB LOW CUT | `05 01 60 01` | 1 byte, 7 bits | 0..17 | 2 | verificada (VST2 + VST3) | Excel fila 138 |
| 82 | PAT2_REV.REVERB HIGH CUT | `05 01 60 02` | 1 byte, 7 bits | 0..14 | 11 | verificada (VST2 + VST3) | Excel fila 139 |
| 83 | PAT2_REV.REVERB DENSITY | `05 01 60 03` | 1 byte, 7 bits | 0..10 | 10 | verificada (VST2 + VST3) | Excel fila 140 |
| 84 | PAT2_REV.REVERB DIRECT LEVEL | `05 01 60 04-05 01 60 05` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 255 | verificada (VST2 + VST3) | Excel fila 141 |
| 97 | PAT2_CHORD.CHORD MEMORY SW | `05 01 70 00` | 1 byte, 7 bits | 0..1 | 0 | verificada (VST2 + VST3) | Excel fila 119 |
| — | PAT2_CHORD.CHORD MEMORY Form | `05 01 70 01` | 1 byte, 7 bits | 0..10 | 10 | verificada (VST2 + VST3) |  |
| — | EXTEND.rating | `05 02 00 00-05 02 00 07` | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..3 | 0 | inferida (solo VST3 v1.4.1) |  |
| — | PAT2_CHORD.CHORD MEMORY Note (voice 1..16) | `05 01 70 02-05 01 70 21` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..128 | 61/68/73/0… | verificada (VST2 + VST3) | — |
| — | PAT2_MFX.MFX PARAMETER 01..16 | `05 01 50 11-05 01 50 30` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 0 | verificada (VST2 + VST3) | — |
| — | NAME.comment (texto, 80 bytes) | `05 01 10 00-05 01 10 4F` | texto en bytes × 4 bits | — | — | inferida (solo VST3 v1.4.1) | — |

Notas §3.2: `LFO RATE H` (`05 00 00 00`) y `FILTER CUTOFF H` (`05 00 50 02`) son floats
de 32 bits (defecto `1065353216` = `1.0f`); `FILTER CUTOFF H` es la versión de alta
resolución de `FILTER CUTOFF` (`03 00 00 3A`). `PAT2_DLY.DELAY TAP TIME` es el «Tap
Time» (solo tipo PAN). Los rangos de `DELAY LF/HF DAMP`, `DENSITY`, `HIGH CUT`, etc.
son índices de tabla del `Script.xml` (las etiquetas de valor están en el manual y en
`TextCodeTable.dat`); no se copian aquí. `CHORD MEMORY Form` = 0..10 (def. 10) en
`05 01 70 01`; `CHORD MEMORY SW` = 0..1 en `05 01 70 00`.


### 3.3 Área `06` — PATCH3 (secuenciador), `06 00 00 00`..`06 08 00 7F`

Común del secuenciador (`06 00 00 00..09`):

| #Inv | Parámetro (Script.xml) | Dirección (base-fin) | Codificación | Rango | Defecto | Estado | Contraste |
|---|---|---|---|---|---|---|---|
| 111 | PAT3_SEQ_COM.STEP SEQ LENGTH | `06 00 00 00` | 1 byte, 7 bits | 0..63 | 15 | verificada (VST2 + VST3 + inventario) | Excel filas 104-113 sin dirección; inventario |
| 112 | PAT3_SEQ_COM.STEP SEQ FIRST STEP | `06 00 00 01` | 1 byte, 7 bits | 0..63 | 0 | verificada (VST2 + VST3 + inventario) | Excel filas 104-113 sin dirección; inventario |
| 113 | PAT3_SEQ_COM.STEP SEQ LAST STEP | `06 00 00 02` | 1 byte, 7 bits | 0..63 | 15 | verificada (VST2 + VST3 + inventario) | Excel filas 104-113 sin dirección; inventario |
| 107 | PAT3_SEQ_COM.STEP SEQ SCALE | `06 00 00 03` | 1 byte, 7 bits | 0..5 | 1 | verificada (VST2 + VST3 + inventario) | Excel filas 104-113 sin dirección; inventario |
| 108 | PAT3_SEQ_COM.STEP SEQ PLAY MODE | `06 00 00 04` | 1 byte, 7 bits | 0..5 | 0 | verificada (VST2 + VST3 + inventario) | Excel filas 104-113 sin dirección; inventario |
| 109 | PAT3_SEQ_COM.STEP SEQ GATE RATIO | `06 00 00 05-06 00 00 06` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + inventario) | Excel filas 104-113 sin dirección; inventario |
| 110 | PAT3_SEQ_COM.STEP SEQ SHUFFLE | `06 00 00 07-06 00 00 08` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3 + inventario) | Excel filas 104-113 sin dirección; inventario |
| — | PAT3_SEQ_COM.STEP SEQ SMOOTH | `06 00 00 09` | 1 byte, 7 bits | 0..2 | 0 | verificada (VST2 + VST3) |  |

Datos por paso: 64 pasos (`SEQ_STEP0`..`SEQ_STEP63`). **Paso n** (n = 0..63): base =
`06 00 10 00` + n × `0x0800` bytes (en base 128: se suma `0x10` al tercer byte; p. ej.
paso 1 = `06 00 20 00`, paso 63 = `06 08 00 00`). Cada paso ocupa 124 bytes usados y el
resto reserva. Plantilla del paso (desplazamiento relativo a la base):

| #Inv | Parámetro (Script.xml) | Desplazamiento | Codificación | Rango | Defecto | Estado | Contraste |
|---|---|---|---|---|---|---|---|
| 115 | STEP SEQ Note (voice 1..8) | +0x00..+0x07 (base+n×0x800) | 1 byte, 7 bits | 0..127 | 36 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Velo (voice 1..8) | +0x08..+0x0F (base+n×0x800) | 1 byte, 7 bits | 0..127 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Gate (voice 1..8) | +0x10..+0x17 (base+n×0x800) | 1 byte, 7 bits | 0..99 | 49 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Note Flag | +0x18..+0x1F (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Slide Flag | +0x20..+0x27 (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Mute Flag | +0x28..+0x2F (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 1 Target | +0x30..+0x37 (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 2 Target | +0x38..+0x3F (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 3 Target | +0x40..+0x47 (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 4 Target | +0x48..+0x4F (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 1 Value | +0x50..+0x57 (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 2 Value | +0x58..+0x5F (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 3 Value | +0x60..+0x67 (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 4 Value | +0x68..+0x6F (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 1 Transient | +0x70 (base+n×0x800) | 1 byte, 7 bits | 0..5 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 2 Transient | +0x71 (base+n×0x800) | 1 byte, 7 bits | 0..5 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 3 Transient | +0x72 (base+n×0x800) | 1 byte, 7 bits | 0..5 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign 4 Transient | +0x73 (base+n×0x800) | 1 byte, 7 bits | 0..5 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |
| 115 | STEP SEQ Assign Flag | +0x74..+0x7B (base+n×0x800) | 8 bytes × 4 bits (32 bits: int o float IEEE-754) | 0..2147483647 | 0 | verificada (VST2 + VST3 + inventario) | inventario #115 (sin dirección en Excel) |

`PATCH3.PAT3_EXTD` existe en el `Script.xml` pero está todo reservado.

### 3.4 Áreas `00` y `02` — SYSTEM / SYNTH (globales)

| #Inv | Parámetro (Script.xml) | Dirección (base-fin) | Codificación | Rango | Defecto | Estado | Contraste |
|---|---|---|---|---|---|---|---|
| 159 | SYS_COM.Local SW | `00 00 00 00` | 1 byte, 7 bits | 0..2 | 1 | verificada (VST2 + VST3) |  |
| — | SYS_COM.Master Tune (SYSTEM-1) | `00 00 00 01` | 1 byte, 7 bits | 0..20 | 10 | verificada (VST2 + VST3) |  |
| 98 | SYS_COM.MASTER TUNE | `00 00 00 02-00 00 00 03` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..200 | 100 | verificada (VST2 + VST3) |  |
| — | SYN_COM.VOLUME | `02 00 00 00-02 00 00 01` | 2 bytes × 4 bits (8 bits, nibble alto→bajo) | 0..255 | 128 | verificada (VST2 + VST3) | Excel fila 116 |
| 95 | SYN_COM.TRANSPOSE | `02 00 00 02` | 1 byte, 7 bits | 0..11 | 0 | verificada (VST2 + VST3) | Excel fila 121 |
| — | SYN_COM.TEMPO | `02 00 00 03-02 00 00 05` | 3 bytes × 4 bits (12 bits) | 0..2600 | 880 | verificada (VST2 + VST3) |  |

`MASTER TUNE` = 0..200 con defecto 100 → 430.0-450.0 Hz (bus − 100, décimas de Hz):
**inferido**. `VOLUME` = volumen general del motor (no es parámetro de patch).
`TEMPO` = 0..2600 (BPM × 10; def. 880 = 88.0).

La tabla del binario VST2 (§11.1) coincide: `00 00 00 00` Local SW, `00 00 00 01`
Master Tune (SYSTEM-1), `00 00 00 02` MASTER TUNE (dirección inicial de sus 2 bytes).
El área `00` no tiene más direcciones en el binario.

### 3.5 Áreas de usuario `20` / `28` / `48` y modelo virtual `7F`

- `fm.usrX` = `20 00 00 00`..`20 00 04 7F`: copia completa de `fm.PATCH` (121 hojas,
  mismas direcciones relativas; p. ej. Cutoff usuario = `20 00 00 3A`).
- `fm.usr2X` = `28 00 00 00`..`28 02 01 6F`: copia de `fm.PATCH2`.
- `fm.usr3X` = `48 00 00 00`..`48 08 11 6F`: copia de `fm.PATCH3` (secuenciador).
- `fm` (`00 00 00 00`) = buffer de edición; `vm` (`7F 7F 00 00`) = modelo virtual de los
  plug-outs; `dm` (`00 00 00 00`) = datos de display/UI. `dm` y `vm.vs.*` no se han
  desarrollado (no son parámetros de sonido del SYSTEM-8).
- `01 20 00 00` (`SETUP.ARP.DUMMY`) y `01 30 00 00` (`SETUP.SCAT.DUMMY`) son reservas.
- El binario VST2 añade `fm.SETUP.COM.*` en `01 50 00 00`..`01 50 02 48` (§3.6).

### 3.6 Área `01` — `SETUP.COM` (solo binario VST2, direcciones inferidas)

Tabla de pares nombre→dirección que construye el DLL VST2 v1.3.3 (`FUN_180092ce0`,
§11.1). No está en el `Script.xml` (ni VST2 ni VST3) ni en el Excel: **inferida** (una
sola fuente, código del VST2 decompilado con Ghidra). No se conocen tipo, tamaño ni
rango; las direcciones son las que usa el plugin. `_reserve_` = entradas vacías del
bloque, con paso de 8 bytes.

| Índice | Nombre (`fm.SETUP.COM.*`) | Dirección | Estado |
|---|---|---|---|
| 189 | MODEL (Read Only) | `01 50 00 00` | inferida (código VST2) |
| 190 | MANUAL FLAG (PATCH) | `01 50 00 01` | inferida (código VST2) |
| 191 | MANUAL FLAG (PERFORM Upper) | `01 50 00 02` | inferida (código VST2) |
| 192 | MANUAL FLAG (PERFORM Lower) | `01 50 00 03` | inferida (código VST2) |
| 193 | EDITED FLAG (PATCH) | `01 50 00 04` | inferida (código VST2) |
| 194 | EDITED FLAG (PERFORM Upper) | `01 50 00 05` | inferida (código VST2) |
| 195 | EDITED FLAG (PERFORM Lower) | `01 50 00 06` | inferida (código VST2) |
| 196 | PATCH or PERFORM | `01 50 00 07` | inferida (código VST2) |
| 197 | Current Memory (PATCH) | `01 50 00 08` | inferida (código VST2) |
| 198 | Current Memory (PERFORM Upper) | `01 50 00 0A` | inferida (código VST2) |
| 199 | Current Memory (PERFORM Lower) | `01 50 00 0C` | inferida (código VST2) |
| 200 | Current Memory (PERFORM) | `01 50 00 0E` | inferida (código VST2) |
| 201 | Current Bank  (PATCH) | `01 50 00 0F` | inferida (código VST2) |
| 202 | Current Bank  (PERFORM Upper) | `01 50 00 10` | inferida (código VST2) |
| 203 | Current Bank  (PERFORM Lower) | `01 50 00 11` | inferida (código VST2) |
| 204 | Current Bank (PERFORM) | `01 50 00 12` | inferida (código VST2) |
| 205 | MODEL (PATCH) | `01 50 00 13` | inferida (código VST2) |
| 206 | MODEL (PERFORM Upper) | `01 50 00 14` | inferida (código VST2) |
| 207 | MODEL (PERFORM Lower) | `01 50 00 15` | inferida (código VST2) |
| 208 | PANEL SELECT | `01 50 00 16` | inferida (código VST2) |
| 209 | SYSTEM MODE | `01 50 00 17` | inferida (código VST2) |
| 210-248 | `_reserve_` (39 entradas) | `01 50 00 18`, `01 50 00 20`, … `01 50 02 48` (paso 8) | inferida (código VST2) |

Las entradas 189-209 son estado de panel/memoria actual del plugin y de las partes de
performance (no parámetros de sonido del inventario).

## 4. Reconciliación con el inventario (189 parámetros)

- Con dirección en este mapa: **114** de 189 (#1-#95, #97-#113, #115 y #159); los 75
  restantes no tienen dirección (§8).
- Filas de las tablas de §3: **251** (114 del inventario + 137 filas de apoyo). De ellas
  **189 verificadas** y **62 inferidas** (60 de `SETUP.COM` + 2 del `Script.xml` VST3):
  - 84 con Excel comunitario: 79 coincidencias de dirección + 5 con nombre distinto;
  - 79 con las dos revisiones del recurso (VST2 + VST3) sin fila con dirección en el Excel;
  - 26 del secuenciador (#115) con el inventario;
  - 2 inferidas, solo en el `Script.xml` del VST3: `PATCH2.EXTEND.rating` y
    `NAME.comment` (en el VST2 son reservas `PAT2_EXTD` / `PAT2_NAME`);
  - 60 inferidas de `fm.SETUP.COM.*` (§3.6), solo en la tabla del binario VST2.
- Todas las direcciones de parámetros del inventario quedan verificadas por VST2 + VST3
  (ninguna de `SETUP.COM` es un parámetro del inventario).
- Detalle de filas del Excel con dirección que **no** coinciden en nombre con el recurso
  VST3 (misma dirección): filas 54, 55, 75-78, 80, 81 (notas en §3.1). Discrepancia de
  rango: `FILTER VARIATION` y `LFO VARIATION` figuran 0..8 en el recurso VST (9 valores)
  y 1..8 / 1..3 en el manual y el Excel; el bus se interpreta 0..7 / 0..2 según el manual.

## 5. Prueba funcional con los VST (Fase B)

`ABDAudioLab_Cli vst3 inspect` sobre `C:\Program Files\Roland\SYSTEM-8\SYSTEM-8.vst3`
(v1.4.1.0, PE32+ x64, UID `7182EAD7BDAD4EDDB0E7515CB609A57F`): `valid=true`, **0
parámetros VST3**. `vst3 audit`: `deterministic=true`, `maxAbsDiff=0.0`. Render base
(48 kHz, nota 60, 2 s, noteOff 1,2 s): RMS −26,92 dBFS, pico −15,28 dBFS, centroide
883,1 Hz, SHA-256 del WAV `0bcc0dcdf5…`.

Mensajes DT1/RQ1 enviados con `--sysex` (checksum correcto; el CLI informa
`sysexEmittedFrames:1, sysexFrameBytes:15, sysexTotalFrames:1`, `valid:true`):

| Variante | Resultado |
|---|---|
| `03 00 00 3A` datos `00 00` / `04 00` / `0F 0F` (Cutoff 0/64/255) | WAV idéntico |
| `03 00 00 3E` datos `07 0F` (Resonance 127) | WAV idéntico |
| `03 00 00 54` datos `00 00` / `0F 0F` (Amp Release) | WAV idéntico |
| `03 00 00 04` datos `0F 0F` (LFO Rate 255) | WAV idéntico |
| device ID `00,01,06,0F,10,11,1F,7F`; modelo `7F`; dirección `3B`; 4 bytes de datos | WAV idéntico |
| handshake `F0 41 10 00 00 7E 12 70 00 02 00 00 00 0E F7` solo o + DT1 | WAV idéntico |
| RQ1 (`cmd 0x11`) sobre Cutoff | WAV idéntico |

Conclusión: el VST3 no aplica los mensajes SysEx entrantes que envía el host (al menos
por el camino MIDI de eventos VST3). **No se ha podido verificar ninguna dirección
contra el VST**; las pruebas del hilo (#7, #20) son contra hardware.

### 5.1 VST2 (v1.3.3, 20-ene-2020)

- Instalación: `C:\Program Files\Roland VS\SYSTEM-8\SYSTEM-8(VST2 64bit).dll` (14,7 MB),
  con su propio `SYSTEM-8(VST3 64bit).vst3` y `Script\Script.xml`; el archivo
  `C:\Program Files\Steinberg\VSTPlugins\Roland VS\SYSTEM-8.dll` es un stub de 3 KB;
  los bancos están en `C:\ProgramData\Roland Cloud\SYSTEM-8\*.bin` (`KoaBankFile`).
- Carga en un host VST2 propio (Python/ctypes, `VSTPluginMain` → `AEffect`): vendor
  "Roland Cloud", producto "SYSTEM-8", versión 1330, **numPrograms = 1, numParams = 0**,
  0 entradas / 2 salidas, flags `0x130`; `processReplacing` (offset 120) y
  `effProcessEvents` (opcode 25) responden. Render determinista (48 kHz, nota 60,
  140 bloques × 512, noteOff a 1,2 s): RMS −24,83 dBFS, pico 0,17225, centroide
  903,85 Hz, igual en todas las pasadas.
- DT1 Cutoff `03 00 00 3A` (`00 00` y `0F 0F`, valores 0 y 255) y Resonance
  `03 00 00 3E` (`07 0F`), enviados como `VstMidiSysexEvent` (type 6, 48 bytes en x64)
  en el bloque 5: **audio idéntico**; 0 eventos SysEx de salida (ni respuesta a RQ1 ni
  al handshake `F0 41 10 00 00 7E 12 70 00 02 00 00 00 0E F7`).
- El DLL importa `winmm` (`midiInOpen`, `midiInStart`, `midiInGetNumDevs`,
  `midiOutOpen`) y contiene `There is no MIDI input.`, `InRolandMessageDeviceId`,
  `OutRolandMessageDeviceId`, `broken Roland message`: la vía SysEx del VST2 es un
  puerto MIDI de Windows seleccionado en el plugin, no los eventos del host. Esta
  máquina no tiene puertos MIDI de entrada (`devices list`: solo Microsoft GS
  Wavetable Synth como salida), así que esa vía no se ha probado.

Conclusión VST2: igual que el VST3, no se ha podido verificar ninguna dirección por
eventos del host.

## 6. Fuentes y evidencia Ghidra (Fase B)

- `Script.xml` del VST: cargado por el binario (`Script.xml` en `0x180bbcdf0`, ref. en
  `FUN_1805af970`; `Script/InitialFileName` en `0x180b27f18` y `Koa Script` en
  `0x180b27f40`, usados por `FUN_180283f30`; cadena `Unable to read script.` en
  `0x180b49fe8`).
- Tabla de tipos de valor: `0x180b29e98` (`int1x7`…`int8x4`, `stringNx7`, `stringNx4`);
  referenciada por `FUN_1802b4d80` y `FUN_1802b4a10`.
- Nombres `fm.*`/`vm.*` (1.435 punteros, `0x180dcabe0`…), p. ej.
  `fm.PATCH.FLT.FILTER CUTOFF`, `fm.PATCH2.PAT2_DLY.DELAY FEEDBACK`.
- Parser/despachador SysEx: `FUN_18028d6d0`, `FUN_1805e95a0`, `FUN_1805e9340`,
  `FUN_1805e9460`; `ML::CRolandMessage::vftable` en `0x180bbe800`; cadenas
  `InRolandMessageDeviceId` / `OutRolandMessageDeviceId` en `0x180b28bc8` / `0x180b28bf8`.
- Enumeración del árbol `fm` (script `parse_scriptxml.py`, fuera del repo): 8.360 hojas;
  0 solapes en las hojas no reservadas tras aplicar los tamaños reales de tipo
  (`intNx4` = N bytes, `intNx7` = N bytes).
- VST2 (`SYSTEM-8(VST2 64bit).dll`), inspección estática sin Ghidra: mismas cadenas y
  tablas de nombres que el VST3; ambos binarios contienen los nombres `fm.SYSTEM.COM.*`,
  `fm.SETUP.*`, `fm.PERFORM.*`, `fm.SYNTH.MIDI/NOTE/GRF` que no están en los `Script.xml`
  (cadenas en `.rdata`, p. ej. `fm.SYSTEM.COM.MIDI Device ID` en VA `0x180ac1dc0` del
  VST2; tabla de punteros a nombres en `.data` `0x180d027b0…`, sin dirección ni tamaño
  emparejados). Búsqueda de otro script en disco (`Applications.xml`, `FldData.xml`,
  `*.xml` en el DLL): solo hay `Script.xml`; los nombres son internos del binario.

## 7. Fase C — Firmware v1.32

Tar `SYSTEM8_UP.BIN` extraído en copia temporal (original intacto). Contenido:

| Binario | Tamaño | Cabecera | Entropía | Resultado |
|---|---|---|---|---|
| `p1y01_m0c0a_up.bin` | 2.939.664 | `App1_Main`, 2022/04/28 09:41, `0.010001` | 7,70 (bloques 7,97-7,98) | sin mapa legible |
| `p1y01_p0m.bin` | 149.966 | `SYSTEM-8:Plugout22-0331_13:04:49`, `0.01136E`, 64 B de cabecera | 6,97 | sin mapa legible |
| `p1y01_p0s.bin` | 314.800 | igual cabecera | 7,66 | sin mapa legible |
| `p1y01_pl1m.bin` | 740.646 | `PRELOAD_PLUGOUT` | 4,59 (JUPITER-8 en el flujo) | no analizado |
| `p1y01_pl1s.bin` | 700.695 | `PRELOAD_PLUGOUT` | 4,36 (JUNO-106) | no analizado |
| `p1y01_pl2m.bin` | 706.735 | `PRELOAD_PLUGOUT` | 4,37 | no analizado |

Búsquedas realizadas sobre `p0m`, `p0s` y `m0c0a_up`: patrón `03 00 00 3A` (no
encontrado), `7E 12` (solo coincidencias sueltas, no en cabecera de trama), cadenas
`SYNINFO`/`SYSTEM8_` presentes como tokens con prefijos `0x7F`/`0xFF` (flujo
empaquetado), intentos de descompresión estándar en varios offsets (`zlib`, `deflate`
crudo, `lzma`, `bz2`): 0 aciertos, barrido XOR de 1 byte buscando texto: 0 aciertos.

**Conclusión**: los binarios del firmware están empaquetados/codificados con un formato
propietario no identificado; no se ha podido extraer de ellos el mapa SysEx ni
funciones de parseo. La Fase C queda **pendiente** (haría falta localizar el
desempaquetador en `m0c0a_up` o capturar el firmware en ejecución). Los plug-outs
(`pl1*`, `pl2*`) no se analizaron.

## 8. Parámetros sin dirección (de los 189 del inventario)

Lista completa (75). Ninguno tiene dirección en el binario VST2: la tabla nombre→dirección
que construye el plugin (§11.1) no incluye `fm.PERFORM.*` ni los demás
`fm.SYSTEM.COM.*` (solo Local SW y los dos Master Tune, ya en §3.4).


| # | Parámetro | Motivo |
|---|---|---|
| 96 | Velocity Off | No hay hoja equivalente en el modelo `fm` (candidato no encontrado) |
| 114 | Seq Default Gate | No se guarda en el patch (manual); no aplica SysEx |
| 116 | Seq Transpose (playback) | Solo teclado (transposición en directo); sin hoja en el modelo |
| 117 | Seq Part Mute | Solo performance; sin hoja en el modelo |
| 118 | Perf Name | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 119 | Perf Mode | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 120 | Perf Level | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 121 | Part Balance | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 122 | Tempo Src | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 123 | Perf Tempo | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 124 | Arp Src | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 125 | Arp Dst | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 126 | Prm Src (INPUT) | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 127 | Ref Note | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 128 | CV/GATE Out Src | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 129 | Bend Range (perf) | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 130 | Portamento (perf) | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 131 | PortTime (perf) | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 132 | INPUT (Voc) Carrier | Performance: sin dirección (el binario nombra `fm.PERFORM.COM.*`, ver §11) |
| 133 | Part Patch | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 134 | Part Level | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 135 | Part Pan | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 136 | Part Range Lower | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 137 | Part Range Upper | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 138 | Part Octave | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 139 | Part Transpose | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 140 | Part Fine Tune | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 141 | Part Rx Bend | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 142 | Part Rx Mod | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 143 | Part Rx Hold | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 144 | Part Rx Express | Performance / Part Edit: no está en el modelo `fm` del VST (no hay `Script.xml` de performance en la instalación) |
| 145 | LCD Contrast | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 146 | Knob LED | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 147 | LED Bright | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 148 | Auto Off | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 149 | Startup | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 150 | StartupPAT | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 151 | StartupPRF | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 152 | Knob Mode | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 153 | LED Demo | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 154 | Fixed Velo | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 155 | Velo Crv | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 156 | Velo Offset | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 157 | Hold Polarity | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 158 | Exp Polarity | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 160 | Boost Mode | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 161 | Output Gain | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 162 | Patch Tempo (system) | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 163 | TempoSync | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 164 | Rx StartStop | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 165 | Sync Output | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 166 | Device ID | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 167 | Remote Kbd | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 168 | Omni Mode | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 169 | Patch Ch | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 170 | Perf Ch | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 171 | Upper Ch | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 172 | Lower Ch | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 173 | USBMIDI Thru | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 174 | Soft Thru | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 175 | Tx/Rx Prog Chg | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 176 | Tx/Rx Bank Sel | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 177 | Tx/Rx Edit Data | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 178 | CV/GATE Scale | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 179 | CV/GATE Fine Tune | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 180 | CV/GATE Ref Note | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 181 | CV/GATE Src | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 182 | CV/GATE Bend Range | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 183 | CV/GATE Portamento | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 184 | CV/GATE PortTime | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 185 | Input Gain | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 186 | Input Tempo Sync | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 187 | Input (Voc) Formant | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 188 | Input (Voc) Consonant | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |
| 189 | Input (Voc) Balance | Ajuste de sistema: sin dirección en `Script.xml` (el binario lo nombra `fm.SYSTEM.COM.*`, ver §11) |

## 9. Direcciones sin parámetro del inventario

- **Reservas y compatibilidad**: todas las hojas `_reserve_` (2.802 hojas) y los bloques
  `01` (`SETUP.*.DUMMY`), `PATCH2`/`PATCH3` reservados, `PATCH3.PAT3_EXTD` completo.
- **Solo en el `Script.xml` del VST3 (v1.4.1)**: `NAME.comment`, `EXTEND.rating`
  (reservados en el VST2).
- **Solo recurso VST (ambas revisiones) / plug-outs**: `PATCH.EXTEND (MOD ID 1..3)`, `(MOD PRM 1..3)`,
  `PATCH LEVEL SW`, `CIRCUIT MOD`, `(OSC2 EXTEND)`; `PATCH.MIX (MIXER SUB OSC TYPE)`;
  `PATCH.FLT (FILTER TYPE)` (rango 0..0).
- **Entradas CV/CC y scattering**: `PAT_NAME1`: `INPUT JACK USING`, `SCATTER TYPE`,
  `SCATTER DEPTH`, `LFO CV/RING/PITCH/FILTER/AMP IN`, `OSC1 X-MOD IN`, `OSC2 SYNC IN`,
  `OSC2 RING IN`; `PAT_NAME2`: `OSC3 EXT IN`, `P ENV GATE IN`, `PITCH ENV IN`,
  `F ENV GATE IN`, `FILTER ENV IN`, `A ENV GATE IN`, `AMP ENV IN`, `LFO CV GAIN`,
  `F ENV VARIATION`, `A ENV VARIATION` (las dos últimas, las llama «Jup-8 Env Key
  Follow» el Excel).
- **Alta resolución**: `PATCH2.PAT2_LFO.LFO RATE H`, `PATCH2.PAT2_FLT.FILTER CUTOFF H`.
- **PATCH2**: `NAME.comment`, `PAT2_CHO.CHORUS_LFO SOURCE`, `CHORUS/FLANGER/MFX LFO EXT
  GAIN` y `OFFSET`, `FLANGER SEPARATIOIN`, `PAT2_MFX.*` (tipo, 2 assign con target/min/max,
  LFO source/gain/offset, 16 parámetros), `PAT2_CHORD.Form` y notas 1-16,
  `EXTEND.rating`.
- **PATCH3**: `STEP SEQ SMOOTH`; datos por paso (notas, velocity, gate por voz, flags,
  assigns) salvo su encuadre en el inventario #115.
- **SYNTH**: `VOLUME`, `TEMPO` (globales).
- **Memoria**: `usrX` (`20…`), `usr2X` (`28…`), `usr3X` (`48…`) = copias de patch.

## 10. Método, limitaciones y estado

- El árbol `fm` se resolvió con un script propio sobre el `Script.xml` del VST3
  (estructuras, `address`, `size`, tipos y valores por defecto) y se comparó hoja a hoja
  con el `Script.xml` del VST2 (§11); se comprobaron solapes y se contrastó dirección a
  dirección con el Excel comunitario (102 filas con dirección → 79 coincidencias
  directas, incluido Name, + 5 con nombre distinto) y con el inventario para el
  secuenciador.
- **Verificado** = dos fuentes independientes: las dos revisiones del recurso de Roland
  (VST2 v1.3.3 + VST3 v1.4.1) para todas las direcciones de §3 (salvo §3.6), y además el
  Excel o el inventario en 110 filas. **Inferido** = una sola fuente: las 60 direcciones
  de `fm.SETUP.COM.*` (§3.6, solo tabla del binario VST2 v1.3.3) y `NAME.comment` /
  `EXTEND.rating` (solo VST3 v1.4.1). Nada está verificado con hardware ni con captura
  propia; ninguno de los dos VST aplica SysEx entrante por eventos del host (§5).
- Temporales usados (`%TEMP%\s8_encargo`, `%TEMP%\s8_ghidra`, `%TEMP%\s8b`,
  `%TEMP%\s8_vst2`) eliminados al cerrar.
- No se ha tocado `ABDShared\Contracts\`; sin commit.

## 11. Revisión VST2 (v1.3.3, 20-ene-2020): confirmación del mapa

`C:\Program Files\Roland VS\SYSTEM-8\Script\Script.xml` (227.741 B, 8.436 hojas, ene-2020)
es una revisión anterior del `Script.xml` del VST3 (181 KB, 8.360 hojas, v1.4.1).
Comparación hoja a hoja con el mismo parser (5.719 rutas comunes):

- **Direcciones y tipos idénticos** en todas las hojas comunes no reservadas, salvo:
  - `03 00 00 68` (`int2x4`): VST2 `PATCH.CTRL.(MOD ASIGN)` rango 0..127; VST3
    `PATCH.CTRL.PORTA TYPE` rango 0..1. Misma dirección, distinto nombre y rango.
  - `03 00 00 7C` (`int2x4`): VST2 `PATCH.EXTEND.(OSC1 EXTEND)` rango 0..1; VST3
    `PATCH.EXTEND.CIRCUIT MOD` rango 0..255.
  - `05 00 00 00-05 00 00 07` (`PAT2_LFO.LFO RATE H`): solo cambia el defecto (0 en
    VST2; 1056997505 en VST3 ≈ float 0.913).
  - `vm.vs.*` (editor): se desplazan `7F 7F 00 16..24` (VST2) → `1A..26` (VST3); el
    VST3 añade `patchZoom`, `bankTsv`, `showAddedParam`, y `zoom` (50..100) pasa a
    `ZOOM` (25..200). No son parámetros del modelo `fm`.
- **Solo en VST2**: los dos nombres alternativos de `03 00 00 68` / `03 00 00 7C`.
- **Solo en VST3**: `PATCH2.NAME.comment` (80 bytes, `05 01 10 00-4F`) y
  `PATCH2.EXTEND.rating` (`05 02 00 00-07`); en el VST2 son reservas (`PAT2_NAME`,
  `PAT2_EXTD`).
- Consecuencia: el mapa de §3 queda confirmado por **dos revisiones independientes del
  recurso de Roland** (VST2 2020 + VST3 v1.4.1); 189 filas verificadas y solo
  `NAME.comment` / `EXTEND.rating` dependen de una única fuente (VST3 v1.4.1).
  Las 60 direcciones de `fm.SETUP.COM.*` (§3.6) son aparte: dependen de una única fuente
  (código del VST2, §11.1).

### 11.1 Tabla nombre→dirección del VST2 (Ghidra 12.1.4)

**Lista de nombres.** El DLL VST2 contiene en `.data` `0x180d043b0` un vector de 1.491
punteros `char*` (0x180d043b0..0x180d07220): 1.428 rutas `fm.*` (índice 0..1427, el
mismo listado de hojas que usa el VST3: `fm.SYSTEM.COM.*` 0-59,
`fm.SYSTEM.PLUGOUT.*` 60-119, `fm.SYSTEM.CAL/CVGATE/INPUT/IN_*` 120-127,
`fm.SYSTEM.SCALE.*` 128-187, `fm.EXTEND` 188, `fm.SETUP.COM.*` 189-248,
`fm.SETUP.CTRL.*` 249-308, `fm.SETUP.ARP` 309, `fm.SETUP.SCAT.*` 310-369,
`fm.SETUP.SEQ/LED/EXTEND` 370-372, `fm.SYNTH.COM.*` 373-432, `fm.SYNTH.NOTE.*`
433-492, `fm.SYNTH.MIDI.*` 493-552, `fm.SYNTH.GRF.*` 553-612, `fm.SYNTH.EXTEND` 613,
`fm.PERFORM.COM.*` 614-656, `fm.PERFORM.UPPER.*` 657-698, `fm.PERFORM.LOWER.*` 699-740,
`fm.PERFORM.IN_*/NAME/EXTEND` 741-749, `fm.PATCH.*` 750-869, `fm.PATCH2.*` 870-1427) y
63 rutas no-`fm` (`dm.*`, `vm.*`, `ms.*`) en 1428..1490.

**Tabla de pares.** La función `FUN_180092ce0` (`0x180092ce0`..`0x18009a089`, ~30 KB de
código) construye dos arrays con 744 pares (índice de nombre, dirección SysEx
empaquetada en 32 bits = `(a0<<21)|(a1<<14)|(a2<<7)|a3`) y los registra con
`FUN_1804e1b00(&DAT_180d695d8, …)`. Reparto exacto de los 744 pares:

| Grupo | Pares | Direcciones |
|---|---|---|
| `fm.SYSTEM.COM.*` | 3 | Local SW `00 00 00 00` (idx 18), Master Tune (SYSTEM-1) `00 00 00 01` (19), MASTER TUNE `00 00 00 02` (20) |
| `fm.SETUP.COM.*` | 60 | `01 50 00 00`..`01 50 02 48` (§3.6) |
| `fm.SYNTH.COM.*` | 3 | VOLUME `02 00 00 00`, TRANSPOSE `02 00 00 02`, TEMPO `02 00 00 03` |
| `fm.PATCH.*` | 128 | `03 00 00 00`.. (mismas direcciones que el `Script.xml`) |
| `fm.PATCH2.*` | 550 | `05 00 00 00`..`05 02 01 68` (mismas direcciones que el `Script.xml`) |

El reparto coincide con las hojas del `Script.xml` del VST2 (SYS_COM 3, SYN_COM 3,
patch 128, patch2 550) más los 60 campos de `SETUP.COM`, que ese `Script.xml` no define.

**Sin dirección (resultado negativo).** El resto de nombres `fm.*` no tiene entrada en
la tabla:

- `fm.SYSTEM.COM.*`: 57 de 60 (índices 0-17 y 21-59; el grupo tiene 50 con nombre y 10
  `_reserve_`): LCD Contrast, LED Brightness, KNOB INDICATOR, Auto Power Off, Startup,
  Startup PATCH Model, Startup PATCH Memory, Startup PERFORM, Knob Mode, LED Demo, Shop
  Mode, USB Driver, Keyboard Velocity SW, Keyboard Fixed Velocity, Keyboard Velocity
  Curve, Keyboard Velocity Offset, HOLD PEDAL Polarity, EXPRESSION PEDAL Polarity, Boost
  Mode, Output Gain, Tempo Sync, Start / Stop, Sync Output, Click (Metoronome) Mode /
  Level / Type, MIDI Device ID, Remote Keyboard, MIDI Omni Mode, MIDI Channel (PATCH /
  PERFORM / Upper / Lower), MIDI Tx Program Change, MIDI Tx Bank Select, MIDI Tx Edit
  Data, MIDI Rx Program Change, MIDI Rx Bank Select, MIDI Rx Edit Data, USB-MIDI Thru,
  MIDI Thru, CLOCK (CV) IN Fine Tune / Key Follow / Assign, Realtime Rec Mode, Input
  Gain, Patch Tempo Switch.
- `fm.SYSTEM.SCALE.*` (60: Scale Select, Scale Root, User Scale for C..B y reservas);
  `fm.SYSTEM.PLUGOUT.*` (60: PLUG-OUT Model 0..3 y reservas);
  `fm.SYSTEM.CAL/CVGATE/INPUT/IN_*/EXTEND` y `fm.EXTEND` (solo `_NULL_`).
- `fm.PERFORM.COM.*` (43: 17 con nombre), `fm.PERFORM.UPPER.*` (42: 16 con nombre),
  `fm.PERFORM.LOWER.*` (42: 16 con nombre), `fm.PERFORM.CVGATE/INPUT/IN_*/NAME/EXTEND`
  con `_NULL_`.
- `fm.SETUP.CTRL.*` (60: OCTAVE, KEY HOLD, HOLD TYPE, TEMPO, INPUT, INPUT JACK USING
  (SYSTEM1m)); `fm.SETUP.SCAT.*` (60: SCATTER TYPE/DEPTH/CONTROL 1-7/HOLD);
  `fm.SETUP.ARP/SEQ/LED/EXTEND` con `_NULL_`.
- `fm.SYNTH.MIDI.*` (60: Pitch Bend, Pitch Bend (CV/GATE), Modulation (CC#1), Volume
  (CC#7), Pan (CC#10), Expression (CC#11), Hold Pedal (CC#64), Sustenuto Pedal (CC#66),
  Soft Pedal (CC#67)…); `fm.SYNTH.NOTE.*` (60: 52 con nombre); `fm.SYNTH.GRF.*` (60: 3
  con nombre).

Comprobación: las referencias de código a la lista de nombres solo alcanzan 165
posiciones: 129 rutas `fm.*` (índice 20 `MASTER TUNE`, 495-501 `SYNTH.MIDI` CC y 121 de
`PATCH`/`PATCH2` entre 750 y 1327) y 36 rutas `dm.*`/`vm.*`/`ms.*` (1428-1490); ninguna
a los índices de `PERFORM` (614-740) ni a los de `SYSTEM.COM` 0-17/21-59. En los ficheros
de datos no hay ningún puntero a la lista. `FUN_180092ce0` es la única función que
escribe en el mapa `0x180d695d8` (un solo llamador de `FUN_1804e1b00`), así que el VST2
no guarda direcciones SysEx para esos ajustes: los nombres de sistema/performance son
solo etiquetas internas de UI.

Correspondencia probable (inferida solo por nombre, sin dirección) con los ajustes del
inventario sin dirección: #145 LCD Contrast, #147 LED Brightness, #146 KNOB INDICATOR,
#148 Auto Power Off, #149-#153 Startup / Knob Mode / LED Demo, #154-#156 Keyboard
Velocity SW/Fixed Velocity/Curve/Offset, #157-#158 HOLD/EXPRESSION PEDAL Polarity,
#160 Boost Mode, #161 Output Gain, #162 Patch Tempo Switch, #163 Tempo Sync, #164
Start / Stop, #165 Sync Output, #166 MIDI Device ID, #167 Remote Keyboard, #168 MIDI
Omni Mode, #169-#172 MIDI Channel (PATCH/PERFORM/Upper/Lower), #173-#174 USB-MIDI Thru /
MIDI Thru, #175-#177 MIDI Tx/Rx Program Change / Bank Select / Edit Data, #185 Input
Gain.
