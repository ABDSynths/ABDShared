#!/usr/bin/env node
/**
 * @file wasm_freshness.mjs
 * @brief Sella y verifica frescura C++ <-> WASM + commit de ABDShared (abd-tools wasm:stamp).
 */

import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { isCliMain } from '../lib/cliUtils.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const SUITE_ROOT = path.resolve(SHARED_ROOT, '..');

function parseArgs(argv) {
  const out = { repo: '.', all: false, write: false, check: false };
  for (let i = 0; i < argv.length; i += 1) {
    if (argv[i] === '--repo' && argv[i + 1]) out.repo = argv[++i];
    else if (argv[i] === '--all') out.all = true;
    else if (argv[i] === '--write') out.write = true;
    else if (argv[i] === '--check') out.check = true;
  }
  if (!out.write && !out.check) out.check = true;
  return out;
}

function walkCppFiles(dir, out = []) {
  if (!fs.existsSync(dir)) return out;
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    if (e.name === 'node_modules' || e.name.startsWith('build') || e.name === '.git') continue;
    const fp = path.join(dir, e.name);
    if (e.isDirectory()) walkCppFiles(fp, out);
    else if (/\.(h|hpp|c|cpp|cmake)$/i.test(e.name)) out.push(fp);
  }
  return out;
}

export function computeFilesSha256(filePaths, baseRoot = SUITE_ROOT) {
  const h = crypto.createHash('sha256');
  const seen = new Set();
  const entries = [];
  for (const fp of filePaths) {
    if (!fs.existsSync(fp) || !fs.statSync(fp).isFile()) continue;
    const rel = path.relative(baseRoot, fp).replace(/\\/g, '/');
    if (seen.has(rel)) continue;
    seen.add(rel);
    entries.push({ fp, rel });
  }
  entries.sort((a, b) => (a.rel < b.rel ? -1 : a.rel > b.rel ? 1 : 0));
  for (const { fp, rel } of entries) {
    h.update(rel);
    h.update('\0');
    const data = /\.(h|hpp|c|cpp|cmake|json|js|mjs|ts)$/i.test(fp)
      ? Buffer.from(fs.readFileSync(fp, 'utf8').replace(/\r\n/g, '\n'), 'utf8')
      : fs.readFileSync(fp);
    h.update(data);
    h.update('\0');
  }
  return h.digest('hex');
}

export function findWasmBinary(repoRoot) {
  for (const rel of ['WebUI/src/wasm', 'WebUI/public/wasm', 'WebUI/public/worklet']) {
    const dir = path.join(repoRoot, rel);
    if (!fs.existsSync(dir)) continue;
    const hit = fs.readdirSync(dir).find((f) => f.endsWith('.wasm'));
    if (hit) return path.join(dir, hit);
  }
  const legacyDir = path.join(repoRoot, 'WebUI/wasm');
  if (fs.existsSync(legacyDir)) {
    const files = fs.readdirSync(legacyDir);
    const wasmHit = files.find((f) => f.endsWith('.wasm')) || files.find((f) => f.endsWith('_dsp.js'));
    if (wasmHit) return path.join(legacyDir, wasmHit);
  }
  const junoDir = path.join(repoRoot, 'Source/UI/WebUI/wasm');
  if (fs.existsSync(junoDir)) {
    const hit = fs.readdirSync(junoDir).find((f) => f.endsWith('.wasm'));
    if (hit) return path.join(junoDir, hit);
  }
  return null;
}

function readGitHead(dir) {
  const r = spawnSync('git', ['rev-parse', '--short=8', 'HEAD'], { cwd: dir, encoding: 'utf8' });
  return r.status === 0 ? r.stdout.trim() : 'nogit';
}

function filterGitIgnored(repoRoot, filePaths) {
  if (filePaths.length === 0 || !fs.existsSync(path.join(repoRoot, '.git'))) return filePaths;
  const rels = filePaths.map((fp) => path.relative(repoRoot, fp).replace(/\\/g, '/'));
  const r = spawnSync('git', ['check-ignore', '--stdin', '-z'], {
    cwd: repoRoot,
    input: rels.join('\0') + '\0',
    encoding: 'utf8',
  });
  if (r.status !== 0 || !r.stdout) return filePaths;
  const ignored = new Set(r.stdout.split('\0').filter(Boolean));
  return filePaths.filter((_, i) => !ignored.has(rels[i]));
}

function collectReferencedSynthEngineFiles(repoRoot, repoDspFiles) {
  const seRoot = path.join(SHARED_ROOT, 'Code', 'SynthEngines');
  if (!fs.existsSync(seRoot)) return [];
  const seDirs = fs.readdirSync(seRoot, { withFileTypes: true }).filter((e) => e.isDirectory() && e.name !== 'Tests').map((e) => e.name);
  const scanFiles = [...repoDspFiles, path.join(repoRoot, 'CMakeLists.txt'), path.join(repoRoot, 'wasm/CMakeLists.txt')];
  const found = new Set();
  for (const fp of scanFiles) {
    if (!fs.existsSync(fp) || !fs.statSync(fp).isFile()) continue;
    const txt = fs.readFileSync(fp, 'utf8');
    for (const d of seDirs) {
      if (new RegExp(`SynthEngines/${d}(?:[/"\\s>]|$)|ABDShared::${d}(?:Synth)?\\b`, 'i').test(txt)) found.add(d);
    }
  }
  if (found.size === 0) return [];
  const out = ['ISoundEngine.h', 'TrackModRouter.h'].map((h) => path.join(seRoot, h)).filter((p) => fs.existsSync(p));
  for (const d of found) walkCppFiles(path.join(seRoot, d), out);
  return out;
}

