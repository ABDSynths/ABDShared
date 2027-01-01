# Comparativa A/B — ABDOMtrx6k vs matrix-6000 (32 tomas de F5)

> **Tipo:** Comparativa A/B · **Alcance:** 8 parches complejos × 4 estímulos MIDI de `ABDOMtrx6k` frente a `matrix-6000` · **Estado:** Medido (`2027-01-01`)

> **Fecha:** 2027-01-01 · **DUT:** `ABDOMtrx6k.vst3` · **REF:** `ref_matrix6k_render.exe` (oráculo matrix-6000) · **Comparador:** `ABDAudioLab_Cli compare --align` (`AudioABComparator`) · **Manifiesto:** `_captures/ABDOMtrx6k/manifest.json` (32 jobs, ejecutado con `--manifest`, 0 errores).

8 parches limpios × 4 estímulos MIDI (`N1_Low` C2 vel 100 gate 1.5 s total 2.8 s; `N2_Mid` C3; `N3_High` C5; `N4_Chord` C3+E3+G3+B3 vel 75/90/105/115 gate 1.5 s total 3.0 s). Los deltas de banda y RMS son `DUT - REF` (dB). `esrDb` más negativo es mejor.

| Patch | Estimulo | ESR dB | Corr. espectral | Banda dominante | Δsub | Δlow | Δmid | Δhigh | Δair | ΔRMS dB | ΔCentroide Hz |
|---|---|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|
| P01_Brass_Poly | N1_Low | -5.01 | 0.9732 | air (-32.99 dB, 8000-20000 Hz) | -2.50 | -1.50 | -3.22 | -3.85 | -32.99 | -2.37 | -9.1 |
| P01_Brass_Poly | N2_Mid | -4.32 | 0.9796 | air (-8.39 dB, 8000-20000 Hz) | -1.99 | -2.32 | -3.42 | -3.58 | -8.39 | -2.46 | -35.2 |
| P01_Brass_Poly | N3_High | -4.37 | 0.9940 | sub (-35.01 dB, 20-120 Hz) | -35.01 | -14.31 | -3.67 | -3.58 | -3.43 | -3.52 | 18.5 |
| P01_Brass_Poly | N4_Chord | -0.75 | 0.9926 | air (-4.05 dB, 8000-20000 Hz) | -1.98 | -2.88 | -3.92 | -2.64 | -4.05 | -3.10 | -29.2 |
| P02_Deep_Bass | N1_Low | -1.75 | 0.9958 | air (-39.02 dB, 8000-20000 Hz) | -13.04 | -4.68 | -13.07 | -25.83 | -39.02 | -9.51 | 53.2 |
| P02_Deep_Bass | N2_Mid | -2.07 | 0.9939 | air (-46.07 dB, 8000-20000 Hz) | -14.56 | -11.53 | -9.81 | -24.13 | -46.07 | -11.89 | 2.9 |
| P02_Deep_Bass | N3_High | -0.10 | 0.9922 | sub (-60.00 dB, 20-120 Hz) | -60.00 | -59.70 | -14.94 | -20.21 | -58.47 | -25.93 | 391.3 |
| P02_Deep_Bass | N4_Chord | -0.01 | 0.9970 | air (-27.87 dB, 8000-20000 Hz) | -14.50 | -2.78 | -1.44 | -15.76 | -27.87 | -3.46 | 31.0 |
| P03_Sync_Lead | N1_Low | 0.73 | 0.9929 | air (-10.91 dB, 8000-20000 Hz) | -3.18 | -2.91 | -2.86 | -1.80 | -10.91 | -2.94 | 37.5 |
| P03_Sync_Lead | N2_Mid | 1.16 | 0.9957 | sub (+9.23 dB, 20-120 Hz) | 9.23 | -2.43 | -3.79 | -1.23 | -2.88 | -2.97 | 71.8 |
| P03_Sync_Lead | N3_High | 1.43 | 0.9991 | air (-3.37 dB, 8000-20000 Hz) | 0.53 | 1.96 | -3.18 | -2.98 | -3.37 | -3.16 | 58.6 |
| P03_Sync_Lead | N4_Chord | 1.48 | 0.9989 | sub (+8.48 dB, 20-120 Hz) | 8.48 | -2.81 | -3.29 | -2.12 | -1.52 | -3.00 | 89.2 |
| P04_VCF_FM_Bell | N1_Low | -1.45 | 0.9857 | air (-29.22 dB, 8000-20000 Hz) | -11.97 | -11.73 | -10.11 | -13.35 | -29.22 | -11.14 | 7.2 |
| P04_VCF_FM_Bell | N2_Mid | -1.46 | 0.9891 | air (-13.01 dB, 8000-20000 Hz) | -11.95 | -11.92 | -11.13 | -11.28 | -13.01 | -11.09 | 14.1 |
| P04_VCF_FM_Bell | N3_High | -1.42 | 0.9993 | mid (-12.05 dB, 400-2500 Hz) | -4.96 | -11.91 | -12.05 | -10.96 | -11.57 | -11.34 | 31.8 |
| P04_VCF_FM_Bell | N4_Chord | -0.98 | 0.9989 | sub (-12.08 dB, 20-120 Hz) | -12.08 | -11.93 | -11.38 | -7.81 | -11.64 | -11.00 | 24.6 |
| P05_PWM_Strings | N1_Low | -0.38 | 0.9922 | low (-4.90 dB, 120-400 Hz) | -1.37 | -4.90 | -3.88 | -3.02 | -3.37 | -1.86 | -31.3 |
| P05_PWM_Strings | N2_Mid | -0.30 | 0.9957 | mid (-4.43 dB, 400-2500 Hz) | -0.54 | -3.00 | -4.43 | -3.73 | -3.26 | -2.97 | -29.3 |
| P05_PWM_Strings | N3_High | -0.07 | 0.9954 | sub (-25.25 dB, 20-120 Hz) | -25.25 | -5.33 | -3.69 | -4.01 | -3.80 | -3.72 | -24.7 |
| P05_PWM_Strings | N4_Chord | 0.06 | 0.9982 | high (-4.06 dB, 2500-8000 Hz) | -0.56 | -3.79 | -3.75 | -4.06 | -3.32 | -3.73 | -11.9 |
| P06_SelfOsc_Zap | N1_Low | 0.00 | 0.9863 | mid (-60.00 dB, 400-2500 Hz) | -27.90 | -32.84 | -60.00 | -55.71 | -60.00 | -36.98 | -78.8 |
| P06_SelfOsc_Zap | N2_Mid | 0.00 | 0.9863 | mid (-60.00 dB, 400-2500 Hz) | -27.90 | -32.84 | -60.00 | -55.71 | -60.00 | -36.98 | -78.8 |
| P06_SelfOsc_Zap | N3_High | 0.00 | 0.9863 | mid (-60.00 dB, 400-2500 Hz) | -27.90 | -32.84 | -60.00 | -55.71 | -60.00 | -36.98 | -78.8 |
| P06_SelfOsc_Zap | N4_Chord | 0.00 | 0.9914 | mid (-60.00 dB, 400-2500 Hz) | -21.97 | -30.12 | -60.00 | -43.81 | -59.01 | -31.79 | -49.4 |
| P07_SampleHold_Seq | N1_Low | -7.05 | 0.9941 | high (+6.46 dB, 2500-8000 Hz) | -4.09 | -3.67 | -3.31 | 6.46 | -4.16 | -3.88 | 52.0 |
| P07_SampleHold_Seq | N2_Mid | -7.16 | 0.9902 | air (+4.18 dB, 8000-20000 Hz) | -4.01 | -3.92 | -4.05 | -1.70 | 4.18 | -3.85 | 91.4 |
| P07_SampleHold_Seq | N3_High | -6.16 | 0.9979 | air (-4.80 dB, 8000-20000 Hz) | 3.47 | -2.00 | -3.91 | -3.97 | -4.80 | -3.95 | -24.7 |
| P07_SampleHold_Seq | N4_Chord | -3.34 | 0.9993 | air (+8.70 dB, 8000-20000 Hz) | -4.18 | -4.09 | -3.88 | -2.99 | 8.70 | -3.90 | 104.0 |
| P08_Ramp_Pad | N1_Low | -6.60 | 0.9753 | air (-21.83 dB, 8000-20000 Hz) | -3.83 | -4.03 | -3.35 | -1.53 | -21.83 | -3.83 | 9.5 |
| P08_Ramp_Pad | N2_Mid | -6.47 | 0.9828 | low (-4.01 dB, 120-400 Hz) | -4.01 | -4.01 | -3.73 | -1.18 | -2.49 | -3.94 | 23.7 |
| P08_Ramp_Pad | N3_High | -5.69 | 0.9966 | sub (-16.28 dB, 20-120 Hz) | -16.28 | -6.27 | -4.03 | -4.01 | -1.35 | -3.99 | 48.1 |
| P08_Ramp_Pad | N4_Chord | -1.98 | 0.9960 | mid (-4.28 dB, 400-2500 Hz) | -4.14 | -4.24 | -4.28 | -2.38 | -1.77 | -4.14 | 31.8 |

