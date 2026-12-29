// @vitest-environment jsdom
import { describe, expect, it } from 'vitest';
import { createUniversalSynthWorkletProcessorClass, encodeUtf8 } from '../Utils/Wasm/universalSynthWorklet.js';

describe('universalSynthWorklet Program Change state sync', () => {
  it('posts STATE_JSON after abd_wasm_process drains queued 0xC0 Program Change', () => {
    const posted = [];
    class BaseProc {
      constructor() {
        this.port = { onmessage: null, postMessage: (m) => posted.push(m) };
      }
    }
    const Proc = createUniversalSynthWorkletProcessorClass(BaseProc);
    const proc = new Proc();

    const mem = new ArrayBuffer(4096);
    const u8 = new Uint8Array(mem);
    let queuedPc = -1;
    let currentJson = '{"params":{"lpf_cutoff":800},"presetName":"Init"}';

    proc.wasm = {
      memory: { buffer: mem },
      abd_wasm_handle_raw_midi: (_h, ptr, len) => {
        if (len >= 2 && (u8[ptr] & 0xf0) === 0xc0) queuedPc = u8[ptr + 1];
      },
      abd_wasm_process: () => {
        if (queuedPc === 3) {
          currentJson = '{"params":{"lpf_cutoff":4200},"presetName":"Preset 4"}';
          queuedPc = -1;
        }
      },
      abd_wasm_get_state_json: () => {
        const bytes = encodeUtf8(currentJson);
        const ptr = 2048;
        u8.set(bytes, ptr);
        u8[ptr + bytes.length] = 0;
        return ptr;
      },
    };
    proc.isReady = true;
    proc.handle = 1;
    proc.HEAPU8 = u8;
    proc.HEAPF32 = new Float32Array(mem);
    proc.midiPtr = 64;
    proc.outLPtr = 256;
    proc.outRPtr = 1024;

    proc.handleMessage({ type: 'RAW_MIDI', bytes: [0xc0, 3] });
    expect(posted.length).toBe(0);

    proc.process(null, [[new Float32Array(128), new Float32Array(128)]]);
    const syncMsg = posted.find((m) => m.type === 'STATE_JSON');
    expect(syncMsg).toBeTruthy();
    expect(JSON.parse(syncMsg.stateJson)).toEqual({
      params: { lpf_cutoff: 4200 },
      presetName: 'Preset 4',
    });
  });
});
