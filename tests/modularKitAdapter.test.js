// @vitest-environment jsdom
import { describe, expect, it, vi } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';
import { renderModularChassis } from '../Components/ModularBay/renderModularChassis.js';

// Fuente real: ABDModular (ajabadia/ABDAXModular) como repo hermano. Si ABDShared se
// clona aislado (job web de tests.yml), se usa este espejo minimo de sys1m_lfo.
const SYS1M_LFO_FALLBACK = {
  schemaVersion: '1.0',
  id: 'sys1m_lfo',
  metadata: { name: 'SYS-1m LFO', family: 'lfo', version: '1.0.0', defaultSkin: 'industrial', rack: { hp: 10 } },
  params: {
    rate: { label: 'Rate', min: 0, max: 1, default: 0.35, step: 0.01, units: '' },
    fade: { label: 'Fade', min: 0, max: 1, default: 0, step: 0.01, units: '' },
    wave: {
      label: 'Wave', min: 0, max: 5, default: 0, step: 1, widget: 'segmented',
      choices: ['SINE', 'TRI', 'SAW', 'SQR', 'S&H', 'CHAOS'].map((label, value) => ({ label, value })),
    },
    key_trig: {
      label: 'Key Trig', min: 0, max: 1, default: 0, step: 1, widget: 'toggle', tier: 'expanded',
      choices: [{ label: 'Off', value: 0 }, { label: 'On', value: 1 }],
    },
    bipolar: { label: 'Bipolar', min: 0, max: 1, default: 1, step: 1, widget: 'toggle', tier: 'expanded', units: '' },
  },
  ports: [
    { id: 'rate_cv', label: 'RATE CV', direction: 'in', type: 'cv' },
    { id: 'sync_in', label: 'SYNC IN', direction: 'in', type: 'gate' },
    { id: 'out', label: 'OUT', direction: 'out', type: 'cv' },
  ],
  telemetry: [],
  export: { profile: 'desktop_only' },
};
const sys1mLfoPath = path.resolve(process.cwd(), '../ABDModular/specs/modules/sys1m_lfo.module.json');
const sys1mLfoSpec = fs.existsSync(sys1mLfoPath)
  ? JSON.parse(fs.readFileSync(sys1mLfoPath, 'utf8'))
  : SYS1M_LFO_FALLBACK;

describe('ModularBay + UnitKit integration (renderModularChassis)', () => {
  it('renders UnitKit knobs/segmented controls, preserves DOM contracts, and syncs createBlockDrawer', () => {
    const changes = [];
    const instance = {
      instanceId: 'lfo_1',
      moduleId: 'sys1m_lfo',
      params: { rate: 0.35, fade: 0.2, wave: 0, key_trig: 0, bipolar: 1 },
    };
    const chassis = renderModularChassis({
      spec: sys1mLfoSpec,
      instance,
      macroByParam: { rate: 1 },
      onParamChange: (pid, val, meta) => changes.push({ pid, val, phase: meta?.phase }),
    });
    document.body.appendChild(chassis);

    const rateCtrl = chassis.querySelector('.preview-ctrl[data-param-id="lfo_1:rate"]');
    expect(rateCtrl).toBeTruthy();
    expect(rateCtrl.classList.contains('abd-kit-cell')).toBe(true);
    expect(rateCtrl.getAttribute('data-macro-badge')).toBe('M1');
    expect(rateCtrl.querySelector('.abd-knob')).toBeTruthy();
    expect(rateCtrl.querySelector('.preview-ctrl__label')?.textContent).toBe('Rate');
    expect(typeof rateCtrl._fromNorm).toBe('function');
    expect(typeof rateCtrl._syncExternal).toBe('function');
    expect(typeof rateCtrl._syncUi).toBe('function');

    const waveCtrl = chassis.querySelector('.preview-ctrl[data-param-id="lfo_1:wave"]');
    expect(waveCtrl?.querySelectorAll('.abd-segmented__segment').length).toBe(6);

    const expandBtn = chassis.querySelector('.abd-mod-drawer-btn');
    expect(expandBtn).toBeTruthy();
    expect(expandBtn.dataset.iconState).toBe('closed');
    expect(expandBtn.querySelector('svg')).toBeTruthy();

    expandBtn.click();
    const drawerEl = document.querySelector('#abd-modular-block-drawer');
    expect(drawerEl?.classList.contains('drawer--open')).toBe(true);
    expect(expandBtn.dataset.iconState).toBe('open');
    expect(drawerEl.querySelector('[data-drawer-section="primary"] .abd-kit-val')).toBeTruthy();
    expect(drawerEl.querySelector('[data-drawer-section="expanded"] [data-param-id="bipolar"]')).toBeTruthy();

    rateCtrl._syncExternal(0.75);
    expect(instance.params.rate).toBeCloseTo(0.75, 3);
    expect(drawerEl.querySelector('[data-drawer-section="primary"] [data-param-id="rate"] .abd-kit-val')?.textContent).toContain('0.75');

    const trigToggle = drawerEl.querySelector('[data-drawer-section="expanded"] [data-param-id="key_trig"] .abd-toggle');
    trigToggle?.click();
    expect(instance.params.key_trig).toBe(1);
    expect(changes.some((c) => c.pid === 'key_trig' && c.val === 1)).toBe(true);

    expandBtn.click();
    expect(drawerEl?.classList.contains('drawer--open')).toBe(false);
    expect(expandBtn.dataset.iconState).toBe('closed');
    chassis.remove();
  });

  it('keeps custom spec.ui modules on uiFaceplate without block drawer button', () => {
    const onChange = vi.fn();
    const customSpec = {
      id: 'custom_test',
      metadata: { name: 'Custom Test', rack: { hp: 8 } },
      params: { level: { label: 'Level', min: 0, max: 1, default: 0.5 } },
      ports: [],
      ui: {
        controls: [{ id: 'lvl', bind: 'level', pos: { x: 10, y: 10 }, presentation: { component: 'knob' } }],
      },
    };
    const chassis = renderModularChassis({
      spec: customSpec,
      instance: { instanceId: 'c_1', moduleId: 'custom_test', params: { level: 0.5 } },
      onParamChange: onChange,
    });
    expect(chassis.querySelector('.ui-faceplate-stage')).toBeTruthy();
    expect(chassis.querySelector('.abd-mod-drawer-btn')).toBeNull();
  });
});
