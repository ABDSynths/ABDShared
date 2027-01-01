/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kParamSpecs.js
 * Clean-room parameter specifications & 32 factory patch names for matrix6k_synth.
 * Strictly < 160 lines.
 */

import specJson from '../../../Contracts/oberheim_matrix6k_parameter_spec.json' with { type: 'json' };

export const MATRIX6K_MANIFEST = Object.freeze({
  typeId: 'matrix6k_synth',
  displayName: 'Oberheim Matrix-6000',
  shortBadge: 'MTRX',
  themeId: 'matrix6k-dark',
  defaultPresetName: '01 Matrix Brass',
  defaultCategoryId: 'brass',
  defaultVoices: 6,
  maxVoices: 12,
});

export const MATRIX6K_MOD_SOURCES = Object.freeze([
  'Unused', 'Env 1', 'Env 2', 'Env 3', 'LFO 1', 'LFO 2', 'Vibrato',
  'Ramp 1', 'Ramp 2', 'Keyboard', 'Portamento', 'Tracking', 'Gate',
  'Velocity', 'Release Vel', 'Pressure', 'Pedal 1', 'Pedal 2',
  'Lever 1', 'Lever 2', 'Lever 3',
]);

export const MATRIX6K_MOD_DESTS = Object.freeze([
  'Unused',
  'DCO 1 Freq', 'DCO 1 PW', 'DCO 1 Shape',
  'DCO 2 Freq', 'DCO 2 PW', 'DCO 2 Shape',
  'DCO Mix', 'VCF FM', 'VCF Freq', 'VCF Res',
  'VCA 1', 'VCA 2',
  'Env 1 Delay', 'Env 1 Attack', 'Env 1 Decay', 'Env 1 Release', 'Env 1 Amp',
  'Env 2 Delay', 'Env 2 Attack', 'Env 2 Decay', 'Env 2 Release', 'Env 2 Amp',
  'Env 3 Delay', 'Env 3 Attack', 'Env 3 Decay', 'Env 3 Release', 'Env 3 Amp',
  'LFO 1 Speed', 'LFO 1 Amp', 'LFO 2 Speed', 'LFO 2 Amp',
  'Porta Rate',
]);

export const MATRIX6K_FACTORY_PRESETS = Object.freeze([
  { id: 0, name: '01 Matrix Brass', category: 'brass' },
  { id: 1, name: '02 Analog Strings', category: 'strings' },
  { id: 2, name: '03 CEM Bass', category: 'bass' },
  { id: 3, name: '04 Sync Lead', category: 'lead' },
  { id: 4, name: '05 Warm Pad', category: 'pad' },
  { id: 5, name: '06 Poly Pluck', category: 'pluck' },
  { id: 6, name: '07 Filter Sweep', category: 'pad' },
  { id: 7, name: '08 FM Bell', category: 'keys' },
  { id: 8, name: '09 Reso Funk', category: 'bass' },
  { id: 9, name: '10 Choir Air', category: 'pad' },
  { id: 10, name: '11 Unison Fifths', category: 'lead' },
  { id: 11, name: '12 Electric Keys', category: 'keys' },
  { id: 12, name: '13 Dark Drone', category: 'fx' },
  { id: 13, name: '14 Percussive Hit', category: 'pluck' },
  { id: 14, name: '15 Soft Flute', category: 'woodwind' },
  { id: 15, name: '16 Cyber Arpeggio', category: 'synth' },
  { id: 16, name: '17 Detuned Saw', category: 'lead' },
  { id: 17, name: '18 Glassy Pad', category: 'pad' },
  { id: 18, name: '19 Sub Punch', category: 'bass' },
  { id: 19, name: '20 PWM Lush', category: 'strings' },
  { id: 20, name: '21 Matrix Clav', category: 'keys' },
  { id: 21, name: '22 Sci-Fi Zap', category: 'fx' },
  { id: 22, name: '23 Octave Organ', category: 'organ' },
  { id: 23, name: '24 Velocity Horn', category: 'brass' },
  { id: 24, name: '25 Ramp Swell', category: 'pad' },
  { id: 25, name: '26 Tracking Acid', category: 'bass' },
  { id: 26, name: '27 Hard Sync Solo', category: 'lead' },
  { id: 27, name: '28 Mellow Marimba', category: 'pluck' },
  { id: 28, name: '29 Stereo Clouds', category: 'pad' },
  { id: 29, name: '30 Metallic Clang', category: 'fx' },
  { id: 30, name: '31 Classic Poly', category: 'synth' },
  { id: 31, name: '32 Init 6000', category: 'init' },
]);

export const MATRIX6K_PARAM_SPECS = Object.freeze(
  (specJson.parameters || []).map((p) => Object.freeze({
    key: p.id,
    label: p.shortName || p.name,
    fullName: p.name,
    section: p.section,
    role: p.type === 'choice' ? 'choice' : ((p.type === 'boolean' || p.type === 'bool') ? 'boolean' : 'knob'),
    min: p.min,
    max: p.max,
    defaultValue: p.default,
    step: p.step ?? 1,
    bipolar: p.min < 0,
    choices: p.choices || null,
    unit: p.unit || '',
  })),
);

export const MATRIX6K_PARAM_LOOKUP = Object.freeze(
  Object.fromEntries(MATRIX6K_PARAM_SPECS.map((sp) => [sp.key, sp])),
);
