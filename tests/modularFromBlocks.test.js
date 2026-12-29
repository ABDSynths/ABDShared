// @vitest-environment jsdom
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { describe, expect, it } from 'vitest';
import * as catalog from '../Components/SynthEngines/Sys1m/sys1mBlockCatalog.js';
import { filterExposedPorts } from '../Components/UnitKit/unitKitPatchOverlay.js';
import { mountUnitKitV3Surface, resolveVariationCascade } from '../Components/UnitKit/unitKitV3Contract.js';
import {
  compileModulesFromBlockCatalog,
  computeModuleHp,
  projectModularPorts,
  runModularFromBlocksCli,
} from '../Scripts/factory/modular_from_blocks.mjs';

describe('modular:from-blocks, exposeIn, and UnitKit v3 suprablocks', () => {
  it('derives all 9 sys1m modules, filters exposeIn ports, and excludes synth_normalled params', () => {
    const blocks = catalog.buildSys1mBlocks();
    for (const id of ['lfo', 'osc1', 'osc2', 'noise', 'mixer', 'filter', 'pitchEnv', 'filterEnv', 'ampEnv', 'amp', 'voice', 'scatter']) {
      expect(blocks.some((b) => b.id === id)).toBe(true);
    }
    expect(catalog.SYS1M_SUPRABLOCKS.map((s) => s.id)).toEqual(['oscillators', 'envelopes']);
    expect(catalog.SYS1M_SUPRABLOCKS[0].blocks).toEqual(['osc1', 'osc2', 'noise']);
    expect(catalog.SYS1M_SUPRABLOCKS[1].blocks).toEqual(['pitchEnv', 'filterEnv', 'ampEnv']);

    const modules = compileModulesFromBlockCatalog(catalog);
    expect(modules.map((m) => m.id)).toEqual([
      'sys1m_lfo', 'sys1m_osc', 'sys1m_noise', 'sys1m_mixer', 'sys1m_pitch_env',
      'sys1m_vcf', 'sys1m_env', 'sys1m_vca', 'sys1m_scatter',
    ]);
    const mixer = modules.find((m) => m.id === 'sys1m_mixer');
    expect(mixer.params.noise_type).toBeUndefined();
    expect(mixer.ports.map((p) => p.id)).toEqual(['in_1', 'in_2', 'in_sub', 'in_noise', 'ext_in', 'out']);

    const noise = modules.find((m) => m.id === 'sys1m_noise');
    expect(noise.params.noise_type.choices.map((c) => c.label)).toEqual(['Pink', 'White']);
    expect(noise.ports.map((p) => p.id)).toEqual(['out']);
    expect(computeModuleHp({ a: {}, b: {} }, [{ id: 'in' }, { id: 'out' }])).toBe(6);

    const mixedPorts = [
      { port: 'internal_only', direction: 'out', signal: 'cv' },
      { port: 'synth_only', direction: 'out', signal: 'cv', exposeIn: ['synth'] },
      { port: 'mod_only', direction: 'in', signal: 'audio', exposeIn: ['modular'] },
      { port: 'both', direction: 'out', signal: 'audio', exposeIn: ['synth', 'modular'] },
    ];
    expect(filterExposedPorts(mixedPorts, 'synth').map((p) => p.port)).toEqual(['synth_only', 'both']);
    expect(projectModularPorts(mixedPorts).map((p) => p.id)).toEqual(['mod_only', 'both']);
  });

  it('applies suprablock style precedence in UnitKit v3 without projecting suprablocks to modular', () => {
    const resolved = resolveVariationCascade({
      uiDefaults: { variant: 'ms2000', size: 'md' },
      suprablockSkin: { variant: 'roland-alpha', size: 'sm' },
      blockSkin: { variant: 'junio', size: 'lg' },
    });
    expect(resolved.variant).toBe('roland-alpha');
    expect(resolved.size).toBe('sm');

    const host = document.createElement('div');
    const surface = mountUnitKitV3Surface(host, null, null, {
      suprablocks: [{ id: 'osc_group', title: 'OSC & NOISE', titleEs: 'OSC Y RUIDO', skin: { variant: 'roland-alpha' }, blocks: ['osc1', 'noise'] }],
      blocks: [
        { id: 'osc1', order: 1, title: 'OSC 1', basic: [{ key: 'c1', label: 'Color', min: 0, max: 1, defaultValue: 0 }] },
        { id: 'noise', order: 2, title: 'NOISE', basic: [{ key: 'n1', label: 'Type', min: 0, max: 1, defaultValue: 0 }] },
        { id: 'vcf', order: 3, title: 'VCF', basic: [{ key: 'v1', label: 'Cutoff', min: 0, max: 1, defaultValue: 0.5 }] },
      ],
    });
    const supra = host.querySelector('.abd-kit-suprablock[data-suprablock="osc_group"]');
    expect(supra).toBeTruthy();
    expect(supra.querySelectorAll('.abd-kit-card').length).toBe(2);
    expect(host.querySelectorAll('.abd-kit-v3-grid > .abd-kit-card').length).toBe(1);
    surface.destroy();
  });

  it('writes, verifies and detects drift in temp directory and matches ABDModular/specs/modules', async () => {
    const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'abd-modfromblk-'));
    const io = { log: () => {}, error: () => {} };
    try {
      expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--write', '--out', tmp], io)).toBe(0);
      expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--check', '--out', tmp], io)).toBe(0);

      fs.writeFileSync(path.join(tmp, 'sys1m_lfo.module.json'), '{"drift":true}\n', 'utf8');
      expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--check', '--out', tmp], io)).toBe(1);
    } finally {
      fs.rmSync(tmp, { recursive: true, force: true });
    }
    // Paridad con el repo hermano ABDModular solo si esta presente (falta en el job web aislado de tests.yml;
    // synth-factory-gate.yml lo clona y lo verifica).
    if (fs.existsSync(path.resolve(process.cwd(), '../ABDModular/specs/modules'))) {
      expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--check'], io)).toBe(0);
    }
  });
});
