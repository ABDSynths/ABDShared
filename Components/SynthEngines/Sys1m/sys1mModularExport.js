/**
 * ABDShared — Components/SynthEngines/Sys1m/sys1mModularExport.js
 * Declarative projection from SYS1M_BLOCK_ROWS + exposeIn ports -> 9 ABDModular specs.
 * Strictly < 150 lines.
 */

import { SYS1M_MODULAR_HELP } from './sys1mModularHelp.js';

export const SYS1M_MODULAR_EXPORT = [
  {
    id: 'sys1m_lfo',
    blockId: 'lfo',
    metadata: {
      name: 'SYS-1m LFO', family: 'lfo', version: '1.0.0',
      description: 'LFO de 6 ondas (incluyendo S&H y CHAOS), Fade Time, Key Trig y rango calibrado hasta 196 Hz del Roland SYSTEM-1m.',
      tags: ['lfo', 'mod', 'roland', 'system-1m', 'aira', 'chaos', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_lfo,
    params: [
      { id: 'rate', source: 'lfo_rate', label: 'Rate', min: 0, max: 1, default: 0.35, step: 0.01, units: '' },
      { id: 'fade', source: 'lfo_fade_time', label: 'Fade', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'wave', source: 'lfo_wave', label: 'Wave', widget: 'segmented' },
      { id: 'key_trig', source: 'lfo_key_trig', label: 'Key Trig', widget: 'toggle', tier: 'expanded' },
      { id: 'bipolar', label: 'Bipolar', min: 0, max: 1, default: 1, step: 1, widget: 'toggle', tier: 'expanded' },
    ],
  },
  {
    id: 'sys1m_osc',
    blockId: 'osc2',
    metadata: {
      name: 'SYS-1m OSC', family: 'osc', version: '1.0.0',
      description: 'Oscilador ACB genérico de 12 formas de onda (6 Standard + 6 Extended), Color, Sub -1/-2 Oct, Cross Mod y Hard Sync del Roland SYSTEM-1m.',
      tags: ['osc', 'roland', 'system-1m', 'aira', 'acb', 'supersaw', 'sync', 'sub'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_osc,
    params: [
      { id: 'color', source: 'osc2_color', label: 'Color', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'color_mod', source: 'osc2_color_mod', label: 'Color CV', min: -1, max: 1, default: 0.5, step: 0.01, units: '', tier: 'expanded' },
      { id: 'coarse', source: 'osc2_coarse', label: 'Coarse', min: -11, max: 11, default: 0, step: 1, units: 'st' },
      { id: 'fine', source: 'osc2_fine', label: 'Fine', min: -100, max: 100, default: 0, step: 1, units: 'ct' },
      { id: 'xmod', source: 'osc1_cross_mod', label: 'Cross Mod', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'wave', source: 'osc2_wave', label: 'Wave', widget: 'segmented' },
      { id: 'range', source: 'osc2_range', label: 'Range', widget: 'segmented' },
      { id: 'variant', source: 'osc2_variant', label: 'Bank', widget: 'segmented' },
      { id: 'ring', source: 'osc2_ring', label: 'Ring Mod', widget: 'toggle', tier: 'expanded' },
    ],
  },
  {
    id: 'sys1m_noise',
    blockId: 'noise',
    metadata: {
      name: 'SYS-1m NOISE', family: 'utility', version: '1.0.0',
      description: 'Generador de ruido White/Pink (filtro Kellet) del Roland SYSTEM-1m.',
      tags: ['noise', 'white', 'pink', 'roland', 'system-1m', 'aira', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_noise,
    params: [
      { id: 'noise_type', source: 'noise_type', label: 'Type', widget: 'segmented', choiceLabels: ['Pink', 'White'] },
    ],
  },
  {
    id: 'sys1m_mixer',
    blockId: 'mixer',
    metadata: {
      name: 'SYS-1m MIXER', family: 'utility', version: '1.0.0',
      description: 'Mezclador puro de 4 canales (OSC1, OSC2, SUB/EXT, NOISE) con curva calibrada del Roland SYSTEM-1m.',
      tags: ['mixer', 'roland', 'system-1m', 'aira', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_mixer,
    params: [
      { id: 'osc1', source: 'mix_osc1', label: 'OSC 1', min: 0, max: 1, default: 0.8, step: 0.01, units: '' },
      { id: 'osc2', source: 'mix_osc2', label: 'OSC 2', min: 0, max: 1, default: 0.5, step: 0.01, units: '' },
      { id: 'sub', source: 'mix_sub', label: 'Sub/Ext', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'noise', source: 'mix_noise', label: 'Noise', min: 0, max: 1, default: 0, step: 0.01, units: '' },
    ],
  },
  {
    id: 'sys1m_pitch_env',
    blockId: 'pitchVoice',
    metadata: {
      name: 'SYS-1m PITCH ENV', family: 'env', version: '1.0.0',
      description: 'Envolvente AD bipolar de Pitch con curvas calibradas de ataque y decaimiento del Roland SYSTEM-1m.',
      tags: ['env', 'pitch', 'ad', 'roland', 'system-1m', 'aira', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_pitch_env,
    params: [
      { id: 'depth', source: 'pitch_env_depth', label: 'Env', min: -1, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'attack', source: 'pitch_env_attack', label: 'Attack', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'decay', source: 'pitch_env_decay', label: 'Decay', min: 0, max: 1, default: 0.25, step: 0.01, units: '' },
    ],
  },
  {
    id: 'sys1m_vcf',
    blockId: 'filter',
    metadata: {
      name: 'SYS-1m VCF', family: 'filter', version: '1.0.0',
      description: 'Filtro ZDF/TPT Ladder 24/12 dB con HPF en serie, entrada EXT IN y curvas calibradas LUT del Roland SYSTEM-1m.',
      tags: ['filter', 'vcf', 'roland', 'system-1m', 'aira', 'acb', 'zdf', 'hpf'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_vcf,
    params: [
      { id: 'cutoff', source: 'lpf_cutoff', label: 'Cutoff', min: 0, max: 1, default: 0.75, step: 0.01, units: '' },
      { id: 'resonance', source: 'lpf_res', label: 'Resonance', min: 0, max: 1, default: 0.15, step: 0.01, units: '' },
      { id: 'hpf', source: 'hpf_cutoff', label: 'HPF', min: 0, max: 1, default: 0, step: 0.01, units: '' },
      { id: 'cv_amt', source: 'filter_env_depth', label: 'CV Amt', min: -1, max: 1, default: 0.5, step: 0.01, units: '' },
      { id: 'lfo_amt', label: 'LFO Amt', min: -1, max: 1, default: 0.25, step: 0.01, units: '', tier: 'expanded' },
      { id: 'key_track', source: 'filter_key_follow', label: 'Key', min: -1, max: 1, default: 0, step: 0.01, units: '', tier: 'expanded' },
      { id: 'slope', source: 'lpf_type', label: 'Slope', widget: 'segmented', choiceLabels: ['-24 dB', '-12 dB'] },
    ],
  },
  {
    id: 'sys1m_env',
    blockId: 'amp',
    metadata: {
      name: 'SYS-1m ENV', family: 'env', version: '1.0.0',
      description: 'Envolvente ADSR polifónica compartida con curvas calibradas AMP y FILTER del Roland SYSTEM-1m.',
      tags: ['env', 'adsr', 'roland', 'system-1m', 'aira', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_env,
    params: [
      { id: 'attack', source: 'amp_attack', label: 'Attack', min: 0, max: 1, default: 0.01, step: 0.01, units: '' },
      { id: 'decay', source: 'amp_decay', label: 'Decay', min: 0, max: 1, default: 0.35, step: 0.01, units: '' },
      { id: 'sustain', source: 'amp_sustain', label: 'Sustain', min: 0, max: 1, default: 0.7, step: 0.01, units: '' },
      { id: 'release', source: 'amp_release', label: 'Release', min: 0, max: 1, default: 0.3, step: 0.01, units: '' },
      { id: 'curve', label: 'Curve', default: 0, widget: 'segmented', tier: 'expanded', choices: ['AMP', 'FILTER'] },
    ],
    ports: [
      { id: 'gate', label: 'GATE IN', direction: 'in', type: 'gate' },
      { id: 'out', label: 'ENV OUT', direction: 'out', type: 'cv' },
    ],
  },
  {
    id: 'sys1m_vca',
    blockId: 'amp',
    metadata: {
      name: 'SYS-1m VCA', family: 'vca', version: '1.0.0',
      description: 'Etapa VCA polifónica del Roland SYSTEM-1m (Tone y Crusher disponibles en el rack FX #96).',
      tags: ['vca', 'amp', 'roland', 'system-1m', 'aira', 'acb'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_vca,
    params: [
      { id: 'level', label: 'Level', min: 0, max: 1, default: 0.85, step: 0.01, units: '' },
      { id: 'cv_amt', label: 'Env Amt', min: 0, max: 1, default: 1, step: 0.01, units: '' },
    ],
    ports: [
      { id: 'in', label: 'IN', direction: 'in', type: 'audio' },
      { id: 'amp_cv', label: 'AMP ENV', direction: 'in', type: 'cv' },
      { id: 'out', label: 'OUT', direction: 'out', type: 'audio' },
    ],
  },
  {
    id: 'sys1m_scatter',
    blockId: 'scatter',
    metadata: {
      name: 'SYS-1m SCAT', family: 'fx', version: '1.0.0',
      description: 'Procesador rítmico AIRA Scatter de 16 pasos (gate, stutter 1/32, reverse, half/up-pitch y glitch) del Roland SYSTEM-1.',
      tags: ['fx', 'aira', 'roland', 'system-1m', 'scatter'],
      defaultSkin: 'industrial',
    },
    help: SYS1M_MODULAR_HELP.sys1m_scatter,
    params: [
      {
        id: 'type', source: 'scatter_type', label: 'Type', default: 1, step: 1,
        choices: ['OFF', 'T1', 'T2', 'T3', 'T4', 'T5', 'T6', 'T7', 'T8', 'T9', 'T10'],
      },
      { id: 'depth', source: 'scatter_depth', label: 'Depth', min: 0, max: 10, default: 5, step: 1, units: '' },
      { id: 'bpm', label: 'BPM', min: 40, max: 240, default: 120, step: 1, units: 'bpm' },
    ],
  },
];
