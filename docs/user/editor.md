# The editor

`orthodocs-lsp` brings the OrthoDocs parser to the editors supporting the [Language Server Protocol](https://microsoft.github.io/language-server-protocol/). In VSCodium and VS Code it comes with the [OrthoDocs for OpenSCAD](https://github.com/ggabbiani/orthodocs/blob/trunk/vscode/README.md) extension, which starts it for you; other editors use the one installed with OrthoDocs (see [Installation](install.md)).

## Features

- **Syntax errors**, while typing. The grammar accepts exactly what OpenSCAD accepts.
- **Unknown modules and functions** (warnings), checked against the definitions OpenSCAD would see at that point, built-ins included (see [Source analysis](#source-analysis)).
- **Duplicate definitions and parameters** (warnings).
- **Document outline**: variables, functions and modules, private and nested ones included, with their parameters.
- **Documentation on hover**, from the same [annotations](annotations.md) used by `orthodocs`: signature, annotation and parameters of variables, functions and modules, private and nested ones included, and of the OpenSCAD built-ins. Functions and modules with the same name are told apart; a named or positional argument shows the documentation of the parameter it sets; the cross-references of the annotations are links to their definitions; with `--doc-root`, the images of the annotations are shown.
- **Go to definition**, in the same file or in another one; on the file of an `include` or `use`, it opens that file.
- **Completion** of the names visible at the cursor, as OpenSCAD sees them: local ones and parameters, those of the included and used files, the special variables, the OpenSCAD built-ins and the keywords, each with the documentation of the hover. It works while the text has syntax errors, and suggests modules only where a module can be written. Inside a call the parameters not given yet come first, such as `h=`, with their default value and annotation: they appear while typing or with Ctrl+Space. After `include <` and `use <` the list shows the `.scad` files and the directories next to the file, then the ones of the libraries, in the order OpenSCAD searches them.
- **Semantic highlighting**: functions, modules, parameters and variables told apart as OpenSCAD sees them, built-ins and deprecated built-ins marked.

## Source analysis

The server does not look at the open file alone: it follows its `include` and `use` statements, with the same search order and visibility rules as OpenSCAD. A file is searched:

1. next to the including file;
2. in the `--lib-path` directories (the `orthodocs.openscad.libraries` setting);
3. in the `OPENSCADPATH` directories;
4. in the OpenSCAD user library directory (i.e. `~/.local/share/OpenSCAD/libraries`);
5. in the libraries installed with OpenSCAD.

Libraries outside the source tree, like [NopSCADlib](https://github.com/nophead/NopSCADlib) used by OFL, are followed too. Then:

- `include` is textual and transitive: everything in the included file becomes visible, together with what that file includes;
- `use` brings in functions and modules only, and is not transitive;
- nested definitions are visible only inside the module or block that contains them.

A name is checked against what OpenSCAD would actually see at that point, not against every definition in the project. This finds errors that OpenSCAD reports only at run time, and only on the code paths that are executed. On [OFL](https://github.com/ggabbiani/OFL) it found:

- a module using a function visible only through an `include` of the caller, so it failed when used from another file;
- calls to a function that was not defined anywhere;
- a function with the same parameter declared twice, where OpenSCAD silently keeps the last one.

When the scope can't be fully known (an `include` or `use` not found anywhere, or a dependency with syntax errors) the unknown names are not reported, to avoid false warnings: the missing path is reported instead.

Variables are not checked yet, and a file meant to be included is checked as if it were used on its own.

## Source and document tree roots

The source tree root is the workspace folder the editor opens, unless `--src-root` is given. With the `--src-root` and `--doc-root` used to generate the documentation, the hover shows the images of the annotations, whose relative paths are relative to the generated pages. For [OFL](https://github.com/ggabbiani/OFL), whose workspace folder is the repository root:

```bash
orthodocs-lsp --src-root lib/OFL --doc-root docs/api-docs
```

In the editor extension these are the `orthodocs.srcRoot` and `orthodocs.docRoot` settings.

## Options

All the options of `orthodocs-lsp`, as printed by `orthodocs-lsp --help`: [orthodocs-lsp options](orthodocs-lsp-options.md). Those shared with `orthodocs` have the same meaning (see [Options](generator.md#options)).

## Other editors

The server speaks LSP over stdin and stdout, and logs to stderr. Configure your editor to start `orthodocs-lsp`, with the options you need, for the OpenSCAD files (`.scad`). It provides diagnostics, `textDocument/documentSymbol`, `textDocument/hover`, `textDocument/definition`, `textDocument/completion` and `textDocument/semanticTokens/full`.
