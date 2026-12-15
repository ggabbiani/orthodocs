# Contributing to OrthoDocs

Bug reports, ideas and pull requests are welcome. How to build OrthoDocs and try a change is described in the [Developer notes](DEVELOPMENT.md).

## Issues

Report bugs and propose features in the [issue tracker](https://github.com/ggabbiani/orthodocs/issues). For a bug, include:

- the OrthoDocs version (`orthodocs --version`, or the *OrthoDocs* output channel of the editor);
- the operating system;
- the smallest OpenSCAD source showing the problem, with what you expected and what you got.

## Pull requests

- Open them against `trunk`.
- `ctest` must pass, and `npm test` in `vscode/` when the editor extension changes. Add tests for the change.
- Commit messages are in English: a short title, then a body explaining what changed and why.
- The SCAD grammar must accept exactly what OpenSCAD accepts, no more and no less: the reference is a recent OpenSCAD nightly. A construct can be checked with `openscad -o out.echo --export-format echo file.scad` (exit code 1 means a parse error).
- Some files are generated: change their source instead.

  | generated                         | source
  | --------------------------------- | ------
  | `README.md`                       | `README.md.in` (refreshed when CMake configures)
  | `lsp/builtins/builtins.scad`      | `bin/builtins.py` (target `builtins`, see the [Developer notes](DEVELOPMENT.md#the-openscad-built-ins))
  | `docs/user/orthodocs-options.md`, `docs/user/orthodocs-lsp-options.md` | the option descriptions in `commons/src/globals.cpp`, `src/main.cpp` and `lsp/src/main.cpp` (refreshed at every build: commit them with the change)

## License

OrthoDocs is licensed under the [GNU General Public License v3.0 or later](LICENSE): contributions are accepted under the same license.
