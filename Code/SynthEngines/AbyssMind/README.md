# `ABDShared::AbyssMindSynth` — Motor DeepMind / AbyssMind Único

> **Estado:** Dueño canónico único (O2 — Bloque 5B).

## Comparación y decisión de consolidación

Antes de O2 el motor vivía dividido: `ABDEep/Source/{DSP,Core}` contenía el núcleo completo de 12 voces (`ABD::SynthEngine` / `ABD::SynthVoice`), 35 unidades FX hardware (`FXSlot`), matriz de 32 buses y el códec SysEx/registro, mientras `ABDShared/Code/SynthEngines/CMakeLists.txt` compilaba mediante un back-include (`../../../ABDEep/Source/DSP/...`) y definía `#define`s de compilación (`DEEP_TARGET_MODEL`, `EEP_MODE_ENHANCED`, `ABDEEP_FX_PROFILE`, `ABDEEP_NUM_VOICES`).

Con O2 todo el núcleo reside en `ABDShared/Code/SynthEngines/AbyssMind/` bajo el target único `ABDShared::AbyssMindSynth`, compartido por `ABDEep` (plugin y WASM) y `ABDMCX0X` (`AbyssMindSoundEngine` como adaptador `ISoundEngine`).

## Configuración runtime (`DeepMindEngineConfig`)

Los antiguos `#define`s silenciosos de compilación han sido sustituidos por `ABD::DeepMindEngineConfig` en `Core/DeepMindEngineConfig.h`:

- `model`: `Dm12Hardware` (1) o `AbyssMindPro` (2) — controla en runtime la disponibilidad de modelos VCF (Moog/Korg), LFO extendido y slots `8..31` de la matriz.
- `fxProfile`: `Bypass` (0), `ClassicLite` (1) o `FullRack` (2) — controla el perfil de efectos instanciables en `FXSlot`.
- `maxActiveVoices`: `1..12` — limita las voces activas en `VoiceAllocator` sin cambiar el tamaño estático del motor.

En `ABDEep/synth.manifest.json`, la sección `engine.options` documenta estos parámetros (`model`, `fxProfile`, `maxVoices`).
