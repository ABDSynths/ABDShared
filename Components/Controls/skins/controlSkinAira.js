/**
 * @fileoverview 'aira' Roland AIRA (SYSTEM-1 / SYSTEM-1m) control skin.
 * Backlit emerald/accent-halo rotary knobs, glowing slotted vertical faders
 * with 11-tick silkscreen scales, and backlit tactile LED push-buttons.
 */

let airaGradUid = 0;

function polar(cx, cy, r, degFromTop) {
  const rad = ((degFromTop - 90) * Math.PI) / 180;
  return [cx + Math.cos(rad) * r, cy + Math.sin(rad) * r];
}

function buildKnobTicksSvg(cx, cy, rInner, rOuter, rMajorInner, rMajorOuter) {
  const parts = [];
  const count = 11;
  for (let i = 0; i < count; i += 1) {
    const deg = -135 + (i / (count - 1)) * 270;
    const isMajor = i === 0 || i === 5 || i === count - 1;
    const [x1, y1] = polar(cx, cy, isMajor ? rMajorInner : rInner, deg);
    const [x2, y2] = polar(cx, cy, isMajor ? rMajorOuter : rOuter, deg);
    const cls = isMajor ? 'abd-aira-knob__tick abd-aira-knob__tick--major' : 'abd-aira-knob__tick';
    parts.push(`<line x1="${x1.toFixed(2)}" y1="${y1.toFixed(2)}" x2="${x2.toFixed(2)}" y2="${y2.toFixed(2)}" class="${cls}"/>`);
  }
  return parts.join('');
}

function buildFaderScaleSvg() {
  const ns = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(ns, 'svg');
  svg.setAttribute('class', 'abd-aira-fader__scale');
  svg.setAttribute('viewBox', '0 0 36 100');
  svg.setAttribute('preserveAspectRatio', 'none');
  svg.setAttribute('aria-hidden', 'true');
  for (let i = 0; i <= 10; i += 1) {
    const y = (4 + (i / 10) * 92).toFixed(2);
    const major = i === 0 || i === 5 || i === 10;
    const cls = major ? 'abd-aira-fader__tick abd-aira-fader__tick--major' : 'abd-aira-fader__tick';
    for (const [x1, x2] of (major ? [[1, 10], [26, 35]] : [[4, 10], [26, 32]])) {
      const line = document.createElementNS(ns, 'line');
      line.setAttribute('x1', String(x1));
      line.setAttribute('y1', y);
      line.setAttribute('x2', String(x2));
      line.setAttribute('y2', y);
      line.setAttribute('class', cls);
      svg.appendChild(line);
    }
  }
  return svg;
}

export const airaSkin = {
  slider(host, control) {
    const vertical = control.options?.orientation === 'vertical';
    control.wrapper.classList.add('abd-skin--aira', 'abd-slider--aira');
    control.track.classList.add('abd-slider__track--aira');
    control.thumb.classList.add('abd-slider__thumb--aira');
    if (vertical && !control.track.querySelector('.abd-aira-fader__scale')) {
      control.track.insertBefore(buildFaderScaleSvg(), control.track.firstChild);
    }
    return { root: control.wrapper, update() {}, destroy() {} };
  },

  knob(host, control) {
    const root = document.createElement('div');
    root.className = 'abd-skin abd-skin--aira';
    const size = control.options?.size ?? 44;
    const uid = ++airaGradUid;
    const capGradId = `abd-aira-cap-${uid}`;
    const cx = 33;
    const cy = 33;
    const modR = 22.0;
    const ringCircumference = 2 * Math.PI * modR;
    const ticksMarkup = buildKnobTicksSvg(cx, cy, 25.4, 29.2, 24.8, 30.2);

    root.innerHTML = `
      <svg viewBox="0 0 66 66" class="abd-aira-knob" width="${size}" height="${size}" aria-hidden="true">
        <defs>
          <linearGradient id="${capGradId}" x1="0.2" y1="0.1" x2="0.82" y2="0.88">
            <stop offset="0%" class="abd-aira-knob__cap-top"/>
            <stop offset="100%" class="abd-aira-knob__cap-bot"/>
          </linearGradient>
        </defs>
        <g class="abd-aira-knob__ticks">${ticksMarkup}</g>
        <circle cx="${cx}" cy="${cy}" r="22.8" class="abd-aira-knob__glow"/>
        <circle cx="${cx}" cy="${cy}" r="22.0" class="abd-aira-knob__led-ring"/>
        <circle cx="${cx}" cy="${cy}" r="19.6" class="abd-aira-knob__rim"/>
        <circle cx="${cx}" cy="${cy}" r="17.2" class="abd-aira-knob__cap" fill="url(#${capGradId})"/>
        <circle cx="${cx}" cy="${cy}" r="${modR}" class="abd-aira-knob__mod-halo" transform="rotate(135 ${cx} ${cy})"/>
        <circle cx="${cx}" cy="${cy}" r="${modR}" class="abd-aira-knob__mod-ring" transform="rotate(135 ${cx} ${cy})"/>
        <g class="abd-aira-knob__indicator-group">
          <rect x="${(cx - 1.35).toFixed(2)}" y="${(cy - 17.2).toFixed(2)}" width="2.7" height="10.2" rx="1.1" class="abd-aira-knob__pointer"/>
        </g>
      </svg>`;

    const group = root.querySelector('.abd-aira-knob__indicator-group');
    const modHalo = root.querySelector('.abd-aira-knob__mod-halo');
    const modRing = root.querySelector('.abd-aira-knob__mod-ring');
    host.appendChild(root);

    return {
      root,
      update() {
        const v = typeof control.getValue === 'function' ? control.getValue() : 0;
        group.style.transform = `rotate(${-135 + v * 270}deg)`;
        group.style.transformOrigin = `${cx}px ${cy}px`;
        const mod = typeof control.getModulation === 'function' ? control.getModulation() : 0;
        const from = v * 270;
        const to = Math.min(1, Math.max(-1, mod)) * 270;
        if (Math.abs(to) < 1.0e-3) {
          modHalo.style.display = 'none';
          modRing.style.display = 'none';
        } else {
          const begin = Math.min(from, from + to);
          const span = Math.abs(to);
          for (const el of [modHalo, modRing]) {
            el.style.display = '';
            el.style.strokeDasharray = `${(span / 360) * ringCircumference} ${ringCircumference}`;
            el.style.strokeDashoffset = `${ringCircumference - (begin / 360) * ringCircumference}`;
          }
        }
      },
      destroy() {},
    };
  },

  toggle(host, control) {
    control.button.classList.add('abd-toggle--aira');
    return { root: control.button, update() {}, destroy() {} };
  },

  segmented(host, control) {
    control.wrapper.classList.add('abd-segmented--aira');
    return { root: control.wrapper, update() {}, destroy() {} };
  },

  select(host, control) {
    control.field.classList.add('abd-select__field--aira');
    return { root: control.wrapper, update() {}, destroy() {} };
  },
};
