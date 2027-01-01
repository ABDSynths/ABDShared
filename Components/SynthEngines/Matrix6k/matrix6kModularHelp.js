/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kModularHelp.js
 * Bilingual help entries (ES/EN) projected into ABDModular/specs/docs/modules_help.json.
 * Strictly < 140 lines.
 */

const DESKTOP_ONLY_NOTE = {
  es: 'Perfil desktop_only: disponible solo en escritorio (VST3/Standalone); no hay objeto equivalente en Ksoloti y la exportación a hardware queda bloqueada.',
  en: 'desktop_only profile: desktop only (VST3/Standalone); there is no equivalent Ksoloti object and hardware export is blocked.',
};

export const MATRIX6K_MODULAR_HELP = {
  matrix6k_dco: {
    summary: {
      es: 'Oscilador DCO de ondas variables (Pulse, Saw/Tri morph, Both, Noise) con Sync y Detune del Oberheim Matrix-6000.',
      en: 'Oberheim Matrix-6000 variable-waveshape DCO (Pulse, Saw/Tri morph, Both, Noise) with Sync and Detune.',
    },
    signalFlow: {
      es: 'Conecta `v_oct` desde MIDI/CV, modula ancho de pulso con `pw_cv` o sincroniza vía `sync_in`; envía `dco1_out` al VCF o VCA.',
      en: 'Patch `v_oct` from MIDI/CV, modulate pulse width via `pw_cv` or hard-sync via `sync_in`; route `dco1_out` to VCF or VCA.',
    },
    tips: {
      es: ['Barre `shape` de 0 a 63 para transformar la onda de diente de sierra en triangular pura.'],
      en: ['Sweep `shape` from 0 to 63 to morph continuously between sawtooth and pure triangle.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  matrix6k_vcf: {
    summary: {
      es: 'Filtro paso-bajo de 4 polos CEM3396 ZDF/TPT con resonancia auto-oscilante y FM lineal de audio del Matrix-6000.',
      en: 'CEM3396 4-pole ZDF/TPT low-pass filter with self-oscillating resonance and audio-rate cutoff FM.',
    },
    signalFlow: {
      es: 'Conecta audio en `vcf_in`, modulación de corte en `cv_in` y audio FM en `fm_in`; saca `out` hacia `matrix6k_vca`.',
      en: 'Patch audio to `vcf_in`, cutoff modulation to `cv_in` and audio-rate FM to `fm_in`; route `out` to `matrix6k_vca`.',
    },
    tips: {
      es: ['Sube `resonance` a 63 para auto-oscilación senoidal afinable vía `v_oct`.'],
      en: ['Push `resonance` to 63 for clean sine self-oscillation tracked via `v_oct`.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  matrix6k_vca: {
    summary: {
      es: 'Mezclador diferencial de 2 entradas y doble etapa VCA (Log + Lin) modelada del Curtis CEM3396.',
      en: 'Differential 2-input mixer and dual Log+Lin VCA stage modeled after the Curtis CEM3396.',
    },
    signalFlow: {
      es: 'Mezcla `in_a` y `in_b` con `mix`, controla ganancia con `cv_in` desde `matrix6k_env` y envía `vca_out` a `audio_out`.',
      en: 'Blend `in_a` and `in_b` via `mix`, modulate amplitude with `cv_in` from `matrix6k_env` and route `vca_out` to `audio_out`.',
    },
    tips: {
      es: ['Combina `vca1_level` como piso logarítmico con `cv_in` para respuesta orgánica de dinámica.'],
      en: ['Use `vca1_level` as the logarithmic floor and `cv_in` for dynamic envelope shaping.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  matrix6k_env: {
    summary: {
      es: 'Envolvente DADSR polifónica del Oberheim Matrix-6000 con Delay, modos DADR/Free-Run y tiempos calibrados.',
      en: 'Oberheim Matrix-6000 polyphonic DADSR envelope with Delay stage, DADR/Free-Run modes and calibrated times.',
    },
    signalFlow: {
      es: 'Dispara `gate` desde MIDI/CV y envía `env1_out` hacia `cv_in` de `matrix6k_vcf` o `matrix6k_vca`.',
      en: 'Trigger `gate` from MIDI/CV and route `env1_out` to `cv_in` on `matrix6k_vcf` or `matrix6k_vca`.',
    },
    tips: {
      es: ['Activa `mode = DADR` para percusiones que ignoran el sustain al completar el decay.'],
      en: ['Switch `mode = DADR` for percussive hits that immediately release after decay.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  matrix6k_lfo: {
    summary: {
      es: 'LFO de 7 formas de onda (Tri, Up/Dn Saw, Square, Random, Noise, Sampled) con Lag y Trigger del Matrix-6000.',
      en: '7-waveform Matrix-6000 LFO (Tri, Up/Dn Saw, Square, Random, Noise, Sampled) with Lag smoothing and Trigger.',
    },
    signalFlow: {
      es: 'Reinicia fase con `sync_in`, muestrea `sample_in` en modo Sampled y saca `lfo1_out` hacia cualquier entrada CV.',
      en: 'Reset phase via `sync_in`, sample `sample_in` in Sampled mode and patch `lfo1_out` to any CV destination.',
    },
    tips: {
      es: ['Activa `lag` sobre ondas Random o Square para transiciones suaves tipo S&H filtrado.'],
      en: ['Enable `lag` on Random or Square waves for smooth slewed modulation.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  matrix6k_ramp: {
    summary: {
      es: 'Generador dual de Rampa lineal disparada por gate y Shaper de Tracking de 5 puntos del Matrix-6000.',
      en: 'Dual Matrix-6000 gate-triggered linear Ramp generator and 5-point Tracking curve shaper.',
    },
    signalFlow: {
      es: 'Dispara `gate` para generar `ramp_out` (0..+1) y conecta cualquier CV en `in_cv` para remapearlo por `track_out`.',
      en: 'Trigger `gate` to generate `ramp_out` (0..+1) and patch any CV into `in_cv` to shape it through `track_out`.',
    },
    tips: {
      es: ['Usa `pt1..pt5` para crear curvas no lineales de velocidad, teclado o barridos de filtro.'],
      en: ['Shape `pt1..pt5` to build custom non-linear response curves for velocity, keyboard or filter sweeps.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
};
