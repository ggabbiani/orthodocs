/*
 * orthodocs-lsp lookup tests (node --test)
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { bundled, libraryArgs, locate, rootArgs, type Environment } from '../src/locate.ts';

// an environment where only «files» exist
function environment(platform: string, env: Record<string, string>, files: string[]): Environment {
  return { platform, env, home: platform === 'win32' ? 'C:\\Users\\me' : '/home/me', executable: f => files.includes(f) };
}

test('a changed setting wins', () => {
  assert.equal(locate('/opt/custom/orthodocs-lsp', environment('linux', { PATH: '/usr/bin' }, ['/usr/bin/orthodocs-lsp'])), '/opt/custom/orthodocs-lsp');
});

test('default or empty setting: PATH first', () => {
  const e = environment('linux', { PATH: '/bin:/usr/bin' }, ['/usr/bin/orthodocs-lsp', '/home/me/.local/bin/orthodocs-lsp']);
  assert.equal(locate('orthodocs-lsp', e), '/usr/bin/orthodocs-lsp');
  assert.equal(locate('', e), '/usr/bin/orthodocs-lsp');
  assert.equal(locate(undefined, e), '/usr/bin/orthodocs-lsp');
});

test('linux: per-user installation when not in PATH', () => {
  assert.equal(locate('orthodocs-lsp', environment('linux', { PATH: '/usr/bin' }, ['/home/me/.local/bin/orthodocs-lsp'])), '/home/me/.local/bin/orthodocs-lsp');
});

test('macOS: per-user installation, then /opt/OrthoDocs', () => {
  const both = environment('darwin', { PATH: '/usr/bin:/bin' }, ['/home/me/.local/bin/orthodocs-lsp', '/opt/OrthoDocs/bin/orthodocs-lsp']);
  assert.equal(locate('orthodocs-lsp', both), '/home/me/.local/bin/orthodocs-lsp');
  const system = environment('darwin', { PATH: '/usr/bin:/bin' }, ['/opt/OrthoDocs/bin/orthodocs-lsp']);
  assert.equal(locate('orthodocs-lsp', system), '/opt/OrthoDocs/bin/orthodocs-lsp');
});

test('windows: PATH with PATHEXT, then per-user, then system-wide installation', () => {
  const env = { PATH: 'C:\\Windows;C:\\Tools', PATHEXT: '.COM;.EXE', LOCALAPPDATA: 'C:\\Users\\me\\AppData\\Local', PROGRAMFILES: 'C:\\Program Files' };
  const user   = 'C:\\Users\\me\\AppData\\Local\\OrthoDocs\\bin\\orthodocs-lsp.exe';
  const system = 'C:\\Program Files\\OrthoDocs\\bin\\orthodocs-lsp.exe';
  assert.equal(locate('orthodocs-lsp', environment('win32', env, ['C:\\Tools\\orthodocs-lsp.EXE', user, system])), 'C:\\Tools\\orthodocs-lsp.EXE');
  assert.equal(locate('orthodocs-lsp', environment('win32', env, [user, system])), user);
  assert.equal(locate('orthodocs-lsp', environment('win32', env, [system])), system);
});

test('not found', () => {
  assert.equal(locate('orthodocs-lsp', environment('linux', { PATH: '/usr/bin' }, [])), undefined);
});

test('library directories: one --lib-path each, home expanded, empty skipped', () => {
  assert.deepEqual(libraryArgs(undefined, '/home/me'), []);
  assert.deepEqual(libraryArgs(['~/scad', ' ', '/opt/libs', '~'], '/home/me'),
    ['--lib-path', '/home/me/scad', '--lib-path', '/opt/libs', '--lib-path', '/home/me']);
  assert.deepEqual(libraryArgs(['~user/libs'], '/home/me'), ['--lib-path', '~user/libs']);  // other users not expanded
});

test('source and document roots: relative to the workspace folder', () => {
  // empty settings: the server takes the workspace folder
  assert.deepEqual(rootArgs({}, '/ws', '/ws/a/f.scad', '/home/me'), []);
  assert.deepEqual(rootArgs({ srcRoot: ' ', docRoot: '' }, '/ws', undefined, '/home/me'), []);
  assert.deepEqual(rootArgs({ srcRoot: 'lib/OFL', docRoot: 'docs/api-docs' }, '/ws', undefined, '/home/me'),
    ['--src-root', '/ws/lib/OFL', '--doc-root', '/ws/docs/api-docs']);
  assert.deepEqual(rootArgs({ srcRoot: '/opt/src', docRoot: '~/docs' }, '/ws', undefined, '/home/me'),
    ['--src-root', '/opt/src', '--doc-root', '/home/me/docs']);
  // no folder: the directory of the active file as source root
  assert.deepEqual(rootArgs({ docRoot: '/d' }, undefined, '/tmp/x/f.scad', '/home/me'), ['--src-root', '/tmp/x', '--doc-root', '/d']);
  assert.deepEqual(rootArgs({}, undefined, undefined, '/home/me'), []);
});

test('bundled server: path by platform', () => {
  assert.equal(bundled('/home/me/.vscode-oss/extensions/x', 'linux'), '/home/me/.vscode-oss/extensions/x/server/orthodocs-lsp');
  assert.equal(bundled('C:\\Users\\me\\.vscode\\extensions\\x', 'win32'), 'C:\\Users\\me\\.vscode\\extensions\\x\\server\\orthodocs-lsp.exe');
});

test('bundled server: before PATH and the packages, after a changed setting', () => {
  const server = '/ext/server/orthodocs-lsp';
  const e = environment('linux', { PATH: '/usr/bin' }, ['/usr/bin/orthodocs-lsp', server]);
  assert.equal(locate('orthodocs-lsp', e, server), server);
  assert.equal(locate(undefined, e, server), server);
  assert.equal(locate('/opt/custom/orthodocs-lsp', e, server), '/opt/custom/orthodocs-lsp');
});

test('generic package: no bundled server, the installed one', () => {
  const e = environment('linux', { PATH: '/usr/bin' }, ['/usr/bin/orthodocs-lsp']);
  assert.equal(locate('orthodocs-lsp', e, '/ext/server/orthodocs-lsp'), '/usr/bin/orthodocs-lsp');
});
