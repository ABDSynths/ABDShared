# Fuentes del Roland System-8 — SOURCES.md

> **Tipo:** Índice de fuentes · **Alcance:** Roland SYSTEM-8 (contrato ABDRSYS8) · **Estado:** Borrador (2026-12-28)

Recopilación para el contrato ABDRSYS8 (`Contracts/roland_system8_parameter_spec.json` +
`Contracts/roland_system8.json`). Estado: **recopilación de fuentes, no contrato**.
Regla aplicada (protocolo 13): todo lo que venga solo de ingeniería inversa comunitaria o de
la spec pública va como **SIN VERIFICAR** hasta contrastarlo con el VST (`vst3 inspect`) o
con hardware.

Fecha de recopilación: 2026-12-28. Documentos de trabajo de referencia:
`~/workspace/docs-drafts/projects/ABDRSYS8/RESEARCH_BRIEF.md` y
`~/workspace/docs-drafts/factory/13_NEW_MODEL_RESEARCH_PROTOCOL.md`.

## F1. Owner's Manual del SYSTEM-8 (hardware) — OFICIAL

- **URL:** https://static.roland.com/assets/media/pdf/SYSTEM-8_eng02_W.pdf
- **Fecha/versión:** 2016, 47 páginas (edición `eng02`).
- **Origen:** roland.com/manuals, producto SYSTEM-8.
- **Copia local:** `manuals/SYSTEM-8_Owners_Manual_eng02.pdf` (3,6 MB) y
  `manuals/SYSTEM-8_Owners_Manual_eng02.txt` (texto extraído con pdftotext).
- **Qué aporta:** funcionamiento básico, panel, selección de patch/performance, arpegio,
  chord memory, secuenciador por pasos (uso), vocoder (uso), backup/export por SD
  (`.s8p` patches, `.s8f` performances, `.bin` backup), especificaciones (p. 22 del PDF
  original: 64 patches por modelo + 64 performances, 8 voces, 3 OSC por voz, teclado
  49 teclas, salidas OUTPUT L/MONO+R, PHONES, CV/GATE OUT, USB audio/MIDI, MIDI IN/OUT).
- **Verificación:** manual oficial Roland. Existencia y rangos de parámetros = verificados.

## F2. Reference Manual del SYSTEM-8 v1.30 (hardware) — OFICIAL

- **URL:** https://static.roland.com/assets/media/pdf/SYSTEM-8_reference_eng04_W.pdf
- **Fecha/versión:** v1.30, edición `eng04` (todas las funciones).
- **Origen:** roland.com/manuals, producto SYSTEM-8.
- **Copia local:** `manuals/SYSTEM-8_Reference_Manual_v130_eng04.pdf` (2,1 MB) y
  `manuals/SYSTEM-8_Reference_Manual_v130_eng04.txt` (texto extraído con pdftotext).
