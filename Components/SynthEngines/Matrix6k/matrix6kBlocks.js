/**
 * ABDShared — Components/SynthEngines/Matrix6k/matrix6kBlocks.js
 * Block rows & suprablocks export for UnitKit v3 faceplate rendering.
 * Strictly < 40 lines.
 */

import { MATRIX6K_ROW_1, MATRIX6K_ROW_2, MATRIX6K_ROW_3, MATRIX6K_SUPRABLOCKS } from './matrix6kBlockCatalog.js';

export { MATRIX6K_SUPRABLOCKS };

export const MATRIX6K_BLOCK_ROWS = Object.freeze([
  { row: 'osc-vcf', sections: MATRIX6K_ROW_1 },
  { row: 'modulators', sections: MATRIX6K_ROW_2 },
  { row: 'tracking-fixed', sections: MATRIX6K_ROW_3 },
]);

export function buildMatrix6kBlocks() {
  return MATRIX6K_BLOCK_ROWS.flatMap((row) => row.sections);
}
