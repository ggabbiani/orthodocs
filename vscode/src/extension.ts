/*
 * OrthoDocs for OpenSCAD: VSCodium client of the orthodocs-lsp language server
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import { spawn, type ChildProcess } from 'child_process';
import * as fs from 'fs';
import * as os from 'os';
import * as path from 'path';
import * as vscode from 'vscode';
import { LanguageClient, LanguageClientOptions, ServerOptions } from 'vscode-languageclient/node';
import { SERVER, bundled, libraryArgs, locate, previewCommand, rootArgs } from './locate';
import { versionWarning } from './version';

let client: LanguageClient | undefined;
let output: vscode.LogOutputChannel;
//! OpenSCAD windows opened by the preview, by file
const previews = new Map<string, ChildProcess>();

/**
 * the first workspace folder: the server receives it with 'initialize'
 */
function workspaceFolder(): string | undefined {
  const folder = vscode.workspace.workspaceFolders?.[0];
  return folder?.uri.scheme === 'file' ? folder.uri.fsPath : undefined;
}

/**
 * the active file, when local
 */
function activeFile(): string | undefined {
  const document = vscode.window.activeTextEditor?.document;
  return document?.uri.scheme === 'file' ? document.uri.fsPath : undefined;
}

/**
 * true when «file» exists and is executable
 */
function executable(file: string): boolean {
  try {
    fs.accessSync(file, process.platform === 'win32' ? fs.constants.F_OK : fs.constants.X_OK);
    return fs.statSync(file).isFile();
  } catch {
    return false;
  }
}

/**
 * the server executable: the setting when changed, otherwise (Extension
 * Development Host only) the one built in the repository 'build' directory,
 * otherwise the one bundled in a platform package of the extension, then PATH
 * and the installation directories of the OrthoDocs packages
 */
function serverPath(context: vscode.ExtensionContext): string | undefined {
  const setting = vscode.workspace.getConfiguration('orthodocs').get<string>('server.path', SERVER);
  // an empty setting is the default, as for locate()
  if (context.extensionMode === vscode.ExtensionMode.Development && (!setting || setting === SERVER)) {
    const built = path.join(context.extensionPath, '..', 'build', 'bin', SERVER + (process.platform === 'win32' ? '.exe' : ''));
    if (executable(built)) {
      output.info(`development mode: server from the build directory`);
      return built;
    }
    output.warn(`development mode: ${built} not found, searching the installed server`);
  }
  const server = bundled(context.extensionPath, process.platform);
  restoreMode(server);
  const found  = locate(setting, { platform: process.platform, env: process.env, home: os.homedir(), executable }, server);
  if (found === server)
    output.info(`server bundled in the extension`);
  return found;
}

/**
 * the bundled server made executable again when its mode was lost in the
 * package extraction (Linux, macOS)
 */
function restoreMode(server: string) {
  if (process.platform === 'win32' || !fs.existsSync(server) || executable(server))
    return;
  try {
    fs.chmodSync(server, 0o755);
  } catch (error) {
    output.warn(`${server} not executable: ${error}`);
  }
}

/**
 * the orthodocs-lsp command line, from the settings (same names as orthodocs)
 */
function serverOptions(command: string): ServerOptions {
  const config  = vscode.workspace.getConfiguration('orthodocs');
  const args: string[] = [];
  args.push(...rootArgs({ srcRoot: config.get<string>('srcRoot'), docRoot: config.get<string>('docRoot') }, workspaceFolder(), activeFile(), os.homedir()));
  args.push('--decorations', config.get<string>('decorations', '!'));
  args.push('--private', config.get<string>('private', '__'));
  if (config.get<boolean>('unorthodox', false))
    args.push('--unorthodox');
  args.push('--verbosity', config.get<string>('verbosity', 'error'));
  args.push(...libraryArgs(config.get<string[]>('openscad.libraries', []), os.homedir()));
  return { command, args };
}

/**
 * warns when the server comes from a different OrthoDocs build than the
 * extension (i.e. an outdated package, or a development build next to a
 * release): features could be missing
 */
