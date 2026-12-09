/*
 * packages the extension with the same version as OrthoDocs: the last git
 * version tag (as CMake does), package.json being left untouched. The
 * licenses of the dependencies bundled in out/extension.js are collected in
 * THIRD-PARTY-NOTICES.txt, packaged too.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

const { execFileSync } = require('child_process');
const fs   = require('fs');
const path = require('path');

const tag     = execFileSync('git', ['describe', '--abbrev=0'], { encoding: 'utf8' }).trim();
const match   = /^v(\d+\.\d+\.\d+)$/.exec(tag);
if (!match) {
  console.error(`unexpected version tag '${tag}'`);
  process.exit(1);
}
const version = match[1];
/*
 * the production dependencies (the bundled ones) from package-lock.json,
 * with their license files
 */
function notices() {
  const root  = path.join(__dirname, '..');
  const lock  = JSON.parse(fs.readFileSync(path.join(root, 'package-lock.json'), 'utf8'));
  const parts = [
    'Third-party software bundled in this extension (out/extension.js)',
    '=================================================================='
  ];
  for (const [key, pkg] of Object.entries(lock.packages).sort(([a], [b]) => a.localeCompare(b))) {
    if (!key || pkg.dev)
      continue;
    const dir   = path.join(root, key);
    const name  = key.slice(key.lastIndexOf('node_modules/') + 'node_modules/'.length);
    const file  = fs.readdirSync(dir).find(f => /^(licen[cs]e|copying)/i.test(f));
    parts.push('', `${name} ${pkg.version} (${pkg.license})`, '-'.repeat(40));
    parts.push(file ? fs.readFileSync(path.join(dir, file), 'utf8').trim() : `License: ${pkg.license}`);
  }
  fs.writeFileSync(path.join(root, 'THIRD-PARTY-NOTICES.txt'), parts.join('\n') + '\n');
}

notices();
const vsce    = path.join(__dirname, '..', 'node_modules', '@vscode', 'vsce', 'vsce');
execFileSync(process.execPath, [vsce, 'package', version, '--no-update-package-json', '--no-dependencies', '--out', `orthodocs-openscad-${version}.vsix`], { stdio: 'inherit' });
