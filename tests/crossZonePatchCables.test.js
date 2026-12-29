// @vitest-environment jsdom
import { describe, expect, it } from 'vitest';
import { createModularBayBar } from '../Components/ModularBay/modularBayBar.js';
import { mountBlockPortsStrip, mountFaceplatePatchOverlay } from '../Components/UnitKit/unitKitPatchOverlay.js';

describe('Cross-zone patch cables (synth blocks <-> ModularBay)', () => {
  it('allows patching and persisting cables between synth blocks and ModularBay slots/bus', () => {
    const stage = document.createElement('div');
    const faceplate = document.createElement('div');
    const bayHost = document.createElement('div');
    stage.append(faceplate, bayHost);
    document.body.appendChild(stage);

    const outPorts = [{ port: 'osc1_out', idx: 1, label: 'OSC 1 OUT', signal: 'audio', direction: 'out', exposeIn: ['synth'] }];
    const inPorts = [{ port: 'filter_env_in', paramKey: 'jack_filter_env_in', label: 'FLT ENV IN', signal: 'cv', direction: 'in', exposeIn: ['synth'] }];
    mountBlockPortsStrip(faceplate, [...outPorts, ...inPorts], 'sys1m', 'synth');

    const params = { jack_filter_env_in: 0, voice_mode: 0 };
    const bridge = {
      getParam: (k) => params[k] ?? 0,
      setParam: (k, v) => { params[k] = v; },
      getState: () => ({ ...params }),
    };

    const overlay = mountFaceplatePatchOverlay(faceplate, bridge, {
      instanceId: 'sys1m', outPorts, inPorts, overlayHostEl: stage,
    });
    const bay = createModularBayBar({
      unitId: 'abdrsys1m',
      availableSpecs: [{
        id: 'wavefolder',
        metadata: { name: 'Wavefolder', rack: { hp: 8 } },
        params: [],
        ports: [
          { id: 'in', direction: 'in', type: 'audio', label: 'IN' },
          { id: 'out', direction: 'out', type: 'audio', label: 'OUT' },
        ],
      }],
      initialState: { collapsed: false, slots: [{ slot: 0, moduleId: 'wavefolder', params: {} }], cables: [] },
    });
    bay.mount(bayHost);
    bay.bindPatchManager(overlay.mgr, { synthPorts: overlay.getPorts() });

    overlay.mgr.createCable('sys1m.osc1_out', 'slot_0.in');
    overlay.mgr.createCable('slot_0.out', 'bay.ret_l');
    overlay.syncFromBridge();

    const bayCables = bay.getState().cables;
    expect(bayCables).toEqual([
      { from: 'sys1m.osc1_out', to: 'slot_0.in' },
      { from: 'slot_0.out', to: 'bay.ret_l' },
    ]);
    expect(overlay.mgr.getCableCount()).toBe(2);

    bay.destroy();
    overlay.destroy();
    stage.remove();
  });

  it('anchors cables via DOM pointerdown -> pointermove -> pointerup across zones after bindPatchManager', () => {
    const stage = document.createElement('div');
    const faceplate = document.createElement('div');
    const bayHost = document.createElement('div');
    stage.append(faceplate, bayHost);
    document.body.appendChild(stage);

    const outPorts = [{ port: 'osc1_out', idx: 1, label: 'OSC 1 OUT', signal: 'audio', direction: 'out', exposeIn: ['synth'] }];
    mountBlockPortsStrip(faceplate, outPorts, 'sys1m', 'synth');
    const bridge = { getParam: () => 0, setParam: () => {}, getState: () => ({}) };
    const overlay = mountFaceplatePatchOverlay(faceplate, bridge, { instanceId: 'sys1m', outPorts, inPorts: [], overlayHostEl: stage });
    const bay = createModularBayBar({
      unitId: 'abdrsys1m',
      availableSpecs: [{ id: 'wf', metadata: { name: 'WF', rack: { hp: 8 } }, params: [], ports: [{ id: 'in', direction: 'in', type: 'audio', label: 'IN' }] }],
      initialState: { collapsed: false, slots: [{ slot: 0, moduleId: 'wf', params: {} }], cables: [] },
    });
    bay.mount(bayHost);
    bay.bindPatchManager(overlay.mgr, { synthPorts: overlay.getPorts() });

    const outJack = faceplate.querySelector('[data-jack-id="sys1m.osc1_out"]');
    const inLabel = bayHost.querySelector('[data-jack-id="slot_0.in"]')?.parentElement?.querySelector('.mod-port-label');
    expect(outJack).toBeTruthy();
    expect(inLabel).toBeTruthy();

    outJack.dispatchEvent(new MouseEvent('pointerdown', { bubbles: true, clientX: 10, clientY: 10 }));
    stage.dispatchEvent(new MouseEvent('pointermove', { bubbles: true, clientX: 80, clientY: 120 }));
    inLabel.dispatchEvent(new MouseEvent('pointerup', { bubbles: true, clientX: 80, clientY: 120 }));

    expect(bay.getState().cables).toEqual([{ from: 'sys1m.osc1_out', to: 'slot_0.in' }]);

    bay.destroy();
    overlay.destroy();
    stage.remove();
  });
});