function checkVersion(context: vscode.ExtensionContext) {
  const warning = versionWarning(client?.initializeResult?.serverInfo?.version, context.extension.packageJSON.version as string);
  if (warning)
    vscode.window.showWarningMessage(warning);
}

async function start(context: vscode.ExtensionContext) {
  const command = serverPath(context);
  if (!command) {
    vscode.window.showErrorMessage(`${SERVER} not found: install OrthoDocs or set orthodocs.server.path`);
    return;
  }
  output.info(`starting ${command}`);
  const clientOptions: LanguageClientOptions = {
    documentSelector: [
      { scheme: 'file', language: 'scad' },
      { scheme: 'untitled', language: 'scad' }
    ],
    outputChannel: output
  };
  client = new LanguageClient('orthodocs', 'OrthoDocs', serverOptions(command), clientOptions);
  try {
    await client.start();
    checkVersion(context);
  } catch (error) {
    vscode.window.showErrorMessage(`OrthoDocs language server not started: ${error instanceof Error ? error.message : error}`);
  }
}

async function stop() {
  const old = client;
  client = undefined;
  if (old?.isRunning())
    await old.stop();
}

/**
 * opens the active OpenSCAD file in an OpenSCAD window (saved first): it
 * follows the later saves when 'Automatic Reload and Preview' is enabled there
 */
async function preview() {
  const document = vscode.window.activeTextEditor?.document;
  if (!document || document.languageId !== 'scad')
    return;
  if (document.isUntitled || document.uri.scheme !== 'file') {
    vscode.window.showWarningMessage('Save the file before previewing it in OpenSCAD.');
    return;
  }
  if (document.isDirty && !await document.save())
    return;
  const file = document.uri.fsPath;
  if (previews.has(file)) {
    vscode.window.showInformationMessage(`${path.basename(file)} is already open in OpenSCAD: it is updated at every save when 'Automatic Reload and Preview' is enabled there.`);
    return;
  }
  const setting = vscode.workspace.getConfiguration('orthodocs').get<string>('openscad.command');
  const command = previewCommand(setting, file, { platform: process.platform, env: process.env, home: os.homedir(), executable });
  const failed  = async (reason: string) => {
    const choice = await vscode.window.showErrorMessage(`OpenSCAD preview: ${reason}`, 'Open Settings');
    if (choice)
      vscode.commands.executeCommand('workbench.action.openSettings', 'orthodocs.openscad.command');
  };
  if (!command) {
    await failed(`'${setting || 'openscad'}' not found: install OpenSCAD or set orthodocs.openscad.command`);
    return;
  }
  output.info(`preview: ${command.command} ${command.args.join(' ')}`);
  // detached: the window survives the editor
  const child = spawn(command.command, command.args, { cwd: path.dirname(file), detached: true, stdio: 'ignore' });
  previews.set(file, child);
  child.on('exit', () => previews.delete(file));
  child.on('error', error => {
    previews.delete(file);
    failed(error.message);
  });
  child.unref();
}

export async function activate(context: vscode.ExtensionContext) {
  output = vscode.window.createOutputChannel('OrthoDocs', { log: true });
  context.subscriptions.push(output);
  context.subscriptions.push(vscode.commands.registerCommand('orthodocs.preview', preview));
  // i.e. after rebuilding or updating orthodocs-lsp
  context.subscriptions.push(vscode.commands.registerCommand('orthodocs.restart', async () => {
    await stop();
    await start(context);
  }));
  // options are passed on the command line: restart on any change
  context.subscriptions.push(vscode.workspace.onDidChangeConfiguration(async event => {
    // the client settings don't concern the server
    if (event.affectsConfiguration('orthodocs') && !event.affectsConfiguration('orthodocs.trace') && !event.affectsConfiguration('orthodocs.openscad.command')) {
      await stop();
      await start(context);
    }
  }));
  await start(context);
}

export async function deactivate() {
  await stop();
}
