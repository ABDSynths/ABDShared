/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kModMatrixView.js
 * Canonical ModMatrix v2 wrapper (10 buses, List + Bezier Graph) for Matrix6kEnginePanel & standalone.
 * Strictly < 110 lines. 0 #hex/rgb literals. 0 innerHTML interpolation.
 */

import { ModMatrix } from '../../ModMatrix/index.js';
import matrixContract from '../../../Contracts/oberheim_matrix6k_modulation_matrix.json' with { type: 'json' };

const SLOT_COUNT = 10;

export function createMatrix6kModMatrixSection(bridge, { locale = 'es' } = {}) {
  let curLocale = locale === 'en' ? 'en' : 'es';
  let syncing = false;

  const section = document.createElement('section');
  section.className = 'matrix6k-mod-matrix';
  const hdr = document.createElement('header');
  hdr.className = 'matrix6k-matrix-title';
  const updateHeader = () => {
    hdr.textContent = curLocale === 'en'
      ? '10-BUS MODULATION MATRIX // OBERHEIM MATRIX-6000'
      : 'MATRIZ DE MODULACIÓN 10-BUS // OBERHEIM MATRIX-6000';
  };
  updateHeader();

  const hostEl = document.createElement('div');
  hostEl.className = 'matrix6k-mod-matrix-host';
  section.append(hdr, hostEl);

  const writeSlot = (slotIdx, route) => {
    if (syncing || !bridge?.setParam) return;
    const src = Math.max(0, Math.min(20, Math.round(Number(route?.source) || 0)));
    const dst = Math.max(0, Math.min(32, Math.round(Number(route?.destination) || 0)));
    const amt = Math.max(-63, Math.min(63, Math.round(Number(route?.depth) || 0)));
    bridge.beginGesture?.(`mod${slotIdx}_amt`);
    bridge.setParam(`mod${slotIdx}_src`, src);
    bridge.setParam(`mod${slotIdx}_dst`, dst);
    bridge.setParam(`mod${slotIdx}_amt`, amt);
    bridge.endGesture?.(`mod${slotIdx}_amt`);
  };

  const matrix = new ModMatrix(hostEl, {
    contract: matrixContract,
    slots: SLOT_COUNT,
    visibleSlots: SLOT_COUNT,
    editable: true,
    compact: true,
    showGraphToggle: true,
    depthMode: 'bipolar63',
    locale: curLocale,
    onRouteChange: writeSlot,
  });

  const sync = (st) => {
    const state = st || bridge?.getState?.() || {};
    const read = (k) => {
      if (state && state[k] !== undefined) return Number(state[k]) || 0;
      return Number(bridge?.getParam?.(k) ?? 0) || 0;
    };
    const routes = Array.from({ length: SLOT_COUNT }, (_, i) => ({
      source: Math.round(read(`mod${i}_src`)),
      destination: Math.round(read(`mod${i}_dst`)),
      depth: Math.round(read(`mod${i}_amt`)),
    }));
    syncing = true;
    try {
      matrix.paint(routes);
    } finally {
      syncing = false;
    }
  };

  return {
    el: section,
    matrix,
    sync,
    setLocale: (nextLoc) => {
      curLocale = nextLoc === 'en' ? 'en' : 'es';
      updateHeader();
    },
    destroy: () => {
      matrix.destroy?.();
      section.remove();
    },
  };
}
