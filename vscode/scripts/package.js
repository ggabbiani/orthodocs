/*
 * packages the extension with the same build version as the OrthoDocs server
 * ('X.Y.Z' for a release build, 'X.Y.Z+N.gH[.dirty]' for a development one:
 * src/version.ts), package.json being left untouched. The
 * licenses of the dependencies bundled in out/extension.js are collected in
 * THIRD-PARTY-NOTICES.txt, packaged too.
 *
 *   node scripts/package.js                                  generic package
 *   node scripts/package.js --target «platform» --server «orthodocs-lsp path»
 *
 * The generic package searches the installed server. A platform package
 * (i.e. linux-x64, win32-x64, darwin-arm64) bundles the given server in
 * server/, found there by the extension before any installed one.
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
const { parseArgs } = require('util');

const ROOT    = path.join(__dirname, '..');
// where the extension looks for its bundled server (src/locate.ts)
const SERVERS = path.join(ROOT, 'server');

/*
 * the production dependencies (the bundled ones) from package-lock.json,
 * with their license files
 */
function notices() {
  const root  = ROOT;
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
  const { values } = parseArgs({ options: { target: { type: 'string' }, server: { type: 'string' } } });
  if (!values.target !== !values.server)
    throw new Error('--target and --server go together');
  // computed first: the files written below are ignored by git anyway
  const { buildVersion } = await import('../src/version.ts');
  const git     = args => execFileSync('git', args, { encoding: 'utf8' });
  const version = buildVersion(git(['describe', '--long']), git(['status', '--porcelain']));
  notices();
  // only the server of this package in server/, executable (artifacts lose the mode)
  fs.rmSync(SERVERS, { recursive: true, force: true });
  const args    = ['package', version, '--no-update-package-json', '--no-dependencies'];
  let   out     = `orthodocs-openscad-${version}.vsix`;
  if (values.target) {
    const server = path.join(SERVERS, path.basename(values.server));
    fs.mkdirSync(SERVERS);
    fs.copyFileSync(values.server, server);
    fs.chmodSync(server, 0o755);
    args.push('--target', values.target);
    out = `orthodocs-openscad-${values.target}-${version}.vsix`;
  }
  const vsce    = path.join(ROOT, 'node_modules', '@vscode', 'vsce', 'vsce');
  try {
    execFileSync(process.execPath, [vsce, ...args, '--out', out], { stdio: 'inherit', cwd: ROOT });
  } finally {
    fs.rmSync(SERVERS, { recursive: true, force: true });
  }
}

main().catch(error => {
  console.error(error.message);
  process.exit(1);
});
