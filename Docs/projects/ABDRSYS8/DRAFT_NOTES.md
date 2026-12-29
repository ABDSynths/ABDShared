# BORRADOR del contrato System-8 — DRAFT_NOTES.md

**Fecha:** 2026-12-28. **Tipo:** Nota de trabajo. **Alcance:** Contrato System-8 (borrador). **Estado:** BORRADOR (no es un contrato). **Versión:** 0.2.0
(mapa SysEx aplicado, ver decisiones 17-22). **Ubicación:** VM,
`~/workspace/sys8-sources/draft/`, y PC del usuario
(`ABDShared\Contracts\roland_system8_parameter_spec.json`,
`ABDShared\Contracts\roland_system8.json`,
`ABDShared\Docs\projects\ABDRSYS8\DRAFT_NOTES.md`); el borrador no está
registrado en `parameterSpecCatalog.js`.

## Archivos

| Archivo | Contenido |
|---|---|
| `roland_system8_parameter_spec.json` | Contrato de parámetros CDD v2.0 (189 parámetros) — 152 KB |
| `roland_system8.json` | Perfil hardware del modelo — 17 KB |
| `gen_draft.py` | Generador v0.1.0 (lee el inventario, aplica el mapeo, escribe los 2 JSON) |
| `apply_map.py` | Segundo pase v0.2.0 (aplica SYSEX_MAP.md a los 2 JSON, sin tocar el dominio) |
| `validate_draft.py` | Validación independiente v0.1.0 (relee el inventario con su propio parser) |
| `validate_draft_v2.py` | Validación independiente v0.2.0 (inventario + mapa, dominio intacto, esquemas) |
| `DRAFT_NOTES.md` | Este documento |

Plantillas de forma: `roland_system1m_parameter_spec.json` y `roland_system1m.json`
(ABDShared, clon en `~/workspace/verify-fase3-unitkit/ABDShared/Contracts/`). Se copia
su forma (campos, tipos, estructura), nunca sus valores.

## Qué está completo

- **189 parámetros**, exactamente los del inventario, cada uno una vez, con nombre,
  sección, rango y CC tal como vienen del manual oficial (F1/F2) y del Chart 1.02 (F3).
  Verificado por `validate_draft.py` contra el inventario releído de forma independiente:
  CC iguales en los 189, nombres iguales en los 189.
- **Tipos:** continuous 58, integer 41, choice 31, boolean 36, bipolar 23.
- **Wire:** CC 75, None 112, SysEx 2 (Patch Name y Perf Name, que forman parte del
  estado SysEx del patch/performance).
- **Curvas:** Linear 166, SymBipolar 23. Cero Exp, cero Pow, cero Lut.
- **clapId:** calculado para los 189 con FNV-1a exacto del registry CLI
  (`Scripts/registry/registry_core.mjs:17-24`), verificado contra los vectores
  estándar (`""` → `0x811c9dc5`, `"a"` → `0xe40c292c`) y recomprobado parámetro a
  parámetro en la validación. Únicos, en 31 bits.
- **SysEx (v0.2.0, mapa aplicado): 114 direcciones** del `Script.xml` del VST
  (SYSEX_MAP.md, Freebuff 2026-12-28): VST2 v1.3.3 + VST3 v1.4.1, con el Excel
  del post #24 en 84 filas. Cutoff `03 00 00 3A` confirmada; **Resonance
  corregida: `03 00 00 3B` → `03 00 00 3E`** (el 3B era el segundo byte de
  Cutoff). #115 Seq Step Data lleva la base del bloque `06 00 10 00` (paso 0;
  paso n = base + n × 0x0800). `sysexAddressVerified: false` en las 114
  (decisión 17). Los 75 restantes llevan `sysexAddress: null` con el motivo
  del mapa (§8) en su `draftNote`.
- **Perfil (v0.2.0):** firmware `1.32` (confirmado que existe, SYSTEM8_UP.BIN);
  los 41 controles llevan su `sysexAddress` del mapa.
- **Índices virtuales Electra:** 36 parámetros con `electraVirtualIndex` (el índice
  primario; LFO Trig Env tiene además el 527, anotado en su `draftNote`).
- **sysex (pertenencia al estado SysEx):** `true` en 141, `false` en 48 (los 45 de
  System + Master Tune + Seq Default Gate + Seq Transpose, que no se guardan).
- **performanceDeck:** 8 macros (Filter Cutoff, Filter Resonance, OSC1 Color,
  OSC1 Cross Mod, Filter Env bipolar, Effects Depth, Delay/Chorus Level, Reverb Level)
  + xyPad (x = Filter Cutoff, y = Filter Resonance), como en sys1m.
