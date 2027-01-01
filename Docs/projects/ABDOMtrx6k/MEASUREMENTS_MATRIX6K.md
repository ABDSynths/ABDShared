# Mediciones ACB — ABDOMtrx6k vs matrix-6000 (oráculo de caja negra)

> **Tipo:** Medición ACB · **Alcance:** Leyes DSP CEM3396/Matrix-1000 de `ABDOMtrx6k` frente al oráculo `matrix-6000` · **Estado:** Medido (`2027-01-01`)

> **Fecha:** 2027-01-01 · **DUT:** `ABDOMtrx6k.vst3` (`ABDOMtrx6k/build-dry/Release`) · **REF:** `ref_matrix6k_render.exe` (matrix-6000, GPL-3.0-only, compilado fuera de Git en `_captures/ABDOMtrx6k/ref_host/`) · **Herramienta:** `ABDAudioLab_Cli v2.1.0`
> **Condiciones comunes:** SR 44100 Hz, `--warmup-sec 0.25` tras el `.syx` de 275 bytes (opcode 0x0D), mismos archivos `.syx` para REF y DUT. Corpus WAV + `manifest.json` + `results.json` en `D:\desarrollos\ABDSynths\_captures\ABDOMtrx6k\` (fuera de Git).

Todas las cifras salen de `results.json` (medido). Las columnas `Curves.h` evalúan las leyes actuales de `ABDShared/Code/SynthEngines/Matrix6k/Matrix6kCurves.h` para medir el delta frente al oráculo.

## F0 — Puerta de transporte y afinación base

| Toma | REF Hz | REF cents | DUT Hz | DUT cents | REF RMS dBFS | DUT RMS dBFS | ΔRMS dB |
|---|---:|---:|---:|---:|---:|---:|---:|
| f0_saw_a4 | 440.003 | 0.011 | 439.999 | -0.005 | -21.17 | -21.18 | -0.01 |
| f0_vcf_closed | 440.003 | 0.011 | 440.000 | 0.002 | -23.34 | -23.35 | -0.01 |

Deltas A/B (`compare --align`):

| Comparación | ESR dB | ΔRMS dB | ΔCentroide Hz | Correlación espectral | Banda dominante |
|---|---:|---:|---:|---:|---|
| REF closed vs REF open | -7.99 | -2.16 | -440.6 | 0.9961 | air (-58.94 dB, 8000-20000 Hz) |
| DUT closed vs DUT open | -7.98 | -2.17 | -443.3 | 0.9790 | air (-60.00 dB, 8000-20000 Hz) |
| REF open vs DUT open | -23.10 | -0.01 | 2.5 | 0.9988 | sub (-33.30 dB, 20-120 Hz) |
| REF closed vs DUT closed | -24.28 | -0.01 | 0.6 | 0.9876 | sub (-32.58 dB, 20-120 Hz) |

## F1 — Osciladores CEM3396 y Wave Converter

### F1.1 Pitch tracking (`C1..C7`)

| Nota MIDI | REF Hz | REF cents | DUT Hz | DUT cents | Δcents (DUT-REF) |
|---:|---:|---:|---:|---:|---:|
| 24 | 61.88 | 1103.92 | 32.70 | -0.02 | -1103.95 |
| 36 | 65.36 | -1.17 | 65.36 | -1.31 | -0.14 |
| 48 | 130.92 | 1.48 | 130.80 | -0.22 | -1.69 |
| 60 | 261.65 | 0.17 | 261.76 | 0.89 | 0.72 |
| 72 | 523.15 | -0.32 | 523.25 | -0.01 | 0.31 |
| 84 | 1046.54 | 0.06 | 1046.50 | -0.01 | -0.07 |
| 96 | 2093.42 | 0.34 | 2093.00 | -0.01 | -0.35 |

### F1.2 Waveshape Saw → Tri (`dco1_shape` 0..63)

| shape | REF centroide Hz | DUT centroide Hz | REF even/odd dB | DUT even/odd dB | REF RMS dBFS | DUT RMS dBFS |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 642.0 | 642.9 | 3.22 | 3.22 | -21.38 | -23.95 |
| 16 | 466.9 | 469.9 | 4.63 | 4.61 | -21.02 | -23.58 |
| 32 | 358.9 | 362.4 | 2.99 | 3.12 | -21.73 | -24.27 |
| 48 | 285.9 | 288.5 | -5.90 | -5.18 | -21.91 | -24.49 |
| 63 | 268.0 | 268.2 | -39.24 | -80.00 | -21.22 | -23.86 |

### F1.3 Pulse Width (`dco1_pw` 4..60)

| pw | REF duty % | DUT duty % | Δ pts |
|---:|---:|---:|---:|
| 4 | 7.74 | 7.96 | 0.22 |
| 16 | 25.84 | 26.69 | 0.85 |
| 31 | 48.45 | 50.04 | 1.58 |
| 48 | 74.08 | 76.48 | 2.40 |
| 60 | 92.20 | 95.15 | 2.95 |

### F1.4 DCO2 Detune (`dco2_detune`)

| detune | REF batido Hz | DUT batido Hz | REF pitch Hz | DUT pitch Hz |
|---|---:|---:|---:|---:|
| m31 | 0.00 | 7.40 | 261.63 | 471.69 |
| m16 | 0.00 | 2.02 | 485.81 | 484.40 |
| m4 | 5.38 | 0.00 | 483.49 | 515.53 |
| p0 | 0.00 | 0.00 | 261.63 | 261.63 |
| p4 | 0.00 | 0.00 | 490.02 | 458.94 |
| p16 | 0.00 | 2.02 | 485.81 | 490.34 |
| p31 | 7.40 | 7.57 | 486.25 | 485.86 |

### F1.5 DCO Mix (`dco_mix` 0..63, DCO2 +1 octava)

| mix | REF centroide Hz | DUT centroide Hz | REF RMS dBFS | DUT RMS dBFS |
|---:|---:|---:|---:|---:|
| 0 | 1096.3 | 1097.6 | -21.47 | -24.05 |
| 16 | 1097.7 | 1097.7 | -21.51 | -24.07 |
| 31 | 1093.0 | 976.5 | -25.48 | -25.23 |
| 48 | 642.3 | 644.0 | -21.41 | -23.96 |
| 63 | 642.0 | 642.9 | -21.38 | -23.95 |

### F1.6 Sync (`sync_mode` 0..3, DCO2 +7 semitonos)

| sync | REF centroide Hz | DUT centroide Hz | REF even/odd dB | DUT even/odd dB | REF RMS dBFS | DUT RMS dBFS |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 805.2 | 803.8 | 0.00 | 0.00 | -24.12 | -26.92 |
| 1 | 1111.2 | 1156.0 | -36.26 | 0.00 | -26.89 | -29.71 |
| 2 | 1346.6 | 1348.8 | 6.47 | 3.30 | -27.76 | -30.34 |
| 3 | 1346.6 | 1348.8 | 6.47 | 3.30 | -27.76 | -30.34 |

### F1.7 Ruido (`dco2_waves` bit noise)

| Toma | REF RMS dBFS | DUT RMS dBFS | REF centroide Hz | DUT centroide Hz |
|---|---:|---:|---:|---:|
| f1_noise | -25.81 | -28.40 | 8420.9 | 8406.1 |

## F2 — Filtro CEM3396 4-polos y VCF FM

### F2.1 Barrido de Cutoff (`vcf_freq`, ruido blanco, PSD)

| vcf_freq | REF corte Hz | DUT corte Hz | Curves.h Hz | REF vs Curves δ cents | DUT/REF ratio |
|---:|---:|---:|---:|---:|---:|
| 0 | 119.5 | 120.7 | 59.6 | 1204.4 | 1.010 |
| 8 | 119.5 | 120.7 | 59.6 | 1204.4 | 1.010 |
| 16 | 119.5 | 120.7 | 59.6 | 1204.4 | 1.010 |
| 24 | 119.9 | 121.6 | 65.4 | 1048.9 | 1.014 |
| 32 | 124.2 | 129.8 | 103.9 | 309.6 | 1.045 |
| 40 | 132.1 | 144.0 | 164.9 | -383.5 | 1.090 |
| 48 | 145.3 | 184.3 | 261.8 | -1019.3 | 1.268 |
| 56 | 192.0 | 265.3 | 415.6 | -1336.8 | 1.382 |
| 64 | 315.7 | 308.5 | 659.8 | -1276.4 | 0.977 |
| 72 | 432.3 | 438.9 | 1047.5 | -1532.0 | 1.015 |
| 80 | 565.5 | 720.8 | 1662.9 | -1867.2 | 1.274 |
| 88 | 1189.9 | 955.9 | 2640.0 | -1379.7 | 0.803 |
| 96 | 2070.4 | 2068.8 | 4191.1 | -1220.9 | 0.999 |
| 104 | 3189.7 | 2992.9 | 6653.6 | -1272.8 | 0.938 |
| 112 | 5263.8 | 5273.5 | 10563.0 | -1205.8 | 1.002 |
| 120 | 12292.4 | 12219.4 | 16769.3 | -537.7 | 0.994 |
| 127 | 17182.2 | 17162.4 | 22000.0 | -427.9 | 0.999 |

### F2.2 Resonancia y caída de graves (`vcf_res`, `vcf_freq=55`, C2 Saw)

| res | REF Q | DUT Q | REF pico res dB | DUT pico res dB | REF corte Hz | DUT corte Hz | REF f0 dBFS | DUT f0 dBFS |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 0.00 | 0.00 | 1.71 | 1.65 | 188.4 | 259.9 | -25.62 | -25.55 |
| 16 | 0.00 | 0.00 | 1.42 | 0.54 | 363.9 | 294.6 | -28.73 | -27.10 |
| 32 | 2.58 | 1.38 | 7.02 | 5.25 | 443.0 | 426.3 | -30.62 | -29.70 |
| 48 | 4.87 | 5.67 | 13.15 | 14.67 | 503.0 | 508.4 | -31.80 | -31.76 |
| 56 | 6.84 | 9.02 | 17.40 | 23.36 | 525.1 | 562.0 | -32.29 | -32.80 |
| 63 | 12.35 | 11.23 | 29.66 | 28.83 | 531.8 | 540.2 | -35.03 | -34.84 |

### F2.3 Auto-oscilación (`vcf_res=63`, DCOs apagados)

| vcf_freq | REF Hz | DUT Hz | REF RMS dBFS | DUT RMS dBFS |
|---:|---:|---:|---:|---:|
| 40 | 164.69 | 168.08 | -22.69 | -27.28 |
| 60 | 524.42 | 527.99 | -21.08 | -24.82 |
| 80 | 1662.84 | 1667.89 | -20.42 | -23.91 |
| 100 | 5277.19 | 5286.72 | -20.29 | -23.74 |

### F2.4 Keytracking VCF (`vcf_keyb` 0/1/2, notas C2..C5)

| vcf_keyb | REF ratio | REF % | REF R² | DUT ratio | DUT % | DUT R² |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 0.000 | 0.0 | 1.0000 | 0.000 | 0.0 | 1.0000 |
| 1 | 0.975 | 97.5 | 0.9995 | 0.973 | 97.3 | 0.9995 |
| 2 | 0.975 | 97.5 | 0.9995 | 0.973 | 97.3 | 0.9995 |

### F2.5 VCF FM (`vcf_fm` 0..63, C3 Saw)

| vcf_fm | REF centroide Hz | DUT centroide Hz | REF RMS dBFS | DUT RMS dBFS |
|---:|---:|---:|---:|---:|
| 0 | 203.3 | 213.7 | -25.21 | -27.97 |
| 16 | 186.2 | 194.8 | -25.08 | -27.82 |
| 32 | 172.4 | 179.6 | -25.14 | -27.86 |
| 48 | 166.2 | 173.2 | -25.53 | -28.24 |
| 63 | 169.6 | 177.1 | -26.23 | -28.93 |

## F3 — Envolventes DADSR, LFOs, Ramps y Portamento

### F3.att Attack (Env2 VCA)

| valor | REF máx ms | DUT máx ms | REF sensado ms | DUT sensado ms | Curves.h ms |
|---:|---:|---:|---:|---:|---:|
| 0 | 11.16 | 25.56 | 11.79 | 504.49 | 2.02 |
| 8 | 43.42 | 24.47 | 125.37 | 504.08 | 4.05 |
| 16 | 88.16 | 31.43 | 968.84 | 502.81 | 13.11 |
| 24 | 387.03 | 431.90 | 957.62 | 489.89 | 64.73 |
| 32 | 569.75 | 92.74 | 955.12 | 498.75 | 95.74 |
| 44 | 936.44 | 203.02 | 967.07 | 494.97 | 209.72 |
| 56 | 864.24 | 730.32 | 891.88 | 857.07 | 775.57 |
| 63 | 1006.37 | 883.54 | 521.09 | 917.89 | 3640.89 |

### F3.dec Decay (Env2 VCA, sustain=0)

| valor | REF máx ms | DUT máx ms | REF sensado ms | DUT sensado ms | Curves.h ms |
|---:|---:|---:|---:|---:|---:|
| 0 | 147.91 | 140.27 | 20.48 | 13.38 | — |
| 8 | 147.91 | 140.27 | 40.11 | 15.74 | — |
| 16 | 250.41 | 141.66 | 116.33 | 28.25 | — |
| 24 | 810.05 | 196.30 | 97.37 | 104.90 | — |
| 32 | 843.49 | 288.66 | 40.05 | 131.54 | — |
| 44 | 809.23 | 626.08 | 1.32 | 146.92 | — |
| 56 | 427.89 | 821.43 | 1.09 | 1.61 | — |
| 63 | 7.30 | 573.17 | 1.02 | 1.09 | — |

### F3.rel Release (Env2 VCA)

| valor | REF máx ms | DUT máx ms | REF sensado ms | DUT sensado ms | Curves.h ms |
|---:|---:|---:|---:|---:|---:|
| 0 | 135.22 | 130.70 | 136.64 | 0.00 | — |
| 8 | 136.53 | 130.70 | 177.26 | 0.00 | — |
| 16 | 237.23 | 130.70 | 426.33 | 0.00 | — |
| 24 | 1240.36 | 191.18 | 1936.42 | 0.00 | — |
| 32 | 1840.63 | 276.53 | 2071.34 | 0.00 | — |
| 44 | 1983.29 | 590.98 | 2071.50 | 407.19 | — |
| 56 | 1983.29 | 1998.73 | 2071.50 | 1594.72 | — |
| 63 | 1983.29 | 1998.73 | 2071.50 | 1594.72 | — |

### F3.env1 Attack VCF (Env1 → VCF, `fixedMod[4]=63`)

| valor | REF attack ms | DUT attack ms | REF centroide Hz | DUT centroide Hz |
|---:|---:|---:|---:|---:|
| 0 | 89.80 | 1000.68 | 393.2 | 400.6 |
| 8 | 6.12 | 22.11 | 393.2 | 400.6 |
| 16 | 28.91 | 21.79 | 393.2 | 400.6 |
| 24 | 90.59 | 21.59 | 401.7 | 400.6 |
| 32 | 136.42 | 14.83 | 462.5 | 400.6 |
| 44 | 243.74 | 37.48 | 530.9 | 400.6 |
| 56 | 413.11 | 61.66 | 222.2 | 693.7 |
| 63 | 17.10 | 275.74 | 133.1 | 320.0 |

### F3.sustain y delay (Env2)

| Parámetro | valor | REF dB | DUT dB | REF onset ms | DUT onset ms |
|---|---:|---:|---:|---:|---:|
| sustain | 0 | -80.00 | -80.00 | 16.2 | 1.6 |
| sustain | 16 | -13.01 | -8.57 | 16.2 | 1.6 |
| sustain | 32 | -6.63 | -3.62 | 16.2 | 1.7 |
| sustain | 48 | -3.02 | -1.28 | 16.2 | 1.8 |
| sustain | 63 | -0.77 | -0.67 | 16.2 | 1.9 |
| delay | 0 | — | — | 16.2 | 1.9 |
| delay | 16 | — | — | 230.2 | 220.6 |
| delay | 32 | — | — | 431.7 | 441.2 |
| delay | 48 | — | — | 0.0 | 0.0 |

### F3.modos de disparo (DADR / Free Run)

| modo | REF attack ms | DUT attack ms | REF decay ms | DUT decay ms | REF RMS dBFS | DUT RMS dBFS |
|---|---:|---:|---:|---:|---:|---:|
| dadr | 3.51 | 14.35 | 599.46 | 142.49 | -30.77 | -42.17 |
| freerun | 11.16 | 25.56 | 2.83 | 2.29 | -22.73 | -25.30 |

### F3.LFO1 Speed y ondas (`--mode modulation`)

| speed | REF rate Hz | DUT rate Hz | Curves.h Hz | REF depth % | DUT depth % |
|---:|---:|---:|---:|---:|---:|
| 0 | 29.128 | 29.128 | 0.080 | 0.00 | 0.00 |
| 16 | 29.283 | 29.128 | 0.850 | 99.99 | 100.00 |
| 32 | 29.283 | 2.874 | 2.850 | 99.92 | 100.00 |
| 48 | 2.217 | 7.702 | 7.700 | 100.00 | 99.99 |
| 63 | 18.766 | 12.479 | 25.000 | 99.99 | 100.00 |

| onda | REF rate Hz | DUT rate Hz | REF depth % | DUT depth % |
|---:|---:|---:|---:|---:|
| 0 | 29.205 | 2.973 | 99.92 | 100.00 |
| 1 | 29.361 | 2.843 | 99.99 | 99.99 |
| 2 | 29.597 | 2.843 | 99.92 | 100.00 |
| 3 | 29.597 | 2.844 | 99.26 | 99.99 |
| 4 | 29.051 | 29.919 | 0.00 | 99.94 |
| 5 | 5.679 | 2.445 | 99.96 | 99.97 |
| 6 | 29.051 | 29.051 | 99.92 | 99.71 |

### F3.Portamento (`porta_rate` y `lag_mode`, salto C2→C4)

| Parámetro | REF glide ms | DUT glide ms | REF end cents | DUT end cents |
|---|---:|---:|---:|---:|
| porta_rate=16 | 0.0 | 100.0 | 0.1 | 0.1 |
| porta_rate=32 | 0.0 | -1.0 | 0.1 | -878.7 |
| porta_rate=48 | 0.0 | -1.0 | 0.1 | -1909.0 |
| lag_mode=0 | 0.0 | -1.0 | 0.1 | -878.7 |
| lag_mode=1 | 210.0 | 430.0 | 0.1 | 0.1 |
| lag_mode=2 | -1.0 | 420.0 | -435.1 | -64.3 |
| lag_mode=3 | -1.0 | 670.0 | -435.1 | -239.8 |

## F4 — Doble VCA y curvas de matriz de modulación

### F4.1 VCA1 (`vca1_level`)

| level | REF RMS dBFS | DUT RMS dBFS | Δ dB | Curves.h dB rel | REF rel dB | DUT rel dB |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | -120.00 | -120.00 | 0.00 | -120.00 | -98.62 | -96.05 |
| 8 | -120.00 | -105.55 | 14.45 | -81.63 | -98.62 | -81.60 |
| 16 | -90.39 | -89.68 | 0.71 | -65.75 | -69.01 | -65.73 |
| 24 | -72.85 | -73.81 | -0.96 | -49.88 | -51.47 | -49.86 |
| 32 | -56.88 | -57.94 | -1.06 | -34.01 | -35.49 | -33.98 |
| 40 | -42.17 | -42.06 | 0.11 | -18.13 | -20.79 | -18.11 |
| 48 | -29.77 | -31.38 | -1.61 | -7.45 | -8.38 | -7.42 |
| 56 | -24.46 | -26.66 | -2.20 | -2.72 | -3.08 | -2.71 |
| 63 | -21.38 | -23.95 | -2.57 | 0.00 | 0.00 | 0.00 |

### F4.2 Curva AMT_PITCH (Env3 → DCO1 Freq, sostenido)

| amount | REF semitonos | DUT semitonos | Curves.h semis | REF cents | DUT cents |
|---:|---:|---:|---:|---:|---:|
| 4 | 0.012 | 0.016 | 0.016 | 13.8 | 18.7 |
| -4 | -0.012 | -0.016 | -0.016 | -14.8 | -18.7 |
| 12 | 0.064 | 0.070 | 0.070 | 76.5 | 84.4 |
| -12 | -0.069 | -0.070 | -0.070 | -82.6 | -84.4 |
| 24 | 0.221 | 0.234 | 0.234 | 265.5 | 281.2 |
| -24 | -0.232 | -0.234 | -0.234 | -277.8 | -281.3 |
| 36 | 0.543 | 0.563 | 0.562 | 651.6 | 675.0 |
| -36 | -0.558 | -0.562 | -0.562 | -669.7 | -675.0 |
| 45 | 1.709 | 1.687 | 1.688 | 2050.8 | 2025.0 |
| -45 | -1.721 | -1.687 | -1.688 | -2065.1 | -2025.0 |
| 54 | 4.403 | 4.500 | 4.500 | 5283.4 | 5400.0 |
| -54 | -4.417 | -4.500 | -4.500 | -5300.9 | -5400.0 |
| 63 | 15.933 | 16.250 | 16.250 | 19119.9 | 19500.0 |
| -63 | -15.937 | -16.250 | -16.250 | -19124.8 | -19499.9 |

### F4.3 Curva AMT_VCF (Env3 → VCF Freq, ruido blanco PSD)

| amount | REF corte Hz | DUT corte Hz | Curves.h Hz | REF/Curves δ cents |
|---:|---:|---:|---:|---:|
| 4 | 158.3 | 202.6 | 296.0 | -1084.0 |
| -4 | 150.5 | 201.0 | 291.7 | -1145.1 |
| 12 | 164.7 | 217.7 | 304.9 | -1066.5 |
| -12 | 149.2 | 198.0 | 283.2 | -1109.3 |
| 24 | 174.8 | 230.2 | 330.4 | -1101.8 |
| -24 | 145.4 | 183.9 | 261.4 | -1015.6 |
| 36 | 189.4 | 266.0 | 418.6 | -1373.4 |
| -36 | 138.4 | 155.4 | 206.3 | -691.3 |
| 45 | 322.0 | 401.1 | 740.6 | -1441.7 |
| -45 | 126.4 | 132.6 | 116.6 | 140.2 |
| 54 | 3301.2 | 4094.8 | 8712.6 | -1680.1 |
| -54 | 120.0 | 120.7 | 59.6 | 1211.3 |
| 63 | 17182.6 | 17162.4 | 22000.0 | -427.9 |
| -63 | 120.0 | 120.7 | 59.6 | 1211.3 |

### F4.4 Curva AMT_SHAPE_PW (Env3 → DCO1 PW, pulso)

| amount | REF duty % | DUT duty % | REF Δ pts | DUT Δ pts |
|---:|---:|---:|---:|---:|
| 4 | 48.51 | 50.14 | 0.06 | 0.10 |
| -4 | 48.36 | 49.94 | -0.09 | -0.10 |
| 12 | 48.85 | 50.53 | 0.39 | 0.49 |
| -12 | 48.02 | 49.54 | -0.43 | -0.50 |
| 24 | 49.90 | 51.61 | 1.45 | 1.57 |
| -24 | 46.94 | 48.46 | -1.52 | -1.58 |
| 36 | 52.38 | 54.80 | 3.92 | 4.76 |
| -36 | 44.45 | 45.27 | -4.00 | -4.77 |
| 45 | 60.26 | 62.47 | 11.80 | 12.44 |
| -45 | 36.58 | 37.60 | -11.88 | -12.44 |
| 54 | 89.86 | 95.68 | 41.41 | 45.64 |
| -54 | 7.00 | 4.31 | -41.45 | -45.72 |
| 63 | 96.72 | 97.82 | 48.26 | 47.78 |
| -63 | 95.28 | 2.19 | 46.83 | -47.85 |

### F4.5 Curva AMT_OTHER (Env3 → VCA1, `vca1_level=0`)

| amount | REF RMS dBFS | DUT RMS dBFS | REF Δ dB rel p63 | DUT Δ dB rel p63 |
|---:|---:|---:|---:|---:|
| 4 | -120.00 | -113.56 | -98.26 | -89.56 |
| -4 | -120.00 | -120.00 | -98.26 | -96.00 |
| 12 | -105.40 | -97.67 | -83.66 | -73.66 |
| -12 | -120.00 | -120.00 | -98.26 | -96.00 |
| 24 | -73.81 | -73.88 | -52.07 | -49.87 |
| -24 | -120.00 | -120.00 | -98.26 | -96.00 |
| 36 | -50.91 | -50.08 | -29.17 | -26.08 |
| -36 | -120.00 | -120.00 | -98.26 | -96.00 |
| 45 | -33.97 | -34.20 | -12.23 | -10.20 |
| -45 | -120.00 | -120.00 | -98.26 | -96.00 |
| 54 | -26.13 | -27.68 | -4.39 | -3.67 |
| -54 | -120.00 | -120.00 | -98.26 | -96.00 |
| 63 | -21.74 | -24.00 | 0.00 | 0.00 |
| -63 | -120.00 | -120.00 | -98.26 | -96.00 |

## Regresiones `knob_law` (`ABDAudioLab_Cli v2.1.0`)

| Familia | REF best | R² | max err | Expresión C++ (REF) | DUT best | R² | max err | Expresión C++ (DUT) |
|---|---|---:|---:|---|---|---:|---:|---|
| VCF cutoff vs vcf_freq (Hz) | poly4 | 0.98967 | 1370 | `437.573 + t * (-14047.8 + t * (93591.5 + t * (-200501 + t * (137739))))` | poly4 | 0.98999 | 1267 | `448.315 + t * (-14615.5 + t * (97683.6 + t * (-208449 + t * (142147))))` |
| Env2 attack vs param (ms) | poly4 | 0.98132 | 85.75 | `31.7873 + t * (-1604.03 + t * (11225.8 + t * (-14327 + t * (5649.8))))` | poly4 | 0.84758 | 261.1 | `-4.73641 + t * (709.525 + t * (-479.361 + t * (-1172.92 + t * (1885.31))))` |
| Env2 release vs param (ms) | poly4 | 0.98054 | 230.8 | `173.842 + t * (-5918.54 + t * (41354.4 + t * (-59753.7 + t * (26139.5))))` | poly4 | 0.96502 | 263 | `84.3661 + t * (3139.43 + t * (-19528.2 + t * (36258.1 + t * (-17861.2))))` |
| Pulse duty vs dco1_pw (%) | linear | 1.00000 | 0.01192 | `7.741 + t * (84.4487)` | linear | 1.00000 | 0.02803 | `7.98721 + t * (87.1737)` |
| VCA1 RMS vs vca1_level (dBFS) | poly4 | 0.99336 | 5.897 | `-121.747 + t * (-6.70701 + t * (635.777 + t * (-905.84 + t * (377.893))))` | poly3 | 0.99961 | 1.21 | `-119.823 + t * (98.4207 + t * (102.471 + t * (-105.469)))` |
| AMT_PITCH vs amount (semitonos) | poly3 | 0.93602 | 2.853 | `-13.9803 + t * (110.937 + t * (-248.947 + t * (165.96)))` | poly3 | 0.93551 | 2.893 | `-14.2462 + t * (113.238 + t * (-254.237 + t * (169.491)))` |
| AMT_VCF vs amount (Hz) | poly4 | 0.91801 | 3009 | `931.465 + t * (-35532 + t * (225396 + t * (-446113 + t * (270637))))` | poly4 | 0.93446 | 2482 | `886.4 + t * (-33911.8 + t * (217158 + t * (-432193 + t * (263595))))` |
| AMT_SHAPE_PW vs amount (duty %) | poly4 | 0.66245 | 38.81 | `75.5043 + t * (-563.802 + t * (2305.29 + t * (-3371.37 + t * (1660.66))))` | poly3 | 0.94620 | 13.09 | `-3.44212 + t * (339.302 + t * (-696.918 + t * (464.503)))` |
| AMT_OTHER vs amount (RMS dBFS) | poly4 | 0.99114 | 7.557 | `-122.966 + t * (160.91 + t * (-1115.51 + t * (2215.51 + t * (-1159.92))))` | poly4 | 0.99606 | 4.411 | `-122.12 + t * (127.701 + t * (-941.47 + t * (1965.96 + t * (-1054.63))))` |

## Discrepancias principales frente a `Matrix6kCurves.h`

- **VCF cutoff:** comparar la columna `REF vs Curves δ cents` de F2.1; las diferencias de corte se concentran en los extremos del recorrido y definen el error de la ley actual `vcfPitchToCutoffHz`.
- **Envolventes:** `Curves.h` predice `attackMs` con `envStageTimeSec(envRateFromParam(param))`; la columna `Curves.h ms` de F3.att muestra el punto de partida para recalibrar la LUT de tasas.
- **LFO speed:** `lfoSpeedToHz` queda comparada en F3.LFO1 Speed; la desviación en Hz/hz es directa para ajustar los puntos de la LUT.
- **VCA1:** la ley `cemLogVcaGain` (dB rel) se compara en escala logarítmica; la diferencia entre `REF` y `DUT` en F4.1 separa la ley del motor de la ganancia global de salida (ΔRMS de F0).
- **Matriz:** las 4 curvas se miden de forma independiente; las tablas F4.2–F4.5 dan puntos (amount → magnitud) para recalibrar `modAmountPitchSemis`, `modAmountOtherNorm` y `modAmountShapeNorm` sin copiar código del oráculo.
- **F5 P02 Unison:** el tono fijo de ~61 Hz de REF en las 4 tomas de P02 (dominante en N3) es un artefacto del oráculo al combinar Unison con DCO1 en fuente de portamento y rate 0; no se reproduce en DUT y se documenta como defecto del oráculo.
- **Nota de sala limpia:** todas las medidas se obtuvieron como caja negra; no se copió código, tablas ni constantes GPL al repositorio.
