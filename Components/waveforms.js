/**
 * Waveform glyphs — the suite's canonical LFO/oscillator shapes.
 * ==============================================================
 *
 * Six shapes shared by every synth that has an LFO (or an oscillator): the
 * INDEX ORDER here matches the contract order used by the family
 * ("Sine, Triangle, Saw Up, Saw Down, Square, Random S&H" — the order the
 * native engines already publish in their generated parameter contracts).
 *
 * Each glyph is a complete inline SVG string (24x16 viewBox) drawn with
 * `fill="none"` and `stroke="currentColor"` inside the 24x8 MID BAND of the
 * canvas — so furniture decides where the mark sits (two-row segment puts it
 * above the text, LED buttons put it alone) and the theme decides the colour:
 * the mark follows the control's `currentColor` token like every other piece
 * of the family. No external assets, no CSS loading, WebView2-safe.
 *
 * Pure module: no DOM access at import time, safe for tests and worklets.
 */

/** Internal SVG shell: marks are drawn in the y=4..12 mid band of a 24x16 box. */
function svg (inner)
{
    return `<svg viewBox="0 0 24 16" width="24" height="16" aria-hidden="true" focusable="false">${inner}</svg>`;
}

const STROKE = 'stroke="currentColor" stroke-width="1.6" fill="none" stroke-linecap="round" stroke-linejoin="round"';

/** The six shapes, in contract index order. */
export const WAVEFORM_GLYPHS = [
    // 0 — Sine: one full period of a smooth arch.
    svg(`<path d="M2 8 C5 1.5, 8 1.5, 12 8 S 19 14.5, 22 8" ${STROKE}/>`),

    // 1 — Triangle: peak in the first half, valley in the second.
    svg(`<path d="M2 11 L7 4 L12 12 L17 4 L22 12" ${STROKE}/>`),

    // 2 — Saw Up: two rising ramps with vertical resets.
    svg(`<path d="M2 12 L11 4 L11 12 L20 4 L20 12" ${STROKE}/>`),

    // 3 — Saw Down: two falling ramps with vertical resets.
    svg(`<path d="M2 4 L11 12 L11 4 L20 12 L20 4" ${STROKE}/>`),

    // 4 — Square: two symmetric pulses (rise-fall, fall-rise).
    svg(`<path d="M2 12 L2 4 L12 4 L12 12 L22 12 L22 4" ${STROKE}/>`),

    // 5 — Random S&H: five sample dots at fixed pseudo-random levels.
    svg(
        [
            '<circle cx="3" cy="9" r="1.4" fill="currentColor"/>',
            '<circle cx="8" cy="5" r="1.4" fill="currentColor"/>',
            '<circle cx="12" cy="12" r="1.4" fill="currentColor"/>',
            '<circle cx="17" cy="6" r="1.4" fill="currentColor"/>',
            '<circle cx="21" cy="10" r="1.4" fill="currentColor"/>',
        ].join(''),
    ),
];

/** Short display names, same index order (used as button text under glyphs). */
export const WAVEFORM_NAMES = ['SINE', 'TRI', 'SAW↑', 'SAW↓', 'SQR', 'S&H'];

/** Contract-order label list for hosts that build options generically. */
export function waveformName (index)
{
    return WAVEFORM_NAMES[index] ?? '';
}

