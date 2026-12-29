# Comparación A/B ABDRSYS8 vs SYSTEM-8 VST2 v1.3.3 — P01–P08, V0_Base/V1_Dry, N1–N3

> **Tipo:** Informe de comparación A/B · **Alcance:** motor `ABDRSYS8` frente al corpus VST2 v1.3.3 (`05_complex_presets`) · **Autor:** Freebuff · **Fecha:** 2026-12-29 · **Estado:** primera tanda de 48 tomas; pendientes en §6
>
> **Convención:** **[M]** medido en esta tanda. Referencia = VST2 v1.3.3 en REAPER (corpus, 48 kHz 32-bit float). DUT = motor ABDRSYS8 (48 kHz, bloque 64). El VST2 no es determinista en fase → no se compara forma de onda; solo métricas de nivel, espectro y envolvente. Nada verificado contra hardware.

## 1. Método

- **DUT:** `ABDRSYS8_AbBenchmark.exe` (build `build-headless` Release; `prepare(48000, 64)`, `reset()`, CC/notas del `manifest.json` por `handleRawMidi`). Se añadió el flag `--dump-dut <dir>` en `ABDRSYS8/Tests/ABDRSYS8AbBenchmark.cpp` (sin commitear) para guardar la salida float32 del motor.
- **REF:** WAV de `_captures/SYSTEM-8/05_complex_presets/` (VST2 v1.3.3). **DUT:** `_captures/SYSTEM-8/_ab/05_complex_presets/` (160 tomas renderizadas; aquí se usan 48).
- **Selección:** `P01..P08` × `N1_Low` (C2, vel 100), `N2_Mid` (C3), `N3_High` (C5), gate 1.5 s, 3.0 s × `V0_Base` (con FX) y `V1_Dry` (`CC12=CC94=CC91=0`) = **48 tomas**. El motor recibe el mismo vector de 80 CC del Init y del preset y la misma nota del manifiesto.
- **Métricas (idéntico código para REF y DUT, `tools/s8_ab_compare.py`):** RMS mono y pico (toda la toma); centroide espectral (toda la toma, ventana Hann); 9 bandas logarítmicas de 20 Hz a 16 kHz (dB); correlación estéreo; envolvente RMS en tramas de 10 ms → `envCorr` (correlación de Pearson de la envolvente lineal), `envAbs` (|ΔdB| medio en tramas activas, hasta 45 dB bajo el pico), tiempos de onset (−30 dB) y de pico de envolvente.

## 2. Resumen global (48 tomas) [M]

| métrica | valor medio |
|---|---|
| abs ΔRMS | **3.56 dB** (ΔRMS firmado medio −2.14 dB: el DUT suena más bajo en la mayoría) |
| ratio de centroide (DUT/REF) | **0.84** |
| abs Δ medio por banda | **12.54 dB** |
| similitud de bandas (coseno) | **0.8227** |
| correlación de envolvente `envCorr` | **0.8699** |
| abs Δ medio de envolvente `envAbs` | **5.46 dB** |
| NaN/Inf en DUT | 0 |

- **[M] `V1_Dry` concuerda mejor que `V0_Base`** en todas las métricas: `envCorr` 0.899 vs 0.841, coseno de bandas 0.862 vs 0.784, `envAbs` 4.62 vs 6.29 dB. La mayor parte de la brecha está en la ruta de efectos (anchura estéreo y cola) y no solo en la síntesis.
- **[M] Estéreo en `V1_Dry`:** REF y DUT dan correlación 1.00 (mono). En `V0_Base` la REF es mucho más ancha (corr 0.04–0.60) que el DUT (0.57–0.98) en P01, P03, P05 y P07; en P04 y P08 coinciden (0.93–0.98).
- **[M] Nivel en float:** REF y DUT superan 0 dBFS en float en P07 sin recorte (pico máx. REF +5.94 dB en P07_N3_High_V0_Base; DUT +4.42 dB en la misma toma). Los WAV son 32-bit float.
- **[M] Tamaño del error por nota:** `N1_Low` |ΔRMS| 3.45 dB / bandas 11.58 dB; `N2_Mid` 3.56 / 12.16; `N3_High` 3.68 / 13.90. El error crece algo con la altura de la nota (más bandas altas involucradas).

### 2.1 Agregado por preset

