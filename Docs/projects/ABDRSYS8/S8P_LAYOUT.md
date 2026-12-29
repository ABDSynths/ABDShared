# Estructura del banco de patches Roland System-8 (.s8p)

**Fichero:** `S8_V120_Pat.s8p` (1.078.928 bytes, banco de fábrica SYSTEM-8 For V120, 64 patches)
**Fecha de análisis:** 2026-12-28. **Método:** solo lectura y parseo con Python; no se ha ejecutado nada del fichero (son datos, no código).
**Tipo:** Referencia. **Alcance:** Formato de banco .s8p del Roland SYSTEM-8. **Estado:** BORRADOR de trabajo — todo lo afirmado como verificado lo está por el propio fichero; el resto son hipótesis marcadas con su confianza.

> Nota: el fichero `S8_V120_Pat.txt` (lista de 64 patches, nombres de 24 caracteres) **no estaba en la VM**; no se ha podido contrastar. Todos los nombres de este informe proceden de la tabla NAME (16 bytes por nombre) y del nombre embebido en cada registro (coinciden 64/64). La cuestión de los 24 caracteres queda abierta (ver §7).
> En la misma carpeta de la VM hay también `SYSTEM8_UP.BIN` (5.560.320 bytes, actualización de firmware), fuera del alcance de este análisis.

## 1. Layout del fichero (verificado)

```
0x000000  48 bytes   Cabecera de fichero
0x000030  32 bytes   Cabecera de sección NAME
0x000050  1024 bytes Datos NAME (64 nombres x 16 bytes)
0x000450  32 bytes   Cabecera de sección PLG
0x000470  2048 bytes Datos PLG (64 registros x 32 bytes)
0x000C70  32 bytes   Cabecera de sección PATs
0x000C90  1075712 bytes Datos PATs (64 registros x 16808 bytes)
0x1073F0  (fin, 1078928 bytes)
```

Ecuación verificada: `H + 64R = 3216 + 64 x 16808 = 1078928` (tamaño exacto del fichero).

### 1.1 Cabecera de fichero (48 bytes, offset 0)

| Offset | Bytes | Valor | Significado |
|---|---|---|---|
| 0 | 4 | `"S8P "` | Magic (verificado) |
| 4 | 4 | `00 00 00 00` | Reservado / 0 |
| 8 | 4 | `03 00 00 00` | u32 LE = 3 (hipótesis: número de secciones; hay exactamente 3: NAME, PLG, PATs) |
| 12 | 4 | `00 00 00 00` | Reservado / 0 |
| 16 | 16 | 16 x `0x20` | Campo de texto de 16 bytes, todo espacios (hipótesis: título del banco, vacío) |
| 32 | 8 | ceros | Reservado / 0 |
| 40 | 4 | `ff 35 a2 37` | u32 LE `0x37a235ff` — **sin identificar** (no es CRC32 de ninguna región probada) |
| 44 | 4 | `24 a1 ca 66` | u32 LE `0x66caa124` — **sin identificar** |

### 1.2 Cabecera de sección (32 bytes, igual en las 3 secciones)

| Offset | Bytes | Valor | Significado |
|---|---|---|---|
| +0 | 4 | ASCII | Tag de sección: `"NAME"`, `"PLG "`, `"PATs"` |
| +4 | 4 | `00 00 00 00` | Reservado / 0 |
| +8 | 4 | u32 LE | Tamaño de los datos de la sección |
| +12 | 4 | `00 00 00 00` | Reservado / 0 |
| +16 | 4 | u32 LE | Número de registros (64 en las 3 secciones) |
| +20 | 4 | u32 LE | Stride / tamaño de registro (16, 32, 16808) |
| +24 | 4 | u32 LE | **CRC32 (IEEE) de los datos de la sección** — verificado en las 3 secciones |
| +28 | 4 | u32 LE | **Sin identificar** (ver §1.3) |

Valores verificados:

| Sección | Tag | Tamaño | Count | Stride | CRC32 (campo +24) |
|---|---|---|---|---|---|
| NAME | `NAME` | 1024 | 64 | 16 | `0x5c8abf71` |
| PLG | `PLG ` | 2048 | 64 | 32 | `0xc4e01bc5` |
| PATs | `PATs` | 1075712 | 64 | 16808 | `0x7c7b59a6` |

### 1.3 El segundo u32 de cada cabecera: no identificado

El campo +28 de cada cabecera de sección (`NAME 0x8bd2c572`, `PLG 0x0824cab9`, `PATs 0x15029928`, cabecera de fichero `0x66caa124`) **no** es ninguno de los siguientes (todos comprobados y descartados): CRC32C (Castagnoli), FNV-1a 32, DJB2, SDBM, Adler32, suma de bytes, XOR de u32s, suma de u32s, CRC32 de la cabecera, CRC32 de tag+datos, CRC32 de los datos con bytes intercambiados por grupo de 4, CRC32 de los datos invertidos, CRC32 de cabecera (32 bytes, hash a cero) + datos. Hipótesis restantes (sin probar): otro polinomio CRC32 (Koys, Q), un hash propio de Roland, un ID aleatorio o un valor derivado de la fecha. No afecta al mapa de parámetros.

