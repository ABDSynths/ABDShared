/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kSysexCodec.js
 * Clean-room isomorphic Oberheim Matrix-6 / Matrix-1000 SysEx codec (134-byte pack/unpack).
 * Strictly < 180 lines.
 */

import { MATRIX6K_PARAM_SPECS } from './matrix6kParamSpecs.js';

const OBERHEIM_MFR = 0x10;
const MATRIX_FAMILY = 0x06;
const PATCH_LEN_BYTES = 275;
const PACKED_DATA_LEN = 134;

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, Math.round(Number(v) || 0)));
const u6 = (v) => clamp(v, 0, 63);
const u7 = (v) => clamp(v, 0, 127);
const s7 = (v) => (clamp(v, -63, 63) & 0x7F);
const d7 = (b) => Math.max(-63, Math.min(63, (b & 0x40) ? ((b & 0x7F) - 128) : (b & 0x3F)));

const FIXED_KEYS = [
  'fix_dco1_lfo1', 'fix_dco1_pw_lfo2', 'fix_dco2_lfo1', 'fix_dco2_pw_lfo2',
  'fix_vcf_env1', 'fix_vcf_press', 'fix_vca1_vel', 'fix_vca2_env2',
  'fix_env1_vel', 'fix_env2_vel', 'fix_env3_vel', 'fix_lfo1_ramp1',
  'fix_lfo2_ramp2', 'fix_porta_vel', 'fix_fm_env3', 'fix_fm_press',
  'fix_lfo1_spd_press', 'fix_lfo2_spd_keyb',
];

export function unpackMatrix6kRawToFlatParams(raw) {
  const params = Object.fromEntries(MATRIX6K_PARAM_SPECS.map((p) => [p.key, p.defaultValue]));
  if (!raw || raw.length < PACKED_DATA_LEN) return params;

  params.keyboard_mode = raw[8] & 3;
  params.dco1_freq = raw[9] & 63;
  params.dco1_shape = raw[10] & 63;
  params.dco1_pw = raw[11] & 63;
  params.dco1_levers = raw[12] & 3;
  params.dco1_waves = raw[13] & 3;
  params.dco2_freq = raw[14] & 63;
  params.dco2_shape = raw[15] & 63;
  params.dco2_pw = raw[16] & 63;
  params.dco2_levers = raw[17] & 3;
  params.dco2_waves = raw[18] & 7;
  const det = (raw[19] & 0x40) ? ((raw[19] & 0x7F) - 128) : (raw[19] & 0x3F);
  params.dco2_detune = Math.max(-31, Math.min(31, det));
  params.dco_mix = raw[20] & 63;
  params.dco1_porta = (raw[21] & 1) ? 1 : 0;
  params.dco1_click = (raw[22] & 1) ? 1 : 0;
  params.dco2_keyb = raw[23] & 3;
  params.dco2_click = (raw[24] & 1) ? 1 : 0;
  params.sync_mode = raw[25] & 3;
  params.vcf_freq = raw[26] & 127;
  params.vcf_res = raw[27] & 63;
  params.vcf_levers = raw[28] & 3;
  params.vcf_keyb = raw[29] & 3;
  params.vcf_fm = raw[30] & 63;
  params.vca1_level = raw[31] & 63;
  params.porta_rate = raw[32] & 63;
  params.lag_mode = raw[33] & 3;
  params.legato = (raw[34] & 1) ? 1 : 0;

  for (let i = 1; i <= 2; i++) {
    const b = 35 + (i - 1) * 7;
    params[`lfo${i}_speed`] = raw[b] & 63;
    params[`lfo${i}_trigger`] = raw[b + 1] & 3;
    params[`lfo${i}_lag`] = (raw[b + 2] & 1) ? 1 : 0;
    params[`lfo${i}_wave`] = Math.min(6, raw[b + 3] & 7);
    params[`lfo${i}_retrigger`] = raw[b + 4] & 31;
    params[`lfo${i}_sample_src`] = Math.min(20, raw[b + 5] & 31);
    params[`lfo${i}_amp`] = raw[b + 6] & 63;
  }

  for (let i = 1; i <= 3; i++) {
    const b = 49 + (i - 1) * 9;
    params[`env${i}_trigger`] = raw[b] & 7;
    params[`env${i}_delay`] = raw[b + 1] & 63;
    params[`env${i}_attack`] = raw[b + 2] & 63;
    params[`env${i}_decay`] = raw[b + 3] & 63;
    params[`env${i}_sustain`] = raw[b + 4] & 63;
    params[`env${i}_release`] = raw[b + 5] & 63;
    params[`env${i}_amp`] = raw[b + 6] & 63;
    params[`env${i}_lfo_trig`] = raw[b + 7] & 3;
    params[`env${i}_mode`] = raw[b + 8] & 3;
  }

  params.track_source = Math.min(20, raw[76] & 31);
  for (let i = 1; i <= 5; i++) params[`track_pt${i}`] = raw[76 + i] & 63;
  params.ramp1_rate = raw[82] & 63;
  params.ramp1_mode = raw[83] & 3;
  params.ramp2_rate = raw[84] & 63;
  params.ramp2_mode = raw[85] & 3;

  FIXED_KEYS.forEach((k, idx) => { params[k] = d7(raw[86 + idx]); });
  for (let i = 0; i < 10; i++) {
    const b = 104 + i * 3;
    params[`mod${i}_src`] = Math.min(20, raw[b] & 31);
    params[`mod${i}_amt`] = d7(raw[b + 1]);
    params[`mod${i}_dst`] = Math.min(32, raw[b + 2] & 63);
  }
  return params;
}

