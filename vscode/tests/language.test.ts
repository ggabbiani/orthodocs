/*
 * language configuration tests (node --test)
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2027, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

type Pattern = string | { pattern: string, flags?: string };
const { wordPattern } = JSON.parse(readFileSync(new URL('../language-configuration.json', import.meta.url), 'utf8')) as { wordPattern: Pattern };

/**
 * the words of «line» for the editor, that adds the 'g' flag
 */
function words(line: string): string[] {
  const { pattern, flags = '' } = typeof wordPattern === 'string' ? { pattern: wordPattern } : wordPattern;
  return line.match(new RegExp(pattern, flags + 'g')) ?? [];
}

// without the 'u' flag '\p{L}' is not a letter: the names are split and the
// editor doesn't suggest them again after Esc
test('the names are whole words', () => {
  for (const name of ['fl_cy', 'fl_cylinder', 'FL_ADD', '__private__', 'M3x10', '$fn', '$fl_filament', 'larghezza_metà'])
    assert.deepEqual(words(name), [name]);
});

test('the words of a statement', () => {
  assert.deepEqual(words('x = FL_AD; fl_cylinder(h=1.5,$fn=n);'), ['x', 'FL_AD', 'fl_cylinder', 'h', '1.5', '$fn', 'n']);
});
