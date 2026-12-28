#!/usr/bin/env node
/**
 * @file modular_from_blocks.mjs
 * @brief Deriva o verifica specs .module.json de ABDModular desde *BlockCatalog.js + CDD v2.0.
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
});

const normUnits = (raw) => {
  const u = String(raw ?? '').trim();
  if (u === 'enum') return '';
  if (u === 'cents') return 'ct';
  return u;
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
    for (const p of b.basic || []) {
      if (p?.key && p.scope !== 'synth_normalled') map.set(p.key, { ...p, tier: 'basic' });
    }
    for (const p of b.expanded || []) {
      if (p?.key && p.scope !== 'synth_normalled') map.set(p.key, { ...p, tier: 'expanded' });
    }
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
  const out = {
    label: entry.label || blk?.label || cdd?.shortName || cdd?.name || entry.id,
    min,
    max,
    default: defVal,
    step,
  };
  if (entry.widget) out.widget = entry.widget;
  if (entry.tier === 'expanded' || (!entry.tier && blk?.tier === 'expanded')) out.tier = 'expanded';
  if (choices) out.choices = choices;
  else out.units = units;
  return out;
}

export function compileModulesFromBlockCatalog(catalog) {
  const blocks = typeof catalog.buildSys1mBlocks === 'function' ? catalog.buildSys1mBlocks() : (catalog.blocks || []);
  const cddLookup = catalog.SYS1M_CDD_LOOKUP || catalog.cddLookup || new Map();
  const blockParams = indexBlockParams(blocks);
  const specs = catalog.SYS1M_MODULAR_EXPORT || catalog.MODULAR_EXPORT || [];
  return specs.map((mod) => {
    const params = {};
    for (const entry of mod.params || []) {
      params[entry.id] = buildParamDef(entry, blockParams, cddLookup);
    }
    return {
      schemaVersion: '1.0',
      id: mod.id,
      metadata: mod.metadata,
      params,
      ports: mod.ports || [],
      telemetry: mod.telemetry || [],
      export: mod.export || { profile: 'desktop_only' },
    };
  });
}

function parseCliArgs(argv) {
  let write = false;
  let synth = 'all';
  let outDir = DEFAULT_OUT_DIR;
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
  let drift = 0;
  let total = 0;
  for (const id of ids) {
    const loader = SYNTH_MODULAR_CATALOGS[id];
    if (!loader) {
      io.error(`Catalogo modular desconocido: "${id}". Disponibles: ${Object.keys(SYNTH_MODULAR_CATALOGS).join(', ')}`);
      return 1;
    }
    const catalog = await loader();
    const modules = compileModulesFromBlockCatalog(catalog);
    for (const mod of modules) {
      total++;
      const target = path.join(outDir, `${mod.id}.module.json`);
      const text = `${JSON.stringify(mod, null, 2)}\n`;
      if (write) {
        const changed = writeIfChanged(target, text);
        io.log(`${changed ? 'ACTUALIZADO' : 'SIN CAMBIOS'}: ${mod.id}.module.json`);
      } else {
        if (!fs.existsSync(target)) {
          io.error(`FALTA: ${target}`);
          drift++;
          continue;
        }
        const cur = normalizeEol(fs.readFileSync(target, 'utf8'));
        if (cur !== text) {
          io.error(`DESINCRONIZADO: ${mod.id}.module.json (ejecuta con --write)`);
          drift++;
        }
      }
    }
  }
  if (!write && drift > 0) return 1;
  io.log(`modular:from-blocks ${write ? 'write' : 'check'} OK (${total} modulo(s)).`);
  return 0;
}

if (isCliMain(import.meta.url)) {
  runModularFromBlocksCli(process.argv.slice(2)).then((rc) => { process.exitCode = rc; });
}
