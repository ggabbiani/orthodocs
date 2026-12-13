/*
 * build version tests (node --test)
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { buildVersion, versionWarning } from '../src/version.ts';

const CLEAN = '';
const DIRTY = ' M TODO.md\n?? notes.txt\n';

test('release build: on the tag, clean working tree', () => {
  assert.equal(buildVersion('v1.11.0-0-g0aca533', CLEAN), '1.11.0');
  assert.equal(buildVersion('v1.11.0-0-g0aca533\n', '\n'), '1.11.0');
});

test('development build: on the tag, working tree not clean', () => {
  assert.equal(buildVersion('v1.11.0-0-g0aca533', DIRTY), '1.11.0+0.g0aca533.dirty');
});

test('development build: commits after the tag', () => {
  assert.equal(buildVersion('v1.11.0-7-g47ab470', CLEAN), '1.11.0+7.g47ab470');
  assert.equal(buildVersion('v1.11.0-7-g47ab470', DIRTY), '1.11.0+7.g47ab470.dirty');
});

test('unexpected describe output', () => {
  assert.throws(() => buildVersion('v1.11-0-g0aca533', CLEAN));
  assert.throws(() => buildVersion('v1.11.0', CLEAN));
});

test('no warning when the versions match or the check does not apply', () => {
  assert.equal(versionWarning('1.11.0', '1.11.0'), undefined);
  assert.equal(versionWarning('1.11.0+7.g47ab470', '1.11.0+7.g47ab470'), undefined);
  assert.equal(versionWarning('1.11.0+7.g47ab470', '0.0.0'), undefined);
  assert.equal(versionWarning(undefined, '1.11.0'), undefined);
});

test('different releases', () => {
  assert.match(versionWarning('1.10.0', '1.11.0')!, /install the matching OrthoDocs release/);
});

test('a development build on either side', () => {
  assert.match(versionWarning('1.11.0+7.g47ab470', '1.11.0')!, /come from different builds/);
  assert.match(versionWarning('1.11.0', '1.11.0+7.g47ab470.dirty')!, /come from different builds/);
  assert.match(versionWarning('1.11.0+7.g47ab470', '1.11.0+8.gd1fb94e')!, /come from different builds/);
});
