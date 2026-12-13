/*
 * build versions of the server and of the extension: independent from
 * VSCodium, for testing (see docs/design/version-strings.md)
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

/**
 * the build version from 'git describe --long' («tag»-«N»-g«H») and
 * 'git status --porcelain', with the same rule as the server
 * (cmake-sdk GitCommitHeader.cmake):
 *
 * - 'X.Y.Z' for a release build: N = 0 and a clean working tree;
 * - 'X.Y.Z+N.gH' for any other build, followed by '.dirty' for a working
 *   tree not clean.
 */
export function buildVersion(describe: string, status: string): string {
  const match = /^v(\d+\.\d+\.\d+)-(\d+)-g([0-9a-f]+)$/.exec(describe.trim());
  if (!match)
    throw new Error(`unexpected 'git describe --long' output '${describe.trim()}'`);
  const [, version, distance, hash] = match;
  const dirty = status.trim() !== '';
  if (distance === '0' && !dirty)
    return version;
  return `${version}+${distance}.g${hash}${dirty ? '.dirty' : ''}`;
}

/**
 * the warning to show when the server and the extension come from different
 * builds, undefined when they match or the check doesn't apply (extension
 * from the Extension Development Host, server version unknown)
 */
export function versionWarning(server: string | undefined, extension: string): string | undefined {
  if (extension === '0.0.0' || !server || server === extension)
    return undefined;
  if (server.includes('+') || extension.includes('+'))
    return `orthodocs-lsp ${server} and the extension ${extension} come from different builds: install both from the same build.`;
  return `orthodocs-lsp ${server} differs from the extension ${extension}: please install the matching OrthoDocs release.`;
}
