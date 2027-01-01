# Comparativa A/B — ABDOMtrx6k vs matrix-6000 (32 tomas de F5)

> **Tipo:** Comparativa A/B · **Alcance:** 8 parches complejos × 4 estímulos MIDI de `ABDOMtrx6k` frente a `matrix-6000` · **Estado:** Medido (`2027-01-01`)

> **Fecha:** 2027-01-01 · **DUT:** `ABDOMtrx6k.vst3` · **REF:** `ref_matrix6k_render.exe` (oráculo matrix-6000) · **Comparador:** `ABDAudioLab_Cli compare --align` (`AudioABComparator`) · **Manifiesto:** `_captures/ABDOMtrx6k/manifest.json` (32 jobs, ejecutado con `--manifest`, 0 errores).

8 parches limpios × 4 estímulos MIDI (`N1_Low` C2 vel 100 gate 1.5 s total 2.8 s; `N2_Mid` C3; `N3_High` C5; `N4_Chord` C3+E3+G3+B3 vel 75/90/105/115 gate 1.5 s total 3.0 s). Los deltas de banda y RMS son `DUT - REF` (dB). `esrDb` más negativo es mejor.

| Patch | Estimulo | ESR dB | Corr. espectral | Banda dominante | Δsub | Δlow | Δmid | Δhigh | Δair | ΔRMS dB | ΔCentroide Hz |
|---|---|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|
| P01_Brass_Poly | N1_Low | -2.86 | 0.9775 | air (-28.88 dB, 8000-20000 Hz) | 2.77 | 3.51 | -1.14 | -0.28 | -28.88 | 2.67 | -33.8 |
| P01_Brass_Poly | N2_Mid | -2.60 | 0.9829 | air (-4.60 dB, 8000-20000 Hz) | 2.88 | 2.73 | 0.05 | -1.14 | -4.60 | 2.41 | -92.8 |
| P01_Brass_Poly | N3_High | -3.98 | 0.9966 | sub (-24.81 dB, 20-120 Hz) | -24.81 | -0.12 | 1.77 | 0.21 | -1.77 | 1.61 | -181.2 |
| P01_Brass_Poly | N4_Chord | 1.24 | 0.9941 | sub (+3.15 dB, 20-120 Hz) | 3.15 | 2.44 | 0.45 | -2.36 | -0.09 | 1.85 | -125.2 |
| P02_Deep_Bass | N1_Low | 2.77 | 0.9767 | air (-48.26 dB, 8000-20000 Hz) | 1.33 | 3.33 | 3.00 | -12.60 | -48.26 | 1.92 | 10.9 |
| P02_Deep_Bass | N2_Mid | 1.75 | 0.9819 | air (-49.37 dB, 8000-20000 Hz) | -4.66 | -1.62 | 0.49 | -17.29 | -49.37 | -1.30 | 5.3 |
| P02_Deep_Bass | N3_High | 0.01 | 0.9635 | air (-57.87 dB, 8000-20000 Hz) | -56.27 | -44.68 | -4.04 | -10.12 | -57.87 | -14.52 | 387.7 |
| P02_Deep_Bass | N4_Chord | 1.71 | 0.9764 | air (-47.67 dB, 8000-20000 Hz) | -11.04 | 0.05 | 6.08 | -9.71 | -47.67 | -0.65 | 32.6 |
| P03_Sync_Lead | N1_Low | -1.05 | 0.9830 | air (-9.51 dB, 8000-20000 Hz) | 1.22 | 1.22 | 0.14 | -1.20 | -9.51 | 0.94 | -65.8 |
| P03_Sync_Lead | N2_Mid | 1.32 | 0.9939 | sub (-21.25 dB, 20-120 Hz) | -21.25 | 1.09 | 1.06 | -3.01 | -0.81 | 0.95 | -126.5 |
| P03_Sync_Lead | N3_High | 3.13 | 0.9993 | sub (-16.26 dB, 20-120 Hz) | -16.26 | -6.44 | 1.21 | 1.13 | -0.01 | 1.18 | -130.0 |
| P03_Sync_Lead | N4_Chord | 2.54 | 0.9992 | sub (-14.21 dB, 20-120 Hz) | -14.21 | 1.31 | 1.14 | -1.26 | -1.58 | 0.97 | -167.5 |
| P04_VCF_FM_Bell | N1_Low | -14.00 | 0.9890 | air (-17.36 dB, 8000-20000 Hz) | 1.21 | 0.25 | -4.52 | 0.90 | -17.36 | 0.90 | -15.7 |
| P04_VCF_FM_Bell | N2_Mid | -14.97 | 0.9932 | air (-2.84 dB, 8000-20000 Hz) | 1.16 | 0.99 | -1.64 | 0.59 | -2.84 | 0.81 | -31.2 |
| P04_VCF_FM_Bell | N3_High | -12.12 | 0.9993 | sub (-11.19 dB, 20-120 Hz) | -11.19 | 2.74 | 0.80 | -2.24 | -0.02 | 0.71 | -79.3 |
| P04_VCF_FM_Bell | N4_Chord | -3.47 | 0.9992 | high (-6.36 dB, 2500-8000 Hz) | 0.78 | 1.08 | -0.58 | -6.36 | -1.23 | 0.90 | -35.4 |
| P05_PWM_Strings | N1_Low | 2.24 | 0.9927 | sub (+3.78 dB, 20-120 Hz) | 3.78 | 0.45 | 0.55 | -2.19 | -1.01 | 3.27 | -41.0 |
| P05_PWM_Strings | N2_Mid | 1.53 | 0.9963 | sub (+3.96 dB, 20-120 Hz) | 3.96 | 1.64 | 0.87 | -0.87 | -1.53 | 1.70 | -34.1 |
| P05_PWM_Strings | N3_High | 1.77 | 0.9973 | low (+3.18 dB, 120-400 Hz) | -1.29 | 3.18 | 1.27 | 1.53 | 1.32 | 1.29 | 18.2 |
| P05_PWM_Strings | N4_Chord | 1.67 | 0.9986 | sub (+3.82 dB, 20-120 Hz) | 3.82 | 0.67 | 1.52 | 0.01 | -1.67 | 0.84 | -7.9 |
| P06_SelfOsc_Zap | N1_Low | -3.10 | 0.9646 | air (-38.09 dB, 8000-20000 Hz) | -8.18 | -1.10 | -0.93 | -21.98 | -38.09 | -1.93 | -5.2 |
| P06_SelfOsc_Zap | N2_Mid | -3.10 | 0.9646 | air (-38.09 dB, 8000-20000 Hz) | -8.18 | -1.10 | -0.93 | -21.98 | -38.09 | -1.93 | -5.2 |
| P06_SelfOsc_Zap | N3_High | -3.10 | 0.9646 | air (-38.09 dB, 8000-20000 Hz) | -8.18 | -1.10 | -0.93 | -21.98 | -38.09 | -1.93 | -5.2 |
| P06_SelfOsc_Zap | N4_Chord | 0.79 | 0.9720 | air (-26.54 dB, 8000-20000 Hz) | -2.80 | 1.54 | 6.74 | 7.21 | -26.54 | 3.15 | 35.9 |
| P07_SampleHold_Seq | N1_Low | -14.61 | 0.9923 | high (+6.15 dB, 2500-8000 Hz) | 0.39 | 0.81 | -0.25 | 6.15 | -2.34 | 0.39 | -17.0 |
| P07_SampleHold_Seq | N2_Mid | -15.04 | 0.9945 | air (+6.62 dB, 8000-20000 Hz) | 0.48 | 0.56 | 0.41 | -1.00 | 6.62 | 0.43 | -37.6 |
| P07_SampleHold_Seq | N3_High | -8.44 | 0.9982 | sub (+7.91 dB, 20-120 Hz) | 7.91 | 6.61 | 0.56 | 0.50 | -1.37 | 0.48 | -74.7 |
| P07_SampleHold_Seq | N4_Chord | -3.32 | 0.9996 | air (+7.19 dB, 8000-20000 Hz) | 0.27 | 0.35 | 0.48 | -0.98 | 7.19 | 0.36 | -49.4 |
| P08_Ramp_Pad | N1_Low | -12.99 | 0.9787 | air (-19.38 dB, 8000-20000 Hz) | 1.80 | 1.44 | -0.31 | 0.91 | -19.38 | 1.54 | -22.8 |
| P08_Ramp_Pad | N2_Mid | -13.29 | 0.9860 | sub (+1.70 dB, 20-120 Hz) | 1.70 | 1.65 | 0.58 | -0.42 | -0.13 | 1.48 | -42.3 |
| P08_Ramp_Pad | N3_High | -7.89 | 0.9974 | sub (-9.19 dB, 20-120 Hz) | -9.19 | 3.47 | 1.61 | 0.69 | -1.50 | 1.50 | -114.4 |
| P08_Ramp_Pad | N4_Chord | -1.17 | 0.9967 | sub (+1.63 dB, 20-120 Hz) | 1.63 | 1.49 | 0.89 | -1.51 | 0.86 | 1.32 | -58.3 |

