/**
 * ABDShared — Components/UnitKit/unitKitPatchMatrixModal.js
 * Aseptic Semi-Modular & N:M Rack Patchbay + Normalled Routes Matrix modal.
 * Strictly < 195 lines. 0 #hex/rgb literals.
 */

import { createModalDialog } from '../WebFrame/modalDialog.js';
import { matrixEl as el, renderCablePrefsBar, renderNormalledStrip } from './unitKitPatchMatrixViews.js';

const SIGNALS = ['all', 'audio', 'cv', 'gate'];

const LABELS = {
  es: {
    normRow: 'NORM (Precableado)', normShort: 'NORM', normSection: 'Rutas precableadas internas',
    overridden: 'CABLE', clear: 'Limpiar cables', cables: (n) => `${n} ${n === 1 ? 'cable' : 'cables'}`,
    corner: 'SALIDA \\ ENTRADA', tension: 'Tensión', tLow: 'Baja', tMed: 'Media', tHigh: 'Alta',
    pulse: 'Flujo señal', showNorm: 'Precableados', filter: 'Filtrar puertos...',
  },
  en: {
    normRow: 'NORM (Normalled)', normShort: 'NORM', normSection: 'Internal normalled routes',
    overridden: 'PATCHED', clear: 'Clear cables', cables: (n) => `${n} ${n === 1 ? 'cable' : 'cables'}`,
    corner: 'OUT \\ IN', tension: 'Tension', tLow: 'Low', tMed: 'Balanced', tHigh: 'High',
    pulse: 'Signal pulse', showNorm: 'Normalled', filter: 'Filter ports...',
  },
};

