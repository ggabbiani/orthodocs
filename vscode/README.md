![OrthoDocs logo](https://raw.githubusercontent.com/ggabbiani/orthodocs/trunk/vscode/media/icon.png)

# OrthoDocs for OpenSCAD

VSCodium/VS Code client for `orthodocs-lsp`, the [OrthoDocs](https://github.com/ggabbiani/orthodocs) language server: the same parser used for generating the OpenSCAD documentation, while typing.

## Features

- syntax highlighting, OpenSCAD 2026.11 included (hexadecimal numbers, bitwise operators, Unicode identifiers), with the `//!` and `/*!` documentation comments told apart;
- comment toggling, bracket matching and auto-closing, indentation;
- syntax errors, reported while typing;
- unknown modules and functions, as OpenSCAD would see them (`include`, `use`, nested definitions, built-ins), duplicate definitions; included and used files are searched as OpenSCAD does, library directories and `OPENSCADPATH` included;
- semantic highlighting: functions, modules, parameters and variables told apart, built-ins and deprecated built-ins marked;
- go to definition (F12, Ctrl+click), private and nested definitions included;
- document outline: variables, functions and modules, private and nested ones included, with their parameters;
- documentation on hover, from the same annotations used by OrthoDocs, for symbols defined in the document, in the included files and in the used ones: functions and modules with the same name are told apart, named arguments show the documentation of their parameter, cross-references are links to the definitions;
- preview in OpenSCAD (F5, or the button in the editor title): the file is saved and opened in an OpenSCAD window, updated at every save when *Design → Automatic Reload and Preview* is enabled there.

Highlighting and editing features work without the language server.

## Installation

The packages for Linux x64, Windows x64 and macOS on Apple Silicon bundle the `orthodocs-lsp` language server: nothing else to install. On any other platform the generic package uses the installed OrthoDocs, of the same version. Both are in the [OrthoDocs releases](https://github.com/ggabbiani/orthodocs/releases): see [the extension installation](https://github.com/ggabbiani/orthodocs/blob/trunk/INSTALL.md#vscodium--vs-code-extension) for the details.

## Settings

| Setting                  | Description
| ------------------------ | -----------
| `orthodocs.server.path`  | Path to the `orthodocs-lsp` executable (default: the one bundled in the extension, otherwise searched in `PATH`, then in the OrthoDocs installation directories)
| `orthodocs.decorations`  | Prefix that marks a comment as an annotation, i.e. `!` in `//!` and `/*!` (default: `!`; empty: every comment is an annotation)
| `orthodocs.private`      | Prefix of the private names (default: `__`)
| `orthodocs.unorthodox`   | Parameter annotations follow the parameter instead of preceding it (default: off)
| `orthodocs.srcRoot`      | Root of the source tree, relative to the workspace folder (default: the workspace folder)
| `orthodocs.docRoot`      | Root of the generated documentation, relative to the workspace folder: the hover shows the images of the annotations, whose relative paths are relative to the generated pages (default: none, no images)
| `orthodocs.verbosity`    | Server log verbosity, shown in the *OrthoDocs* output channel
| `orthodocs.trace.server` | Traces the LSP messages (`off`, `messages`, `verbose`)
| `orthodocs.openscad.command` | Command opening a file in OpenSCAD, flags included (i.e. `openscad --enable=all`, `flatpak run org.openscad.OpenSCAD`): the file replaces `${file}` when present, it is appended otherwise (default: `openscad`, searched in `PATH`, then in the OpenSCAD installation directories)
| `orthodocs.openscad.libraries` | Library directories searched for `include`/`use` files not found next to the including file, before `OPENSCADPATH` and the OpenSCAD library directories (the user one, i.e. `~/.local/share/OpenSCAD/libraries`, and the installed one). Useful when the editor, started from the desktop, doesn't inherit `OPENSCADPATH` from the shell. A leading `~` is the home directory (default: none)

The server is restarted on any settings change, `orthodocs.openscad.command` apart, and on demand with *OrthoDocs: Restart Language Server* (i.e. after updating OrthoDocs). A leading `~` is the home directory in `orthodocs.srcRoot` and `orthodocs.docRoot` too.

To see the images of the annotations, set the two roots used to generate the documentation. For [OFL](https://github.com/ggabbiani/OFL), in its `.vscode/settings.json`:

```json
{
  "orthodocs.srcRoot": "lib/OFL",
  "orthodocs.docRoot": "docs/api-docs"
}
```

## Building

From this directory:

    npm install
    npm run compile   # type check and bundle (esbuild)
    npm test          # syntax highlighting and client tests
    npm run package

`npm test` checks the syntax highlighting against the annotated sources in `tests/`, `npm run package` produces the generic `orthodocs-openscad-«version».vsix`, with the build version of the server (`X.Y.Z` on a release tag, `X.Y.Z+N.gH[.dirty]` otherwise), to be installed with:

    codium --install-extension orthodocs-openscad-«version».vsix

A platform package bundles a server, i.e. the one just built:

    npm run package -- --target linux-x64 --server ../build/bin/orthodocs-lsp

The CI builds the `linux-x64`, `win32-x64` and `darwin-arm64` packages with the servers of its build jobs.

## Development

Installing the `.vsix` is for users: during development the extension runs from this directory in an *Extension Development Host*, a separate editor window, and the server is the one just built. Nothing is installed, the other editor windows are left alone.

1. Build the server, from the repository root (`build/bin/orthodocs-lsp`):

       cmake -S . -B build
       cmake --build build

2. Build the extension, from this directory (`npm install` the first time):

       npm run compile

3. Open a folder with OpenSCAD sources in an Extension Development Host:

       codium --extensionDevelopmentPath="$PWD" «folder»

   The folder must not be open in another editor window: in that case the Extension Development Host starts with no folder.

   In that window the extension loaded is the one of this directory, in place of the installed one (if any), and it starts `../build/bin/orthodocs-lsp` unless `orthodocs.server.path` is set: its *OrthoDocs* output channel shows the server started. Any build directory other than `build` needs `orthodocs.server.path`.

Then, in the Extension Development Host:

| changed                 | to try it
| ----------------------- | ---------
| server (C++)            | `cmake --build build`, then *OrthoDocs: Restart Language Server* from the command palette
| extension (TypeScript)  | `npm run compile`, then *Developer: Reload Window* (Ctrl+R)
| grammar, `package.json` | *Developer: Reload Window* (Ctrl+R)

The extension version is `0.0.0` in development, so no version mismatch is reported against the server.

To start it with F5 and debug the TypeScript with breakpoints, a launch configuration in the `.vscode/launch.json` of the repository root does the same:

    {
      "name": "OrthoDocs extension",
      "type": "extensionHost",
      "request": "launch",
      "args": ["--extensionDevelopmentPath=${workspaceFolder}/vscode", "«folder»"],
      "outFiles": ["${workspaceFolder}/vscode/out/**/*.js"]
    }

Run `npm run compile` before, or add a `preLaunchTask` running it.
