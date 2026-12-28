import '../../Packages/DiagnosticProbe/WebUI/DiagnosticProbeModal.css';
import { createDiagnosticProbeModal } from '../../Packages/DiagnosticProbe/WebUI/DiagnosticProbeModal.js';

const WAVEFORMS = ['sine', 'square', 'sawtooth', 'triangle'];

export function createCanonicalProbeController(bridge, { getLocale = () => 'es' } = {}) {
  let modal = null;
  let audioCtx = null;
  let osc = null;
  let gainNode = null;

  const stopWebTone = () => {
    try { osc?.stop(); } catch {}
    try { osc?.disconnect(); } catch {}
    try { gainNode?.disconnect(); } catch {}
    osc = null;
    gainNode = null;
  };

  const applyTone = (payload) => {
    const enabled = Array.isArray(payload?.enabledIds) && payload.enabledIds.length > 0;
    const freqHz = Number(payload?.frequencyHz || 440);
    const level = Math.max(0, Math.min(1, Number(payload?.volume ?? 0.25)));
    const waveform = Number(payload?.waveform || 0);

    if (bridge?.isNative) {
      void bridge.rpc?.('setDiagnosticProbe', {
        enabled: enabled ? 1 : 0,
        freqHz,
        level,
        waveform,
        mask: Number(payload?.enabledMask || 0),
      });
      return;
    }

    if (!enabled || level <= 0.0001) {
      stopWebTone();
      return;
    }
    const Ctx = typeof window !== 'undefined' && (window.AudioContext || window.webkitAudioContext);
    if (!Ctx) return;
    if (!audioCtx) audioCtx = new Ctx();
    if (audioCtx.state === 'suspended') void audioCtx.resume();
    if (!osc || !gainNode) {
      osc = audioCtx.createOscillator();
      gainNode = audioCtx.createGain();
      osc.connect(gainNode);
      gainNode.connect(audioCtx.destination);
      osc.start();
    }
    osc.type = WAVEFORMS[waveform] || 'sine';
    osc.frequency.setValueAtTime(freqHz, audioCtx.currentTime);
    gainNode.gain.setValueAtTime(level * 0.25, audioCtx.currentTime);
  };

  return {
    open: () => {
      if (!modal) {
        modal = createDiagnosticProbeModal({
          locale: getLocale(),
          destinations: [{ id: 1, label: 'Master Out' }],
          initialVolume: 0.25,
          frequencyHz: 440,
          onChange: applyTone,
          onClose: () => {
            if (bridge?.isNative) void bridge.rpc?.('setDiagnosticProbe', { enabled: 0, freqHz: 440, level: 0 });
            else stopWebTone();
          },
        });
      }
      modal.open();
    },
    setLocale: (loc) => modal?.setLocale?.(loc),
    destroy: () => {
      stopWebTone();
      if (audioCtx) { void audioCtx.close?.(); audioCtx = null; }
      modal?.destroy?.();
      modal = null;
    },
  };
}
