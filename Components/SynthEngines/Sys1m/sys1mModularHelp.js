/**
 * ABDShared — Components/SynthEngines/Sys1m/sys1mModularHelp.js
 * Bilingual help entries (ES/EN) projected into ABDModular/specs/docs/modules_help.json.
 * Strictly < 120 lines.
 */

export const SYS1M_MODULAR_HELP = {
  sys1m_lfo: {
    summary: {
      es: 'LFO de 6 ondas (incluyendo S&H y CHAOS) con Fade Time, Key Trig y rango calibrado hasta 196 Hz del Roland SYSTEM-1m.',
      en: '6-wave LFO (including S&H and CHAOS) with Fade Time, Key Trig and hardware-calibrated range up to 196 Hz.',
    },
    signalFlow: {
      es: 'Conecta `out` a cualquier entrada CV (`cutoff_cv`, `lfo_in`, `color_cv`); envía un disparo a `sync_in` para reiniciar la fase y Fade Time.',
      en: 'Patch `out` to any CV input (`cutoff_cv`, `lfo_in`, `color_cv`); send a gate/trigger to `sync_in` to reset phase and Fade Time.',
    },
    tips: {
      es: ['Usa la onda CHAOS para deriva orgánica lenta o sube Rate por encima de 20 Hz para modulación en rango de audio.'],
      en: ['Use CHAOS for smooth random drift or push Rate above 20 Hz for audio-rate modulation.'],
    },
  },
  sys1m_osc: {
    summary: {
      es: 'Oscilador ACB genérico de 12 formas de onda (STD + EXT), Color, Cross Mod, Ring Mod, Hard Sync y sub-osciladores -1/-2 octavas.',
      en: 'Generic ACB oscillator with 12 waveforms (STD + EXT), Color, Cross Mod, Ring Mod, Hard Sync and -1/-2 octave sub outputs.',
    },
    signalFlow: {
      es: 'Conecta `v_oct` desde MIDI/CV o secuenciador y saca `out`, `sub_1` y `sub_2` hacia `sys1m_mixer` o `sys1m_vcf`.',
      en: 'Send `v_oct` from MIDI/CV or sequencer and route `out`, `sub_1` and `sub_2` into `sys1m_mixer` or `sys1m_vcf`.',
    },
    tips: {
      es: ['Instancia dos `sys1m_osc` para recrear OSC 1 + OSC 2 con Cross Mod o Hard Sync entre ambos.'],
      en: ['Instantiate two `sys1m_osc` modules to recreate OSC 1 + OSC 2 with Cross Mod or Hard Sync.'],
    },
  },
  sys1m_mixer: {
    summary: {
      es: 'Mezclador de 3 entradas (OSC 1, OSC 2, SUB/EXT) con la curva logarítmica calibrada del SYSTEM-1m y generador de ruido White/Pink.',
      en: '3-input mixer (OSC 1, OSC 2, SUB/EXT) using the calibrated SYSTEM-1m gain law plus internal White/Pink noise generator.',
    },
    signalFlow: {
      es: 'Conecta los osciladores en `in_1`, `in_2` y `in_sub` (o EXT) y lleva `out` hacia `sys1m_vcf`.',
      en: 'Patch oscillators into `in_1`, `in_2` and `in_sub` (or EXT) and send `out` to `sys1m_vcf`.',
    },
    tips: {
      es: ['Sube `noise` aunque no haya cables en `in_sub` para añadir aire blanco o rosa al filtro.'],
      en: ['Raise `noise` even with unpatched inputs to blend white or pink noise into the filter.'],
    },
  },
  sys1m_pitch_env: {
    summary: {
      es: 'Envolvente AD bipolar de Pitch con las curvas calibradas de ataque y decaimiento del Roland SYSTEM-1m.',
      en: 'Bipolar AD pitch envelope using the hardware-calibrated attack and decay laws of the Roland SYSTEM-1m.',
    },
    signalFlow: {
      es: 'Dispara `gate` desde MIDI/CV y conecta `out` a `v_oct` o `color_cv` del oscilador.',
      en: 'Trigger `gate` from MIDI/CV and patch `out` into an oscillator `v_oct` or `color_cv`.',
    },
    tips: {
      es: ['Con `attack` al mínimo y `decay` corto crea transientes percusivos de bajo o bombos analógicos.'],
      en: ['Set `attack` to minimum with a short `decay` for punchy bass transients or analog kicks.'],
    },
  },
  sys1m_vcf: {
    summary: {
      es: 'Filtro Ladder ZDF/TPT 24/12 dB con HPF en serie, entrada EXT IN y las LUTs calibradas de corte y seguimiento de teclado.',
      en: '24/12 dB ZDF/TPT Ladder filter with series HPF, EXT IN and hardware-calibrated cutoff and key-follow curves.',
    },
    signalFlow: {
      es: 'Entra por `in` (y opcionalmente `ext_in`), modula con `cutoff_cv` / `lfo_in` / `v_oct` y envía `out` hacia `sys1m_vca`.',
      en: 'Feed audio into `in` (and `ext_in`), modulate via `cutoff_cv` / `lfo_in` / `v_oct` and route `out` to `sys1m_vca`.',
    },
    tips: {
      es: ['Activa `-12 dB` para pads abiertos y `-24 dB` para bajos ácidos con resonancia alta.'],
      en: ['Select `-12 dB` for open pads and `-24 dB` for resonant acid basslines.'],
    },
  },
  sys1m_env: {
    summary: {
      es: 'Envolvente ADSR polifónica compartida (curva AMP o FILTER calibradas del SYSTEM-1m) para filtro o amplificador.',
      en: 'Shared polyphonic ADSR envelope with selectable SYSTEM-1m AMP or FILTER hardware curves.',
    },
    signalFlow: {
      es: 'Conecta `gate` desde MIDI/CV y envía `out` a `cutoff_cv` del VCF o `amp_cv` del VCA.',
      en: 'Patch `gate` from MIDI/CV and route `out` to VCF `cutoff_cv` or VCA `amp_cv`.',
    },
    tips: {
      es: ['Selecciona `FILTER` en el ajuste fino para replicar la respuesta exacta de la envolvente de filtro original.'],
      en: ['Switch `Curve` to `FILTER` in the detail drawer to match the original hardware filter envelope response.'],
    },
  },
  sys1m_vca: {
    summary: {
      es: 'Etapa VCA polifónica del Roland SYSTEM-1m (Tone/Crusher disponibles como algoritmo #96 en el rack FX).',
      en: 'Polyphonic VCA stage of the Roland SYSTEM-1m (Tone/Crusher lives in FX Rack algorithm #96).',
    },
    signalFlow: {
      es: 'Conecta la salida del filtro en `in`, la envolvente en `amp_cv` y envía `out` hacia `sys1m_scatter` o `fx_rack_io`.',
      en: 'Patch filter audio into `in`, envelope into `amp_cv` and route `out` to `sys1m_scatter` or `fx_rack_io`.',
    },
    tips: {
      es: ['Combínalo con `fx_rack_io` usando el algoritmo #96 (`Tone/Crusher`) para recrear la etapa AMP completa.'],
      en: ['Pair with `fx_rack_io` algorithm #96 (`Tone/Crusher`) to recreate the full hardware AMP stage.'],
    },
  },
  sys1m_scatter: {
    summary: {
      es: 'Procesador rítmico AIRA Scatter de 16 pasos (gate, stutter, reverse, pitch y glitch) del Roland SYSTEM-1.',
      en: '16-step AIRA Scatter rhythmic processor (gate, stutter, reverse, pitch and glitch) from the Roland SYSTEM-1.',
    },
    signalFlow: {
      es: 'Inserta `in_l`/`in_r` tras el VCA y conecta `out_l`/`out_r` hacia `fx_rack_io` o `audio_out`.',
      en: 'Insert `in_l`/`in_r` after the VCA and route `out_l`/`out_r` to `fx_rack_io` or `audio_out`.',
    },
    tips: {
      es: ['Usa `depth_cv` con un LFO lento o secuenciador para variar dinámicamente la intensidad del tartamudeo rítmico.'],
      en: ['Modulate `depth_cv` from a slow LFO or sequencer for evolving rhythmic stutter variations.'],
    },
  },
};
