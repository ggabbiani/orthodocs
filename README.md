![OrthoDocs logo](docs/logo/orthodocs.svg)

# OrthoDocs

![CI](https://github.com/ggabbiani/orthodocs/actions/workflows/continuous-integration.yml/badge.svg)

![Package output example](docs/package.png "Package output example")

## OpenSCAD documentation generator

OrthoDocs is an API documentation generator and static analysis tool for the
OpenSCAD scripting language. For the list of the feature planned and their status see [Project status](#project-status). For an example of the produced documentation see the [OFL Table of Contents](https://ggabbiani.github.io/OFL/main/api-docs/toc/) on the OFL site, or browse the [OFL documentation sources](https://github.com/ggabbiani/OFL/tree/main/docs/api-docs) on GitHub.

For OrthoDocs installation see [Installing `OrthoDocs`](INSTALL.md).

## How to document

OrthoDocs is able to recognize all the public global functions, modules and variables found in the source tree, complete with parameters and their default values. Sources can be passed as files, directories or both. Each source file (here referred to as *package*) will produce a corresponding API document.

- [OrthoDocs basics](unit-tests/docu-styles/ortho/lib-nocomments/README.md) - documenting uncommented code
- [Using decorations](unit-tests/docu-styles/ortho/lib-defdecorations/README.md) - default behavior
- [Using custom decorations](unit-tests/docu-styles/ortho/lib-custom-decorations/README.md) - customized decoration
- [Using comments](unit-tests/docu-styles/ortho/lib-nodecorations/README.md) - documenting existing code

## The command line

OrthoDocs is a CLI only utility, the basic invocation is:

    orthodocs --src-root «path to source-root directory» --doc-root «path to document-root» «list of files and/or directory relative to source-root»

OrthoDocs will search in all the input directories for any scad file, the resulting file list being merged with the files eventually passed as positional and analyzed.
The analysis results will be used for producing a number of Markdown documents (one for each
source file analyzed).

Assuming the following directory tree:

    /home/
    └── giampa/
        └── example/
            └── sources/
                ├── 2d.scad
                ├── annotated.scad
                ├── bbox.scad
                ├── type_trait.scad
                └── uncommented.scad

the following command executed in the directory «/home/giampa»

    /home/giampa $ orthodocs --src-root example/sources --doc-root example/docs

will scan all the SCAD sources in the source-root and produce the consequent documents in the doc-root

    /home/
    └── giampa/
        └── example/
            ├── docs/
            │   ├── 2d.md
            │   ├── annotated.md
            │   ├── bbox.md
            │   ├── type_trait.md
            │   └── uncommented.md
            └── sources/
                ├── 2d.scad
                ├── annotated.scad
                ├── bbox.scad
                ├── type_trait.scad
                └── uncommented.scad

If we want to keep the same source-root **while documenting only a subset** of the present sources the following command

    /home/giampa $ orthodocs --src-root example/sources --doc-root example/docs annotated.scad uncommented.scad

will produce

    /home/
    └── giampa/
        └── example/
            ├── docs/
            │   ├── annotated.md
            │   └── uncommented.md
            └── sources/
                ├── 2d.scad
                ├── annotated.scad
                ├── bbox.scad
                ├── type_trait.scad
                └── uncommented.scad

### Full command options

For more complex tasks consult the full command option list:

| Option             | Description
| ------------------ | -----------
| -a,--admonitions   | **FLAG** - When this flag is enabled any admonition found in annotations will be enriched with a corresponding emoji
| --data-dir         | **OPTION** - Path to the data directory. When not passed it is taken from the environment variable `ODOX_DATADIR`, set by the `orthodocs` wrapper: touch only if you know what you do
| --decorations      | **OPTION** - Defines the prefix used inside comments to distinguish a simple comment from an annotation (default to `!`). Set to '' means no decorations, and all the comments are interpreted as annotations.
| -d,--doc-root      | **OPTION** - Specifies the target document tree root either as absolute or current directory relative path. It is a **mandatory directory** parameter and - if not existing - it will be automatically created.
| -g,--graphs        | **OPTION** - List of root relative directories where placing dependency graphs. Needs --src-root.
| -h,--help          | **FLAG** - Print the help message and exit
| -i,--ignore-prefix | **OPTION** - Ignore this package prefix in the Table of Contents when sorting
| --no-progress      | **FLAG** - Do not show the progress bars. Progress bars are shown only when the output is a terminal, and never with `--verbosity off`
| -o,--orthodox      | **FLAG** - Comments for parameters are **preceding** their formal definition (default).
| --unorthodox       | **FLAG** - Comments for parameters are **following** their formal definition.
| -p,--private       | **OPTION** - Every documentation item (variable, function or module) prefixed with this string will not be published (default to `__`).
| --pd,--pkg-deps    | **OPTION** - Set package dependencies representation by text list or by a dependency graph (possible values **text**/**graph**/**svg**, default to **text**)
| -s,--src-root      | **OPTION** - Source tree root - either an absolute or current directory relative path. It is a **mandatory existing directory** parameter.
| sources            | **POSITIONAL** - «source root» sub-trees and/or files, either as absolute or «source root» relative paths. If missing, all the sources under «source root» are scanned. Needs --src-root.
| -t,--toc           | **FLAG** - Generate a Table of Contents (toc.md) in the document tree root
| -V,--verbosity     | **OPTION** - Set the message log verbosity: **trace**, **debug**, **info**, **warn**, **error**, **critical** or **off** (default to **error**)
| -v,--version       | **FLAG** - Display program version information and exit

## The language server

`orthodocs-lsp`, installed next to `orthodocs`, brings the same OpenSCAD parser to any editor supporting the [Language Server Protocol](https://microsoft.github.io/language-server-protocol/). In VSCodium and VS Code the *OrthoDocs for OpenSCAD* extension bundles it for Linux x64, Windows x64 and macOS on Apple Silicon; other editors, and the command line, use the one installed with OrthoDocs. It speaks LSP over stdin/stdout and currently provides:

- syntax errors, reported while typing;
- unknown modules and functions (warnings), checked against the definitions visible as OpenSCAD sees them, built-ins included. Files with an `include`/`use` not found anywhere are not checked, the missing path being reported instead;
- duplicate definitions and parameters (warnings);
- the document outline: variables, functions and modules, private and nested ones included, with their parameters;
- documentation on hover: signature, annotation and parameters of variables, functions and modules (private and nested ones included), searched as OpenSCAD does in the document, in its includes and (functions and modules only) in its used packages. Functions and modules with the same name are told apart by the grammar, named arguments show the documentation of the parameter they set, the cross-references of the annotations (`name()`, `name{}`, `variable name`) are links to their definitions and, with `--doc-root`, their images are shown;
- go to definition, in the same file or in another one, private and nested definitions included;
- semantic highlighting: functions, modules, parameters and variables told apart as OpenSCAD sees them, built-ins and deprecated built-ins marked.

### Source analysis

The server does not look at the open file alone: it follows its `include` and `use` statements, with the same search order and visibility rules as OpenSCAD. A file is searched next to the including one, then in the library directories: the `--lib-path` ones, `OPENSCADPATH`, the OpenSCAD user library directory (i.e. `~/.local/share/OpenSCAD/libraries`) and the libraries installed with OpenSCAD. Libraries outside the source tree, like [NopSCADlib](https://github.com/nophead/NopSCADlib) used by OFL, are followed too:

- `include` is textual and transitive: everything in the included file becomes visible, together with what that file includes;
- `use` brings in functions and modules only, and is not transitive;
- nested definitions are visible only inside the block that contains them.

A name is then checked against what OpenSCAD would actually see at that point, not against every definition in the project. This finds real errors that OpenSCAD reports only at run time, and only on the code paths that are executed. On [OFL](https://github.com/ggabbiani/OFL) it found:

- a module that used a function visible only through an `include` of the caller, so it failed when used from another file;
- calls to a function that was not defined anywhere;
- a function with the same parameter declared twice, where OpenSCAD silently keeps the last one.

When the scope can't be fully known (an `include`/`use` not found anywhere, or a dependency with syntax errors) the unknown names are not reported, to avoid false warnings.

For VSCodium and VS Code there is the *OrthoDocs for OpenSCAD* extension, attached to every release, that also opens the edited file in OpenSCAD for the preview (F5): see [Installing the extension](INSTALL.md#vscodium--vs-code-extension).

The editor starts it. The source root is the workspace folder received from the editor, unless `--src-root` is given. With the `--src-root` and `--doc-root` used to generate the documentation, the hover also shows the images of the annotations: as in the generated documentation, their relative paths are relative to the generated page. For [OFL](https://github.com/ggabbiani/OFL), whose workspace folder is the repository root:

    orthodocs-lsp --src-root lib/OFL --doc-root docs/api-docs

| Option             | Description
| ------------------ | -----------
| -d,--doc-root      | **OPTION** - Same as `orthodocs`: the document tree root, where the relative image paths of the annotations are resolved from (no images in the hover when missing)
| --decorations      | **OPTION** - Same as `orthodocs`
| -h,--help          | **FLAG** - Print the help message and exit
| --lib-path         | **OPTION** - Library directory searched for `include`/`use` files, before `OPENSCADPATH` and the OpenSCAD library directories (repeatable)
| -o,--orthodox      | **FLAG** - Same as `orthodocs`
| --unorthodox       | **FLAG** - Same as `orthodocs`
| -p,--private       | **OPTION** - Same as `orthodocs`: the prefix of the private items, left out of the generated documentation but not of the editor features
| -s,--src-root      | **OPTION** - Same as `orthodocs`: the source tree root (default: the workspace folder received from the editor)
| -V,--verbosity     | **OPTION** - Same as `orthodocs`: the messages go to stderr, stdout being reserved to the protocol
| -v,--version       | **FLAG** - Display program version information and exit

## Project status

The list of features expected in the v1 release with their current status:

| Feature                   | Status
| ------------------------- | ------
| [admonitions](https://www.markdownguide.org/hacks/#admonitions)| ✔
| comment styles            | ✔
| cross-reference           | ✔
| dependency graphs         | ✔
| global values             | ✔
| source license detection  | ✔
| table of contents         | ✔

## Supported OSs

| OS            | Build | Run   | Package
| ------------- | ----- | ---   | -------
| Fedora Linux  | ✔    | ✔    | ✔
| macOS         | ✔    | ✔    | ✔
| Ubuntu Linux  | ✔    | ✔    | ✔
| Windows       | ✔    | ✔    | ✔