## 2. Sección NAME (verificado)

64 nombres de 16 bytes, ASCII, rellenados con espacios a la derecha. Orden A1..H8 (slot 0 = A1). Lista completa en el Apéndice A. Ejemplos: slot 0 `KY FM Chorus EP`, slot 1 `BR Runner Brass`, slot 62 `FX Sweeping SBF`, slot 63 `FX OiOie`.

## 3. Sección PLG (verificado)

64 registros idénticos de 32 bytes (un único valor distinto en los 64):

```
05 00 20 01 | 00 x12 | "SYSTEM-8" | 00 x8
```

- Bytes 16..23: `"SYSTEM-8"` (nombre del modelo / plug-out del slot).
- Bytes 2..3: `0x0120` LE = 288. Hipótesis (confianza media-baja): versión 1.20 del banco/firmware (el banco es "For_V120"). Confirmaría: comparar con un banco de otra versión y ver si cambia este campo.
- Byte 0: `0x05`. Significado desconocido (¿ID de modelo? ¿índice de slot?). Sin hipótesis con apoyo.
- El resto, ceros.

## 4. Sección PATs: estructura de un registro (16808 bytes)

Offsets relativos al inicio del registro (base `0xC90 + i*16808`). Los valores son **u32 little-endian** salvo donde se indica lo contrario. La entropía baja se explica por el propio formato: en el registro 0 solo el 7,5% de los bytes son distintos de cero (1257/16808); el resto es relleno a cero.

| Offset | Tamaño | Contenido |
|---|---|---|
| 0..207 | 208 B (52 u32) | **Bloque de parámetros A** (§4.1) |
| 208..239 | 32 B | Ceros, salvo w53 (byte 212): 0/1 |
| 240..247 | 8 B | w60: entero 45..190 (38 valores distintos); w61 = 1 constante |
| 248..255 | 8 B | Ceros |
| 256..271 | 16 B | **Nombre del patch** (verificado 64/64; §4.2) |
| 272..323 | 52 B | Ceros |
| 324..347 | 24 B | w81: 0/1; w82: 0..5; w83: 0..5; w86: 0/1/-1 |
| 348..411 | 64 B | Ceros |
| 412..515 | 104 B (26 u32) | **Bloque de parámetros B** (§4.3) |
| 516..1111 | 596 B | Ceros |
| 1112..1119 | 8 B | w278: entero 0..255; w279: **float32 0,0..~1,0** |
| 1120..1231 | 112 B | Ceros |
| 1232..1235 | 4 B | w308: entero 0..190 (24 valores distintos) |
| 1236..1471 | 236 B | Ceros |
| 1472..1475 | 4 B | w368: entero 600..1520, moda 1200 (54/64) |
| 1476..1711 | 236 B | Ceros |
| 1712..1747 | 36 B | Grupo w428..w436: w428 = 50 cte; w429 = tempo (hipótesis, §5.1); w430: 1..14; w431 = 255 cte; w433: 0/10; w434: 0/50/73; w435: 0/2/13 |
| 1748..1839 | 92 B | Ceros |
| 1840..1863 | 24 B | Grupo w460..w465: w460: 0/5/20; w461: 0/2; w462: 13/14; w464 = 64 cte; w465 = 128 cte |
| 1864..1967 | 104 B | Ceros |
| 1968..1995 | 28 B | Constantes [128, 230, 128, 2, 0, 64, 128] (w492..w498) |
| 1996..2107 | 112 B | Ceros |
| 2108..2139 | 32 B | Constantes [255, 0, 0, 255, 0, 64, 128, 0] (w527..w534) |
| 2140..2291 | 152 B | Ceros |
| 2292..2311 | 20 B | Grupo w573..w577: w573: 0/5/20; w574: 0/2/4/8/9; w575: 1..14; w576 = 10 cte; w577 = 255 cte |
| 2312..2419 | 108 B | Ceros |
| 2420..2491 | 72 B | **Lista de notas** w605..w622 (hipótesis: chord memory, §5.3) |
| 2492..2711 | 220 B | Ceros |
| 2712..2739 | 28 B | Grupo w678..w684: longitudes (hipótesis, §5.2) |
| 2740..2863 | 124 B | Ceros |
| 2864..16687 | 13824 B | **Secuenciador: 64 pasos x 216 bytes** (§6) |
| 16688..16807 | 120 B | Ceros (relleno final, verificado en los 64 registros) |

En la parte no-secuenciador (bytes 0..2863) hay 142 palabras u32 que varían o son distintas de cero; el resto son cero en los 64 registros. El mapa palabra a palabra está en el Apéndice B. En todo el registro hay 309 palabras constantes distintas de cero (la mayoría son los `36` por defecto del secuenciador y las constantes estructurales listadas arriba).

### 4.1 Bloque de parámetros A (bytes 0..207, w0..w51)

52 palabras u32; 51 varían entre patches, w51 = 11 constante. Los valores son mayoritariamente 0..255, con varios patrones reconocibles (verificado):

