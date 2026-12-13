/*
 * packages the extension with the same build version as the OrthoDocs server
 * ('X.Y.Z' for a release build, 'X.Y.Z+N.gH[.dirty]' for a development one:
 * src/version.ts), package.json being left untouched. The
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

async function main() {
  // computed first: the files written below are ignored by git anyway
  const { buildVersion } = await import('../src/version.ts');
  const git     = args => execFileSync('git', args, { encoding: 'utf8' });
  const version = buildVersion(git(['describe', '--long']), git(['status', '--porcelain']));
  notices();
  const vsce    = path.join(__dirname, '..', 'node_modules', '@vscode', 'vsce', 'vsce');
  execFileSync(process.execPath, [vsce, 'package', version, '--no-update-package-json', '--no-dependencies', '--out', `orthodocs-openscad-${version}.vsix`], { stdio: 'inherit' });
}

main().catch(error => {
  console.error(error.message);
  process.exit(1);
});
