# BORRADOR del contrato System-8 — DRAFT_NOTES.md

**Fecha:** 2026-12-31. **Tipo:** Nota de trabajo. **Alcance:** Contrato System-8. **Estado:** BORRADOR (contrato v0.3.0 en cuarentena, registrado). **Versión:** 0.3.0
(dominio Script.xml Init aplicado en parte, ver decisiones 17-18 y § «Qué cambió en v0.3.0»). **Ubicación:** VM,
`~/workspace/sys8-sources/draft/`, y PC del usuario
(`ABDShared\Contracts\roland_system8_parameter_spec.json`,
`ABDShared\Contracts\roland_system8.json`,
`ABDShared\Docs\projects\ABDRSYS8\DRAFT_NOTES.md`); el contrato está
registrado en `parameterSpecCatalog.js` (alias `system8`, `system_8`,
`sys8_synth`, `abdrsys8`, `roland_system8`).

## Archivos

| Archivo | Contenido |
|---|---|
| `roland_system8_parameter_spec.json` | Contrato de parámetros CDD v2.0 (189 parámetros) — v0.3.0 (30/61 defaults Script.xml Init aplicados) |
| `roland_system8.json` | Perfil hardware del modelo |
| `gen_draft.py` | Generador v0.1.0 (lee el inventario, aplica el mapeo, escribe los 2 JSON) |
| `apply_map.py` | Segundo pase v0.2.0 (aplica SYSEX_MAP.md a los 2 JSON, sin tocar el dominio) |
| `validate_draft.py` | Validación independiente v0.1.0 (relee el inventario con su propio parser) |
| `validate_draft_v2.py` | Validación independiente v0.2.0 (inventario + mapa, dominio intacto, esquemas) |
| `DRAFT_NOTES.md` | Este documento |
| v0.3.0 (`732439f`, `a1bba74`) | Aplicación de 30 defaults Script.xml Init + registro en `parameterSpecCatalog.js` |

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
- **Dominio Script.xml Init (v0.3.0): 30 de 61 defaults aplicados** (16 en
  `732439f` + 14 en `a1bba74`; 0 `hostDefault` cambiados, 0 otros campos).
  Ejemplos: `osc1_octave` 0→3, `lfo_rate` 0→84, `filter_cutoff` 0→255,
  `amp_sustain` 0→255, `reverb_type` 0→4, `reverb_time` 0→180, `bend_range`
  1→12, `patch_tempo` 40.0→120.0, `seq_last_step` 64→16, `local_sw` 0→1.
  Restan 31: 10 bloqueados por tablas índice→Hz (7 cortes FX + 3 dampings
  Delay) y 21 sin documentar en ningún fichero del repo (decisión 18).
- **Registro (v0.3.0):** el spec está registrado en `parameterSpecCatalog.js`
  (alias `system8`, `system_8`, `sys8_synth`, `abdrsys8`, `roland_system8`).
  El registro generado (`Source/Generated/ParameterRegistry.gen.h` y
  `WebUI/src/contracts/registry.gen.js`) se regeneró en `d494703`, un segundo
  después de `a1bba74` — sincronizado con v0.3.0.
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

## Qué cambió en v0.3.0 (2026-12-29)

- **30 de 61 defaults Script.xml Init aplicados** (dominio wire, sin tocar
  `hostDefault` ni otros campos): 16 en `732439f` («v0.3.0 Script.xml Init
  defaults, SysEx 0..255 bus notes, catalog registration, and suprablock
  destroy fix», 2026-12-29 18:54:10Z) + 14 en `a1bba74` («apply remaining 14
  direct Script.xml Init defaults (v0.3.0)», 2026-12-29 19:14:20Z). Conteo
  verificado por diff `8004b19` (v0.2.0) → `a1bba74` (v0.3.0).
- **Registro:** el spec quedó registrado en `parameterSpecCatalog.js` (alias
  `system8`, `system_8`, `sys8_synth`, `abdrsys8`, `roland_system8`).
- **Registro generado sincronizado:** `Source/Generated/ParameterRegistry.gen.h`
  y `WebUI/src/contracts/registry.gen.js` se regeneraron en `d494703`
  (2026-12-29 19:14:21Z), un segundo después de `a1bba74`.
- **Sigue en cuarentena:** `status: "quarantined"`. 0 direcciones SysEx
  verificadas contra hardware; 31 defaults restantes (10 bloqueados por
  tablas índice→Hz, 21 sin documentar en ningún fichero del repo).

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
   Los defaults no documentados están pendientes de `vst3 inspect`. En v0.3.0 se
   aplicaron 30 de los 61 defaults del recurso VST (ver «Qué cambió en v0.3.0»);
   los 31 restantes siguen pendientes (10 por tablas, 21 sin documentar).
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
14. **Formas de onda de LFO (0-6) = 7 opciones confirmadas.** SIN, SQR, TRI, SAW, S&H,
    RND, ENV. El `*` de ENV se anota: * = modo trig con retrigger al pulsar tecla.