- Palabras con solo 6 valores 0..5 (enum de 6 opciones): w0, w7, w9, w12, w15. Candidatos naturales: parámetros choice de 6 opciones (OSC Wave, LFO Wave, Filter Type, Effects Type, etc. — ver §5.5).
- Palabras con 4..5 valores: w10 (1..4), w14 (0..4), w19 (0..7), w50 (0..2).
- Palabras de rango completo 0..255: w1, w2, w4, w8, w13, w20, w21, w22, w27, w29, w35, w37, w40, w42, w45, w47.
- Palabras centradas en 128 (rango restringido, nunca cerca de 0): w3 (93..208), w5 (11..138), w16 (104..158), w33 (41..255), w38 (48..255). Candidatos a parámetros bipolares o con rango limitado.
- Palabras 0/1 (booleanos): w6, w17, w18, w25, w49.
- w26: mínimo 11, máximo 255 (11 valores distintos).

Ejemplo (patch 0, `KY FM Chorus EP`): `[0, 127, 127, 128, 128, 128, 1, 0, 117, 3, 3, 0, 4, 54, 2, 3, 141, 0, 0, 0, 153, 70, 0, 0, 0, 1, 128, 0, 35, 228, 0, 0, 0, 128, 0, 192, 84, 182, 128, 0, 196, 0, 92, 68, 0, 98, 68, 83, 0, 0, 0, 11]`.

### 4.2 Nombre dentro del registro (bytes 256..271, verificado)

El nombre de 16 bytes está embebido en cada registro, **almacenado como 4 grupos de 4 bytes con el orden invertido** (equivalente a 4 u32 big-endian). Ejemplo, registro 0: bytes en fichero `46 20 59 4B 68 43 20 4D 73 75 72 6F 20 50 45 20` ("F YKhC Msuro PE "); invirtiendo cada grupo de 4 bytes: `KY FM Chorus EP `. Coincide con la tabla NAME en 64/64 registros. Esta es la única zona del registro con esa inversión de bytes; los parámetros son u32 little-endian normales.

### 4.3 Bloque de parámetros B (bytes 412..515, w103..w128)

26 palabras u32. Constantes: w103 = 128, w104 = 1, w105 = 1. El resto varía, con estos rasgos (verificado):

- w106: solo {0, 128, 255}; w108: {43, 255}; w111: 15 valores con moda 255; w115: {11, 18}; w116: 100..132.
- w127: entero 0..255 (39 valores distintos).
- w128: **float32 en [0,0 .. 0,999]** (63 valores distintos, 1 cero). Es el único float claro del bloque B. Identidad desconocida (hipótesis §5.4).

Ejemplo (patch 0): w103..w128 = `[128, 1, 1, 128, 0, 43, 0, 15, 255, 0, 0, 2, 11, 128, 2, 1, 125, 128, 0, 0, 5, 130, 2, 2, 157, 0.496]`.

## 5. Hipótesis sobre los grupos dispersos

### 5.1 w429 = Patch Tempo en BPM (confianza media-alta)

Valores en el banco: {0, 54, 79, 90, 100, 120, 125, 126, 140}; moda 120 en 47/64 patches. El Reference Manual (v1.30) dice: tempo del patch 40,0–300,0 BPM, almacenable por patch cuando "Patch Tempo" está en ON. El rango observado (54..140, sin contar 0) encaja en 40..300; 120 es un valor por defecto plausible; los 2 registros con 0 (patches 37 `BS FormantSteps` y 57 `SQ 1FingerArpg 1`) encajan con "Patch Tempo OFF" (el patch sigue el tempo del sistema). **Confirmaría:** fijar un tempo conocido (p. ej. 90 BPM) con Patch Tempo ON en hardware o VST, exportar el .s8p y comprobar que w429 = 90; o la salida de `vst3 inspect` (parámetro de tempo y su valor por defecto).

### 5.2 w678 / w680 = longitudes 16/32/64 (confianza media)

Solo toman {15, 31, 63} (= 2^4-1, 2^5-1, 2^6-1), y siempre w680 <= w678. Lectura: longitudes de patrón menos 1 (16, 32 o 64 pasos) para dos cosas distintas (p. ej. longitud del patrón del secuenciador y longitud de un segundo patrón / bucle / arpegio). La lectura simple ("último paso con nota") está **refutada**: el patch 34 (`BS Top Attack Bs`) tiene notas hasta el paso 63 pero w678 = 15; el patch 3 (`SQ Bassline 2018`) tiene 13 pasos activos con último en 15 y w678 = w680 = 15. Es decir, son ajustes, no valores derivados del contenido: el patrón puede guardar notas más allá de su longitud de reproducción. **Confirmaría:** cambiar la longitud del patrón en hardware/VST y ver qué palabra cambia; el manual (sección del secuenciador) para saber qué dos longitudes existen.

### 5.3 Lista de notas w605..w622 = chord memory (confianza media)

16 slots de notas (valores 48..78, `-1` = 0xFFFFFFFF = vacío). Cabecera w605 ∈ {0,1}, w606 ∈ {0,10}. Uso real: como mucho 7 notas (patch 1: 48, 60, 55, 58, 53, 67, 72); los slots w614..w622 son -1 en los 64 registros. El Reference Manual confirma que "Arpeggio, chord memory, and step sequencer settings/data are also saved within the patch data", y el System-8 tiene chord memory. La forma (notas + -1 = vacío) encaja con un acorde guardado. Alternativa: patrón de notas del arpegiador. **Confirmaría:** guardar un acorde conocido con chord memory y ver si aparece en w607..w622; o el mapa SysEx de Freebuff (si el chord memory tiene direcciones propias).