| preset | n | abs ΔRMS dB | ΔRMS dB | ratio centroide | abs Δ banda media | abs Δ banda máx. | coseno bandas | envCorr | envAbs dB |
|---|---|---|---|---|---|---|---|---|---|
| preset | n | abs ΔRMS dB | ΔRMS dB | ratio cent. | abs Δ banda media | abs Δ banda máx. | coseno bandas | envCorr | envAbs dB |
|---|---|---|---|---|---|---|---|---|---|
| P01 | 6 | 2.9 | -2.9 | 0.818 | 10.41 | 22.87 | 0.9635 | 0.8879 | 5.27 |
| P02 | 6 | 5.67 | -5.67 | 0.506 | 27.73 | 52.54 | 0.6306 | 0.8905 | 8.74 |
| P03 | 6 | 3.27 | -3.27 | 0.973 | 7.58 | 20.61 | 0.9349 | 0.9128 | 4.71 |
| P04 | 6 | 5.42 | -5.42 | 0.568 | 19.83 | 34.61 | 0.5605 | 0.9801 | 6.53 |
| P05 | 6 | 1.29 | -0.94 | 1.217 | 4.89 | 13.85 | 0.9927 | 0.6229 | 3.25 |
| P06 | 6 | 5.13 | 5.13 | 0.289 | 8.79 | 17.46 | 0.7123 | 0.8423 | 7.49 |
| P07 | 6 | 3.55 | -3.55 | 1.713 | 9.99 | 28.26 | 0.9149 | 0.8638 | 3.79 |
| P08 | 6 | 1.25 | -0.5 | 0.638 | 11.13 | 26.78 | 0.8725 | 0.9588 | 3.86 |

### 2.2 Agregado por variación

| variación | n | abs ΔRMS dB | ΔRMS dB | ratio cent. | abs Δ banda media | abs Δ banda máx. | coseno bandas | envCorr | envAbs dB |
|---|---|---|---|---|---|---|---|---|---|
| V0_Base | 24 | 3.79 | -2.23 | 0.865 | 13.09 | 28.6 | 0.7836 | 0.8409 | 6.29 |
| V1_Dry | 24 | 3.33 | -2.05 | 0.815 | 12.0 | 25.65 | 0.8618 | 0.8989 | 4.62 |

### 2.3 Agregado por nota

| nota | n | abs ΔRMS dB | ΔRMS dB | ratio cent. | abs Δ banda media | abs Δ banda máx. | coseno bandas | envCorr | envAbs dB |
|---|---|---|---|---|---|---|---|---|---|
| N1_Low | 16 | 3.45 | -2.55 | 0.866 | 11.58 | 24.59 | 0.8457 | 0.8614 | 5.01 |
| N2_Mid | 16 | 3.56 | -2.25 | 0.846 | 12.16 | 26.7 | 0.832 | 0.8847 | 5.03 |
| N3_High | 16 | 3.68 | -1.62 | 0.809 | 13.9 | 30.08 | 0.7904 | 0.8637 | 6.33 |

## 3. Diferencias por preset [M]