- **Perfil:** id `roland_system8`, `deviceType` AUTOMATED_SYSEX, bancos 64/8/8,
  direccionado LETTER_NUMBER (A1-H8), protocolo SysEx (fabricante `41`, DT1 `12`,
  RQ1 `11`, checksum ROLAND_7BIT, codificación NIBBLE_HIGH_FIRST, model ID
  `00 00 7E`, 4 bytes de dirección, buffer de edición `03 00 00 00`), 7 bloques
  de funciones con 41 controles.
- **Validación:** `python3 validate_draft_v2.py` → **VALIDACION OK (0 avisos)**
  (24 comprobaciones: inventario releído, mapa releído con parser propio,
  sysexAddress == mapa en los 189, dominio intacto frente a v0.1.0, clapId
  FNV-1a, perfil con firmware 1.32 y 41 controles). Incluye conformidad con
  los JSON Schemas mediante `jsonschema`:
  `parameter_dictionary.schema.json` (spec) y `hardware_profile.schema.json` (perfil).

## Decisiones tomadas

1. **Estado borrador = `status: "quarantined"` + `statusReason`.** El valor `"draft"`
   no existe en ningún esquema de la suite. `quarantined` es el único estado que
   admite el esquema del perfil y es el mecanismo propio de la suite para contenido
   con dudas conocidas (el registro C++ no lo carga y nadie debe presentarlo como
   hardware real). En el spec (CDD v2.0) no hay `additionalProperties: false`, así
   que `status`/`statusReason` son claves extra permitidas; la validación con
   `jsonschema` lo confirma.
2. **clapId embebido.** El spec de sys1m no lleva `clapId` (el CLI lo calcula), pero
   el esquema CDD lo define como propiedad (entero ≥ 0, 31 bits) y el CLI acepta un
   `clapId` explícito tal cual (con comprobación de duplicados). Se embebe el valor
   FNV-1a para que el borrador sea autocontenido y auditable.
3. **SysEx pendiente = `sysexAddress: null`.** La plantilla sys1m no tiene convención
   de pendiente; se usa `null` + `sysex: true/false` (pertenencia al estado SysEx,
   convención sys1m) + `draftNote` donde hace falta.
4. **Bipolares = patrón sys1m.** Wire 0-127, default 64, `wireCodec: Bipolar`,
   `wireZeroCenter: 64`, `hostMin/hostMax/domainMin/domainMax` en unidades físicas,
   curva `SymBipolar`. Aplica a 23 parámetros (Fine Tune, Pitch/Filter/LFO/Seq,
   balances, etc.).
5. **Curvas: nunca Exp/Pow/Lut sin ley medida.** Todo Linear salvo los bipolares
   (SymBipolar). Las leyes de curva reales (p. ej. la del filtro) son trabajo de
   modelado, no de este borrador.
6. **Defaults neutros.** 0 / centro 64 / primera opción / mínimo, salvo donde el
   manual declara uno (Condition 0, Seq Default Gate 50, Master Tune 440.0 Hz).
   Los defaults no documentados están pendientes de `vst3 inspect`.
7. **Scope `part`.** 13 parámetros con `scope: "part"` (Part Edit #133-144 + Seq Part
   Mute #117): una instancia por parte UPPER/LOWER. La expansión ×2 (como la
   topología `multi_part` de la suite) queda pendiente: el inventario no dice cómo
   se instancian las dos partes en el contrato.
8. **Nombres de texto (Patch Name #85, Perf Name #118).** No existe tipo texto en CDD v2.0. Se usa la convención del spec
   PRO-800 (`patchName`: integer 0-165, wire SysEx, `sysex: true`) como placeholder,
   con `draftNote` explícito: el 165 es precedente PRO-800, no un valor System-8.
   La longitud máxima real está pendiente (el manual solo muestra los primeros
   12 caracteres en la exportación SD).
9. **Seq Step Data #115 = placeholder 0/0.** Es un bloque de datos (64 pasos ×
   nota/velocity/gate/tie + hasta 4 operaciones de knob por paso), no un parámetro
   escalar. No existe precedente de pattern-data en la suite (el spec de MCX0X, 26
   parámetros, no tiene parámetros de secuencia). Queda como integer 0-0 con
   `draftNote`, hasta definir la representación de datos de secuencia.
10. **CV/GATE Out Src #128 y CV/GATE Src #181 = 42 opciones derivadas.** Del texto
    del manual: ALL + KBD(3) + STEP SEQ(2) + PATCH(2) + USB OMNI + USB CH1-16 +
    MIDI IN OMNI + MIDI IN CH1-16. Derivación aritmética documentada, pendiente de
    confirmación.
