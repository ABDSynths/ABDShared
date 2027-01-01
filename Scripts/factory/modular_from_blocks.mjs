#!/usr/bin/env node
/**
 * @file modular_from_blocks.mjs
 * @brief Deriva o verifica specs .module.json y modules_help.json desde *BlockCatalog.js + CDD v2.0.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { fileURLToPath } from 'node:url';
import { isCliMain, normalizeEol, writeIfChanged } from '../lib/cliUtils.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '../..');
const DEFAULT_OUT_DIR = path.resolve(SHARED_ROOT, '../ABDModular/specs/modules');

export const SYNTH_MODULAR_CATALOGS = Object.freeze({
  sys1m: () => import('../../Components/SynthEngines/Sys1m/sys1mBlockCatalog.js'),
  sys8: () => import('../../Components/SynthEngines/Sys8/sys8BlockCatalog.js'),
  matrix6k: () => import('../../Components/SynthEngines/Matrix6k/matrix6kBlockCatalog.js'),
});

const normUnits = (raw) => {
  const u = String(raw ?? '').trim();
  if (u === 'enum') return '';
  return u === 'cents' ? 'ct' : u;
};

const normChoices = (raw, overrideLabels) => {
  if (!Array.isArray(raw) || raw.length === 0) return null;
  return raw.map((c, idx) => {
    const label = overrideLabels?.[idx] ?? (typeof c === 'object' ? c.label : String(c));
    const value = typeof c === 'object' && Number.isFinite(c.value) ? c.value : idx;
    return { label: String(label), value };
  });
};

const indexBlockParams = (blocks) => {
  const map = new Map();
  for (const b of blocks || []) {
    for (const p of b.basic || []) if (p?.key && p.scope !== 'synth_normalled') map.set(p.key, { ...p, tier: 'basic' });
    for (const p of b.expanded || []) if (p?.key && p.scope !== 'synth_normalled') map.set(p.key, { ...p, tier: 'expanded' });
  }
  return map;
};

function buildParamDef(entry, blockParams, cddLookup) {
  const srcKey = entry.source;
  const blk = srcKey ? blockParams.get(srcKey) : null;
  const cdd = srcKey ? cddLookup?.get(srcKey) : null;
  const min = entry.min ?? cdd?.domainMin ?? cdd?.hostMin ?? blk?.min ?? cdd?.min ?? 0;
  const max = entry.max ?? cdd?.domainMax ?? cdd?.hostMax ?? blk?.max ?? cdd?.max ?? 1;
  const defVal = entry.default ?? cdd?.hostDefault ?? blk?.defaultValue ?? cdd?.default ?? min;
  const isContinuousOverride = entry.min !== undefined && entry.max !== undefined && !entry.choices && entry.widget !== 'segmented';
  const choices = isContinuousOverride ? null : normChoices(entry.choices ?? blk?.choices ?? cdd?.choices, entry.choiceLabels);
  const step = entry.step ?? (choices || cdd?.type === 'integer' || cdd?.type === 'boolean' || entry.widget === 'toggle' ? 1 : 0.01);
  const units = entry.units ?? normUnits(cdd?.unit ?? blk?.unit ?? '');
  const out = { label: entry.label || blk?.label || cdd?.shortName || cdd?.name || entry.id, min, max, default: defVal, step };
  if (entry.widget) out.widget = entry.widget;
  if (entry.tier === 'expanded' || (!entry.tier && blk?.tier === 'expanded')) out.tier = 'expanded';
  if (choices) out.choices = choices;
  else out.units = units;
  return out;
}

export function computeModuleHp(params = {}, ports = [], overrideHp = null) {
  if (Number.isInteger(overrideHp) && overrideHp >= 4) return overrideHp;
  const basicList = Object.values(params).filter((p) => p?.tier !== 'expanded');
  const maxSeg = basicList.reduce((m, p) => (p.widget === 'segmented' && Array.isArray(p.choices) ? Math.max(m, p.choices.length) : m), 0);
  let hp = 6;
  if (basicList.length >= 7 || ports.length >= 7) hp = Math.max(hp, 12);
  else if (maxSeg >= 6 || ports.length >= 5) hp = Math.max(hp, 10);
  else if (maxSeg >= 4 || basicList.length >= 4 || ports.length >= 4) hp = Math.max(hp, 8);
  return Math.max(6, Math.ceil(hp / 2) * 2);
}

export function projectModularPorts(blockPorts = []) {
  return (blockPorts || [])
    .filter((p) => Array.isArray(p?.exposeIn) && p.exposeIn.includes('modular'))
    .map((p) => ({
      id: p.modularId || p.id || p.port,
      label: p.modularLabel || p.label || p.port,
      direction: p.direction || 'in',
      type: p.signal || p.type || 'audio',
    }));
}

export function compileModulesFromBlockCatalog(catalog) {
  const blocks = typeof catalog.buildSys1mBlocks === 'function' ? catalog.buildSys1mBlocks() : (catalog.blocks || []);
  const blockById = new Map((blocks || []).map((b) => [b.id, b]));
  const cddLookup = catalog.SYS1M_CDD_LOOKUP || catalog.cddLookup || new Map();
  const blockParams = indexBlockParams(blocks);
  const specs = catalog.SYS1M_MODULAR_EXPORT || catalog.MODULAR_EXPORT || [];
  return specs.map((mod) => {
    const params = {};
    for (const entry of mod.params || []) params[entry.id] = buildParamDef(entry, blockParams, cddLookup);
    const srcBlock = mod.blockId ? blockById.get(mod.blockId) : null;
    const ports = Array.isArray(mod.ports) ? mod.ports : projectModularPorts(srcBlock?.ports);
    const hp = computeModuleHp(params, ports, mod.metadata?.rack?.hp);
    return {
      schemaVersion: '1.0',
      id: mod.id,
      metadata: { ...mod.metadata, rack: { ...(mod.metadata?.rack || {}), hp } },
      params,
      ports,
      telemetry: mod.telemetry || [],
      export: mod.export || { profile: 'desktop_only' },
    };
  });
}

function syncHelpFile(outDir, catalog, modules, write, io) {
  const helpPath = path.resolve(outDir, '../docs/modules_help.json');
  if (!fs.existsSync(helpPath)) return 0;
  const current = JSON.parse(fs.readFileSync(helpPath, 'utf8'));
  const next = { ...current };
  delete next.sys1m_amp;
  const rawSpecs = catalog.SYS1M_MODULAR_EXPORT || catalog.MODULAR_EXPORT || [];
  for (const mod of rawSpecs) if (mod.help) next[mod.id] = mod.help;
  const sorted = Object.fromEntries(Object.keys(next).sort().map((k) => [k, next[k]]));
  const text = `${JSON.stringify(sorted, null, 2)}\n`;
  if (write) {
    const changed = writeIfChanged(helpPath, text);
    io.log(`${changed ? 'ACTUALIZADO' : 'SIN CAMBIOS'}: modules_help.json (${modules.length} fichas)`);
    return 0;
  }
  const curNorm = normalizeEol(fs.readFileSync(helpPath, 'utf8'));
  if (curNorm !== text) { io.error('DESINCRONIZADO: modules_help.json'); return 1; }
  return 0;
}

function parseCliArgs(argv) {
  let write = false, synth = 'all', outDir = DEFAULT_OUT_DIR;
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--write') write = true;
    else if (a === '--check') write = false;
    else if (a === '--synth' && argv[i + 1]) synth = argv[++i];
    else if (a === '--out' && argv[i + 1]) outDir = path.resolve(argv[++i]);
  }
  return { write, synth, outDir };
}

export async function runModularFromBlocksCli(argv = [], io = { log: console.log, error: console.error }) {
  const { write, synth, outDir } = parseCliArgs(argv);
  const ids = synth === 'all' ? Object.keys(SYNTH_MODULAR_CATALOGS) : [synth];
  let drift = 0, total = 0;
  for (const id of ids) {
    const loader = SYNTH_MODULAR_CATALOGS[id];
    if (!loader) { io.error(`Catalogo modular desconocido: "${id}"`); return 1; }
    const catalog = await loader();
    const modules = compileModulesFromBlockCatalog(catalog);
    for (const mod of modules) {
      total++;
      const target = path.join(outDir, `${mod.id}.module.json`);
      const text = `${JSON.stringify(mod, null, 2)}\n`;
      if (write) {
        const changed = writeIfChanged(target, text);
        io.log(`${changed ? 'ACTUALIZADO' : 'SIN CAMBIOS'}: ${mod.id}.module.json`);
      } else if (!fs.existsSync(target) || normalizeEol(fs.readFileSync(target, 'utf8')) !== text) {
        io.error(`DESINCRONIZADO: ${mod.id}.module.json`);
        drift++;
      }
    }
    drift += syncHelpFile(outDir, catalog, modules, write, io);
  }
  if (!write && drift > 0) return 1;
  io.log(`modular:from-blocks ${write ? 'write' : 'check'} OK (${total} modulo(s)).`);
  return 0;
}

if (isCliMain(import.meta.url)) {
  runModularFromBlocksCli(process.argv.slice(2)).then((rc) => { process.exitCode = rc; });
}
