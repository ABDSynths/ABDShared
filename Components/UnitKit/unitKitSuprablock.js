/**
 * ABDShared — Components/UnitKit/unitKitSuprablock.js
 * Declarative Suprablock (`grid` | `tabs`) with ABDRD50-style single-card tabs
 * and hybrid modular I/O (`shared-strip` <= 6 jacks, `per-tab` ghost cables).
 * Strictly < 145 lines. 0 #hex/rgb literals.
 */

import { createPortSocket } from '../PatchCables/index.js';
import { mountKitBlock } from './unitKitBlocks.js';
import { filterExposedPorts } from './unitKitPatchOverlay.js';

export const SUPRABLOCK_SHARED_PORTS_MAX = 6;

export function resolveSuprablockPortsLayout(sb = {}, totalExposedPorts = 0) {
  const mode = sb.portsLayout;
  if (mode === 'shared-strip' || mode === 'per-tab') return mode;
  return totalExposedPorts <= SUPRABLOCK_SHARED_PORTS_MAX ? 'shared-strip' : 'per-tab';
}

function collectExposed(sb, blocks, hostTarget) {
  const memberBlocks = (sb.blocks || []).map((bid) => blocks.find((b) => b.id === bid)).filter(Boolean);
  const exposedByBlock = memberBlocks.map((b) => ({
    block: b,
    ports: filterExposedPorts(b.ports || [], hostTarget),
  }));
  const allExposed = exposedByBlock.flatMap((e) => e.ports.map((p) => ({ ...p, ownerBlockId: e.block.id })));
  return { memberBlocks, exposedByBlock, allExposed };
}

function buildSharedPortsStrip(allExposed, patchInstanceId, activeBlockId) {
  const strip = document.createElement('div');
  strip.className = 'abd-kit-block-ports abd-kit-suprablock-ports';
  const wraps = allExposed.map((p) => {
    const sock = createPortSocket({
      id: `${patchInstanceId}.${p.port}`,
      direction: p.direction || 'in',
      signal: p.signal || 'audio',
      label: p.label || p.port,
      tag: 'button',
    });
    sock.el.dataset.ownerBlock = p.ownerBlockId;
    sock.el.dataset.portActive = String(p.ownerBlockId === activeBlockId);
    strip.appendChild(sock.el);
    return sock.el;
  });
  return { strip, wraps };
}

export function mountTabbedSuprablock(host, scope, bridge, sb = {}, memberBlocks = [], options = {}) {
  const hostTarget = options.hostTarget || 'synth';
  const patchInstanceId = options.patchInstanceId || options.unitId || 'synth';
  const { exposedByBlock, allExposed } = collectExposed(sb, memberBlocks, hostTarget);
  const portsLayout = allExposed.length > 0 ? resolveSuprablockPortsLayout(sb, allExposed.length) : 'per-tab';
  const initialId = sb.initialTab || memberBlocks[0]?.id || '';
  const combinedSpec = {
    id: sb.id,
    title: sb.title,
    titleEs: sb.titleEs,
    label: sb.label,
    labelEs: sb.labelEs,
    skin: sb.skin,
    initialInstance: initialId,
    instances: memberBlocks.map((b) => ({
      id: b.id,
      label: b.tabLabel || b.title || b.label || b.id,
      labelEs: b.tabLabelEs || b.titleEs || b.labelEs || b.tabLabel || b.title || b.id,
      basic: b.basic || [],
      expanded: b.expanded || [],
      ports: b.ports || [],
    })),
  };
  let sharedWraps = [];
  const api = mountKitBlock(host, scope, bridge, combinedSpec, {
    ...options,
    cardId: options.cardIdPrefix ? `${options.cardIdPrefix}${sb.id}` : sb.id,
    suppressPorts: true,
    perInstancePorts: portsLayout === 'per-tab',
    onInstanceChange: (cur, blk, blockApi) => {
      const activeId = cur?.id || '';
      for (const w of sharedWraps) w.dataset.portActive = String(w.dataset.ownerBlock === activeId);
      blockApi?.card?.cardEl?.dispatchEvent(new CustomEvent('abd-suprablock-tab-change', {
        bubbles: true, detail: { suprablockId: sb.id, activeBlockId: activeId },
      }));
      options.onInstanceChange?.(cur, blk, blockApi);
    },
  });
  const cardEl = api.card.cardEl;
  cardEl.dataset.suprablock = String(sb.id || '');
  cardEl.dataset.suprablockMode = 'tabs';
  cardEl.dataset.portsLayout = portsLayout;
  if (sb.skin?.accent) cardEl.dataset.accent = sb.skin.accent;
  const instBtns = [...cardEl.querySelectorAll('.abd-kit-block-instances .abd-kit-inst-btn')];
  exposedByBlock.forEach(({ block: b, ports }, idx) => {
    const btn = instBtns[idx];
    if (!btn) return;
    btn.dataset.suprablockTab = b.id;
    btn.dataset.tabPorts = ports.map((p) => `${patchInstanceId}.${p.port}`).join(',');
  });
  if (portsLayout === 'shared-strip' && allExposed.length > 0) {
    const built = buildSharedPortsStrip(allExposed, patchInstanceId, initialId);
    sharedWraps = built.wraps;
    api.card.bodyEl.appendChild(built.strip);
  }
  return api;
}

export function createSuprablockShell(parentGrid, sb = {}, {
  locale = 'es',
  hostTarget = 'synth',
  patchInstanceId = 'synth',
  blocks = [],
} = {}) {
  const { allExposed } = collectExposed(sb, blocks, hostTarget);
  const mode = sb.mode === 'tabs' ? 'tabs' : 'grid';
  const portsLayout = mode === 'tabs' && allExposed.length > 0
    ? resolveSuprablockPortsLayout(sb, allExposed.length)
    : 'per-tab';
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
  const subGrid = document.createElement('div');
  subGrid.className = 'abd-kit-grid abd-kit-grid--blocks abd-kit-suprablock-grid';
  sec.append(head, subGrid);
  parentGrid.appendChild(sec);
  return {
    sectionEl: sec,
    gridEl: subGrid,
    portsLayout,
    suppressChildPorts: false,
    registerBlock() {},
    setActiveTab() {},
  };
}
