/**
 * @file audit_docs_rules.mjs
 * @brief Regla DOC-002: auditor documental contra el árbol real de ABDShared y manifiestos.
 */

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHARED_ROOT = path.resolve(HERE, '..', '..');
const MANIFEST_SCHEMA_PATH = path.join(SHARED_ROOT, 'Contracts', 'synth_manifest.schema.json');

const DOC_EMOJI_RE = /\p{Emoji_Presentation}|(?![\u00A9\u00AE\u2122\u2190-\u21FF\u25A0-\u25FF])\p{Extended_Pictographic}|[\u2700-\u27BF\uFE0F]/u;
const MOVED_O4_PATH_RE = /\bCode\/(?:AiCore|Certification|MidiKeyboard|NeuronFormats|SamplerFormats|BankManager\/(?:Contracts|Core)|Scope\/(?:WebUI|tools|docs)|DiagnosticProbe\/WebUI|HardwareMidiDetect\/WebUI|DspCore\/(?:AcousticIntelligence|NeuronAnalysis|SlicerLoops|TakeDsp)|visualizers\/SpectralCanvasVisualizer|WebView2Bridge\/testing|PluginWrapper\/embed_resources\.py|LutDSP\/models(?!\/))\b/;
const LEGACY_ASSETS_RE = /\bAssets\/assets\//;
const LEGACY_SCHEMA_RE = /Source\/State\/parameters_schema\.json/;
const LEGACY_SCHEMA_CTX_RE = /prohibid|obsolet|retirad|lista negra|unificaci|doble fuente|ARCH-002|deprecad|sustituto|reemplaz|no generar|ABDShared\/Contracts\//i;

function walkFiles(dir, pred, out = []) {
  if (!fs.existsSync(dir)) return out;
  for (const ent of fs.readdirSync(dir, { withFileTypes: true })) {
    const p = path.join(dir, ent.name);
    if (ent.isDirectory()) walkFiles(p, pred, out);
    else if (pred(p, ent.name)) out.push(p);
  }
  return out;
}

function loadSharedCmakeFunctions() {
  const out = new Set();
  const files = walkFiles(path.join(SHARED_ROOT, 'Code'), (_, n) => n.endsWith('.cmake') || n === 'CMakeLists.txt');
  for (const f of files) {
    const txt = fs.readFileSync(f, 'utf8');
    for (const m of txt.matchAll(/\b(?:function|macro)\s*\(\s*(abd_[a-z0-9_]+)/gi)) {
      out.add(m[1].toLowerCase());
    }
  }
  return out;
}

function loadManifestSchema() {
  try {
    return JSON.parse(fs.readFileSync(MANIFEST_SCHEMA_PATH, 'utf8'));
  } catch {
    return { required: [], properties: {} };
  }
}

function lineAt(text, index) {
  let line = 1;
  for (let i = 0; i < index; i += 1) {
    if (text.charCodeAt(i) === 10) line += 1;
  }
  return line;
}

export function isAuditedDocPath(normPath, repoName = '') {
  if (normPath.startsWith('Docs/')) {
    if (!normPath.endsWith('.md')) return false;
    return !/^Docs\/(_Deprecados|decisions)\//i.test(normPath);
  }
  return repoName === 'ABDShared' && (normPath === 'README.md' || normPath === 'ARCHITECTURE.md');
}

function checkManifestBlocks(norm, lines, schema, push) {
  const reqRoot = schema.required || [];
  const rootProps = schema.properties || {};
  for (let i = 0; i < lines.length; i += 1) {
    if (!/^```json\b/i.test(lines[i])) continue;
    const block = [];
    let j = i + 1;
    while (j < lines.length && !/^```/.test(lines[j])) {
      block.push(lines[j]);
      j += 1;
    }
    const raw = block.join('\n');
    if (/"productId"\s*:/.test(raw) && /"archetype"\s*:/.test(raw) && !/"products"\s*:/.test(raw)) {
      const cleaned = raw.replace(/\/\/.*$/gm, '').replace(/,\s*([}\]])/g, '$1');
      try {
        const obj = JSON.parse(cleaned);
        for (const req of reqRoot) {
          if (!(req in obj)) push('DOC-002', norm, `Ejemplo synth.manifest.json sin campo obligatorio "${req}"`, i + 1);
        }
        for (const key of Object.keys(obj)) {
          if (!(key in rootProps)) push('DOC-002', norm, `Ejemplo synth.manifest.json con clave desconocida "${key}"`, i + 1);
          const subSchema = rootProps[key];
          if (subSchema?.properties && obj[key] && typeof obj[key] === 'object' && !Array.isArray(obj[key])) {
            for (const reqSub of subSchema.required || []) {
              if (!(reqSub in obj[key])) {
                push('DOC-002', norm, `Ejemplo synth.manifest.json sin "${key}.${reqSub}" obligatorio`, i + 1);
              }
            }
            for (const subKey of Object.keys(obj[key])) {
              if (!(subKey in subSchema.properties)) {
                push('DOC-002', norm, `Ejemplo synth.manifest.json con clave desconocida "${key}.${subKey}"`, i + 1);
              }
            }
          }
        }
      } catch (err) {
        push('DOC-002', norm, `Ejemplo JSON de synth.manifest.json invalido: ${err.message}`, i + 1);
      }
    }
    i = j;
  }
}

