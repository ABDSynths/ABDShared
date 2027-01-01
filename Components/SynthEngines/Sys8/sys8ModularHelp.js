/**
 * ABDShared — Components/SynthEngines/Sys8/sys8ModularHelp.js
 * Bilingual help entries (ES/EN) projected into ABDModular/specs/docs/modules_help.json.
 * Strictly < 155 lines.
 */

const DESKTOP_ONLY_NOTE = {
  es: 'Perfil desktop_only: disponible solo en escritorio (VST3/Standalone); no hay objeto equivalente en Ksoloti y la exportación a hardware queda bloqueada.',
  en: 'desktop_only profile: desktop only (VST3/Standalone); there is no equivalent Ksoloti object and hardware export is blocked.',
};

export const SYS8_MODULAR_HELP = {
  sys8_lfo: {
    summary: {
      es: 'LFO de 6 ondas y 3 variaciones (incluyendo S&H y RND) con Fade Time, Key Trig y Trig Env del Roland SYSTEM-8.',
      en: '6-wave, 3-variation LFO (including S&H and RND) with Fade Time, Key Trig and Trig Env from the Roland SYSTEM-8.',
    },
    signalFlow: {
      es: 'Conecta `lfo_out` a `filter_lfo_in` o entradas CV; dispara `sync_in` para reiniciar fase.',
      en: 'Patch `lfo_out` into `filter_lfo_in` or CV inputs; trigger `sync_in` to reset phase.',
    },
    tips: {
      es: ['Usa las variaciones V2/V3 para formas asimétricas y modulación sutil de amplitud.'],
      en: ['Use variations V2/V3 for asymmetric waveforms and subtle amplitude modulation.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_osc1: {
    summary: {
      es: 'Oscilador 1 ACB del Roland SYSTEM-8 con 6 ondas base, 4 variaciones morfeables, Color y Cross Mod.',
      en: 'Roland SYSTEM-8 ACB Oscillator 1 with 6 waveforms, 4 morphable variations, Color and Cross Mod.',
    },
    signalFlow: {
      es: 'Conecta `v_oct` desde MIDI/CV y envía `out` a `sys8_mixer` (`in_1`); `osc1_mod_in` modula Color/Pitch.',
      en: 'Send `v_oct` from MIDI/CV and route `out` to `sys8_mixer` (`in_1`); `osc1_mod_in` modulates Color/Pitch.',
    },
    tips: {
      es: ['Sube Variation a V2–V4 y barre Color para activar los armónicos morfeables del motor SYS-8.'],
      en: ['Switch Variation to V2–V4 and sweep Color to unlock the morphable SYS-8 harmonics.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_osc2: {
    summary: {
      es: 'Oscilador 2 ACB del Roland SYSTEM-8 con 4 variaciones morfeables, Color, Ring Mod y Hard Sync.',
      en: 'Roland SYSTEM-8 ACB Oscillator 2 with 4 morphable variations, Color, Ring Mod and Hard Sync.',
    },
    signalFlow: {
      es: 'Conecta `v_oct` y opcionalmente `osc2_sync_in`; saca `osc2_out` hacia `sys8_mixer` (`in_2`).',
      en: 'Patch `v_oct` and optional `osc2_sync_in`; route `osc2_out` to `sys8_mixer` (`in_2`).',
    },
    tips: {
      es: ['Combina `sync` con `coarse` alto y modulación de envolvente para leads metálicos clásicos.'],
      en: ['Combine `sync` with positive `coarse` and envelope modulation for classic metallic sync leads.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_osc3: {
    summary: {
      es: 'Oscilador 3 / Sub-oscilador del Roland SYSTEM-8 con ondas SIN/TRI en 0, -1 y -2 octavas, Color y Tune.',
      en: 'Roland SYSTEM-8 Oscillator 3 / Sub with SIN/TRI waveforms at 0, -1 and -2 octaves, Color and Tune.',
    },
    signalFlow: {
      es: 'Conecta `v_oct` desde MIDI/CV y envía `out` hacia `sys8_mixer` (`in_3`).',
      en: 'Patch `v_oct` from MIDI/CV and route `out` to `sys8_mixer` (`in_3`).',
    },
    tips: {
      es: ['Usa `SIN-2` o `TRI-1` para reforzar el subgrave sin ensuciar los medios.'],
      en: ['Use `SIN-2` or `TRI-1` to add clean sub-bass weight without muddying the mids.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_mixer: {
    summary: {
      es: 'Mezclador de 4 canales (OSC1, OSC2, OSC3, Noise White/Pink) con saturación de bus calibrada del SYSTEM-8.',
      en: '4-channel mixer (OSC1, OSC2, OSC3, White/Pink Noise) with calibrated SYSTEM-8 bus saturation.',
    },
    signalFlow: {
      es: 'Conecta los osciladores en `in_1`, `in_2`, `in_3` y envía `mix_out` hacia `sys8_vcf` (`in`).',
      en: 'Patch oscillators into `in_1`, `in_2`, `in_3` and route `mix_out` to `sys8_vcf` (`in`).',
    },
    tips: {
      es: ['Empujar varios osciladores al máximo aplica compresión suave de bus como en el VST2/hardware.'],
      en: ['Driving multiple oscillators high engages soft bus compression matching the SYSTEM-8 mixer.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_pitch_env: {
    summary: {
      es: 'Envolvente AD bipolar de Pitch con curvas calibradas de ataque y decaimiento del Roland SYSTEM-8.',
      en: 'Bipolar AD Pitch envelope with hardware-calibrated attack and decay curves from the Roland SYSTEM-8.',
    },
    signalFlow: {
      es: 'Dispara `gate` desde MIDI/CV y envía `penv_out` a `v_oct` de los osciladores.',
      en: 'Trigger `gate` from MIDI/CV and patch `penv_out` to oscillator `v_oct` inputs.',
    },
    tips: {
      es: ['Con `attack` mínimo y `decay` corto aporta pegada percusiva en bajos y bombos.'],
      en: ['Keep `attack` at minimum with short `decay` for punchy bass attacks or synth kicks.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_vcf: {
    summary: {
      es: 'Filtro multimodo del SYSTEM-8 con 6 tipos, 8 variaciones (Ladder, Formant, Sideband), HPF en serie y seguimiento.',
      en: 'SYSTEM-8 multimode filter with 6 types, 8 variations (Ladder, Formant, Sideband), series HPF and key follow.',
    },
    signalFlow: {
      es: 'Entra audio por `in`, modula con `filter_lfo_in` / `filter_env_in` / `v_oct` y saca `out` a `sys8_vca`.',
      en: 'Feed audio into `in`, modulate via `filter_lfo_in` / `filter_env_in` / `v_oct` and route `out` to `sys8_vca`.',
    },
    tips: {
      es: ['Prueba `filter_variation` V6 para barridos formánticos y V4 para respuestas híbridas de 12 dB.'],
      en: ['Try `filter_variation` V6 for vocal formant sweeps and V4 for 12 dB hybrid filter shapes.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_env: {
    summary: {
      es: 'Envolvente ADSR polifónica compartida con curvas calibradas AMP y FILTER del Roland SYSTEM-8.',
      en: 'Shared polyphonic ADSR envelope with calibrated SYSTEM-8 AMP and FILTER response curves.',
    },
    signalFlow: {
      es: 'Dispara `gate` desde MIDI/CV y envía `aenv_out` a `filter_env_in` del VCF o `amp_env_in` del VCA.',
      en: 'Trigger `gate` from MIDI/CV and route `aenv_out` to VCF `filter_env_in` or VCA `amp_env_in`.',
    },
    tips: {
      es: ['Alterna `curve` entre `AMP` y `FILTER` en el panel extendido según el destino de modulación.'],
      en: ['Switch `curve` between `AMP` and `FILTER` in the detail drawer to match the target stage.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_vca: {
    summary: {
      es: 'Etapa VCA polifónica del Roland SYSTEM-8 con control de Level, Tone (tilt) y sensibilidad a velocidad.',
      en: 'Polyphonic VCA stage of the Roland SYSTEM-8 with Level, Tone (tilt) and velocity sensitivity.',
    },
    signalFlow: {
      es: 'Conecta la salida del VCF en `in`, la envolvente en `amp_env_in` y envía `main_out` a `sys8_fx` o `audio_out`.',
      en: 'Patch VCF output to `in`, envelope to `amp_env_in` and route `main_out` to `sys8_fx` or `audio_out`.',
    },
    tips: {
      es: ['Ajusta `tone` positivo para realzar brillo o negativo para redondear graves.'],
      en: ['Push `tone` positive for crisp presence or negative for warm low-end emphasis.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
  sys8_fx: {
    summary: {
      es: 'Bus triple de efectos estéreo del SYSTEM-8: 6 pedales (OD/DS/MT/FZ/CR/PH), 6 Delay/Chorus y 6 Reverbs.',
      en: 'Triple stereo FX bus from the SYSTEM-8: 6 MFX pedals, 6 Delay/Chorus modes and 6 Reverb algorithms.',
    },
    signalFlow: {
      es: 'Inserta `in_l`/`in_r` tras el VCA y conecta `out_l`/`out_r` hacia `audio_out`.',
      en: 'Insert `in_l`/`in_r` after the VCA and route `out_l`/`out_r` to `audio_out`.',
    },
    tips: {
      es: ['Combina Delay+Chorus (`DLY+CH`) con `HALL1` o `PLATE` para pads estéreo amplios.'],
      en: ['Pair Delay+Chorus (`DLY+CH`) with `HALL1` or `PLATE` for wide stereo pads.'],
    },
    ksolotiNote: DESKTOP_ONLY_NOTE,
  },
};
