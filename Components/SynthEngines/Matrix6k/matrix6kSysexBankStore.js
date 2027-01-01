/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kSysexBankStore.js
 * Browser & host-side .syx bank bridge for matrix6k_synth (Dual-Host).
 * Strictly < 120 lines.
 */

import { MATRIX6K_FACTORY_PRESETS, MATRIX6K_PARAM_SPECS } from './matrix6kParamSpecs.js';
import { parseMatrix6kSyxBuffer } from './matrix6kSysexCodec.js';
import { getEngineMetadata } from '../enginePanelRegistry.js';

const importedBanks = new Map();

export function registerImportedMatrix6kBank(bankId, bankData) {
  if (!bankId) return;
  importedBanks.set(String(bankId), bankData);
}

export function listImportedMatrix6kBanks() {
  return Array.from(importedBanks.entries()).map(([id, data]) => ({ id, ...data }));
}

export function clearImportedMatrix6kBanks() {
  importedBanks.clear();
}

export function createMatrix6kBrowserBridge(rawBridge) {
  if (!rawBridge || typeof rawBridge.getBrowserItems === 'function') return rawBridge;
  const coverUrl = getEngineMetadata('matrix6k_synth')?.defaultImage || '/assets/models/oberheim-matrix6k.webp';
  return {
    ...rawBridge,
    listFactoryPresets: () => rawBridge.listFactoryPresets?.() || MATRIX6K_FACTORY_PRESETS,
    getDescriptor: () => ({
      ...(rawBridge.getDescriptor?.() || { typeId: 'matrix6k_synth', displayName: 'Oberheim Matrix-6000' }),
      libraryMode: 'syx',
      supportsBankArchives: true,
      bankFormats: ['.syx', '.json'],
    }),
    getBrowserItems: async () => {
      const list = rawBridge.listFactoryPresets?.() || MATRIX6K_FACTORY_PRESETS;
      return list.map((p, index) => ({
        id: `factory:matrix6k_synth:${index}`,
        sourceId: 'factory',
        sourceLabel: 'Factory',
        name: typeof p === 'string' ? p : (p?.name || `Preset ${index + 1}`),
        author: 'ABDSynths Clean-Room',
        categoryId: typeof p === 'object' && p?.category ? p.category : 'synth',
        playMode: 'chromatic',
        coverUrl,
        factoryIndex: index,
      }));
    },
    loadBrowserItem: async (item) => {
      if (Number.isInteger(item?.factoryIndex)) return Boolean(rawBridge.loadFactoryPreset?.(item.factoryIndex));
      if (item?.params && rawBridge.setEngineStateJson) {
        rawBridge.setEngineStateJson(JSON.stringify({ schemaVersion: 2, typeId: 'matrix6k_synth', presetName: item.name, params: item.params }));
        return true;
      }
      return false;
    },
    importSyxBuffer: (buf, bankName = 'Imported Matrix Bank') => {
      const patches = parseMatrix6kSyxBuffer(buf);
      if (!patches.length) return { ok: false, count: 0 };
      const id = `syx_${Date.now()}`;
      registerImportedMatrix6kBank(id, { name: bankName, patches });
      if (typeof rawBridge.setStateJson === 'function' && patches[0]?.params) {
        void rawBridge.setStateJson(JSON.stringify({ params: patches[0].params, presetName: patches[0].name }));
      }
      return { ok: true, id, count: patches.length, patches };
    },
    randomizePatch: () => {
      for (const sp of MATRIX6K_PARAM_SPECS) {
        if (sp.key === 'master_volume' || sp.key === 'master_tune' || sp.key === 'voice_count') continue;
        if (sp.role === 'boolean') rawBridge.setParam?.(sp.key, Math.random() > 0.5 ? 1 : 0);
        else if (sp.role === 'choice') rawBridge.setParam?.(sp.key, Math.floor(Math.random() * (sp.max + 1)));
        else rawBridge.setParam?.(sp.key, Math.round(sp.min + Math.random() * (sp.max - sp.min)));
      }
    },
  };
}

export function createMatrix6kBankManagerHostBridge(rawBridge) {
  return createMatrix6kBrowserBridge(rawBridge);
}
