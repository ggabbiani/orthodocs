# Generating the documentation

`orthodocs` reads the OpenSCAD sources under a **source tree root** and writes a Markdown page for each of them under a **document tree root**:

```bash
orthodocs --src-root «source tree root» --doc-root «document tree root» [«files and directories»...]
```

`--src-root` must exist; `--doc-root` is created when missing. Both are absolute or relative to the current directory.

## What gets documented

Without other arguments every `.scad` file under the source tree root is documented. To document only some of them, list the files and the directories, absolute or relative to the source tree root: the source tree root stays the same, so do the page paths and the links between pages.

With these sources:

    example/
    └── sources/
        ├── 2d.scad
        ├── shapes.scad
        └── utils/
            └── math.scad

the command, run in the directory containing `example`,

```bash
orthodocs --src-root example/sources --doc-root example/docs
```

writes a page for each source, in the same tree:

    example/
    ├── docs/
    │   ├── 2d.md
    │   ├── shapes.md
    │   └── utils/
    │       └── math.md
    └── sources/
        └── ...

while

```bash
orthodocs --src-root example/sources --doc-root example/docs shapes.scad utils
```

writes only `shapes.md` and `utils/math.md`.

Every page documents a package: its annotation and dependencies, then its variables, functions and modules with their signatures and annotations (see [Writing annotations](annotations.md)).

## Table of contents

`--toc` writes `toc.md` in the document tree root: every package, variable, function and module, sorted by name and grouped by initial, with a link to its documentation.

Libraries often prefix every name (`fl_` for the functions and modules of OFL, `$fl_` for its special variables): `--ignore-prefix` leaves a prefix out of the sorting, and can be repeated:

```bash
orthodocs --src-root lib --doc-root docs --toc --ignore-prefix fl_ '$fl_'
```

## Dependencies

The page of a package lists the packages it includes and uses. With `--pkg-deps graph` they are drawn as a [Mermaid](https://mermaid.js.org/) graph instead.

`--graphs` writes a dependency graph of every package under the given directories, relative to the source tree root, into a `deps.md` page in the corresponding directory of the document tree:

```bash
orthodocs --src-root lib --doc-root docs --graphs . foundation vitamins
```

writes `docs/deps.md`, `docs/foundation/deps.md` and `docs/vitamins/deps.md`.

## Messages and errors

`orthodocs` stops with an error when a source has a syntax error, telling the file, the line and the column, or when a file defines the same name twice. `--verbosity` sets how much it tells: from `trace` to `off`, `error` by default. A progress bar is shown while it works, when the output is a terminal (`--no-progress` hides it).

## Options

All the options of `orthodocs`, as printed by `orthodocs --help`: [orthodocs options](orthodocs-options.md).

The options shared with the editor have the same names and meaning in `orthodocs`, in `orthodocs-lsp` and, as settings, in the editor extension:

| `orthodocs` and `orthodocs-lsp` | editor extension setting
| ------------------------------- | ------------------------
| `--src-root`                    | `orthodocs.srcRoot`
| `--doc-root`                    | `orthodocs.docRoot`
| `--decorations`                 | `orthodocs.decorations`
| `--private`                     | `orthodocs.private`
| `--unorthodox`                  | `orthodocs.unorthodox`
| `--verbosity`                   | `orthodocs.verbosity`

## Publishing

The links between the pages point to the anchors of the headings, and Markdown renderers don't agree on how to make them: `--heading-ids` chooses the renderer.

### On GitHub

By default (`--heading-ids github`) the pages are ready for GitHub: the links use the anchors GitHub computes from the heading text, the Mermaid graphs and the admonition emoji are shown as they are. Commit the document tree and browse it on GitHub.

GitHub makes an anchor from the heading text in lower case, without punctuation and symbols: `variable $x`, `variable x` and `variable X` all become `variable-x`. In a page, a repeated anchor gets a `-1`, `-2`, ... suffix in heading order, and `orthodocs` follows the same rule, so every link reaches its item. Two consequences:

- an anchor can change when an item is added before it in the same page (i.e. `variable x` becomes `variable-x-1` when a `$x` is added): the links of the documentation are regenerated, links from elsewhere to such items may break;
- the headings inside the annotations count too: `orthodocs` reads the ATX headings (`#` to `######`), not the underlined ones.

### With mkdocs

For [mkdocs](https://www.mkdocs.org/) use `--heading-ids explicit`: every heading carries an explicit id (`### module box {#module-box}`) and the links point to it, so they don't depend on how mkdocs would compute it. `$` becomes `dollar-` and case is kept, so `variable $x`, `variable x` and `variable X` get distinct, stable ids. That syntax needs the `attr_list` extension: without it, as on GitHub, the ids show up as text in the headings and the links don't reach them.

In `mkdocs.yml`:

```yaml
markdown_extensions:
  - attr_list                 # required: the heading ids
  - tables
  - pymdownx.superfences:     # the Mermaid graphs (--pkg-deps graph, --graphs)
      custom_fences:
        - name: mermaid
          class: mermaid
          format: !!python/name:pymdownx.superfences.fence_code_format
  - pymdownx.emoji            # the admonition emoji (--admonitions)
```

The Mermaid graphs are drawn by themes supporting them, like [Material for MkDocs](https://squidfunk.github.io/mkdocs-material/); with Material, give `pymdownx.emoji` its `emoji_index` and `emoji_generator` as its documentation explains.

The `mkdocs.yml` of [OFL](https://github.com/ggabbiani/OFL/blob/main/mkdocs.yml) is a working example: its documentation is generated by

```bash
orthodocs --src-root lib/OFL --doc-root docs/api-docs --heading-ids explicit --admonitions --toc \
  --ignore-prefix fl_ '$fl_' --pkg-deps graph --graphs . artifacts foundation vitamins \
  -- artifacts foundation vitamins dxf.scad library.scad
```

where `--` ends the list of `--graphs` directories before the sources.
