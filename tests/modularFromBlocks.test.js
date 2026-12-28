import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { describe, expect, it } from 'vitest';
import * as catalog from '../Components/SynthEngines/Sys1m/sys1mBlockCatalog.js';
import {
  compileModulesFromBlockCatalog,
  computeModuleHp,
  runModularFromBlocksCli,
} from '../Scripts/factory/modular_from_blocks.mjs';

describe('modular:from-blocks (SSOT BlockCatalog + CDD v2.0 -> .module.json)', () => {
  it('derives all 8 sys1m modules, separates scatter block, and autocalculates HP', () => {
    const blocks = catalog.buildSys1mBlocks();
    expect(blocks.some((b) => b.id === 'scatter')).toBe(true);
    expect(blocks.find((b) => b.id === 'pitchVoice')?.basic.some((p) => p.key === 'scatter_type')).toBe(false);

    const modules = compileModulesFromBlockCatalog(catalog);
    expect(modules.map((m) => m.id)).toEqual([
      'sys1m_lfo', 'sys1m_osc', 'sys1m_mixer', 'sys1m_pitch_env',
      'sys1m_vcf', 'sys1m_env', 'sys1m_vca', 'sys1m_scatter',
    ]);
    const lfo = modules.find((m) => m.id === 'sys1m_lfo');
    expect(lfo.params.lfo_pitch_depth).toBeUndefined();
    expect(lfo.params.jack_lfo_sync_in).toBeUndefined();
    expect(lfo.params.wave.widget).toBe('segmented');
    expect(lfo.params.wave.choices.map((c) => c.label)).toEqual(['SINE', 'TRI', 'SAW', 'SQR', 'S&H', 'CHAOS']);
    expect(lfo.metadata.rack.hp).toBe(10);

    const osc = modules.find((m) => m.id === 'sys1m_osc');
    expect(osc.params.coarse).toMatchObject({ min: -11, max: 11, units: 'st' });
    expect(osc.params.fine).toMatchObject({ min: -100, max: 100, units: 'ct' });
    expect(osc.metadata.rack.hp).toBe(12);

    const env = modules.find((m) => m.id === 'sys1m_env');
    expect(env.params.curve.choices.map((c) => c.label)).toEqual(['AMP', 'FILTER']);
    expect(env.params.curve.tier).toBe('expanded');
    expect(computeModuleHp({ a: {}, b: {} }, [{ id: 'in' }, { id: 'out' }])).toBe(6);
  });

  it('writes, verifies and detects drift in temp directory and matches ABDModular/specs/modules', async () => {
    const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'abd-modfromblk-'));
    const io = { log: () => {}, error: () => {} };
    try {
      expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--write', '--out', tmp], io)).toBe(0);
      expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--check', '--out', tmp], io)).toBe(0);

      const lfoPath = path.join(tmp, 'sys1m_lfo.module.json');
      fs.writeFileSync(lfoPath, '{"drift":true}\n', 'utf8');
      expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--check', '--out', tmp], io)).toBe(1);
    } finally {
      fs.rmSync(tmp, { recursive: true, force: true });
    }

    expect(await runModularFromBlocksCli(['--synth', 'sys1m', '--check'], io)).toBe(0);
  });
});
