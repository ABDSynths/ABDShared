import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { afterEach, describe, expect, it } from 'vitest';
import { computeFilesSha256, computeSynthWasmMeta, findWasmBinary, verifySynthWasmFreshness } from './wasm_freshness.mjs';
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

  it('hashes referenced Code/SynthEngines/* via include or CMake target', () => {
    const base = makeTempRepo('WebUI/src/wasm/demo_dsp.wasm');
    fs.mkdirSync(path.join(base.dir, 'Source'), { recursive: true });
    fs.writeFileSync(path.join(base.dir, 'Source/dsp.cpp'), 'int main() { return 0; }\n');

    const m6k = makeTempRepo('WebUI/src/wasm/demo_dsp.wasm');
    fs.mkdirSync(path.join(m6k.dir, 'Source'), { recursive: true });
    fs.writeFileSync(path.join(m6k.dir, 'Source/dsp.cpp'), '#include "SynthEngines/Matrix6k/Matrix6kCurves.h"\n');

    const sys8 = makeTempRepo('WebUI/src/wasm/demo_dsp.wasm');
    fs.mkdirSync(path.join(sys8.dir, 'Source'), { recursive: true });
    fs.writeFileSync(path.join(sys8.dir, 'Source/dsp.cpp'), '#include "SynthEngines/Sys8/Sys8Engine.h"\n');

    const cmakeRef = makeTempRepo('WebUI/src/wasm/demo_dsp.wasm');
    fs.mkdirSync(path.join(cmakeRef.dir, 'Source'), { recursive: true });
    fs.mkdirSync(path.join(cmakeRef.dir, 'wasm'), { recursive: true });
    fs.writeFileSync(path.join(cmakeRef.dir, 'Source/dsp.cpp'), 'int main() { return 0; }\n');
    fs.writeFileSync(path.join(cmakeRef.dir, 'wasm/CMakeLists.txt'), 'target_link_libraries(t ABDShared::Matrix6kSynth)\n');

    const hBase = computeSynthWasmMeta(base.dir).dspSourcesSha256;
    const hM6k = computeSynthWasmMeta(m6k.dir).dspSourcesSha256;
    const hSys8 = computeSynthWasmMeta(sys8.dir).dspSourcesSha256;
    const hCmake = computeSynthWasmMeta(cmakeRef.dir).dspSourcesSha256;

    expect(hM6k).not.toBe(hBase);
    expect(hM6k).not.toBe(hSys8);
    expect(hCmake).not.toBe(hBase);
    expect(hCmake).not.toBe(hSys8);
  });

  it('sorts files by POSIX relative path regardless of input order', () => {
    const { dir } = makeTempRepo('WebUI/src/wasm/demo_dsp.wasm');
    const a = path.join(dir, 'Source/DSP/Clds.cpp');
    const b = path.join(dir, 'Source/DSP/Modules/A.h');
    fs.mkdirSync(path.dirname(b), { recursive: true });
    fs.writeFileSync(a, 'int c = 1;\n');
    fs.writeFileSync(b, 'int a = 2;\n');
    expect(computeFilesSha256([a, b], dir)).toBe(computeFilesSha256([b, a], dir));
  });
});
