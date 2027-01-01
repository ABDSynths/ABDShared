/**
 * ABDShared — Components/SynthEngines/Sys8/sys8ModularExport.js
 * Declarative projection from SYS8_BLOCK_ROWS + exposeIn ports -> 10 ABDModular specs.
 * Strictly < 175 lines.
 */

import { SYS8_MODULAR_HELP } from './sys8ModularHelp.js';

export const SYS8_MODULAR_EXPORT = [
  {
    id: 'sys8_lfo',
    blockId: 'lfo',
    metadata: {
      name: 'SYS-8 LFO', family: 'lfo', version: '1.0.0',
      description: 'LFO de 6 ondas y 3 variaciones con Fade Time, Key Trig y Trig Env del Roland SYSTEM-8.',
      tags: ['lfo', 'mod', 'roland', 'system-8', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_lfo,
    params: [
      { id: 'rate', source: 'lfo_rate', label: 'Rate', min: 0, max: 1, default: 0.33, step: 0.01, units: '' },
      { id: 'fade', source: 'lfo_fade_time', label: 'Fade', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'wave', source: 'lfo_wave', label: 'Wave', widget: 'segmented' },
      { id: 'variation', source: 'lfo_variation', label: 'Var', widget: 'segmented' },
      { id: 'key_trig', source: 'lfo_key_trig', label: 'Key Trig', widget: 'toggle', tier: 'expanded' },
      { id: 'trig_env', source: 'lfo_trig_env', label: 'Trig Env', widget: 'toggle', tier: 'expanded' },
    ],
  },
  {
    id: 'sys8_osc1',
    blockId: 'osc1',
    metadata: {
      name: 'SYS-8 OSC 1', family: 'osc', version: '1.0.0',
      description: 'Oscilador 1 ACB con 6 ondas, 4 variaciones morfeables, Color y Cross Mod del Roland SYSTEM-8.',
      tags: ['osc', 'roland', 'system-8', 'acb', 'supersaw', 'crossmod'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_osc1,
    params: [
      { id: 'color', source: 'osc1_color', label: 'Color', min: 0, max: 1, default: 0.25, step: 0.01, units: '' },
      { id: 'cross_mod', source: 'osc1_cross_mod', label: 'Cross Mod', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'octave', source: 'osc1_octave', label: 'Octave', widget: 'segmented' },
      { id: 'wave', source: 'osc1_wave', label: 'Wave', widget: 'segmented' },
      { id: 'variation', source: 'osc1_variation', label: 'Var', widget: 'segmented' },
      { id: 'coarse', source: 'osc1_coarse_tune', label: 'Coarse', min: -11, max: 11, default: 0, step: 1, units: 'st', tier: 'expanded' },
      { id: 'fine', source: 'osc1_fine_tune', label: 'Fine', min: -100, max: 100, default: 0, step: 1, units: 'ct', tier: 'expanded' },
    ],
  },
  {
    id: 'sys8_osc2',
    blockId: 'osc2',
    metadata: {
      name: 'SYS-8 OSC 2', family: 'osc', version: '1.0.0',
      description: 'Oscilador 2 ACB con 4 variaciones morfeables, Color, Ring Mod y Hard Sync del Roland SYSTEM-8.',
      tags: ['osc', 'roland', 'system-8', 'acb', 'sync', 'ringmod'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_osc2,
    params: [
      { id: 'color', source: 'osc2_color', label: 'Color', min: 0, max: 1, default: 0.25, step: 0.01, units: '' },
      { id: 'fine', source: 'osc2_fine_tune', label: 'Fine', min: -100, max: 100, default: 0, step: 1, units: 'ct' },
      { id: 'octave', source: 'osc2_octave', label: 'Octave', widget: 'segmented' },
      { id: 'wave', source: 'osc2_wave', label: 'Wave', widget: 'segmented' },
      { id: 'variation', source: 'osc2_variation', label: 'Var', widget: 'segmented' },
      { id: 'coarse', source: 'osc2_coarse_tune', label: 'Coarse', min: -11, max: 11, default: 0, step: 1, units: 'st', tier: 'expanded' },
      { id: 'ring', source: 'osc2_ring', label: 'Ring Mod', widget: 'toggle', tier: 'expanded' },
      { id: 'sync', source: 'osc2_sync', label: 'Sync', widget: 'toggle', tier: 'expanded' },
    ],
  },
  {
    id: 'sys8_osc3',
    blockId: 'osc3',
    metadata: {
      name: 'SYS-8 OSC 3', family: 'osc', version: '1.0.0',
      description: 'Oscilador 3 / Sub SIN-TRI con Color y Tune del Roland SYSTEM-8.',
      tags: ['osc', 'sub', 'roland', 'system-8', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_osc3,
    params: [
      { id: 'color', source: 'osc3_color', label: 'Color', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'tune', source: 'osc3_tune', label: 'Tune', min: -1200, max: 1200, default: 0, step: 1, units: 'ct' },
      { id: 'wave', source: 'osc3_wave', label: 'Wave', widget: 'segmented' },
    ],
  },
  {
    id: 'sys8_mixer',
    blockId: 'mixer',
    metadata: {
      name: 'SYS-8 MIXER', family: 'utility', version: '1.0.0',
      description: 'Mezclador de 4 canales (OSC1, OSC2, OSC3, Noise White/Pink) del Roland SYSTEM-8.',
      tags: ['mixer', 'noise', 'roland', 'system-8', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_mixer,
    params: [
      { id: 'osc1', source: 'mixer_osc1_level', label: 'OSC 1', min: 0, max: 1, default: 0.78, step: 0.01, units: '' },
      { id: 'osc2', source: 'mixer_osc2_level', label: 'OSC 2', min: 0, max: 1, default: 0.35, step: 0.01, units: '' },
      { id: 'osc3', source: 'mixer_osc3_level', label: 'OSC 3', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'noise', source: 'mixer_noise_level', label: 'Noise', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'noise_type', source: 'mixer_noise_type', label: 'Noise Type', widget: 'segmented', choiceLabels: ['Pink', 'White'] },
    ],
  },
  {
    id: 'sys8_pitch_env',
    blockId: 'pitch_env',
    metadata: {
      name: 'SYS-8 PITCH ENV', family: 'env', version: '1.0.0',
      description: 'Envolvente AD bipolar de Pitch calibrada del Roland SYSTEM-8.',
      tags: ['env', 'pitch', 'ad', 'roland', 'system-8', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_pitch_env,
    params: [
      { id: 'amount', source: 'pitch_env_amount', label: 'Env', min: -1, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'attack', source: 'pitch_env_attack', label: 'Attack', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'decay', source: 'pitch_env_decay', label: 'Decay', min: 0, max: 1, default: 0.16, step: 0.01, units: '' },
    ],
  },
  {
    id: 'sys8_vcf',
    blockId: 'filter',
    metadata: {
      name: 'SYS-8 VCF', family: 'filter', version: '1.0.0',
      description: 'Filtro multimodo de 6 tipos y 8 variaciones con HPF en serie del Roland SYSTEM-8.',
      tags: ['filter', 'vcf', 'roland', 'system-8', 'acb', 'hpf'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_vcf,
    params: [
      { id: 'cutoff', source: 'filter_cutoff', label: 'Cutoff', min: 0, max: 1, default: 0.71, step: 0.01, units: '' },
      { id: 'resonance', source: 'filter_resonance', label: 'Resonance', min: 0, max: 1, default: 0.16, step: 0.01, units: '' },
      { id: 'hpf', source: 'hpf_cutoff', label: 'HPF', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'env_amt', source: 'filter_env', label: 'Env Amt', min: -1, max: 1, default: 0.19, step: 0.01, units: '' },
      { id: 'key_track', source: 'filter_key', label: 'Key', min: -1, max: 1, default: 0, step: 0.01, units: '', tier: 'expanded' },
      { id: 'type', source: 'filter_type', label: 'Type', widget: 'segmented' },
      { id: 'variation', source: 'filter_variation', label: 'Var', widget: 'segmented' },
    ],
  },
  {
    id: 'sys8_env',
    blockId: 'env',
    metadata: {
      name: 'SYS-8 ENV', family: 'env', version: '1.0.0',
      description: 'Envolvente ADSR polifónica compartida con curvas calibradas AMP y FILTER del Roland SYSTEM-8.',
      tags: ['env', 'adsr', 'roland', 'system-8', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_env,
    params: [
      { id: 'attack', source: 'amp_attack', label: 'Attack', min: 0, max: 1, default: 0.02, step: 0.01, units: '' },
      { id: 'decay', source: 'amp_decay', label: 'Decay', min: 0, max: 1, default: 0.35, step: 0.01, units: '' },
      { id: 'sustain', source: 'amp_sustain', label: 'Sustain', min: 0, max: 1, default: 0.71, step: 0.01, units: '' },
      { id: 'release', source: 'amp_release', label: 'Release', min: 0, max: 1, default: 0.27, step: 0.01, units: '' },
      { id: 'curve', label: 'Curve', default: 0, widget: 'segmented', tier: 'expanded', choices: ['AMP', 'FILTER'] },
    ],
  },
  {
    id: 'sys8_vca',
    blockId: 'amp',
    metadata: {
      name: 'SYS-8 VCA', family: 'vca', version: '1.0.0',
      description: 'Etapa VCA polifónica con Level, Tone tilt y velocidad del Roland SYSTEM-8.',
      tags: ['vca', 'amp', 'roland', 'system-8', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_vca,
    params: [
      { id: 'level', source: 'amp_level', label: 'Level', min: 0, max: 1, default: 0.82, step: 0.01, units: '' },
      { id: 'tone', source: 'amp_tone', label: 'Tone', min: -1, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'vel_sens', source: 'amp_velocity_sens', label: 'Vel Sens', min: 0, max: 1, default: 0, step: 0.01, units: '', tier: 'expanded' },
    ],
  },
  {
    id: 'sys8_fx',
    blockId: 'effects',
    metadata: {
      name: 'SYS-8 FX', family: 'fx', version: '1.0.0',
      description: 'Bus triple de efectos estéreo (6 Pedales, 6 Delay/Chorus, 6 Reverb) del Roland SYSTEM-8.',
      tags: ['fx', 'delay', 'chorus', 'reverb', 'roland', 'system-8', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS8_MODULAR_HELP.sys8_fx,
    params: [
      { id: 'fx_type', source: 'effects_type', label: 'MFX', widget: 'segmented' },
      { id: 'fx_depth', source: 'effects_depth', label: 'MFX Depth', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'fx_tone', source: 'effects_tone', label: 'MFX Tone', min: -1, max: 1, default: 0, step: 0.01, units: '', tier: 'expanded' },
      { id: 'dly_type', source: 'delay_chorus_type', label: 'Dly/Cho', widget: 'segmented' },
      { id: 'dly_level', source: 'delay_chorus_level', label: 'Dly Lvl', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'dly_time', source: 'delay_chorus_time', label: 'Dly Time', min: 0, max: 1, default: 0.38, step: 0.01, units: '', tier: 'expanded' },
      { id: 'rev_type', source: 'reverb_type', label: 'Reverb', widget: 'segmented' },
      { id: 'rev_level', source: 'reverb_level', label: 'Rev Lvl', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'rev_time', source: 'reverb_time', label: 'Rev Time', min: 0, max: 1, default: 0.71, step: 0.01, units: '', tier: 'expanded' },
    ],
  },
];
