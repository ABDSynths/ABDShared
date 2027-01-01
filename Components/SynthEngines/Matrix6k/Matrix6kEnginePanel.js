/**
 * ABDShared — Components/SynthEngines/Matrix6k/Matrix6kEnginePanel.js
 * Canonical UnitKit v3 Dual-Host panel for Oberheim Matrix-6 / Matrix-1000 (matrix6k_synth).
 * Strictly < 200 lines. 0 #hex/rgb literals. 0 innerHTML interpolation.
 */

import { UnitEngineShell, mountKitBlockGroup, mountKitVoiceLeds } from '../../UnitKit/index.js';
import { registerEngineDefinition } from '../enginePanelRegistry.js';
import { MATRIX6K_BLOCK_ROWS, MATRIX6K_SUPRABLOCKS } from './matrix6kBlocks.js';
import { createMatrix6kModMatrixSection } from './matrix6kModMatrixView.js';
import { MATRIX6K_FACTORY_PRESETS, MATRIX6K_MANIFEST, MATRIX6K_PARAM_SPECS } from './matrix6kParamSpecs.js';
import { createMatrix6kBrowserBridge } from './matrix6kSysexBankStore.js';

export { MATRIX6K_MANIFEST };

export class Matrix6kEnginePanel {
  constructor(container, bridge, options = {}) {
    this.rawBridge = bridge;
    this.bridge = options.useRawBridge ? bridge : createMatrix6kBrowserBridge(bridge);
    this.engineTypeId = 'matrix6k_synth';
    this.locale = options.locale === 'en' ? 'en' : 'es';
    this.blockGroups = [];
    this.matrixView = null;
    this.compareSnapshot = null;

    this.auxRoot = document.createElement('div');
    this.auxRoot.className = 'matrix6k-aux-actions';
    this.rndBtn = this._makeBtn('rnd-patch-btn');
    this.compareBtn = this._makeBtn('compare-btn');

    const voiceLedsHost = document.createElement('div');
    voiceLedsHost.className = 'matrix6k-voice-leds';
    this.voiceLedsApi = mountKitVoiceLeds(voiceLedsHost, { count: 12, label: 'V' });
    this._syncLabels();

    this.rndBtn.addEventListener('click', () => {
      for (const sp of MATRIX6K_PARAM_SPECS) {
        if (sp.key === 'master_volume' || sp.key === 'master_tune' || sp.key === 'voice_count') continue;
        if (sp.role === 'boolean') this.bridge.setParam(sp.key, Math.random() > 0.5 ? 1 : 0);
        else if (sp.role === 'choice') this.bridge.setParam(sp.key, Math.floor(Math.random() * (sp.max + 1)));
        else this.bridge.setParam(sp.key, Math.round(sp.min + Math.random() * (sp.max - sp.min)));
      }
      this.syncFromBridge();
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
      this.syncFromBridge();
    });

    this.shell = new UnitEngineShell(container, this.bridge, {
      unitId: options.unitId || 'matrix6k_synth',
      engineTypeId: 'matrix6k_synth',
      rawBridge: this.rawBridge,
      locale: this.locale,
      showHeaderBar: options.showHeaderBar,
      showTabBar: options.showTabBar,
      ...(options.skin ? { skin: options.skin } : {}),
      panelClass: 'matrix6k-panel',
      browseTabLabel: options.browseTabLabel || 'Presets / Banks',
      browseTabLabelEs: options.browseTabLabelEs || 'Presets / Bancos',
      brand: options.brand,
      defaultPresetName: MATRIX6K_MANIFEST.defaultPresetName,
      defaultCategoryId: MATRIX6K_MANIFEST.defaultCategoryId,
      onBrowserChange: options.onBrowserChange,
      onBuild: (s) => this._buildFaceplate(s, options),
      onSync: (st) => this._syncAll(st),
      onDestroyChildren: () => this._destroyChildren(),
    });

    if (this.shell.auxEl) {
      if (!options.externalTelemetry) this.auxRoot.appendChild(voiceLedsHost);
      this.auxRoot.append(this.rndBtn, this.compareBtn);
      this.shell.auxEl.appendChild(this.auxRoot);
    }
    this.el = this.shell.el;
    this.unsub = this.bridge.onStateChange?.((st) => this._syncAll(st));
    this.syncFromBridge();
  }

