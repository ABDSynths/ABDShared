/**
 * ABDShared — Components/UnitKit/unitKitPatchOverlay.js
 * Semi-modular 3rd tier (`ports`) per UnitKit card + cross-card SVG PatchCableManager overlay.
 * Strictly < 185 lines. 0 #hex/rgb literals.
 */

import { PatchCableManager, createPortSocket } from '../PatchCables/index.js';

const PREFS_KEY = 'abd.patchCables.prefs';
const DEFAULT_PREFS = { tension: 0.45, signalPulse: true, showNormalled: false };

function loadCablePrefs() {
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

function saveCablePrefs(prefs) {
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

export function mountFaceplatePatchOverlay(faceplateEl, bridge, {
  instanceId = 'synth',
  outPorts = [],
  inPorts = [],
  monoParamKey = 'voice_mode',
  monoValue = 1,
  overlayHostEl = null,
} = {}) {
  if (!faceplateEl) return null;
  const patchHost = overlayHostEl || faceplateEl;
  patchHost.classList.add('abd-faceplate-patch-host');
  faceplateEl.dataset.monoActive = 'false';

  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('class', 'abd-faceplate-patch-svg');
  svg.setAttribute('aria-hidden', 'true');
  patchHost.appendChild(svg);

  const outByPort = new Map(outPorts.map((o) => [o.port, o]));
  const outByIdx = new Map(outPorts.map((o) => [o.idx, o]));
  const portTypes = new Map();
  for (const o of outPorts) portTypes.set(`${instanceId}.${o.port}`, o.signal || 'audio');
  for (const ip of inPorts) portTypes.set(`${instanceId}.${ip.port}`, ip.signal || 'cv');

  const readParam = (key) => {
    const direct = bridge?.getParam?.(key);
    if (Number.isFinite(Number(direct))) return Number(direct);
    const st = bridge?.getState?.() || {};
    const val = st.params?.[key] ?? st[key];
    return Number.isFinite(Number(val)) ? Number(val) : 0;
  };

  let prefs = loadCablePrefs();
  let syncing = false;
  const mgr = new PatchCableManager({
    svg,
    rackWrap: patchHost,
    onStateChange: () => {
      if (syncing) return;
      for (const ip of inPorts) {
        const cable = mgr.findCableByTo(`${instanceId}.${ip.port}`);
        const outPort = cable && !cable.normalled ? outByPort.get(cable.from?.port) : null;
        const targetVal = outPort ? outPort.idx : 0;
        if (Math.round(readParam(ip.paramKey)) !== targetVal) {
          bridge?.beginGesture?.(ip.paramKey);
          bridge?.setParam?.(ip.paramKey, targetVal);
          bridge?.endGesture?.(ip.paramKey);
        }
      }
      mgr.render();
    },
  });
  mgr.portTypes = portTypes;
  mgr.cableTension = prefs.tension;
  mgr.signalPulse = prefs.signalPulse;
  mgr.showNormalled = prefs.showNormalled;
  mgr.attach();

  const syncFromBridge = () => {
    if (monoParamKey) {
      const isMono = Math.round(readParam(monoParamKey)) === monoValue;
      faceplateEl.dataset.monoActive = isMono ? 'true' : 'false';
    }
    syncing = true;
    for (const [id, c] of [...mgr.cables.entries()]) {
      if (c.from?.instance === instanceId && c.to?.instance === instanceId) mgr.cables.delete(id);
    }
    for (const ip of inPorts) {
      const idx = Math.round(readParam(ip.paramKey));
      const out = outByIdx.get(idx);
      if (out) mgr.addCable(instanceId, out.port, instanceId, ip.port, null, false);
      else if (prefs.showNormalled && ip.normalledFrom) {
        mgr.addCable(instanceId, ip.normalledFrom, instanceId, ip.port, null, true);
      }
    }
    syncing = false;
    mgr.render();
  };

  const clearCables = () => {
    for (const ip of inPorts) {
      bridge?.beginGesture?.(ip.paramKey);
      bridge?.setParam?.(ip.paramKey, 0);
      bridge?.endGesture?.(ip.paramKey);
    }
  };

  const toggleCables = () => mgr.toggleCables();
  const setDimmed = (dimmed) => svg.classList.toggle('is-dimmed', Boolean(dimmed));
  const getCablePrefs = () => ({ ...prefs });
  const setCableTension = (v) => {
    prefs = { ...prefs, tension: Math.max(0, Math.min(1, Number(v) || 0)) };
    saveCablePrefs(prefs);
    mgr.setCableTension(prefs.tension);
  };
  const setSignalPulse = (b) => {
    prefs = { ...prefs, signalPulse: Boolean(b) };
    saveCablePrefs(prefs);
    mgr.setSignalPulse(prefs.signalPulse);
  };
  const setShowNormalled = (b) => {
    prefs = { ...prefs, showNormalled: Boolean(b) };
    saveCablePrefs(prefs);
    syncing = true;
    mgr.showNormalled = prefs.showNormalled;
    syncing = false;
    syncFromBridge();
  };
  const setSignalVisible = (sig, b) => mgr.setSignalVisible(sig, Boolean(b));

  const onKeyDown = (e) => {
    if ((e.ctrlKey || e.metaKey) && !e.shiftKey && !e.altKey && String(e.key).toLowerCase() === 'h') {
      const tag = String(e.target?.tagName || '').toLowerCase();
      if (tag === 'input' || tag === 'textarea' || tag === 'select') return;
      e.preventDefault();
      toggleCables();
    }
  };
  if (typeof window !== 'undefined') window.addEventListener('keydown', onKeyDown);

  const renderRaf = () => {
    if (typeof requestAnimationFrame === 'function') requestAnimationFrame(() => mgr.render());
    else mgr.render();
  };
  const ro = typeof ResizeObserver === 'function' ? new ResizeObserver(renderRaf) : null;
  ro?.observe(faceplateEl);
  if (patchHost !== faceplateEl) ro?.observe(patchHost);
  faceplateEl.addEventListener('abd-suprablock-tab-change', renderRaf);
  const scrollParent = faceplateEl.parentElement;
  scrollParent?.addEventListener('scroll', renderRaf, { passive: true });
  renderRaf();

  return {
    mgr, svg, syncFromBridge, clearCables, toggleCables, setDimmed,
    getCablePrefs, setCableTension, setSignalPulse, setShowNormalled, setSignalVisible,
    getPorts: () => ({ outPorts, inPorts, instanceId }),
    destroy: () => {
      if (typeof window !== 'undefined') window.removeEventListener('keydown', onKeyDown);
      faceplateEl.removeEventListener('abd-suprablock-tab-change', renderRaf);
      ro?.disconnect();
      scrollParent?.removeEventListener('scroll', renderRaf);
      mgr.detach();
      svg.remove();
    },
  };
}
