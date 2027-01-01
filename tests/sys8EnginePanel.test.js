// @vitest-environment jsdom
import { describe, expect, it, vi } from 'vitest';
import {
  getEngineFactoryPresets,
  getEnginePanelFactory,
  mountEnginePanel,
  SYS8_BLOCK_ROWS,
  SYS8_FACTORY_PRESETS,
  SYS8_PARAM_SPECS,
} from '../Components/SynthEngines/index.js';

describe('Sys8EnginePanel', () => {
  it('registers sys8_synth and mounts 14 sections in UnitEngineShell', () => {
    expect(typeof getEnginePanelFactory('sys8_synth')).toBe('function');
    expect(getEngineFactoryPresets('sys8_synth')).toEqual(SYS8_FACTORY_PRESETS);
    expect(SYS8_PARAM_SPECS.length).toBe(189);

    const state = Object.fromEntries(SYS8_PARAM_SPECS.map((p) => [p.id, p.default]));
    const setParam = vi.fn((k, v) => { state[k] = v; });
    const bridge = {
      getDescriptor: () => ({ typeId: 'sys8_synth', displayName: 'Roland SYSTEM-8' }),
      getState: () => ({ ...state }),
      setParam,
      getFactoryPresets: () => SYS8_FACTORY_PRESETS,
      loadFactoryPreset: vi.fn(),
    };

    const host = document.createElement('div');
    const panel = mountEnginePanel(host, bridge, { locale: 'es' });
    expect(panel).toBeTruthy();
    const sections = SYS8_BLOCK_ROWS.flatMap((r) => r.sections);
    expect(sections.length).toBe(14);
    expect(host.querySelectorAll('.sys8-blocks-grid').length).toBe(4);
    panel.destroy();
  });
});
