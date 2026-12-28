#!/usr/bin/env node
/**
 * @file audit_code_partition.mjs
 * @brief Auditor O4/Paso 2: Code/ C++ puro, README/CHANGELOG por modulo, SemVer y targets O4.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { fileURLToPath } from 'node:url';
import { isCliMain } from '../lib/cliUtils.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const ALLOWED_EXTS = new Set(['.h', '.hpp', '.c', '.cpp', '.cc', '.cxx', '.inc', '.inl', '.cmake', '.in']);
const ALLOWED_NAMES = new Set(['CMakeLists.txt', 'README.md', 'CHANGELOG.md']);
const O4_TARGETS = ['abd-dsp-core', 'abd-synth-core', 'abd-effects', 'abd-plugin-wrapper', 'abd-banks'];
const SEMVER_RE = /^\d+\.\d+\.\d+$/;

function walkFiles(dir, out = []) {
  if (!fs.existsSync(dir)) return out;
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    if (e.name === 'node_modules' || e.name.startsWith('build') || e.name === '.git') continue;
    const fp = path.join(dir, e.name);
    if (e.isDirectory()) walkFiles(fp, out);
    else out.push(fp);
  }
  return out;
}

function readChangelogVersion(clPath) {
  if (!fs.existsSync(clPath)) return null;
  const m = fs.readFileSync(clPath, 'utf8').match(/^##\s*\[?([0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?)/m);
  return m ? m[1] : '';
}

export function auditCodePartition(sharedRoot = SHARED_ROOT) {
  const codeRoot = path.join(sharedRoot, 'Code');
  const pkgRoot = path.join(sharedRoot, 'Packages');
  const nonCpp = [];
  for (const fp of walkFiles(codeRoot)) {
    const base = path.basename(fp);
    const ext = path.extname(fp).toLowerCase();
    if (!ALLOWED_EXTS.has(ext) && !ALLOWED_NAMES.has(base)) {
      nonCpp.push(path.relative(codeRoot, fp).replace(/\\/g, '/'));
    }
  }

  const missingReadmes = [];
  const missingChangelogs = [];
  const versionDrifts = [];
  const discoveredModules = [];

  const versionsPath = path.join(sharedRoot, 'Contracts', 'abdshared_versions.json');
  const versionsDoc = fs.existsSync(versionsPath) ? JSON.parse(fs.readFileSync(versionsPath, 'utf8')) : null;
  const declaredModules = versionsDoc?.modules || {};

  if (!versionsDoc || !SEMVER_RE.test(String(versionsDoc.coreVersion || ''))) {
    versionDrifts.push('Contracts/abdshared_versions.json ausente o coreVersion invalida');
  } else {
    const rootPkg = JSON.parse(fs.readFileSync(path.join(sharedRoot, 'package.json'), 'utf8'));
    if (rootPkg.version !== versionsDoc.coreVersion) {
      versionDrifts.push(`package.json (${rootPkg.version}) != coreVersion (${versionsDoc.coreVersion})`);
    }
    const cmakeRoot = fs.readFileSync(path.join(codeRoot, 'CMakeLists.txt'), 'utf8');
    const cmMatch = cmakeRoot.match(/project\s*\(\s*ABDShared_Code\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)/);
    if (!cmMatch || cmMatch[1] !== versionsDoc.coreVersion) {
      versionDrifts.push(`Code/CMakeLists.txt (${cmMatch?.[1] || 'missing'}) != coreVersion (${versionsDoc.coreVersion})`);
    }
  }

  const checkTopDirs = (rootDir, label, skipSet) => {
    if (!fs.existsSync(rootDir)) return;
    for (const e of fs.readdirSync(rootDir, { withFileTypes: true })) {
      if (!e.isDirectory() || e.name.startsWith('build') || e.name.startsWith('.') || skipSet.has(e.name)) continue;
      const modKey = `${label}/${e.name}`;
      discoveredModules.push(modKey);
      const rm = path.join(rootDir, e.name, 'README.md');
      if (!fs.existsSync(rm) || fs.readFileSync(rm, 'utf8').trim().length < 20) missingReadmes.push(`${modKey}/README.md`);
      const clPath = path.join(rootDir, e.name, 'CHANGELOG.md');
      const clVer = readChangelogVersion(clPath);
      if (clVer === null) {
        missingChangelogs.push(`${modKey}/CHANGELOG.md`);
      } else if (declaredModules[modKey]) {
        if (clVer !== declaredModules[modKey]) {
          versionDrifts.push(`${modKey}/CHANGELOG.md (${clVer || 'empty'}) != ${declaredModules[modKey]}`);
        }
      }
      if (!SEMVER_RE.test(String(declaredModules[modKey] || ''))) {
        versionDrifts.push(`${modKey} sin SemVer en abdshared_versions.json`);
      }
      const modPkg = path.join(rootDir, e.name, 'package.json');
      if (fs.existsSync(modPkg) && declaredModules[modKey]) {
        const pv = JSON.parse(fs.readFileSync(modPkg, 'utf8')).version;
        if (pv !== declaredModules[modKey]) versionDrifts.push(`${modKey}/package.json (${pv}) != ${declaredModules[modKey]}`);
      }
    }
  };
  checkTopDirs(codeRoot, 'Code', new Set(['tests']));
  checkTopDirs(pkgRoot, 'Packages', new Set());

  const cmakeCorpus = [
    path.join(codeRoot, 'CMakeLists.txt'),
    path.join(codeRoot, 'PluginWrapper', 'PluginWrapper.cmake'),
  ].filter((p) => fs.existsSync(p)).map((p) => fs.readFileSync(p, 'utf8')).join('\n');
  const missingTargets = O4_TARGETS.filter((t) => !cmakeCorpus.includes(t));

  return {
    nonCpp: nonCpp.sort(),
    missingReadmes: missingReadmes.sort(),
    missingChangelogs: missingChangelogs.sort(),
    versionDrifts: versionDrifts.sort(),
    missingTargets,
    moduleCount: discoveredModules.length,
    ok: nonCpp.length === 0 && missingReadmes.length === 0 && missingChangelogs.length === 0 && versionDrifts.length === 0 && missingTargets.length === 0,
  };
}

export function runPartitionAudit(argv, io = { log: console.log, error: console.error }) {
  const check = (argv || []).includes('--check');
  const res = auditCodePartition();
  io.log(`[audit:partition] nonCppInCode=${res.nonCpp.length} | missingReadmes=${res.missingReadmes.length} | missingChangelogs=${res.missingChangelogs.length} | versionDrifts=${res.versionDrifts.length} | missingTargets=${res.missingTargets.length}`);
  for (const f of res.nonCpp) io.log(`  [NON-CPP] Code/${f}`);
  for (const r of res.missingReadmes) io.log(`  [NO-README] ${r}`);
  for (const c of res.missingChangelogs) io.log(`  [NO-CHANGELOG] ${c}`);
  for (const v of res.versionDrifts) io.log(`  [VER-DRIFT] ${v}`);
  for (const t of res.missingTargets) io.log(`  [NO-TARGET] ${t}`);
  if (check && !res.ok) {
    io.error('[audit:partition] FALLO: particion O4 / versionado incompleto.');
    return 1;
  }
  return 0;
}

if (isCliMain(import.meta.url)) {
  process.exitCode = runPartitionAudit(process.argv.slice(2));
}
