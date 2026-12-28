#!/usr/bin/env node
/**
 * @file audit_orphans_homonyms.mjs
 * @brief Auditor de archivos huerfanos y homonimias en ABDShared/Code/.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { fileURLToPath } from 'node:url';
import { isCliMain } from '../lib/cliUtils.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const CODE_ROOT = path.join(SHARED_ROOT, 'Code');

function walkCodeFiles(dir, out = []) {
  if (!fs.existsSync(dir)) return out;
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    if (e.name === 'node_modules' || e.name.startsWith('build') || e.name === '.git' || e.name === '_Deprecados') continue;
    const fp = path.join(dir, e.name);
    if (e.isDirectory()) walkCodeFiles(fp, out);
    else if (/\.(h|hpp|c|cpp|cmake)$/i.test(e.name) || e.name === 'CMakeLists.txt') out.push(fp);
  }
  return out;
}

export function auditCodeOrphansAndHomonyms(codeRoot = CODE_ROOT) {
  const allFiles = walkCodeFiles(codeRoot);
  const byBase = new Map();
  const corpusParts = [];

  for (const fp of allFiles) {
    const rel = path.relative(codeRoot, fp).replace(/\\/g, '/');
    corpusParts.push({ rel, text: fs.readFileSync(fp, 'utf8') });
    if (/\.(h|hpp|cpp)$/i.test(rel) && !/tests?\//i.test(rel)) {
      const base = path.basename(rel);
      if (!byBase.has(base)) byBase.set(base, []);
      byBase.get(base).push(rel);
    }
  }

  const homonyms = [];
  for (const [name, paths] of byBase.entries()) {
    if (paths.length > 1) homonyms.push({ name, paths: paths.sort() });
  }

  const orphans = [];
  for (const fp of allFiles) {
    const rel = path.relative(codeRoot, fp).replace(/\\/g, '/');
    if (!/^(DspCore|SynthCore)\//i.test(rel) || !/\.(h|hpp|cpp)$/i.test(rel)) continue;
    if (/Tests?\.(h|cpp)$/i.test(rel) || /\/tests\//i.test(rel)) continue;
    const base = path.basename(rel);
    const referenced = corpusParts.some((c) => c.rel !== rel && c.text.includes(base));
    if (!referenced) orphans.push(rel);
  }

  return {
    totalFiles: allFiles.length,
    homonyms: homonyms.sort((a, b) => a.name.localeCompare(b.name)),
    orphans: orphans.sort(),
  };
}

export function runOrphansAudit(argv, io = { log: console.log, error: console.error }) {
  const check = (argv || []).includes('--check');
  const res = auditCodeOrphansAndHomonyms();
  io.log(`[audit:orphans] Code/ files=${res.totalFiles} | homonimias=${res.homonyms.length} | huerfanos(DspCore/SynthCore)=${res.orphans.length}`);
  for (const h of res.homonyms) io.log(`  [HOMONIMIA] ${h.name}: ${h.paths.join(', ')}`);
  for (const o of res.orphans) io.log(`  [HUERFANO] ${o}`);
  if (check && (res.homonyms.length > 0 || res.orphans.length > 0)) {
    io.error(`[audit:orphans] FALLO: ${res.homonyms.length} homonimia(s) y ${res.orphans.length} archivo(s) huerfano(s) detectado(s).`);
    return 1;
  }
  return 0;
}

if (isCliMain(import.meta.url)) {
  process.exitCode = runOrphansAudit(process.argv.slice(2));
}