export function encodeMatrix6kFlatParamsToSyx(params = {}, patchName = 'INIT6000', patchNum = 0) {
  const raw = new Uint8Array(PACKED_DATA_LEN);
  const nm = String(patchName || 'INIT6000').toUpperCase().padEnd(8, ' ').slice(0, 8);
  for (let i = 0; i < 8; i++) raw[i] = nm.charCodeAt(i) & 0x3F;

  raw[8] = clamp(params.keyboard_mode, 0, 3);
  raw[9] = u6(params.dco1_freq ?? 24); raw[10] = u6(params.dco1_shape); raw[11] = u6(params.dco1_pw ?? 31);
  raw[12] = clamp(params.dco1_levers ?? 3, 0, 3); raw[13] = clamp(params.dco1_waves ?? 2, 0, 3);
  raw[14] = u6(params.dco2_freq ?? 24); raw[15] = u6(params.dco2_shape); raw[16] = u6(params.dco2_pw ?? 31);
  raw[17] = clamp(params.dco2_levers ?? 3, 0, 3); raw[18] = clamp(params.dco2_waves, 0, 7);
  raw[19] = clamp(params.dco2_detune, -31, 31) & 0x7F;
  raw[20] = u6(params.dco_mix); raw[21] = params.dco1_porta ? 1 : 0; raw[22] = params.dco1_click ? 1 : 0;
  raw[23] = clamp(params.dco2_keyb ?? 3, 0, 3); raw[24] = params.dco2_click ? 1 : 0; raw[25] = clamp(params.sync_mode, 0, 3);
  raw[26] = u7(params.vcf_freq ?? 127); raw[27] = u6(params.vcf_res);
  raw[28] = clamp(params.vcf_levers ?? 3, 0, 3); raw[29] = clamp(params.vcf_keyb ?? 2, 0, 3);
  raw[30] = u6(params.vcf_fm); raw[31] = u6(params.vca1_level ?? 63);
  raw[32] = u6(params.porta_rate); raw[33] = clamp(params.lag_mode, 0, 3); raw[34] = params.legato ? 1 : 0;

  for (let i = 1; i <= 2; i++) {
    const b = 35 + (i - 1) * 7;
    raw[b] = u6(params[`lfo${i}_speed`] ?? 24); raw[b + 1] = clamp(params[`lfo${i}_trigger`], 0, 3);
    raw[b + 2] = params[`lfo${i}_lag`] ? 1 : 0; raw[b + 3] = clamp(params[`lfo${i}_wave`], 0, 6);
    raw[b + 4] = clamp(params[`lfo${i}_retrigger`], 0, 31); raw[b + 5] = clamp(params[`lfo${i}_sample_src`], 0, 20);
    raw[b + 6] = u6(params[`lfo${i}_amp`] ?? 63);
  }
  for (let i = 1; i <= 3; i++) {
    const b = 49 + (i - 1) * 9;
    raw[b] = clamp(params[`env${i}_trigger`], 0, 7); raw[b + 1] = u6(params[`env${i}_delay`]);
    raw[b + 2] = u6(params[`env${i}_attack`]); raw[b + 3] = u6(params[`env${i}_decay`]);
    raw[b + 4] = u6(params[`env${i}_sustain`]); raw[b + 5] = u6(params[`env${i}_release`]);
    raw[b + 6] = u6(params[`env${i}_amp`] ?? 63); raw[b + 7] = clamp(params[`env${i}_lfo_trig`], 0, 3);
    raw[b + 8] = clamp(params[`env${i}_mode`], 0, 3);
  }
  raw[76] = clamp(params.track_source ?? 9, 0, 20);
  for (let i = 1; i <= 5; i++) raw[76 + i] = u6(params[`track_pt${i}`]);
  raw[82] = u6(params.ramp1_rate ?? 20); raw[83] = clamp(params.ramp1_mode, 0, 3);
  raw[84] = u6(params.ramp2_rate ?? 20); raw[85] = clamp(params.ramp2_mode, 0, 3);
  FIXED_KEYS.forEach((k, idx) => { raw[86 + idx] = s7(params[k]); });
  for (let i = 0; i < 10; i++) {
    const b = 104 + i * 3;
    raw[b] = clamp(params[`mod${i}_src`], 0, 20);
    raw[b + 1] = s7(params[`mod${i}_amt`]);
    raw[b + 2] = clamp(params[`mod${i}_dst`], 0, 32);
  }

  const syx = new Uint8Array(PATCH_LEN_BYTES);
  syx[0] = 0xF0; syx[1] = OBERHEIM_MFR; syx[2] = MATRIX_FAMILY; syx[3] = 0x0D; syx[4] = patchNum & 0x7F;
  let sum = 0;
  for (let i = 0; i < PACKED_DATA_LEN; i++) {
    syx[5 + i * 2] = raw[i] & 0x0F;
    syx[5 + i * 2 + 1] = (raw[i] >> 4) & 0x0F;
    sum = (sum + raw[i]) & 0x7F;
  }
  syx[273] = sum; syx[274] = 0xF7;
  return syx;
}

