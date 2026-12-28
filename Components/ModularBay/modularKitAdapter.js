import { UnitBindingScope } from '../UnitKit/unitBindingScope.js';
import { mountKitSpecCell } from '../UnitKit/unitKitControls.js';
import { registerUnitOverride } from '../UnitKit/unitKitRegistry.js';
import { createBlockDrawer } from '../UnitKit/unitBlockDrawer.js';
import { resolveWaveformGlyph } from '../waveforms.js';
import { el, toNorm, fromNorm, clampVal, formatParamValue, buildTextControl } from './autoFaceplateControls.js';

const identity = (s) => String(s ?? '');
const TUNE_CLOSED_SVG = '<svg width="14" height="14" viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" aria-hidden="true"><line x1="2" y1="4" x2="14" y2="4"/><line x1="2" y1="8" x2="14" y2="8"/><line x1="2" y1="12" x2="14" y2="12"/><circle cx="6" cy="4" r="1.6" fill="var(--color-panel-bg,currentColor)"/><circle cx="10" cy="8" r="1.6" fill="var(--color-panel-bg,currentColor)"/><circle cx="6" cy="12" r="1.6" fill="var(--color-panel-bg,currentColor)"/></svg>';
const TUNE_OPEN_SVG = '<svg width="14" height="14" viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" aria-hidden="true"><line x1="2" y1="4" x2="14" y2="4"/><line x1="2" y1="8" x2="14" y2="8"/><line x1="2" y1="12" x2="14" y2="12"/><circle cx="11" cy="4" r="2" fill="currentColor"/><circle cx="5" cy="8" r="2" fill="currentColor"/><circle cx="10" cy="12" r="2" fill="currentColor"/></svg>';

registerUnitOverride('modular_bay_faceplate', {
    skin: 'vector', showKnobValue: false, knobTicks: false, knobSizes: { xs: 28, sm: 32, md: 34, lg: 40 },
});
registerUnitOverride('modular_bay_drawer', { skin: 'vector', showKnobValue: true, knobTicks: true });

const sessionsByInstance = new Map();
let activeDrawerInstanceId = null;
let sharedDrawer = null;

const updateExpandBtnState = (btn, open) => {
    if (!btn) return;
    btn.setAttribute('aria-expanded', String(Boolean(open)));
    btn.dataset.iconState = open ? 'open' : 'closed';
    btn.innerHTML = open ? TUNE_OPEN_SVG : TUNE_CLOSED_SVG;
    btn.classList.toggle('is-active', Boolean(open));
};

const drawerProxyBridge = {
    getParam: (k) => sessionsByInstance.get(activeDrawerInstanceId)?.bridge?.getParam?.(k),
    getState: () => sessionsByInstance.get(activeDrawerInstanceId)?.bridge?.getState?.() || {},
    beginGesture: (k) => sessionsByInstance.get(activeDrawerInstanceId)?.bridge?.beginGesture?.(k),
    endGesture: (k) => sessionsByInstance.get(activeDrawerInstanceId)?.bridge?.endGesture?.(k),
    setParam: (k, v) => sessionsByInstance.get(activeDrawerInstanceId)?.bridge?.setParam?.(k, v),
};

const ensureSharedDrawer = (getLocale) => {
    if (sharedDrawer) return sharedDrawer;
    sharedDrawer = createBlockDrawer({
        id: 'abd-modular-block-drawer',
        unitId: 'modular_bay_drawer',
        side: 'right',
        bridge: drawerProxyBridge,
        getLocale: () => sessionsByInstance.get(activeDrawerInstanceId)?.getLocale?.() || getLocale?.() || 'es',
        getState: () => drawerProxyBridge.getState(),
        onClose: () => {
            const prev = sessionsByInstance.get(activeDrawerInstanceId);
            activeDrawerInstanceId = null;
            updateExpandBtnState(prev?.expandBtn, false);
        },
    });
    return sharedDrawer;
};

