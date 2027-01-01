// @vitest-environment jsdom
import { describe, expect, it, vi } from 'vitest';
import {
  MATRIX6K_FACTORY_PRESETS,
  MATRIX6K_PARAM_SPECS,
  MATRIX6K_SUPRABLOCKS,
  createMatrix6kEnginePanel,
} from '../Components/SynthEngines/index.js';

describe('Matrix6kEnginePanel (Dual-Host)', () => {
  it('mounts 136 parameters, suprablocks, and 10-slot modulation matrix', () => {
    expect(MATRIX6K_PARAM_SPECS).toHaveLength(136);
    expect(MATRIX6K_SUPRABLOCKS).toHaveLength(4);
    const container = document.createElement('div');
    const state = Object.fromEntries(MATRIX6K_PARAM_SPECS.map((sp) => [sp.key, sp.defaultValue]));
    const bridge = {
      getState: () => ({ ...state }),
      getParam: (k) => state[k],
      setParam: vi.fn((k, v) => { state[k] = v; }),
      listFactoryPresets: () => MATRIX6K_FACTORY_PRESETS,
      loadFactoryPreset: vi.fn(),
      onStateChange: () => () => {},
    };
    const panel = createMatrix6kEnginePanel(container, bridge, { locale: 'en' });
    expect(container.querySelector('.matrix6k-faceplate')).not.toBeNull();
    expect(container.querySelectorAll('.preview-port, .abd-kit-block-ports')).toHaveLength(0);
    expect(container.querySelector('[data-param-id="master_volume"]')).toBeNull();
    expect(container.querySelector('[data-param-id="master_pan"]')).toBeNull();
    expect(container.querySelector('[data-param-id="porta_rate"]')).not.toBeNull();
    const fixedTabs = [...container.querySelectorAll('[data-suprablock="fixedMods"] .abd-kit-inst-btn')].map((b) => b.textContent);
    expect(fixedTabs).toEqual(['OSC / VCF', 'ENV / LFO']);
    expect(container.querySelector('.mod-matrix')).not.toBeNull();
    expect(container.querySelectorAll('.mod-matrix__row')).toHaveLength(10);
    panel.destroy();
  });
});