export function decodeMatrix6kNibblePatch(syxBytes) {
  if (!syxBytes || syxBytes.length < PATCH_LEN_BYTES) return null;
  if (syxBytes[0] !== 0xF0 || syxBytes[1] !== OBERHEIM_MFR || syxBytes[2] !== MATRIX_FAMILY) return null;
  if (syxBytes[3] !== 0x01 && syxBytes[3] !== 0x0D) return null;
  const raw = new Uint8Array(PACKED_DATA_LEN);
  let sum = 0;
  for (let i = 0; i < PACKED_DATA_LEN; i++) {
    const b = (syxBytes[5 + i * 2] & 0x0F) | ((syxBytes[5 + i * 2 + 1] & 0x0F) << 4);
    raw[i] = b; sum = (sum + b) & 0x7F;
  }
  let name = '';
  for (let i = 0; i < 8; i++) {
    const c = raw[i] & 0x7F;
    name += (c >= 32 && c < 127) ? String.fromCharCode(c) : (c >= 1 && c <= 31 ? String.fromCharCode(c + 64) : ' ');
  }
  return {
    name: name.trim() || 'MATRIX', checksumValid: sum === (syxBytes[273] & 0x7F), raw,
    params: unpackMatrix6kRawToFlatParams(raw),
    syxHex: Array.from(syxBytes.slice(0, PATCH_LEN_BYTES), (b) => b.toString(16).padStart(2, '0')).join(''),
  };
}

export function parseMatrix6kSyxBuffer(buffer) {
  const bytes = buffer instanceof Uint8Array ? buffer : new Uint8Array(buffer);
  const patches = [];
  for (let i = 0; i < bytes.length; i++) {
    if (bytes[i] !== 0xF0) continue;
    let end = i + 1;
    while (end < bytes.length && bytes[end] !== 0xF7) end++;
    if (end >= bytes.length) break;
    const decoded = decodeMatrix6kNibblePatch(bytes.slice(i, end + 1));
    if (decoded) patches.push(decoded);
    i = end;
  }
  return patches;
}

export function buildMatrix6kParamEditSyx(paramIndex, value7Bit) {
  return new Uint8Array([0xF0, OBERHEIM_MFR, MATRIX_FAMILY, 0x06, paramIndex & 0x7F, value7Bit & 0x7F, 0xF7]);
}
