# Encargo: extraer el mapa SysEx del System-8 desde el VST

> **Tipo:** Encargo de ingeniería inversa · **Alcance:** Mapa SysEx del Roland System-8 para el contrato ABDRSYS8 · **Estado:** Pendiente de ejecución por Freebuff

## Objetivo

Obtener el mapa de parámetros SysEx del Roland System-8 (parámetro → dirección SysEx DT1/RQ1 → codificación de valores) a partir del VST instalado (Roland Cloud SYSTEM-8 VST3, funciona en Reaper), con Ghidra y las demás herramientas instaladas en este PC.

## Por qué

Roland no publica el formato SysEx del SYSTEM-8 (solo la MIDI Implementation Chart 1.02, sin direcciones). El contrato del sinte (`ABDShared\Contracts\roland_system8_parameter_spec.json`, borrador en curso) necesita ese mapa. Hoy solo hay 2 direcciones conocidas, de ingeniería inversa comunitaria y sin verificar.

## Material de partida (en este PC)

- `D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDRSYS8\`: `RESEARCH_BRIEF.md`, `PARAMETER_INVENTORY.md` (189 parámetros con nombre, sección, rango y CC), `SOURCES.md` (9 fuentes), los 3 PDF oficiales (Owner's Manual, Reference Manual v1.30, MIDI Implementation Chart 1.02).
- Borrador del contrato: `ABDShared\Contracts\roland_system8_parameter_spec.json` (en curso, estado draft, sin registrar).
- ABDAudioLab CLI: `D:\desarrollos\ABDSynths\ABDAudioLab\build-dry\Release\ABDAudioLab_Cli.exe` (o `_Dry.exe` si el primero está bloqueado). Comandos: `vst3 inspect` / `vst3 audit` / `vst3 render`.
- Precedente de uso de Ghidra en la suite: `D:\desarrollos\ABDSynths\ABDJuno6ROMRE\tools\ghidra_proj` y `disasm\*.asm` (Juno-106).

## Lo que ya se sabe (punto de partida, no resultado)

- Model ID System-8: `00 00 7E`. DT1 = `0x12`, RQ1 = `0x11`. Device ID 17-32. Checksum Roland (suma mod 128).
- SysEx bidireccional en hardware solo por puerto USB 2 (hilo Electra One).
- 2 direcciones observadas por la comunidad: Cutoff `03 00 00 3A`, Resonance `03 00 00 3B` (sin verificar).
- El preset de Electra One codifica un mapa parcial (~119 parámetros, índices virtuales); el Excel del hilo no se localizó.
- Fuentes directas: https://www.sysexdb.com/roland/system-8 (resumen: Roland no publica formato SysEx; patches por SD) y https://forum.electra.one/t/roland-system-8-owners-an-attempt-to-reverse-engineer-its-sysex/3308/3 (post #3 del hilo: primer mensaje analizado `F0 41 10 00 00 7E 12 70 00 02 00 00 0E F7`, hipótesis de los formatos `0x70` (dirección + dato) frente a `0x03` (dirección inicial + longitud + dato), y el método diferencial: cambiar un solo parámetro y comparar las comunicaciones, empezando por Cutoff y Resonance, que suelen ser adyacentes).
- Peticiones RQ1 (`0x11`): siempre 17 bytes; tras `0x11`, 4 bytes de dirección inicial + 4 bytes de longitud.
- 75 de los 189 parámetros tienen CC (Chart 1.02).

## Pasos

### Fase A — Extraer el mapa de la comunidad (sin Ghidra)

A1. Leer el hilo Electra One completo (todos los mensajes, del #1 al #22 y siguientes) y extraer el mapa tal como la comunidad lo construyó: índices virtuales, direcciones en bytes donde las haya, el Excel adjunto del post #22 y el preset `.epr` (app.electra.one). Producir la tabla de la comunidad y reconciliarla con los 189 parámetros de `PARAMETER_INVENTORY.md`, marcando qué cubre y qué deja fuera (parámetros sin encontrar, bloques virtuales sin nombre).
A2. Anotar las cuestiones abiertas del post #3 (longitud de dirección, formatos `0x70` frente a `0x03`) y cómo los mensajes posteriores las resolvieron.

### Fase B — VST y Ghidra

B1. Localizar el binario del VST (carpetas VST3 estándar o lista de plugins de Reaper; el VST funciona en Reaper).
B2. Primero, `vst3 inspect` con ABDAudioLab CLI sobre el VST: lista real de parámetros. Contrastar con los 189 del inventario y anotar diferencias (nombres, rangos, parámetros extra o ausentes).
B3. Análisis estático con Ghidra: buscar la construcción y el parseo de SysEx (bytes del model ID `00 00 7E`, comandos `0x11`/`0x12`, formatos `0x70`/`0x03`, rutina de checksum Roland, tablas de direcciones). Mapear parámetro → dirección de 4 bytes → codificación de valor (p. ej. 0..255 en dos nibbles MSB/LSB, según lo observado por la comunidad).
B4. Contrastar cada dirección encontrada con el inventario y con el hilo Electra One. Marcar cada parámetro: verificado (coincide con 2 fuentes independientes) o inferido (una sola fuente).
B5. Si el binario del VST NO contiene mapa SysEx (es un plugin; puede no implementar SysEx en absoluto), no inventar nada: entregar el informe negativo con la evidencia de la búsqueda (qué patrones se buscaron y dónde) y decir qué otra vía queda (hardware, capturas).

### Fase C — Firmware v1.32 (el hardware mismo)

C1. La actualización `D:\desarrollos\ABDSynths\_RESOURCES\roland\system-8\system8_sys_v132\SYSTEM8_UP.BIN` es un tar POSIX con 6 binarios: `p1y01_m0c0a_up.bin` (app principal, 2.939.664 B), `p1y01_p0m.bin` + `p1y01_p0s.bin` (modelo SYSTEM-8), `p1y01_pl1m.bin` + `p1y01_pl1s.bin` (plug-out 1), `p1y01_pl2m.bin` (plug-out 2). Extraer el tar y trabajar sobre las copias extraídas, sin modificar el .BIN original.
C2. Análisis estático con Ghidra del binario del modelo SYSTEM-8 (`p1y01_p0m.bin`): buscar la construcción y el parseo de SysEx (model ID `00 00 7E`, comandos `0x11`/`0x12`, formatos `0x70`/`0x03`, checksum Roland, tablas de direcciones) y el mapa parámetro → dirección de 4 bytes → codificación de valor. Es el objetivo principal: este código es el del hardware, no el del plugin.
C3. Contrastar con la Fase A (mapa de la comunidad) y la Fase B (VST). Cada dirección necesita 2 fuentes independientes para marcarse como verificada.

## Entregable

`D:\desarrollos\ABDSynths\ABDShared\Docs\projects\ABDRSYS8\SYSEX_MAP.md` con: tabla parámetro → dirección SysEx (4 bytes) → rango/codificación → estado de verificación → fuente (función/offset en Ghidra + contraste); lista de parámetros sin dirección; lista de direcciones sin parámetro identificado; notas de método. Y `COMMUNITY_MAP.md` (Fase A) con la tabla de la comunidad reconciliada con el inventario. La Fase C añade al mismo `SYSEX_MAP.md` las direcciones confirmadas desde el firmware, con su fuente (binario + función/offset), y un apartado de qué binarios se analizaron y cuáles quedan pendientes (plug-outs).

## Reglas

- Sala limpia: extraer solo el MAPA (direcciones y codificaciones). No copiar código, DSP, muestras ni presets de Roland. No redistribuir el binario del VST ni modificar la instalación.
- Todo lo no verificado se marca como tal (protocolo 13: verificado contra no verificado, siempre distinguidos).
- No tocar `ABDShared\Contracts\` salvo indicación expresa; el contrato lo completa Muse con este mapa.
