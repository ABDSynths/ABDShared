/**
 * ABDShared — Components/ModularBay/modularBayBar.js
 * Collapsible 8-slot Modular Expansion Bay bar mounted above the FX Rack.
 * Strictly < 195 lines. 0 #hex/rgb literals.
 */

import { PatchCableManager, createPortSocket } from '../PatchCables/index.js';
import { createSemiModularMatrixModal } from '../UnitKit/unitKitPatchMatrixModal.js';
import { renderModularChassis } from './renderModularChassis.js';
import {
    MODULAR_BAY_BOUNDARY_PORTS,
    MODULAR_BAY_MAX_SLOTS,
    collectModularBayMatrixPorts,
    isBoundaryCable,
    normalizeModularBayState,
} from './modularBayModel.js';

const isBayId = (id) => String(id || '').startsWith('bay.') || String(id || '').startsWith('slot_');
const TXT = {
    es: { title: 'MODULAR BAY', slots: (a, t) => `${a}/${t} slots`, cables: (n) => `${n} cables`, bypass: 'BYPASS', matrix: 'Matriz', add: 'Añadir módulo...' },
    en: { title: 'MODULAR BAY', slots: (a, t) => `${a}/${t} slots`, cables: (n) => `${n} cables`, bypass: 'BYPASS', matrix: 'Matrix', add: 'Add module...' },
};