export function computeSynthWasmMeta(repoRoot) {
  const wasmPath = findWasmBinary(repoRoot);
  if (!wasmPath) return null;
  const manifestPath = path.join(repoRoot, 'synth.manifest.json');
  const manifest = fs.existsSync(manifestPath) ? JSON.parse(fs.readFileSync(manifestPath, 'utf8')) : {};
  const repoDspFiles = [
    ...walkCppFiles(path.join(repoRoot, 'Source')),
    ...walkCppFiles(path.join(repoRoot, 'wasm')),
  ];
  const dspCfg = path.join(repoRoot, 'DspSources.cmake');
  if (fs.existsSync(dspCfg)) repoDspFiles.push(dspCfg);
  const cleanRepoFiles = filterGitIgnored(repoRoot, repoDspFiles);
  const sharedDspFiles = [
    ...walkCppFiles(path.join(SHARED_ROOT, 'Code', 'SynthCore')),
    ...collectReferencedSynthEngineFiles(repoRoot, cleanRepoFiles),
  ];
  const dspFiles = [...cleanRepoFiles, ...filterGitIgnored(SHARED_ROOT, sharedDspFiles)];

  return {
    schema: 'abd.wasmBuildMeta.v1',
    productId: manifest.productId || path.basename(repoRoot).toLowerCase(),
    wasmFile: path.relative(repoRoot, wasmPath).replace(/\\/g, '/'),
    wasmSha256: crypto.createHash('sha256').update(fs.readFileSync(wasmPath)).digest('hex'),
    dspSourcesSha256: computeFilesSha256(dspFiles),
    sharedCommit: readGitHead(SHARED_ROOT),
  };
}

export function verifySynthWasmFreshness(repoRoot) {
  const actual = computeSynthWasmMeta(repoRoot);
  if (!actual) return { ok: true, status: 'no_wasm', wasmFile: null, metaPath: null, reason: '' };
  const metaPath = path.join(path.dirname(path.join(repoRoot, actual.wasmFile)), 'wasm-build-meta.json');
  const hint = `wasm/build_wasm.bat y abd-tools wasm:stamp --repo ${path.basename(repoRoot)} --write`;
  if (!fs.existsSync(metaPath)) return { ok: false, status: 'missing_meta', wasmFile: actual.wasmFile, metaPath, reason: `Falta wasm-build-meta.json; ejecuta ${hint}` };
  const saved = JSON.parse(fs.readFileSync(metaPath, 'utf8'));
  if (saved.wasmSha256 !== actual.wasmSha256 || saved.dspSourcesSha256 !== actual.dspSourcesSha256) {
    return { ok: false, status: 'stale', wasmFile: actual.wasmFile, metaPath, reason: `C++ DSP o .wasm desincronizado respecto a wasm-build-meta.json; regenera con ${hint}` };
  }
  return { ok: true, status: 'fresh', wasmFile: actual.wasmFile, metaPath, reason: '', meta: actual };
}

export function runWasmFreshness(argv, io = { log: console.log, error: console.error }) {
  const opts = parseArgs(argv);
  const catalog = JSON.parse(fs.readFileSync(path.join(SHARED_ROOT, 'Contracts', 'suite_products.json'), 'utf8'));
  const targets = opts.all
    ? (catalog.products || []).filter((p) => p.requiresManifest !== false).map((p) => path.join(SUITE_ROOT, p.repo))
    : [path.resolve(process.cwd(), opts.repo)];

  let checked = 0;
  let failures = 0;
  for (const repoRoot of targets) {
    if (!fs.existsSync(repoRoot)) continue;
    const actual = computeSynthWasmMeta(repoRoot);
    if (!actual) continue;
    checked += 1;
    const metaPath = path.join(path.dirname(path.join(repoRoot, actual.wasmFile)), 'wasm-build-meta.json');
    if (opts.write) {
      fs.writeFileSync(metaPath, JSON.stringify(actual, null, 2) + '\n', 'utf8');
      io.log(`[wasm:stamp] Stamped ${path.basename(repoRoot)} (${actual.wasmFile}, shared=${actual.sharedCommit})`);
    } else {
      const ver = verifySynthWasmFreshness(repoRoot);
      if (!ver.ok) {
        io.error(`[wasm:stamp] ${ver.status === 'missing_meta' ? 'MISSING' : 'STALE'} ${path.basename(repoRoot)}: ${ver.reason}`);
        failures += 1;
      }
    }
  }
  if (!opts.write) io.log(`[wasm:stamp] Verificados ${checked} binarios WASM (${failures} fallos).`);
  return failures === 0 ? 0 : 1;
}

if (isCliMain(import.meta.url)) {
  process.exitCode = runWasmFreshness(process.argv.slice(2));
}