### 5.4 Parámetros float32 w128 y w279 (verificado el tipo, identidad desconocida)

- w128 (byte 512): float32, rango 0,0..0,999, 63 valores distintos, 1 cero. Ejemplos: patch 0 = 0,496; patch 1 = 0,145; patch 2 = 0,065.
- w279 (byte 1116): float32, rango ~0,0..0,9998, 53 valores distintos, 7 ceros. Va precedido de w278 (entero 0..255, 28 valores).
Son los únicos valores del registro que solo tienen sentido como float32 (como enteros serían ~10^9, sin patrón). Candidatos: parámetros normalizados 0..1 (nivel, cantidad de efecto, mezcla). **Confirmaría:** `vst3 inspect` (qué parámetros del VST son float 0..1 y con qué valores por defecto); el método diferencial (§7).

### 5.5 w368 = valor tipo tiempo, moda 1200 (confianza baja)

Entero, valores {600, 800, 970, 1000, 1040, 1200, 1220, 1240, 1300, 1520}; moda 1200 en 54/64. Magnitud compatible con milisegundos (tiempo de delay/reverb) o con mHz (1,2 Hz de LFO). Es independiente de w429 (p. ej. patch 5: tempo 120 pero w368 = 800; patch 20: tempo 120, w368 = 600). **Confirmaría:** `vst3 inspect` (buscar el parámetro cuyo rango/defecto encaje con 600..1520 y moda 1200).

### 5.6 Grupos paralelos w460..w462 y w573..w575 (sin hipótesis)

Dos grupos de 3 palabras con la misma forma: w460/w573 ∈ {0, 5, 20}, w461 ∈ {0, 2} frente a w574 ∈ {0, 2, 4, 8, 9}, w462 ∈ {13, 14} frente a w575 ∈ {1..14}. Separados por 452 bytes, con constantes propias (w464 = 64, w465 = 128; w576 = 10, w577 = 255). Podrían ser dos instancias de la misma estructura (dos partes upper/lower, dos slots de FX, arp + secuenciador). Sin evidencia para elegir. **Confirmaría:** el método diferencial sobre los ajustes de parte superior/inferior o de los dos bloques de efectos.

### 5.7 Asignación palabra → parámetro (bloques A y B)

Como clase, es **verificado** que los bloques A y B son parámetros (valores 0..255, enums 0..5, centrados en 128, booleanos 0/1 — los rangos del inventario). La asignación individual palabra → parámetro concreto (p. ej. "w1 = Cutoff") **no se puede hacer desde este fichero**: no hay nombres ni IDs de parámetro en el registro. Los 5 enums 0..5 del bloque A son los candidatos más acotados (parámetros choice de 6 opciones del inventario: OSC1/OSC2 Wave, LFO Wave, Filter Type, Effects Type, Delay/Chorus Type, Reverb Type, OSC3 Wave...). El conteo también orienta: el inventario tiene 189 parámetros menos 45 de System = 144 parámetros de patch; las palabras con pinta de parámetro en el registro (bloques A y B + grupos dispersos) son ~115-136 según se cuenten los grupos, del mismo orden — la diferencia puede ser parámetros empaquetados (bitfields como w678/w680) o parámetros que no se guardan por patch. **Confirmaría:** el método diferencial (§7), que es el paso que realmente cierra el mapa.

## 6. El secuenciador: 64 pasos x 216 bytes (verificado en lo estructural)

Región: bytes 2864..16687 del registro (13824 bytes = 64 x 216). Cada paso es una unidad de 216 bytes = 54 palabras u32; la mayor parte son ceros.

### 6.1 Layout dentro de un paso (offsets relativos al paso)

| Offset en el paso | Palabras | Contenido (verificado) |
|---|---|---|
| +0..+28 | w0..w7 | 8 slots de nota (MIDI 24..124) |
| +32..+60 | w8..w15 | 8 velocidades por nota (0..126) |
| +64..+92 | w16..w23 | 8 gates por nota (valores 4..82; moda 50) |
| +96..+124 | w24..w31 | 8 valores varios (ver §6.3) |
| +128..+136 | w32..w34 | Dispersos: w32 ∈ {0,1,2,105,255}, w33 ∈ {0,144}, w34 ∈ {0,33} |
| +156 | w39 | ∈ {0,1,3} |
| resto | w35..w38, w40..w53 (salvo w39) | Cero en los 64 registros |

### 6.2 Notas: 8 slots por paso, 36 = valor por defecto/vacío (confianza alta)

Evidencia cuantitativa (4096 slots por posición = 64 patches x 64 pasos):

