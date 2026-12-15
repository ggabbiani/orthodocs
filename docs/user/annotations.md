# Writing annotations

OrthoDocs documents your sources even without a single comment: every public variable, function and module of every source file, with its parameters and their default values. Annotations add your own descriptions, and they are shown both in the generated documentation and in the editor hover.

## What is documented

Each source file is a **package**, with its own page. For every package OrthoDocs documents:

| Item              | Always                              | With annotations
| ----------------- | ----------------------------------- | ----------------
| package           | dependencies (`include` and `use`), as a list or a graph | description, license
| variable          | name and default value              | description
| function          | signature: name, parameters and defaults | description, parameter descriptions
| module            | signature: name, parameters and defaults | description, parameter descriptions

Only the definitions at the top level of a file are documented. Definitions nested inside a module, and the private ones (see [Private names](#private-names)), are left out of the documentation: the editor shows them anyway.

## Annotations

An **annotation** is a comment placed where it documents something: before a package, a variable, a function, a module or a parameter (see [Where annotations go](#where-annotations-go)). Comments in any other position are always ignored.

Not every comment in those positions is meant for the documentation, though: a comment before a variable could just as well be a note for whoever maintains the code. That is what the **decoration** is for. It is a prefix right after the comment start, and only the comments carrying it are annotations. By default the decoration is `!`:

```openscad
//! a single line annotation

/*!
 * a multi-line annotation,
 * with a leading '*' on every line
 */

/*! a multi-line annotation
    without the leading '*' */

// an ordinary comment: never documented with the default decoration
```

The decoration is set with the `--decorations` option (the `orthodocs.decorations` setting of the editor extension):

- `--decorations @`: the annotations are the `//@` and `/*@` comments;
- `--decorations ""`: no decoration, **every comment in a documentation position is an annotation**. This documents sources already commented, with no change, as long as their comments in those positions are meant for the documentation. The decorated comments are annotations too, read as the plain ones: a run of `!`, `/`, `*`, `@` and `<` right after the comment start is a decoration and stays out of the text, so `//!`, `///`, `/*!` and `/**` (Javadoc) comments are all documented.

A single line annotation needs a blank after the decoration, or after `//` when there is none: `//!text` and `//text` are never annotations.

The `*` at the start of the lines of a multi-line annotation are removed, as long as they are aligned in the same column.

## Where annotations go

An annotation documents what follows it:

| To document       | place the annotation
| ----------------- | --------------------
| a package         | first in the file, before any statement
| a variable        | just before the variable
| a function        | just before the function definition
| a module          | just before the module definition
| a parameter       | just before the parameter, inside the parentheses

```openscad
/*!
 * Basic shapes: this is the package annotation.
 */

//! default side of the shapes
size = 10;

/*!
 * A cube with side «side».
 */
module box(
  //! side length
  side = size,
  //! true to center the cube on the origin
  center = false
) cube(side, center = center);
```

The first annotation of a file always belongs to the package: a file without a package annotation starts with the annotation of its first definition, so put a package annotation first.

### Parameter annotations after the parameter

With `--unorthodox` (the `orthodocs.unorthodox` setting), parameter annotations follow their parameter instead of preceding it:

```openscad
module box(
  side = size,      //! side length
  center = false    //! true to center the cube on the origin
) cube(side, center = center);
```

## Private names

OpenSCAD has no way to keep a definition out of a library interface. OrthoDocs leaves out of the documentation the variables, functions and modules whose name starts with a private prefix, by default `__` (`--private`, the `orthodocs.private` setting):

```openscad
function __half(x) = x / 2;   // not documented
```

Parameters are always documented, whatever their name.

## What annotations can hold

The text of an annotation is Markdown, copied as it is into the generated page and the hover. On top of that OrthoDocs recognizes a few patterns.

### Cross-references

These references become links to the documentation of the item, wherever it is defined in the documented sources:

| Write             | to link
| ----------------- | -------
| `name()`          | the function `name`
| `name{}`          | the module `name`
| `variable name`   | the variable `name`
| `package name`    | the package `name`

```openscad
//! A box of side variable size: see box{} and half().
```

A `package` reference links only the packages at the top of the source tree (`package shapes`, not `package lib/shapes`).

### Admonitions

A note, tip, warning, caution or important line, written in bold:

```openscad
/*!
 * __NOTE:__ the cube is not centered by default.
 *
 * **Warning:** side must be positive.
 */
```

With the `--admonitions` option, `orthodocs` puts the corresponding emoji in front of them (`:memo:`, `:bulb:`, `:warning:`, `:caution:`, `:important:`): GitHub shows them, mkdocs needs an emoji extension (see [With mkdocs](generator.md#with-mkdocs)).

### Images

Images are Markdown images. A relative path is relative to the **generated page**, that is to the place of the page in the document tree, not to the source file:

```openscad
//! ![The box](images/box.png)
```

With the source `src/shapes.scad` and `--doc-root docs`, the page is `docs/shapes.md` and the image `docs/images/box.png`.

The editor shows the images in the hover when it knows where the documentation is generated: see the `orthodocs.srcRoot` and `orthodocs.docRoot` settings of the [extension](https://github.com/ggabbiani/orthodocs/blob/trunk/vscode/README.md#settings).

### Licenses

An [SPDX license identifier](https://spdx.org/licenses/) in the package annotation becomes a link to the license text:

```openscad
/*!
 * Basic shapes.
 *
 * SPDX-License-Identifier: MIT
 */
```

### Examples

The sources of the OrthoDocs tests show the same library documented in every style:

- [without comments](https://github.com/ggabbiani/orthodocs/tree/trunk/unit-tests/docu-styles/ortho/lib-nocomments);
- [with the default decorations](https://github.com/ggabbiani/orthodocs/tree/trunk/unit-tests/docu-styles/ortho/lib-defdecorations);
- [with custom decorations](https://github.com/ggabbiani/orthodocs/tree/trunk/unit-tests/docu-styles/ortho/lib-custom-decorations);
- [with plain comments](https://github.com/ggabbiani/orthodocs/tree/trunk/unit-tests/docu-styles/ortho/lib-nodecorations).

For a real library see [OFL](https://github.com/ggabbiani/OFL) and its [documentation](https://ggabbiani.github.io/OFL/main/api-docs/toc/).