- **P01 Analog Brass Poly:** ΔRMS −2.9 dB (DUT más bajo); centroide 0.82× (DUT más oscuro); coseno de bandas 0.964 (dry 0.992); envCorr 0.888. Bandas de 2–8 kHz entre 11 y 16 dB por debajo en `N2_Mid V1_Dry`, y 20–26 dB por debajo en `N3_High V1_Dry` (bandas máx. 26–31 dB). En `V0_Base` el coro+reverb del DUT quedan casi mono (corr 0.57–0.72 vs 0.04–0.11 de la REF). El pico de envolvente en `N3_High V1_Dry` llega a 70 ms en la REF y a 1050 ms en el DUT.
- **P02 Acid Reso Bass:** la mayor brecha espectral. Centroide 0.51× (REF 313–824 Hz vs DUT 92–230 Hz en V0; en dry REF 134–384 vs DUT 92–228 Hz), coseno de bandas 0.631 (V0 0.469), |ΔRMS| 5.67 dB (hasta −7.71 dB en `N3_High V0_Base`). En `N2_Mid V1_Dry` las bandas de 500 Hz a 16 kHz están 11–46 dB por debajo. El Overdrive sí actúa: sube +12.7 dB en el DUT frente a +11.5 dB en la REF, pero el resultado queda mucho más oscuro y flojo. Revisar resonancia/cutoff del LPF y el nivel de la sub/sierra.
- **P03 Sync XMod Lead:** la mejor concordancia espectral (centroide 0.97×, coseno 0.93, envCorr 0.91, bandas 7.6 dB); ΔRMS −3.27 dB (mejor en dry: −0.3 a −3.5 dB). En `V0_Base` el Delay PAN del DUT es casi mono (corr 0.86–0.87 vs 0.33–0.36 de la REF).
- **P04 RingMod FM Bell:** centroide 0.57× (REF 4.2–6.8 kHz vs DUT 2.4–3.9 kHz); en `N2_Mid V1_Dry` las bandas de 1–16 kHz caen 25–33 dB; coseno de bandas 0.56; |ΔRMS| 5.4 dB (dry −3.1 a −7.9 dB); la envolvente coincide (envCorr 0.980). Falta contenido de alta frecuencia del Ring/FM (índice o nivel de modulación).
- **P05 Supersaw Pad Stereo:** nivel y espectro muy próximos (|ΔRMS| 1.29 dB, coseno 0.993, dry 0.998, centroide 1.22×), pero la **envolvente falla** (envCorr 0.62; V0 0.51–0.62, V1 0.60–0.73): pico de envolvente en REF 960–1920 ms vs DUT 230–1040 ms en V0; onset del DUT 8–9 ms vs 21–46 ms de la REF. LFO dual (filtro/amp) y ataque lento no coinciden en tiempo/fase. Banda de 2–4 kHz +10 dB en `N1_Low V1_Dry`.
- **P06 SideBand Formant Tex:** el DUT suena **+5.1 dB más alto** (hasta +8.52 dB en `N3_High V0_Base`) y mucho más oscuro: centroide 0.29× (REF 9.0–9.4 kHz vs DUT 2.4–2.9 kHz), coseno de bandas 0.71; bandas de 250–1000 Hz +11/+13 dB y 8–16 kHz −11/−18 dB en `N2_Mid V1_Dry`. La variación de filtro SideBand/Formant/Harmonics no reproduce el pico brillante de la REF.
- **P07 Vintage Plugout Strings:** el DUT es **1.7× más brillante** (REF 881–1263 Hz vs DUT 1489–2171 Hz), con bandas de 1–8 kHz +4 a +10 dB; ΔRMS −3.55 dB (hasta −7.83 dB en `N3_High V1_Dry`); envCorr 0.864; en V0 corr estéreo 0.79 vs 0.51 de la REF. Revisar HPF/cutoff o el PWM del JUNO/JUPITER.
- **P08 Percussive Pluck Crush:** nivel y envolvente muy buenos (|ΔRMS| 1.25 dB, envCorr 0.959, dry 0.984) pero en dry el centroide es 0.64× (REF 911–1932 Hz vs DUT 344–679 Hz) y las bandas de 1–16 kHz caen 17–40 dB (coseno 0.943 → 0.918–0.998); con el Crusher (`V0_Base`) el centroide coincide (0.81–1.04×) pero el coseno de bandas baja a 0.55 en `N3_High V0_Base`.

## 4. Tomas con mayor desviación [M]

| grupo | tomas |
|---|---|
| mayor abs ΔRMS | `P06_N3_High_V0_Base` +8.52 dB · `P04_N1_Low_V1_Dry` −7.90 · `P07_N3_High_V1_Dry` −7.83 · `P02_N3_High_V0_Base` −7.71 · `P04_N1_Low_V0_Base` −7.15 · `P02_N2_Mid_V1_Dry` −7.02 |
| menor `envCorr` | `P05_N2_Mid_V0_Base` 0.508 · `P05_N1_Low_V0_Base` 0.561 · `P05_N1_Low_V1_Dry` 0.604 · `P05_N3_High_V0_Base` 0.615 · `P02_N3_High_V0_Base` 0.731 |
| menor coseno de bandas | `P02_N3_High_V0_Base` 0.286 · `P02_N1_Low_V0_Base` 0.434 · `P04_N2_Mid_V0_Base` 0.508 · `P04_N1_Low_V1_Dry` 0.549 · `P08_N3_High_V0_Base` 0.550 |
| centroide más lejano | `P07_N3_High_V1_Dry` 1.98× · `P07_N2_Mid_V0_Base` 1.84× · `P06_N3_High_V0_Base` 0.27× · `P02_N3_High_V0_Base` 0.28× · `P02_N1_Low_V0_Base` 0.29× · `P06_N1_Low_V0_Base` 0.29× |
| mejor centroide | `P05_N3_High_V0_Base` 1.004× · `P01_N1_Low_V0_Base` 1.006× · `P05_N3_High_V1_Dry` 1.008× · `P03_N3_High_V0_Base` 0.990× |

