/**
 * ABDShared -- Components/FxFaceplates/faceplates/RolandSys1mFxFaceplates.js
 * Bespoke 19'' Faceplates for Roland SYSTEM-1m Tone/Crusher, Delay & Reverb.
 * Reuses RolandLa50FxFaceplate chassis with hardware spec injection.
 * Strictly < 90 lines. 100% tokenized.
 */

import { RolandLa50FxFaceplate } from './RolandLa50FxFaceplates.js';

const SYS1M_DLY_MODES = ['SINGLE', 'PAN', 'STEREO'];
const SYS1M_REV_MODES = ['AMBIENCE', 'ROOM', 'HALL 1', 'HALL 2', 'PLATE'];
const fmtPct = (v) => `${Math.round(v * 100)}%`;

export const ROLAND_SYS1M_FX_SPECS = {
  roland_sys1m_tone_crusher: {
    cls: 'abd-roland-sys1m-tone-faceplate',
    banner: 'ROLAND SYSTEM-1m AMP TONE & CRUSHER',
    sub: '700/800 HZ DUAL-PIVOT TILT · ACB CRUSHER',
    image: 'assets/fx/models/roland_sys1m_tone_crusher.webp',
    knobs: [
      ['tone', 'AMP TONE', 0.5, (v) => `${v >= 0.5 ? '+' : ''}${Math.round((v - 0.5) * 200)}%`],
      ['crusher', 'CRUSHER', 0.0, fmtPct],
    ],
  },
  roland_sys1m_delay: {
    cls: 'abd-roland-sys1m-delay-faceplate',
    banner: 'ROLAND SYSTEM-1m ACB DELAY',
    sub: '3-MODE STEREO DELAY · 400-3000 HZ LPF',
    image: 'assets/fx/models/roland_sys1m_delay.webp',
    modeKey: 'delayType',
    modes: SYS1M_DLY_MODES.map((lbl, i) => [lbl, i / 2]),
    knobs: [
      ['delayType', 'DELAY TYPE', 1.0, (v) => SYS1M_DLY_MODES[Math.min(2, Math.round(v * 2))]],
      ['delayTime', 'DELAY TIME', 0.25, (v) => `${Math.round(15 + v * 785)}ms`],
      ['delayLpf', 'DELAY LPF', 0.70, (v) => `${Math.round(400 + v * 2600)}Hz`],
      ['delayLevel', 'DELAY LEVEL', 0.35, fmtPct],
    ],
  },
  roland_sys1m_reverb: {
    cls: 'abd-roland-sys1m-reverb-faceplate',
    banner: 'ROLAND SYSTEM-1m ACB REVERB',
    sub: '5-ALGO SCHROEDER TANK · PRE-DELAY',
    image: 'assets/fx/models/roland_sys1m_reverb.webp',
    modeKey: 'reverbType',
    modes: SYS1M_REV_MODES.map((lbl, i) => [lbl, i / 4]),
    knobs: [
      ['reverbType', 'REVERB TYPE', 0.5, (v) => SYS1M_REV_MODES[Math.min(4, Math.round(v * 4))]],
      ['preDelay', 'PRE-DELAY', 0.12, (v) => `${Math.round(v * 100)}ms`],
      ['reverbLevel', 'REVERB LEVEL', 0.35, fmtPct],
    ],
  },
};

export const createRolandSys1mToneCrusherFaceplate = (c, b, o) => new RolandLa50FxFaceplate(c, b, {
  ...o, algoId: 'roland_sys1m_tone_crusher', spec: ROLAND_SYS1M_FX_SPECS.roland_sys1m_tone_crusher,
});
export const createRolandSys1mDelayFaceplate = (c, b, o) => new RolandLa50FxFaceplate(c, b, {
  ...o, algoId: 'roland_sys1m_delay', spec: ROLAND_SYS1M_FX_SPECS.roland_sys1m_delay,
});
export const createRolandSys1mReverbFaceplate = (c, b, o) => new RolandLa50FxFaceplate(c, b, {
  ...o, algoId: 'roland_sys1m_reverb', spec: ROLAND_SYS1M_FX_SPECS.roland_sys1m_reverb,
});
