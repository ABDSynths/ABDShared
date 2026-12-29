/**
 * ABDShared — Components/UnitKit/unitKitSuprablock.js
 * Declarative Suprablock shell (`grid` | `tabs`) with hybrid modular I/O policy:
 * `shared-strip` (<= 6 exposed jacks) or `per-tab` (ghost cables anchored to tab).
 * Strictly < 150 lines. 0 #hex/rgb literals.
 */

import { createPortSocket } from '../PatchCables/index.js';
import { filterExposedPorts } from './unitKitPatchOverlay.js';

export const SUPRABLOCK_SHARED_PORTS_MAX = 6;

export function resolveSuprablockPortsLayout(sb = {}, totalExposedPorts = 0) {
  const mode = sb.portsLayout;
  if (mode === 'shared-strip' || mode === 'per-tab') return mode;
  return totalExposedPorts <= SUPRABLOCK_SHARED_PORTS_MAX ? 'shared-strip' : 'per-tab';
}

export function createSuprablockShell(parentGrid, sb = {}, {
  locale = 'es',
  hostTarget = 'synth',
  patchInstanceId = 'synth',
  blocks = [],
} = {}) {
  const memberBlocks = (sb.blocks || []).map((bid) => blocks.find((b) => b.id === bid)).filter(Boolean);
  const exposedByBlock = memberBlocks.map((b) => ({
    block: b,
    ports: filterExposedPorts(b.ports || [], hostTarget),
  }));
  const allExposed = exposedByBlock.flatMap((e) => e.ports.map((p) => ({ ...p, ownerBlockId: e.block.id })));
  const mode = sb.mode === 'tabs' ? 'tabs' : 'grid';
  const portsLayout = mode === 'tabs' && allExposed.length > 0
    ? resolveSuprablockPortsLayout(sb, allExposed.length)
    : 'per-tab';
  const suppressChildPorts = mode === 'tabs' && portsLayout === 'shared-strip' && allExposed.length > 0;

  const sec = document.createElement('section');
  sec.className = 'abd-kit-suprablock';
  sec.dataset.suprablock = sb.id || '';
  sec.dataset.suprablockMode = mode;
  sec.dataset.portsLayout = portsLayout;

  const head = document.createElement('div');
  head.className = 'abd-kit-suprablock-head';
  const titleEl = document.createElement('h3');
  titleEl.className = 'abd-kit-suprablock-title';
  titleEl.textContent = locale === 'es' ? (sb.titleEs || sb.title || sb.id) : (sb.title || sb.id);
  head.appendChild(titleEl);

  let activeBlockId = sb.initialTab || memberBlocks[0]?.id || '';
  const tabBtns = new Map();
  const blockCards = new Map();
  const sharedPortWraps = [];

  const emitTabChange = () => {
    sec.dispatchEvent(new CustomEvent('abd-suprablock-tab-change', {
      bubbles: true,
      detail: { suprablockId: sb.id, activeBlockId },
    }));
  };

  const setActiveTab = (nextId) => {
    if (!nextId) return;
    activeBlockId = nextId;
    for (const [bid, btn] of tabBtns.entries()) {
      const active = bid === activeBlockId;
      btn.classList.toggle('is-active', active);
      btn.setAttribute('aria-selected', String(active));
    }
    for (const [bid, api] of blockCards.entries()) {
      if (api?.card?.cardEl) api.card.cardEl.hidden = bid !== activeBlockId;
    }
    for (const wrap of sharedPortWraps) {
      wrap.dataset.portActive = String(wrap.dataset.ownerBlock === activeBlockId);
    }
    emitTabChange();
  };

  if (mode === 'tabs' && memberBlocks.length > 0) {
    const tabBar = document.createElement('div');
    tabBar.className = 'abd-kit-suprablock-tabs';
    tabBar.setAttribute('role', 'tablist');
    for (const { block: b, ports } of exposedByBlock) {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'abd-kit-suprablock-tab';
      btn.setAttribute('role', 'tab');
      btn.dataset.suprablockTab = b.id;
      btn.dataset.tabPorts = ports.map((p) => `${patchInstanceId}.${p.port}`).join(',');
      btn.textContent = locale === 'es' ? (b.titleEs || b.title || b.id) : (b.title || b.id);
      const active = b.id === activeBlockId;
      btn.classList.toggle('is-active', active);
      btn.setAttribute('aria-selected', String(active));
      btn.addEventListener('click', () => setActiveTab(b.id));
      tabBar.appendChild(btn);
      tabBtns.set(b.id, btn);
    }
    head.appendChild(tabBar);
  }

  const subGrid = document.createElement('div');
  subGrid.className = 'abd-kit-grid abd-kit-grid--blocks abd-kit-suprablock-grid';
  sec.append(head, subGrid);

  if (suppressChildPorts) {
    const strip = document.createElement('div');
    strip.className = 'abd-kit-block-ports abd-kit-suprablock-ports';
    for (const p of allExposed) {
      const sock = createPortSocket({
        id: `${patchInstanceId}.${p.port}`,
        direction: p.direction || 'in',
        signal: p.signal || 'audio',
        label: p.label || p.port,
        tag: 'button',
      });
      sock.el.dataset.ownerBlock = p.ownerBlockId;
      sock.el.dataset.portActive = String(p.ownerBlockId === activeBlockId);
      sharedPortWraps.push(sock.el);
      strip.appendChild(sock.el);
    }
    sec.appendChild(strip);
  }

  parentGrid.appendChild(sec);

  return {
    sectionEl: sec,
    gridEl: subGrid,
    portsLayout,
    suppressChildPorts,
    setActiveTab,
    registerBlock(blockId, api) {
      blockCards.set(blockId, api);
      if (mode === 'tabs' && api?.card?.cardEl) {
        api.card.cardEl.hidden = blockId !== activeBlockId;
      }
    },
  };
}