export function moduleParamToKitSpec(instanceId, paramId, def, labels = {}) {
    const paramLabel = labels.paramLabel || identity;
    const choiceLabel = labels.choiceLabel || identity;
    const kind = def.widget === 'toggle' ? 'toggle' : (def.widget === 'segmented' && def.choices?.length >= 2 ? 'segmented' : 'knob');
    const choices = Array.isArray(def.choices)
        ? def.choices.map((c) => ({ value: c.value, label: choiceLabel(c.label), glyph: resolveWaveformGlyph(c.label) }))
        : undefined;
    const spec = {
        id: paramId, key: paramId, domId: `${instanceId}__${paramId}`, kind, label: paramLabel(def.label),
        min: def.min, max: def.max, defaultValue: def.default, step: def.step, unit: def.units || '',
        bipolar: Boolean(!def.choices?.length && Number(def.min) < 0 && Math.abs(Number(def.min) + Number(def.max)) < 1e-6),
        compact: true, ...(choices ? { choices } : {}),
        toNorm: (v) => toNorm(def, v), toRaw: (n) => fromNorm(def, n),
        format: (v) => formatParamValue(def, v, choiceLabel),
    };
    if (kind === 'toggle') {
        const mid = ((def.min ?? 0) + (def.max ?? 1)) * 0.5;
        spec.wireToEngine = (w) => (w >= 0.5 ? (def.max ?? 1) : (def.min ?? 0));
        spec.engineToWire = (ev) => (Number(ev) >= mid ? 1 : 0);
    }
    return spec;
}

const createInstanceSession = ({ spec, instance, onParamChange, getLocale }) => {
    const prev = sessionsByInstance.get(instance.instanceId);
    const scope = new UnitBindingScope();
    const activeGestures = new Set();
    let suppressSync = false;
    const getVal = (k) => {
        const def = spec.params?.[k];
        return instance.params?.[k] ?? def?.default ?? 0;
    };
    const bridge = {
        getParam: getVal,
        getState: () => {
            const st = {};
            for (const [k, def] of Object.entries(spec.params || {})) st[k] = instance.params?.[k] ?? def?.default ?? 0;
            return st;
        },
        beginGesture: (k) => { activeGestures.add(k); onParamChange?.(k, getVal(k), { phase: 'start' }); },
        endGesture: (k) => { activeGestures.delete(k); onParamChange?.(k, getVal(k), { phase: 'end' }); },
        setParam: (k, v) => {
            const def = spec.params?.[k];
            const next = def ? clampVal(def, v) : v;
            const prevVal = getVal(k);
            if (instance.params) instance.params[k] = next;
            if (!suppressSync) {
                suppressSync = true;
                scope.setParamVisual(k, next);
                if (activeDrawerInstanceId === instance.instanceId && sharedDrawer?.isOpen?.()) sharedDrawer.sync();
                suppressSync = false;
            }
            if (next !== prevVal || activeGestures.has(k)) {
                onParamChange?.(k, next, { phase: activeGestures.has(k) ? 'change' : 'reset' });
            }
        },
    };
    const session = { instance, spec, scope, bridge, expandBtn: prev?.expandBtn || null, getLocale };
    sessionsByInstance.set(instance.instanceId, session);
    return session;
};

const attachInlineEdit = (cell, labelEl, def, paramId, bridge) => {
    labelEl.addEventListener('dblclick', (e) => {
        e.stopPropagation();
        if (cell.querySelector('.preview-ctrl__input')) return;
        const cur = Number(bridge.getParam(paramId));
        const box = el('input', 'preview-ctrl__input', { type: 'text', value: String(Number(cur.toFixed(4))) });
        labelEl.replaceWith(box);
        box.focus();
        box.select();
        let done = false;
        const finish = (apply) => {
            if (done) return;
            done = true;
            if (apply) {
                const parsed = Number(box.value.replace(',', '.'));
                if (Number.isFinite(parsed)) bridge.setParam(paramId, clampVal(def, parsed));
            }
            box.replaceWith(labelEl);
        };
        box.addEventListener('keydown', (ev) => {
            if (ev.key === 'Enter') { ev.preventDefault(); finish(true); }
            else if (ev.key === 'Escape') { ev.preventDefault(); finish(false); }
        });
        box.addEventListener('blur', () => finish(true));
    });
};

