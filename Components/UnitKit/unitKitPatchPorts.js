/**
 * ABDShared — Components/UnitKit/unitKitPatchPorts.js
 * Port exposure filtering, card port-strip mounting, and cable preferences storage.
 * Strictly < 185 lines. 0 #hex/rgb literals.
 */

import { createPortSocket } from '../PatchCables/index.js';

const PREFS_KEY = 'abd.patchCables.prefs';
const DEFAULT_PREFS = { tension: 0.45, signalPulse: true, showNormalled: false };

export function loadCablePrefs() {
  try {
    const raw = typeof localStorage !== 'undefined' ? localStorage.getItem(PREFS_KEY) : null;
    if (!raw) return { ...DEFAULT_PREFS };
    const p = JSON.parse(raw);
    return {
      tension: Number.isFinite(Number(p.tension)) ? Math.max(0, Math.min(1, Number(p.tension))) : DEFAULT_PREFS.tension,
      signalPulse: p.signalPulse !== undefined ? Boolean(p.signalPulse) : DEFAULT_PREFS.signalPulse,
      showNormalled: Boolean(p.showNormalled),
    };
  } catch {
    return { ...DEFAULT_PREFS };
  }
}

export function saveCablePrefs(prefs) {
  try {
    if (typeof localStorage !== 'undefined') localStorage.setItem(PREFS_KEY, JSON.stringify(prefs));
  } catch {}
}

export function filterExposedPorts(ports = [], target = 'synth') {
  if (!Array.isArray(ports) || !target) return [];
  return ports.filter((p) => Array.isArray(p?.exposeIn) && p.exposeIn.includes(target));
}

export function mountBlockPortsStrip(cardBodyEl, ports = [], instanceId = 'synth', hostTarget = 'synth') {
  const exposed = filterExposedPorts(ports, hostTarget);
  if (!cardBodyEl || exposed.length === 0) return null;
  const strip = document.createElement('div');
  strip.className = 'abd-kit-block-ports';
  for (const p of exposed) {
    const id = `${instanceId}.${p.port}`;
    const sock = createPortSocket({
      id,
      direction: p.direction || 'in',
      signal: p.signal || 'audio',
      label: p.label || p.port,
      tag: 'button',
    });
    strip.appendChild(sock.el);
  }
  cardBodyEl.appendChild(strip);
  return strip;
}