## Agregado por parche y ranking de prioridades

Prioridad calculada con la media de `1 - spectralCorrelation`, la media de `|Δ banda|` (5 bandas) y `|ΔRMS|`; mayor valor = mayor discrepancia y antes debe recalibrarse.

| Prioridad | Patch | Corr. media | |Δbanda| media dB | |ΔRMS| medio dB | ESR medio dB | Banda peor | Acción sugerida |
|---:|---|---:|---:|---:|---:|---|---|
| 1 | P06_SelfOsc_Zap | 0.9875 | 46.21 | 35.69 | 0.00 | mid | Ajustar umbral de auto-oscilación y envolvente VCF rápida. |
| 2 | P02_Deep_Bass | 0.9948 | 23.87 | 12.70 | -0.98 | air | Revisar resonancia/caída de graves y seguimiento de teclado en modo Unison. |
| 3 | P04_VCF_FM_Bell | 0.9932 | 12.10 | 11.14 | -1.33 | air | Recalibrar índice VCF FM y decaimiento de Env2/Env3. |
| 4 | P01_Brass_Poly | 0.9848 | 6.96 | 2.86 | -3.61 | air | Ajustar ataque/decay de Env1→VCF y nivel de saws desafinadas (brillo y cuerpo). |
| 5 | P08_Ramp_Pad | 0.9877 | 4.94 | 3.98 | -5.18 | sub | Ajustar tasa de Ramps, mezcla y barrido de VCF. |
| 6 | P05_PWM_Strings | 0.9954 | 4.45 | 3.07 | -0.17 | sub | Revisar rango PWM por LFO y balance DCO1/DCO2. |
| 7 | P07_SampleHold_Seq | 0.9954 | 4.08 | 3.90 | -5.93 | air | Revisar LFO Sampled/Random (rate y amplitud) y ruteo a VCF/Shape. |
| 8 | P03_Sync_Lead | 0.9967 | 3.57 | 3.02 | 1.20 | sub | Ajustar profundidad Sync y Env1→DCO2 Freq. |