export function mountModularFaceplateControls({ controlsEl, spec, instance, basicEntries, macroByParam, handlers, labels = {} }) {
    const { onParamChange, onParamContextMenu, onTextParamChange } = handlers;
    const session = createInstanceSession({ spec, instance, onParamChange, getLocale: labels.getLocale });
    const { scope, bridge } = session;
    for (const [paramId, def] of basicEntries) {
        if (def.type === 'text') {
            controlsEl.append(buildTextControl(instance.instanceId, paramId, def, instance.textParams?.[paramId], onTextParamChange, labels));
            continue;
        }
        const kitSpec = moduleParamToKitSpec(instance.instanceId, paramId, def, labels);
        const mounted = mountKitSpecCell(controlsEl, scope, bridge, kitSpec, { unitId: 'modular_bay_faceplate', size: 'sm' });
        const cell = mounted?.cell;
        if (!cell) continue;
        cell.classList.add('preview-ctrl');
        cell.setAttribute('data-param-id', `${instance.instanceId}:${paramId}`);
        if (macroByParam?.[paramId] > 0) cell.setAttribute('data-macro-badge', `M${macroByParam[paramId]}`);
        const slot = cell.querySelector('.abd-kit-ctrl-slot');
        if (kitSpec.kind === 'segmented') {
            cell.classList.add('preview-ctrl--segmented');
            if (slot) {
                slot.classList.add('preview-ctrl__seg-slot');
                slot.dataset.count = String(kitSpec.choices?.length || 0);
                if (kitSpec.choices?.length && kitSpec.choices.every((c) => c.glyph)) slot.classList.add('is-glyphed-only');
                slot.querySelectorAll('.abd-segmented__segment').forEach((b, i) => { if (kitSpec.choices?.[i]?.label) b.title = kitSpec.choices[i].label; });
                slot.addEventListener('pointerdown', (e) => e.stopPropagation());
            }
            cell.querySelector('.abd-kit-label:not(.abd-kit-label--blank)')?.classList.add('preview-ctrl__label');
        } else if (kitSpec.kind === 'toggle') {
            cell.classList.add('preview-ctrl--toggle');
            slot?.classList.add('preview-ctrl__tog-slot');
            slot?.addEventListener('pointerdown', (e) => e.stopPropagation());
            cell.querySelector('.abd-toggle')?.classList.add('preview-ctrl__label');
        } else {
            const lbl = cell.querySelector('.abd-kit-label:not(.abd-kit-label--blank)');
            if (lbl) { lbl.classList.add('preview-ctrl__label'); attachInlineEdit(cell, lbl, def, paramId, bridge); }
        }
        cell._fromNorm = (n) => fromNorm(def, n);
        cell._syncUi = () => scope.setParamVisual(paramId, bridge.getParam(paramId));
        cell._syncExternal = (v) => {
            const next = clampVal(def, v);
            if (instance.params) instance.params[paramId] = next;
            scope.setParamVisual(paramId, next);
            if (activeDrawerInstanceId === instance.instanceId && sharedDrawer?.isOpen?.()) sharedDrawer.sync();
        };
        cell.addEventListener('contextmenu', (e) => { e.preventDefault(); e.stopPropagation(); onParamContextMenu?.(paramId, bridge.getParam(paramId), e); });
    }
    scope.sync(bridge.getState(), bridge);
    if (activeDrawerInstanceId === instance.instanceId && sharedDrawer?.isOpen?.()) sharedDrawer.sync();
    return session;
}

export function createModularExpandButton({ spec, instance, basicEntries, expandedEntries, labels = {} }) {
    const moduleName = labels.moduleName || ((s) => String(s?.metadata?.name ?? '').replace(/^ABD\s+/, ''));
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'abd-mod-drawer-btn';
    btn.title = 'Ajuste fino / Advanced';
    btn.setAttribute('aria-label', 'Ajuste fino / Advanced');
    const isCurrentlyOpen = Boolean(sharedDrawer?.isOpen?.() && activeDrawerInstanceId === instance.instanceId);
    updateExpandBtnState(btn, isCurrentlyOpen);
    const existing = sessionsByInstance.get(instance.instanceId);
    if (existing) existing.expandBtn = btn;
    btn.addEventListener('pointerdown', (e) => e.stopPropagation());
    btn.addEventListener('click', (e) => {
        e.preventDefault();
        e.stopPropagation();
        const drawer = ensureSharedDrawer(labels.getLocale);
        if (drawer.isOpen() && activeDrawerInstanceId === instance.instanceId) { drawer.close(); return; }
        const prevSession = sessionsByInstance.get(activeDrawerInstanceId);
        if (prevSession?.expandBtn && prevSession.expandBtn !== btn) updateExpandBtnState(prevSession.expandBtn, false);
        activeDrawerInstanceId = instance.instanceId;
        const curSession = sessionsByInstance.get(instance.instanceId);
        if (curSession) curSession.expandBtn = btn;
        const toSpecs = (entries) => entries.filter(([, d]) => d.type !== 'text').map(([pid, d]) => moduleParamToKitSpec(instance.instanceId, pid, d, labels));
        const title = moduleName(spec);
        drawer.openBlock({ id: spec.id, title, titleEs: title, basic: toSpecs(basicEntries), expanded: toSpecs(expandedEntries) });
        updateExpandBtnState(btn, true);
    });
    return btn;
}
