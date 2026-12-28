import { createUnitRackShell, createPortSocket } from '../PatchCables/index.js';
import { createModalDialog } from '../WebFrame/modalDialog.js';
import { toNorm, clampVal, fromNorm, formatParamValue, buildTextControl, buildKnobControl } from './autoFaceplateControls.js';
import { buildSegmentedControl, buildToggleControl } from './autoFaceplateDiscrete.js';
import { renderUiControls, buildPlateVars } from './uiFaceplate.js';
import { appendTelemetryWidget } from './uiWidgets.js';

const identity = (s) => String(s ?? '');

function buildParamControl(instance, paramId, def, macroByParam, handlers, labels) {
    const { onParamChange, onParamContextMenu, onTextParamChange } = handlers;
    const { paramLabel, choiceLabel } = labels;
    if (def.type === 'text') {
        return buildTextControl(instance.instanceId, paramId, def, instance.textParams?.[paramId], onTextParamChange, { paramLabel });
    }
    if (def.widget === 'segmented' && def.choices?.length >= 2) {
        return buildSegmentedControl(instance.instanceId, paramId, def, instance.params?.[paramId], macroByParam?.[paramId] || 0, onParamChange, onParamContextMenu, { paramLabel, choiceLabel });
    }
    if (def.widget === 'toggle') {
        return buildToggleControl(instance.instanceId, paramId, def, instance.params?.[paramId], macroByParam?.[paramId] || 0, onParamChange, onParamContextMenu, { paramLabel });
    }
    return buildKnobControl(instance.instanceId, paramId, def, instance.params?.[paramId], macroByParam?.[paramId] || 0, onParamChange, onParamContextMenu, { paramLabel });
}

export function renderModularChassis({
    spec,
    instance,
    macroByParam,
    labels = {},
    headerExtras = [],
    afterRenderStage = null,
    onParamChange,
    onParamContextMenu,
    onTextParamChange,
    onRemove,
}) {
    const paramLabel = labels.paramLabel || identity;
    const choiceLabel = labels.choiceLabel || identity;
    const portLabel = labels.portLabel || identity;
    const moduleName = labels.moduleName || ((s) => String(s?.metadata?.name ?? '').replace(/^ABD\s+/, ''));

    const hp = spec.metadata.rack.hp;
    const skin = instance.skin ?? spec.ui?.skin ?? spec.metadata.defaultSkin ?? 'inherit';
    const plateVars = buildPlateVars(spec.ui?.plate);
    const hasUi = Boolean(spec.ui?.controls?.length || spec.ui?.layout?.containers?.length);
    const entries = Object.entries(spec.params || {});
    const basicEntries = entries.filter(([, d]) => d?.tier !== 'expanded');
    const expandedEntries = entries.filter(([, d]) => d?.tier === 'expanded');
    const handlers = { onParamChange, onParamContextMenu, onTextParamChange };

    const extras = [...headerExtras];
    if (!hasUi && expandedEntries.length > 0) {
        const gearBtn = document.createElement('button');
        gearBtn.type = 'button';
        gearBtn.className = 'abd-mod-drawer-btn';
        gearBtn.textContent = '⚙';
        gearBtn.title = 'Ajuste fino / Advanced';
        gearBtn.setAttribute('aria-label', 'Ajuste fino / Advanced');
        gearBtn.addEventListener('pointerdown', (e) => e.stopPropagation());
        gearBtn.addEventListener('click', (e) => {
            e.preventDefault();
            e.stopPropagation();
            const grid = document.createElement('div');
            grid.className = 'abd-mod-drawer-grid';
            for (const [pid, def] of expandedEntries) {
                grid.append(buildParamControl(instance, pid, def, macroByParam, handlers, { paramLabel, choiceLabel }));
            }
            const dlg = createModalDialog({
                title: `${moduleName(spec)} — Ajuste fino`,
                size: 'sm',
                content: grid,
                onClose: () => dlg.destroy(),
            });
            dlg.open();
        });
        extras.unshift(gearBtn);
    }

    const { el: chassis, controls, jacks: jacksBay } = createUnitRackShell({
        instanceId: instance.instanceId,
        moduleId: spec.id,
        title: moduleName(spec),
        hp,
        skin,
        pinned: Boolean(instance.targetRow != null || instance.pinned),
        locked: Boolean(instance.locked),
        bypassed: Boolean(instance.bypassed),
        lockCustomSkin: Boolean(instance.lockCustomSkin),
        plateVars,
        screws: spec.ui?.plate?.screws ?? 4,
        screwStyle: spec.ui?.plate?.screwStyle || 'phillips',
        headerExtras: extras,
        onRemove: typeof onRemove === 'function' ? () => onRemove(instance) : null,
        customFaceplate: hasUi,
        mountJacks: false,
    });

    if (!hasUi) {
        appendTelemetryWidget(spec.id, controls);
        for (const [paramId, def] of basicEntries) {
            controls.append(buildParamControl(instance, paramId, def, macroByParam, handlers, { paramLabel, choiceLabel }));
        }
    }

    const customPorts = new Set((spec.ui?.controls || []).filter((c) => c.presentation?.component === 'port' && c.bindPort).map((c) => c.bindPort));
    for (const port of spec.ports) {
        if (customPorts.has(port.id)) continue;
        const active = instance.activeJacks?.has(`${instance.instanceId}.${port.id}`);
        const lbl = portLabel(port.label);
        const socket = createPortSocket({
            id: `${instance.instanceId}.${port.id}`,
            direction: port.direction,
            signal: port.type,
            label: lbl,
            title: `${lbl} (${port.direction.toUpperCase()} - ${port.type})`,
            active,
        });
        jacksBay.append(socket.el);
    }

    if (jacksBay.childElementCount) chassis.append(jacksBay);
    if (hasUi) {
        const stage = renderUiControls({
            spec,
            instance,
            macroByParam,
            onParamChange,
            onParamContextMenu,
            formatParamValue: (d, v) => formatParamValue(d, v, choiceLabel),
            toNorm,
            fromNorm,
            clampVal,
            paramLabel,
            portLabel,
        });
        afterRenderStage?.(stage);
        chassis.append(stage);
    }
    return chassis;
}