## Peores tomas individuales (top 10 por correlación espectral más baja)

| Puesto | Toma | Corr. espectral | ESR dB | ΔRMS dB | ΔCentroide Hz | Banda dominante |
|---:|---|---:|---:|---:|---:|---|
| 1 | P01_Brass_Poly N1_Low | 0.9732 | -5.01 | -2.37 | -9.1 | air (-32.99 dB, 8000-20000 Hz) |
| 2 | P08_Ramp_Pad N1_Low | 0.9753 | -6.60 | -3.83 | 9.5 | air (-21.83 dB, 8000-20000 Hz) |
| 3 | P01_Brass_Poly N2_Mid | 0.9796 | -4.32 | -2.46 | -35.2 | air (-8.39 dB, 8000-20000 Hz) |
| 4 | P08_Ramp_Pad N2_Mid | 0.9828 | -6.47 | -3.94 | 23.7 | low (-4.01 dB, 120-400 Hz) |
| 5 | P04_VCF_FM_Bell N1_Low | 0.9857 | -1.45 | -11.14 | 7.2 | air (-29.22 dB, 8000-20000 Hz) |
| 6 | P06_SelfOsc_Zap N1_Low | 0.9863 | 0.00 | -36.98 | -78.8 | mid (-60.00 dB, 400-2500 Hz) |
| 7 | P06_SelfOsc_Zap N2_Mid | 0.9863 | 0.00 | -36.98 | -78.8 | mid (-60.00 dB, 400-2500 Hz) |
| 8 | P06_SelfOsc_Zap N3_High | 0.9863 | 0.00 | -36.98 | -78.8 | mid (-60.00 dB, 400-2500 Hz) |
| 9 | P04_VCF_FM_Bell N2_Mid | 0.9891 | -1.46 | -11.09 | 14.1 | air (-13.01 dB, 8000-20000 Hz) |
| 10 | P07_SampleHold_Seq N2_Mid | 0.9902 | -7.16 | -3.85 | 91.4 | air (+4.18 dB, 8000-20000 Hz) |

## Notas de campaña

- El corpus completo (224 `.syx`, WAV REF/DUT, `results.json`, `manifest.json`, `ref_host/`) está en `D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\`, fuera de Git. No se copió código ni tablas GPL al repositorio.
- El `manifest.json` se validó con `ABDAudioLab_Cli --manifest manifest.json --allow-partial`: 32/32 jobs, 0 errores.
- Las tablas numéricas de F0–F4 están en `MEASUREMENTS_MATRIX6K.md`.
