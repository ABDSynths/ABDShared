import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { describe, expect, it } from 'vitest';
import { evaluateRepoRules, stripCommentsForCode } from '../Scripts/audit/audit_rules.mjs';
import { runSuiteAudit } from '../Scripts/audit/suite_audit.mjs';
import { runSynthCertify } from '../Scripts/audit/synth_certify.mjs';
import { runSynthDoctor } from '../Scripts/audit/synth_doctor.mjs';
import { syncRepoVersion } from '../Scripts/audit/sync_synth_version.mjs';
import { allocateProductIds, runSynthNew } from '../Scripts/factory/synth_new.mjs';
import { runOrphansAudit } from '../Scripts/audit/audit_orphans_homonyms.mjs';
import { runPartitionAudit } from '../Scripts/audit/audit_code_partition.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..');

describe('Fase F5 Factory Generator & Deterministic Rule Auditor', () => {
  it('evaluateRepoRules detects RT-001, SEC-001, ARCH-001 (comment-stripped), ARCH-002, PATH-001, UI-001 and line numbers', () => {
    const repo = { repo: 'MockSynth', requiresManifest: true, hasManifest: false };
    const files = [
      { path: 'CMakeLists.txt', content: 'juce_add_plugin(MockSynth)' },
      { path: 'dry/CMakeLists.txt', content: '# Arquitectura CLAP C++20 (0 % JUCE)\nfind_package(JUCE REQUIRED)' },
      { path: 'wasm/CMakeLists.txt', content: 'target_include_directories(m PRIVATE juce_shim)' },
      { path: 'Source/Legacy.cpp', content: '#include <JuceHeader.h>\njuce::AudioBuffer<float> buf;' },
      { path: 'Source/Clean.cpp', content: '// Port de juce::Reverb — pure C++20 CLAP\n/* juce::String */\nint ok = 1;' },
      { path: 'Source/State/parameters_schema.json', content: '{}' },
      { path: 'Source/Plugin/MockAudio.cpp', content: 'bool renderBlock(){ std::lock_guard<std::mutex> lk(m); return true; }' },
      { path: 'WebUI/src/bad.js', content: 'eval("1+1");' },
      { path: 'WebUI/src/styles/app.css', content: 'body { color: #ff0000; }' },
      { path: 'WebUI/src/ok_arrows.js', content: 'export const copy = "© 2026 ABDSynths ◀ ▶ ↔";' },
      { path: 'WebUI/src/bad_emoji.js', content: 'export const icon = "📁";' },
      { path: 'Extra.abdbank', content: '' },
    ];
    const all = evaluateRepoRules(repo, files);
    const ids = all.map((f) => f.ruleId);
    expect(ids).toEqual(expect.arrayContaining(['MAN-001', 'ARCH-001', 'ARCH-002', 'RT-001', 'SEC-001', 'UI-001', 'UI-002', 'PATH-001']));
    expect(all.filter((f) => f.ruleId === 'UI-002').map((f) => f.file)).toEqual(['WebUI/src/bad_emoji.js']);
    const archHits = all.filter((f) => f.ruleId === 'ARCH-001').map((f) => f.file).sort();
    expect(archHits).toEqual(['CMakeLists.txt', 'Source/Legacy.cpp', 'dry/CMakeLists.txt', 'wasm/CMakeLists.txt']);
    expect(stripCommentsForCode('Source/Clean.cpp', '// juce::Reverb\nint x = 1;')).not.toContain('juce::');
    const dangerOnly = evaluateRepoRules(repo, files, { minSeverity: 'danger' });
    expect(dangerOnly.map((f) => f.ruleId).sort()).toEqual(['RT-001', 'SEC-001']);
    const dspOnly = evaluateRepoRules(repo, files, { domain: 'dsp' });
    expect(dspOnly.every((f) => f.domain === 'dsp')).toBe(true);
  });

  const hasSiblingSynths = fs.existsSync(path.join(SHARED_ROOT, '..', 'ABDRD50', 'synth.manifest.json'))
    && fs.existsSync(path.join(SHARED_ROOT, '..', 'ABDRJV880', 'synth.manifest.json'))
    && fs.existsSync(path.join(SHARED_ROOT, '..', 'ABDRD70', 'synth.manifest.json'));

  it.skipIf(!hasSiblingSynths)('suite:audit supports markdown output and synth:certify passes on ABDRD50', () => {
    const mdLogs = [];
    expect(runSuiteAudit(['--scope', 'repo:abdrd50', '--format', 'markdown'], { log: (m) => mdLogs.push(m), error: (m) => mdLogs.push(m) })).toBe(0);
    expect(mdLogs[0]).toContain('# Informe suite:audit');
    const certLogs = [];
    expect(runSynthCertify(['--repo', 'abdrd50'], { log: (m) => certLogs.push(m), error: (m) => certLogs.push(m) })).toBe(0);
    expect(certLogs.join('\n')).toContain('Zero-JUCE=OK');
  });

  it.skipIf(!hasSiblingSynths)('suite:audit passes with 0 medium+ findings on ABDRD50 and 0 dsp/webui findings (0 JUCE) on ABDRJV880', () => {
    const d50Logs = [];
    expect(runSuiteAudit(['--scope', 'repo:abdrd50', '--fail-on', 'medium'], { log: (m) => d50Logs.push(m), error: (m) => d50Logs.push(m) })).toBe(0);
    expect(d50Logs[0]).toContain('Hallazgos: 0');
    for (const domain of ['dsp', 'webui', 'contracts']) {
      const jvLogs = [];
      expect(runSuiteAudit(['--scope', 'repo:abdrjv880', '--domain', domain, '--fail-on', 'medium'], { log: (m) => jvLogs.push(m), error: (m) => jvLogs.push(m) })).toBe(0);
      expect(jvLogs[0]).toContain('Hallazgos: 0');
    }
  });

  it.skipIf(!hasSiblingSynths)('synth:doctor reports all 23 products with manifest=OK', () => {
    const logs = [];
    const code = runSynthDoctor(['--all'], { log: (m) => logs.push(m), error: (m) => logs.push(m) });
    expect(code).toBe(0);
    const okLines = logs.filter((l) => l.includes('manifest=OK'));
    expect(okLines.length).toBe(23);
  }, 20000);

  it('synth:new allocates collision-free TUID, AU subtype and devPort in --dry-run', () => {
    const alloc = allocateProductIds({ products: [{ vst3Tuid: '414244534B31535953594E5400000001', auSubtype: 'K1SY', devPort: 5370 }] }, 'abdk1');
    expect(alloc.vst3Tuid).toMatch(/^[0-9A-F]{32}$/);
    expect(alloc.auSubtype).toHaveLength(4);
    expect(alloc.devPort).toBeGreaterThanOrEqual(5371);
    const logs = [];
    expect(runSynthNew(['--id', 'abdk1test', '--repo', 'ABDK1Test', '--dry-run'], { log: (m) => logs.push(m), error: (m) => logs.push(m) })).toBe(0);
    expect(logs[0]).toContain('DRY-RUN OK');
  });

  it.skipIf(!hasSiblingSynths)('evaluateRepoRules detects PATH-003, MAN-002, MAN-003 and syncRepoVersion checks ABDRD70', () => {
    const repo = { repo: 'MockSynth', requiresManifest: true, hasManifest: true };
    const files = [
      { path: 'synth.manifest.json', content: JSON.stringify({ schemaVersion: '1.0.0', productId: 'mock', workspace: { abdSharedVersion: '2.0.0' } }) },
      { path: 'build.bat', content: 'set ROOT=D:\\desarrollos\\ABDSynths\\Mock' },
    ];
    const ids = evaluateRepoRules(repo, files).map((f) => f.ruleId);
    expect(ids).toEqual(expect.arrayContaining(['MAN-002', 'MAN-003', 'PATH-003']));
    const d70 = syncRepoVersion(path.resolve('..', 'ABDRD70'), { write: false });
    expect(d70.ok).toBe(true);
    const mismatch = syncRepoVersion(path.resolve('..', 'ABDRD70'), { write: false, expectedSharedVersion: '2.0.0' });
    expect(mismatch.ok).toBe(false);
    expect(mismatch.drifts[0]).toContain('workspace.abdSharedVersion');
  });

  it('CMake [ABDShared Version Gate] fails configure when consumer abdSharedVersion mismatches coreVersion', () => {
    const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'abd-ver-gate-'));
    try {
      const sharedCode = path.join(SHARED_ROOT, 'Code').replace(/\\/g, '/');
      fs.writeFileSync(path.join(tmp, 'synth.manifest.json'), JSON.stringify({
        schemaVersion: '1.0.0', version: '0.1.0', productId: 'tmpgate',
        workspace: { abdSharedVersion: '2.0.0' },
      }), 'utf8');
      fs.writeFileSync(path.join(tmp, 'CMakeLists.txt'), `cmake_minimum_required(VERSION 3.22)\nproject(TmpGate LANGUAGES NONE)\nadd_subdirectory("${sharedCode}" abd_build)\n`, 'utf8');
      const res = spawnSync('cmake', ['-S', tmp, '-B', path.join(tmp, 'b')], { encoding: 'utf8' });
      expect(res.status).not.toBe(0);
      expect(res.stderr + res.stdout).toContain('[ABDShared Version Gate]');
    } finally {
      fs.rmSync(tmp, { recursive: true, force: true });
    }
  }, 60000);

  it('Contracts/mcx_engine_indices.json matches McxEngineRegistry.h and _Deprecados/Code_JUCE is removed', () => {
    const idxDoc = JSON.parse(fs.readFileSync(path.join(SHARED_ROOT, 'Contracts', 'mcx_engine_indices.json'), 'utf8'));
    const byType = new Map(idxDoc.engines.map((e) => [e.typeId, e.index]));
    expect(byType.get('d110_synth')).toBe(21);
    expect(byType.get('cm32_synth')).toBe(22);
    expect(byType.get('d70_synth')).toBe(23);
    expect(byType.get('u220_synth')).toBe(30);
    expect(byType.get('mc303_synth')).toBe(53);
    expect(fs.existsSync(path.join(SHARED_ROOT, '_Deprecados', 'Code_JUCE'))).toBe(false);
  });

  it('audit:orphans --check reports 0 homonyms and 0 orphans in Code/', () => {
    const logs = [];
    const code = runOrphansAudit(['--check'], { log: (m) => logs.push(m), error: (m) => logs.push(m) });
    expect(code).toBe(0);
    expect(logs[0]).toContain('homonimias=0');
    expect(logs[0]).toContain('huerfanos(DspCore/SynthCore)=0');
  });

  it('audit:partition --check enforces pure C++ Code/, module READMEs and O4 umbrella targets', () => {
    const logs = [];
    const code = runPartitionAudit(['--check'], { log: (m) => logs.push(m), error: (m) => logs.push(m) });
    expect(code).toBe(0);
    expect(logs[0]).toContain('nonCppInCode=0');
    expect(logs[0]).toContain('missingReadmes=0');
    expect(logs[0]).toContain('missingTargets=0');
  });
});
