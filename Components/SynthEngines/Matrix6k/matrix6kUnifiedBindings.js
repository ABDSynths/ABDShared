/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kUnifiedBindings.js
 * Common-denominator bindings & drawer capabilities for matrix6k_synth.
 * Strictly < 50 lines.
 */

export const MATRIX6K_UNIFIED_BINDINGS = Object.freeze({
  coarse: { key: 'dco1_freq', label: 'DCO1 Freq', labelEs: 'Freq DCO1', min: 0, max: 63, defaultValue: 24, bipolar: false, intStep: true },
  fine: { key: 'master_tune', label: 'Master Tune', labelEs: 'Afinación', min: -100, max: 100, defaultValue: 0, bipolar: true },
  pulseWidth: { key: 'dco1_pw', label: 'DCO1 PW', labelEs: 'Ancho Pulso', min: 0, max: 63, defaultValue: 31, intStep: true },
  portaTime: { key: 'porta_rate', label: 'Glide', labelEs: 'Portamento', min: 0, max: 63, defaultValue: 0, log: false, intStep: true },
  cutoffHz: { key: 'vcf_freq', label: 'VCF Cutoff', labelEs: 'Corte VCF', min: 0, max: 127, defaultValue: 127, log: false, intStep: true },
  resonance: { key: 'vcf_res', label: 'VCF Reso', labelEs: 'Resonancia', min: 0, max: 63, defaultValue: 0, intStep: true },
  filterEnvOct: { key: 'fix_vcf_env1', label: 'VCF<-ENV1', labelEs: 'VCF<-ENV1', min: -63, max: 63, defaultValue: 0, bipolar: true, intStep: true },
  attack: { key: 'env2_attack', label: 'Attack', labelEs: 'Ataque', min: 0, max: 63, defaultValue: 2, log: false, intStep: true },
  decay: { key: 'env2_decay', label: 'Decay', labelEs: 'Decaimiento', min: 0, max: 63, defaultValue: 20, log: false, intStep: true },
  sustain: { key: 'env2_sustain', label: 'Sustain', labelEs: 'Sostén', min: 0, max: 63, defaultValue: 63, intStep: true },
  release: { key: 'env2_release', label: 'Release', labelEs: 'Relajación', min: 0, max: 63, defaultValue: 22, log: false, intStep: true },
  lfoRate: { key: 'lfo1_speed', label: 'LFO1 Speed', labelEs: 'Veloc. LFO1', min: 0, max: 63, defaultValue: 24, log: false, intStep: true },
  lfoDepth: { key: 'lfo1_amp', label: 'LFO1 Amp', labelEs: 'Cant. LFO1', min: 0, max: 63, defaultValue: 63, bipolar: false, intStep: true },
  level: { key: 'master_volume', label: 'Volume', labelEs: 'Volumen', min: 0, max: 1.25, defaultValue: 0.8 },
  pan: { key: 'master_pan', label: 'Pan', labelEs: 'Panorama', min: -1, max: 1, defaultValue: 0, bipolar: true },
});

export const MATRIX6K_DRAWER_CAPABILITIES = Object.freeze({
  cutoffOffset: true,
  resonanceOffset: true,
  envAttackOffset: true,
  envDecayOffset: true,
  envReleaseOffset: true,
  vibratoOffset: true,
  pitchCoarse: true,
  pitchFine: true,
  portaMode: true,
  eq: true,
  drive: true,
  sends: true,
  insertFx: true,
  pan: true,
  level: true,
});