11. **Mono #91 = choice de 3 (POLY/MONO/UNISON).** El inventario dice "on/off" pero
    el panel MONO/UNISON/POLY es de 3 estados; se modela como choice.
12. **Part Patch #133 y StartupPAT #150 = enteros derivados.** 0-255 (4 modelos ×
    64 patches) y 0-128 (MANUAL=0, SYS8 1-64, PLG1 65-128). Codificación aritmética
    del inventario, pendiente de confirmación.
13. **Roles semánticos** según `UNIVERSAL_SEMANTIC_TAXONOMY.md` solo donde el encaje
    es obvio (p. ej. `Osc1Waveform`, `FilterCutoff`, `AmpEnvAttack`, `Lfo1Rate`,
    `DelayType`, `ReverbTime`, `VoicePolyMode`, `PartVolume`, `PartPan`). Color se
    mapea a `Osc[N]PulseWidth` como en sys1m (aproximado: Color hace más que PWM).
    55 parámetros llevan `draftNote` con su duda concreta.
14. **Perfil: solo claves del esquema.** El perfil de sys1m lleva claves que el
    esquema `hardware_profile.schema.json` rechaza (`$schema`, `hardwareId`, `name`,
    `manufacturer`, `architecture`, `midi`, `audio`) y sus controles usan
    `id/min/max/defaultValue`, que el esquema no admite (solo `name`, `cc`,
    `minVal/maxVal/defaultVal`, `semanticRole`, `sysexAddress`, `options`,
    `controlMethod`). Este borrador sigue el esquema al pie de la letra y usa los
    campos del esquema en los controles; la deriva sys1m ↔ esquema queda apuntada
    para cuando el perfil se registre (habrá que decidir si se actualiza el esquema
    o el perfil de sys1m).
15. **Perfil sin bloque `audio`.** La frecuencia nativa del System-8 no está en el
    inventario; no se inventa. `firmware: "1.30"` y `year: 2016` son la versión del
    Reference Manual y el año de lanzamiento público de Roland, marcados como
    pendientes de confirmación en `hardwareSpecs.notes`.
16. **`modelImage: "models/roland-system8.webp"`.** Ruta prevista por convención; el
    fichero no existe aún (debe generarse desde arte oficial, según el router).
17. **Mapa aplicado, `sysexAddressVerified: false` en las 114 (v0.2.0).**
    "Verificado" en este contrato significa confirmado contra hardware. El mapa
    viene del `Script.xml` del VST (dos revisiones: VST2 v1.3.3 + VST3 v1.4.1)
    más el Excel comunitario en 84 filas: es la evidencia que justifica rellenar
    la dirección, no la verificación misma. Las 114 quedan con dirección y
    `verified: false` hasta el volcado RQ1 en hardware o el método diferencial
    sobre el `.s8p`. El borrador sigue `quarantined`.
18. **Dominio intacto (v0.2.0).** `apply_map.py` no toca min/max/default/unit/
    curva/wire/clapId/cc/electra/sysex (validado: dominio idéntico a v0.1.0).
    Los deltas del mapa quedan como pendientes, no aplicados: 61 defaults
    distintos (el mapa trae los del recurso VST; el borrador usaba neutros, y
    los de FX de menú eran placeholders en unidades físicas), 14 rangos
    distintos (10 bipolares: cable SysEx 0..255 con centro 128, frente al
    patrón sys1m 0..127 del borrador — el cable CC sigue siendo 7 bits; hace
    falta distinguir transporte CC y transporte SysEx en el modelo de wire),
    y las variaciones 0..8 del recurso frente a 1..8/1..3 del manual. Resolverlos
    exige `TextCodeTable.dat` y/o el patch de inicio del VST, no extraídos.
19. **Seq Step Data #115 = base del bloque `06 00 10 00` + plantilla del paso.**
    El mapa (§3.3) da 64 pasos con base `06 00 10 00 + n × 0x0800`, 124 bytes
    usados por paso (notas +0x00..07, velocidades +0x08..0F, gates +0x10..17,
    flags +0x18..). La estructura queda corroborada por el `.s8p` (36 = slot
    vacío, gates 0..99). El parámetro sigue siendo placeholder 0/0 como
    escalar hasta definir la representación de datos de secuencia.
20. **Direcciones de área de sistema (#98 Master Tune `00 00 00 02`, #159 Local
    SW `00 00 00 00`).** Tienen dirección pero no son dato de patch: `sysex`
    sigue `false` y el `draftNote` lo dice. La clasificación "no se guarda" del
    borrador v0.1.0 era incorrecta para #98 (tiene dirección en área 00).
