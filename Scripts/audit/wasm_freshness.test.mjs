import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { afterEach, describe, expect, it } from 'vitest';
import { computeSynthWasmMeta, findWasmBinary, verifySynthWasmFreshness } from './wasm_freshness.mjs';
import { auditCodeOrphansAndHomonyms } from './audit_orphans_homonyms.mjs';
import { buildStatusMarkdown } from './generate_status_md.mjs';

const tempDirs = [];

function makeTempRepo(relFile) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'abd-wasm-find-'));
  tempDirs.push(dir);
  const full = path.join(dir, relFile);
  fs.mkdirSync(path.dirname(full), { recursive: true });
  fs.writeFileSync(full, 'wasm-stub');
  return { dir, full };
}

afterEach(() => {
  while (tempDirs.length > 0) {
    fs.rmSync(tempDirs.pop(), { recursive: true, force: true });
  }
});

describe('findWasmBinary', () => {
  it('detects worklet, legacy WebUI/wasm, SINGLE_FILE _dsp.js, and Juno paths', () => {
    const cases = [
      'WebUI/public/worklet/neuronik_dsp.wasm',
      'WebUI/wasm/abdeep_dsp.wasm',
      'WebUI/wasm/cz101_dsp.js',
      'Source/UI/WebUI/wasm/abdjunio601_wasm.wasm',
    ];
    for (const rel of cases) {
      const { dir, full } = makeTempRepo(rel);
      expect(findWasmBinary(dir)).toBe(full);
    }
  });

  it('prefers .wasm over _dsp.js inside WebUI/wasm', () => {
    const { dir, full } = makeTempRepo('WebUI/wasm/abdeep_dsp.wasm');
    fs.writeFileSync(path.join(dir, 'WebUI/wasm/abdeep_dsp.js'), 'glue');
    expect(findWasmBinary(dir)).toBe(full);
  });

  it('verifySynthWasmFreshness detects missing_meta and auditCodeOrphansAndHomonyms returns report', () => {
    const { dir } = makeTempRepo('WebUI/src/wasm/demo_dsp.wasm');
    const ver = verifySynthWasmFreshness(dir);
    expect(ver.ok).toBe(false);
    expect(ver.status).toBe('missing_meta');
    const aud = auditCodeOrphansAndHomonyms();
    expect(aud.totalFiles).toBeGreaterThan(20);
    const md = buildStatusMarkdown(dir, { ctestPassed: '2', ctestTotal: '2' });
    expect(md).toContain('2/2 PASS');
  });

  it('excludes gitignored generated files while keeping tracked generated files', () => {
    const { dir } = makeTempRepo('WebUI/src/wasm/demo_dsp.wasm');
    const git = (args) => {
      const r = spawnSync('git', args, { cwd: dir, encoding: 'utf8' });
      expect(r.status).toBe(0);
    };
    git(['init']);
    fs.writeFileSync(path.join(dir, '.gitignore'), 'Source/Generated/\n');
    fs.mkdirSync(path.join(dir, 'Source/Generated'), { recursive: true });
    fs.writeFileSync(path.join(dir, 'Source/dsp.cpp'), 'int dsp() { return 1; }\n');
    fs.writeFileSync(path.join(dir, 'Source/Generated/Tracked.gen.h'), '#pragma once\nconstexpr int kV = 1;\n');
    git(['add', '.gitignore', 'Source/dsp.cpp']);
    git(['add', '-f', 'Source/Generated/Tracked.gen.h']);

    const meta = computeSynthWasmMeta(dir);
    fs.writeFileSync(path.join(dir, 'WebUI/src/wasm/wasm-build-meta.json'), JSON.stringify(meta, null, 2));

    fs.writeFileSync(path.join(dir, 'Source/Generated/ModuleSpecs.gen.h'), '#pragma once\nconstexpr int kIgnored = 99;\n');
    expect(verifySynthWasmFreshness(dir).ok).toBe(true);

    fs.writeFileSync(path.join(dir, 'Source/Generated/Tracked.gen.h'), '#pragma once\nconstexpr int kV = 2;\n');
    const ver = verifySynthWasmFreshness(dir);
    expect(ver.ok).toBe(false);
    expect(ver.status).toBe('stale');
  });
});
