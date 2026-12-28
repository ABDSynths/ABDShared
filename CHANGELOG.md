# Changelog — ABDShared

El formato sigue [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) y este repositorio emplea [Versionado Semántico](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-12-28

### Added
- Primer release versionado del núcleo compartido particionado (`O4` + Paso 2).
- Manifiesto de versiones [`Contracts/abdshared_versions.json`](Contracts/abdshared_versions.json) para los 5 targets paraguas (`abd-dsp-core`, `abd-synth-core`, `abd-effects`, `abd-plugin-wrapper`, `abd-banks`), los 18 módulos C++20 de `Code/` y los 12 módulos/paquetes de `Packages/`.
- `CHANGELOG.md` individual por módulo y gates de compatibilidad `workspace.abdSharedVersion` en `CMake`, `synth:sync-version`, `suite:audit` (`MAN-003`), `synth:certify` y CI.
