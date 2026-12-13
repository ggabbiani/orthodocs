# OrthoDocs: notes for Claude

OrthoDocs (ODOX) generates Markdown documentation from annotated OpenSCAD sources. The same parser also drives `orthodocs-lsp`, a language server, and its VSCodium / VS Code client.

## Layout

- `src/`: the `orthodocs` command line.
- `commons/`: shared model and options. `cli::` options are read-only everywhere: only `main()` and `lsp::Server` may write them (friends in `commons/include/commons/globals.h`).
- `extensions/SCAD/`: the ANTLR4 grammar (`SCADLexer.g4`, `SCADParser.g4`), the parse (`src/extension.cpp`) and the listener that builds the document model.
- `extensions/Markdown/`: the Markdown writer.
- `lsp/`: the `orthodocs-lsp` language server.
- `vscode/`: the extension, written in TypeScript and bundled with esbuild.
- `bin/`: project scripts: `bump.py` (version tag), `lsp_test.py` (LSP test runner).
- `README.md` is generated from `README.md.in` at CMake configure time: edit `README.md.in`, then reconfigure to refresh `README.md`, and commit both.
- `TODO.md` holds the open and done items. Mark an item done (`[x]`), with a short note of what was done, when it is done.

## Build and tests

- CMake with gcc. Debug builds parse about 6 times slower than Release builds: judge performance on a Release build only.
- `ctest` runs everything. The `LSP` label runs only the language server tests (unit tests plus end-to-end).
- Language server end-to-end tests: `lsp/tests/NAME.in.json` lists the messages sent to the server and `NAME.out.json` the replies expected back. They are registered in `lsp/CMakeLists.txt` with `lsp_test(NAME … OPTIONS …)` and run by `bin/lsp_test.py`.
  - Placeholders: `${SRC_ROOT}` (file URI of `lsp/tests`), `${SRC_PARENT}` (its parent as URI), `${SRC_PARENT_PATH}` (its parent as a path with `/` separators), `"<any>"` (any value; use it for the server version).
  - The source root comes from `rootUri` in `initialize`, unless `--src-root` is among the `OPTIONS`.
  - Write a new `.out.json` from the actual output, then replace every machine path with the placeholders: the tests run on Linux, macOS and Windows.
- Parse tests: `extensions/SCAD/tests-func/parse-tests/*.scad`. A file that must be rejected is registered with `PASS_REGULAR_EXPRESSION DEFAULT`.
- Pitfalls in test sources:
  - the first annotation of a file belongs to the package, not to the next definition;
  - the listener changes the current directory to the package one, so that directory must exist.
- Client: run `npm test` (TextMate grammar and unit tests) and `npm run compile` (type check and bundle) in `vscode/`.

## SCAD grammar

- The grammar must accept exactly what OpenSCAD accepts, no more and no less. The reference is a recent OpenSCAD nightly, whatever the effect on performance. A construct can be checked with `openscad -o out.echo --export-format echo file.scad`: exit code 1 means a parse error. The upstream grammar is `src/core/parser.y` in the OpenSCAD sources.
- The parse runs in two stages: SLL with bail out, then full LL with the default error strategy only on failure. Grammar ambiguities cost adaptive prediction time: profile the decisions (`parser.setProfile(true)`) before and after a grammar change.
- After a grammar or parser change, check that the outputs are unchanged, for example the generated documentation of a large library (`diff -r`) and the diagnostics and outline of every file through the language server.

## Language server

- `--src-root` and `--doc-root` mean the same as in `orthodocs`, and so do the client settings `orthodocs.srcRoot` and `orthodocs.docRoot`. Options that mean the same thing in the server and in the generator keep the same name.
- Without `--src-root`, the source root is the workspace folder received with `initialize`.
- `include` and `use` are searched as OpenSCAD does:
  1. next to the including file;
  2. the `--lib-path` directories;
  3. `OPENSCADPATH`;
  4. the OpenSCAD user library directory;
  5. the libraries installed with OpenSCAD.
- The hover is Markdown built from the annotations at request time: it does not read the generated pages and has no location of its own. Relative image paths in the annotations are relative to the generated page (`doc-root/<source path relative to src-root>`), so the server sends the images it finds as absolute `file:` URIs.

## Extension development

- The Extension Development Host runs the extension from `vscode/`. In development mode with the default `orthodocs.server.path`, it uses the server in `build/bin` (see *Development* in `vscode/README.md`).
- The folder opened in the host must not already be open in another window: otherwise the host opens with no folder.

## Windows and packages

- Windows CI uses MSYS2 UCRT64. The environment must be declared to setup-msys2 (`msystem: UCRT64`): setting `MSYSTEM` in a later step has no effect.
- MinGW executables are linked with `-static` (`ODOX_STATIC_RUNTIME`), so they import only KERNEL32 and the UCRT. Check with `objdump -p`.
- `orthodocs.bat` is relocatable (`%~dp0`). It is generated twice: by `CMakeLists.txt` for `cmake --install`, and by `CPackConfig.cmake.in` for the packages. Change both.
- After dependency upgrades, inspect the package contents (`rpm -qlp`, `dpkg-deb -c`, `7z x` on the installer).
- The extension has a `.vsix` per platform (`linux-x64`, `win32-x64`, `darwin-arm64`) bundling `orthodocs-lsp` from the CI build jobs, plus a generic one using the installed server. The Linux server is built on Ubuntu 22.04 with `ODOX_STATIC_LIBSTDCXX` (only glibc 2.35 required), the macOS one with `CMAKE_OSX_DEPLOYMENT_TARGET=13.0`: the CI checks both. `orthodocs-lsp` stays in the packages too, for other editors and the command line.

## Documentation

- The Markdown generated by `orthodocs` is published with mkdocs (`attr_list` extension): every generated heading has an explicit `{#id}`, computed by `headingId()` from the same text as the links to it, so the cross-references don't depend on the rendering engine (i.e. `variable $x`).
- As a matter of style, the generated Markdown contains no HTML: no HTML anchors.
- The hand-written documentation follows neither rule.

## Commits and releases

- Commit messages are in English: a short title, then a body explaining what changed and why.
- `bin/bump.py` creates the version tag. A pushed `v*` tag makes CI build a pre-release with every package and the `.vsix`.
- Pre-releases can come any time, for testing. Promotion to Latest happens at most once a day, only when needed, and its notes cover everything since the previous Latest release.
- Releases come from `trunk` only: `maint-v1.2` is abandoned.
- Scripts written for one specific problem (benchmarks, one-off checks) don't belong in `bin/`.