| Slot | % con valor 36 | Rango observado | Valores distintos |
|---|---|---|---|
| 0 | 77,5% | 24..98 | 50 |
| 1 | 92,0% | 24..93 | 39 |
| 2 | 97,0% | 29..95 | 24 |
| 3 | 98,7% | 36..122 | 18 |
| 4 | 99,7% | 36..108 | 10 |
| 5 | 99,8% | 36..120 | 8 |
| 6 | 99,9% | 36..119 | 4 |
| 7 | ~100% | 36..124 | 3 |

El gradiente (el slot 0 casi siempre tiene nota, los slots altos casi nunca) es exactamente el de un acorde polifónico de hasta 8 notas por paso. Correlación nota↔velocidad (32768 pares slot/paso/patch): nota != 36 implica velocidad != 0 en el 100% de los casos (1452/1452); nota == 36 implica velocidad == 0 en el 99,7% (31231/31316). Las 85 excepciones (0,26%) se concentran en w8 (velocidad del slot 0 con slot 0 vacío) — posiblemente valores residuales o un papel de velocidad de paso para w8. La lectura alternativa (36 = nota C2 real sonando) es implausible: implicaría un drone de C2 en 7 voces en casi todos los pasos de casi todos los patches. Queda una ambigüedad residual: un C2 real (nota 36 intencionada) es indistinguible del vacío con solo este fichero; la confirmaría un experimento diferencial (grabar un C2 real frente a un paso vacío).

Ejemplo — patch 0 (`KY FM Chorus EP`), notas del slot 0, pasos 0..15: 64, 45, 57, 33, 60, 33, 64, 33, 69, 45, 57, 33, 60, 33, 64, 33 (melodía coherente, con repetición cada 16 pasos: los pasos 0..15 y 32..47 son idénticos; 16..31 y 48..63 varían ligeramente). 19 de los 64 patches tienen datos de secuenciador; 45 lo tienen vacío (solo valores por defecto 36/50/100).

### 6.3 Velocidades y gates (confianza alta / media-alta)

- **Velocidades (w8..w15):** alineadas 1:1 con los slots de nota (ver correlación en §6.2). Rango 0..126. En el patch 0, el único slot con nota tiene velocidad 100 en todos los pasos.
- **Gates (w16..w23):** 8 valores por paso, alineados con los slots; moda 50 en los 8 (el inventario fija "Seq Default Gate 50", lo que apoya la lectura); rango observado 4..82. En el patch 0 son 50 en los 8 slots de todos los pasos.
- **w24..w31:** sin identificar. Patrones: w24 ∈ {0,1,3,7,15} (pinta de bitmask); w25 ∈ {0,1,2,3,4,6,11,255}; w26 ∈ {0,255}; w27 ∈ {0,3,9,50,90,103,104}; w28 ∈ {0,61,96,103}; w29 ∈ {0,96}; w30 ∈ {0,90}; w31: 44 valores distintos. Candidatos: flags de tie (w24) y valores de motion/automatización de knobs (w27/w28/w30 están en rango 0..127). Confianza baja-media. Nota: el Reference Manual no usa el término "motion" (búsqueda sin resultados), así que la hipótesis de motion es débil; la de tie es más plausible para w24. Confirmaría: el método diferencial sobre tie y sobre la grabación de movimientos de knob.

## 7. Qué falta y pasos siguientes

1. **Método diferencial (mayor valor, lo cierra casi todo).** Es el método del post #3 de Electra One aplicado a ficheros: exportar el .s8p, cambiar UN solo parámetro en el hardware o en el VST, exportar de nuevo y comparar. Cada palabra que cambia queda identificada. Repetido para Cutoff, Resonance, Wave, Variation, Type, Tempo, etc., da el mapa palabra → parámetro de los bloques A y B, y resuelve w368, w429, w678/w680 y los grupos dispersos. Duda previa: comprobar si el VST exporta .s8p (el manual del VST menciona SEND/GET con el hardware; si el VST no exporta .s8p, el experimento necesita el hardware).
2. **Salida de `vst3 inspect` del VST de Steve.** Da la lista real de parámetros con rangos y valores por defecto: contrastar los rangos observados (enums 0..5, floats 0..1, tempo 40..300, moda 1200 en w368) y los valores por defecto (50 en gates, 100 en velocidades, 36 en notas, 120 en tempo).
3. **Mapa SysEx de Freebuff (SYSEX_MAP.md).** El orden de palabras del .s8p es el orden interno de parámetros del dispositivo; si el mapa SysEx da las direcciones DT1 (03 00 00 xx) en el mismo orden, ambas fuentes se alinean palabra a dirección y el contrato queda cerrado. En particular, las 2 direcciones conocidas (Cutoff 03 00 00 3A, Resonance 03 00 00 3B) deberían corresponder a dos palabras del bloque A/B cuyos valores sigan a Cutoff/Resonance entre patches.
4. **S8_V120_Pat.txt (nombres de 24 caracteres).** Localizarlo: si los nombres del .txt tienen 24 caracteres y el .s8p solo guarda 16, hay que entender dónde van los 8 restantes (¿truncados en el fichero? ¿el .txt añade un prefijo/sufijo?). Sin el .txt, queda como pregunta abierta.
5. **SYSTEM8_UP.BIN (firmware, 5.560.320 bytes).** Fuera de alcance aquí; es la vía para Freebuff/Ghidra si hace falta: el firmware contiene casi seguro la tabla de parámetros y las cadenas que fijarían el mapa.
6. **Lo que el .s8p NO puede dar:** direcciones SysEx, CCs ni nombres de parámetro. No sustituye al mapa SysEx; lo complementa (valores, rangos, valores por defecto y orden interno).

