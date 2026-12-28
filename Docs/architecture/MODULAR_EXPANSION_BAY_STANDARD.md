# Estándar de Bahía de Expansión Modular Embebida (`ModularBay`, 8 Slots)

> **Tipo:** Estándar · **Alcance:** Suite ABDSynths (Standalone, VST3/CLAP/AU, WASM y `ABDMCX0X`) · **Estado:** Vigente (`2026-12-28`)

Arquitectura para dotar a cualquier sintetizador de la suite de una **barra colapsable encima del rack FX** con hasta **8 slots** de módulos de `ABDModular` (fijos, acotados por lista o catálogo completo), **sin duplicar código DSP ni interfaces**.

---

## 0. Visión DRY: definir una vez, reutilizar en tres sistemas

Cada concepto (bloque, parámetro, puerto, carátula, módulo) se define **una sola vez** en `ABDShared` y se reutiliza en los tres sistemas:

- **El sinte:** su carátula (`UnitKit`, bloques) y su motor.
- **`ABDMCX0X`:** las partes (`parts`) del groovebox.
- **`ABDModular`:** los módulos (`.module.json`).

**Objetivo:** cuando todo esté adaptado, cualquier sintetizador de la suite debe poder montarse en `ABDModular` a partir de sus partes individuales (bloques + rutas *normalled* + bus frontera), sin reescribir nada.

**Piloto:** `ABDRSYS1M` (`BlockCatalog` SSOT + `modular:from-blocks` + `ModularBay`).

**Estado (2026-12-28):** el bucle aún no está cerrado. El generador existe y los 5 módulos `sys1m_*` existen en `ABDModular/specs/modules/`, pero no llevan marca de generados; el re-export desde `@abdsynths/shared/modular-bay` aún no está cableado en `ABDModular`; y las partes de `ABDMCX0X` aún no proceden de los `BlockCatalog`. Próximos pasos, en ese orden: cerrar el generador contra `ABDModular`, cablear el re-export, adoptar los catálogos en las partes de `ABDMCX0X`.

**Módulos `sys1m_*` previos (2026-12-28):** los 5 módulos `sys1m_*` de `ABDModular/specs/modules/` son anteriores a esta visión y se eliminarán, sustituyéndolos por los bloques individuales del catálogo: 7 u 8 módulos (las 7 secciones — LFO, OSC1, OSC2, MIXER, PITCH & VOICE, FILTER, AMP — más el scatter separado como módulo propio). El `sys1m_osc` actual fusiona OSC1 + OSC2 + sub + ring en un solo módulo; no hay módulo de mixer, ni de pitch/voz, ni envolventes sueltas. La paleta curada del manifiesto de `ABDRSYS1M` lista los 5 IDs antiguos y deberá actualizarse al hacer el cambio; el reemplazo debe salir del generador (`modular:from-blocks`), no escribirse a mano.

**Suprabloques (idea 2026-12-28, solo sinte y `ABDMCX0X`):** varios bloques bajo una única caja gráfica, con el estilo definido a nivel de suprabloque; no se proyectan a `ABDModular`. Definición en [05_INTERFACES_VISUALES_UNITKIT_V3.md](../factory/05_INTERFACES_VISUALES_UNITKIT_V3.md) §2 (Capa 2).

---

## 1. Principio SSOT (Cero Duplicación)

1. **DSP C++20 (mismo motor que `ABDModular`):**
   - Los sintetizadores que habiliten `modularBay` enlazan directamente `ABDAXModular_Core` (desde `ABDModular/DspSources.cmake`) mediante un adaptador ligero `ModularBayHost` en `ABDShared/Code/`.
   - **Prohibido** copiar ficheros `.h`/`.cpp` de módulos en repos individuales de sintetizadores.
