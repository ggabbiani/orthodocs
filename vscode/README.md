# OrthoDocs for OpenSCAD

VSCodium/VS Code client for `orthodocs-lsp`, the [OrthoDocs](https://github.com/ggabbiani/orthodocs) language server: the same parser used for generating the OpenSCAD documentation, while typing.

## Features

- syntax errors, reported while typing;
- document outline: public variables, functions and modules, with their parameters.

Syntax highlighting is not provided: use it together with an OpenSCAD extension providing it.

## Requirements

`orthodocs-lsp` is installed with the OrthoDocs packages, see [Installing OrthoDocs](https://github.com/ggabbiani/orthodocs/blob/trunk/INSTALL.md). The extension and the server versions are the same: a warning is shown when they differ.

## Settings

| Setting                  | Description
| ------------------------ | -----------
| `orthodocs.server.path`  | Path to the `orthodocs-lsp` executable (default: searched in `PATH`)
| `orthodocs.decorations`  | Same as the `--decorations` option of `orthodocs`
| `orthodocs.private`      | Same as the `--private` option of `orthodocs`
| `orthodocs.unorthodox`   | Same as the `--unorthodox` option of `orthodocs`
| `orthodocs.verbosity`    | Server log verbosity, shown in the *OrthoDocs* output channel
| `orthodocs.trace.server` | Traces the LSP messages (`off`, `messages`, `verbose`)

The server is restarted on any settings change. The source root is the first workspace folder.

## Building

From this directory:

    npm install
    npm run compile
    npm run package

produces `orthodocs-openscad-«version».vsix`, with the version of the last OrthoDocs release tag, to be installed with:

    codium --install-extension orthodocs-openscad-«version».vsix
