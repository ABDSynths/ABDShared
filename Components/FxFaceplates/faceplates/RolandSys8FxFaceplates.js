/**
 * ABDShared -- Components/FxFaceplates/faceplates/RolandSys8FxFaceplates.js
 * Bespoke 19'' Faceplates for Roland SYSTEM-8 Pedal/Tone, Delay/Chorus & Reverb.
 * Reuses RolandLa50FxFaceplate chassis with hardware spec injection.
 * Strictly < 90 lines. 100% tokenized.
 */

import { RolandLa50FxFaceplate } from './RolandLa50FxFaceplates.js';

const SYS8_PEDAL_MODES = ['OD', 'DS', 'MT', 'FZ', 'CR', 'PH'];
const SYS8_DLY_MODES = ['DLY', 'PAN', 'CH1', 'CH2', 'FL', 'DLY+CH'];
const SYS8_REV_MODES = ['AMBI', 'ROOM', 'HALL 1', 'HALL 2', 'PLATE', 'MOD'];
const fmtPct = (v) => `${Math.round(v * 100)}%`;
const fmtBiPct = (v) => `${v >= 0.5 ? '+' : ''}${Math.round((v - 0.5) * 200)}%`;

export const ROLAND_SYS8_FX_SPECS = {
  roland_sys8_pedal: {
    cls: 'abd-roland-sys8-pedal-faceplate',
    banner: 'ROLAND SYSTEM-8 PEDAL & AMP TONE',
    sub: '6-MODE ACB PEDAL (OD/DS/MT/FZ/CR/PH) · 750 HZ TILT',
    image: 'assets/fx/models/roland_sys8_pedal.webp',
    modeKey: 'pedalType',
    modes: SYS8_PEDAL_MODES.map((lbl, i) => [lbl, i / 5]),
    knobs: [
      ['pedalType', 'PEDAL TYPE', 0.0, (v) => SYS8_PEDAL_MODES[Math.min(5, Math.round(v * 5))]],
      ['fxDepth', 'DEPTH', 0.45, fmtPct],
      ['fxTone', 'PEDAL TONE', 0.5, fmtBiPct],
      ['ampTone', 'AMP TONE', 0.5, fmtBiPct],
    ],
  },
  roland_sys8_delay_chorus: {
    cls: 'abd-roland-sys8-delay-chorus-faceplate',
    banner: 'ROLAND SYSTEM-8 ACB DELAY / CHORUS',
    sub: '6-MODE DELAY/CHORUS/FLANGER · 630-12500 HZ HICUT',
    image: 'assets/fx/models/roland_sys8_delay_chorus.webp',
    modeKey: 'delayType',
    modes: SYS8_DLY_MODES.map((lbl, i) => [lbl, i / 5]),
    knobs: [
      ['delayType', 'TYPE', 0.0, (v) => SYS8_DLY_MODES[Math.min(5, Math.round(v * 5))]],
      ['delayTime', 'TIME', 0.30, (v) => `${Math.round(17 + v * 983)}ms`],
      ['dlyHiCut', 'HI CUT', 0.50, (v) => `${Math.round(630 + v * 11870)}Hz`],
      ['delayLevel', 'LEVEL', 0.45, fmtPct],
    ],
  },
  roland_sys8_reverb: {
    cls: 'abd-roland-sys8-reverb-faceplate',
    banner: 'ROLAND SYSTEM-8 ACB REVERB',
    sub: '6-ALGO SCHROEDER TANK · PRE-DELAY',
    image: 'assets/fx/models/roland_sys8_reverb.webp',
    modeKey: 'reverbType',
    modes: SYS8_REV_MODES.map((lbl, i) => [lbl, i / 5]),
    knobs: [
      ['reverbType', 'TYPE', 0.4, (v) => SYS8_REV_MODES[Math.min(5, Math.round(v * 5))]],
      ['reverbTime', 'TIME', 0.65, fmtPct],
      ['preDelay', 'PRE-DELAY', 0.15, (v) => `${Math.round(v * 100)}ms`],
      ['reverbLevel', 'LEVEL', 0.40, fmtPct],
    ],
  },
};

export const createRolandSys8PedalFaceplate = (c, b, o) => new RolandLa50FxFaceplate(c, b, {
  ...o, algoId: 'roland_sys8_pedal', spec: ROLAND_SYS8_FX_SPECS.roland_sys8_pedal,
});
export const createRolandSys8DelayChorusFaceplate = (c, b, o) => new RolandLa50FxFaceplate(c, b, {
  ...o, algoId: 'roland_sys8_delay_chorus', spec: ROLAND_SYS8_FX_SPECS.roland_sys8_delay_chorus,
});
export const createRolandSys8ReverbFaceplate = (c, b, o) => new RolandLa50FxFaceplate(c, b, {
  ...o, algoId: 'roland_sys8_reverb', spec: ROLAND_SYS8_FX_SPECS.roland_sys8_reverb,
});