2. **Interfaz WebUI (mismas carátulas y widgets `UnitKit`):**
   - `ABDShared/Components/ModularBay/` (`renderModularChassis.js`, `modularKitAdapter.js`, `uiFaceplate.js`, `uiWidgets.js`, `Assets/styles/components/modular-bay-controls.css`) unifica los 231 módulos declarativos (`!hasUi`) sobre **`mountKitSpecCell`** (`UnitKit` `Knob`, `Segmented` con `WAVEFORM_GLYPHS` y `Toggle`) y **`createBlockDrawer`** (botón SVG tune-sliders de 2 estados abriendo *Principales* con valor numérico + *Ajuste fino* sincronizados en vivo), puenteando tokens `--mod-*` ↔ `--color-*` para respetar todas las skins Eurorack.
   - `ABDModular` reexporta esos ficheros desde `@abdsynths/shared/modular-bay`, de modo que una mejora en `UnitKit` / `Segmented` / `Toggle` o en una carátula se refleje a la vez en `ABDModular` y en todos los sintes con bahía modular.
3. **Cables y Matriz unificados:**
   - Se reutilizan `PatchCableManager` (`Components/PatchCables/`) y `createSemiModularMatrixModal` (`unitKitPatchMatrixModal.js`).

---

## 2. Arquitectura Híbrida: Frontera Fija + Interior Dinámico

| Zona | Comportamiento | Razón técnica (RT-Audio y UX) |
|---|---|---|
| **Bus Frontera Sinte ↔ Bahía** | **Fijo y prealojado:** `AUDIO L/R`, `EXT IN`, `V/OCT`, `GATE`, `VEL`, `MOD`, `CV 1..4` | 0 asignaciones dinámicas en audio thread; los cables hacia el sinte nunca se rompen al cambiar el módulo de un slot |
| **8 Slots Modulares** | **Dinámicos por `.module.json`:** `mode: "fixed" \| "curated" \| "all"` | Cada slot instancia cualquier módulo de `ABDModular` con sus puertos propios |

### Vista Colapsada vs Descolapsada

- **Barra colapsada:** muestra únicamente la tira compacta del **Bus Frontera** y los cables entre el sintetizador y la bahía modular (sin cables rotos ni saltos de altura).
- **Barra descolapsada:** despliega los **8 slots** con sus carátulas completas (`autoFaceplate`), el cableado interno entre slots y sus conexiones hacia el Bus Frontera.
- **Matriz unificada:** `createSemiModularMatrixModal` (`unitKitPatchMatrixModal.js`, compartida por `ABDRSYS1M` y `ABDModular`) permite inspeccionar y conmutar en una sola vista tabular tanto los jacks propios del sinte como el Bus Frontera y los puertos activos de los 8 slots.
- **Paraguas de 3 niveles (`basic` · `expanded` · `ports`):** los parámetros de `.module.json` admiten `"tier": "basic" | "expanded"` y `"widget": "knob" | "segmented" | "toggle"`; `renderModularChassis` + `modularKitAdapter` pintan `basic` y `ports` en la carátula con `UnitKit` (`mountKitSpecCell`) y abren el cajón canónico `createBlockDrawer` (*Principales* + *Ajuste fino*) mediante el icono SVG de sliders de 2 estados, idéntico a `UnitKit v3` y `ABDMCX0X`.

---

## 3. Contrato de Manifiesto y Serialización en Presets

- **Manifiesto (`synth.manifest.json`):** bloque opcional `"modularBay": { "enabled": true, "maxSlots": 8, "slotPolicy": "curated", "allowedModules": [...] }`.
- **Presets / Estado DAW / `.abdbank`:** campo opcional `"modularBay": { "collapsed": true, "slots": [{ "slot": 0, "moduleId": "sys1m_vcf", "params": {...} }], "cables": [{ "from": "s0.out", "to": "bay.ext_in" }] }`, compatible con el esquema `.abdmod` y omitido por sintes sin bahía modular.

---

## 4. Fases de Implantación

