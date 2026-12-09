/*
 * OpenSCAD preview command tests (node --test)
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { previewCommand, splitCommand, type Environment } from '../src/locate.ts';

// an environment where only «files» exist
function environment(platform: string, env: Record<string, string>, files: string[]): Environment {
  return { platform, env, home: platform === 'win32' ? 'C:\\Users\\me' : '/home/me', executable: f => files.includes(f) };
}

const FILE = '/src/a b.scad';

test('command line split: blanks, quotes, Windows paths', () => {
  assert.deepEqual(splitCommand('openscad  --enable=all\t-q'), ['openscad', '--enable=all', '-q']);
  assert.deepEqual(splitCommand('"C:\\Program Files\\OpenSCAD\\openscad.exe" --x'), ['C:\\Program Files\\OpenSCAD\\openscad.exe', '--x']);
  assert.deepEqual(splitCommand("a 'b c' \"\" d"), ['a', 'b c', '', 'd']);
  assert.deepEqual(splitCommand('   '), []);
});

test('default command: PATH, file appended', () => {
  const e = environment('linux', { PATH: '/bin:/usr/bin' }, ['/usr/bin/openscad']);
  for (const setting of [undefined, '', 'openscad'])
    assert.deepEqual(previewCommand(setting, FILE, e), { command: '/usr/bin/openscad', args: [FILE] });
});

test('flags kept, file placeholder replaced', () => {
  const e = environment('linux', { PATH: '/usr/bin' }, ['/usr/bin/openscad', '/usr/bin/flatpak']);
  assert.deepEqual(previewCommand('openscad --enable=all', FILE, e), { command: '/usr/bin/openscad', args: ['--enable=all', FILE] });
  assert.deepEqual(previewCommand('flatpak run org.openscad.OpenSCAD ${file} --x', FILE, e), { command: '/usr/bin/flatpak', args: ['run', 'org.openscad.OpenSCAD', FILE, '--x'] });
  assert.deepEqual(previewCommand('openscad --file=${file}', FILE, e), { command: '/usr/bin/openscad', args: ['--file=' + FILE] });
});

test('a path is used as it is, when executable', () => {
  const e = environment('linux', { PATH: '/usr/bin' }, ['/home/me/openscad/build/openscad']);
  assert.deepEqual(previewCommand('/home/me/openscad/build/openscad', FILE, e), { command: '/home/me/openscad/build/openscad', args: [FILE] });
  assert.equal(previewCommand('/nowhere/openscad', FILE, e), undefined);
});

test('default command not in PATH: installation directories', () => {
  assert.deepEqual(previewCommand(undefined, FILE, environment('darwin', { PATH: '/usr/bin' }, ['/Applications/OpenSCAD.app/Contents/MacOS/OpenSCAD'])),
    { command: '/Applications/OpenSCAD.app/Contents/MacOS/OpenSCAD', args: [FILE] });
  assert.deepEqual(previewCommand(undefined, 'C:\\a.scad', environment('win32', { PATH: 'C:\\Windows', PROGRAMFILES: 'C:\\Program Files' }, ['C:\\Program Files\\OpenSCAD\\openscad.exe'])),
    { command: 'C:\\Program Files\\OpenSCAD\\openscad.exe', args: ['C:\\a.scad'] });
  assert.deepEqual(previewCommand(undefined, FILE, environment('linux', { PATH: '/usr/bin' }, ['/var/lib/flatpak/exports/bin/org.openscad.OpenSCAD'])),
    { command: '/var/lib/flatpak/exports/bin/org.openscad.OpenSCAD', args: [FILE] });
  // only the default command is searched there
  assert.equal(previewCommand('other', FILE, environment('linux', { PATH: '/usr/bin' }, ['/var/lib/flatpak/exports/bin/org.openscad.OpenSCAD'])), undefined);
});
