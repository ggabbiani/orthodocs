/*
 * orthodocs-lsp lookup: independent from VSCodium, for testing
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import * as path from 'path';

export const SERVER = 'orthodocs-lsp';

export interface Environment {
  platform:   string;                               // process.platform
  env:        Record<string, string | undefined>;   // process.env
  home:       string;                               // os.homedir()
  executable: (file: string) => boolean;            // file exists and runs
}

/**
 * where the OrthoDocs packages install the server: per-user installations
 * first, system-wide ones after. Needed when PATH doesn't contain them, i.e.
 * on macOS, where applications started from the Finder ignore /etc/paths.d.
 */
export function installed(e: Environment): string[] {
  const p = e.platform === 'win32' ? path.win32 : path.posix;
  switch (e.platform) {
    case 'win32': {
      const exe = SERVER + '.exe';
      return [
        ...(e.env.LOCALAPPDATA ? [p.join(e.env.LOCALAPPDATA, 'OrthoDocs', 'bin', exe)] : []),
        ...(e.env.PROGRAMFILES ? [p.join(e.env.PROGRAMFILES, 'OrthoDocs', 'bin', exe)] : [])
      ];
    }
    case 'darwin':
      return [p.join(e.home, '.local', 'bin', SERVER), p.join('/opt', 'OrthoDocs', 'bin', SERVER)];
    default:
      return [p.join(e.home, '.local', 'bin', SERVER)];
  }
}

/**
 * «command» searched in PATH
 */
export function inPath(command: string, e: Environment): string | undefined {
  const p          = e.platform === 'win32' ? path.win32 : path.posix;
  const extensions = e.platform === 'win32' ? (e.env.PATHEXT ?? '.EXE').split(';') : [''];
  for (const dir of (e.env.PATH ?? '').split(p.delimiter).filter(d => d))
    for (const ext of extensions) {
      const file = p.join(dir, command + ext);
      if (e.executable(file))
        return file;
    }
  return undefined;
}

/**
 * the server executable: the «setting» when changed, otherwise PATH and then
 * the installation directories of the OrthoDocs packages
 */
export function locate(setting: string | undefined, e: Environment): string | undefined {
  if (setting && setting !== SERVER)
    return setting;
  return inPath(SERVER, e) ?? installed(e).find(e.executable);
}