/** Extended AIRA / supersaw / chaos glyphs sharing the exact 24x16 mid-band SVG contract. */
export const EXTENDED_WAVEFORM_GLYPHS = Object.freeze({
    supersaw: svg(`<path d="M2 12 L10 4 L10 12 L18 4 L18 12 M5 12 L13 4 L13 12 L21 4 L21 12" ${STROKE}/>`),
    supersqr: svg(`<path d="M2 12 L2 5 L10 5 L10 12 L18 12 L18 5 M5 11 L5 4 L13 4 L13 11 L21 11 L21 4" ${STROKE}/>`),
    supertri: svg(`<path d="M2 11 L6 4 L10 12 L14 4 L18 12 M5 11 L9 4 L13 12 L17 4 L21 12" ${STROKE}/>`),
    chaos: svg(`<path d="M2 8 L4 4 L6 12 L8 5 L10 13 L12 4 L14 11 L16 3 L18 12 L20 6 L22 9" ${STROKE}/>`),
    noisesaw: svg(`<path d="M2 12 L5 6 L6 8 L9 4 L10 7 L12 4 L12 12 L15 6 L16 8 L19 4 L21 7 L21 12" ${STROKE}/>`),
    logicop: svg(`<path d="M2 12 L2 5 L6 5 L6 8 L10 8 L10 4 L14 4 L14 12 L18 12 L18 6 L22 6 L22 12" ${STROKE}/>`),
    fm: svg(`<path d="M2 8 C3.5 3, 5 3, 6 8 C7 13, 8.5 13, 9.5 8 C10.5 3, 12 3, 13.5 8 C15 13, 17 13, 19 8 C20.5 4, 21.5 5, 22 8" ${STROKE}/>`),
    fmsync: svg(`<path d="M2 8 C3.5 3, 5 3, 6.5 8 C8 13, 9.5 13, 11 8 L11 12 L11 4 C13 4, 14.5 13, 16.5 8 C18.5 3, 20.5 3, 22 8" ${STROKE}/>`),
    vowel: svg(`<path d="M5 13 L5 8 A6 5 0 0 1 17 8 L17 9 L19 10 L17 11 L17 13 M10 7 L13 7" ${STROKE}/>`),
    cowbell: svg(`<path d="M8 5 L16 5 L18 13 L6 13 Z M10 5 L10 3 L14 3 L14 5" ${STROKE}/>`),
});

const WAVEFORM_GLYPH_ALIASES = Object.freeze({
    SINE: WAVEFORM_GLYPHS[0],
    SIN: WAVEFORM_GLYPHS[0],
    TRI: WAVEFORM_GLYPHS[1],
    SAW: WAVEFORM_GLYPHS[2],
    'SAW↑': WAVEFORM_GLYPHS[2],
    'SAW↓': WAVEFORM_GLYPHS[3],
    RAMP: WAVEFORM_GLYPHS[3],
    SQR: WAVEFORM_GLYPHS[4],
    PULSE: WAVEFORM_GLYPHS[4],
    'S&H': WAVEFORM_GLYPHS[5],
    SH: WAVEFORM_GLYPHS[5],
    RND: WAVEFORM_GLYPHS[5],
    'S-SAW': EXTENDED_WAVEFORM_GLYPHS.supersaw,
    SUPERSAW: EXTENDED_WAVEFORM_GLYPHS.supersaw,
    'S-SQR': EXTENDED_WAVEFORM_GLYPHS.supersqr,
    SUPERSQR: EXTENDED_WAVEFORM_GLYPHS.supersqr,
    'S-TRI': EXTENDED_WAVEFORM_GLYPHS.supertri,
    SUPERTRI: EXTENDED_WAVEFORM_GLYPHS.supertri,
    CHAOS: EXTENDED_WAVEFORM_GLYPHS.chaos,
    'N-SAW': EXTENDED_WAVEFORM_GLYPHS.noisesaw,
    NOISESAW: EXTENDED_WAVEFORM_GLYPHS.noisesaw,
    LOGIC: EXTENDED_WAVEFORM_GLYPHS.logicop,
    FM: EXTENDED_WAVEFORM_GLYPHS.fm,
    'FM+S': EXTENDED_WAVEFORM_GLYPHS.fmsync,
    FMSYNC: EXTENDED_WAVEFORM_GLYPHS.fmsync,
    VOWEL: EXTENDED_WAVEFORM_GLYPHS.vowel,
    CBLL: EXTENDED_WAVEFORM_GLYPHS.cowbell,
    COWBELL: EXTENDED_WAVEFORM_GLYPHS.cowbell,
});

/** Resolves an inline SVG waveform glyph from a discrete option label, or '' if none matches. */
export function resolveWaveformGlyph (label)
{
    return WAVEFORM_GLYPH_ALIASES[String(label ?? '').trim().toUpperCase()] ?? '';
}