## 5. Tabla por toma (48) [M]

| toma | REF RMS | DUT RMS | ΔRMS | REF cent. | DUT cent. | ratio cent. | abs Δ banda media | abs Δ banda máx. | coseno bandas | envCorr | envAbs dB | pico env. REF ms | pico env. DUT ms | onset REF ms | onset DUT ms | corr REF | corr DUT |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| P01_N1_Low_V0_Base | -25.17 | -27.64 | -2.47 | 547.0 | 550.0 | 1.006 | 6.99 | 17.65 | 0.9691 | 0.8679 | 5.02 | 30.0 | 70.0 | 4.0 | 2.0 | 0.049 | 0.722 |
| P01_N1_Low_V1_Dry | -25.49 | -28.79 | -3.29 | 616.0 | 511.0 | 0.829 | 6.22 | 15.67 | 0.999 | 0.8592 | 3.67 | 820.0 | 40.0 | 3.0 | 1.0 | 1.0 | 1.0 |
| P01_N2_Mid_V0_Base | -24.72 | -28.76 | -4.04 | 798.0 | 749.0 | 0.938 | 11.08 | 29.97 | 0.9832 | 0.9007 | 7.16 | 40.0 | 30.0 | 4.0 | 4.0 | 0.114 | 0.598 |
| P01_N2_Mid_V1_Dry | -25.44 | -28.46 | -3.02 | 862.0 | 658.0 | 0.764 | 7.23 | 16.49 | 0.9985 | 0.9028 | 3.16 | 380.0 | 30.0 | 4.0 | 1.0 | 1.0 | 1.0 |
| P01_N3_High_V0_Base | -25.27 | -27.45 | -2.18 | 1651.0 | 1173.0 | 0.71 | 16.0 | 31.12 | 0.8515 | 0.8716 | 9.93 | 70.0 | 530.0 | 4.0 | 1.0 | 0.039 | 0.574 |
| P01_N3_High_V1_Dry | -25.33 | -27.75 | -2.42 | 1666.0 | 1103.0 | 0.662 | 14.94 | 26.32 | 0.9796 | 0.9254 | 2.7 | 70.0 | 1050.0 | 3.0 | 1.0 | 1.0 | 1.0 |
| P02_N1_Low_V0_Base | -13.44 | -16.65 | -3.21 | 328.0 | 95.0 | 0.289 | 34.35 | 54.22 | 0.4344 | 0.9426 | 3.54 | 210.0 | 80.0 | 0.0 | 1.0 | 1.0 | 1.0 |
| P02_N1_Low_V1_Dry | -24.98 | -29.43 | -4.45 | 134.0 | 92.0 | 0.686 | 19.88 | 41.12 | 0.9594 | 0.9268 | 4.48 | 40.0 | 80.0 | 0.0 | 1.0 | 1.0 | 1.0 |
| P02_N2_Mid_V0_Base | -12.64 | -18.52 | -5.87 | 313.0 | 123.0 | 0.393 | 31.76 | 56.5 | 0.687 | 0.9124 | 6.35 | 170.0 | 110.0 | 0.0 | 1.0 | 1.0 | 1.0 |
| P02_N2_Mid_V1_Dry | -24.16 | -31.18 | -7.02 | 151.0 | 120.0 | 0.797 | 18.69 | 46.47 | 0.8056 | 0.8953 | 7.62 | 10.0 | 110.0 | 0.0 | 1.0 | 1.0 | 1.0 |
| P02_N3_High_V0_Base | -18.39 | -26.1 | -7.71 | 824.0 | 230.0 | 0.279 | 40.08 | 79.85 | 0.2855 | 0.7313 | 21.55 | 80.0 | 20.0 | 0.0 | 1.0 | 1.0 | 1.0 |
| P02_N3_High_V1_Dry | -33.1 | -38.87 | -5.78 | 384.0 | 228.0 | 0.594 | 21.65 | 37.11 | 0.6114 | 0.9347 | 8.91 | 80.0 | 10.0 | 0.0 | 1.0 | 1.0 | 1.0 |
| P03_N1_Low_V0_Base | -22.67 | -28.48 | -5.81 | 473.0 | 488.0 | 1.032 | 9.1 | 24.0 | 0.9514 | 0.8378 | 8.02 | 510.0 | 0.0 | 0.0 | 0.0 | 0.357 | 0.862 |
| P03_N1_Low_V1_Dry | -25.74 | -29.26 | -3.52 | 483.0 | 475.0 | 0.983 | 7.75 | 28.21 | 0.9365 | 0.9546 | 3.66 | 0.0 | 10.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P03_N2_Mid_V0_Base | -23.04 | -27.78 | -4.74 | 585.0 | 554.0 | 0.946 | 10.09 | 21.6 | 0.8787 | 0.8744 | 6.76 | 850.0 | 0.0 | 0.0 | 0.0 | 0.328 | 0.864 |
| P03_N2_Mid_V1_Dry | -25.96 | -28.17 | -2.21 | 589.0 | 546.0 | 0.926 | 9.1 | 23.28 | 0.8907 | 0.9675 | 2.44 | 210.0 | 60.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P03_N3_High_V0_Base | -23.93 | -26.99 | -3.06 | 751.0 | 744.0 | 0.99 | 3.78 | 14.67 | 0.9834 | 0.9046 | 5.64 | 1450.0 | 0.0 | 0.0 | 0.0 | 0.35 | 0.867 |
| P03_N3_High_V1_Dry | -27.05 | -27.36 | -0.31 | 775.0 | 744.0 | 0.959 | 5.64 | 11.92 | 0.9687 | 0.9379 | 1.73 | 200.0 | 440.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P04_N1_Low_V0_Base | -25.19 | -32.35 | -7.15 | 4210.0 | 2412.0 | 0.573 | 19.97 | 31.5 | 0.5644 | 0.9689 | 8.52 | 20.0 | 40.0 | 0.0 | 0.0 | 0.929 | 0.977 |
| P04_N1_Low_V1_Dry | -25.12 | -33.02 | -7.9 | 4216.0 | 2570.0 | 0.61 | 23.05 | 32.72 | 0.5492 | 0.9788 | 8.98 | 20.0 | 10.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P04_N2_Mid_V0_Base | -25.1 | -30.88 | -5.78 | 4957.0 | 2682.0 | 0.541 | 17.68 | 31.46 | 0.5077 | 0.9778 | 7.29 | 30.0 | 130.0 | 0.0 | 0.0 | 0.954 | 0.928 |
| P04_N2_Mid_V1_Dry | -25.25 | -32.0 | -6.75 | 4969.0 | 2926.0 | 0.589 | 23.97 | 39.43 | 0.5535 | 0.9879 | 7.69 | 10.0 | 0.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P04_N3_High_V0_Base | -28.1 | -29.92 | -1.82 | 6776.0 | 3543.0 | 0.523 | 14.01 | 29.13 | 0.5658 | 0.9731 | 2.82 | 20.0 | 0.0 | 0.0 | 0.0 | 0.944 | 0.745 |
| P04_N3_High_V1_Dry | -28.24 | -31.38 | -3.14 | 6793.0 | 3883.0 | 0.572 | 20.31 | 43.43 | 0.6224 | 0.9944 | 3.91 | 0.0 | 0.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P05_N1_Low_V0_Base | -21.56 | -24.86 | -3.29 | 632.0 | 903.0 | 1.429 | 5.72 | 15.71 | 0.9872 | 0.5614 | 4.19 | 960.0 | 230.0 | 30.0 | 9.0 | 0.599 | 0.76 |
| P05_N1_Low_V1_Dry | -25.22 | -26.0 | -0.79 | 656.0 | 903.0 | 1.378 | 3.68 | 9.93 | 0.9978 | 0.6039 | 3.56 | 520.0 | 230.0 | 25.0 | 9.0 | 1.0 | 1.0 |
| P05_N2_Mid_V0_Base | -22.45 | -23.99 | -1.55 | 848.0 | 1055.0 | 1.244 | 5.63 | 18.19 | 0.9845 | 0.5078 | 2.94 | 1920.0 | 1040.0 | 26.0 | 8.0 | 0.429 | 0.671 |
| P05_N2_Mid_V1_Dry | -25.5 | -25.58 | -0.07 | 852.0 | 1053.0 | 1.236 | 4.99 | 14.06 | 0.9994 | 0.7181 | 2.61 | 250.0 | 1050.0 | 29.0 | 8.0 | 1.0 | 1.0 |
| P05_N3_High_V0_Base | -22.2 | -23.19 | -0.99 | 1458.0 | 1464.0 | 1.004 | 5.35 | 14.08 | 0.9903 | 0.6151 | 3.25 | 1150.0 | 820.0 | 46.0 | 8.0 | 0.457 | 0.647 |
| P05_N3_High_V1_Dry | -25.28 | -24.22 | 1.05 | 1444.0 | 1455.0 | 1.008 | 3.99 | 11.12 | 0.997 | 0.7313 | 2.96 | 1470.0 | 530.0 | 21.0 | 8.0 | 1.0 | 1.0 |
| P06_N1_Low_V0_Base | -32.79 | -28.7 | 4.09 | 9046.0 | 2580.0 | 0.285 | 9.27 | 15.69 | 0.6739 | 0.8188 | 6.24 | 260.0 | 220.0 | 14.0 | 10.0 | 0.996 | 0.944 |
| P06_N1_Low_V1_Dry | -33.76 | -30.67 | 3.09 | 9340.0 | 2880.0 | 0.308 | 8.65 | 17.98 | 0.672 | 0.8765 | 6.67 | 430.0 | 220.0 | 11.0 | 10.0 | 1.0 | 1.0 |
| P06_N2_Mid_V0_Base | -32.71 | -27.99 | 4.72 | 9032.0 | 2535.0 | 0.281 | 9.29 | 16.48 | 0.6317 | 0.8228 | 6.71 | 1200.0 | 100.0 | 14.0 | 7.0 | 0.995 | 0.94 |
| P06_N2_Mid_V1_Dry | -33.77 | -30.01 | 3.76 | 9380.0 | 2832.0 | 0.302 | 8.28 | 18.01 | 0.7299 | 0.8984 | 7.08 | 280.0 | 180.0 | 11.0 | 7.0 | 1.0 | 1.0 |
| P06_N3_High_V0_Base | -32.76 | -24.24 | 8.52 | 9027.0 | 2408.0 | 0.267 | 8.91 | 18.54 | 0.749 | 0.7847 | 9.34 | 270.0 | 100.0 | 14.0 | 8.0 | 0.995 | 0.927 |
| P06_N3_High_V1_Dry | -33.39 | -26.79 | 6.6 | 9352.0 | 2711.0 | 0.29 | 8.35 | 18.04 | 0.817 | 0.8525 | 8.92 | 130.0 | 100.0 | 13.0 | 8.0 | 1.0 | 1.0 |
| P07_N1_Low_V0_Base | -14.72 | -16.25 | -1.53 | 1002.0 | 1712.0 | 1.708 | 7.46 | 30.52 | 0.9393 | 0.8613 | 2.52 | 230.0 | 130.0 | 16.0 | 12.0 | 0.498 | 0.793 |
| P07_N1_Low_V1_Dry | -14.33 | -16.61 | -2.28 | 964.0 | 1489.0 | 1.544 | 4.41 | 7.47 | 0.9457 | 0.8722 | 3.69 | 160.0 | 130.0 | 13.0 | 12.0 | 1.0 | 1.0 |
| P07_N2_Mid_V0_Base | -10.22 | -13.87 | -3.64 | 1019.0 | 1870.0 | 1.835 | 11.35 | 37.22 | 0.9099 | 0.8721 | 3.38 | 700.0 | 190.0 | 19.0 | 6.0 | 0.504 | 0.804 |
| P07_N2_Mid_V1_Dry | -12.57 | -14.38 | -1.81 | 1031.0 | 1545.0 | 1.499 | 4.46 | 8.98 | 0.9317 | 0.9553 | 1.96 | 410.0 | 220.0 | 13.0 | 6.0 | 1.0 | 1.0 |
| P07_N3_High_V0_Base | -5.43 | -9.67 | -4.24 | 1263.0 | 2171.0 | 1.718 | 21.03 | 57.88 | 0.8716 | 0.7727 | 4.57 | 210.0 | 570.0 | 20.0 | 6.0 | 0.515 | 0.766 |
| P07_N3_High_V1_Dry | -2.4 | -10.23 | -7.83 | 881.0 | 1740.0 | 1.975 | 11.22 | 27.49 | 0.8913 | 0.8491 | 6.59 | 680.0 | 480.0 | 11.0 | 5.0 | 1.0 | 1.0 |
| P08_N1_Low_V0_Base | -41.58 | -41.94 | -0.36 | 2583.0 | 2106.0 | 0.815 | 4.65 | 13.0 | 0.9549 | 0.8924 | 4.94 | 0.0 | 10.0 | 0.0 | 0.0 | 0.989 | 0.992 |
| P08_N1_Low_V1_Dry | -40.27 | -42.27 | -2.0 | 911.0 | 344.0 | 0.377 | 14.13 | 38.07 | 0.9976 | 0.9586 | 2.38 | 20.0 | 10.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P08_N2_Mid_V0_Base | -43.21 | -41.83 | 1.38 | 2762.0 | 2512.0 | 0.91 | 4.48 | 9.47 | 0.9021 | 0.9657 | 5.23 | 0.0 | 0.0 | 0.0 | 0.0 | 0.979 | 0.983 |
| P08_N2_Mid_V1_Dry | -42.44 | -41.87 | 0.57 | 1321.0 | 436.0 | 0.33 | 16.41 | 39.52 | 0.9185 | 0.9958 | 2.14 | 0.0 | 0.0 | 0.0 | 0.0 | 1.0 | 1.0 |
| P08_N3_High_V0_Base | -39.01 | -41.91 | -2.9 | 2916.0 | 3046.0 | 1.045 | 6.02 | 17.92 | 0.55 | 0.9435 | 5.1 | 0.0 | 0.0 | 0.0 | 0.0 | 0.969 | 0.926 |
| P08_N3_High_V1_Dry | -41.68 | -41.39 | 0.29 | 1932.0 | 679.0 | 0.351 | 21.08 | 42.69 | 0.9119 | 0.9967 | 3.39 | 0.0 | 0.0 | 0.0 | 0.0 | 1.0 | 1.0 |