1. **Fase 1 (UI SSOT — Completada):** promovidos `autoFaceplateControls.js`, `autoFaceplateDiscrete.js`, `uiWidgets.js`, `uiFaceplate.js`, `renderModularChassis.js` y `Assets/styles/components/modular-bay-controls.css` a `ABDShared/Components/ModularBay/` (`@abdsynths/shared/modular-bay`), con adaptadores finos en `ABDModular/WebUI/src/preview/`.
2. **Fase 2 (Host C++ RT-safe — Completada):** creados `ModularBayBus.h` (`BoundaryIn`/`BoundaryOut`, `ModularBayHost` sin heap en audio thread), `AbdmModularBayBackend.h` (adaptador directo sobre `GraphEngine` de `ABDAXModular_Core`) y `ModularBay.cmake` (`ABDShared::ModularBay`) en `ABDShared/Code/ModularBay/`.
3. **Fase 3 (Shell colapsable — Completada):** implementados `modularBayModel.js`, `modularBayBar.js` (`createModularBayBar` con barra colapsable de 8 slots, bus frontera fijo, cables SVG y matriz unificada) y `modular-bay-bar.css`, integrados encima de `fxHost` en `mountStandaloneSynthApp.js`.
4. **Fase 4 (Piloto — Completada):** activado `modularBay` en `ABDRSYS1M` (`synth.manifest.json` + `sys1mModularBay.js` con paleta curada complementaria y bloques derivados sin duplicación).

---

## 5. Derivación SSOT `BlockCatalog + CDD v2.0 → .module.json` (`modular:from-blocks`)

Para evitar mantener dos definiciones paralelas de un mismo módulo (una en `*Blocks.js` del sinte y otra en `ABDModular/specs/modules/*.module.json`):

- Los catálogos de bloques (`Components/SynthEngines/<modelo>/*BlockCatalog.js`, JS puro compatible con Vite y Node CLI) marcan con `scope: "synth_normalled"` los parámetros exclusivos del precableado interno del sinte completo (como envíos `lfo_*_depth` o selectores `jack_*_in`).
- **Exposición de los I/O por sistema (requisito 2026-12-28):** al definir un bloque — parámetros básicos, avanzados e I/O modulares — cada puerto declara explícitamente en qué sistemas se expone: el sinte (tira de jacks del tier `ports` de su carátula), `ABDMCX0X` (I/O de la parte en el groovebox) o solo `ABDModular` (puerto del módulo, sin presencia en el sinte ni en la parte). La declaración es por puerto, en el catálogo (campo de exposición, análogo a `scope` en parámetros), y admite uno o varios sistemas; un puerto sin declaración se considera interno (solo precableado *normalled*) y no se expone en ningún sistema. El generador `modular:from-blocks` respeta la declaración al proyectar: un puerto solo-modular no aparece en la tira del sinte ni en la parte de `ABDMCX0X`. Pendiente de implementar en el esquema del catálogo y en el generador.
- **`node Scripts/abd-tools.mjs modular:from-blocks --write | --check`** (`Scripts/factory/modular_from_blocks.mjs`) proyecta automáticamente esos bloques + `Contracts/*_parameter_spec.json` hacia `ABDModular/specs/modules/*.module.json` y `specs/docs/modules_help.json` (con anchura `rack.hp` autocalculada por `computeModuleHp`, heredando etiquetas, rangos, unidades, `choices` y `tier`), y `sync_wasm_tables.mjs` regenera `wasmSyncTables.mjs` desde `ModuleSpecs.gen.h`. En el piloto SYSTEM-1m genera los 8 módulos calibrados (`sys1m_{lfo,osc,mixer,pitch_env,vcf,env,vca,scatter}`) mientras los 3 efectos (`96..98`) viven en `fx_rack_io`.
- **Regla de paleta en `ModularBay`:** la lista curada y los slots iniciales de un sintetizador priorizan módulos **complementarios** que el instrumento no tiene de fábrica (p. ej. `turing_seq`, `wavefolder`, `sample_and_hold`, `bbd_delay_mn3207`, `phaser4`), dejando los bloques propios derivados del sinte como opción secundaria para expansiones de voz.
