![OrthoDocs logo](https://raw.githubusercontent.com/ggabbiani/orthodocs/trunk/docs/logo/orthodocs.svg)

# OrthoDocs

![CI](https://github.com/ggabbiani/orthodocs/actions/workflows/continuous-integration.yml/badge.svg)

OrthoDocs is an API documentation generator and static analysis tool for the
OpenSCAD scripting language.

OrthoDocs reads OpenSCAD sources, with or without annotations, and gives you:

- **the documentation of your library**: `orthodocs` writes a Markdown page for every source file, with its variables, functions and modules, their parameters and defaults, your annotations, cross-references, dependency graphs and a table of contents, ready for GitHub or, with `--heading-ids explicit`, for [mkdocs](https://www.mkdocs.org/);
- **an OpenSCAD editor that knows your library**: the *OrthoDocs for OpenSCAD* extension for VSCodium and VS Code, through the `orthodocs-lsp` language server, completes names, parameters and include paths, shows syntax errors and unknown names as OpenSCAD sees them, the documentation on hover, the outline and the semantic highlighting, goes to the definitions, and opens the file in OpenSCAD for the preview.

Both read the same annotations with the same parser. For an example of the generated documentation see the [OFL documentation](https://ggabbiani.github.io/OFL/main/api-docs/toc/).

![Package output example](https://raw.githubusercontent.com/ggabbiani/orthodocs/trunk/docs/package.png "Package output example")

## Quick start

1. **Install** the package for your system from the [releases](https://github.com/ggabbiani/orthodocs/releases), and the extension if you use VSCodium or VS Code: see [Installation](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/install.md).

2. **Annotate** your sources, if you like: an annotation is a comment placed before what it documents. By default only the comments starting with `//!` or `/*!` are annotations, so that ordinary comments stay out of the documentation; with `--decorations ""` every comment in those positions is. Without annotations the signatures are documented anyway.

   ```openscad
   /*!
    * Basic shapes.
    *
    * SPDX-License-Identifier: MIT
    */

   //! default side of the shapes
   size = 10;

   /*!
    * A cube with side «side»: see variable size.
    */
   module box(
     //! side length
     side = size,
     //! true to center the cube on the origin
     center = false
   ) cube(side, center = center);
   ```

   See [Writing annotations](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/annotations.md).

3. **Generate** the documentation of the sources under `src` into `docs`, with a table of contents:

   ```bash
   orthodocs --src-root src --doc-root docs --toc
   ```

   See [Generating the documentation](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/generator.md), publishing with mkdocs included.

4. **Edit**: open the folder of your sources in VSCodium or VS Code with the extension installed. See [The editor](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/editor.md).

## Documentation

| Guide | What it covers
| ----- | --------------
| [Installation](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/install.md) | packages, the editor extension, building from sources, uninstalling
| [Writing annotations](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/annotations.md) | where annotations go and what they can hold: cross-references, admonitions, images, licenses
| [Generating the documentation](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/generator.md) | the `orthodocs` command, its output and its options, publishing with mkdocs
| [The editor](https://github.com/ggabbiani/orthodocs/blob/trunk/docs/user/editor.md) | the language server, its source analysis and options, other editors
| [OrthoDocs for OpenSCAD](https://github.com/ggabbiani/orthodocs/blob/trunk/vscode/README.md) | the VSCodium / VS Code extension and its settings

To build OrthoDocs, try a change or contribute see the [developer notes](https://github.com/ggabbiani/orthodocs/blob/trunk/DEVELOPMENT.md) and [how to contribute](https://github.com/ggabbiani/orthodocs/blob/trunk/CONTRIBUTING.md).

## Supported systems

| System                                    | Command line and server | Editor extension
| ----------------------------------------- | ----------------------- | ----------------
| Fedora Linux 39 or later, x86-64          | `.rpm` package          | server bundled
| Ubuntu 22.04, Debian 12 or later, x86-64  | `.deb` package          | server bundled
| macOS 13 or later, Apple Silicon          | `.pkg` package          | server bundled
| Windows 10 or later, x86-64               | `.exe` installer        | server bundled
| other systems                             | build from sources      | generic package, with the server built from sources

## License

OrthoDocs is licensed under the [GNU General Public License v3.0 or later](https://github.com/ggabbiani/orthodocs/blob/trunk/LICENSE). See also the [credits](https://github.com/ggabbiani/orthodocs/blob/trunk/credits.md).