15. **Formas de onda de OSC (0-10) = 11 opciones confirmadas.** 7 formas (SAW, SQR,
    TRI, SINE, SAW2, PW/SQR2, VINTAGE) × subtipos (SAW 1-2, SQR 1-3, TRI 1-2,
    SINE 1, SAW2 1, PW/SQR2 1-3, VINTAGE 1). La nota 1 del manual (SAW3/SAW4/NOISE
    al girar con SHIFT) se anota en el `draftNote`.
16. **Firmware del perfil = 1.32.** Confirmado que existe (SYSTEM8_UP.BIN). El manual
    de uso solo certifica 1.02. No se verificó que 1.32 implemente este inventario.
17. **sysexAddressVerified: false en las 114 direcciones del mapa.** Las direcciones
    vienen del `Script.xml` del VST (SYSEX_MAP.md, Freebuff 2026-12-28): la fuente
    más alta disponible en ausencia de hardware, pero solo la verificación con
    hardware (o con el VST en funcionamiento, captura de tráfico real) las convierte
    en verificadas. 0 de 114 verificadas a fecha de este documento.
18. **Dominio aplicado en parte (v0.3.0).** De los deltas del mapa se aplicaron
    30 de 61 defaults (16 en `732439f` + 14 en `a1bba74`, solo dominio wire, sin
    tocar `hostDefault` ni otros campos). Quedan: 31 defaults (10 bloqueados por
    tablas índice→Hz — 7 cortes de frecuencia de FX + 3 dampings de Delay — y 21
    sin documentar en ningún fichero del repo), 14 rangos distintos (10 bipolares:
    cable SysEx 0..255 con centro 128, frente al patrón sys1m 0..127 del borrador
    — el cable CC sigue siendo 7 bits; hace falta distinguir transporte CC y
    transporte SysEx en el modelo de wire), y las variaciones 0..8 del recurso
    frente a 1..8/1..3 del manual. Resolverlos exige `TextCodeTable.dat` y/o el
    patch de inicio del VST, no extraídos.
19. **Los 75 sin dirección se reparten en 4 motivos** (anotados en sus `draftNote`):
    44 de System (configuración de estado, no de patch); 15 de Performance (solo el
    nombre tiene dirección; el resto son valores del patch de cada parte, no
    direcciones propias); 12 de Part Edit (valores derivados del modelo, ver
    decisión 12); 3 del Step Sequencer (música); 1 de Patch Edit (Patch Name es
    texto, ver decisión 8).
20. **Resonance corregida en el mapa (v0.2.0).** `03 00 00 3B` → `03 00 00 3E` (el
    3B era el segundo byte de Cutoff). Cutoff `03 00 00 3A` confirmada. #115 Seq
    Step Data lleva la base del bloque `06 00 10 00` (paso 0; paso n = base +
    n × 0x0800).
21. **Rangos: el contrato de sys1m cubre 188/189 parámetros;** los 3 que no cubre
    (Condition #84, Condition2 #108 y Patch Ch #145, sin correspondencia en sys1m)
    se comprobaron por separado y sus rangos están correctos en el borrador.
22. **Se eligió la plantilla sys1m** (y no la MCX0X) porque el spec de MCX0X es un
    spec de orquestación de motores, no un spec de parámetros de un sintetizador;
    el System-8 es un synth dedicado, no un groovebox.
23. **v0.3.0 (2026-12-29): 30 defaults Script.xml Init aplicados** (`732439f`:
    16; `a1bba74`: 14); registro en `parameterSpecCatalog.js` con 5 alias;
    corrección del destroy de suprablock (`732439f`). El contrato sigue
    `quarantined`: 0 direcciones verificadas contra hardware; 31 defaults
    restantes (ver decisión 18).
24. **DRAFT_NOTES.md actualizado a v0.3.0 (2026-12-31).** Corrige las
    afirmaciones obsoletas de v0.2.0: el contrato SÍ está registrado y el
    dominio SÍ está aplicado en parte (30/61). Lo que sigue pendiente está en
    «Qué está pendiente».

## Qué está pendiente

- **75 parámetros sin dirección SysEx.** 44 de System, 15 de Performance, 12 de Part
  Edit, 3 del Step Sequencer, 1 de Patch Edit. La decisión 19 explica por qué: 12 de
  Part Edit son valores derivados del modelo (en lugar de direcciones propias); 3
  son música del secuenciador; 44 son configuración de estado que no se guarda en
  SysEx. No es que el borrador tenga agujeros: es que el inventario del manual es
  una descripción de controles, no un mapa SysEx. La única parte que podría cambiar
  con hardware es Part Edit (si la Parte se guarda como patch SysEx propio).
- **Los 189 parámetros sin verificar (0 direcciones verificadas).** `sysexAddressVerified: false` en las 114 del mapa.
- **El Excel del post #24** (84 filas, no visto) puede corregir direcciones.
- **Plug-outs:** los slots PLG-1/PLG-2 dependen de los modelos SH-101, SH-2, PROMARS,
  SYSTEM-100, JUPITER-8, JUNO-106 (que se cargan como plug-outs), por lo que no están
  en este contrato. El `Part Patch` cubre 0-255 (4 modelos × 64 patches).
- **Los formatos .s8p y .s8a:** el manual dice que el firmware almacena el preset en
  un archivo .s8p y que la exportación a SD genera un archivo .s8p con los parámetros
  en formato binario de 8 bits (aún no analizado). La secuencia del usuario (.s8p) y
  la secuencia de audio (.s8a) también son archivos binarios de 8 bits.
- **Seq Step Data #115:** bloque de datos (64 pasos × nota/velocity/gate/tie + hasta
  4 operaciones de knob por paso). Necesita una representación de datos de secuencia.
  No existe precedente en la suite.
