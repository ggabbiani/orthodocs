/*
 * orthodocs-lsp and OpenSCAD lookup: independent from VSCodium, for testing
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
 * the server bundled in a platform package of the extension (installed in
 * «extensionPath»), whether present or not (scripts/package.js)
 */
export function bundled(extensionPath: string, platform: string): string {
  const p = platform === 'win32' ? path.win32 : path.posix;
  return p.join(extensionPath, 'server', SERVER + (platform === 'win32' ? '.exe' : ''));
}

/**
 * the server executable: the «setting» when changed, otherwise the «server»
 * bundled in the extension (same build as the extension), then PATH and the
 * installation directories of the OrthoDocs packages (generic package)
 */
export function locate(setting: string | undefined, e: Environment, server?: string): string | undefined {
  if (setting && setting !== SERVER)
    return setting;
  if (server && e.executable(server))
    return server;
  return inPath(SERVER, e) ?? installed(e).find(e.executable);
}

export const OPENSCAD = 'openscad';

/**
 * where the OpenSCAD installers put the executable, for the default command
 * when not in PATH
 */
export function openscadInstalled(e: Environment): string[] {
  const p = e.platform === 'win32' ? path.win32 : path.posix;
  switch (e.platform) {
    case 'win32':
      return e.env.PROGRAMFILES ? [p.join(e.env.PROGRAMFILES, 'OpenSCAD', 'openscad.exe')] : [];
    case 'darwin':
      return ['/Applications/OpenSCAD.app/Contents/MacOS/OpenSCAD'];
    default:
      // flatpak, per-user and system-wide
      return [
        p.join(e.home, '.local', 'share', 'flatpak', 'exports', 'bin', 'org.openscad.OpenSCAD'),
        '/var/lib/flatpak/exports/bin/org.openscad.OpenSCAD'
      ];
  }
}

/**
 * splits a command line in its arguments: separated by blanks, grouped by
 * double or single quotes (backslashes are kept, as in Windows paths)
 */
export function splitCommand(command: string): string[] {
  const result: string[] = [];
  let current = '';
  let quote: string | undefined;
  let any = false;  // an argument is open, possibly empty ('""')
  for (const c of command) {
    if (quote) {
      if (c === quote)
        quote = undefined;
      else
        current += c;
    } else if (c === '"' || c === "'") {
      quote = c;
      any   = true;
    } else if (c === ' ' || c === '\t') {
      if (any)
        result.push(current);
      current = '';
      any     = false;
    } else {
      current += c;
      any     = true;
    }
  }
  if (any)
    result.push(current);
  return result;
}

export interface Command {
  command:  string;
  args:     string[];
}

/**
 * the command previewing «file» from the «setting» (the whole command line,
 * flags included): the file replaces '${file}' when present, it is appended
 * otherwise. A command without a path is searched in PATH (and, for the
 * default one, in the OpenSCAD installation directories); undefined when not
 * found.
 */
export function previewCommand(setting: string | undefined, file: string, e: Environment): Command | undefined {
  const words = splitCommand(setting ?? '');
  if (!words.length)
    words.push(OPENSCAD);
  let [command, ...args] = words;
  if (args.some(a => a.includes('${file}')))
    args = args.map(a => a.split('${file}').join(file));
  else
    args.push(file);
  if (command.includes('/') || (e.platform === 'win32' && command.includes('\\')))
    return e.executable(command) ? { command, args } : undefined;
  const found = inPath(command, e) ?? (command === OPENSCAD ? openscadInstalled(e).find(e.executable) : undefined);
  return found ? { command: found, args } : undefined;
}

// a leading '~' is the home directory (not '~user')
function expandHome(directory: string, home: string): string {
  return directory === '~' ? home
    : /^~[\\/]/.test(directory) ? path.join(home, directory.slice(2))
    : directory;
}

/**
 * the server arguments for the library directories of the setting: a
 * leading '~' is the home directory, empty entries are skipped
 */
export function libraryArgs(setting: readonly string[] | undefined, home: string): string[] {
  const result: string[] = [];
  for (const entry of setting ?? []) {
    const directory = entry.trim();
    if (directory)
      result.push('--lib-path', expandHome(directory, home));
  }
  return result;
}

/**
 * the server arguments for the source and document roots of the settings
 * (same meaning as the orthodocs options): relative to the workspace
 * «folder», a leading '~' is the home directory, empty settings are skipped.
 * Without the source root setting the server takes the workspace folder;
 * without a folder, the directory of the «active» file (if any) is passed.
 */
export function rootArgs(settings: { srcRoot?: string; docRoot?: string }, folder: string | undefined, active: string | undefined, home: string): string[] {
  const result: string[] = [];
  const resolve = (setting: string) => {
    const directory = expandHome(setting, home);
    return folder && !path.isAbsolute(directory) ? path.join(folder, directory) : directory;
  };
  const srcRoot = settings.srcRoot?.trim();
  if (srcRoot)
    result.push('--src-root', resolve(srcRoot));
  else if (!folder && active)
    result.push('--src-root', path.dirname(active));
  const docRoot = settings.docRoot?.trim();
  if (docRoot)
    result.push('--doc-root', resolve(docRoot));
  return result;
}