## Agregado por parche y ranking de prioridades

Prioridad calculada con la media de `1 - spectralCorrelation`, la media de `|Δ banda|` (5 bandas) y `|ΔRMS|`; mayor valor = mayor discrepancia y antes debe recalibrarse.

| Prioridad | Patch | Corr. media | |Δbanda| media dB | |ΔRMS| medio dB | ESR medio dB | Banda peor | Acción sugerida |
|---:|---|---:|---:|---:|---:|---|---|
| 1 | P02_Deep_Bass | 0.9746 | 19.47 | 4.60 | 1.56 | air | Artefacto del oráculo en N3 (61 Hz en Unison+porta, no se reproduce); residual ~-7.3 dB sobre 80 Hz en N3 y caída de agudos. |
| 2 | P06_SelfOsc_Zap | 0.9665 | 12.78 | 2.23 | -2.12 | air | Residuo en banda aire y nivel del acorde; la auto-oscilación ya sigue al oráculo. |
| 3 | P01_Brass_Poly | 0.9877 | 4.26 | 2.13 | -2.05 | air | Ajustar ataque/decay de Env1→VCF y nivel de saws desafinadas (brillo y cuerpo). |
| 4 | P03_Sync_Lead | 0.9939 | 4.25 | 1.01 | 1.48 | sub | Ajustar profundidad Sync y Env1→DCO2 Freq. |
| 5 | P08_Ramp_Pad | 0.9897 | 2.56 | 1.46 | -8.84 | air | Ajustar tasa de Ramps, mezcla y barrido de VCF. |
| 6 | P04_VCF_FM_Bell | 0.9952 | 2.92 | 0.83 | -11.14 | air | Residuo en banda aire y Δcentroide; el decaimiento de Env2/Env3 ya coincide. |
| 7 | P07_SampleHold_Seq | 0.9962 | 2.26 | 0.41 | -10.35 | air | Revisar LFO Sampled/Random (rate y amplitud) y ruteo a VCF/Shape. |
| 8 | P05_PWM_Strings | 0.9962 | 1.66 | 1.78 | 1.81 | sub | Revisar rango PWM por LFO y balance DCO1/DCO2. |

