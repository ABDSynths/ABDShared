/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kBlockCatalog.js
 * UnitKit v3 atomic blocks, suprablocks & exposeIn ports covering all 136 Matrix6k parameters.
 * Strictly < 160 lines.
 */

import { MATRIX6K_PARAM_LOOKUP } from './matrix6kParamSpecs.js';

function ctrl(key, extra = {}) {
  const sp = MATRIX6K_PARAM_LOOKUP[key];
  if (!sp) return { key, label: key, role: 'continuous', min: 0, max: 63, defaultValue: 0, ...extra };
  const isChoice = sp.role === 'choice';
  return {
    ...sp,
    role: isChoice ? 'choice' : (sp.role === 'boolean' ? 'boolean' : 'continuous'),
    ...(isChoice && sp.choices && sp.choices.length <= 8 ? { kind: 'segmented', compact: true } : {}),
    intStep: sp.step === 1 && !isChoice && sp.role !== 'boolean',
    ...extra,
  };
}

function makeBlock(id, title, titleEs, basicKeys, expandedKeys = [], ports = []) {
  return {
    id,
    title,
    titleEs,
    basic: basicKeys.map((k) => (typeof k === 'string' ? ctrl(k) : ctrl(k.key, k))),
    expanded: expandedKeys.map((k) => (typeof k === 'string' ? ctrl(k) : ctrl(k.key, k))),
    ports,
  };
}

const p = (id, label, direction, signal) => ({ id, port: id, label, direction, signal, exposeIn: ['synth', 'mcx0x'] });

export const MATRIX6K_SUPRABLOCKS = Object.freeze([
  { id: 'dcos', title: 'DCO 1 & 2', titleEs: 'DCO 1 y 2', mode: 'tabs', blocks: ['dco1', 'dco2'] },
  { id: 'lfos', title: 'LFO 1 & 2', titleEs: 'LFO 1 y 2', mode: 'tabs', blocks: ['lfo1', 'lfo2'] },
  { id: 'envelopes', title: 'ENVELOPES 1-3', titleEs: 'ENVOLVENTES 1-3', mode: 'tabs', blocks: ['env1', 'env2', 'env3'] },
  { id: 'fixedMods', title: 'FIXED MODS', titleEs: 'MODS FIJOS', mode: 'tabs', blocks: ['fixed_mods_a', 'fixed_mods_b'] },
]);

export const MATRIX6K_ROW_1 = [
  makeBlock('dco1', 'DCO 1', 'DCO 1',
    ['dco1_freq', 'dco1_shape', 'dco1_pw', 'dco1_waves', 'sync_mode'],
    ['dco1_levers', 'dco1_porta', 'dco1_click'],
    [p('dco1_out', 'DCO1 OUT', 'out', 'audio')]),
  makeBlock('dco2', 'DCO 2', 'DCO 2',
    ['dco2_freq', 'dco2_detune', 'dco2_shape', 'dco2_pw', 'dco2_waves'],
    ['dco2_levers', 'dco2_keyb', 'dco2_click'],
    [p('dco2_out', 'DCO2 OUT', 'out', 'audio')]),
  makeBlock('vcf_vca', 'MIX / VCF / VCA', 'MEZCLA / VCF / VCA',
    [{ key: 'vcf_freq', size: 'lg' }, { key: 'vcf_res', size: 'md' }, 'dco_mix', 'vcf_fm', 'vca1_level'],
    ['vcf_keyb', 'vcf_levers'],
    [p('vcf_in', 'VCF IN', 'in', 'audio'), p('vca_out', 'MAIN OUT', 'out', 'audio')]),
  makeBlock('voice_vib', 'VOICE / VIBRATO', 'VOCES / VIBRATO',
    ['voice_count', 'keyboard_mode', 'porta_rate', 'master_volume', 'master_pan'],
    ['lag_mode', 'legato', 'bend_range', 'vib_speed', 'vib_wave', 'vib_amp', 'vib_mod_wheel', 'master_tune', 'stereo_spread']),
];

export const MATRIX6K_ROW_2 = [
  makeBlock('lfo1', 'LFO 1', 'LFO 1',
    ['lfo1_speed', 'lfo1_amp', 'lfo1_wave', 'lfo1_trigger'],
    ['lfo1_retrigger', 'lfo1_sample_src', 'lfo1_lag'],
    [p('lfo1_out', 'LFO1 OUT', 'out', 'cv')]),
  makeBlock('lfo2', 'LFO 2', 'LFO 2',
    ['lfo2_speed', 'lfo2_amp', 'lfo2_wave', 'lfo2_trigger'],
    ['lfo2_retrigger', 'lfo2_sample_src', 'lfo2_lag'],
    [p('lfo2_out', 'LFO2 OUT', 'out', 'cv')]),
  makeBlock('env1', 'ENV 1 (VCF)', 'ENV 1 (VCF)',
    [{ key: 'env1_attack', kind: 'fader' }, { key: 'env1_decay', kind: 'fader' }, { key: 'env1_sustain', kind: 'fader' }, { key: 'env1_release', kind: 'fader' }, 'env1_amp'],
    ['env1_delay', 'env1_trigger', 'env1_lfo_trig', 'env1_mode'],
    [p('env1_out', 'ENV1 OUT', 'out', 'cv')]),
  makeBlock('env2', 'ENV 2 (VCA)', 'ENV 2 (VCA)',
    [{ key: 'env2_attack', kind: 'fader' }, { key: 'env2_decay', kind: 'fader' }, { key: 'env2_sustain', kind: 'fader' }, { key: 'env2_release', kind: 'fader' }, 'env2_amp'],
    ['env2_delay', 'env2_trigger', 'env2_lfo_trig', 'env2_mode'],
    [p('env2_out', 'ENV2 OUT', 'out', 'cv')]),
  makeBlock('env3', 'ENV 3 (MOD)', 'ENV 3 (MOD)',
    [{ key: 'env3_attack', kind: 'fader' }, { key: 'env3_decay', kind: 'fader' }, { key: 'env3_sustain', kind: 'fader' }, { key: 'env3_release', kind: 'fader' }, 'env3_amp'],
    ['env3_delay', 'env3_trigger', 'env3_lfo_trig', 'env3_mode'],
    [p('env3_out', 'ENV3 OUT', 'out', 'cv')]),
];

export const MATRIX6K_ROW_3 = [
  makeBlock('track_ramps', 'TRACKING & RAMPS', 'TRACKING Y RAMPAS',
    ['track_source', 'ramp1_rate', 'ramp1_mode', 'ramp2_rate', 'ramp2_mode'],
    ['track_pt1', 'track_pt2', 'track_pt3', 'track_pt4', 'track_pt5']),
  makeBlock('fixed_mods_a', 'FIXED MODS (OSC / VCF)', 'MODS FIJOS (OSC / VCF)',
    ['fix_dco1_lfo1', 'fix_dco1_pw_lfo2', 'fix_dco2_lfo1', 'fix_vcf_env1', 'fix_vca2_env2'],
    ['fix_dco2_pw_lfo2', 'fix_vcf_press', 'fix_fm_env3', 'fix_fm_press', 'fix_vca1_vel']),
  makeBlock('fixed_mods_b', 'FIXED MODS (ENV / LFO)', 'MODS FIJOS (ENV / LFO)',
    ['fix_env1_vel', 'fix_env2_vel', 'fix_env3_vel', 'fix_lfo1_ramp1'],
    ['fix_lfo2_ramp2', 'fix_porta_vel', 'fix_lfo1_spd_press', 'fix_lfo2_spd_keyb']),
];