- **Expansión ×2:** 13 parámetros con `scope: "part"` necesitan instanciarse por parte
  UPPER/LOWER. El inventario no dice cómo se instancian las dos partes en el
  contrato.
- **Nombres de texto:** Patch Name y Perf Name llevan un entero 0-165 (placeholder
  PRO-800). La longitud máxima real está pendiente (el manual solo muestra los
  primeros 12 caracteres en la exportación SD).
- **Defaults y rangos del dominio pendientes de reconciliar con el mapa (decisión 18,
  actualizado v0.3.0):** de 61 defaults, 30 aplicados y 31 restantes (10 bloqueados
  por tablas índice→Hz — 7 cortes FX + 3 dampings Delay — y 21 sin documentar en
  ningún fichero del repo); 14 rangos, cable bipolar SysEx 0..255, variaciones
  0..8 vs 1..8/1..3.
- **F10:** ¿El modelo PLUG-OUT de 64 patches está en el `Part Patch` de 0-255?
- **F11:** ¿El firmware 1.32 implementa este inventario? (El manual de uso solo
  certifica 1.02.)
- **F12:** ¿El `Part Patch` es una dirección de modelo o un valor de parámetro?

## Qué dio el VST

- **El VST aporta el estado SysEx, no el dominio de hardware.** Las 114 direcciones
  del `Script.xml` son el mapa SysEx del VST, no del hardware. El VST es una
  implementación de software de Roland que puede tener su propio estado SysEx.
- **El VST no aporta los rangos de hardware.** Los rangos del VST (0-127 CC, 0-255
  SysEx) son los del transporte, no los del hardware.
- **El VST no aporta las curvas de hardware.** Las curvas del VST son las del
  transporte, no los del hardware.
- **El VST no aporta los defaults de hardware.** Los defaults del VST son los del
  transporte, no los del hardware.
- **El VST no aporta los nombres de texto.** Los nombres de texto del VST son los
  del transporte, no los del hardware.
- **El VST no aporta los formatos .s8p y .s8a.** El VST no exporta a SD.
- **El VST no aporta la expansión ×2.** El VST no tiene partes UPPER/LOWER.

## Qué debe aportar el hardware

- **El hardware aporta el estado SysEx real.** Las direcciones SysEx del hardware
  son las que se verifican con el hardware.
- **El hardware aporta los rangos reales.** Los rangos del hardware son los que se
  verifican con el hardware.
- **El hardware aporta las curvas reales.** Las curvas del hardware son las que se
  verifican con el hardware.
- **El hardware aporta los defaults reales.** Los defaults del hardware son los que
  se verifican con el hardware.
- **El hardware aporta los nombres de texto reales.** Los nombres de texto del
  hardware son los que se verifican con el hardware.
- **El hardware aporta los formatos .s8p y .s8a reales.** Los formatos .s8p y .s8a
  del hardware son los que se verifican con el hardware.
- **El hardware aporta la expansión ×2 real.** La expansión ×2 del hardware es la
  que se verifica con el hardware.

## Nota de método

La validación lee el inventario y el mapa con sus propios parsers, comprueba
todas las invariantes (clapId, rangos, roles semánticos, sysexAddress, etc.) y
muestra que el borrador es autocontenido. No es una validación de hardware: no
hay hardware.

## Qué NO se ha hecho

- Registrado en `parameterSpecCatalog.js` desde v0.3.0 (alias `system8`,
  `system_8`, `sys8_synth`, `abdrsys8`, `roland_system8`); el registro generado
  se regeneró en `d494703`, sincronizado con v0.3.0.
- Validación con el registry CLI (`Scripts/registry/cli.mjs`) sobre el spec
  v0.3.0: pendiente como paso siguiente cuando el borrador pase a `Contracts/`.
  La validación aquí sigue siendo `json.load` + comprobaciones propias +
  `jsonschema`.
- Dominio del mapa aplicado en parte (decisión 18, v0.3.0): 30/61 defaults;
  restan 31 defaults, 14 rangos y el cable bipolar.
