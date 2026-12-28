/**
 * ABDShared — Components/UnitKit/unitKitPatchOverlay.js
 * Semi-modular 3rd tier (`ports`) per UnitKit card + cross-card SVG PatchCableManager overlay.
 * Strictly < 150 lines. 0 #hex/rgb literals.
 */

import { PatchCableManager, createPortSocket } from '../PatchCables/index.js';

export function mountBlockPortsStrip(cardBodyEl, ports = [], instanceId = 'synth') {
  if (!cardBodyEl || !Array.isArray(ports) || ports.length === 0) return null;
  const strip = document.createElement('div');
  strip.className = 'abd-kit-block-ports';
  for (const p of ports) {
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
} = {}) {
  if (!faceplateEl) return null;
  faceplateEl.classList.add('abd-faceplate-patch-host');
  faceplateEl.dataset.monoActive = 'false';

  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('class', 'abd-faceplate-patch-svg');
  svg.setAttribute('aria-hidden', 'true');
  faceplateEl.appendChild(svg);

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

  let syncing = false;
  const mgr = new PatchCableManager({
    svg,
    rackWrap: faceplateEl,
    onStateChange: () => {
      if (syncing) return;
      for (const ip of inPorts) {
        const cable = mgr.findCableByTo(`${instanceId}.${ip.port}`);
        const outPort = cable ? outByPort.get(cable.from?.port) : null;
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
  mgr.attach();

  const syncFromBridge = () => {
    if (monoParamKey) {
      const isMono = Math.round(readParam(monoParamKey)) === monoValue;
      faceplateEl.dataset.monoActive = isMono ? 'true' : 'false';
    }
    syncing = true;
    mgr.cables.clear();
    for (const ip of inPorts) {
      const idx = Math.round(readParam(ip.paramKey));
      const out = outByIdx.get(idx);
      if (out) mgr.addCable(instanceId, out.port, instanceId, ip.port, null, false);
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

  const renderRaf = () => {
    if (typeof requestAnimationFrame === 'function') requestAnimationFrame(() => mgr.render());
    else mgr.render();
  };
  const ro = typeof ResizeObserver === 'function' ? new ResizeObserver(renderRaf) : null;
  ro?.observe(faceplateEl);
  const scrollParent = faceplateEl.parentElement;
  scrollParent?.addEventListener('scroll', renderRaf, { passive: true });
  renderRaf();

  return {
    mgr,
    svg,
    syncFromBridge,
    clearCables,
    toggleCables,
    setDimmed,
    destroy: () => {
      ro?.disconnect();
      scrollParent?.removeEventListener('scroll', renderRaf);
      mgr.detach();
      svg.remove();
    },
  };
}