- **Qué aporta (secciones leídas íntegras):**
  - Panel Descriptions: Common, LFO, OSC 1/2, OSC 3, MIXER, PITCH, FILTER, AMP,
    EFFECTS, PITCH BEND/MODULATION, Step sequencer.
  - Tablas de variaciones: OSC 1/2 (var. 1-4, incl. FM 2 y 5 operadores), LFO
    (var. 1-3), filtro (var. 1-8: LPF/HPF, SBF, SYSTEM-1, JUPITER-8, JUNO-106,
    FORMANT 2/3, HARMONICS).
  - Editing a Patch (PATCH EDIT: Bend Range 1-24, Bend Gain x1-x4, NAME; CONDITION
    -128..+127; Patch Tempo 40.0-300.0 BPM; Patch Init; WRITE).
  - Patch Effects (pp. 15-16): parámetros de menú de EFFECT / DELAY-CHORUS / REVERB
    (DlyFeedback, DlyHiCut, DlyHDmp, DlyLDmp, ChPreDly, FlManual, FlReso, Rev Pre Delay,
    Density, Direct Level, etc.).
  - Editing a Performance: PERFORM EDIT (Perf Mode DUAL/SINGLE, Perf Lev, PartBalance,
    Tempo Src, Perf Tempo, Arp Src/Dst, Prm Src, Ref Note, CV/GATE OUT Src, Bend Range,
    Portamento, PortTime) y PART EDIT (Level, Pan, Range Lower/Upper, Octave, Transpose,
    Fine Tune, Rx Bend/Mod/Hold/Express).
  - MENU: MASTER TUNE 430.0-450.0 Hz, CONDITION.
  - System parameter list (pp. 25-28): GENERAL, PEDAL, SOUND, SYNC, MIDI, CV/GATE OUT,
    INPUT (Gain, Tempo Sync, Dly, Rev, Vocoder: Formant/Consonant/Balance).
  - UTILITY (pp. 31-37): BACKUP/RESTORE, EXPORT/IMPORT, EXCHANGE, FACTORY RESET,
    PLUG-OUT REMOVE, SD CARD FORMAT, estructura de carpetas SD (`ROLAND/SYSTEM-8/
    BACKUP/*.bin`, `EXPORT/PATCH/*.s8p`, `EXPORT/PERFROM/*.s8f`).
  - Vocoder (pp. 38-40): uso en Patch y Performance, carrier por performance
    (PERFORM EDIT: INPUT (Voc): Carrier), botón VOCODER no guardado en patch.
  - Step Sequencer (pp. 41-47): 1 pista por patch (2 en performance), 1-64 pasos,
    SCALE, PLAY MODE, GATE, SHUFFLE, FIRST/LAST STEP, STEP SEQ MENU (PTN COPY,
    SETTING: Default Gate 1-100, no guardado, defecto 50), grabación por pasos
    (punch-in/overdub), tiempo real, hasta 8 notas y 4 operaciones de knob por paso.
- **Verificación:** manual oficial Roland. Existencia y rangos de parámetros = verificados.

## F3. MIDI Implementation Chart 1.02 — OFICIAL (sin direcciones SysEx)

- **URL:** https://static.roland.com/assets/media/pdf/SYSTEM-8_MIDI_Imple_Chart_e01_W.pdf
- **Fecha/versión:** 1.02, 9 sep 2016, 1 página.
- **Origen:** roland.com/manuals, producto SYSTEM-8.
- **Copia local:** `manuals/SYSTEM-8_MIDI_Implementation_Chart_1.02.pdf` y
  `manuals/SYSTEM-8_MIDI_Implementation_Chart_1.02.txt`.
- **Qué aporta:** lista de CC (75 asignaciones, ver `PARAMETER_INVENTORY.md`), program
  change 0-63, bank select CC 0/32 (MSB 85: SYSTEM-8=00, PLUGOUT1=01, PLUGOUT2=02,
  PLUGOUT3=03), confirmación de SysEx transmitido y reconocido (sin direcciones ni
  formato). Device ID 17-32.
- **Verificación:** chart oficial Roland. Los CC = verificados. **No contiene ninguna
  dirección SysEx.**

## F4. Owner's Manual del SYSTEM-8 Software Synthesizer (VST) — OFICIAL, DISTINTO del hardware

- **URL (espejo leído):** https://manualmachine.com/roland/system8/26565979-owners-manual/
- **Origen:** roland.com/manuals, producto SYSTEM-8 (el manual del plugin; no confundir
  con F1/F2, que son del hardware).
- **Fecha/versión:** 2017 (manual del VST).
- **Copia local:** sin PDF descargado (página web leída, 1064 líneas de texto extraído).
- **Qué aporta:** pantalla principal del plugin, SEND/GET de patches hacia/desde el
  hardware, CONDITION, OPTION/SETTING, tablas de variaciones de OSC y filtro (pp. 5-6,
  coinciden con el Reference Manual del hardware). Confirma que el VST y el hardware
  comparten el modelo de parámetros.
- **Verificación:** manual oficial Roland (del plugin). Útil como contraste del VST
  instalado por el usuario.

