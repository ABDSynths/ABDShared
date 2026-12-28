/**
 * ABDShared — Components/UnitKit/unitKitPatchMatrixModal.js
 * Aseptic Semi-Modular Patchbay + Normalled Routes Matrix modal.
 * Strictly < 185 lines. 0 #hex/rgb literals.
 */

import { createModalDialog } from '../WebFrame/ModalDialog.js';

const SIGNALS = ['all', 'audio', 'cv', 'gate'];

const LABELS = {
  es: {
    normRow: 'NORM (Precableado)',
    normShort: 'NORM',
    normSection: 'Rutas precableadas internas',
    overridden: 'CABLE',
    clear: 'Limpiar cables',
    cables: (n) => `${n} ${n === 1 ? 'cable' : 'cables'}`,
    corner: 'SALIDA \\ ENTRADA',
  },
  en: {
    normRow: 'NORM (Normalled)',
    normShort: 'NORM',
    normSection: 'Internal normalled routes',
    overridden: 'PATCHED',
    clear: 'Clear cables',
    cables: (n) => `${n} ${n === 1 ? 'cable' : 'cables'}`,
    corner: 'OUT \\ IN',
  },
};

function el(tag, cls, text) {
  const node = document.createElement(tag);
  if (cls) node.className = cls;
  if (text !== undefined) node.textContent = text;
  return node;
}

export function createSemiModularMatrixModal({
  title = 'Matriz Semi-Modular',
  titleEn = 'Semi-Modular Matrix',
  locale = 'es',
  outPorts = [],
  inPorts = [],
  normalledRoutes = [],
  readParam = () => 0,
  writeParam = () => {},
  onClearAll = null,
} = {}) {
  let loc = locale === 'en' ? 'en' : 'es';
  let filterSig = 'all';

  const root = el('div', 'abd-patch-matrix');
  const normWrap = el('div', 'abd-patch-matrix-norm-strip');
  const toolbar = el('div', 'abd-patch-matrix-toolbar');
  const scroller = el('div', 'abd-patch-matrix-scroll');
  root.append(normWrap, toolbar, scroller);

  const dlg = createModalDialog({
    title: loc === 'en' ? titleEn : title,
    size: 'lg',
    resizable: true,
    content: root,
  });

  const render = () => {
    const txt = LABELS[loc];
    dlg.setTitle(loc === 'en' ? titleEn : title);

    normWrap.hidden = normalledRoutes.length === 0;
    normWrap.innerHTML = '';
    if (normalledRoutes.length > 0) {
      const cap = el('span', 'abd-patch-matrix-norm-cap', txt.normSection);
      const list = el('div', 'abd-patch-matrix-norm-list');
      for (const r of normalledRoutes) {
        const overridden = Boolean(r.overriddenByParamKey && Math.round(Number(readParam(r.overriddenByParamKey))) !== 0);
        const pill = el('div', `abd-patch-matrix-norm-pill${overridden ? ' is-overridden' : ''}`);
        const routeLbl = el('span', 'abd-patch-matrix-norm-route', loc === 'en' ? (r.labelEn || r.label) : r.label);
        const valText = r.paramKey ? `${Math.round(Number(readParam(r.paramKey)))}${r.unit || ''}` : txt.normShort;
        const badge = el('span', 'abd-patch-matrix-norm-val', overridden ? txt.overridden : valText);
        pill.append(routeLbl, badge);
        list.appendChild(pill);
      }
      normWrap.append(cap, list);
    }

    const activeCount = inPorts.reduce((acc, ip) => acc + (Math.round(Number(readParam(ip.paramKey))) > 0 ? 1 : 0), 0);
    toolbar.innerHTML = '';
    const sigGroup = el('div', 'abd-patch-matrix-filters');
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
      else for (const ip of inPorts) writeParam(ip.paramKey, 0);
      render();
    });
    rightGroup.append(countPill, clearBtn);
    toolbar.append(sigGroup, rightGroup);

    scroller.innerHTML = '';
    const table = el('table', 'abd-patch-matrix-table');
    const thead = document.createElement('thead');
    const headRow = document.createElement('tr');
    headRow.appendChild(el('th', 'abd-patch-matrix-corner', txt.corner));
    for (const ip of inPorts) {
      const th = el('th', 'abd-patch-matrix-colhead');
      th.dataset.signal = ip.signal || 'cv';
      th.append(el('span', 'abd-patch-matrix-dot'), el('span', '', ip.label || ip.port));
      headRow.appendChild(th);
    }
    thead.appendChild(headRow);
    table.appendChild(thead);

    const tbody = document.createElement('tbody');
    const normRow = document.createElement('tr');
    normRow.appendChild(el('th', 'abd-patch-matrix-rowhead is-norm', txt.normRow));
    for (const ip of inPorts) {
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

    const outs = outPorts.filter((o) => filterSig === 'all' || (o.signal || 'audio') === filterSig);
    for (const op of outs) {
      const tr = document.createElement('tr');
      const rh = el('th', 'abd-patch-matrix-rowhead');
      rh.dataset.signal = op.signal || 'audio';
      rh.append(el('span', 'abd-patch-matrix-dot'), el('span', '', op.label || op.port));
      tr.appendChild(rh);

      for (const ip of inPorts) {
        const cur = Math.round(Number(readParam(ip.paramKey)));
        const active = cur === op.idx;
        const isNormalSource = ip.normalledFrom === op.port;
        const isNormalled = isNormalSource && cur === 0;
        const isBrokenNormal = isNormalSource && cur !== 0 && !active;
        const cls = [
          'abd-patch-matrix-cell',
          active ? 'is-active' : '',
          isNormalled ? 'is-normalled' : '',
          isBrokenNormal ? 'is-broken-normal' : '',
        ].filter(Boolean).join(' ');
        const glyph = active ? '●' : (isNormalled ? '◈' : (isBrokenNormal ? '✕' : '·'));
        const td = document.createElement('td');
        const btn = el('button', cls, glyph);
        btn.type = 'button';
        btn.dataset.signal = op.signal || 'audio';
        btn.setAttribute('aria-pressed', String(active));
        btn.title = `${op.label || op.port} -> ${ip.label || ip.port}`;
        btn.addEventListener('click', () => {
          writeParam(ip.paramKey, active ? 0 : op.idx);
          render();
        });
        td.appendChild(btn);
        tr.appendChild(td);
      }
      tbody.appendChild(tr);
    }
    table.appendChild(tbody);
    scroller.appendChild(table);
  };

  return {
    open: () => { render(); dlg.open(); },
    close: () => dlg.close(),
    sync: () => { if (dlg.isOpen()) render(); },
    setLocale: (nextLoc) => { loc = nextLoc === 'en' ? 'en' : 'es'; if (dlg.isOpen()) render(); },
    destroy: () => dlg.destroy(),
  };
}
