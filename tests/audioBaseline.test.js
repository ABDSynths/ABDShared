import { describe, expect, it } from 'vitest';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {
  parseAudioBaselineArgs,
  resolveBaselineJsonPath,
} from '../Scripts/audit/audio_baseline.mjs';

describe('audio_baseline CLI helpers', () => {
  it('parses capture, check, all, workspace and build-if-missing flags', () => {
    expect(parseAudioBaselineArgs(['--all', '--capture', '--build-if-missing'])).toEqual({
      repo: '.',
      all: true,
      mode: 'capture',
      workspace: '',
      buildIfMissing: true,
    });
    expect(parseAudioBaselineArgs(['--repo', 'ABDPro008', '--check', '--workspace', 'W'])).toEqual({
      repo: 'ABDPro008',
      all: false,
      mode: 'check',
      workspace: 'W',
      buildIfMissing: false,
    });
  });

  it('resolves existing tests/fixtures vs Tests/fixtures casing', () => {
    const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'abd-ab-'));
    try {
      const lower = path.join(tmp, 'r1');
      fs.mkdirSync(path.join(lower, 'tests', 'fixtures'), { recursive: true });
      expect(resolveBaselineJsonPath(lower).replace(/\\/g, '/')).toMatch(/\/tests\/fixtures\/audio_baseline\.json$/);

      const upper = path.join(tmp, 'r2');
      fs.mkdirSync(path.join(upper, 'Tests', 'fixtures'), { recursive: true });
      expect(resolveBaselineJsonPath(upper).replace(/\\/g, '/')).toMatch(/\/Tests\/fixtures\/audio_baseline\.json$/);
    } finally {
      fs.rmSync(tmp, { recursive: true, force: true });
    }
  });
});
