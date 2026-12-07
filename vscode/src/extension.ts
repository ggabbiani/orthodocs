/*
 * OrthoDocs for OpenSCAD: VSCodium client of the orthodocs-lsp language server
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import * as fs from 'fs';
import * as os from 'os';
import * as path from 'path';
import * as vscode from 'vscode';
import { LanguageClient, LanguageClientOptions, ServerOptions } from 'vscode-languageclient/node';
import { SERVER, locate } from './locate';

let client: LanguageClient | undefined;
let output: vscode.LogOutputChannel;

/**
 * source root: the first workspace folder, or the directory of the active
 * file when no folder is open
 */
function sourceRoot(): string | undefined {
  const folder = vscode.workspace.workspaceFolders?.[0];
  if (folder?.uri.scheme === 'file')
    return folder.uri.fsPath;
  const document = vscode.window.activeTextEditor?.document;
  if (document?.uri.scheme === 'file')
    return path.dirname(document.uri.fsPath);
  return undefined;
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
 * the server executable: the setting when changed, otherwise PATH and then
 * the installation directories of the OrthoDocs packages
 */
function serverPath(): string | undefined {
  const setting = vscode.workspace.getConfiguration('orthodocs').get<string>('server.path', SERVER);
  return locate(setting, { platform: process.platform, env: process.env, home: os.homedir(), executable });
}

/**
 * the orthodocs-lsp command line, from the settings (same names as orthodocs)
 */
function serverOptions(command: string): ServerOptions {
  const config  = vscode.workspace.getConfiguration('orthodocs');
  const args: string[] = [];
  const root    = sourceRoot();
  if (root)
    args.push('--src-root', root);
  args.push('--decorations', config.get<string>('decorations', '!'));
  args.push('--private', config.get<string>('private', '__'));
  if (config.get<boolean>('unorthodox', false))
    args.push('--unorthodox');
  args.push('--verbosity', config.get<string>('verbosity', 'error'));
  return { command, args };
}

/**
 * warns when the server comes from a different OrthoDocs release than the
 * extension (i.e. an outdated package): features could be missing
 */
function checkVersion(context: vscode.ExtensionContext) {
  const extension = context.extension.packageJSON.version as string;
  const server    = client?.initializeResult?.serverInfo?.version;
  if (extension === '0.0.0' || !server)
    return;  // development build or unknown server version
  if (server !== extension)
    vscode.window.showWarningMessage(`orthodocs-lsp ${server} differs from the extension ${extension}: please install the matching OrthoDocs release.`);
}

async function start(context: vscode.ExtensionContext) {
  const command = serverPath();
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

export async function activate(context: vscode.ExtensionContext) {
  output = vscode.window.createOutputChannel('OrthoDocs', { log: true });
  context.subscriptions.push(output);
  // options are passed on the command line: restart on any change
  context.subscriptions.push(vscode.workspace.onDidChangeConfiguration(async event => {
    if (event.affectsConfiguration('orthodocs') && !event.affectsConfiguration('orthodocs.trace')) {
      await stop();
      await start(context);
    }
  }));
  await start(context);
}

export async function deactivate() {
  await stop();
}
