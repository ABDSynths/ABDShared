# Brief de Investigación: ABDRSYS8 (Roland System-8)

> **Tipo:** Brief de investigación · **Alcance:** Futuro sinte `ABDRSYS8` (System-8) · **Estado:** NO EMPEZADO (`2026-12-28`), borrador pendiente de revisión

> **Nota sobre el nombre:** `ABDRSYS8` sigue la convención de
> `ABDRSYS1M`, pero es provisional: no existe repo, ni spec, ni
> código, ni capturas del System-8 en ningún sitio de la suite
> (verificado `2026-12-28`: `0` menciones a System-8 en
> `ABDShared`, `ABDRSYS1M` y `ABDAXModular`). El nombre se
> confirma cuando se abra el repo.

## 1. Estado y enfoque

No empezado. El System-8 será el siguiente sinte, basado
parcialmente en el System-1 (SYSTEM-1m), que ahora se está
dotando de más funciones modulares (módulos `sys1m_*` en
`ABDAXModular`). La estrategia es reutilizar el motor ACB
del SYSTEM-1m donde el System-8 lo comparte y modelar aparte
lo que el System-8 añade. Nada de este brief es un dato del
modelo: todo lo no medido está marcado pendiente de hardware.

## 2. Lo reutilizable del System-1 (verificado)

- **Oscilador, variación 1** (`Code/SynthEngines/Sys1m/Sys1mOscillator.h:2`):
  12 ondas ACB (6 estándar + 6 extendidas + divisor de sub),
  supersaw de 7 voces (`kNumSuperVoices = 7`), sync como fase
  esclava.
- **Filtro, variación SYSTEM-1**
  (`Code/DspCore/DspSys1mAcbFilter.h:2`): HPF de 1 polo
  (`6 dB/oct`) en serie + LPF ladder OTA de 4 polos ZDF/TPT
  con oversampling 2x (`-24/-12 dB`).
- **Leyes medidas** (`Code/SynthEngines/Sys1m/Sys1mCurves.h`):
  PWM, detune supersaw y mezcla calibrados con hardware a
  96 kHz. Precedente de método, no de datos del System-8.
- **Scatter** (`Code/SynthEngines/Sys1m/Sys1mScatter.h`):
  rebanador AIRA de 16 pasos sincronizado a tempo.
- **Catálogo FX** (`Docs/dsp/EFECTOS_CATALOGO_EMULACION.md`):
  56 tipos + motores extendidos `58..95`. Los tipos propios
  del System-8 necesitan mapeo tipo a tipo, no
  infraestructura nueva.
- **Módulos modulares** (`ABDAXModular/specs/modules/`):
  `sys1m_osc`, `sys1m_vcf`, `sys1m_lfo`, `sys1m_scatter`.
- **Estructura Dual-Host**: `ABDRSYS1M` enlaza
  `ABDShared::Sys1mSynth` como Thin-Shell y el motor es el
  slot 16 en `ABDMCX0X` (`kSys1mTypeIndex = 16`). El System-8
  seguirá el mismo patrón.

## 3. Lo que falta (plan de trabajo, todo pendiente de hardware)

1. **Datos del modelo (crítico, bloquea todo):** mapa de
   parámetros, direcciones SysEx DT1/RQ1, banco de fábrica y
   capturas a 96 kHz. Sin el mapa no se escribe el contrato
   (`<modelo>_parameter_spec.json` + `<modelo>.json`), que es
   el paso 1 del proceso. Ver
   `Docs/factory/13_NEW_MODEL_RESEARCH_PROTOCOL.md`.
2. **Filtro:** de las 8 variaciones de la especificación
   pública, cubiertas 2 (SYSTEM-1 y JUNO-106). Pendientes las
   restantes, entre ellas Side Band, JUPITER-8, formante y
   armónicos, y las pendientes de `-18 dB`. Cada una exige
   DSP nuevo + leyes medidas.
3. **Osciladores, variaciones 2-4:** Logic Operation, FM de 2
   y 5 operadores, FM+SYNC, Vowel y CB. Osciladores nuevos;
   el sync ya existe como fase esclava en `Sys1mOscillator.h`.
4. **LFO:** Dual LFO y Resonanced Pulse LFO. El LFO simple
   existente (`Code/SynthCore/LfoAnalog.h`) no los cubre.
5. **Secuenciador de notas:** el secuenciador documentado
   (`Docs/dsp/CONTROL_SEQUENCER_INTEGRATION_GUIDE.md`) es de
   modulación por pasos, no de notas. El de notas existe en
   `ABDMCX0X` pero no como bloque reutilizable documentado
   para un sinte dedicado. El arpegiador sí está cubierto
   (`Docs/dsp/ARPEGGIATORS_GUIDE.md`).
6. **Vocoder:** sin bloque reutilizable documentado en
   `ABDShared`. Existe un núcleo en `ABDMS2000`; su
   reutilización se decide en la fase de investigación.
7. **FX propios:** mapeo y verificación tipo a tipo sobre el
   catálogo existente.

## 4. Datos del modelo según la especificación pública (PENDIENTE DE CONTRASTE)

La siguiente lista procede de la especificación pública del
fabricante y está pendiente de contraste con el manual y el
hardware antes de fijar nada en el contrato. Ninguna cifra de
esta sección es un dato de la suite:

- 8 voces; 3 osciladores (OSC1/2 con variaciones 1-4,
  OSC3/sub senoidal/triangular); 8 variaciones de filtro;
  2 envolventes ADSR; LFO con 3 variaciones.
- FX (distorsiones, delay/chorus, reverb); secuenciador
  polifónico de 64 pasos con grabación por pasos y en tiempo
  real; arpegiador; chord memory; vocoder.
- 64 patches + 64 performances.

## 5. Orden de trabajo

1. Protocolo de investigación (`13_NEW_MODEL_RESEARCH_PROTOCOL.md`):
   manual, spec SysEx, campaña de captura.
2. Mapa de parámetros y contrato.
3. Curvas ACB de lo medido (filtro y osciladores nuevos).
4. Checklist 09 (`synth:new`): Voice Blueprint, panel
   UnitKit, WASM, baselines, certificación.
5. Dual-Host + slot en `ABDMCX0X` + publicación.

Regla: ningún trabajo DSP sobre un bloque no medido antes de
que exista su mapa de parámetros.

## 6. Referencias

- `Docs/factory/13_NEW_MODEL_RESEARCH_PROTOCOL.md` (paso 0)
- `Docs/dsp/ACB_MODELING_METHODOLOGY.md` (método ACB)
- `Docs/dsp/AUDIO_BASELINE_METHODOLOGY.md` (criterio A/B)
- `Code/SynthEngines/Sys1m/` (motor SYSTEM-1m, 20 ficheros)
- `Contracts/roland_system1m_parameter_spec.json` (71
  parámetros, 8 macros + XY; precedente de contrato)
- `Docs/integration/SYNTH_ENGINE_INTEGRATION_GUIDE.md`
  (Definition of Done de 10 pasos)
