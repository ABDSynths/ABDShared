#!/usr/bin/env node
/**
 * @file sync_wasm_tables.mjs
 * @brief Regenera ABDModular/WebUI/src/preview/wasmSyncTables.mjs (<200 lineas) desde ModuleSpecs.gen.h.
 */

import fs from 'node:fs';
import path from 'node:path';
import process from 'node:process';
import { fileURLToPath } from 'node:url';
import { isCliMain, writeIfChanged } from '../lib/cliUtils.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const MODULAR_ROOT = path.resolve(HERE, '../../../ABDModular');

function parseEnum(text, name) {
  const match = text.match(new RegExp(`enum class ${name}\\s*:\\s*std::uint(?:8|16)_t\\s*\\{([\\s\\S]*?)\\};`));
  if (!match) throw new Error(`ModuleSpecs.gen.h sin enum class ${name}`);
  const out = [];
  for (const line of match[1].split('\n')) {
    const m = line.trim().match(/^([a-z0-9_]+)\s*=\s*(\d+),?$/);
    if (m && m[1] !== 'none') out.push([m[1], Number(m[2])]);
  }
  return out;
}

function packEntries(entries, maxLine = 180) {
  const lines = [];
  let cur = '  ';
  for (const [k, v] of entries) {
    const item = `${k}: ${v}, `;
    if (cur.length > 2 && cur.length + item.length > maxLine) {
      lines.push(cur.trimEnd());
      cur = '  ' + item;
    } else {
      cur += item;
    }
  }
  if (cur.trim().length > 0) lines.push(cur.trimEnd());
  return lines.join('\n');
}

export function syncWasmTables(modularRoot = MODULAR_ROOT) {
  const genH = path.join(modularRoot, 'Source/Generated/ModuleSpecs.gen.h');
  const outJs = path.join(modularRoot, 'WebUI/src/preview/wasmSyncTables.mjs');
  const cpp = fs.readFileSync(genH, 'utf8');
  const mods = parseEnum(cpp, 'ModuleId');
  const params = parseEnum(cpp, 'ParamId');
  const texts = parseEnum(cpp, 'TextParamId');

  const content = [
    '// Tablas generadas de enums (modulo y parametro) y su resolucion. Las comparten wasmSync y la UI.',
    'export const MODULE_ID_TO_ENUM = Object.freeze({',
    packEntries(mods, 185),
    '});',
    'export const PARAM_KEY_TO_ID = Object.freeze({',
    packEntries(params, 185),
    '});',
    'export const TEXT_PARAM_KEY_TO_ID = Object.freeze({',
    packEntries(texts, 185),
    '});',
    'export function getModuleEnumId(moduleId) {',
    '  return Object.hasOwn(MODULE_ID_TO_ENUM, moduleId) ? MODULE_ID_TO_ENUM[moduleId] : -1;',
    '}',
    'export function getParamEnumId(moduleId, paramId) {',
    '  const key = `${moduleId}_${paramId}`;',
    '  return Object.hasOwn(PARAM_KEY_TO_ID, key) ? PARAM_KEY_TO_ID[key] : 0;',
    '}',
    'export function getTextParamEnumId(moduleId, textParamId) {',
    '  const key = `${moduleId}_${textParamId}`;',
    '  return Object.hasOwn(TEXT_PARAM_KEY_TO_ID, key) ? TEXT_PARAM_KEY_TO_ID[key] : 0;',
    '}',
    'export function getParamNameFromEnum(moduleId, paramEnum) {',
    '  const prefix = `${moduleId}_`;',
    '  for (const [k, id] of Object.entries(PARAM_KEY_TO_ID)) {',
    '    if (id === paramEnum && k.startsWith(prefix)) return k.slice(prefix.length);',
    '  }',
    '  return \'\';',
    '}',
    '',
  ].join('\n');

  const changed = writeIfChanged(outJs, content);
  const lineCount = content.split('\n').length - 1;
  if (lineCount >= 200) throw new Error(`wasmSyncTables.mjs excede 199 lineas (${lineCount})`);
  return { changed, lineCount, modules: mods.length, params: params.length };
}

if (isCliMain(import.meta.url)) {
  const res = syncWasmTables(process.argv[2] ? path.resolve(process.argv[2]) : MODULAR_ROOT);
  console.log(`wasmSyncTables.mjs (${res.lineCount} lineas, ${res.modules} modulos, ${res.params} params)`);
}
