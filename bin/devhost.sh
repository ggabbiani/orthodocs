#!/bin/sh
#
# Tries the editor extension with the server just built: builds both, then
# opens an Extension Development Host. Nothing is installed.
#
# This file is part of the 'OrthoDocs' (ODOX) project.
#
# Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# usage: devhost.sh [FOLDER]
#
# FOLDER : workspace folder to open (default: lsp/tests), not already open in
#          another editor window
# CODE   : environment variable, the editor command (default: codium)

set -e
root=$(cd "$(dirname "$0")/.." && pwd)
folder=$(cd "${1:-$root/lsp/tests}" && pwd)

cmake --build "$root/build"
cd "$root/vscode"
[ -d node_modules ] || npm install
npm run compile
exec "${CODE:-codium}" --extensionDevelopmentPath="$PWD" "$folder"
