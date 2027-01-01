/**
 * ABDShared — Components/SynthEngines/Sys8/Sys8EnginePanel.js
 * Canonical UnitKit v3 Dual-Host panel for Roland SYSTEM-8 (sys8_synth).
 * Strictly < 175 lines. 0 #hex/rgb literals.
 */

import { UnitEngineShell, mountKitBlockGroup, mountKitVoiceLeds } from '../../UnitKit/index.js';
import { registerEngineDefinition } from '../enginePanelRegistry.js';
import { SYS8_BLOCK_ROWS, SYS8_SUPRABLOCKS } from './sys8Blocks.js';
import { SYS8_FACTORY_PRESETS, SYS8_MANIFEST, SYS8_PARAM_SPECS } from './sys8ParamSpecs.js';

export { SYS8_MANIFEST };

export class Sys8EnginePanel {
  constructor(container, bridge, options = {}) {
    this.rawBridge = bridge;
    this.bridge = bridge;
    this.engineTypeId = 'sys8_synth';
    this.locale = options.locale === 'en' ? 'en' : 'es';
    this.blockGroups = [];
    this.compareSnapshot = null;

    this.auxRoot = document.createElement('div');
    this.auxRoot.className = 'sys8-aux-actions';

    this.rndBtn = document.createElement('button');
    this.rndBtn.type = 'button';
    this.rndBtn.className = 'abd-engine-btn';
    this.rndBtn.dataset.el = 'rnd-patch-btn';

    this.compareBtn = document.createElement('button');
    this.compareBtn.type = 'button';
    this.compareBtn.className = 'abd-engine-btn';
    this.compareBtn.dataset.el = 'compare-btn';

    const voiceLedsHost = document.createElement('div');
    voiceLedsHost.className = 'sys8-voice-leds';
    this.voiceLedsApi = mountKitVoiceLeds(voiceLedsHost, { count: 8, label: 'V' });
    this._syncLabels();

    this.rndBtn.addEventListener('click', () => {
      for (const sp of SYS8_PARAM_SPECS) {
        if (sp.group === 'System' || sp.group === 'Performance' || sp.group === 'Part Edit') continue;
        if (sp.id === 'amp_level' || sp.id === 'output_gain' || sp.id === 'transpose' || sp.id === 'master_tune') continue;
        if (sp.type === 'boolean') this.bridge.setParam(sp.id, Math.random() > 0.5 ? 1 : 0);
        else if (sp.type === 'choice' || sp.type === 'integer') {
          this.bridge.setParam(sp.id, Math.round(sp.min + Math.random() * (sp.max - sp.min)));
        } else {
          this.bridge.setParam(sp.id, Number((sp.min + Math.random() * (sp.max - sp.min)).toFixed(3)));
        }
      }
      this.shell.syncFromBridge();
    });

    this.compareBtn.addEventListener('click', () => {
      const current = this.bridge.getState();
      if (!this.compareSnapshot) {
        this.compareSnapshot = current;
        this.bridge.loadFactoryPreset?.(0);
      } else {
        const restore = this.compareSnapshot;
        this.compareSnapshot = null;
        for (const [k, v] of Object.entries(restore)) this.bridge.setParam(k, v);
      }
      this._syncLabels();
      this.shell.syncFromBridge();
    });

    this.shell = new UnitEngineShell(container, this.bridge, {
      unitId: options.unitId || 'sys8_synth',
      engineTypeId: 'sys8_synth',
      rawBridge: this.rawBridge,
      locale: this.locale,
      showHeaderBar: options.showHeaderBar,
      showTabBar: options.showTabBar,
      ...(options.skin ? { skin: options.skin } : {}),
      panelClass: 'sys8-panel',
      browseTabLabel: options.browseTabLabel || 'Presets / Banks',
      browseTabLabelEs: options.browseTabLabelEs || 'Presets / Bancos',
      brand: options.brand,
      defaultPresetName: SYS8_MANIFEST.defaultPresetName,
      defaultCategoryId: SYS8_MANIFEST.defaultCategoryId,
      onBrowserChange: options.onBrowserChange,
      onBuild: (s) => this._buildFaceplate(s, options),
      onSync: (st) => {
        for (const g of this.blockGroups) g.evaluateConditions(st);
        const mask = st?.gate ? 255 : 0;
        this.voiceLedsApi?.setMask?.(mask);
      },
      onLocaleChange: (loc) => {
        this.locale = loc === 'en' ? 'en' : 'es';
        this._syncLabels();
        for (const g of this.blockGroups) g.setLocale?.(this.locale);
      },
    });
    if (this.shell.auxEl) {
      this.auxRoot.append(this.rndBtn, this.compareBtn, voiceLedsHost);
      this.shell.auxEl.appendChild(this.auxRoot);
    }
    this.el = this.shell.el;
    this.shell.syncFromBridge();
  }

  _syncLabels() {
    const en = this.locale === 'en';
    this.rndBtn.textContent = en ? 'Random' : 'Aleatorio';
    this.compareBtn.textContent = this.compareSnapshot ? 'Orig A/B' : 'A/B';
  }

  _buildFaceplate(shell, options) {
    const pane = shell.getPane('synth');
    if (!pane) return;
    const faceplate = document.createElement('section');
    faceplate.className = 'sys8-faceplate';
    for (const row of SYS8_BLOCK_ROWS) {
      const grid = document.createElement('div');
      grid.className = 'abd-kit-grid abd-kit-grid--blocks sys8-blocks-grid';
      grid.dataset.row = row.row;
      faceplate.appendChild(grid);
      const grp = mountKitBlockGroup(grid, shell.scope, this.bridge, row.sections, {
        unitId: options.unitId || 'sys8_synth',
        hostTarget: 'mcx0x',
        suprablocks: SYS8_SUPRABLOCKS,
        locale: this.locale,
        onOpenDrawer: options.onOpenDrawer,
      });
      grp.evaluateConditions(this.bridge.getState?.() || {});
      this.blockGroups.push(grp);
    }
    pane.appendChild(faceplate);
  }

  setLocale(loc) { this.shell.setLocale(loc); }
  syncFromBridge() { this.shell.syncFromBridge(); }
  destroy() { this.shell.destroy(); this.blockGroups = []; }
}

export function createSys8EnginePanel(container, bridge, options = {}) {
  return new Sys8EnginePanel(container, bridge, options);
}

registerEngineDefinition({
  typeId: 'sys8_synth',
  createPanel: createSys8EnginePanel,
  factoryPresets: SYS8_FACTORY_PRESETS,
  isAlgorithmic: true,
});
