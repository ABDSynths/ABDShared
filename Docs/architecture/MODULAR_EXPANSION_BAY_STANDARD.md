# Estándar de Bahía de Expansión Modular Embebida (`ModularBay`, 8 Slots)

> **Tipo:** Estándar · **Alcance:** Suite ABDSynths (Standalone, VST3/CLAP/AU, WASM y `ABDMCX0X`) · **Estado:** Vigente (`2026-12-28`)

Arquitectura para dotar a cualquier sintetizador de la suite de una **barra colapsable encima del rack FX** con hasta **8 slots** de módulos de `ABDModular` (fijos, acotados por lista o catálogo completo), **sin duplicar código DSP ni interfaces**.

---

## 1. Principio SSOT (Cero Duplicación)

1. **DSP C++20 (mismo motor que `ABDModular`):**
   - Los sintetizadores que habiliten `modularBay` enlazan directamente `ABDAXModular_Core` (desde `ABDModular/DspSources.cmake`) mediante un adaptador ligero `ModularBayHost` en `ABDShared/Code/`.
   - **Prohibido** copiar ficheros `.h`/`.cpp` de módulos en repos individuales de sintetizadores.
2. **Interfaz WebUI (mismas carátulas y widgets):**
   - Promover el renderizador de carátulas (`autoFaceplate.mjs`, `autoFaceplateControls.{mjs,css}`, `autoFaceplateDiscrete.mjs`, `uiFaceplate.mjs`, `uiWidgets.mjs`) desde `ABDModular/WebUI/src/preview/` a `ABDShared/Components/ModularBay/`.
   - `ABDModular` reexportará esos ficheros desde `@abdsynths/shared`, de modo que una mejora en `UnitKit` / `Segmented` / `Toggle` o en una carátula se refleje a la vez en `ABDModular` y en todos los sintes con bahía modular.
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
- **Paraguas de 3 niveles (`basic` · `expanded` · `ports`):** los parámetros de `.module.json` admiten `"tier": "basic" | "expanded"`; `renderModularChassis` pinta `basic` y `ports` en la carátula y abre automáticamente el cajón `⚙` (*Ajuste fino*) para los parámetros `expanded`, igual que en `UnitKit v3` y `ABDMCX0X`.

---

## 3. Contrato de Manifiesto y Serialización en Presets

- **Manifiesto (`synth.manifest.json`):** bloque opcional `"modularBay": { "enabled": true, "maxSlots": 8, "slotPolicy": "curated", "allowedModules": [...] }`.
- **Presets / Estado DAW / `.abdbank`:** campo opcional `"modularBay": { "collapsed": true, "slots": [{ "slot": 0, "moduleId": "sys1m_vcf", "params": {...} }], "cables": [{ "from": "s0.out", "to": "bay.ext_in" }] }`, compatible con el esquema `.abdmod` y omitido por sintes sin bahía modular.

---

## 4. Fases de Implantación

1. **Fase 1 (UI SSOT — Completada):** promovidos `autoFaceplateControls.js`, `autoFaceplateDiscrete.js`, `uiWidgets.js`, `uiFaceplate.js`, `renderModularChassis.js` y `Assets/styles/components/modular-bay-controls.css` a `ABDShared/Components/ModularBay/` (`@abdsynths/shared/modular-bay`), con adaptadores finos en `ABDModular/WebUI/src/preview/`.
2. **Fase 2 (Host C++ RT-safe — Completada):** creados `ModularBayBus.h` (`BoundaryIn`/`BoundaryOut`, `ModularBayHost` sin heap en audio thread), `AbdmModularBayBackend.h` (adaptador directo sobre `GraphEngine` de `ABDAXModular_Core`) y `ModularBay.cmake` (`ABDShared::ModularBay`) en `ABDShared/Code/ModularBay/`.
3. **Fase 3 (Shell colapsable — Completada):** implementados `modularBayModel.js`, `modularBayBar.js` (`createModularBayBar` con barra colapsable de 8 slots, bus frontera fijo, cables SVG y matriz unificada) y `modular-bay-bar.css`, integrados encima de `fxHost` en `mountStandaloneSynthApp.js`.
4. **Fase 4 (Piloto — Completada):** activado `modularBay` en `ABDRSYS1M` (`synth.manifest.json` + `sys1mModularBay.js` con 10 módulos curados de `ABDModular` sin duplicación).