## Peores tomas individuales (top 10 por correlación espectral más baja)

| Puesto | Toma | Corr. espectral | ESR dB | ΔRMS dB | ΔCentroide Hz | Banda dominante |
|---:|---|---:|---:|---:|---:|---|
| 1 | P02_Deep_Bass N3_High | 0.9635 | 0.01 | -14.52 | 387.7 | air (-57.87 dB, 8000-20000 Hz) |
| 2 | P06_SelfOsc_Zap N1_Low | 0.9646 | -3.10 | -1.93 | -5.2 | air (-38.09 dB, 8000-20000 Hz) |
| 3 | P06_SelfOsc_Zap N2_Mid | 0.9646 | -3.10 | -1.93 | -5.2 | air (-38.09 dB, 8000-20000 Hz) |
| 4 | P06_SelfOsc_Zap N3_High | 0.9646 | -3.10 | -1.93 | -5.2 | air (-38.09 dB, 8000-20000 Hz) |
| 5 | P06_SelfOsc_Zap N4_Chord | 0.9720 | 0.79 | 3.15 | 35.9 | air (-26.54 dB, 8000-20000 Hz) |
| 6 | P02_Deep_Bass N4_Chord | 0.9764 | 1.71 | -0.65 | 32.6 | air (-47.67 dB, 8000-20000 Hz) |
| 7 | P02_Deep_Bass N1_Low | 0.9767 | 2.77 | 1.92 | 10.9 | air (-48.26 dB, 8000-20000 Hz) |
| 8 | P01_Brass_Poly N1_Low | 0.9775 | -2.86 | 2.67 | -33.8 | air (-28.88 dB, 8000-20000 Hz) |
| 9 | P08_Ramp_Pad N1_Low | 0.9787 | -12.99 | 1.54 | -22.8 | air (-19.38 dB, 8000-20000 Hz) |
| 10 | P02_Deep_Bass N2_Mid | 0.9819 | 1.75 | -1.30 | 5.3 | air (-49.37 dB, 8000-20000 Hz) |

## Notas de campaña

- El corpus completo (224 `.syx`, WAV REF/DUT, `results.json`, `manifest.json`, `ref_host/`) está en `D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\`, fuera de Git. No se copió código ni tablas GPL al repositorio.
- El `manifest.json` se validó con `ABDAudioLab_Cli --manifest manifest.json --allow-partial`: 32/32 jobs, 0 errores.
- Tras la recalibración se re-renderizaron las 12 tomas de F5 de P06/P02/P04 y las tomas de F0; el resto de filas de F5 proviene de `results.json`.
- Las tablas numéricas de F0–F4 están en `MEASUREMENTS_MATRIX6K.md`.
- **Artefacto del oráculo en Unison (P02):** con DCO1 en fuente de portamento y rate 0, el oráculo aplica un desplazamiento de paso de glide por voz que desborda; 2 de 6 voces no alcanzan la nota y quedan en el piso de frecuencia del oráculo (~61 Hz, con armónicos en 122/183/244 Hz). Aparece en las 4 tomas P02 (en N1/N2/N4 queda enmascarado) y desaparece con DCO1 en teclado o en modo poly/rotate. Decisión: no reproducirlo; es un defecto de implementación del oráculo, no una ley CEM3396. En P02 N3 explica la mayor parte del ΔRMS −14.5 dB: filtrando <80 Hz el ΔRMS queda en −7.3 dB.