export function evaluateDocTreeRules(repoInfo, files, push) {
  const cmakeFuncs = loadSharedCmakeFunctions();
  const schema = loadManifestSchema();
  const isShared = repoInfo.repo === 'ABDShared';

  for (const f of files) {
    const norm = String(f.path).replace(/\\/g, '/');
    if (!isAuditedDocPath(norm, repoInfo.repo)) continue;
    const text = f.content || '';
    const lines = text.split(/\r?\n/);

    const em = DOC_EMOJI_RE.exec(text);
    if (em) {
      push('DOC-002', norm, 'Emoji Unicode prohibido en documentacion viva (usar texto o Assets/icons/*.svg)', lineAt(text, em.index));
    }

    checkManifestBlocks(norm, lines, schema, push);

    lines.forEach((line, idx) => {
      const ln = idx + 1;
      for (const m of line.matchAll(/\b(abd_[a-z0-9_]+)\s*\(/gi)) {
        if (!cmakeFuncs.has(m[1].toLowerCase())) {
          push('DOC-002', norm, `Funcion CMake citada inexistente en Code/: ${m[1]}()`, ln);
        }
      }
      if (isShared && MOVED_O4_PATH_RE.test(line)) {
        push('DOC-002', norm, 'Referencia a modulo movido fuera de Code/ tras particion O4', ln);
      }
      if (isShared && LEGACY_ASSETS_RE.test(line) && !/anteriores|heredad|sustituto|obsolet|aplanado/i.test(line)) {
        push('DOC-002', norm, 'Referencia a ruta heredada Assets/assets/', ln);
      }
      if (isShared) {
        for (const m of line.matchAll(/\bCode\/([A-Za-z0-9_/-]+\.(?:h|hpp|cpp|cmake))\b/g)) {
          const sub = m[1];
          if (/MiModulo|MiEfecto|Nombre|Ejemplo|Mock|Foo/i.test(sub)) continue;
          if (!fs.existsSync(path.join(SHARED_ROOT, 'Code', sub))) {
            push('DOC-002', norm, `Archivo C++/CMake citado no existe en ABDShared/Code/: Code/${sub}`, ln);
          }
        }
      }
      if (LEGACY_SCHEMA_RE.test(line) && !LEGACY_SCHEMA_CTX_RE.test(line)) {
        push('DOC-002', norm, 'Cita Source/State/parameters_schema.json como activo (SSOT en Contracts/)', ln);
      }
    });
  }
}