- Bandas por toma (REF / DUT / diferencia, dB, en 9 bandas 20–60–120–250–500–1k–2k–4k–8k–16k Hz): `_captures/SYSTEM-8/_state/tables_ab.md` y `_state/ab_results.json` (`refBandsDb`, `dutBandsDb`, `bandDiffDb`).
- Salida textual del benchmark (`RMS`, `dRMS`, `EnvCorr`, `corr` de las 160 tomas de la fase 05): `_captures/SYSTEM-8/_ab/05_benchmark.txt` (media de las 160: |ΔRMS| 3.36 dB, EnvCorr 0.808; V2_FilterSweep y V3_AltVar quedan fuera de esta primera tanda).

## 6. Límites, trazabilidad y pendientes

- **Trazabilidad:** REF = VST2 v1.3.3 (corpus, medido con REAPER); DUT = ABDRSYS8 Release actual (`build-headless`, `ABDRSYS8_AbBenchmark.exe` recompilado con `--dump-dut`); la comparación de forma de onda no es posible (no determinismo de fase del VST2, §3.2 de `MEASUREMENTS_SYSTEM8.md`). Hardware real: no medido.
- **Archivos:** `_captures/SYSTEM-8/_ab/05_complex_presets/*.wav` (DUT, 160 WAV float32, fuera de Git), `_ab/05_benchmark.txt`, `_state/ab_results.json`, `_state/tables_ab.md`, `tools/s8_ab_compare.py`, `tools/s8_ab_report.py`, y el flag `--dump-dut` en `ABDRSYS8/Tests/ABDRSYS8AbBenchmark.cpp` (cambio local sin commit). No se tocó `ABDShared/Contracts/` ni se hicieron commits.
- **Límites de esta tanda:** solo V0_Base y V1_Dry en N1–N3 (48 de 160 tomas). `V2_FilterSweep` y `V3_AltVar` y las notas N4/N5 no están en este informe. El motor no recibe Program Change/SysEx; el preset se aplica con CC, igual que en el corpus. El benchmark no envía aftertouch ni CC tras el inicio en estas 48 tomas (solo hay notas y CC de pre-roll), así que N1–N3 son comparables 1:1.
- **Pendientes sugeridos (orden por impacto):** (1) P02/P04/P08 V1 → leyes de filtro (cutoff/resonancia), nivel y contenido armónico del oscilador; (2) P06 → filtro SideBand/Formant/Harmonics; (3) P05 → tiempos del LFO dual y ataque; (4) P07 → exceso de brillo (HPF/cutoff/PWM); (5) efectos en V0 → anchura estéreo y cola de Chorus/Delay/Reverb; (6) extender a V2/V3 y N4/N5 cuando (1)–(5) mejoren.
