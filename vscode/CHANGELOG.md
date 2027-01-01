# Changelog

The changes visible from the editor: the extension and the `orthodocs-lsp` language server it starts. The extension has the same version as OrthoDocs: the full notes of every version are in the [OrthoDocs releases](https://github.com/ggabbiani/orthodocs/releases).

## 2.1.0

- **Completion of the names**: the ones visible at the cursor, as OpenSCAD sees them: local ones and parameters, those of the included and used files, special variables, OpenSCAD built-ins and keywords, each with the documentation of the hover. It works while the text has syntax errors, and suggests modules only where a module can be written.
- **Completion of the named parameters**: inside a call the parameters not given yet, such as `h=`, come first, with their default value and annotation. They appear while typing the name or with Ctrl+Space.
- **Completion of the `include` and `use` paths**: after `<` the list shows the `.scad` files and the directories next to the file, then the ones of the libraries.
- **Go to definition on `include` and `use`**: F12 or Ctrl+click on the path opens the file.
- **Names are whole words**: double click, Ctrl+D and the other commands working on words take the whole name, `$` included. Names with an underscore, among others, were split.

Not suggested yet: the parameters of the function literals, and the names a file gets only from the one including it.

## 2.0.3

- **Special variables found where they are used**: hover and go to definition work on a `$` variable passed to a function or module that doesn't declare it as a parameter, such as `sphere(r=2, $fn=8)`, and on one set in another module, parameter values included. When several definitions can apply, all of them are shown: the actual one depends on the caller. A variable set only in a file that includes the open one is still not found.

## 2.0.2

- **On the marketplaces**: the extension is published on the VS Marketplace (VS Code) and on Open VSX (VSCodium), and the editor updates it at every release. No changes in the editor.

## 2.0.1

2.0.0 was never released.

- **Annotations with no decoration**: with `orthodocs.decorations` empty, every comment in a documentation position is an annotation, and the hover now shows the decorated ones too: `//!`, `///`, `/*!` and `/**` comments are read as plain ones, without the decoration in the text.
- **Statements and module children as in OpenSCAD**: `use` only at file level, statement blocks `{ … }` with no scope of their own, no definitions inside a module child, `for`, `let`, `assert`, `echo` and `each` as ordinary module names. Sources that OpenSCAD rejects are now reported as syntax errors, and the variables of a child block are local to it.
- **User guides**: the [annotations](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/annotations.md) and the [editor support](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/editor.md) are documented in the new user guides, and the [language server options](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/orthodocs-lsp-options.md) in a page generated from its `--help`.

## 1.12.0

- **Server bundled**: the packages for Linux x64, Windows x64 and macOS on Apple Silicon bundle `orthodocs-lsp`, so nothing else needs to be installed. On any other platform, the generic package uses the installed OrthoDocs. See [Installing the extension](https://github.com/ggabbiani/orthodocs/blob/trunk/INSTALL.md#vscodium--vs-code-extension).
- **Images in the hover**: the images of the annotations are shown. Their paths are relative to the generated documentation, so the new settings `orthodocs.srcRoot` and `orthodocs.docRoot`, relative to the workspace folder, tell where the sources and the generated pages are.
- **OpenSCAD built-ins taken from the OpenSCAD sources**: the hover of a built-in shows its usage forms, and whether it is experimental or deprecated; named and positional arguments are bound to its real parameters. Built-ins already removed from OpenSCAD (`assign`, `child`, `import_stl`, `dxf_linear_extrude`…) are reported as unknown modules, as OpenSCAD does.
- **`intersection_for` as OpenSCAD has it**: a module like any other, so positional arguments and modules or variables named `intersection_for` are no longer syntax errors.
- **Development builds are recognizable**: a build after the last release tag, or of a modified working tree, has a version such as `1.11.0+7.g47ab470` (7 commits after `v1.11.0`, commit `47ab470`). A release keeps a plain `1.11.0`. The extension warns when it and the server come from different builds.

## 1.11.0

Includes the pre-releases 1.8.0 and 1.9.0.

- **Attached to every release** (`orthodocs-openscad-«version».vsix`).
- **Semantic highlighting**: functions, modules, parameters and variables are told apart as OpenSCAD sees them, with built-ins and deprecated built-ins marked.
- **Preview in OpenSCAD** (F5, or the button in the editor title): the file is saved and opened in an OpenSCAD window. The whole command line, flags included, can be set in `orthodocs.openscad.command`.
- **Library directories**: the new `orthodocs.openscad.libraries` setting, for editors that don't inherit `OPENSCADPATH` from the shell.
- **Libraries outside the source tree**: `include` and `use` are searched as OpenSCAD does, next to the including file and then in the library directories. Unknown names, hover, go to definition and semantic highlighting work across libraries.
- **Full outline**: private and nested functions, modules and variables are listed under their enclosing function or module.
- **Hover**:
  - it works on private and nested definitions;
  - a positional argument shows the parameter it is bound to;
  - the cross-references in the annotations link to their definitions.
- **Duplicate definitions** are reported as warnings instead of stopping the analysis of the file.
- **Faster parsing**: opening a file that includes a large library (i.e. NopSCADlib) went from 6.5 to 0.5 s.
- **Closer to OpenSCAD**: three constructs rejected by OpenSCAD are now reported as syntax errors.
- **Windows**: the server starts on a plain Windows 10 or later PC, without the MSYS2 runtime.
- New command *OrthoDocs: Restart Language Server*.
- `orthodocs-lsp` is searched in `PATH`, then in the installation folders of the OrthoDocs packages.
- New icon.

## 1.7.0

- **Go to definition** (F12 or Ctrl+click), in the same file or in another one, private and nested definitions included. Named arguments lead to the parameter they set.
- **Unknown modules and functions** are reported as warnings. An `include` or `use` that can't be resolved is reported as information.
- **Hover** shares the scope-aware name resolution of go to definition.
- **Stacked modifiers** such as `*%square();` are accepted, as OpenSCAD does.

## 1.6.0

First version.

- **Syntax highlighting** for OpenSCAD 2026.11, with the `//!` and `/*!` documentation comments told apart.
- **Editing support**: comment toggling, bracket matching, auto-closing pairs, indentation.
- **Syntax errors while typing**: every error is reported, unsaved text included.
- **Outline**: public variables, functions and modules, with their parameters and their signature or default value.
- **Documentation on hover**: signature, annotation and annotated parameters of the symbol under the cursor, named arguments included.
- **Settings** mirroring the `orthodocs` options. The server is restarted when they change.
- A warning when the installed `orthodocs-lsp` has a different version.
