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

Download `orthodocs-openscad-«version».vsix` from the [OrthoDocs releases](https://github.com/ggabbiani/orthodocs/releases) and install it together with OrthoDocs of the same version, which provides the `orthodocs-lsp` language server: see [the extension installation](https://github.com/ggabbiani/orthodocs/blob/trunk/INSTALL.md#vscodium--vs-code-extension) for the details.

## Settings

| Setting                  | Description
| ------------------------ | -----------
| `orthodocs.server.path`  | Path to the `orthodocs-lsp` executable (default: searched in `PATH`, then in the OrthoDocs installation directories)
| `orthodocs.decorations`  | Same as the `--decorations` option of `orthodocs`
| `orthodocs.private`      | Same as the `--private` option of `orthodocs`
| `orthodocs.unorthodox`   | Same as the `--unorthodox` option of `orthodocs`
| `orthodocs.verbosity`    | Server log verbosity, shown in the *OrthoDocs* output channel
| `orthodocs.trace.server` | Traces the LSP messages (`off`, `messages`, `verbose`)
| `orthodocs.openscad.command` | Command opening a file in OpenSCAD, flags included (i.e. `openscad --enable=all`, `flatpak run org.openscad.OpenSCAD`): the file replaces `${file}` when present, it is appended otherwise (default: `openscad`, searched in `PATH`, then in the OpenSCAD installation directories)
| `orthodocs.openscad.libraries` | Library directories searched for `include`/`use` files not found next to the including file, before `OPENSCADPATH` and the OpenSCAD library directories (the user one, i.e. `~/.local/share/OpenSCAD/libraries`, and the installed one). Useful when the editor, started from the desktop, doesn't inherit `OPENSCADPATH` from the shell. A leading `~` is the home directory (default: none)

The server is restarted on any settings change, `orthodocs.openscad.command` apart. The source root is the first workspace folder.

## Building

From this directory:

    npm install
    npm run compile   # type check and bundle (esbuild)
    npm test          # syntax highlighting and client tests
    npm run package

`npm test` checks the syntax highlighting against the annotated sources in `tests/`, `npm run package` produces `orthodocs-openscad-«version».vsix`, with the version of the last OrthoDocs release tag, to be installed with:

    codium --install-extension orthodocs-openscad-«version».vsix
