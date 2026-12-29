// @vitest-environment jsdom
import { describe, expect, it } from 'vitest';
import { PatchCableManager } from '../Components/PatchCables/index.js';
import { mountUnitKitV3Surface } from '../Components/UnitKit/unitKitV3Contract.js';
import { resolveSuprablockPortsLayout, SUPRABLOCK_SHARED_PORTS_MAX } from '../Components/UnitKit/unitKitSuprablock.js';

const mkPort = (port, direction, signal = 'audio') => ({
  port, label: port.toUpperCase(), direction, signal, exposeIn: ['synth'],
});

describe('UnitKit v3 Suprablock hybrid I/O policy', () => {
  it('selects shared-strip up to 6 exposed ports and per-tab above 6 or on override', () => {
    expect(SUPRABLOCK_SHARED_PORTS_MAX).toBe(6);
    expect(resolveSuprablockPortsLayout({}, 4)).toBe('shared-strip');
    expect(resolveSuprablockPortsLayout({}, 6)).toBe('shared-strip');
    expect(resolveSuprablockPortsLayout({}, 7)).toBe('per-tab');
    expect(resolveSuprablockPortsLayout({ portsLayout: 'per-tab' }, 2)).toBe('per-tab');
    expect(resolveSuprablockPortsLayout({ portsLayout: 'shared-strip' }, 10)).toBe('shared-strip');
  });

  it('uses shared-strip in tabs mode when <= 6 exposed ports and switches active highlight', () => {
    const host = document.createElement('div');
    let tabEvents = 0;
    host.addEventListener('abd-suprablock-tab-change', () => { tabEvents++; });
    const surface = mountUnitKitV3Surface(host, null, null, {
      suprablocks: [{ id: 'oscs', title: 'OSCILLATORS', mode: 'tabs', blocks: ['osc1', 'osc2'] }],
      blocks: [
        { id: 'osc1', order: 1, title: 'OSC 1', basic: [], ports: [mkPort('osc1_out', 'out')] },
        { id: 'osc2', order: 2, title: 'OSC 2', basic: [], ports: [mkPort('osc2_out', 'out'), mkPort('ring_in', 'in')] },
      ],
    }, { hostTarget: 'synth', patchInstanceId: 'sys1m' });

    const sb = host.querySelector('.abd-kit-card[data-suprablock="oscs"]');
    expect(sb).toBeTruthy();
    expect(sb.querySelectorAll('.abd-kit-card').length).toBe(0);
    expect(sb.querySelectorAll('.abd-kit-block-instances .abd-kit-inst-btn').length).toBe(2);
    expect(sb.dataset.portsLayout).toBe('shared-strip');
    expect(sb.querySelectorAll('.abd-kit-suprablock-ports .preview-port').length).toBe(3);
    expect(sb.querySelectorAll('.abd-kit-inst-pane .abd-kit-block-ports').length).toBe(0);

    const osc2Tab = sb.querySelector('.abd-kit-inst-btn[data-suprablock-tab="osc2"]');
    osc2Tab.click();
    expect(tabEvents).toBeGreaterThanOrEqual(1);
    expect(sb.querySelector('[data-owner-block="osc2"]')?.dataset.portActive).toBe('true');
    expect(sb.querySelector('[data-owner-block="osc1"]')?.dataset.portActive).toBe('false');
    surface.destroy();
  });

  it('anchors hidden tab cables as ghost paths onto the tab button in per-tab mode', () => {
    const host = document.createElement('div');
    document.body.appendChild(host);
    const surface = mountUnitKitV3Surface(host, null, null, {
      suprablocks: [{ id: 'oscs', title: 'OSCS', mode: 'tabs', portsLayout: 'per-tab', blocks: ['osc1', 'osc2'] }],
      blocks: [
        { id: 'osc1', order: 1, title: 'OSC 1', basic: [], ports: [mkPort('osc1_out', 'out')] },
        { id: 'osc2', order: 2, title: 'OSC 2', basic: [], ports: [mkPort('ring_in', 'in')] },
      ],
    }, { hostTarget: 'synth', patchInstanceId: 'sys1m' });

    const sb = host.querySelector('.abd-kit-card[data-suprablock="oscs"]');
    expect(sb?.querySelectorAll('.abd-kit-inst-pane .abd-kit-block-ports').length).toBe(2);
    const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
    host.appendChild(svg);
    const mgr = new PatchCableManager({ svg, rackWrap: host });
    mgr.addCable('sys1m', 'osc1_out', 'sys1m', 'ring_in', null, false);
    mgr.render();

    const ghostPath = svg.querySelector('.cable-path--ghost');
    expect(ghostPath).toBeTruthy();
    expect(host.querySelector('.abd-kit-inst-btn[data-suprablock-tab="osc2"]')?.dataset.hasCables).toBe('true');
    expect(host.querySelector('.abd-kit-inst-btn[data-suprablock-tab="osc1"]')?.dataset.hasCables).toBeUndefined();

    surface.destroy();
    host.remove();
  });
});
