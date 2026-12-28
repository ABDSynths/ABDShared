#!/usr/bin/env node
/**
 * @file sync_synth_version.mjs
 * @brief Sincroniza y verifica version SSOT desde synth.manifest.json y Paso 0 en README.md.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { fileURLToPath } from 'node:url';
import { isCliMain } from '../lib/cliUtils.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const SUITE_ROOT = path.resolve(SHARED_ROOT, '..');

function parseArgs(argv) {
  const out = { repo: '.', all: false, write: false, check: false, withReadme: false, sharedVersion: '', setSharedVersion: false };
  for (let i = 0; i < argv.length; i += 1) {
    const a = argv[i];
    if (a === '--repo' && argv[i + 1]) out.repo = argv[++i];
    else if (a === '--all') out.all = true;
    else if (a === '--write') out.write = true;
    else if (a === '--check') out.check = true;
    else if (a === '--with-readme') out.withReadme = true;
    else if (a === '--shared-version' && argv[i + 1]) out.sharedVersion = argv[++i];
    else if (a === '--set-shared-version') out.setSharedVersion = true;
  }
  if (!out.write && !out.check) out.check = true;
  return out;
}

function readSharedCoreVersion() {
  const vp = path.join(SHARED_ROOT, 'Contracts', 'abdshared_versions.json');
  return fs.existsSync(vp) ? (JSON.parse(fs.readFileSync(vp, 'utf8')).coreVersion || '1.0.0') : '1.0.0';
}

function buildPaso0Section(manifest) {
  const pid = manifest.productId || 'synth';
  const mode = manifest.banks?.mode || 'presets';
  const bankLine = (mode === 'abdbank' || mode === 'sampler' || mode === 'sysex')
    ? `2. Hidratar bancos en \`WORKING FOLDER\`:\n   \`\`\`bash\n   node ../ABDShared/Scripts/abd-tools.mjs banks:hydrate --product ${pid}\n   \`\`\`\n`
    : '2. Este instrumento no requiere banco externo en `WORKING FOLDER`.\n';
  return [
    '## Paso 0 — SDKs y Bancos (`WORKING FOLDER`)',
    '',
    '1. En un clon limpio de `ABDShared`, poblar los 7 SDKs fijados:',
    '   ```bash',
    '   node ../ABDShared/Scripts/ci/bootstrap_ci_workspace.mjs --skip-workspace',
    '   ```',
    bankLine.trimEnd(),
    '',
  ].join('\n');
}

function syncTextFile(filePath, updater, write, drifts, label) {
  if (!fs.existsSync(filePath)) return;
  const orig = fs.readFileSync(filePath, 'utf8');
  const next = updater(orig);
  if (next !== orig) {
    if (write) fs.writeFileSync(filePath, next, 'utf8');
    else drifts.push(label);
  }
}

export function syncRepoVersion(repoDir, { write = false, withReadme = false, expectedSharedVersion = readSharedCoreVersion(), setSharedVersion = false } = {}) {
  const manPath = path.join(repoDir, 'synth.manifest.json');
  if (!fs.existsSync(manPath)) return { ok: false, drifts: ['Falta synth.manifest.json'] };
  const manifest = JSON.parse(fs.readFileSync(manPath, 'utf8'));
  const ver = String(manifest.version || '');
  if (!/^\d+\.\d+\.\d+(-[0-9A-Za-z.-]+)?$/.test(ver)) {
    return { ok: false, drifts: [`synth.manifest.json version invalida: "${ver}"`] };
  }
  const cmakeVer = ver.match(/^(\d+\.\d+\.\d+)/)[1];
  const drifts = [];

  const declShared = String(manifest.workspace?.abdSharedVersion || '');
  if (!/^\d+\.\d+\.\d+$/.test(declShared) || (expectedSharedVersion && declShared !== expectedSharedVersion)) {
    if (write && setSharedVersion && expectedSharedVersion) {
      manifest.workspace = { abdSharedVersion: expectedSharedVersion, ...(manifest.workspace || {}) };
      fs.writeFileSync(manPath, JSON.stringify(manifest, null, 2) + '\n', 'utf8');
    } else {
      drifts.push(`workspace.abdSharedVersion (${declShared || 'missing'}) != ABDShared (${expectedSharedVersion})`);
    }
  }

  const pkgRel = fs.existsSync(path.join(repoDir, 'package.json')) ? 'package.json' : 'WebUI/package.json';
  syncTextFile(path.join(repoDir, pkgRel), (txt) => {
    const obj = JSON.parse(txt);
    if (obj.version === ver) return txt;
    obj.version = ver;
    return JSON.stringify(obj, null, 2) + '\n';
  }, write, drifts, `${pkgRel} != ${ver}`);

  for (const rel of ['CMakeLists.txt', 'dry/CMakeLists.txt']) {
    syncTextFile(path.join(repoDir, rel), (txt) => txt
      .replace(/(project\s*\([^\r\n]*?\bVERSION\s+)[0-9]+\.[0-9]+\.[0-9]+/g, `$1${cmakeVer}`)
      .replace(/(VERSION\s+["'])[0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?(["'])/g, `$1${ver}$2`),
    write, drifts, `${rel} != ${cmakeVer}`);
  }

  syncTextFile(path.join(repoDir, 'HANDOFF.md'), (txt) => txt.replace(
    /^(\s*[-*]?\s*\*\*Versi[oó]n:\*\*\s*`?)([0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?)(`?)/im,
    `$1${ver}$3`,
  ), write, drifts, `HANDOFF.md != ${ver}`);

  const clPath = path.join(repoDir, 'CHANGELOG.md');
  if (fs.existsSync(clPath)) {
    const cl = fs.readFileSync(clPath, 'utf8');
    const m = cl.match(/^##\s*\[?([0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?)/m);
    if (m && m[1] !== ver) drifts.push(`CHANGELOG.md (${m[1]}) != ${ver}`);
  }

  if (withReadme) {
    syncTextFile(path.join(repoDir, 'README.md'), (txt) => {
      if (/WORKING FOLDER|banks:hydrate/i.test(txt)) return txt;
      const eol = txt.includes('\r\n') ? '\r\n' : '\n';
      const sec = buildPaso0Section(manifest).replace(/\n/g, eol);
      return txt.trimEnd() + eol + eol + sec;
    }, write, drifts, 'README.md sin seccion Paso 0');
  }

  return { ok: drifts.length === 0, version: ver, drifts };
}

export function runSyncSynthVersion(argv, io = { log: console.log, error: console.error }) {
  const opts = parseArgs(argv);
  const expectedSharedVersion = opts.sharedVersion || readSharedCoreVersion();
  const catalog = JSON.parse(fs.readFileSync(path.join(SHARED_ROOT, 'Contracts', 'suite_products.json'), 'utf8'));
  const targets = opts.all
    ? (catalog.products || []).filter((p) => p.archetype !== 'suite_tool').map((p) => path.join(SUITE_ROOT, p.repo)).filter((d) => fs.existsSync(d))
    : [path.resolve(process.cwd(), opts.repo)];

  let failures = 0;
  for (const dir of targets) {
    const res = syncRepoVersion(dir, { write: opts.write, withReadme: opts.withReadme, expectedSharedVersion, setSharedVersion: opts.setSharedVersion });
    const name = path.basename(dir);
    if (res.ok) {
      io.log(`[synth:sync-version] ${name.padEnd(14)} OK (${res.version})`);
    } else {
      failures += 1;
      io.error(`[synth:sync-version] ${name.padEnd(14)} DRIFT: ${res.drifts.join('; ')}`);
    }
  }
  return failures === 0 ? 0 : 1;
}

if (isCliMain(import.meta.url)) {
  process.exitCode = runSyncSynthVersion(process.argv.slice(2));
}
