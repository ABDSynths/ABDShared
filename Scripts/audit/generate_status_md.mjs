#!/usr/bin/env node
/**
 * @file generate_status_md.mjs
 * @brief Genera STATUS.md determinista desde synth.manifest.json, wasm:stamp y CTest/Vitest.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { isCliMain } from '../lib/cliUtils.mjs';
import { verifySynthWasmFreshness } from './wasm_freshness.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const SUITE_ROOT = path.resolve(SHARED_ROOT, '..');

function parseArgs(argv) {
  const out = { repo: '.', write: false, buildDir: '', ctestPassed: '', ctestTotal: '', vitestSummary: '' };
  for (let i = 0; i < argv.length; i += 1) {
    const a = argv[i];
    if (a === '--repo' && argv[i + 1]) out.repo = argv[++i];
    else if (a === '--write') out.write = true;
    else if (a === '--build-dir' && argv[i + 1]) out.buildDir = argv[++i];
    else if (a === '--ctest-passed' && argv[i + 1]) out.ctestPassed = argv[++i];
    else if (a === '--ctest-total' && argv[i + 1]) out.ctestTotal = argv[++i];
    else if (a === '--vitest-summary' && argv[i + 1]) out.vitestSummary = argv[++i];
  }
  return out;
}

function readGitHead(dir) {
  try {
    return execFileSync('git', ['-C', dir, 'rev-parse', '--short=8', 'HEAD'], { encoding: 'utf8' }).trim();
  } catch {
    return 'nogit';
  }
}

function readCtestLine(repoRoot, opts) {
  if (opts.ctestPassed && opts.ctestTotal) {
    return `${opts.ctestPassed}/${opts.ctestTotal} PASS (ctest)`;
  }
  const bDir = opts.buildDir ? path.resolve(repoRoot, opts.buildDir) : path.join(repoRoot, 'build-headless');
  const testFile = path.join(bDir, 'CTestTestfile.cmake');
  if (!fs.existsSync(testFile)) return 'sin build headless local (ejecutar ctest tras compilar)';
  try {
    const out = execFileSync('ctest', ['--test-dir', bDir, '-N'], { encoding: 'utf8' });
    const m = out.match(/Total Tests:\s*(\d+)/);
    return m ? `${m[1]} tests registrados en CTest (${path.basename(bDir)})` : 'CTest configurado';
  } catch {
    return 'CTest no disponible en este entorno';
  }
}

export function buildStatusMarkdown(repoRoot, opts = {}) {
  const manPath = path.join(repoRoot, 'synth.manifest.json');
  const manifest = fs.existsSync(manPath) ? JSON.parse(fs.readFileSync(manPath, 'utf8')) : {};
  const title = manifest.brand?.title || path.basename(repoRoot);
  const version = manifest.version || '0.0.0';
  const wasm = verifySynthWasmFreshness(repoRoot);
  const ctestInfo = readCtestLine(repoRoot, opts);
  const vitestInfo = opts.vitestSummary || (fs.existsSync(path.join(repoRoot, 'package.json'))
    ? 'disponible vía `npx vitest run` (suiteCompliance + unit tests)'
    : 'N/A');

  const lines = [
    `# STATUS — ${title}`,
    '',
    `> Generado automáticamente por \`abd-tools synth:status\` (no editar cifras a mano).`,
    '',
    `- **Versión (` + '`synth.manifest.json`' + `):** \`${version}\``,
    `- **Commit local:** \`${readGitHead(repoRoot)}\` · **ABDShared:** \`${readGitHead(SHARED_ROOT)}\``,
    `- **WASM fingerprint:** \`${wasm.status}\`${wasm.wasmFile ? ` (\`${wasm.wasmFile}\`)` : ''}`,
    `- **Tests C++ (CTest):** ${ctestInfo}`,
    `- **Tests Web/JS (Vitest):** ${vitestInfo}`,
    '',
  ];
  return lines.join('\n');
}

export function runGenerateStatus(argv, io = { log: console.log }) {
  const opts = parseArgs(argv);
  const direct = path.resolve(process.cwd(), opts.repo);
  const sib = path.join(SUITE_ROOT, opts.repo);
  const repoRoot = fs.existsSync(path.join(direct, 'synth.manifest.json')) ? direct : sib;
  const md = buildStatusMarkdown(repoRoot, opts);
  if (opts.write) {
    const outPath = path.join(repoRoot, 'STATUS.md');
    fs.writeFileSync(outPath, md, 'utf8');
    io.log(`[synth:status] Escrito ${outPath}`);
  } else {
    io.log(md);
  }
  return 0;
}

if (isCliMain(import.meta.url)) {
  process.exitCode = runGenerateStatus(process.argv.slice(2));
}