## Apéndice A. Los 64 nombres (tabla NAME)

| Slot | Nombre | Slot | Nombre | Slot | Nombre | Slot | Nombre |
|---|---|---|---|---|---|---|---|
| 0 | KY FM Chorus EP | 16 | SY Shooter | 32 | BS Jazz FM | 48 | PL Future Trance |
| 1 | BR Runner Brass | 17 | SY Grimer | 33 | BS Sub FM Bass | 49 | PL FM Pluck |
| 2 | LD Talkin'Box | 18 | SY 90's TechStab | 34 | BS Top Attack Bs | 50 | PL Tech Pluck |
| 3 | SQ Bassline 2018 | 19 | SY Hybrid Sweep | 35 | BS Intro Bass | 51 | BL Bell Synth |
| 4 | PD Slow-mo Pad | 20 | SY New Jupiter | 36 | BS Organ Bs 2018 | 52 | BL FM Bell 1 |
| 5 | BL Hang Dream | 21 | SY Dreaming | 37 | BS FormantSteps | 53 | BL FM Bell 2 |
| 6 | LD Wizard Lead | 22 | SY Formant u-i-a | 38 | BS Robot Wobble | 54 | SQ Hybrid Arpg |
| 7 | FX Chaotic SBF | 23 | SY Klanger | 39 | BS FM LFO Wobble | 55 | SQ Distant World |
| 8 | KY Legend FM EP | 24 | PD After Life | 40 | LD Funky Analog | 56 | SQ Pluck Seq |
| 9 | KY Piano Age | 25 | PD Floating Sea | 41 | LD Harmonic Res. | 57 | SQ 1FingerArpg 1 |
| 10 | KY Piano Glow | 26 | PD Juno Warmer | 42 | LD Solo Sync FM | 58 | SQ 1FingerArpg 2 |
| 11 | KY Ethereal EP | 27 | PD Fat 80 Pad | 43 | LD Digi Growl | 59 | SQ SBF Sequence |
| 12 | KY Steel Pan | 28 | PD Crumblin'Pad | 44 | LD HarmonicSteps | 60 | FX FM Drone Boy |
| 13 | KY Porcelain | 29 | PD Pumpin'Pad | 45 | LD Distress | 61 | FX Scaring Night |
| 14 | KY Talkin' Clavi | 30 | PD Metallic SBF | 46 | LD TropicalFlute | 62 | FX Sweeping SBF |
| 15 | KY FM Drawbars | 31 | PD Metallic Pad | 47 | PL Syn-Harp | 63 | FX OiOie |

## Apéndice B. Mapa de palabras, bytes 0..2863 (w = índice u32 en el registro)

"distintos" = valores distintos entre los 64 patches. Las palabras no listadas son cero en los 64 registros. w64..w67 son el nombre (no valores numéricos).

