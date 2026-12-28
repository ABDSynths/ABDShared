import { describe, expect, it } from 'vitest';
import { evaluateRepoRules } from '../Scripts/audit/audit_rules.mjs';
import { runSuiteAudit } from '../Scripts/audit/suite_audit.mjs';

describe('DOC-002 Document-to-Tree Auditor', () => {
  it('passes with 0 findings on ABDShared live Docs/, ARCHITECTURE.md and README.md', () => {
    const logs = [];
    const code = runSuiteAudit(['--scope', 'shared', '--domain', 'docs', '--fail-on', 'cosmetic'], {
      log: (m) => logs.push(m),
      error: (m) => logs.push(m),
    });
    expect(code).toBe(0);
    expect(logs[0]).toContain('Hallazgos: 0');
  });

  it('detects Unicode emojis and dingbats in live Docs/ while leaving Docs/decisions/ untouched', () => {
    const repo = { repo: 'ABDShared', requiresManifest: false, hasManifest: false };
    const findings = evaluateRepoRules(repo, [
      { path: 'Docs/architecture/BAD.md', content: '# Title\n\nEstado: ✅ Vigente\n' },
      { path: 'Docs/architecture/BAD_DINGBAT.md', content: '# Title\n\nVector OK ✓ y cierre ✕\n' },
      { path: 'Docs/decisions/ADR-999-test.md', content: '# ADR\n\nEstado: ✅ Histórico 🟡 ✓ ✕\n' },
    ], { domain: 'docs' });
    expect(findings.map((f) => f.file)).toEqual(['Docs/architecture/BAD.md', 'Docs/architecture/BAD_DINGBAT.md']);
    expect(findings.every((f) => f.ruleId === 'DOC-002')).toBe(true);
  });

  it('detects invalid manifest example, unknown abd_* CMake call, moved O4 path, missing C++ file and legacy schema', () => {
    const repo = { repo: 'ABDShared', requiresManifest: false, hasManifest: false };
    const badManifestDoc = [
      '```json',
      '{',
      '  "schemaVersion": "1.0.0",',
      '  "version": "0.1.0",',
      '  "productId": "mock",',
      '  "archetype": "dedicated_synth",',
      '  "brand": { "title": "Mock", "subtitle": "Sub" },',
      '  "theme": { "defaultFamily": "d50", "defaultPolarity": "dark" },',
      '  "engine": { "typeId": "mock_synth", "contractId": "mock" },',
      '  "banks": { "mode": "presets" },',
      '  "workspace": { "requiredRepos": ["ABDShared"] },',
      '  "bogusTop": true',
      '}',
      '```',
      'Usa `abd_nonexistent_cmake_helper(x)` y `Code/MidiKeyboard/foo.js`.',
      'Mira `Code/SynthCore/NonExistentHeader.h` y `Source/State/parameters_schema.json`.',
    ].join('\n');

    const findings = evaluateRepoRules(repo, [
      { path: 'Docs/factory/BAD_EXAMPLE.md', content: badManifestDoc },
    ], { domain: 'docs' });
    const details = findings.map((f) => f.detail).join('\n');
    expect(findings.every((f) => f.ruleId === 'DOC-002')).toBe(true);
    expect(details).toContain('workspace.abdSharedVersion');
    expect(details).toContain('bogusTop');
    expect(details).toContain('abd_nonexistent_cmake_helper()');
    expect(details).toContain('particion O4');
    expect(details).toContain('NonExistentHeader.h');
    expect(details).toContain('Source/State/parameters_schema.json');
  });
});
