# General TODOs

## TODOs for v1.0

- [x] manage global variables;
- [x] recognize standard comment patterns;
- [x] implement i/o parameters for source directory scan;
- [x] implement static analysis of package relations with mermaid;
- [x] rewrite generator;
- [x] implement [Table of Contents](https://www.markdownguide.org/hacks/#table-of-contents)
- [x] implement cross-reference
- [x] implement [Admonitions](https://www.markdownguide.org/hacks/#admonitions)
- [x] fix packages with proper path (a package can be nested)
- [x] implement a regex based license identification;
- [x] fix bug on repeated cli argument --pkg-deps (and likely also to others)
- [x] implement license recognition on packages
- [x] connect to sonarcloud
- [x] finalize input sources management from CLI
- [x] set -i,--ignore-prefix cli option as multiple option
- [x] adopt SPDX License schema
- [x] implement boost unit tests
- [x] move bin(s) from bash to python
- [x] implement reverse comment annotation;

## TODOs for next minor release

- [x] language server outline: it shows only what orthodocs documents, since the document index excludes private (`__` prefix) and nested items. Evaluate a server option to show them too;
- [x] language server: a duplicate definition in the same file makes the SCAD listener throw ("Duplicate key"). The server catches it, but reports it at the start of the file: it should point to the duplicate definition;
- [x] VSCodium client: provide its own OpenSCAD syntax highlighting, removing the dependency on other OpenSCAD extensions for it;
- [x] language server: semantic tokens from the parser references, on top of the TextMate grammar: functions, modules, parameters and variables told apart, built-ins and deprecated built-ins marked (function literal, let and for variables are plain variables);
- [x] VSCodium client: preview in OpenSCAD (F5, editor title button): the whole command line in 'orthodocs.openscad.command';
- [x] language server: diagnostics and outline call lsp::line() for every item, scanning the text from its start each time: split the lines once (lsp::lines()), as for the semantic tokens;
- [ ] VSCodium client: multi-root workspaces use the first folder for every file: the source root received with 'initialize' and the base of 'orthodocs.srcRoot'/'orthodocs.docRoot'. Needs a root (and settings) per folder, i.e. one server per folder;
- [x] language server hover: packages reached through OPENSCADPATH (library directories) are not searched, only the ones under the source root. Searched as OpenSCAD does: next to the including file, then '--lib-path' ('orthodocs.openscad.libraries'), OPENSCADPATH, the user and the installed library directories;
- [x] language server: the first file opened pays the parse of its whole closure (i.e. OFL artifacts/box.scad: 207 dependencies, 185 from NopSCADlib, about 40k lines). Release build profiled with perf: about 90% of the time in the ANTLR adaptive prediction. Two-stage parse (SLL with bail out, full LL only on failure), then the grammar aligned with OpenSCAD where the decision profile (parser.setProfile) showed the costliest lookahead: module instantiations without their child (85% of the prediction time together with the next one), list comprehensions outside vectors, vectors and ranges told apart only after their first element. box.scad from 6.5 to 0.5 s (Release), the OFL documentation from 2.8 to 0.7 s. Not done (minor): ANTLR BitSet calls the libgcc __popcountdi2, an instruction with -mpopcnt (x86-64-v2);
- [x] README: the OFL example links are broken (404): the OFL documentation moved from 'orthodocs/' to 'docs/api-docs/' with the mkdocs migration. Table of Contents on the mkdocs site (https://ggabbiani.github.io/OFL/main/api-docs/toc/: 'main' comes from the mike versioning, a different alias would break it again), sources on GitHub ('docs/api-docs');
- [ ] SCAD grammar: systematic comparison with the OpenSCAD one (src/core/parser.y), rule by rule: only what OpenSCAD accepts must be accepted. Known so far: a module child ('sons') is mandatory (fixed), but it can still be any statement: an assignment, a module or function definition, include/use are accepted, OpenSCAD accepts only ';', a block, another module instantiation (with modifiers, for and if included) or 'let';
- [x] language server hover: cross-references inside annotations ('name()', 'name{}', 'variable name') are links to the definitions visible from the annotated file; 'package name' is not linked yet (needs a map of the package names);
- [x] language server hover: Markdown tables have no borders and no spacing between columns. Not a plugin issue: the hover CSS of VS Code (and so of VSCodium) has no rules for tables. Nothing to change on our side, see [microsoft/vscode#143884](https://github.com/microsoft/vscode/issues/143884);
- [x] language server hover: a name passed as a positional argument (i.e. 'octant' in 'fl_octant(octant, bbox=bbox)') shows only the variable it refers to; show also the documentation of the callee parameter it is bound to (needs the positional arguments recorded with their index and callee);
- [x] README: highlight the source analysis of the language server and its ability to find real errors (i.e. on OFL: names not visible as OpenSCAD sees them, undefined functions, duplicate parameters, stacked modifiers rejected before the grammar fix);
- [ ] language server: unknown variables too (needs the local scopes of for, let, list comprehensions and function literals; '$' variables are dynamic);
- [ ] language server: unknown names in files meant to be included are reported as if standalone (OpenSCAD looks them up in the including file): evaluate a lower severity for them (needs to know who includes whom).
- [ ] language server: OpenSCAD built-in functions and modules are hard-coded lists (server.cpp), kept in sync with the OpenSCAD sources by hand: they don't follow the installed OpenSCAD version and mix stable and experimental ones (i.e. 'roof', 'fill', 'textmetrics', 'object' exist only with their experimental feature enabled); hover and go to definition show nothing on them (no documentation, no signature);
- [x] language server hover: the images of the annotations are not shown (i.e. OFL artifacts/din_rails.scad, '![DIN rails](800x600/fig-din_rails.png)', 10 files in OFL). Their relative paths are relative to the generated page (OFL docs/api-docs/artifacts/), while the hover is a string with no location: the server needs the same '--src-root' and '--doc-root' of orthodocs ('orthodocs.srcRoot', 'orthodocs.docRoot') and sends the found images as absolute 'file:' URIs. Without '--src-root' the server takes the workspace folder from 'initialize';
- [ ] once the VSCodium plugin is complete: add Dependabot (GitHub Actions, npm dependencies of vscode/);
- [x] VSCodium client: bundle the extension (i.e. esbuild), now 240 files of which 186 JavaScript;
- [x] VSCodium client: build the .vsix in the tag CI and attach it to the release, next to the other packages.

## Others

- [ ] implement a better error listener;
- [ ] improve ToC with a first line referring indexed paragraphs;
- [ ] set -i,--ignore-prefix cli option as a regex
- [x] fix heading id bug on items containing dollar ('$') character inside
- [ ] implementing code coverage
- [x] CI Windows: MSYS2 deprecates the MINGW64 environment, migrate to UCRT64 (or CLANG64). Migrated to UCRT64: same GCC and libstdc++ as Linux, the Universal C Runtime of Windows 10 and later
- [x] version string of the executables computed at configure time (cmake-sdk cdk.cmake, git_branch_version()): 'cmake --build' keeps the values of the last configure until CMake configures again. Use cases (docs/design/version-strings.drawio): after a commit, the old commit (UC 1.1); after an edit, no '+' (UC 1.2); after a new tag (bin/bump.py), the old version (UC 1.3); after a checkout or switch to another tag line, e.g. a maintenance branch, the old version and commit (UC 1.4). Decided: the commit moves from config.h to a generated version_commit.h, included only by commons/src/globals.cpp and lsp/src/main.cpp; a target always out of date ('add_custom_target(... ALL)' running a 'cmake -P' script) rewrites it at every build, only when its content changes (2 sources recompiled instead of the 11 including config.h); the same script compares the last tag ('git describe --abbrev=0') with the configured version and stops the build when they differ ("run 'cmake build'"), so no binary leaves with an outdated version. CI is not affected (clean configure). The reusable script belongs to the cmake-sdk submodule.
  Done: cmake-sdk git_commit_header() and GitCommitHeader.cmake, target 'odox_version_commit' (commons and orthodocs-lsp depend on it). Checked on the Debug build: no recompilation without changes, only the 2 sources when the commit changes, build stopped on a version mismatch;
- [x] development builds have the version of the last release (i.e. 1.9.0 with commits after v1.9.0), so a development server or .vsix can't be told from the release one. Recognizable development version when HEAD is not on a tag, i.e. '1.9.0+3.gb7ba5bc' (SemVer build metadata: a '-dev' pre-release suffix would rank it before 1.9.0) or '1.9.1-dev.3'. Constraints: the suffix lives only in the version string (project(VERSION) and the CPack package versions stay numeric, tag builds unchanged); the server and the .vsix must get the same string, or the extension warns about different versions; check what vsce and VSCodium accept as an extension version. bin/bump.py is not affected as long as the suffix never becomes a tag: it reads 'git describe --abbrev=0' and requires a plain 'x.y.z' (VERSION_RE), so a tag like 'v1.9.1-dev' would break it. Related to the .vsix built by CMake below, which takes its version from CMake.
  Done (docs/design/version-strings.md, use cases UC 2.1 to 2.3): build version 'X.Y.Z' for a release build (0 commits after the last tag, clean working tree), 'X.Y.Z+N.gH[.dirty]' for any other build; SemVer build metadata checked with vsce 3.9.2 and Codium 1.143 (distinct versions, no pre-release form needed). Server: cmake-sdk GitCommitHeader.cmake writes ODOX_BUILD_VERSION at every build, used by --version and serverInfo.version (cli::buildVersion()). Extension: vscode/src/version.ts, the same rule for scripts/package.js and a dedicated warning in checkVersion() when a development build is on either side;
- [ ] .vsix built by CMake (the UCRT64 migration it waited for is done). 'ODOX_VSCODE' option (default OFF): when ON, Node and npm are required at configure time (build dependencies only, never package ones), the .vsix is part of 'all' with the CMake version, the client tests run in ctest, the .vsix is installed as a file in share/orthodocs (packages included: extensions are per user, a package can't install them). Sub-option 'ODOX_VSCODE_INSTALL': the per-user 'cmake --install' also runs 'codium/code --install-extension'. The CI package jobs need Node (Windows/MSYS2 included, hence after the migration); then INSTALL.md documents the installation of the .vsix from share/orthodocs
- [x] fix problem with Markdown paragraph ids containing the '$' character. In that case the link resolution can fail depending on the backend engine used. While GitHub manages this cases properly, other engines like mkdocs fail.  A possible solution is to modify the function headingId() in the markdown extension.cpp substituting the '$' character with a well defined pattern like **_DOLLAR_** for example.
  Fixed with deterministic explicit heading ids ('{#id}', needs the mkdocs 'attr_list' extension): '$' becomes 'dollar-', case and non-ASCII characters are preserved.
- [x] orthodocs's grammar rejects if (...) each [...] inside lists
- [ ] language server hover (minor): the footer shows an absolute path for the files outside '--src-root' (i.e. NopSCADlib with 'orthodocs.srcRoot' set to 'lib/OFL'): show it relative to the workspace folder, or to the library directory it was found in;
- [ ] orthodocs: warn about the images of the annotations whose relative path doesn't exist from the generated page (the same check the language server does for the hover), finding the broken images before publishing;