| w | byte | distintos | min | max | valor patch 0 |
|---|---|---|---|---|---|
| 0 | 0 | 6 | 0 | 5 | 0 |
| 1 | 4 | 18 | 0 | 255 | 127 |
| 2 | 8 | 50 | 0 | 255 | 127 |
| 3 | 12 | 18 | 93 | 208 | 128 |
| 4 | 16 | 21 | 0 | 255 | 128 |
| 5 | 20 | 10 | 11 | 138 | 128 |
| 6 | 24 | 2 | 0 | 1 | 1 |
| 7 | 28 | 6 | 0 | 5 | 0 |
| 8 | 32 | 38 | 0 | 255 | 117 |
| 9 | 36 | 6 | 0 | 5 | 3 |
| 10 | 40 | 4 | 1 | 4 | 3 |
| 11 | 44 | 6 | 0 | 18 | 0 |
| 12 | 48 | 6 | 0 | 5 | 4 |
| 13 | 52 | 41 | 0 | 255 | 54 |
| 14 | 56 | 5 | 0 | 4 | 2 |
| 15 | 60 | 6 | 0 | 5 | 3 |
| 16 | 64 | 24 | 104 | 158 | 141 |
| 17 | 68 | 2 | 0 | 1 | 0 |
| 18 | 72 | 2 | 0 | 1 | 0 |
| 19 | 76 | 3 | 0 | 7 | 0 |
| 20 | 80 | 44 | 0 | 255 | 153 |
| 21 | 84 | 44 | 0 | 255 | 70 |
| 22 | 88 | 32 | 0 | 255 | 0 |
| 23 | 92 | 16 | 0 | 123 | 0 |
| 25 | 100 | 2 | 0 | 1 | 1 |
| 26 | 104 | 11 | 11 | 255 | 128 |
| 27 | 108 | 11 | 0 | 255 | 0 |
| 28 | 112 | 21 | 0 | 255 | 35 |
| 29 | 116 | 39 | 0 | 255 | 228 |
| 31 | 124 | 21 | 0 | 255 | 0 |
| 32 | 128 | 16 | 0 | 145 | 0 |
| 33 | 132 | 23 | 41 | 255 | 128 |
| 34 | 136 | 20 | 0 | 223 | 0 |
| 35 | 140 | 44 | 0 | 255 | 192 |
| 36 | 144 | 26 | 0 | 180 | 84 |
| 37 | 148 | 38 | 0 | 245 | 182 |
| 38 | 152 | 13 | 48 | 255 | 128 |
| 39 | 156 | 15 | 0 | 168 | 0 |
| 40 | 160 | 33 | 0 | 255 | 196 |
| 41 | 164 | 15 | 0 | 255 | 0 |
| 42 | 168 | 50 | 0 | 255 | 92 |
| 43 | 172 | 15 | 0 | 255 | 68 |
| 44 | 176 | 13 | 0 | 153 | 0 |
| 45 | 180 | 41 | 0 | 255 | 98 |
| 46 | 184 | 44 | 0 | 194 | 68 |
| 47 | 188 | 45 | 0 | 255 | 83 |
| 48 | 192 | 11 | 0 | 92 | 0 |
| 49 | 196 | 2 | 0 | 1 | 0 |
| 50 | 200 | 3 | 0 | 2 | 0 |
| 51 | 204 | 1 | 11 | 11 | 11 |
| 53 | 212 | 2 | 0 | 1 | 0 |
| 60 | 240 | 38 | 45 | 190 | 120 |
| 61 | 244 | 1 | 1 | 1 | 1 |
| 64 | 256 | 51 | nombre | nombre | "KY F" |
| 65 | 260 | 55 | nombre | nombre | "M Ch" |
| 66 | 264 | 59 | nombre | nombre | "orus" |
| 67 | 268 | 43 | nombre | nombre | " EP " |
| 81 | 324 | 2 | 0 | 1 | 0 |
| 82 | 328 | 6 | 0 | 5 | 4 |
| 83 | 332 | 4 | 0 | 5 | 2 |
| 86 | 344 | 3 | 0 | -1 | 0 |
| 103 | 412 | 1 | 128 | 128 | 128 |
| 104 | 416 | 1 | 1 | 1 | 1 |
| 105 | 420 | 1 | 1 | 1 | 1 |
| 106 | 424 | 3 | 0 | 255 | 128 |
| 108 | 432 | 2 | 43 | 255 | 43 |
| 109 | 436 | 10 | 0 | 255 | 0 |
| 110 | 440 | 28 | 0 | 255 | 15 |
| 111 | 444 | 15 | 0 | 255 | 255 |
| 112 | 448 | 3 | 0 | 2 | 0 |
| 113 | 452 | 2 | 0 | 1 | 0 |
| 114 | 456 | 4 | 0 | 3 | 2 |
| 115 | 460 | 2 | 11 | 18 | 11 |
| 116 | 464 | 12 | 100 | 132 | 128 |
| 117 | 468 | 4 | 0 | 3 | 2 |
| 118 | 472 | 5 | 1 | 5 | 1 |
| 119 | 476 | 17 | 0 | 255 | 125 |
| 120 | 480 | 11 | 0 | 255 | 128 |
| 121 | 484 | 8 | 0 | 7 | 0 |
| 122 | 488 | 5 | 0 | 5 | 0 |
| 123 | 492 | 6 | 0 | 5 | 5 |
| 124 | 496 | 27 | 0 | 255 | 130 |
| 125 | 500 | 5 | 0 | 5 | 2 |
| 126 | 504 | 6 | 0 | 5 | 2 |
| 127 | 508 | 39 | 0 | 255 | 157 |
| 128 | 512 | 63 | float 0,0 | float 0,999 | 0,496 |
| 278 | 1112 | 28 | 0 | 255 | 159 |
| 279 | 1116 | 53 | float 0,0 | float 0,9998 | 0,893 |
| 308 | 1232 | 24 | 0 | 190 | 190 |
| 368 | 1472 | 10 | 600 | 1520 | 1200 |
| 428 | 1712 | 1 | 50 | 50 | 50 |
| 429 | 1716 | 9 | 0 | 140 | 120 |
| 430 | 1720 | 7 | 1 | 14 | 7 |
| 431 | 1724 | 1 | 255 | 255 | 255 |
| 433 | 1732 | 2 | 0 | 10 | 0 |
| 434 | 1736 | 3 | 0 | 73 | 0 |
| 435 | 1740 | 3 | 0 | 13 | 13 |
| 460 | 1840 | 3 | 0 | 20 | 20 |
| 461 | 1844 | 2 | 0 | 2 | 2 |
| 462 | 1848 | 2 | 13 | 14 | 13 |
| 464 | 1856 | 1 | 64 | 64 | 64 |
| 465 | 1860 | 1 | 128 | 128 | 128 |
| 492 | 1968 | 1 | 128 | 128 | 128 |
| 493 | 1972 | 1 | 230 | 230 | 230 |
| 494 | 1976 | 1 | 128 | 128 | 128 |
| 495 | 1980 | 1 | 2 | 2 | 2 |
| 497 | 1988 | 1 | 64 | 64 | 64 |
| 498 | 1992 | 1 | 128 | 128 | 128 |
| 527 | 2108 | 1 | 255 | 255 | 255 |
| 530 | 2120 | 1 | 255 | 255 | 255 |
| 532 | 2128 | 1 | 64 | 64 | 64 |
| 533 | 2132 | 1 | 128 | 128 | 128 |
| 573 | 2292 | 3 | 0 | 20 | 20 |
| 574 | 2296 | 5 | 0 | 9 | 2 |
| 575 | 2300 | 8 | 1 | 14 | 11 |
| 576 | 2304 | 1 | 10 | 10 | 10 |
| 577 | 2308 | 1 | 255 | 255 | 255 |
| 605 | 2420 | 2 | 0 | 1 | 0 |
| 606 | 2424 | 2 | 0 | 10 | 10 |
| 607 | 2428 | 2 | 48 | 60 | 60 |
| 608 | 2432 | 3 | 60 | 70 | 67 |
| 609 | 2436 | 5 | 55 | 74 | 72 |
| 610 | 2440 | 4 | 58 | -1 | -1 |
| 611 | 2444 | 2 | 53 | -1 | -1 |
| 612 | 2448 | 2 | 67 | -1 | -1 |
| 613 | 2452 | 2 | 72 | -1 | -1 |
| 614..622 | 2456..2488 | 1 | -1 | -1 | -1 |
| 678 | 2712 | 3 | 15 | 63 | 63 |
| 679 | 2716 | 3 | 0 | 48 | 0 |
| 680 | 2720 | 3 | 15 | 63 | 63 |
| 681 | 2724 | 2 | 0 | 1 | 1 |
| 682 | 2728 | 2 | 0 | 2 | 0 |
| 683 | 2732 | 4 | 21 | 247 | 178 |
| 684 | 2736 | 5 | 128 | 172 | 128 |

