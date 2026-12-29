# Mapa de la comunidad del Roland System-8 — COMMUNITY_MAP.md

> **Tipo:** Mapa de referencia · **Alcance:** Roland SYSTEM-8 (ingeniería inversa comunitaria, Electra One) · **Estado:** Borrador (2026-12-28) — sin verificar contra hardware

Fecha: 2026-12-28. Fase A del encargo `ENCARGO_FREEBUFF_SYSEX_SYSTEM8.md`.
Fuentes: hilo de Electra One «Roland System-8 owners: an attempt to reverse engineer its
SysEx» (https://forum.electra.one/t/roland-system-8-owners-an-attempt-to-reverse-engineer-its-sysex/3308,
24 mensajes, 2024-10-17 a 2026-04-19), Excel adjunto del post #24 («System 8 HEX sysex
addresses.zip» → «System 8 HEX sysex addresses.xlsx», 141 filas), hilo del preset
(https://forum.electra.one/t/4351, 3 mensajes) y preset Electra One
`https://app.electra.one/preset/xrtwGWeQXgMs9C2k4tze` (versión 2; **no se descargó el
`.epr`**: el enlace directo no está en el texto del foro). Inventario de contraste:
`PARAMETER_INVENTORY.md` (189 parámetros). Mapa del VST: `SYSEX_MAP.md`.

## 1. Cronología y respuestas a las cuestiones del post #3

| Post | Aporte |
|---|---|
| #1 (Electrolove) | El SYSTEM-8 acepta SysEx: volcando un patch del editor VST al hardware se capturan ~111 mensajes SysEx pequeños; reenviados con SysEx Librarian, el patch cambia (acaba en el edit buffer). |
| #2-#3 (NewIgnis) | Primer mensaje analizado: `F0 41 10 00 00 7E 12 70 00 02 00 00 00 0E F7`. Dos hipótesis: (a) el `70` es un indicador de formato «dirección + dato»; (b) el `03` de otros mensajes indica «dirección inicial + longitud + datos». |
| #5-#7 (Electrolove) | Pruebas diferenciales con Cutoff y Resonance. El único mensaje necesario para cambiar Cutoff y Resonance: cabecera `F0 41 10 00 00 7E 12`, dirección `03 00 00 3A` y dato de 2 bytes (`03 0B` = 59 decimal; `00 00` = 0). El checksum debe ser correcto. |
| #6 (NewIgnis) | Conjetura: Cutoff `03 00 00 3A` y «perhaps» Resonance `03 00 00 3B`. |
| #8-#9 (Electrolove) | 108 (o 109) mensajes RQ1 para volcar el patch; cada respuesta trae varios parámetros; Cutoff/Resonance están en el mensaje 17. Publica capturas de las 108 peticiones. |
| #10, #12, #16 (oldgearguy, Foksadure, kris) | Checksum Roland canónico: sumar dirección + datos, tomar mod 128, restar de 128 (128 → 0). Las peticiones de Electrolove llevan longitud de 1 byte. |
| #17-#19 | Referencias a TB-3 y RoMi; preguntas sobre el Device ID (`0x10` frente al rango 17-32) y sobre el puerto. |
| #20 (NewIgnis) | **Comunicación bidireccional**: SysEx **solo por USB port-2** (el puerto 1 no responde a SysEx; el 2 no transmite CC). RQ1 = `41 <devID> 00 00 7E 11 <4 bytes dirección> <4 bytes longitud> <checksum>`. Pide desde `03 00 00 00` longitudes `00 00 03 00`; el SYSTEM-8 responde en 12 trozos y no envía las zonas sin usar. Controla Cutoff con DT1. |
| #21-#22 | Método del preset: parámetro «virtual» de Electra = dirección SysEx directa; parámetro «CC7» = cuando el CC basta. Da los arrays de cabecera (`41 <devID-1> 00 00 7E 12` / `… 11`) y la función de checksum. Solo encuentra datos útiles en `hex03-hex04`; hay «chats» estructurados `12`/`70` para plug-outs. |
| #24 | Adjunta el Excel con 140 filas (direcciones, rangos, valores y CC). |
| Hilo 4351 | Preset Electra v0-v1-v2 (2026-04): usa CC + SysEx; «sin encontrar aún»: Filter/Amp velocity sens, Condition, Patch Name, Delay/Reverb de menú, ARP, Transpose. |

Respuestas a las cuestiones del post #3: la dirección es de **4 bytes** de 7 bits (no 2);
el byte `70` del primer mensaje es la dirección `70 00 02 00` (zona de handshake/chat, no
un indicador de formato); el formato de edición normal es `0x12` + dirección de 4 bytes +
datos (1, 2, 8… bytes). Todo eso coincide con `SYSEX_MAP.md` (Script.xml).

## 2. Tabla de la comunidad (Excel del post #24, 140 filas) reconciliada

Columnas: fila del Excel; dirección tal como la da el Excel (4 bytes; el Excel pone el
**último** byte de la ranura en la 4.ª columna); hoja equivalente del `Script.xml`
(normalizada: base-fin); rango que usa el Excel (y equivalencia de pantalla si la hay);
nº de inventario; observación.

- Para hojas de 2 bytes (p. ej. `03 00 00 3A..3B`), el Excel escribe `3B`; por eso
  «Cutoff `3B`» = base `3A` y «Resonance `3F`» = base `3E` (la conjetura `3B` del post #6
  es el segundo byte de Cutoff).
- Las columnas G/H del Excel («MSB»/«LSB») son índices virtuales Electra = `b2·128 + b3`
  (bytes 3.º y 4.º de la dirección), no direcciones independientes.

| Fila | Dirección Excel | Hoja VST equivalente | Rango (Excel) | #Inv | Observación |
|---|---|---|---|---|---|
| 2 | `03 00 00 01` | `03 00 00 00-03 00 00 01` | 0-5 (sine..rnd) CC 35 | 29 | **LFO wave** — coincide con la hoja del `Script.xml` |
| 3 | `03 00 00 03` | `03 00 00 02-03 00 00 03` | 0-255 (0..255) CC 27 | 35 | **LFO fade time** — coincide con la hoja del `Script.xml` |
| 4 | `03 00 00 05` | `03 00 00 04-03 00 00 05` | 0-255 (2/1..1/128) CC 29 | 31 | **LFO rate** — coincide con la hoja del `Script.xml` |
| 5 | `03 00 00 07` | `03 00 00 06-03 00 00 07` | 0-255 (-128..127) CC 26 | 32 | **LFO pitch mod** — coincide con la hoja del `Script.xml` |
| 6 | `03 00 00 09` | `03 00 00 08-03 00 00 09` | 0-255 (-128..127) CC 28 | 33 | **LFO filter mod** — coincide con la hoja del `Script.xml` |
| 7 | `03 00 00 0B` | `03 00 00 0A-03 00 00 0B` | 0-255 (-128..127) CC 30 | 34 | **LFO amp mod** — coincide con la hoja del `Script.xml` |
| 8 | `03 00 00 0D` | `03 00 00 0C-03 00 00 0D` | 0-1 (OFF..ON) CC 117 | 36 | **LFO key trig** — coincide con la hoja del `Script.xml` |
| 9 | `03 00 00 0F` | `03 00 00 0E-03 00 00 0F` | 0-5 (saw..double tri) CC 46 | 1 | **OSC1 wave** — coincide con la hoja del `Script.xml` |
| 10 | `03 00 00 11` | `03 00 00 10-03 00 00 11` | 0-255 (0..255) CC 50 | 6 | **OSC1 color** — coincide con la hoja del `Script.xml` |
| 11 | `03 00 00 13` | `03 00 00 12-03 00 00 13` | 0-5 (Manual..Osc 3) CC 60 | 7 | **OSC1 Mod** — coincide con la hoja del `Script.xml` |
| 12 | `03 00 00 15` | `03 00 00 14-03 00 00 15` | 0-5 (64'..2') CC 47 | 3 | **OSC1 octave** — coincide con la hoja del `Script.xml` |
| 13 | `03 00 00 17` | `03 00 00 16-03 00 00 17` | 0-255 (0..255) CC 52 | 8 | **OSC1 XMOD** — coincide con la hoja del `Script.xml` |
| 14 | `03 00 00 19` | `03 00 00 18-03 00 00 19` | 0-5 (saw..double tri) CC 61 | 9 | **OSC2 wave** — coincide con la hoja del `Script.xml` |
| 15 | `03 00 00 1B` | `03 00 00 1A-03 00 00 1B` | 0-255 (0..255) CC 55 | 14 | **OSC2 color** — coincide con la hoja del `Script.xml` |
| 16 | `03 00 00 1D` | `03 00 00 1C-03 00 00 1D` | 0-5 (Manual..Osc 3) CC 63 | 15 | **OSC2 Mod** — coincide con la hoja del `Script.xml` |
| 17 | `03 00 00 1F` | `03 00 00 1E-03 00 00 1F` | 0-5 (64'..2') CC 62 | 11 | **OSC2 octave** — coincide con la hoja del `Script.xml` |
| 18 | `03 00 00 21` | `03 00 00 20-03 00 00 21` | 0-255 (-128..127) CC 56 | 13 | **OSC2 fine** — coincide con la hoja del `Script.xml` |
| 19 | `03 00 00 23` | `03 00 00 22-03 00 00 23` | 0-1 (OFF..ON) CC 111 | 16 | **OSC2 Ring** — coincide con la hoja del `Script.xml` |
| 20 | `03 00 00 25` | `03 00 00 24-03 00 00 25` | 0-1 (OFF..ON) CC 112 | 17 | **OSC2 Sync** — coincide con la hoja del `Script.xml` |
| 21 | `03 00 00 27` | `03 00 00 26-03 00 00 27` | 0-23 (-11..11) CC 87 | 12 | **OSC2 coarse** — coincide con la hoja del `Script.xml` |
| 22 | `03 00 00 29` | `03 00 00 28-03 00 00 29` | 0-255 (0..255) CC 16 | 21 | **OSC1 level** — coincide con la hoja del `Script.xml` |
| 23 | `03 00 00 2B` | `03 00 00 2A-03 00 00 2B` | 0-255 (0..255) CC 17 | 22 | **OSC2 level** — coincide con la hoja del `Script.xml` |
| 24 | `03 00 00 2D` | `03 00 00 2C-03 00 00 2D` | 0-255 (0..255) CC 18 | 23 | **OSC3 level** — coincide con la hoja del `Script.xml` |
| 25 | `03 00 00 2F` | `03 00 00 2E-03 00 00 2F` | 0-255 (0..255) CC 19 | 24 | **Noise level** — coincide con la hoja del `Script.xml` |
| 26 | `03 00 00 33` | `03 00 00 32-03 00 00 33` | 0-1 (Pink..White) CC 114 | 25 | **Noise type** — coincide con la hoja del `Script.xml` |
| 27 | `03 00 00 35` | `03 00 00 34-03 00 00 35` | 0-255 (-128..127) CC 22 | 26 | **Pitch Mod** — coincide con la hoja del `Script.xml` |
| 28 | `03 00 00 37` | `03 00 00 36-03 00 00 37` | 0-255 (0..255) CC 23 | 27 | **Attack** — coincide con la hoja del `Script.xml` |
| 29 | `03 00 00 39` | `03 00 00 38-03 00 00 39` | 0-255 (0..255) CC 24 | 28 | **Decay** — coincide con la hoja del `Script.xml` |
| 30 | `03 00 00 3B` | `03 00 00 3A-03 00 00 3B` | 0-255 (0..255) CC 3 | 40 | **Cutoff** — el Excel da 3B (último byte) → base real `03 00 00 3A` |
| 31 | `03 00 00 3F` | `03 00 00 3E-03 00 00 3F` | 0-255 (0..255) CC 9 | 41 | **Resonance** — el Excel da 3F (último byte) → base real `03 00 00 3E` |
| 32 | `03 00 00 41` | `03 00 00 40-03 00 00 41` | 0-255 (0..255) CC 79 | 49 | **HPF Cutoff** — coincide con la hoja del `Script.xml` |
| 33 | `03 00 00 43` | `03 00 00 42-03 00 00 43` | 0-255 (-128..127) CC 81 | 42 | **F Env Mod** — coincide con la hoja del `Script.xml` |
| 34 | `03 00 00 45` | `03 00 00 44-03 00 00 45` | 0-255 (0..255) CC 83 | 45 | **Attack** — coincide con la hoja del `Script.xml` |
| 35 | `03 00 00 47` | `03 00 00 46-03 00 00 47` | 0-255 (0..255) CC 84 | 46 | **Decay** — coincide con la hoja del `Script.xml` |
| 36 | `03 00 00 49` | `03 00 00 48-03 00 00 49` | 0-255 (0..255) CC 85 | 47 | **Sustain** — coincide con la hoja del `Script.xml` |
| 37 | `03 00 00 4B` | `03 00 00 4A-03 00 00 4B` | 0-255 (0..255) CC 86 | 48 | **Release** — coincide con la hoja del `Script.xml` |
| 38 | `03 00 00 4D` | `03 00 00 4C-03 00 00 4D` | 0-255 (-128..127) CC 82 | 43 | **F Key Follow** — coincide con la hoja del `Script.xml` |
| 39 | `03 00 00 4F` | `03 00 00 4E-03 00 00 4F` | 0-255 (0..255) CC 89 | 53 | **Attack** — coincide con la hoja del `Script.xml` |
| 40 | `03 00 00 51` | `03 00 00 50-03 00 00 51` | 0-255 (0..255) CC 90 | 54 | **Decay** — coincide con la hoja del `Script.xml` |
| 41 | `03 00 00 53` | `03 00 00 52-03 00 00 53` | 0-255 (0..255) CC 96 | 55 | **Sustain** — coincide con la hoja del `Script.xml` |
| 42 | `03 00 00 55` | `03 00 00 54-03 00 00 55` | 0-255 (0..255) CC 97 | 56 | **Release** — coincide con la hoja del `Script.xml` |
| 43 | `03 00 00 57` | `03 00 00 56-03 00 00 57` | 0-255 (-128..127) CC 69 | 51 | **A Tone** — coincide con la hoja del `Script.xml` |
| 44 | `03 00 00 59` | `03 00 00 58-03 00 00 59` | 0-255 (OFF..255) CC 12 | 59 | **Depth** — coincide con la hoja del `Script.xml` |
| 45 | `03 00 00 5B` | `03 00 00 5A-03 00 00 5B` | 0-255 (0..255) CC 91 | 65 | **Level** — coincide con la hoja del `Script.xml` |
| 46 | `03 00 00 5D` | `03 00 00 5C-03 00 00 5D` | 0-255 (0..255) CC 94 | 62 | **Level** — coincide con la hoja del `Script.xml` |
| 47 | `03 00 00 5F` | `03 00 00 5E-03 00 00 5F` | 0-255 (0..255) CC 13 | 61 | **Time** — coincide con la hoja del `Script.xml` |
| 48 | `03 00 00 61` | `03 00 00 60-03 00 00 61` | 0-255 (0..255) CC 5 | 93 | **Portamento** — coincide con la hoja del `Script.xml` |
| 49 | `03 00 00 63` | `03 00 00 62-03 00 00 63` | 0-1 (OFF..ON) CC 116 | 92 | **Legato** — coincide con la hoja del `Script.xml` |
| 50 | `03 00 00 65` | `03 00 00 64-03 00 00 65` | 0-2 (Poly..Unison) CC 119 | 91 | **Mono/Unison** — coincide con la hoja del `Script.xml` |
| 51 | `03 00 00 67` | `03 00 00 66-03 00 00 67` | 0-23 (1..24) CC 41 | 86 | **Bend Range** — coincide con la hoja del `Script.xml` |
| 52 | `03 00 00 6B` | `03 00 00 6A-03 00 00 6B` | 0-1 (OFF..ON) CC 118 | 90 | **tempo sync** — coincide con la hoja del `Script.xml` |
| 53 | `03 00 00 79` | `03 00 00 78-03 00 00 79` | 0-255 (0..255) CC 110 | 52 | **Amp Level** — coincide con la hoja del `Script.xml` |
| 54 | `03 00 00 7D` | `03 00 00 7C-03 00 00 7D` | 0-1 (OFF..ON) | — | **VCO-1 Bend Sw** — misma dirección; el VST lo llama CIRCUIT MOD |
| 55 | `03 00 00 7F` | `03 00 00 7E-03 00 00 7F` | 0-1 (OFF..ON) | — | **VCO-2 Bend Sw** — misma dirección; el VST lo llama (OSC2 EXTEND) |
| 56 | `03 00 01 01` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char1** — Name char 1 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 57 | `03 00 01 03` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char2** — Name char 2 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 58 | `03 00 01 05` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char3** — Name char 3 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 59 | `03 00 01 07` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char4** — Name char 4 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 60 | `03 00 01 09` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char5** — Name char 5 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 61 | `03 00 01 0B` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char6** — Name char 6 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 62 | `03 00 01 0D` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char7** — Name char 7 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 63 | `03 00 01 0F` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char8** — Name char 8 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 64 | `03 00 01 11` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char9** — Name char 9 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 65 | `03 00 01 13` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char10** — Name char 10 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 66 | `03 00 01 15` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char11** — Name char 11 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 67 | `03 00 01 17` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char12** — Name char 12 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 68 | `03 00 01 19` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char13** — Name char 13 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 69 | `03 00 01 1B` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char14** — Name char 14 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 70 | `03 00 01 1D` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char15** — Name char 15 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 71 | `03 00 01 1F` | `03 00 01 00-03 00 01 03` | 32- (characters..characters) | 85 | **Char16** — Name char 16 de 16; hoja NAME0 en `03 00 01 00-1F` |
| 72 | `03 00 02 0F` | `03 00 02 08-03 00 02 0F` | 0-1 (OFF..ON) | 103 | **ARP** — coincide con la hoja del `Script.xml` |
| 73 | `03 00 02 17` | `03 00 02 10-03 00 02 17` | 0-5 (Up 1 Oct..Up 2 Oct) | 104 | **ARP Type** — coincide con la hoja del `Script.xml` |
| 74 | `03 00 02 1F` | `03 00 02 18-03 00 02 1F` | 0-5 (1/4..1/16T) | 105 | **ARP Step** — coincide con la hoja del `Script.xml` |
| 75 | `03 00 02 31` | `03 00 02 30-03 00 02 37` | 0-255 | 94 | **Transpose** — sub-byte del slot `OCTAVE SHIFT` (int8x4, -3..+3); el Excel lo llama Transpose |
| 76 | `03 00 02 33` | `03 00 02 30-03 00 02 37` | 0-255 | 94 | **Transpose** — sub-byte del slot `OCTAVE SHIFT` (int8x4, -3..+3); el Excel lo llama Transpose |
| 77 | `03 00 02 35` | `03 00 02 30-03 00 02 37` | 0-255 (-3 Octave..-1 Octave) | 94 | **Transpose** — sub-byte del slot `OCTAVE SHIFT` (int8x4, -3..+3); el Excel lo llama Transpose |
| 78 | `03 00 02 37` | `03 00 02 30-03 00 02 37` | 0-255 (no transpose..+3 Octave) | 94 | **Transpose** — sub-byte del slot `OCTAVE SHIFT` (int8x4, -3..+3); el Excel lo llama Transpose |
| 79 | `03 00 02 3F` | `03 00 02 38-03 00 02 3F` | 0-1 (OFF..ON) | 106 | **Key Hold** — coincide con la hoja del `Script.xml` |
| 80 | `03 00 03 47` | `03 00 03 40-03 00 03 47` | 0-1 (OFF..ON) | — | **Env1 Key Follow** — misma dirección; el VST lo llama F ENV VARIATION |
| 81 | `03 00 03 4F` | `03 00 03 48-03 00 03 4F` | 0-1 (OFF..ON) | — | **Env2 Key Follow** — misma dirección; el VST lo llama A ENV VARIATION |
| 82 | `03 00 03 57` | `03 00 03 50-03 00 03 57` | 0-255 (-128..127) | 88 | **Condition** — coincide con la hoja del `Script.xml` |
| 83 | `03 00 03 5F` | `03 00 03 58-03 00 03 5F` | 0-3 (1x..4x) CC 49 | 87 | **Bend Gain** — coincide con la hoja del `Script.xml` |
| 84 | `03 00 03 67` | `03 00 03 60-03 00 03 67` | 0-255 (0..255) CC 68 | 99 | **Pitch Bend** — coincide con la hoja del `Script.xml` |
| 85 | `03 00 03 6F` | `03 00 03 68-03 00 03 6F` | 0-255 (0..255) CC 75 | 100 | **Filter Bend** — coincide con la hoja del `Script.xml` |
| 86 | `03 00 03 77` | `03 00 03 70-03 00 03 77` | 0-255 (0..255) CC 80 | 101 | **Pitch Mod** — coincide con la hoja del `Script.xml` |
| 87 | `03 00 03 7F` | `03 00 03 78-03 00 03 7F` | 0-255 (0..255) CC 109 | 102 | **Filter Mod** — coincide con la hoja del `Script.xml` |
| 88 | `03 00 04 07` | `03 00 04 00-03 00 04 07` | 0-2 (1..3) CC 14 | 30 | **LFO variation** — coincide con la hoja del `Script.xml` |
| 89 | `03 00 04 0F` | `03 00 04 08-03 00 04 0F` | 0-1 (OFF..ON) CC 15 | 37 | **LFO env trig** — coincide con la hoja del `Script.xml` |
| 90 | `03 00 04 17` | `03 00 04 10-03 00 04 17` | 0-3 (1..4) CC 103 | 2 | **OSC1 variation** — coincide con la hoja del `Script.xml` |
| 91 | `03 00 04 1F` | `03 00 04 18-03 00 04 1F` | 0-23 (-11..11) CC 20 | 4 | **OSC1 coarse** — coincide con la hoja del `Script.xml` |
| 92 | `03 00 04 27` | `03 00 04 20-03 00 04 27` | 0-255 (-128..127) CC 21 | 5 | **OSC1 fine** — coincide con la hoja del `Script.xml` |
| 93 | `03 00 04 2F` | `03 00 04 28-03 00 04 2F` | 0-3 (1..4) CC 104 | 10 | **OSC2 variation** — coincide con la hoja del `Script.xml` |
| 94 | `03 00 04 37` | `03 00 04 30-03 00 04 37` | 0-5 (sine - 2oct..tri +2 oct) CC 107 | 18 | **OSC3 wave** — coincide con la hoja del `Script.xml` |
| 95 | `03 00 04 3F` | `03 00 04 38-03 00 04 3F` | 0-255 (0..255) CC 25 | 19 | **OSC3 color/Circuit Mod** — coincide con la hoja del `Script.xml` |
| 96 | `03 00 04 47` | `03 00 04 40-03 00 04 47` | 0-255 (-1200 cent..+1200 cent) CC 48 | 20 | **OSC3 tune** — coincide con la hoja del `Script.xml` |
| 97 | `03 00 04 4F` | `03 00 04 48-03 00 04 4F` | 0-7 (1..8) CC 51 | 38 | **F variation** — coincide con la hoja del `Script.xml` |
| 98 | `03 00 04 57` | `03 00 04 50-03 00 04 57` | 0-5 (LPF 24dB..HPF 24 dB) CC 108 | 39 | **F type** — coincide con la hoja del `Script.xml` |
| 99 | `03 00 04 5F` | `03 00 04 58-03 00 04 5F` | 0-5 (Overdrive..Phaser) CC 70 | 57 | **Type** — coincide con la hoja del `Script.xml` |
| 100 | `03 00 04 67` | `03 00 04 60-03 00 04 67` | 0-255 (0..255) CC 71 | 58 | **Tone** — coincide con la hoja del `Script.xml` |
| 101 | `03 00 04 6F` | `03 00 04 68-03 00 04 6F` | 0-5 (Delay..Delay+Ch) CC 72 | 60 | **Type** — coincide con la hoja del `Script.xml` |
| 102 | `03 00 04 77` | `03 00 04 70-03 00 04 77` | 0-5 (Ambient..Mod) CC 73 | 63 | **Type** — coincide con la hoja del `Script.xml` |
| 103 | `03 00 04 7F` | `03 00 04 78-03 00 04 7F` | 0-255 (0..255) CC 74 | 64 | **Time** — coincide con la hoja del `Script.xml` |
| 104 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 105 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 106 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 107 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 108 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 109 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 110 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 111 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 112 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 113 | — | (sin dirección en el Excel; bloque Secuenciador) | — | — | **—** — sin dirección en Excel; resuelto en SYSEX_MAP §3.3 (área 06) |
| 114 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — CC 53 | 44 | **F Velo Sens** — nombre sin dirección; resuelto en SYSEX_MAP: `05 00 50 00-05 00 50 01` |
| 115 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — CC 54 | 50 | **A Velo Sens** — nombre sin dirección; resuelto en SYSEX_MAP: `05 00 60 00-05 00 60 01` |
| 116 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | — | **Volume** — nombre sin dirección; resuelto en SYSEX_MAP: `02 00 00 00-02 00 00 01` |
| 117 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | — | **Input** — sin hoja en el modelo `fm` del VST |
| 118 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | — | **Vocoder** — sin hoja en el modelo `fm` del VST |
| 119 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 97 | **Chord Memory** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 70 00` |
| 120 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | — | **Velocity Off** — sin hoja en el modelo `fm` del VST |
| 121 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 95 | **Key Transpose** — nombre sin dirección; resuelto en SYSEX_MAP: `02 00 00 02` |
| 122 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 89 | **Tempo** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 00 00-05 01 00 07` |
| 123 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 73 | **Tap Time** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 00` |
| 124 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 66 | **Delay Feedback** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 01-05 01 20 02` |
| 125 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 67 | **Delay Hi Cut** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 03` |
| 126 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 68 | **Delay hi Damp** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 16-05 01 20 1D` |
| 127 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 69 | **Delay hi Damp Fq** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 1E-05 01 20 25` |
| 128 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 70 | **Delay lo Damp** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 06-05 01 20 0D` |
| 129 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 71 | **Delay lo Damp Fq** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 0E-05 01 20 15` |
| 130 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 72 | **Delay dir volume** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 20 04-05 01 20 05` |
| 131 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 74 | **Ch Pre Delay** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 30 00` |
| 132 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 75 | **Ch Low Cut** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 30 01` |
| 133 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 76 | **Ch High Cut** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 30 02` |
| 134 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 77 | **Fl Manual** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 40 00-05 01 40 01` |
| 135 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 78 | **Fl Resonance** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 40 02-05 01 40 03` |
| 136 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 79 | **Fl Low Cut** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 40 06` |
| 137 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 80 | **Pre Delay** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 60 00` |
| 138 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 81 | **Low Cut** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 60 01` |
| 139 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 82 | **High Cut** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 60 02` |
| 140 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 83 | **Density** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 60 03` |
| 141 | `5 0 0 0` (marcador) | (sin dirección en el Excel; bloque 05) | — | 84 | **Direct Level** — nombre sin dirección; resuelto en SYSEX_MAP: `05 01 60 04-05 01 60 05` |
Filas 104-113: bloque «Sequencer» con dirección `3 0 0 0` y ceros, sin nombres (10 filas).
Filas 114-141: bloque «5 0 0 0» con nombres (F Velo Sens, A Velo Sens, Volume, Input,
Vocoder, Chord Memory, Velocity Off, Key Transpose, Tempo, Delay/Chorus y Reverb de
menú) pero **sin dirección**.

### Bloques virtuales del preset sin nombre en el hilo

- Índices 271-319: corresponden a `03 00 02 08..3F` → en el `Script.xml` son `ARP SW`
  (271-279), `ARP TYPE` (279-287), `ARP STEP` (287-295), `SCATTER TYPE`, `SCATTER
  DEPTH`, `OCTAVE SHIFT` (304-311) y `KEY HOLD` (312-319). El hueco ARP del inventario
  queda explicado.
- Índices 455-471: `03 00 03 47..5F` → `F ENV VARIATION` (455), `A ENV VARIATION`
  (463), `CONDITION` (470-471). El Excel los llama «Jup-8 Env1/Env2 Key Follow»; el
  `Script.xml` los llama `F/A ENV VARIATION`.
- Índices 519-639: `03 00 04 00..7F` → bloque `PAT_NAME3` (variaciones, tipos de filtro
  y efecto, tiempo de reverb).

## 3. Cobertura frente al inventario

- Filas del Excel con dirección (2-103): 102 filas → cubren **80** parámetros del
  inventario de 189.
- Filas con nombre pero sin dirección (114-141): 28 filas → 25 parámetros más que el
  `Script.xml` sitúa en el área `05` (PATCH2) o en `SYNTH` (volumen, transpose); 3 filas
  (Input, Vocoder, Velocity Off) no tienen hoja en el modelo `fm`.
- El Excel no cubre: secuenciador (#107-#113, #115), `Seq Default Gate` (#114),
  `Seq Transpose` (#116), `Seq Part Mute` (#117), Performance (#118-#132), Part Edit
  (#133-#144), ajustes de sistema (#145-#189 salvo `Local SW`) y `Velocity Off` (#96).
- **Parámetros del inventario sin fila en el Excel** (109): #44 Filter Velocity Sens, #50 Amp Velocity Sens, #66 DlyFeedback, #67 DlyHiCut, #68 DlyHDmp, #69 DlyHDmpF, #70 DlyLDmp, #71 DlyLDmpF, #72 DlyDirLev, #73 Tap Time, #74 ChPreDly, #75 ChLoCut, #76 ChHiCut, #77 FlManual, #78 FlReso, #79 FlLoCut, #80 Reverb Pre Delay, #81 Reverb Low Cut, #82 Reverb High Cut, #83 Reverb Density, #84 Reverb Direct Level, #89 Patch Tempo, #95 Transpose, #96 Velocity Off, #97 Chord Memory, #98 Master Tune, #107 Seq Scale, #108 Seq Play Mode, #109 Seq Gate, #110 Seq Shuffle, #111 Seq Step Length, #112 Seq First Step, #113 Seq Last Step, #114 Seq Default Gate, #115 Seq Step Data, #116 Seq Transpose (playback), #117 Seq Part Mute, #118 Perf Name, #119 Perf Mode, #120 Perf Level, #121 Part Balance, #122 Tempo Src, #123 Perf Tempo, #124 Arp Src, #125 Arp Dst, #126 Prm Src (INPUT), #127 Ref Note, #128 CV/GATE Out Src, #129 Bend Range (perf), #130 Portamento (perf), #131 PortTime (perf), #132 INPUT (Voc) Carrier, #133 Part Patch, #134 Part Level, #135 Part Pan, #136 Part Range Lower, #137 Part Range Upper, #138 Part Octave, #139 Part Transpose, #140 Part Fine Tune, #141 Part Rx Bend, #142 Part Rx Mod, #143 Part Rx Hold, #144 Part Rx Express, #145 LCD Contrast, #146 Knob LED, #147 LED Bright, #148 Auto Off, #149 Startup, #150 StartupPAT, #151 StartupPRF, #152 Knob Mode, #153 LED Demo, #154 Fixed Velo, #155 Velo Crv, #156 Velo Offset, #157 Hold Polarity, #158 Exp Polarity, #159 Local Sw, #160 Boost Mode, #161 Output Gain, #162 Patch Tempo (system), #163 TempoSync, #164 Rx StartStop, #165 Sync Output, #166 Device ID, #167 Remote Kbd, #168 Omni Mode, #169 Patch Ch, #170 Perf Ch, #171 Upper Ch, #172 Lower Ch, #173 USBMIDI Thru, #174 Soft Thru, #175 Tx/Rx Prog Chg, #176 Tx/Rx Bank Sel, #177 Tx/Rx Edit Data, #178 CV/GATE Scale, #179 CV/GATE Fine Tune, #180 CV/GATE Ref Note, #181 CV/GATE Src, #182 CV/GATE Bend Range, #183 CV/GATE Portamento, #184 CV/GATE PortTime, #185 Input Gain, #186 Input Tempo Sync, #187 Input (Voc) Formant, #188 Input (Voc) Consonant, #189 Input (Voc) Balance

## 4. Huecos y errores del mapa comunitario

1. Resonance: el Excel da `03 00 00 3F` (último byte) y el post #6 conjetura `3B`; la base
   real es `03 00 00 3E` (corrige el inventario).
2. Direcciones de 8 bytes (`int8x4`): el Excel anota el último byte del slot (paso 8) y
   desglosa algunos (Transpose 31/33/35/37) como si fuesen parámetros de 2 bytes.
3. Nombres «Jup-8» (filas 54-55, 80-81) y «Transpose» (75-78) distintos del `Script.xml`.
4. Filas 104-113 sin contenido; filas 114-141 sin dirección.
5. Sin datos del secuenciador ni de las áreas de usuario (`20`/`28`/`48`).
6. El preset `.epr` de Electra One no se descargó; sus índices virtuales completos
   quedan sin volcar.

## 5. Qué añade la Fase B (ver `SYSEX_MAP.md`)

- Direcciones de las filas sin dirección (área `05`: Velo Sens, Patch Tempo,
  Delay/Chorus/Flanger/Reverb de menú, Chord Memory; `SYNTH` para Volume/Transpose).
- Secuenciador completo (área `06`: común y 64 pasos × 124 bytes).
- Nombre de patch (16 caracteres × 2 bytes en `03 00 01 00..1F`) y patrones de CV/CC
  (`03 00 02` y `03 00 03`).
- Codificación exacta de cada tipo (`intNx7`, `intNx4`, `stringNx4`) y valores por
  defecto.
- Prueba negativa del VST3 a SysEx entrante y estado pendiente del firmware v1.32.
