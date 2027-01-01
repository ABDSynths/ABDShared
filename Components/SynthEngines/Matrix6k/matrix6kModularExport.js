/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kModularExport.js
 * Declarative projection from matrix6kBlockCatalog -> 6 ABDModular specs.
 * Strictly < 150 lines.
 */

import { MATRIX6K_MODULAR_HELP } from './matrix6kModularHelp.js';

const port = (id, label, direction, type) => ({ id, label, direction, type });

export const MATRIX6K_MODULAR_EXPORT = [
  {
    // merge: matrix6k_dco unifies the dual-mode CEM3396 converter (dco1+dco2) with detune/noise into one reusable Eurorack oscillator module.
    id: 'matrix6k_dco',
    blockId: 'dco1',
    metadata: {
      name: 'MTRX-6K DCO', family: 'osc', version: '1.0.0',
      description: 'Oscilador DCO de ondas variables (Pulse, Saw/Tri morph, Both, Noise) con Sync y Detune del Oberheim Matrix-6000.',
      tags: ['osc', 'dco', 'oberheim', 'matrix-6000', 'cem3396', 'sync'],
      defaultSkin: 'industrial',
    },
    help: MATRIX6K_MODULAR_HELP.matrix6k_dco,
    ports: [
      port('v_oct', 'V/OCT', 'in', 'cv'),
      port('pw_cv', 'PW CV', 'in', 'cv'),
      port('sync_in', 'SYNC IN', 'in', 'audio'),
      port('dco1_out', 'OUT', 'out', 'audio'),
    ],
    params: [
      { id: 'freq', source: 'dco1_freq', label: 'Freq', min: 0, max: 63, default: 0, step: 1, units: 'st' },
      { id: 'shape', source: 'dco1_shape', label: 'Shape', min: 0, max: 63, default: 0, step: 1, units: '' },
      { id: 'pw', source: 'dco1_pw', label: 'PW', min: 0, max: 63, default: 31, step: 1, units: '' },
      { id: 'waves', source: 'dco1_waves', label: 'Waves', widget: 'segmented' },
      { id: 'sync_mode', source: 'sync_mode', label: 'Sync', widget: 'segmented' },
      { id: 'detune', source: 'dco2_detune', label: 'Detune', min: -31, max: 31, default: 0, step: 1, units: '', tier: 'expanded' },
      { id: 'noise', label: 'Noise', min: 0, max: 1, default: 0, step: 1, widget: 'toggle', tier: 'expanded' },
    ],
  },
  {
    id: 'matrix6k_vcf',
    blockId: 'vcf_vca',
    metadata: {
      name: 'MTRX-6K VCF', family: 'filter', version: '1.0.0',
      description: 'Filtro paso-bajo de 4 polos CEM3396 ZDF/TPT con resonancia auto-oscilante y FM lineal del Oberheim Matrix-6000.',
      tags: ['filter', 'vcf', 'oberheim', 'matrix-6000', 'cem3396', 'fm'],
      defaultSkin: 'industrial',
    },
    help: MATRIX6K_MODULAR_HELP.matrix6k_vcf,
    ports: [
      port('vcf_in', 'IN', 'in', 'audio'),
      port('fm_in', 'FM IN', 'in', 'audio'),
      port('cv_in', 'CV IN', 'in', 'cv'),
      port('v_oct', 'V/OCT', 'in', 'cv'),
      port('out', 'OUT', 'out', 'audio'),
    ],
    params: [
      { id: 'cutoff', source: 'vcf_freq', label: 'Cutoff', min: 0, max: 127, default: 127, step: 1, units: '' },
      { id: 'resonance', source: 'vcf_res', label: 'Resonance', min: 0, max: 63, default: 0, step: 1, units: '' },
      { id: 'fm_depth', source: 'vcf_fm', label: 'VCF FM', min: 0, max: 63, default: 0, step: 1, units: '' },
      { id: 'cv_amt', label: 'CV Amt', min: -1, max: 1, default: 0.5, step: 0.01, units: '' },
      { id: 'key_track', label: 'Key Track', min: 0, max: 1, default: 0, step: 0.01, units: '', tier: 'expanded' },
    ],
  },
  {
    id: 'matrix6k_vca',
    blockId: 'vcf_vca',
    metadata: {
      name: 'MTRX-6K VCA', family: 'vca', version: '1.0.0',
      description: 'Mezclador diferencial de 2 entradas y doble etapa VCA (Log + Lin) del Curtis CEM3396.',
      tags: ['vca', 'mixer', 'oberheim', 'matrix-6000', 'cem3396'],
      defaultSkin: 'industrial',
    },
    help: MATRIX6K_MODULAR_HELP.matrix6k_vca,
    ports: [
      port('in_a', 'IN A', 'in', 'audio'),
      port('in_b', 'IN B', 'in', 'audio'),
      port('cv_in', 'CV IN', 'in', 'cv'),
      port('vca_out', 'OUT', 'out', 'audio'),
    ],
    params: [
      { id: 'mix', source: 'dco_mix', label: 'DCO Mix', min: 0, max: 63, default: 63, step: 1, units: '' },
      { id: 'vca1_level', source: 'vca1_level', label: 'VCA1 Lvl', min: 0, max: 63, default: 63, step: 1, units: '' },
      { id: 'cv_amt', label: 'Env Amt', min: 0, max: 1, default: 1, step: 0.01, units: '' },
    ],
  },
  {
    // merge: matrix6k_env unifies the 3 identical DADSR envelopes (env1..env3) into one shared polyphonic envelope module.
    id: 'matrix6k_env',
    blockId: 'env1',
    metadata: {
      name: 'MTRX-6K ENV', family: 'env', version: '1.0.0',
      description: 'Envolvente DADSR polifónica del Oberheim Matrix-6000 con Delay y modos DADR/Free-Run.',
      tags: ['env', 'dadsr', 'oberheim', 'matrix-6000'],
      defaultSkin: 'industrial',
    },
    help: MATRIX6K_MODULAR_HELP.matrix6k_env,
    ports: [
      port('gate', 'GATE IN', 'in', 'gate'),
      port('env1_out', 'ENV OUT', 'out', 'cv'),
    ],
    params: [
      { id: 'attack', source: 'env1_attack', label: 'Attack', min: 0, max: 63, default: 0, step: 1, units: '' },
      { id: 'decay', source: 'env1_decay', label: 'Decay', min: 0, max: 63, default: 0, step: 1, units: '' },
      { id: 'sustain', source: 'env1_sustain', label: 'Sustain', min: 0, max: 63, default: 63, step: 1, units: '' },
      { id: 'release', source: 'env1_release', label: 'Release', min: 0, max: 63, default: 0, step: 1, units: '' },
      { id: 'amp', source: 'env1_amp', label: 'Amp', min: 0, max: 63, default: 63, step: 1, units: '' },
      { id: 'delay', source: 'env1_delay', label: 'Delay', min: 0, max: 63, default: 0, step: 1, units: '', tier: 'expanded' },
      { id: 'mode', source: 'env1_mode', label: 'Mode', widget: 'segmented', tier: 'expanded' },
    ],
  },
  {
    id: 'matrix6k_lfo',
    blockId: 'lfo1',
    metadata: {
      name: 'MTRX-6K LFO', family: 'lfo', version: '1.0.0',
      description: 'LFO de 7 formas de onda (Tri, Saw, Square, Random, Noise, Sampled) con Lag del Oberheim Matrix-6000.',
      tags: ['lfo', 'mod', 'oberheim', 'matrix-6000'],
      defaultSkin: 'industrial',
    },
    help: MATRIX6K_MODULAR_HELP.matrix6k_lfo,
    ports: [
      port('sync_in', 'SYNC IN', 'in', 'gate'),
      port('sample_in', 'SMP IN', 'in', 'cv'),
      port('lfo1_out', 'LFO OUT', 'out', 'cv'),
    ],
    params: [
      { id: 'speed', source: 'lfo1_speed', label: 'Speed', min: 0, max: 63, default: 24, step: 1, units: '' },
      { id: 'amp', source: 'lfo1_amp', label: 'Amp', min: 0, max: 63, default: 63, step: 1, units: '' },
      { id: 'wave', source: 'lfo1_wave', label: 'Wave', widget: 'segmented' },
      { id: 'lag', source: 'lfo1_lag', label: 'Lag', widget: 'toggle', tier: 'expanded' },
      { id: 'trigger', source: 'lfo1_trigger', label: 'Trig', widget: 'segmented', tier: 'expanded' },
    ],
  },
  {
    id: 'matrix6k_ramp',
    blockId: 'track_ramps',
    metadata: {
      name: 'MTRX-6K RAMP/TRK', family: 'utility', version: '1.0.0',
      description: 'Generador de Rampa lineal por gate y Shaper de Tracking de 5 puntos del Oberheim Matrix-6000.',
      tags: ['ramp', 'tracking', 'shaper', 'oberheim', 'matrix-6000'],
      defaultSkin: 'industrial',
    },
    help: MATRIX6K_MODULAR_HELP.matrix6k_ramp,
    ports: [
      port('gate', 'GATE IN', 'in', 'gate'),
      port('in_cv', 'CV IN', 'in', 'cv'),
      port('ramp_out', 'RAMP OUT', 'out', 'cv'),
      port('track_out', 'TRK OUT', 'out', 'cv'),
    ],
    params: [
      { id: 'ramp_rate', source: 'ramp1_rate', label: 'Ramp Rate', min: 0, max: 63, default: 20, step: 1, units: '' },
      { id: 'pt1', source: 'track_pt1', label: 'Pt 1', min: 0, max: 63, default: 0, step: 1, units: '' },
      { id: 'pt2', source: 'track_pt2', label: 'Pt 2', min: 0, max: 63, default: 16, step: 1, units: '' },
      { id: 'pt3', source: 'track_pt3', label: 'Pt 3', min: 0, max: 63, default: 32, step: 1, units: '' },
      { id: 'pt4', source: 'track_pt4', label: 'Pt 4', min: 0, max: 63, default: 48, step: 1, units: '' },
      { id: 'pt5', source: 'track_pt5', label: 'Pt 5', min: 0, max: 63, default: 63, step: 1, units: '' },
      { id: 'ramp_mode', source: 'ramp1_mode', label: 'Mode', widget: 'segmented', tier: 'expanded' },
    ],
  },
];