## Apéndice C. Mapa de offsets dentro de un paso del secuenciador

Valores distintos sobre 64 patches x 64 pasos = 4096 pasos. Solo se listan los offsets con algún valor distinto de cero.

| Offset en el paso | Palabra | Valores distintos | Rango / valores | Lectura |
|---|---|---|---|---|
| +0 | w0 | 50 | 24..98 | Nota slot 0 |
| +4 | w1 | 39 | 24..93 | Nota slot 1 |
| +8 | w2 | 24 | 29..95 | Nota slot 2 |
| +12 | w3 | 18 | 36..122 | Nota slot 3 |
| +16 | w4 | 10 | 36..108 | Nota slot 4 |
| +20 | w5 | 8 | 36..120 | Nota slot 5 |
| +24 | w6 | 4 | {36, 60, 105, 119} | Nota slot 6 |
| +28 | w7 | 3 | {36, 110, 124} | Nota slot 7 |
| +32 | w8 | 74 | 0..126 | Velocidad slot 0 |
| +36 | w9 | 49 | 0..~126 | Velocidad slot 1 |
| +40 | w10 | 39 | 0..~126 | Velocidad slot 2 |
| +44 | w11 | 7 | {0, 80, 87, 100, 114, 116, 117} | Velocidad slot 3 |
| +48 | w12 | 3 | {0, 71, 100} | Velocidad slot 4 |
| +52 | w13 | 2 | {0, 100} | Velocidad slot 5 |
| +56 | w14 | 2 | {0, 100} | Velocidad slot 6 |
| +60 | w15 | 2 | {0, 100} | Velocidad slot 7 |
| +64 | w16 | 48 | 4..82 | Gate slot 0 |
| +68 | w17 | 40 | 4..82 | Gate slot 1 |
| +72 | w18 | 26 | 9..82 | Gate slot 2 |
| +76 | w19 | 8 | {7, 21, 45, 49, 50, 80, 81, 82} | Gate slot 3 |
| +80 | w20 | 4 | {13, 45, 49, 50} | Gate slot 4 |
| +84 | w21 | 4 | {13, 45, 49, 50} | Gate slot 5 |
| +88 | w22 | 3 | {45, 49, 50} | Gate slot 6 |
| +92 | w23 | 3 | {45, 49, 50} | Gate slot 7 |
| +96 | w24 | 5 | {0, 1, 3, 7, 15} | Sin identificar (bitmask) |
| +100 | w25 | 8 | {0, 1, 2, 3, 4, 6, 11, 255} | Sin identificar |
| +104 | w26 | 2 | {0, 255} | Sin identificar |
| +108 | w27 | 7 | {0, 3, 9, 50, 90, 103, 104} | Sin identificar |
| +112 | w28 | 4 | {0, 61, 96, 103} | Sin identificar |
| +116 | w29 | 2 | {0, 96} | Sin identificar |
| +120 | w30 | 2 | {0, 90} | Sin identificar |
| +124 | w31 | 44 | 0..~127 | Sin identificar |
| +128 | w32 | 5 | {0, 1, 2, 105, 255} | Sin identificar |
| +132 | w33 | 2 | {0, 144} | Sin identificar |
| +136 | w34 | 2 | {0, 33} | Sin identificar |
| +156 | w39 | 3 | {0, 1, 3} | Sin identificar |
