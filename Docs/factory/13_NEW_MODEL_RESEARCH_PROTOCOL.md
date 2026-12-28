# Protocolo de Investigación de un Modelo Nuevo (hardware -> spec)

> **Tipo:** Protocolo de investigación · **Alcance:** Nuevo modelo hardware antes del checklist 09 · **Estado:** Borrador (`2026-12-28`), pendiente de revisión

## 1. Objetivo y posición

Este protocolo es el paso 0, previo al checklist de creación
(`Docs/factory/09_CHECKLIST_CREACION_Y_MIGRACION_ZERO_JUCE.md`).
Su salida es la spec del modelo: mapa de parámetros, spec
SysEx, capturas, curvas y contrato. Sin esta salida no hay
nada que ensamblar: el checklist 09 empieza con el contrato
ya escrito.

Regla central: **el mapa de parámetros es el paso 1 y bloquea
el contrato**. Sin mapa no se escribe
`Contracts/<modelo>_parameter_spec.json`, y sin ese contrato
no hay `synth:new`, ni `Voice Blueprint`, ni baseline.

## 2. Paso 1 - Manual y SysEx oficial

Conseguir el manual oficial y la documentación SysEx del
fabricante (o, en su defecto, la mejor documentación pública
disponible). Registrar cada fuente con versión y fecha. Si el
fabricante no publica la spec SysEx, se reconstruye a partir
de dumps reales y se marca como tal en cada afirmación: lo
verificado contra dump y lo no verificado se distinguen
siempre.

## 3. Paso 2 - Spec SysEx del modelo

Escribir `Docs/specs/hardware/<MODELO>_SYSEX_SPEC.md` con
direcciones DT1/RQ1, mapa de parámetros, tabla de CC/NRPN y
estructura de presets y bancos.

Plantilla:
`Docs/specs/hardware/PRO-800_SYSEX_SPEC.md` (565 líneas).
Sus afirmaciones verificadas están contrastadas contra
fuentes independientes: documento oficial de estructura de
presets de Behringer, probe de hardware de samstaton, notas
extendidas de Defros contra firmware 1.4.6 y herramienta
llamamusic; la tabla de CC se cruzó además con
pencilresearch/midi. Lo no verificado localmente se indica
expresamente en el propio documento.

Precedentes en el árbol:
`Docs/specs/hardware/JUNO-106_SYSEX_SPEC.md` y
`Docs/specs/hardware/ROLAND_AIRA_MODULAR_SYSEX_SPEC.md`.

## 4. Paso 3 - Campaña de captura con ABDAudioLab

Capturar según
`Docs/projects/ABDAudioLab/HARDWARE_CAPTURE_AND_EXCITATION_PROTOCOLS.md`
(48 líneas):

- Control MIDI CC genérico (canal 1-16, valores normalizados
  `[0.0, 1.0]` traducidos por el `ParameterSpec` a `[0, 127]`).
- Operador manual para módulos sin interfaz digital (aviso en
  UI/CLI, espera con timeout fuera del hilo de audio, nunca
  busy-wait en RT).
- Respaldo por audio FSK para transferencia de parches por
  audio analógico (tramas pre-renderizadas fuera del hilo de
  audio).
- Secuencias de excitación digital con reseteo determinista
  entre ensayos (`CC 123` -> `CC 121` -> `CC 120` + espera de
  desvanecimiento) y pacing UART DIN-5 (`31.25 kbaud`,
  unos `320 µs/byte`, respetar `settlingTimeMs` del contrato).

El corpus (WAV 96 kHz y JSON de análisis) vive fuera de Git
en `<SuiteWorkspaceRoot>/_captures/<Modelo>/` (§5 del
protocolo). Dentro del repo solo van informes resumidos,
scripts `< 300` líneas y `Tests/fixtures/golden_audio.json`
(`< 50 KB`).

## 5. Paso 4 - Derivar curvas con el método KR106 como ejemplo

`Docs/projects/ABDJUNiO601/ANALOG_MODELING_RESEARCH_KR106.md`
(938 líneas) es el único ejemplo trabajado completo: §1
hallazgos DSP y fórmulas, §4 inversión de SysEx, §5
preservación de calibración y §6 fórmulas y trucos. Su
cabecera advierte que no está verificado contra hardware en
esa revisión: tómese como método, no como resultado.

Método: por cada bloque (oscilador, filtro, envolventes,
efectos), medir la respuesta del hardware en puntos
representativos, ajustar una ley, y registrarla con su
medida (ver `Docs/dsp/ACB_MODELING_METHODOLOGY.md` §2.2).
Una ley sin medida no entra en el contrato.

## 6. Paso 5 - Validar A/B

Comparar el render del motor contra las capturas del
hardware en los mismos puntos (mismas notas, mismos
parámetros, mismo guion). Criterio de aceptación: las
baselines doradas (`Docs/dsp/AUDIO_BASELINE_METHODOLOGY.md`).
Una ley sin comprobación A/B queda marcada pendiente en la
spec; no se da por buena por sonar parecida.

## 7. Paso 6 - Escribir el contrato y entregar al checklist 09

1. `Contracts/<modelo>_parameter_spec.json` (CDD v2.0) y
   `Contracts/<modelo>.json`, validados por esquema y con
   `registry/cli.mjs --check`.
2. Registro en `Contracts/parameterSpecCatalog.js`.
3. Presets de fábrica (sin banco PCM cargado, cada preset
   debe variar parámetros reales audibles).
4. Baselines capturadas con `audio:baseline --capture`.
5. Entrega al checklist 09 (`synth:new`).

## 8. Checklist de salida de la fase de investigación

- [ ] Manual y SysEx oficial registrados (versión y fecha).
- [ ] Spec SysEx escrita con lo verificado y lo no verificado
      distinguidos.
- [ ] Campaña de captura completa en `_captures/<Modelo>/`.
- [ ] Curvas derivadas, cada una con su medida.
- [ ] Validación A/B registrada; pendientes marcados.
- [ ] Contrato escrito y validado por esquema.
- [ ] Baselines capturadas.

## 9. Referencias

- `Docs/specs/hardware/PRO-800_SYSEX_SPEC.md` (plantilla)
- `Docs/specs/hardware/JUNO-106_SYSEX_SPEC.md`
- `Docs/specs/hardware/ROLAND_AIRA_MODULAR_SYSEX_SPEC.md`
- `Docs/projects/ABDAudioLab/HARDWARE_CAPTURE_AND_EXCITATION_PROTOCOLS.md`
  (capturas)
- `Docs/projects/ABDJUNiO601/ANALOG_MODELING_RESEARCH_KR106.md`
  (método)
- `Docs/dsp/ACB_MODELING_METHODOLOGY.md` (leyes ACB)
- `Docs/dsp/AUDIO_BASELINE_METHODOLOGY.md` (criterio A/B)
- `Docs/specs/COMMON_DATA_DICTIONARY_AND_INTEGRATION.md`
  (CDD v2.0)
- `Docs/factory/09_CHECKLIST_CREACION_Y_MIGRACION_ZERO_JUCE.md`
  (siguiente paso)