export function createSemiModularMatrixModal({
  title = 'Matriz Semi-Modular',
  titleEn = 'Semi-Modular Matrix',
  badge = '',
  size = 'lg',
  mode = 'modal',
  locale = 'es',
  outPorts = [],
  inPorts = [],
  getPorts = null,
  normalledRoutes = [],
  readParam = () => 0,
  writeParam = () => {},
  getConnection = null,
  toggleConnection = null,
  getActiveCount = null,
  showNormRow = !getConnection,
  searchable = false,
  verticalHeaders = false,
  onClearAll = null,
  cablePrefs = null,
  onClose = null,
} = {}) {
  let loc = locale === 'en' ? 'en' : 'es';
  let filterSig = 'all';
  let query = '';

  const root = el('div', 'abd-patch-matrix');
  const normWrap = el('div', 'abd-patch-matrix-norm-strip');
  const toolbar = el('div', 'abd-patch-matrix-toolbar');
  const scroller = el('div', 'abd-patch-matrix-scroll');
  const prefsBar = el('div', 'abd-patch-matrix-prefs');
  root.append(normWrap, toolbar, scroller, prefsBar);

  const dlg = createModalDialog({
    title: loc === 'en' ? titleEn : title,
    badge,
    size,
    mode,
    resizable: true,
    content: root,
    onClose,
  });

  const render = () => {
    const txt = LABELS[loc];
    dlg.setTitle(loc === 'en' ? titleEn : title);
    renderNormalledStrip(normWrap, normalledRoutes, readParam, loc, txt);

    const resolved = typeof getPorts === 'function' ? (getPorts() || {}) : {};
    const allOuts = resolved.outPorts || outPorts;
    const allIns = resolved.inPorts || inPorts;
    const q = query.trim().toLowerCase();
    const fIns = q ? allIns.filter((i) => `${i.label || i.port}`.toLowerCase().includes(q)) : allIns;
    const outs = allOuts.filter((o) => (filterSig === 'all' || (o.signal || 'audio') === filterSig)
      && (!q || `${o.label || o.port}`.toLowerCase().includes(q)));

    const activeCount = typeof getActiveCount === 'function'
      ? Number(getActiveCount())
      : allIns.reduce((acc, ip) => acc + (Math.round(Number(readParam(ip.paramKey))) > 0 ? 1 : 0), 0);

    toolbar.innerHTML = '';
    const sigGroup = el('div', 'abd-patch-matrix-filters');
    if (searchable) {
      const search = el('input', 'abd-patch-matrix-search');
      search.type = 'search';
      search.placeholder = txt.filter;
      search.value = query;
      search.addEventListener('input', () => { query = search.value; render(); });
      sigGroup.appendChild(search);
    }
    for (const sig of SIGNALS) {
      const b = el('button', `abd-engine-btn${filterSig === sig ? ' is-active' : ''}`, sig.toUpperCase());
      b.type = 'button';
      b.addEventListener('click', () => { filterSig = sig; render(); });
      sigGroup.appendChild(b);
    }
    const rightGroup = el('div', 'abd-patch-matrix-actions');
    const countPill = el('span', 'abd-patch-matrix-count', txt.cables(activeCount));
    const clearBtn = el('button', 'abd-engine-btn', txt.clear);
    clearBtn.type = 'button';
    clearBtn.disabled = activeCount === 0;
    clearBtn.addEventListener('click', () => {
      if (typeof onClearAll === 'function') onClearAll();
      else for (const ip of allIns) writeParam(ip.paramKey, 0);
      render();
    });
    rightGroup.append(countPill, clearBtn);
    toolbar.append(sigGroup, rightGroup);

    scroller.innerHTML = '';
    const table = el('table', `abd-patch-matrix-table${verticalHeaders ? ' is-vertical-heads' : ''}`);
    const thead = document.createElement('thead');
    const headRow = document.createElement('tr');
    headRow.appendChild(el('th', 'abd-patch-matrix-corner', txt.corner));
    for (const ip of fIns) {
      const th = el('th', 'abd-patch-matrix-colhead');
      th.dataset.signal = ip.signal || 'cv';
      th.title = ip.label || ip.port;
      th.append(el('span', 'abd-patch-matrix-dot'), el('span', '', ip.label || ip.port));
      headRow.appendChild(th);
    }
    thead.appendChild(headRow);
    table.appendChild(thead);

    const tbody = document.createElement('tbody');
    if (showNormRow) {
      const normRow = document.createElement('tr');
      normRow.appendChild(el('th', 'abd-patch-matrix-rowhead is-norm', txt.normRow));
      for (const ip of fIns) {
        const cur = Math.round(Number(readParam(ip.paramKey)));
        const td = document.createElement('td');
        const btn = el('button', `abd-patch-matrix-cell is-norm-cell${cur === 0 ? ' is-active' : ''}`, cur === 0 ? '●' : '○');
        btn.type = 'button';
        btn.setAttribute('aria-pressed', String(cur === 0));
        btn.title = `${txt.normShort} -> ${ip.label || ip.port}`;
        btn.addEventListener('click', () => { writeParam(ip.paramKey, 0); render(); });
        td.appendChild(btn);
        normRow.appendChild(td);
      }
      tbody.appendChild(normRow);
    }

    for (const op of outs) {
      const tr = document.createElement('tr');
      const rh = el('th', 'abd-patch-matrix-rowhead');
      rh.dataset.signal = op.signal || 'audio';
      rh.title = op.label || op.port;
      rh.append(el('span', 'abd-patch-matrix-dot'), el('span', '', op.label || op.port));
      tr.appendChild(rh);

      for (const ip of fIns) {
        let active = false; let isNormalled = false; let isBrokenNormal = false;
        if (typeof getConnection === 'function') {
          const st = getConnection(op, ip) || {};
          active = Boolean(st.active);
          isNormalled = Boolean(st.normalled);
          isBrokenNormal = Boolean(st.brokenNormal);
        } else {
          const cur = Math.round(Number(readParam(ip.paramKey)));
          active = cur === op.idx;
          const isNormalSource = ip.normalledFrom === op.port;
          isNormalled = isNormalSource && cur === 0;
          isBrokenNormal = isNormalSource && cur !== 0 && !active;
        }
        const cls = ['abd-patch-matrix-cell', active ? 'is-active' : '', isNormalled ? 'is-normalled' : '', isBrokenNormal ? 'is-broken-normal' : ''].filter(Boolean).join(' ');
        const td = document.createElement('td');
        const btn = el('button', cls, active ? '●' : (isNormalled ? '◈' : (isBrokenNormal ? '✕' : '·')));
        btn.type = 'button';
        btn.dataset.signal = op.signal || 'audio';
        btn.setAttribute('aria-pressed', String(active));
        btn.title = `${op.label || op.port} -> ${ip.label || ip.port}`;
        btn.addEventListener('click', () => {
          if (typeof toggleConnection === 'function') toggleConnection(op, ip);
          else writeParam(ip.paramKey, active ? 0 : op.idx);
          render();
        });
        td.appendChild(btn);
        tr.appendChild(td);
      }
      tbody.appendChild(tr);
    }
    table.appendChild(tbody);
    scroller.appendChild(table);
    renderCablePrefsBar(prefsBar, cablePrefs, txt, render);
  };

  return {
    open: () => { render(); dlg.open(); },
    close: () => dlg.close(),
    isOpen: () => dlg.isOpen(),
    sync: () => { if (dlg.isOpen()) render(); },
    setLocale: (nextLoc) => { loc = nextLoc === 'en' ? 'en' : 'es'; if (dlg.isOpen()) render(); },
    destroy: () => dlg.destroy(),
  };
}