21. **Conflictos VST2 vs VST3 sin resolver.** `03 00 00 68` (VST2 MOD ASIGN
    0..127 vs VST3 PORTA TYPE 0..1) y `03 00 00 7C` (VST2 OSC1 EXTEND 0..1 vs
    VST3 CIRCUIT MOD 0..255); el borrador toma la revisión VST3 (más reciente)
    con la duda anotada. LFO RATE H cambia de defecto entre revisiones (0 vs
    ~0.913 float). Pendiente de hardware.
22. **Parámetros del mapa fuera del inventario (77 filas de apoyo).** MFX
    (tipo, 2 assigns, 16 parámetros), entradas CV/CC, SCATTER TYPE/DEPTH,
    MOD ID/PRM, PATCH LEVEL SW, STEP SEQ SMOOTH, VOLUME/TEMPO globales: no
    están en los 189. La extensión del inventario queda pendiente (son
    parámetros reales del modelo, no todos expuestos como controles de patch).

## Qué está pendiente y por qué

- **75 parámetros sin dirección SysEx** (SYSEX_MAP.md §8): 44 de sistema
  (nombres en el binario `fm.SYSTEM.COM.*`, sin dirección), 15 de performance
  + 12 de Part Edit (nombres en `fm.PERFORM.*`, sin `Script.xml` de
  performance), #96 Velocity Off (sin hoja en el modelo `fm`), #114 Seq
  Default Gate (no se guarda), #116 Seq Transpose (solo teclado), #117 Seq
  Part Mute (solo performance). La vía para los 27 de performance/Part Edit es
  el volcado RQ1 en hardware.
- **Los 189 parámetros están sin verificar contra hardware para el contrato.**
  Ninguna dirección confirmada por hardware propio; el mapa se sostiene en dos
  revisiones del recurso del VST + Excel en 84 filas.
- **Excel del hilo Electra One LOCALIZADO** (post #24, 141 filas; ver
  COMMUNITY_MAP.md); fichero `.epr` no descargado.
- **Plug-outs no inventariados:** JUPITER-8, JUNO-106, JX-3P tienen conjuntos de
  parámetros distintos (p. ej. OSC2 Coarse con 73 opciones en Jupiter-8).
- **Formatos `.s8p`/`.s8f`/`.bin` de la SD sin documentar** (fuera del alcance del
  contrato de parámetros, salvo que se quiera cubrir importación/exportación por SD).
- **Seq Step Data con base de bloque, sin representación de datos** (decisión 19).
- **Expansión ×2 de Part Edit sin decidir** (decisión 7).
- **Nombres de texto con max 165 de precedente, no real** (decisión 8).
- **Defaults y rangos del dominio pendientes de reconciliar con el mapa**
  (decisión 18): 61 defaults, 14 rangos, cable bipolar SysEx 0..255,
  variaciones 0..8 vs 1..8/1..3.
- **Bandas CC de midi.guide (F10):** el dataset completo (78 CC) confirma los 75 CC del inventario sin discrepancias (los 3 extra son controles MIDI estándar: CC1, CC11, CC64); las bandas de valor CC para 24 parámetros choice (Filter Variation con las 8 variaciones, Filter Type, Mono en 3 estados, LFO Wave, Effects/Delay/Reverb Type, OSC Wave/Variation/Octave/Mod, Noise Type, Ring/Sync/Legato/Tempo Sync) son nuevas y están pendientes de incorporar a los wire mappings del contrato; confirmar contra `vst3 inspect`.
- **Banco .s8p v1.20 (F11):** el formato SD es estructurado y parseable (magic `S8P `, tabla NAME en offset 80, entropía baja); el layout está en `S8P_LAYOUT.md`. El mapa SysEx confirma su estructura de secuenciador (36 = slot vacío, gates 0..99, chord memory 16 notas).
- **Estructura del secuenciador (F11):** el .s8p guarda 64 pasos × 216 bytes (8 slots de nota MIDI 24-124, 8 velocidades, 8 gates, resto cero; 36 = slot vacío). El mapa da la plantilla del paso en el bus (notas/velocidades/gates/flags, 124 bytes usados); la correspondencia paso .s8p ↔ paso SysEx queda pendiente del método diferencial. Patch Tempo: cable 0..2600 (BPM×10, def. 800) frente a valores .s8p 54-140 (BPM enteros) — misma gama, distinta escala, a confirmar.
- **Firmware v1.32 (F12):** la actualización v1.32 existe (tar con 6 binarios) y el perfil marca firmware 1.32. La Fase C del encargo a Freebuff no extrajo mapa del firmware (empaquetado propietario; intentos de descompresión sin acierto); queda pendiente localizar el desempaquetador en `m0c0a_up` o capturar el firmware en ejecución. Los plug-outs (`pl1*`, `pl2*`) no se analizaron.