export function createModularBayBar({
    unitId = 'synth',
    locale = 'es',
    maxSlots = MODULAR_BAY_MAX_SLOTS,
    slotPolicy = 'curated',
    availableSpecs = [],
    initialState = null,
    onStateChange = null,
    onSlotParamChange = null,
} = {}) {
    let loc = locale === 'en' ? 'en' : 'es';
    let state = normalizeModularBayState(initialState, maxSlots);
    const specById = new Map((availableSpecs || []).map((s) => [s.id, s]));

    const root = document.createElement('section');
    root.className = 'abd-modbay';
    root.dataset.unitId = unitId;

    const header = document.createElement('div');
    header.className = 'abd-modbay-header';
    const toggleBtn = document.createElement('button');
    toggleBtn.type = 'button'; toggleBtn.className = 'abd-engine-btn abd-modbay-toggle';
    const bypassBtn = document.createElement('button');
    bypassBtn.type = 'button'; bypassBtn.className = 'abd-engine-btn';
    const matrixBtn = document.createElement('button');
    matrixBtn.type = 'button'; matrixBtn.className = 'abd-engine-btn';
    const boundaryStrip = document.createElement('div');
    boundaryStrip.className = 'abd-modbay-boundary';

    for (const bp of MODULAR_BAY_BOUNDARY_PORTS) {
        const sock = createPortSocket({ id: `bay.${bp.id}`, direction: bp.direction, signal: bp.signal, label: bp.label, tag: 'button' });
        boundaryStrip.appendChild(sock.el);
    }
    header.append(toggleBtn, bypassBtn, matrixBtn, boundaryStrip);

    const tray = document.createElement('div');
    tray.className = 'abd-modbay-tray';
    const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
    svg.setAttribute('class', 'abd-modbay-svg');
    svg.setAttribute('aria-hidden', 'true');
    root.append(header, tray, svg);

    let syncing = false;
    let activeMgr = null;
    let unsubShared = null;
    let extraPorts = null;
    const mgr = new PatchCableManager({
        svg,
        rackWrap: root,
        onStateChange: () => {
            if (activeMgr !== mgr || syncing) return;
            state.cables = [...mgr.cables.values()].map((c) => ({ from: c.fromId, to: c.toId }));
            updateHeader();
            onStateChange?.(getState());
            mgr.render();
        },
    });
    activeMgr = mgr;
    mgr.attach();

    const matrixModal = createSemiModularMatrixModal({
        title: 'Matriz Modular Bay', titleEn: 'Modular Bay Matrix', size: 'xl', locale: loc,
        searchable: true, verticalHeaders: true, showNormRow: false,
        getPorts: () => {
            const base = collectModularBayMatrixPorts(state.slots, specById, 'bay');
            if (!extraPorts) return base;
            const sOut = (extraPorts.outPorts || []).map((o) => ({ id: `${extraPorts.instanceId}.${o.port}`, port: o.port, signal: o.signal || 'audio', label: `SYNTH · ${o.label || o.port}` }));
            const sIn = (extraPorts.inPorts || []).map((i) => ({ id: `${extraPorts.instanceId}.${i.port}`, port: i.port, signal: i.signal || 'cv', label: `SYNTH · ${i.label || i.port}` }));
            return { outPorts: [...base.outPorts, ...sOut], inPorts: [...base.inPorts, ...sIn] };
        },
        getActiveCount: () => state.cables.length,
        getConnection: (op, ip) => ({ active: state.cables.some((c) => c.from === op.id && c.to === ip.id) }),
        toggleConnection: (op, ip) => {
            const idx = state.cables.findIndex((c) => c.from === op.id && c.to === ip.id);
            if (idx >= 0) state.cables.splice(idx, 1);
            else state.cables.push({ from: op.id, to: ip.id });
            syncCables();
            onStateChange?.(getState());
        },
        onClearAll: () => { state.cables = []; syncCables(); onStateChange?.(getState()); },
    });

    const getState = () => structuredClone(state);
    const updateHeader = () => {
        const txt = TXT[loc];
        const activeSlots = state.slots.filter((s) => Boolean(s.moduleId)).length;
        toggleBtn.textContent = `${state.collapsed ? '▸' : '▾'} ${txt.title} · ${txt.slots(activeSlots, state.slots.length)} · ${txt.cables(state.cables.length)}`;
        toggleBtn.setAttribute('aria-expanded', String(!state.collapsed));
        bypassBtn.textContent = txt.bypass;
        bypassBtn.setAttribute('aria-pressed', String(state.bypassed));
        matrixBtn.textContent = txt.matrix;
        root.classList.toggle('is-collapsed', state.collapsed);
        root.classList.toggle('is-bypassed', state.bypassed);
        tray.hidden = state.collapsed;
    };

    const syncCables = () => {
        syncing = true;
        for (const [id, c] of [...activeMgr.cables.entries()]) {
            if (activeMgr === mgr || isBayId(c.fromId) || isBayId(c.toId)) activeMgr.cables.delete(id);
        }
        if (!activeMgr.portTypes) activeMgr.portTypes = new Map();
        for (const bp of MODULAR_BAY_BOUNDARY_PORTS) activeMgr.portTypes.set(`bay.${bp.id}`, bp.signal);
        for (const s of state.slots) {
            const spec = s.moduleId ? specById.get(s.moduleId) : null;
            for (const p of spec?.ports || []) activeMgr.portTypes.set(`slot_${s.slot}.${p.id}`, p.type || 'audio');
        }
        for (const c of state.cables) {
            if (state.collapsed && !isBoundaryCable(c, 'bay')) continue;
            const [fInst, fPort] = c.from.split('.');
            const [tInst, tPort] = c.to.split('.');
            if (fInst && fPort && tInst && tPort) activeMgr.addCable(fInst, fPort, tInst, tPort, null, false);
        }
        syncing = false;
        activeMgr.render();
    };

    const bindPatchManager = (sharedMgr, { synthPorts = null } = {}) => {
        unsubShared?.(); unsubShared = null; extraPorts = synthPorts;
        if (!sharedMgr || sharedMgr === mgr) { activeMgr = mgr; svg.hidden = false; mgr.attach(); syncCables(); return; }
        mgr.detach(); mgr.cables.clear(); svg.hidden = true; activeMgr = sharedMgr;
        unsubShared = sharedMgr.addStateListener?.(() => {
            if (syncing) return;
            state.cables = [...sharedMgr.cables.values()].filter((c) => isBayId(c.fromId) || isBayId(c.toId)).map((c) => ({ from: c.fromId, to: c.toId }));
            updateHeader(); onStateChange?.(getState()); sharedMgr.render();
        }) || null;
        syncCables();
    };

    const renderTray = () => {
        tray.innerHTML = '';
        for (const slot of state.slots) {
            const spec = slot.moduleId ? specById.get(slot.moduleId) : null;
            if (spec) {
                const chassis = renderModularChassis({
                    spec,
                    instance: { instanceId: `slot_${slot.slot}`, moduleId: spec.id, locked: slot.locked, params: slot.params },
                    labels: { getLocale: () => loc },
                    onParamChange: (paramId, val, meta) => { slot.params[paramId] = val; onSlotParamChange?.(slot.slot, paramId, val, meta); onStateChange?.(getState()); },
                    onRemove: !slot.locked && slotPolicy !== 'fixed' ? () => setSlotModule(slot.slot, null) : null,
                });
                tray.appendChild(chassis);
            } else {
                const empty = document.createElement('div');
                empty.className = 'abd-modbay-slot-empty';
                const cap = document.createElement('span');
                cap.className = 'abd-modbay-slot-cap';
                cap.textContent = `SLOT ${slot.slot + 1}`;
                empty.appendChild(cap);
                if (slotPolicy !== 'fixed' && availableSpecs.length > 0) {
                    const sel = document.createElement('select');
                    sel.className = 'abd-modbay-slot-select';
                    sel.innerHTML = `<option value="">${TXT[loc].add}</option>`
                        + availableSpecs.map((sp) => `<option value="${sp.id}">${sp.metadata?.name || sp.id}</option>`).join('');
                    sel.addEventListener('change', () => { if (sel.value) setSlotModule(slot.slot, sel.value); });
                    empty.appendChild(sel);
                }
                tray.appendChild(empty);
            }
        }
    };

    const setSlotModule = (slotIdx, moduleId) => {
        const slot = state.slots[slotIdx];
        if (!slot || slot.locked) return;
        slot.moduleId = moduleId || null;
        slot.params = {};
        if (!moduleId) state.cables = state.cables.filter((c) => !c.from.startsWith(`slot_${slotIdx}.`) && !c.to.startsWith(`slot_${slotIdx}.`));
        renderTray();
        updateHeader();
        syncCables();
        onStateChange?.(getState());
    };

    toggleBtn.addEventListener('click', () => { state.collapsed = !state.collapsed; updateHeader(); syncCables(); onStateChange?.(getState()); });
    bypassBtn.addEventListener('click', () => { state.bypassed = !state.bypassed; updateHeader(); onStateChange?.(getState()); });
    matrixBtn.addEventListener('click', () => matrixModal.open());

    const ro = typeof ResizeObserver === 'function' ? new ResizeObserver(() => activeMgr.render()) : null;
    ro?.observe(root);

    return {
        el: root,
        mount: (hostEl) => { if (!hostEl) return; hostEl.innerHTML = ''; hostEl.appendChild(root); renderTray(); updateHeader(); syncCables(); },
        bindPatchManager,
        setCollapsed: (v) => { state.collapsed = Boolean(v); updateHeader(); syncCables(); },
        toggle: () => { state.collapsed = !state.collapsed; updateHeader(); syncCables(); },
        setBypassed: (v) => { state.bypassed = Boolean(v); updateHeader(); },
        setSlotModule, getState,
        setState: (next) => { state = normalizeModularBayState(next, maxSlots); renderTray(); updateHeader(); syncCables(); },
        sync: () => { updateHeader(); syncCables(); matrixModal.sync(); },
        setLocale: (nextLoc) => { loc = nextLoc === 'en' ? 'en' : 'es'; updateHeader(); renderTray(); matrixModal.setLocale(loc); },
        destroy: () => { unsubShared?.(); ro?.disconnect(); matrixModal.destroy(); mgr.detach(); root.remove(); },
    };
}