## F5. Resumen en sysexdb — SECUNDARIO

- **URL:** https://www.sysexdb.com/roland/system-8
- **Copia local:** `sysexdb-system-8.html`.
- **Qué aporta:** resumen: Roland no publica formato SysEx; patches por tarjeta SD;
  Device ID 17-32; 64 patches A1-H8 por modelo + 64 performances; 8 voces; 3 OSC por
  voz; slots PLUG-OUT JUPITER-8 / JUNO-106 / JX-3P incluidos.
- **Verificación:** fuente secundaria (resumen de terceros). Los datos que cita coinciden
  con F1/F2/F3; nada nuevo con valor de contrato. SIN VERIFICAR como fuente propia.

## F6. Hilo Electra One: "Roland System-8 owners: an attempt to reverse engineer its SysEx" — RE COMUNITARIA

- **URL:** https://forum.electra.one/t/roland-system-8-owners-an-attempt-to-reverse-engineer-its-sysex/3308
- **Copia local:** `electra-one-thread-3308.html` (página del hilo).
- **Actividad:** 23 mensajes; actividad hasta el 19 abr 2026. Mensajes clave leídos:
  #1, #3, #6, #20, #22, #23.
- **Qué aporta:**
  - Cabecera SysEx: `F0 41 <deviceID> 00 00 7E 12` (DT1, data set) / `... 11` (RQ1,
    data request); dirección de 4 bytes + longitud de 4 bytes; checksum Roland
    `(128 - (suma % 128)) % 128`; model ID `00 00 7E`.
  - **SysEx solo por puerto USB 2** (el puerto 1 no responde; el puerto 2 no transmite CC).
  - Dump de patch: petición desde `03 00 00 00`, longitud `00 00 04 7F`; 108 peticiones
    para un patch; el System-8 responde en partes más pequeñas y no devuelve partes
    sin usar. Un patch va al edit buffer; un banco de 64 dispara escritura.
  - **Cutoff en `03 00 00 3A`, rango 0-255, 2 bytes (MSB/LSB en nibbles 0-0F)**,
    observado por el autor con valores 0 y 59. **Resonance en `03 00 00 3B`**
    (post #6, con cautela: "perhaps") — **CORREGIDO por el mapa del VST
    (F13): Resonance es `03 00 00 3E`; el `3B` es el segundo byte de Cutoff.**
  - **64 controles superiores identificados, 2 sin descubrir; 119 parámetros de patch
    descubiertos; ~25 sin encontrar** (sobre todo parámetros de FX del menú, F/A velo
    sens). El System-8 no siempre responde a cambios por SysEx en controles de rango
    pequeño/listas/on-off, por lo que el autor usa CC cuando no hay pérdida de resolución.
  - Parámetros fuera del rango hex 3,0,0,0-3,0,0,7F sin descifrar (la mayoría tiene
    CC alternativo). Post #23 (17 abr 2026): los dumps 0x12 son una "conversación
    estructurada" entre dispositivos (p. ej. plug-outs por slot); datos usables en
    rango hex 03-04, quizá más en 02-03.
  - Parámetro virtual 1002 = selector de plug-out (cambia opciones de coarse/X-mod
    según el plug-out).
- **Excel LOCALIZADO (F14):** post #24 (19 abr 2026), "System 8 HEX sysex
  addresses.zip" → "System 8 HEX sysex addresses.xlsx", 141 filas; reconciliado
  fila a fila en COMMUNITY_MAP.md (102 filas con dirección → 80 parámetros del
  inventario; 28 filas con nombre sin dirección, 25 resueltas por el mapa F13).
- **Verificación:** RE comunitaria. **Todo SIN VERIFICAR contra hardware** para
  el contrato, incluido el cutoff (observado por un autor, no confirmado por
  Roland ni por hardware propio). El mapa F13 lo contrasta con el recurso del VST.

## F7. Preset Electra One: "[Preset] Roland System-8 with patch parsing and extra LFO" — RE COMUNITARIA

- **URL:** https://forum.electra.one/t/preset-roland-system-8-with-patch-parsing-and-extra-lfo/4351
- **Versiones:** V0 5 abr 2026 (sin parseo); V1 con parseo de patch para la mayoría de
  controles; V2 12 abr 2026 con layouts System-8 / Jupiter-8 / Juno-106 / JX-3P y
  "Circout mod".
- **Qué aporta:** el preset codifica el mapa SysEx en un par-array (`midi.onSysex`,
  post #22 del hilo F6): 37 entradas con índice virtual + CC + nº de opciones
  (ver `PARAMETER_INVENTORY.md`, columna "Índice virtual Electra"). Rangos virtuales:
  direcciones decodificadas 1-159 impares (patch), 271-319 impares (ARP),
  455-471 impares. Aún sin encontrar por el autor: Condition, Patch Name, parámetros
  de Delay/Reverb del menú, ARP, Transpose, Filter/Amp velocity sens.
- **Hueco: el fichero del preset vive en app.electra.one; el enlace directo no quedó
  expuesto en el texto extraído de la página del foro.** No se descargó el `.epr`.
- **Verificación:** RE comunitaria. **Todo SIN VERIFICAR** para el contrato. Los ~30
  mapeos CC del par-array coinciden con la lista oficial del chart (F3), lo que refuerza
  ambas fuentes sin hacerlas oficiales.

## F8. Páginas de producto Roland — OFICIAL (especificación)

- **URLs (vía búsqueda):** roland.com SYSTEM-8 (hardware) y SYSTEM-8 Software
  Synthesizer (VST 3.7 / AU / AAX, 44.1/48 kHz).
- **Qué aporta:** especificación de producto (64 patches por modelo, 64 performances,
  8 voces, 3 OSC, teclado 49 teclas, PLUG-OUT JUPITER-8/JUNO-106/JX-3P, CV/GATE OUT,
  USB audio/MIDI). Coincide con F1/F2.
- **Verificación:** oficial Roland (marketing/especificación, no manual).

## F9. "Ultimate Guide: SYSTEM-8" (Scribd) — SECUNDARIO

- **Qué aporta:** guía de terceros; tipos de reverb y FX. Solo usada como contraste
  secundario; nada que no esté en F2.
- **Verificación:** fuente secundaria. SIN VERIFICAR.

## F10. midi.guide — Roland System-8 MIDI CCs and NRPNs — SECUNDARIO (contraste CC)

- **URL:** https://midi.guide/d/roland/system-8/
- **Qué aporta:** tabla CC con bandas de valor para las opciones (la web muestra 20 parámetros OSC; el dataset completo, 78 filas, cubre General, LFO, OSC, Mixer, Envelopes, Filter, Amp, FX y Modulation). Bandas clave: Filter Variation CC51 con las 8 variaciones (LPF/HPF, SBF, SYS-1, JP-8, JU-106, FMT 2, FMT 3, HARM), Filter Type CC108 (pendientes LPF/HPF), Mono CC119 (0-31 POLY, 32-95 MONO, 96-127 UNISON), LFO Wave CC35 (6 ondas), Effects/Delay/Reverb Type (6 tipos cada uno), OSC Wave/Variation/Octave/Mod, Noise Type, Ring/Sync/Legato/Tempo Sync on/off.
- **Verificación:** el dataset completo (78 CC) confirma los 75 CC del inventario sin ninguna discrepancia; los 3 CC extra son controles MIDI estándar, no parámetros de patch (CC1 Mod wheel, CC11 Pedal Control, CC64 Hold). Las bandas de valor (24 parámetros) son nuevas: el inventario lista las opciones pero no sus bandas CC. Copia local del dataset: `D:\desarrollos\ABDSynths\_RESOURCES\roland\system-8\System-8.csv` (78 filas). SIN VERIFICAR contra VST/hardware; las bandas quedan como refinamiento pendiente para los wire mappings del contrato.

## F11. Banco de sonido oficial SYSTEM-8_Sound_Bank_For_V120 — OFICIAL (datos)

- **Ubicación local:** `D:\desarrollos\ABDSynths\_RESOURCES\roland\system-8\SYSTEM-8_Sound_Bank_For_V120\` — `S8_V120_Pat.s8p` (1.078.928 B) + `S8_V120_Pat.txt` (lista de 64 patches).
- **Qué aporta:** el banco de fábrica en formato SD `.s8p` (el formato de patch cuya documentación faltaba). Layout verificado en `S8P_LAYOUT.md`: cabecera 48 B (magic `S8P `, 3 secciones), NAME (1024 B, 64×16), PLG (2048 B, 64×32, idénticos), PATs (1.075.712 B, 64 registros × 16.808 B); CRC32 verificado en las 3 secciones; secuenciador de 64 pasos × 216 B a offset 2864 (nota/velocidad/gate por paso); el nombre va embebido en cada registro a offset 256. La asignación palabra → parámetro individual no se puede hacer desde este fichero (no hay nombres ni IDs).
- **Verificación:** contenido oficial Roland; la interpretación de los bytes es trabajo propio, SIN VERIFICAR hasta contrastar con el VST o el mapa SysEx. Los patches de fábrica son material local (política de datos: no se redistribuyen como están).

## F12. Actualización de sistema system8_sys_v132 — OFICIAL (firmware)

- **Ubicación local:** `D:\desarrollos\ABDSynths\_RESOURCES\roland\system-8\system8_sys_v132\` — `SYSTEM8_UP.BIN` (5.560.320 B).
- **Qué aporta:** la actualización v1.32. Verificado en la VM: es un tar POSIX con 6 binarios (`p1y01_m0c0a_up.bin` 2.939.664 B, `p1y01_p0m.bin`, `p1y01_p0s.bin`, `p1y01_pl1m.bin`, `p1y01_pl1s.bin`, `p1y01_pl2m.bin`); contiene las cadenas "SYSTEM-8", "Roland" y "1.32". Freebuff (Fase C, F13 §7) extrajo el tar en copia temporal: los 6 binarios están empaquetados/codificados con formato propietario (entropía 6,97-8,0 en modelo y app; 4,4-4,6 en plug-outs); sin `03 00 00 3A` ni `7E 12` interpretables; intentos de descompresión (zlib/deflate/lzma/bz2/XOR) sin acierto; plug-outs no analizados. **No se extrajo mapa del firmware.**
- **Verificación:** binario oficial Roland v1.32 (el Reference Manual es v1.30; el perfil del borrador marca firmware 1.32). Fase C pendiente (localizar el desempaquetador en `m0c0a_up` o capturar el firmware en ejecución).

## F13. Mapa SysEx del SYSTEM-8 — SYSEX_MAP.md (Freebuff, Fases B y C) — RE DEL VST

- **Ubicación:** `Docs/projects/ABDRSYS8/SYSEX_MAP.md` (66.832 B, 674 líneas, 2026-12-28).
- **Qué aporta:** el mapa SysEx completo del modelo `fm`, extraído del `Script.xml` que carga el VST instalado (VST3 v1.4.1.0, 181 KB, 8.360 hojas; VST2 v1.3.3, 8.436 hojas) y contrastado hoja a hoja entre ambas revisiones (5.719 rutas comunes; solo difieren `03 00 00 68` y `03 00 00 7C` en nombre/rango, y el defecto de LFO RATE H). Binario VST3 analizado con Ghidra 12.1.4 (cargador "Koa Script", tabla de tipos `int1x7..int8x4 / stringNx7 / stringNx4`, despachador y parser SysEx). Áreas: `00`/`02` sistema/synth, `03` patch (edit buffer), `05` PATCH2, `06` PATCH3 (secuenciador 64 pasos), `01` SETUP (DUMMY), `20`/`28`/`48` copias de usuario, `7F` modelo virtual de plug-outs. 191 filas de tabla (114 del inventario + 77 de apoyo); 189 verificadas (VST2+VST3, +Excel en 84) y 2 inferidas (rating, comment, solo VST3). **Corrección: Resonance `03 00 00 3E`** (no `3B`). Codificación por tipo (nibbles big-endian; `int8x4` = float IEEE-754 en los "H" continuos); defaults del recurso para los 114.
- **Prueba funcional negativa:** `vst3 inspect` = 0 parámetros VST3; renders `vst3 render --sysex` idénticos en 23 variantes DT1/RQ1; VST2 (host propio) numParams = 0, audio idéntico con/sin DT1, 0 eventos SysEx de salida; la vía SysEx del VST2 es un puerto MIDI de Windows (winmm), sin probar (sin puertos de entrada). **Ninguna dirección verificada contra un VST en ejecución ni contra hardware.**
- **Verificación:** recurso oficial Roland (dos revisiones) + Excel comunitario en 84 filas. SIN VERIFICAR contra hardware; "verificada" en el documento significa dos fuentes independientes del recurso, no confirmación en hardware.

## F14. Mapa de la comunidad — COMMUNITY_MAP.md (Freebuff, Fase A) — RE COMUNITARIA

- **Ubicación:** `Docs/projects/ABDRSYS8/COMMUNITY_MAP.md` (30.496 B, 239 líneas, 2026-12-28).
- **Qué aporta:** reconciliación completa del hilo Electra One (24 mensajes, 2024-10-17 a 2026-04-19) y su Excel (post #24, 141 filas) con el inventario y con F13. Respuestas a las cuestiones del post #3 (dirección de 4 bytes; `0x70` es dirección `70 00 02 00`, no indicador de formato; SysEx solo por USB port-2; RQ1 con dirección + longitud de 4 bytes; checksum Roland). Tabla fila a fila (102 con dirección → 80 parámetros; 28 con nombre sin dirección; secuenciador en blanco, resuelto en F13 §3.3). Bloques virtuales explicados (271-319 ARP, 455-471 ENV VARIATION + CONDITION, 519-639 PAT_NAME3). El `.epr` del preset no se descargó (sin enlace directo en el foro).
- **Verificación:** RE comunitaria contrastada con F13. SIN VERIFICAR contra hardware.

## Resumen de cobertura de fuentes

| Fuente | Tipo | Parámetros que cubre |
|---|---|---|
| F1 Owner's Manual | Oficial | Uso, panel, secuenciador, vocoder, backup SD |
| F2 Reference Manual v1.30 | Oficial | Existencia + rango de los 188 parámetros inventariados |
| F3 MIDI Chart 1.02 | Oficial | 75 asignaciones CC |
| F4 Manual del VST | Oficial (plugin) | Mismo modelo de parámetros; SEND/GET |
| F5 sysexdb | Secundario | Resumen, sin datos nuevos |
| F6 Hilo Electra One | RE comunitaria | 2 direcciones SysEx (bytes) + estructura DT1/RQ1 + dump |
| F7 Preset Electra One | RE comunitaria | 37 índices virtuales + CC + opciones |
| F8 Producto Roland | Oficial | Especificación |
| F9 Ultimate Guide | Secundario | Contraste FX/reverb |
| F10 midi.guide | Secundario | 20 CC de OSC + bandas de valor |
| F11 Banco .s8p v1.20 | Oficial (datos) | 64 patches de fábrica, formato SD |
| F12 Firmware v1.32 | Oficial (firmware) | Tar con 6 binarios (app + modelos) |
| F13 SYSEX_MAP.md (Freebuff) | RE del VST | 114/189 direcciones SysEx + codificación + defaults |
| F14 COMMUNITY_MAP.md (Freebuff) | RE comunitaria | Excel post #24 (141 filas) reconciliado |

**114 direcciones SysEx del mapa del VST (F13), SIN VERIFICAR contra hardware propio ni contra un VST en ejecución.**