## Qué dio el VST (Freebuff, Fase B — ya respondido)

(`vst3 inspect` + renders con `ABDAudioLab_Cli` sobre el VST3 v1.4.1 instalado,
y host VST2 propio sobre el VST2 v1.3.3.)

1. **Parámetros VST3: 0.** El VST no expone ningún parámetro automatable
   (`vst3 inspect`: `valid=true`, 0 parámetros; `vst3 audit`: determinista,
   `maxAbsDiff=0.0`). La ruta `vst3 inspect` para el mapa de parámetros está
   cerrada; el mapa vino del `Script.xml` que carga el propio VST.
2. **SysEx entrante ignorado.** 23 variantes DT1/RQ1 (Cutoff/Resonance/Release/
   LFO Rate a 0 y 255; device IDs; modelo 0x7E/0x7F; handshake `70 00 02 00`)
   dan renders idénticos al base. El VST2 igual (numParams = 0, audio idéntico,
   0 eventos SysEx de salida); su vía SysEx es un puerto MIDI de Windows
   (`winmm`), no los eventos del host, y no se pudo probar (sin puertos MIDI
   de entrada en la máquina).
3. **Lo que el VST sí dio:** el `Script.xml` (8.360 hojas VST3 / 8.436 VST2),
   los nombres `fm.*` del binario y las funciones de parseo SysEx (Ghidra).
   Ver SYSEX_MAP.md §5-§6 y §11.
4. **Pendiente del VST:** `TextCodeTable.dat` (etiquetas de los índices de
   tabla de FX de menú) y el patch de inicio (defaults reales del modelo) no se
   extrajeron; hacen falta para la decisión 18.

## Qué debe aportar el hardware (o capturas SysEx del hardware)

1. **Dumps DT1 reales de un patch conocido** para verificar las 114 direcciones
   del mapa (Cutoff `03 00 00 3A` confirmada como dirección, Resonance
   corregida a `03 00 00 3E`) y resolver la correspondencia índice virtual ↔
   dirección de bytes en los 27 de performance/Part Edit sin dirección.
2. **Layout completo del patch** (108 peticiones desde `03 00 00 00`): el mapa
   ya lo da desde el VST; el volcado en hardware es la confirmación que falta.
3. **Método diferencial sobre el `.s8p`:** cambiar un parámetro, re-exportar,
   comparar: fija la correspondencia palabra `.s8p` ↔ parámetro y la escala de
   Patch Tempo (BPM enteros en fichero frente a BPM×10 en cable).
4. **Medición de las leyes de curva** (filtro, envolventes, LFO) para declarar
   curvas reales en lugar de Linear.
5. **Capturas a 96 kHz** para las baselines doradas (protocolo 13 + metodología ACB).

## Nota de método (corrección durante la redacción)

El primer mapeo de las filas 66-189 se escribió a partir de un resumen del
inventario cuyos nombres y rangos no coincidían con el archivo real (p. ej. #94 es
"Octave Shift", no "Patch Type"; #154 es "Fixed Velo", no "Key Velocity"; #162 es
"Patch Tempo (system)" con rango OFF/ON, no un tempo en BPM). Al releer el
inventario real fila a fila se corrigieron ~70 entradas en `gen_draft.py`
(bloque CORRECCIONES). Por eso la validación es independiente: `validate_draft.py`
relee el inventario con su propio parser y comprueba CC, Electra, SysEx y un
muestreo de 67 parámetros con valores escritos a mano desde el inventario.
La lección queda aquí: **el inventario real manda; ningún resumen lo sustituye**.

## Qué NO se ha hecho

- No registrado en `parameterSpecCatalog.js` (llega cuando esté completo y verificado).
- No ejecutado el registry CLI (`Scripts/registry/cli.mjs`) sobre el borrador:
  la validación aquí es `json.load` + comprobaciones propias + `jsonschema`. El
  CLI es el siguiente paso cuando el borrador pase a `Contracts/`.
- No se ha aplicado el dominio del mapa (decisión 18): defaults, rangos y cable
  bipolar siguen siendo los de v0.1.0 hasta resolverlos con `TextCodeTable.dat`
  o el patch de inicio del VST.
