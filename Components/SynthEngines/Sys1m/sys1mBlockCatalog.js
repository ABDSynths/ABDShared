/**
 * ABDShared — Components/SynthEngines/Sys1m/sys1mBlockCatalog.js
 * Pure JS SSOT atomic blocks, suprablocks, exposeIn ports & CDD v2.0 lookup for SYSTEM-1m.
 * Strictly < 198 lines.
 */

import rolandSystem1mSpec from '../../../Contracts/roland_system1m_parameter_spec.json' with { type: 'json' };
import { WAVEFORM_GLYPHS, EXTENDED_WAVEFORM_GLYPHS } from '../../waveforms.js';

export const SYS1M_CDD_LOOKUP = new Map(rolandSystem1mSpec.parameters.map((p) => [p.id, p]));

const LFO_WAVE_CHOICES = [
  { value: 0, label: 'SINE', glyph: WAVEFORM_GLYPHS[0] }, { value: 1, label: 'TRI', glyph: WAVEFORM_GLYPHS[1] },
  { value: 2, label: 'SAW', glyph: WAVEFORM_GLYPHS[2] }, { value: 3, label: 'SQR', glyph: WAVEFORM_GLYPHS[4] },
  { value: 4, label: 'S&H', glyph: WAVEFORM_GLYPHS[5] }, { value: 5, label: 'CHAOS', glyph: EXTENDED_WAVEFORM_GLYPHS.chaos },
];

const OSC_WAVE_CHOICES = [
  { value: 0, label: 'SAW', glyph: WAVEFORM_GLYPHS[2] }, { value: 1, label: 'SQR', glyph: WAVEFORM_GLYPHS[4] },
  { value: 2, label: 'TRI', glyph: WAVEFORM_GLYPHS[1] }, { value: 3, label: 'S-SAW', glyph: EXTENDED_WAVEFORM_GLYPHS.supersaw },
  { value: 4, label: 'S-SQR', glyph: EXTENDED_WAVEFORM_GLYPHS.supersqr }, { value: 5, label: 'S-TRI', glyph: EXTENDED_WAVEFORM_GLYPHS.supertri },
];

const OSC_EXT_WAVE_CHOICES = [
  { value: 0, label: 'N-SAW', glyph: EXTENDED_WAVEFORM_GLYPHS.noisesaw }, { value: 1, label: 'LOGIC', glyph: EXTENDED_WAVEFORM_GLYPHS.logicop },
  { value: 2, label: 'FM', glyph: EXTENDED_WAVEFORM_GLYPHS.fm }, { value: 3, label: 'FM+S', glyph: EXTENDED_WAVEFORM_GLYPHS.fmsync },
  { value: 4, label: 'VOWEL', glyph: EXTENDED_WAVEFORM_GLYPHS.vowel }, { value: 5, label: 'CBLL', glyph: EXTENDED_WAVEFORM_GLYPHS.cowbell },
];

const JACK_SRC_CHOICES = ['NORM', 'O1', 'O2', 'MIX', 'LFO', 'P.E', 'F.E', 'A.E', 'MAIN'];
const MOD_ASSIGN_CHOICES = ['LPF', 'HPF', 'RES', 'CLR', 'PORT', 'CRSH', 'XMOD'];
const DUAL_MODE_CHOICES = {
  osc1_variant: ['STD', 'EXT'], osc2_variant: ['STD', 'EXT'],
  sub_type: ['-2 Oct', '-1 Oct'], noise_type: ['Pink', 'White'], lpf_type: ['-24 dB', '-12 dB'],
};

const CUSTOM_CHOICES = {
  lfo_wave: LFO_WAVE_CHOICES, osc1_wave: OSC_WAVE_CHOICES, osc2_wave: OSC_WAVE_CHOICES, mod_assign: MOD_ASSIGN_CHOICES,
  jack_osc1_sync_in: JACK_SRC_CHOICES, jack_ring_in: JACK_SRC_CHOICES, jack_ext_in: JACK_SRC_CHOICES,
  jack_filter_lfo_in: JACK_SRC_CHOICES, jack_filter_env_in: JACK_SRC_CHOICES, jack_amp_env_in: JACK_SRC_CHOICES, jack_lfo_sync_in: JACK_SRC_CHOICES,
};

