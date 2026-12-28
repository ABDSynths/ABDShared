#!/usr/bin/env node
/**
 * @file audit_code_partition.mjs
 * @brief Auditor O4: Code/ solo C++ nativo/CMake, README.md por modulo y 5 targets paraguas.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { fileURLToPath } from 'node:url';
import { isCliMain } from '../lib/cliUtils.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const ALLOWED_EXTS = new Set(['.h', '.hpp', '.c', '.cpp', '.cc', '.cxx', '.inc', '.inl', '.cmake', '.in']);
const ALLOWED_NAMES = new Set(['CMakeLists.txt', 'README.md']);
const O4_TARGETS = ['abd-dsp-core', 'abd-synth-core', 'abd-effects', 'abd-plugin-wrapper', 'abd-banks'];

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
  const checkTopDirs = (rootDir, label, skipSet) => {
    if (!fs.existsSync(rootDir)) return;
    for (const e of fs.readdirSync(rootDir, { withFileTypes: true })) {
      if (!e.isDirectory() || e.name.startsWith('build') || e.name.startsWith('.') || skipSet.has(e.name)) continue;
      const rm = path.join(rootDir, e.name, 'README.md');
      if (!fs.existsSync(rm) || fs.readFileSync(rm, 'utf8').trim().length < 20) {
        missingReadmes.push(`${label}/${e.name}/README.md`);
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
    missingTargets,
    ok: nonCpp.length === 0 && missingReadmes.length === 0 && missingTargets.length === 0,
  };
}

export function runPartitionAudit(argv, io = { log: console.log, error: console.error }) {
  const check = (argv || []).includes('--check');
  const res = auditCodePartition();
  io.log(`[audit:partition] nonCppInCode=${res.nonCpp.length} | missingReadmes=${res.missingReadmes.length} | missingTargets=${res.missingTargets.length}`);
  for (const f of res.nonCpp) io.log(`  [NON-CPP] Code/${f}`);
  for (const r of res.missingReadmes) io.log(`  [NO-README] ${r}`);
  for (const t of res.missingTargets) io.log(`  [NO-TARGET] ${t}`);
  if (check && !res.ok) {
    io.error('[audit:partition] FALLO: particion O4 incompleta.');
    return 1;
  }
  return 0;
}

if (isCliMain(import.meta.url)) {
  process.exitCode = runPartitionAudit(process.argv.slice(2));
}
