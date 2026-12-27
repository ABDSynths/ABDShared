#!/usr/bin/env node
/**
 * @file audio_baseline.mjs
 * @brief Captura (--capture) y verifica (--check) baselines de audio dorado por sinte.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { isCliMain } from '../lib/cliUtils.mjs';
import { resolveSuiteWorkspaceDir } from '../banks/hydrate_factory_banks.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const SUITE_ROOT = path.resolve(SHARED_ROOT, '..');

export function parseAudioBaselineArgs(argv) {
  const out = { repo: '.', all: false, mode: 'check', workspace: '', buildIfMissing: false };
  for (let i = 0; i < argv.length; i += 1) {
    const a = argv[i];
    if (a === '--repo' && argv[i + 1]) out.repo = argv[++i];
    else if (a === '--all') out.all = true;
    else if (a === '--capture') out.mode = 'capture';
    else if (a === '--check') out.mode = 'check';
    else if (a === '--workspace' && argv[i + 1]) out.workspace = argv[++i];
    else if (a === '--build-if-missing') out.buildIfMissing = true;
  }
  return out;
}

export function resolveBaselineJsonPath(repoRoot) {
  if (fs.existsSync(repoRoot)) {
    const entries = fs.readdirSync(repoRoot);
    for (const cand of ['Tests', 'tests']) {
      if (entries.includes(cand) && fs.existsSync(path.join(repoRoot, cand, 'fixtures'))) {
        return path.join(repoRoot, cand, 'fixtures', 'audio_baseline.json');
      }
    }
  }
  return path.join(repoRoot, 'Tests', 'fixtures', 'audio_baseline.json');
}

export function findTier1GateBinary(repoRoot) {
  const dirs = [
    path.join(repoRoot, 'build-dry', 'Release'),
    path.join(repoRoot, 'build-dry'),
    path.join(repoRoot, 'build', 'Release'),
  ];
  for (const d of dirs) {
    if (!fs.existsSync(d)) continue;
    const hit = fs.readdirSync(d).find((f) => /_Tier1Gate(\.exe)?$/i.test(f));
    if (hit) return path.join(d, hit);
  }
  return null;
}

function readTier1TargetName(repoRoot) {
  const dryCmake = path.join(repoRoot, 'dry', 'CMakeLists.txt');
  if (!fs.existsSync(dryCmake)) return '';
  const txt = fs.readFileSync(dryCmake, 'utf8');
  const m = txt.match(/TARGET\s+([A-Za-z0-9_]+_Tier1Gate)\b/);
  if (m) return m[1];
  const mTpl = txt.match(/abd_synth_template_dry\([\s\S]*?TARGET\s+([A-Za-z0-9_]+)\b/);
  return mTpl ? `${mTpl[1]}_Tier1Gate` : '';
}

function isBinaryOlderThanShared(binPath) {
  const binMtime = fs.statSync(binPath).mtimeMs;
  for (const rel of ['Code/Testing/AudioBaselineMath.h', 'Code/Testing/AudioBaselineSuite.h', 'Code/Testing/SynthTier1GateMain.cpp']) {
    const fp = path.join(SHARED_ROOT, rel);
    if (fs.existsSync(fp) && fs.statSync(fp).mtimeMs > binMtime) return true;
  }
  return false;
}

function ensureTier1GateBinary(repoRoot, buildIfMissing, io) {
  let bin = findTier1GateBinary(repoRoot);
  if (bin && (!buildIfMissing || !isBinaryOlderThanShared(bin))) return bin;
  if (!buildIfMissing) return null;

  const target = readTier1TargetName(repoRoot);
  const buildDir = path.join(repoRoot, 'build-dry');
  if (!target || !fs.existsSync(path.join(buildDir, 'CMakeCache.txt'))) return null;

  io.log(`[audio:baseline] Compilando ${target} en ${path.basename(repoRoot)}...`);
  const res = spawnSync('cmake', ['--build', buildDir, '--config', 'Release', '--target', target, '--parallel'], {
    cwd: repoRoot,
    stdio: 'inherit',
  });
  if (res.status !== 0) return null;
  return findTier1GateBinary(repoRoot);
}

export function verifyRepoAudioBaseline(repoRoot, opts = {}, io = { log: console.log, error: console.error }) {
  const jsonPath = resolveBaselineJsonPath(repoRoot);
  if (!fs.existsSync(jsonPath)) {
    return { ok: false, status: 'missing_baseline', reason: `Falta ${path.relative(repoRoot, jsonPath)}` };
  }
  const bin = ensureTier1GateBinary(repoRoot, Boolean(opts.buildIfMissing), io);
  if (!bin) {
    return { ok: false, status: 'missing_binary', reason: 'Falta binario *_Tier1Gate (compila build-dry o pasa --build-if-missing)' };
  }
  const res = spawnSync(bin, ['--check-baseline', jsonPath], { cwd: repoRoot, encoding: 'utf8' });
  if (res.stdout) io.log(res.stdout.trimEnd());
  if (res.stderr) io.error(res.stderr.trimEnd());
  if (res.status !== 0) {
    return { ok: false, status: 'regression', reason: `audio:baseline --check fallo (exit=${res.status ?? 1})` };
  }
  return { ok: true, status: 'ok', jsonPath };
}

export function captureRepoAudioBaseline(repoRoot, opts = {}, io = { log: console.log, error: console.error }) {
  const bin = ensureTier1GateBinary(repoRoot, Boolean(opts.buildIfMissing), io);
  if (!bin) {
    return { ok: false, status: 'missing_binary', reason: 'Falta binario *_Tier1Gate (pasa --build-if-missing)' };
  }
  const jsonPath = resolveBaselineJsonPath(repoRoot);
  const wsRoot = opts.workspace || resolveSuiteWorkspaceDir();
  const wavDir = path.join(wsRoot, 'AudioBaselines', path.basename(repoRoot));
  const res = spawnSync(bin, ['--capture-baseline', jsonPath, '--wav-dir', wavDir], { cwd: repoRoot, encoding: 'utf8' });
  if (res.stdout) io.log(res.stdout.trimEnd());
  if (res.stderr) io.error(res.stderr.trimEnd());
  if (res.status !== 0) {
    return { ok: false, status: 'capture_failed', reason: `audio:baseline --capture fallo (exit=${res.status ?? 1})` };
  }
  return { ok: true, status: 'captured', jsonPath, wavDir };
}

export function runAudioBaselineCli(argv, io = { log: console.log, error: console.error }) {
  const opts = parseAudioBaselineArgs(argv);
  const catalog = JSON.parse(fs.readFileSync(path.join(SHARED_ROOT, 'Contracts', 'suite_products.json'), 'utf8'));
  const targets = opts.all
    ? (catalog.products || []).filter((p) => p.requiresManifest !== false && fs.existsSync(path.join(SUITE_ROOT, p.repo, 'dry', 'CMakeLists.txt')) && readTier1TargetName(path.join(SUITE_ROOT, p.repo))).map((p) => path.join(SUITE_ROOT, p.repo))
    : [path.resolve(process.cwd(), opts.repo)];

  let okCount = 0;
  let failCount = 0;
  for (const repoRoot of targets) {
    if (!fs.existsSync(repoRoot)) continue;
    const r = (opts.mode === 'capture')
      ? captureRepoAudioBaseline(repoRoot, opts, io)
      : verifyRepoAudioBaseline(repoRoot, opts, io);
    if (r.ok) okCount += 1;
    else {
      failCount += 1;
      io.error(`[audio:baseline] FAIL ${path.basename(repoRoot)}: ${r.reason}`);
    }
  }
  io.log(`[audio:baseline] ${opts.mode}: ${okCount} ok, ${failCount} fallos.`);
  return (failCount === 0 && okCount > 0) ? 0 : 1;
}

if (isCliMain(import.meta.url)) {
  process.exitCode = runAudioBaselineCli(process.argv.slice(2));
}