const sp = (id, extra = {}) => {
  const p = SYS1M_CDD_LOOKUP.get(id);
  if (!p) return { key: id, ...extra };
  const dualChoices = DUAL_MODE_CHOICES[id];
  const isChoice = p.type === 'choice' || Boolean(dualChoices);
  return {
    key: p.id, label: p.shortName || p.name, role: isChoice ? 'choice' : (p.type === 'boolean' ? 'boolean' : 'continuous'),
    ...(isChoice ? { kind: 'segmented', compact: true } : {}),
    min: p.min, max: p.max, defaultValue: p.default, unit: p.unit === 'enum' ? '' : (p.unit || ''),
    bipolar: p.type === 'bipolar', log: p.curve === 'Exp', choices: CUSTOM_CHOICES[id] || dualChoices || p.choices,
    intStep: p.type === 'integer', ...extra,
  };
};

const mPort = (id, label, direction, signal) => ({ id, port: id, label, direction, signal, exposeIn: ['modular'] });

export const SYS1M_FX_PARAM_KEYS = Object.freeze([
  'amp_tone', 'amp_crusher', 'delay_type', 'delay_level', 'delay_time',
  'delay_lpf', 'reverb_type', 'reverb_level', 'reverb_predelay',
]);

export const SYS1M_OUT_PORTS = [
  { port: 'osc1_out', idx: 1, label: 'OSC 1 OUT', signal: 'audio', direction: 'out', exposeIn: ['synth', 'mcx0x'] },
  { port: 'osc2_out', idx: 2, label: 'OSC 2 OUT', modularId: 'out', modularLabel: 'OUT', signal: 'audio', direction: 'out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'mix_out', idx: 3, label: 'MIX OUT', modularId: 'out', modularLabel: 'MIX OUT', signal: 'audio', direction: 'out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'lfo_out', idx: 4, label: 'LFO OUT', modularId: 'out', modularLabel: 'OUT', signal: 'cv', direction: 'out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'penv_out', idx: 5, label: 'P.ENV OUT', modularId: 'out', modularLabel: 'CV OUT', signal: 'cv', direction: 'out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'fenv_out', idx: 6, label: 'F.ENV OUT', signal: 'cv', direction: 'out', exposeIn: ['synth', 'mcx0x'] },
  { port: 'aenv_out', idx: 7, label: 'A.ENV OUT', modularId: 'out', modularLabel: 'ENV OUT', signal: 'cv', direction: 'out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'main_out', idx: 8, label: 'MAIN OUT', modularId: 'out', modularLabel: 'OUT', signal: 'audio', direction: 'out', exposeIn: ['synth', 'mcx0x', 'modular'] },
];

export const SYS1M_IN_PORTS = [
  { port: 'osc1_sync_in', paramKey: 'jack_osc1_sync_in', label: 'O1 SYNC IN', signal: 'cv', direction: 'in', exposeIn: ['synth', 'mcx0x'] },
  { port: 'ring_in', paramKey: 'jack_ring_in', label: 'RING IN', signal: 'audio', direction: 'in', normalledFrom: 'osc1_out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'ext_in', paramKey: 'jack_ext_in', label: 'EXT IN', signal: 'audio', direction: 'in', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'filter_lfo_in', paramKey: 'jack_filter_lfo_in', label: 'FLT LFO IN', modularId: 'lfo_in', modularLabel: 'LFO IN', signal: 'cv', direction: 'in', normalledFrom: 'lfo_out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'filter_env_in', paramKey: 'jack_filter_env_in', label: 'FLT ENV IN', modularId: 'cutoff_cv', modularLabel: 'CUTOFF CV', signal: 'cv', direction: 'in', normalledFrom: 'fenv_out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'amp_env_in', paramKey: 'jack_amp_env_in', label: 'AMP ENV IN', modularId: 'amp_cv', modularLabel: 'AMP ENV', signal: 'cv', direction: 'in', normalledFrom: 'aenv_out', exposeIn: ['synth', 'mcx0x', 'modular'] },
  { port: 'lfo_sync_in', paramKey: 'jack_lfo_sync_in', label: 'LFO SYNC IN', modularId: 'sync_in', modularLabel: 'SYNC IN', signal: 'gate', direction: 'in', exposeIn: ['synth', 'mcx0x', 'modular'] },
];

export const SYS1M_NORMALLED_ROUTES = Object.freeze([
  { label: 'LFO → Pitch', paramKey: 'lfo_pitch_depth', unit: '%' },
  { label: 'LFO → Filtro', labelEn: 'LFO → Filter', paramKey: 'lfo_filter_depth', overriddenByParamKey: 'jack_filter_lfo_in', unit: '%' },
  { label: 'LFO → Amp', paramKey: 'lfo_amp_depth', unit: '%' },
  { label: 'P.ENV → Pitch', paramKey: 'pitch_env_depth', unit: '%' },
  { label: 'F.ENV → LPF', paramKey: 'filter_env_depth', overriddenByParamKey: 'jack_filter_env_in', unit: '%' },
  { label: 'KEY → LPF', paramKey: 'filter_key_follow', unit: '%' },
  { label: 'A.ENV → VCA', overriddenByParamKey: 'jack_amp_env_in' },
  { label: 'OSC1 → Ring', overriddenByParamKey: 'jack_ring_in' },
]);

export const SYS1M_SUPRABLOCKS = [
  { id: 'oscillators', title: 'OSCILLATORS & NOISE', titleEs: 'OSCILADORES Y RUIDO', mode: 'tabs', blocks: ['osc1', 'osc2', 'noise'] },
  { id: 'envelopes', title: 'ENVELOPES', titleEs: 'ENVOLVENTES', mode: 'tabs', blocks: ['pitchEnv', 'filterEnv', 'ampEnv'] },
];

export const SYS1M_BLOCK_ROWS = [
  {
    row: 'top',
    sections: [
      {
        id: 'lfo', title: 'LFO', titleEs: 'LFO',
        basic: [sp('lfo_rate', { size: 'md' }), sp('lfo_fade_time'), sp('lfo_pitch_depth', { scope: 'synth_normalled' }), sp('lfo_filter_depth', { scope: 'synth_normalled' }), sp('lfo_amp_depth', { scope: 'synth_normalled' }), sp('lfo_wave')],
        expanded: [sp('lfo_key_trig'), sp('jack_lfo_sync_in', { scope: 'synth_normalled' })],
        ports: [mPort('rate_cv', 'RATE CV', 'in', 'cv'), SYS1M_IN_PORTS[6], SYS1M_OUT_PORTS[3]],
      },
      {
        id: 'osc1', title: 'OSC 1', titleEs: 'OSC 1',
        basic: [
          sp('osc1_color', { size: 'md' }), sp('osc1_cross_mod'),
          sp('osc1_wave', { when: { osc1_variant: 0 } }),
          sp('osc1_wave', { choices: OSC_EXT_WAVE_CHOICES, when: { osc1_variant: 1 }, scope: 'synth_normalled' }),
          sp('osc1_variant'), sp('osc1_range'), sp('osc1_color_mod'),
        ],
        expanded: [sp('jack_osc1_sync_in', { scope: 'synth_normalled' })],
        ports: [SYS1M_OUT_PORTS[0], SYS1M_IN_PORTS[0]],
      },
      {
        id: 'osc2', title: 'OSC 2', titleEs: 'OSC 2',
        basic: [
          sp('osc2_color', { size: 'md' }), sp('osc2_coarse'), sp('osc2_fine'),
          sp('osc2_wave', { when: { osc2_variant: 0 } }),
          sp('osc2_wave', { choices: OSC_EXT_WAVE_CHOICES, when: { osc2_variant: 1 }, scope: 'synth_normalled' }),
          sp('osc2_variant'), sp('osc2_range'), sp('osc2_color_mod'), sp('osc2_ring'), sp('osc2_sync'),
        ],
        expanded: [sp('jack_ring_in', { scope: 'synth_normalled' })],
        ports: [
          mPort('v_oct', 'V/OCT', 'in', 'cv'), mPort('color_cv', 'COLOR CV', 'in', 'cv'), mPort('xmod_in', 'XMOD IN', 'in', 'audio'),
          mPort('sync_in', 'SYNC IN', 'in', 'audio'), SYS1M_IN_PORTS[1], SYS1M_OUT_PORTS[1], mPort('sub_1', 'SUB -1', 'out', 'audio'), mPort('sub_2', 'SUB -2', 'out', 'audio'),
        ],
      },
      { id: 'noise', title: 'NOISE', titleEs: 'RUIDO', basic: [sp('noise_type')], expanded: [], ports: [mPort('out', 'OUT', 'out', 'audio')] },
      {
        id: 'mixer', title: 'MIXER', titleEs: 'MEZCLADOR',
        basic: [sp('mix_osc1'), sp('mix_osc2'), sp('mix_sub'), sp('mix_noise'), sp('sub_type')],
        expanded: [sp('jack_ext_in', { scope: 'synth_normalled' })],
        ports: [mPort('in_1', 'OSC 1', 'in', 'audio'), mPort('in_2', 'OSC 2', 'in', 'audio'), mPort('in_sub', 'SUB/EXT', 'in', 'audio'), mPort('in_noise', 'NOISE', 'in', 'audio'), SYS1M_IN_PORTS[2], SYS1M_OUT_PORTS[2]],
      },
    ],
  },
  {
    row: 'bottom',
    sections: [
      {
        id: 'filter', title: 'VCF', titleEs: 'FILTRO',
        basic: [sp('lpf_cutoff', { size: 'lg' }), sp('lpf_res', { size: 'md' }), sp('hpf_cutoff'), sp('filter_env_depth'), sp('filter_key_follow'), sp('lpf_type')],
        expanded: [sp('jack_filter_lfo_in', { scope: 'synth_normalled' }), sp('jack_filter_env_in', { scope: 'synth_normalled' })],
        ports: [mPort('in', 'IN', 'in', 'audio'), SYS1M_IN_PORTS[2], SYS1M_IN_PORTS[4], SYS1M_IN_PORTS[3], mPort('v_oct', 'V/OCT', 'in', 'cv'), mPort('out', 'OUT', 'out', 'audio')],
      },
      { id: 'pitchEnv', title: 'PITCH ENV', titleEs: 'ENV PITCH', basic: [sp('pitch_env_depth'), sp('pitch_env_attack', { kind: 'fader' }), sp('pitch_env_decay', { kind: 'fader' })], expanded: [], ports: [mPort('gate', 'GATE IN', 'in', 'gate'), SYS1M_OUT_PORTS[4]] },
      { id: 'filterEnv', title: 'FILTER ENV', titleEs: 'ENV FILTRO', basic: [sp('filter_attack', { kind: 'fader' }), sp('filter_decay', { kind: 'fader' }), sp('filter_sustain', { kind: 'fader' }), sp('filter_release', { kind: 'fader' })], expanded: [], ports: [SYS1M_OUT_PORTS[5]] },
      { id: 'ampEnv', title: 'AMP ENV', titleEs: 'ENV AMP', basic: [sp('amp_attack', { kind: 'fader' }), sp('amp_decay', { kind: 'fader' }), sp('amp_sustain', { kind: 'fader' }), sp('amp_release', { kind: 'fader' })], expanded: [], ports: [mPort('gate', 'GATE IN', 'in', 'gate'), SYS1M_OUT_PORTS[6]] },
      {
        id: 'amp', title: 'AMP', titleEs: 'AMP',
        basic: [sp('master_volume'), sp('patch_level_db'), sp('master_pan')],
        expanded: [sp('jack_amp_env_in', { scope: 'synth_normalled' })],
        ports: [mPort('in', 'IN', 'in', 'audio'), SYS1M_IN_PORTS[5], SYS1M_OUT_PORTS[7]],
      },
      {
        id: 'voice', title: 'VOICE', titleEs: 'VOZ',
        basic: [sp('portamento'), sp('voice_mode'), sp('legato')],
        expanded: [sp('bend_range'), sp('transpose_st'), sp('tempo_sync'), sp('mod_assign')],
        ports: [],
      },
      {
        id: 'scatter', title: 'SCATTER', titleEs: 'SCATTER',
        basic: [sp('scatter_type'), sp('scatter_depth')],
        expanded: [],
        ports: [mPort('in_l', 'IN L', 'in', 'audio'), mPort('in_r', 'IN R', 'in', 'audio'), mPort('depth_cv', 'DEPTH CV', 'in', 'cv'), mPort('out_l', 'OUT L', 'out', 'audio'), mPort('out_r', 'OUT R', 'out', 'audio')],
      },
    ],
  },
];

export function buildSys1mBlocks() {
  return SYS1M_BLOCK_ROWS.flatMap((row) => row.sections);
}

export { SYS1M_MODULAR_EXPORT } from './sys1mModularExport.js';
