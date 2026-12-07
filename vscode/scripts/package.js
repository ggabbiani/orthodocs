/*
 * packages the extension with the same version as OrthoDocs: the last git
 * version tag (as CMake does), package.json being left untouched.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

const { execFileSync } = require('child_process');
const path = require('path');

const tag     = execFileSync('git', ['describe', '--abbrev=0'], { encoding: 'utf8' }).trim();
const match   = /^v(\d+\.\d+\.\d+)$/.exec(tag);
if (!match) {
  console.error(`unexpected version tag '${tag}'`);
  process.exit(1);
}
const version = match[1];
const vsce    = path.join(__dirname, '..', 'node_modules', '@vscode', 'vsce', 'vsce');
execFileSync(process.execPath, [vsce, 'package', version, '--no-update-package-json', '--no-dependencies', '--out', `orthodocs-openscad-${version}.vsix`], { stdio: 'inherit' });