  _makeBtn(elAttr) {
    const b = document.createElement('button');
    b.type = 'button'; b.className = 'abd-engine-btn'; b.dataset.el = elAttr;
    return b;
  }

  _syncLabels() {
    this.rndBtn.textContent = this.locale === 'es' ? 'Aleatorio' : 'Randomize';
    this.compareBtn.textContent = this.compareSnapshot
      ? (this.locale === 'es' ? 'Comparar (B)' : 'Compare (B)')
      : (this.locale === 'es' ? 'Comparar A/B' : 'Compare A/B');
  }

  _buildFaceplate(shell, options) {
    const pane = shell.getPane('synth');
    if (!pane) return;
    const faceplate = document.createElement('section');
    faceplate.className = 'matrix6k-faceplate';

    const hdr = document.createElement('header');
    hdr.className = 'matrix6k-faceplate-header';
    const tg = document.createElement('div');
    tg.className = 'matrix6k-faceplate-title-group';
    const badge = document.createElement('span');
    badge.className = 'matrix6k-faceplate-badge';
    badge.textContent = 'MATRIX-6000';
    const sub = document.createElement('span');
    sub.className = 'matrix6k-faceplate-sub';
    sub.textContent = '6 / 12 VOICE ANALOG SYNTHESIZER // DUAL CEM3396 WAVE CONVERTER';
    tg.append(badge, sub);
    const flow = document.createElement('span');
    flow.className = 'matrix6k-faceplate-flow';
    flow.textContent = 'DCO 1 + 2 -> 4-POLE VCF -> DUAL VCA -> 10-BUS MATRIX';
    hdr.append(tg, flow);
    faceplate.appendChild(hdr);
    pane.appendChild(faceplate);

    this.blockGroups = [];
    for (const row of MATRIX6K_BLOCK_ROWS) {
      const grid = document.createElement('div');
      grid.className = 'abd-kit-grid abd-kit-grid--blocks matrix6k-blocks-grid';
      grid.dataset.row = row.row;
      faceplate.appendChild(grid);
      this.blockGroups.push(mountKitBlockGroup(grid, shell.scope, this.bridge, row.sections, {
        unitId: options.unitId || 'matrix6k_synth',
        hostTarget: options.hostTarget || 'mcx0x',
        suprablocks: MATRIX6K_SUPRABLOCKS,
        locale: this.locale,
        context: shell.context,
        onOpenDrawer: options.onOpenDrawer,
      }));
    }

    this.matrixView = createMatrix6kModMatrixSection(this.bridge, { locale: this.locale });
    faceplate.appendChild(this.matrixView.el);
  }

  _syncAll(st) {
    this.blockGroups.forEach((g) => g.evaluateConditions(st));
    this.matrixView?.sync(st);
  }

  _destroyChildren() {
    this.blockGroups.forEach((g) => g.destroy?.());
    this.blockGroups = [];
    this.matrixView?.destroy?.();
    this.matrixView = null;
  }

  openMatrix() { this.matrixView?.el?.scrollIntoView?.({ behavior: 'smooth', block: 'nearest' }); }
  syncFromBridge() { this.shell.syncFromBridge(); this._syncAll(this.bridge.getState?.()); }
  setParamVisual(key, value) { this.shell.setParamVisual(key, value); }
  setModulation(key, normDelta) { this.shell.setModulation(key, normDelta); }
  setLocale(nextLoc) { this.locale = nextLoc === 'en' ? 'en' : 'es'; this._syncLabels(); this.matrixView?.setLocale?.(this.locale); this.shell.setLocale?.(this.locale); }
  refreshBrowser() { this.shell.refreshBrowser?.(); }
  destroy() { this.unsub?.(); this._destroyChildren(); this.voiceLedsApi?.destroy?.(); this.shell.destroy(); }
}

export function createMatrix6kEnginePanel(container, bridge, options = {}) {
  return new Matrix6kEnginePanel(container, bridge, options);
}

registerEngineDefinition({
  typeId: 'matrix6k_synth',
  createPanel: createMatrix6kEnginePanel,
  factoryPresets: MATRIX6K_FACTORY_PRESETS,
  isAlgorithmic: true,
});
