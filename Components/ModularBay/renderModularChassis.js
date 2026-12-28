import { createUnitRackShell, createPortSocket } from '../PatchCables/index.js';
import { toNorm, fromNorm, clampVal, formatParamValue } from './autoFaceplateControls.js';
import { mountModularFaceplateControls, createModularExpandButton } from './modularKitAdapter.js';
import { renderUiControls, buildPlateVars } from './uiFaceplate.js';
import { appendTelemetryWidget } from './uiWidgets.js';

const identity = (s) => String(s ?? '');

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
        extras.unshift(createModularExpandButton({
            spec,
            instance,
            basicEntries,
            expandedEntries,
            labels: { ...labels, moduleName, paramLabel, choiceLabel },
        }));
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
        mountModularFaceplateControls({
            controlsEl: controls,
            spec,
            instance,
            basicEntries,
            macroByParam,
            handlers,
            labels: { ...labels, paramLabel, choiceLabel },
        });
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
