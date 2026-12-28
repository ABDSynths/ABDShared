import { Segmented } from '../segmented.js';
import { Toggle } from '../toggle.js';
import { resolveWaveformGlyph } from '../waveforms.js';
import { el, fromNorm } from './autoFaceplateControls.js';

const identity = (s) => String(s ?? '');

const findChoiceIndex = (choices, value) => {
    const target = Math.round(Number(value));
    const exact = choices.findIndex((c) => Math.round(Number(c.value)) === target);
    return exact >= 0 ? exact : 0;
};

export const buildSegmentedControl = (instanceId, paramId, def, initialVal, macroIndex, onParamChange, onParamContextMenu, labels = {}) => {
    const paramLabel = labels.paramLabel || identity;
    const choiceLabel = labels.choiceLabel || identity;
    let current = initialVal ?? def.default;
    const choices = def.choices || [];
    const ctrl = el('div', 'preview-ctrl preview-ctrl--segmented', {
        'data-param-id': `${instanceId}:${paramId}`,
        ...(macroIndex > 0 ? { 'data-macro-badge': `M${macroIndex}` } : {}),
    });
    const label = el('span', 'preview-ctrl__label');
    label.textContent = paramLabel(def.label);
    const slot = el('div', 'preview-ctrl__seg-slot');
    const options = choices.map((c) => ({
        label: choiceLabel(c.label),
        glyph: resolveWaveformGlyph(c.label),
    }));
    slot.dataset.count = String(options.length);
    const allGlyphed = options.length > 0 && options.every((o) => o.glyph !== '');
    if (allGlyphed) slot.classList.add('is-glyphed-only');

    const seg = new Segmented(slot, {
        options,
        value: findChoiceIndex(choices, current),
        onChange: (idx) => {
            const nextVal = choices[idx]?.value ?? idx;
            if (nextVal !== current) {
                current = nextVal;
                onParamChange?.(paramId, current, { phase: 'reset' });
            }
        },
    });
    slot.querySelectorAll('.abd-segmented__segment').forEach((btn, idx) => {
        if (options[idx]?.label) btn.title = options[idx].label;
    });
    slot.addEventListener('pointerdown', (e) => e.stopPropagation());
    slot.addEventListener('contextmenu', (e) => {
        e.preventDefault();
        e.stopPropagation();
        onParamContextMenu?.(paramId, current, e);
    });

    ctrl._fromNorm = (n) => fromNorm(def, n);
    ctrl._syncUi = () => {};
    ctrl._syncExternal = (v) => {
        current = v;
        seg.setValue(findChoiceIndex(choices, v));
    };
    ctrl.append(label, slot);
    return ctrl;
};

export const buildToggleControl = (instanceId, paramId, def, initialVal, macroIndex, onParamChange, onParamContextMenu, labels = {}) => {
    const paramLabel = labels.paramLabel || identity;
    let current = initialVal ?? def.default;
    const ctrl = el('div', 'preview-ctrl preview-ctrl--toggle', {
        'data-param-id': `${instanceId}:${paramId}`,
        ...(macroIndex > 0 ? { 'data-macro-badge': `M${macroIndex}` } : {}),
    });
    const slot = el('div', 'preview-ctrl__tog-slot');
    const tog = new Toggle(slot, {
        label: paramLabel(def.label),
        value: Boolean(Number(current) >= 0.5),
        onChange: (on) => {
            current = on ? (def.max ?? 1) : (def.min ?? 0);
            onParamChange?.(paramId, current, { phase: 'reset' });
        },
    });
    slot.addEventListener('pointerdown', (e) => e.stopPropagation());
    slot.addEventListener('contextmenu', (e) => {
        e.preventDefault();
        e.stopPropagation();
        onParamContextMenu?.(paramId, current, e);
    });

    ctrl._fromNorm = (n) => fromNorm(def, n);
    ctrl._syncUi = () => {};
    ctrl._syncExternal = (v) => {
        current = v;
        tog.setValue(Boolean(Number(v) >= 0.5));
    };
    ctrl.append(slot);
    return ctrl;
};
