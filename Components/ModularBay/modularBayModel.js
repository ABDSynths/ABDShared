/**
 * ABDShared — Components/ModularBay/modularBayModel.js
 * Fixed boundary bus definition & state normalization for the 8-slot ModularBay.
 * Strictly < 110 lines.
 */

export const MODULAR_BAY_MAX_SLOTS = 8;

export const MODULAR_BAY_BOUNDARY_PORTS = Object.freeze([
    { id: 'audio_l', label: 'AUD L', direction: 'out', signal: 'audio' },
    { id: 'audio_r', label: 'AUD R', direction: 'out', signal: 'audio' },
    { id: 'ext_in', label: 'EXT IN', direction: 'out', signal: 'audio' },
    { id: 'v_oct', label: 'V/OCT', direction: 'out', signal: 'cv' },
    { id: 'gate', label: 'GATE', direction: 'out', signal: 'gate' },
    { id: 'vel', label: 'VEL', direction: 'out', signal: 'cv' },
    { id: 'mod', label: 'MOD', direction: 'out', signal: 'cv' },
    { id: 'cv_1', label: 'CV 1', direction: 'out', signal: 'cv' },
    { id: 'cv_2', label: 'CV 2', direction: 'out', signal: 'cv' },
    { id: 'cv_3', label: 'CV 3', direction: 'out', signal: 'cv' },
    { id: 'cv_4', label: 'CV 4', direction: 'out', signal: 'cv' },
    { id: 'ret_l', label: 'RET L', direction: 'in', signal: 'audio' },
    { id: 'ret_r', label: 'RET R', direction: 'in', signal: 'audio' },
    { id: 'cv_out_1', label: 'OUT 1', direction: 'in', signal: 'cv' },
    { id: 'cv_out_2', label: 'OUT 2', direction: 'in', signal: 'cv' },
    { id: 'cv_out_3', label: 'OUT 3', direction: 'in', signal: 'cv' },
    { id: 'cv_out_4', label: 'OUT 4', direction: 'in', signal: 'cv' },
]);

export function normalizeModularBayState(raw, maxSlots = MODULAR_BAY_MAX_SLOTS) {
    const cap = Math.max(1, Math.min(MODULAR_BAY_MAX_SLOTS, Number(maxSlots) || MODULAR_BAY_MAX_SLOTS));
    const src = raw && typeof raw === 'object' ? raw : {};
    const slotMap = new Map();
    for (const s of Array.isArray(src.slots) ? src.slots : []) {
        const idx = Number(s?.slot);
        if (Number.isInteger(idx) && idx >= 0 && idx < cap) {
            slotMap.set(idx, {
                slot: idx,
                moduleId: typeof s.moduleId === 'string' && s.moduleId.trim() ? s.moduleId.trim() : null,
                locked: Boolean(s.locked),
                params: s.params && typeof s.params === 'object' ? { ...s.params } : {},
            });
        }
    }
    const slots = Array.from({ length: cap }, (_, i) => slotMap.get(i) || { slot: i, moduleId: null, locked: false, params: {} });
    const cables = (Array.isArray(src.cables) ? src.cables : [])
        .filter((c) => typeof c?.from === 'string' && typeof c?.to === 'string' && c.from.includes('.') && c.to.includes('.'))
        .map((c) => ({ from: c.from, to: c.to }));

    return {
        collapsed: src.collapsed !== undefined ? Boolean(src.collapsed) : true,
        bypassed: Boolean(src.bypassed),
        slots,
        cables,
    };
}

export function isBoundaryCable(cable, boundaryInstanceId = 'bay') {
    const fromInst = String(cable?.from || '').split('.')[0];
    const toInst = String(cable?.to || '').split('.')[0];
    return fromInst === boundaryInstanceId || toInst === boundaryInstanceId;
}

export function collectModularBayMatrixPorts(slots, specById, boundaryInstanceId = 'bay') {
    const outPorts = [];
    const inPorts = [];
    for (const bp of MODULAR_BAY_BOUNDARY_PORTS) {
        const item = { id: `${boundaryInstanceId}.${bp.id}`, port: bp.id, signal: bp.signal, label: `BUS · ${bp.label}` };
        (bp.direction === 'out' ? outPorts : inPorts).push(item);
    }
    for (const s of slots) {
        if (!s.moduleId) continue;
        const spec = specById.get(s.moduleId);
        if (!spec) continue;
        const inst = `slot_${s.slot}`;
        const name = spec.metadata?.name || s.moduleId;
        for (const p of spec.ports || []) {
            const item = { id: `${inst}.${p.id}`, port: p.id, signal: p.type || 'audio', label: `${name} [${s.slot + 1}] · ${p.label || p.id}` };
            (p.direction === 'out' ? outPorts : inPorts).push(item);
        }
    }
    return { outPorts, inPorts };
}
