/**
 * ABDShared — Components/UnitKit/unitKitPatchMatrixViews.js
 * Normalled routes strip & cable appearance prefs bar for createSemiModularMatrixModal.
 * Strictly < 80 lines. 0 #hex/rgb literals.
 */

export function matrixEl(tag, cls, text) {
  const node = document.createElement(tag);
  if (cls) node.className = cls;
  if (text !== undefined) node.textContent = text;
  return node;
}

export function renderNormalledStrip(normWrap, normalledRoutes, readParam, loc, txt) {
  normWrap.hidden = normalledRoutes.length === 0;
  normWrap.innerHTML = '';
  if (normalledRoutes.length === 0) return;

  const cap = matrixEl('span', 'abd-patch-matrix-norm-cap', txt.normSection);
  const list = matrixEl('div', 'abd-patch-matrix-norm-list');
  for (const r of normalledRoutes) {
    const overridden = Boolean(r.overriddenByParamKey && Math.round(Number(readParam(r.overriddenByParamKey))) !== 0);
    const pill = matrixEl('div', `abd-patch-matrix-norm-pill${overridden ? ' is-overridden' : ''}`);
    const routeLbl = matrixEl('span', 'abd-patch-matrix-norm-route', loc === 'en' ? (r.labelEn || r.label) : r.label);
    const valText = r.paramKey ? `${Math.round(Number(readParam(r.paramKey)))}${r.unit || ''}` : txt.normShort;
    const badge = matrixEl('span', 'abd-patch-matrix-norm-val', overridden ? txt.overridden : valText);
    pill.append(routeLbl, badge);
    list.appendChild(pill);
  }
  normWrap.append(cap, list);
}

export function renderCablePrefsBar(prefsBar, cablePrefs, txt, onUpdate) {
  prefsBar.hidden = !cablePrefs;
  prefsBar.innerHTML = '';
  if (!cablePrefs) return;

  const p = cablePrefs.getPrefs?.() || { tension: 0.45, signalPulse: true, showNormalled: false };
  const tGrp = matrixEl('div', 'abd-patch-matrix-prefs-group');
  tGrp.appendChild(matrixEl('span', 'abd-patch-matrix-norm-cap', `${txt.tension}:`));
  for (const [val, lbl] of [[0, txt.tLow], [0.45, txt.tMed], [0.85, txt.tHigh]]) {
    const b = matrixEl('button', `abd-engine-btn${Math.abs(p.tension - val) < 0.05 ? ' is-active' : ''}`, lbl);
    b.type = 'button';
    b.addEventListener('click', () => { cablePrefs.setTension?.(val); onUpdate(); });
    tGrp.appendChild(b);
  }
  const fGrp = matrixEl('div', 'abd-patch-matrix-prefs-group');
  const pulseBtn = matrixEl('button', `abd-engine-btn${p.signalPulse ? ' is-active' : ''}`, txt.pulse);
  pulseBtn.type = 'button';
  pulseBtn.addEventListener('click', () => { cablePrefs.setSignalPulse?.(!p.signalPulse); onUpdate(); });
  const normBtn = matrixEl('button', `abd-engine-btn${p.showNormalled ? ' is-active' : ''}`, txt.showNorm);
  normBtn.type = 'button';
  normBtn.addEventListener('click', () => { cablePrefs.setShowNormalled?.(!p.showNormalled); onUpdate(); });
  fGrp.append(pulseBtn, normBtn);
  prefsBar.append(tGrp, fGrp);
}
