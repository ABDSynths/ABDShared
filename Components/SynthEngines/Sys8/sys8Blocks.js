/**
 * ABDShared — Components/SynthEngines/Sys8/sys8Blocks.js
 * Block rows & suprablocks for Roland SYSTEM-8 (sys8_synth) UnitKit v3 panel.
 * Strictly < 150 lines. 0 #hex/rgb literals.
 */

import { sec } from './sys8ParamSpecs.js';

export const SYS8_SUPRABLOCKS = [
  { id: 'oscillators', title: 'OSCILLATORS', titleEs: 'OSCILADORES', mode: 'tabs', blocks: ['osc1', 'osc2', 'osc3'] },
  { id: 'envelopes', title: 'PITCH ENV & FILTER', titleEs: 'ENV PITCH Y FILTRO', mode: 'tabs', blocks: ['pitch_env', 'filter'] },
];

export const SYS8_BLOCK_ROWS = [
  {
    row: 'sources',
    sections: [
      sec('lfo', 'LFO', 'LFO',
        [['lfo_rate', { size: 'md' }], 'lfo_fade_time', 'lfo_pitch', 'lfo_filter', 'lfo_amp', ['lfo_wave', { wide: true }], 'lfo_variation'],
        ['lfo_key_trig', 'lfo_trig_env']),
      sec('osc1', 'OSC 1', 'OSC 1',
        [['osc1_color', { size: 'md' }], 'osc1_cross_mod', 'osc1_octave', ['osc1_wave', { wide: true }], 'osc1_variation'],
        ['osc1_coarse_tune', 'osc1_fine_tune', 'osc1_mod']),
      sec('osc2', 'OSC 2', 'OSC 2',
        [['osc2_color', { size: 'md' }], 'osc2_fine_tune', 'osc2_octave', ['osc2_wave', { wide: true }], 'osc2_variation'],
        ['osc2_coarse_tune', 'osc2_mod', 'osc2_ring', 'osc2_sync']),
      sec('osc3', 'OSC 3 / SUB', 'OSC 3 / SUB',
        ['osc3_color', 'osc3_tune', ['osc3_wave', { wide: true }]],
        []),
    ],
  },
  {
    row: 'shaping',
    sections: [
      sec('mixer', 'MIXER', 'MEZCLADOR',
        ['mixer_osc1_level', 'mixer_osc2_level', 'mixer_osc3_level', 'mixer_noise_level', 'mixer_noise_type'],
        []),
      sec('pitch_env', 'PITCH ENV', 'ENV PITCH',
        ['pitch_env_amount', 'pitch_env_attack', 'pitch_env_decay'],
        []),
      sec('filter', 'FILTER (VCF)', 'FILTRO (VCF)',
        [['filter_cutoff', { size: 'lg' }], ['filter_resonance', { size: 'md' }], 'hpf_cutoff', 'filter_env', 'filter_key', ['filter_type', { wide: true }], 'filter_variation'],
        ['filter_attack', 'filter_decay', 'filter_sustain', 'filter_release', 'filter_velocity_sens']),
    ],
  },
  {
    row: 'output',
    sections: [
      sec('amp', 'AMP (VCA)', 'AMP (VCA)',
        ['amp_level', 'amp_tone', 'amp_attack', 'amp_decay', 'amp_sustain', 'amp_release'],
        ['amp_velocity_sens']),
      sec('effects', 'EFFECTS', 'EFECTOS',
        ['effects_type', 'effects_depth', 'delay_chorus_type', 'delay_chorus_level', 'reverb_type', 'reverb_level'],
        [
          'effects_tone', 'delay_chorus_time', 'reverb_time',
          'dlyfeedback', 'dlyhicut', 'dlyhdmp', 'dlyhdmpf', 'dlyldmp', 'dlyldmpf', 'dlydirlev', 'tap_time',
          'chpredly', 'chlocut', 'chhicut',
          'flmanual', 'flreso', 'fllocut',
          'reverb_pre_delay', 'reverb_low_cut', 'reverb_high_cut', 'reverb_density', 'reverb_direct_level',
        ]),
      sec('voice', 'VOICE / CTRL', 'VOZ Y CTRL',
        [['mono', { wide: true }], 'legato', 'portamento_time', 'condition', 'chord_memory'],
        [
          'bend_range', 'bend_gain', 'bend_sens_pitch', 'bend_sens_filter',
          'mod_sens_pitch', 'mod_sens_filter', 'octave_shift', 'transpose',
          'patch_tempo', 'tempo_sync', 'velocity_off', 'master_tune',
        ]),
    ],
  },
  {
    row: 'play_system',
    sections: [
      sec('arp_seq', 'ARP & SEQUENCER', 'ARP Y SECUENCIADOR',
        ['arp_on_off', ['arp_type', { wide: true }], ['arp_step', { wide: true }], 'key_hold'],
        [
          'seq_scale', 'seq_play_mode', 'seq_gate', 'seq_shuffle',
          'seq_step_length', 'seq_first_step', 'seq_last_step',
          'seq_default_gate', 'seq_transpose_playback', 'seq_part_mute',
        ]),
      sec('performance', 'PERFORMANCE', 'PERFORMANCE',
        ['perf_mode', 'perf_level', 'part_balance', 'perf_tempo'],
        [
          'tempo_src', 'arp_src', 'arp_dst', 'prm_src_input', 'ref_note',
          'cvgate_out_src_perf', 'bend_range_perf', 'portamento_perf',
          'portamento_time_perf', 'input_voc_carrier',
        ]),
      sec('part_edit', 'PART EDIT', 'EDICION DE PARTE',
        ['part_patch', 'part_level', 'part_pan', 'part_octave'],
        [
          'part_range_lower', 'part_range_upper', 'part_transpose', 'part_fine_tune',
          'part_rx_bend', 'part_rx_mod', 'part_rx_hold', 'part_rx_express',
        ]),
      sec('system', 'SYSTEM / VOCODER / CV', 'SISTEMA / VOCODER / CV',
        ['input_voc_formant', 'input_voc_consonant', 'input_voc_balance', 'output_gain', 'boost_mode'],
        [
          'input_gain', 'input_tempo_sync',
          'fixed_velo', 'velo_crv', 'velo_offset', 'hold_polarity', 'exp_polarity', 'local_sw',
          'patch_tempo_system', 'tempo_sync_system', 'rx_startstop', 'sync_output',
          'device_id', 'remote_kbd', 'omni_mode', 'patch_ch', 'perf_ch', 'upper_ch', 'lower_ch',
          'usbmidi_thru', 'soft_thru', 'tx_rx_prog_chg', 'tx_rx_bank_sel', 'tx_rx_edit_data',
          'cvgate_scale', 'cvgate_fine_tune', 'cvgate_ref_note', 'cvgate_src_system',
          'cvgate_bend_range', 'cvgate_portamento', 'cvgate_porttime',
          'lcd_contrast', 'knob_led', 'led_bright', 'auto_off',
          'startup', 'startuppat', 'startupprf', 'knob_mode', 'led_demo',
        ]),
    ],
  },
];

export function buildSys8Blocks() {
  return SYS8_BLOCK_ROWS.flatMap((r) => r.sections);
}
