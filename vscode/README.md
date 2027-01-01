# OrthoDocs for OpenSCAD

OpenSCAD support for VSCodium and VS Code, from [OrthoDocs](https://github.com/ggabbiani/orthodocs): the parser that generates the documentation of OpenSCAD libraries, while you type. It knows your sources as OpenSCAD sees them, `include`, `use` and libraries included, and shows the documentation written in their annotations.

## Highlights

- **Completion that knows your libraries**: the names visible at the cursor, as OpenSCAD sees them, each with its documentation. Inside a call, the parameters not given yet, with their default values. After `include <` and `use <`, the files of your project and of the installed libraries.

  ![Completion of an include path, of a module and of its parameters](https://raw.githubusercontent.com/ggabbiani/orthodocs/trunk/docs/editor-completion.gif)

- **Documentation on hover**, from the annotations in the sources, for your code, the libraries and the OpenSCAD built-ins.

  ![Documentation of a module on hover](https://raw.githubusercontent.com/ggabbiani/orthodocs/trunk/docs/editor-hover.png)

- **Go to definition** (F12), across files and libraries; on an `include` or `use`, it opens the file.
- **Errors while typing**: syntax errors, unknown modules and functions.

## Features

- syntax highlighting, OpenSCAD 2026.11 included (hexadecimal numbers, bitwise operators, Unicode identifiers), with the `//!` and `/*!` documentation comments told apart;
- comment toggling, bracket matching and auto-closing, indentation;
- syntax errors, while typing;
- unknown modules and functions, as OpenSCAD would see them (`include`, `use`, nested definitions, built-ins), duplicate definitions and parameters; included and used files are searched as OpenSCAD does, library directories and `OPENSCADPATH` included;
- semantic highlighting: functions, modules, parameters and variables told apart, built-ins and deprecated built-ins marked;
- go to definition (F12, Ctrl+click), private and nested definitions included; on the file of an `include` or `use`, it opens that file;
- completion of the names visible at the cursor, with their documentation: variables, functions, modules and parameters, special variables, OpenSCAD built-ins and keywords;
- completion of the named parameters inside a call (`h=`), the ones already given left out: while typing the name, or with Ctrl+Space;
- completion of the `include` and `use` paths: the `.scad` files and the directories next to the file, then the ones of the libraries;
- document outline: variables, functions and modules, private and nested ones included, with their parameters;
- documentation on hover, from the same annotations used by OrthoDocs, for your definitions and the OpenSCAD built-ins: functions and modules with the same name are told apart, arguments show the documentation of their parameter, cross-references are links to the definitions, images are shown;
- preview in OpenSCAD (F5, or the button in the editor title): the file is saved and opened in an OpenSCAD window, updated at every save when *Design → Automatic Reload and Preview* is enabled there.

Highlighting and editing work even without the language server. How the sources are analyzed is explained in [The editor](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/editor.md); how to write the annotations in [Writing annotations](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/annotations.md).

## Installation

In VS Code or VSCodium, install it from the *Extensions* view (search for **OrthoDocs for OpenSCAD**). On Linux x64, Windows x64 and macOS on Apple Silicon the extension bundles the `orthodocs-lsp` language server: nothing else to install. On any other system it uses the installed OrthoDocs, of the same version.

To try a pre-release, install its package from the [OrthoDocs releases](https://github.com/ggabbiani/orthodocs/releases). See [Installation](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/install.md#the-vscodium--vs-code-extension).

Disable any other OpenSCAD extension: otherwise highlighting, errors and outline could show up twice.

## Settings

| Setting                  | Description
| ------------------------ | -----------
| `orthodocs.srcRoot`      | Root of the source tree, relative to the workspace folder (default: the workspace folder)
| `orthodocs.docRoot`      | Root of the generated documentation, relative to the workspace folder: the hover shows the images of the annotations, whose relative paths are relative to the generated pages (default: none, no images)
| `orthodocs.openscad.libraries` | Library directories searched for `include`/`use` files not found next to the including file, before `OPENSCADPATH` and the OpenSCAD library directories (the user one, i.e. `~/.local/share/OpenSCAD/libraries`, and the installed one). Useful when the editor, started from the desktop, doesn't inherit `OPENSCADPATH` from the shell (default: none)
| `orthodocs.openscad.command` | Command opening a file in OpenSCAD, flags included (i.e. `openscad --enable=all`, `flatpak run org.openscad.OpenSCAD`): the file replaces `${file}` when present, it is appended otherwise (default: `openscad`, searched in `PATH`, then in the OpenSCAD installation directories)
| `orthodocs.decorations`  | Prefix that marks a comment as an annotation, i.e. `!` in `//!` and `/*!` (default: `!`; empty: every comment is an annotation)
| `orthodocs.private`      | Prefix of the private names (default: `__`)
| `orthodocs.unorthodox`   | Parameter annotations follow the parameter instead of preceding it (default: off)
| `orthodocs.server.path`  | Path to the `orthodocs-lsp` executable (default: the one bundled in the extension, otherwise searched in `PATH`, then in the OrthoDocs installation directories)
| `orthodocs.verbosity`    | Server log verbosity, shown in the *OrthoDocs* output channel
| `orthodocs.trace.server` | Traces the LSP messages (`off`, `messages`, `verbose`)

A leading `~` is the home directory in `orthodocs.srcRoot`, `orthodocs.docRoot` and `orthodocs.openscad.libraries`. The server is restarted on any settings change, `orthodocs.openscad.command` apart.

Use the same roots used to generate the documentation. For [OFL](https://github.com/ggabbiani/OFL), in its `.vscode/settings.json`:

```json
{
  "orthodocs.srcRoot": "lib/OFL",
  "orthodocs.docRoot": "docs/api-docs"
}
```

## Commands

| Command                                  | Does
| ---------------------------------------- | ----
| *OpenSCAD: Preview in OpenSCAD* (F5)     | saves the file and opens it in OpenSCAD
| *OrthoDocs: Restart Language Server*     | restarts the server, i.e. after updating OrthoDocs

## Troubleshooting

The *OrthoDocs* output channel (*View → Output*) shows the server messages: raise `orthodocs.verbosity` for more.

| Problem | Solution
| ------- | --------
| *orthodocs-lsp not found* | You installed the generic package: install OrthoDocs, or set `orthodocs.server.path`.
| A warning about different versions | The generic package and the installed OrthoDocs must have the same version: update the older one.
| The server exits as soon as it starts | The installed OrthoDocs is older than the extension: update it.
| `include`/`use` files not found, while OpenSCAD finds them | The editor, started from the desktop, doesn't see `OPENSCADPATH`: list the library directories in `orthodocs.openscad.libraries`.
| No images in the hover | Set `orthodocs.srcRoot` and `orthodocs.docRoot` to the roots used to generate the documentation.
| Errors, highlighting or outline twice | Disable the other OpenSCAD extensions.
| The preview doesn't open | Install [OpenSCAD](https://openscad.org/downloads.html), or set the command in `orthodocs.openscad.command`.
| Several folders in the workspace | Only the first folder is used, for the source root and for the settings.

Problems and ideas are welcome in the [issues](https://github.com/ggabbiani/orthodocs/issues).
