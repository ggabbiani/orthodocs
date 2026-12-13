# Version strings {#version-strings}

The use cases behind the version strings of the OrthoDocs executables
(`orthodocs --version`, `orthodocs-lsp --version`), written in the format of
*UML Distilled* (3rd edition, chapter 9). The activity diagrams are in
`version-strings.drawio`, in this directory.

## Context {#context}

The version (`MAJOR.MINOR.PATCH`) comes from the last git tag and is computed
when CMake configures (`git_branch_version()` in cmake-sdk): it feeds
`project(VERSION)`, CPack and `commons/config.h`. The commit, with a `+` for a
working tree not clean, is generated at every build in
`commons/version_commit.h` by the target `odox_version_commit`
(`git_commit_header()` in cmake-sdk), rewritten only when it changes and
included only by `commons/src/globals.cpp` and `lsp/src/main.cpp`.

Actors:

- **developer**: the primary actor, who builds locally and reads
  `--version` to know which code a binary comes from;
- **build system**: CMake and Ninja, a supporting actor.

Scope: the local build directories. The CI is not concerned: it configures
from scratch before every build.

Minimal guarantee, common to every use case: no binary is built with a version
different from the last tag.

## Configure-time version {#configure-time-version}

### UC 1.1: Build after a commit {#uc-1-1}

**Primary actor:** developer. **Level:** sea level.
**Trigger:** the developer has committed since the last build.

**Main success scenario**

1. The developer runs `cmake --build build`.
2. The build system compares the last tag with the configured version: they
   match.
3. The build system reads the current commit and the working tree state.
4. The build system finds a commit different from the one in
   `version_commit.h` and rewrites the header.
5. The build system recompiles `commons/src/globals.cpp` and
   `lsp/src/main.cpp`, then relinks `orthodocs` and `orthodocs-lsp`.
6. `--version` shows the current commit.

**Extensions**

2a. The last tag differs from the configured version: see UC 1.3 and UC 1.4.

**Before:** `--version` showed the commit of the last configure.

### UC 1.2: Build of a modified working tree {#uc-1-2}

**Primary actor:** developer. **Level:** sea level.
**Trigger:** the developer has modified or added files since the last build.

**Main success scenario**

1. The developer runs `cmake --build build`.
2. The build system compares the last tag with the configured version: they
   match.
3. The build system reads the current commit and finds the working tree not
   clean.
4. The build system finds the `+` missing from `version_commit.h` and
   rewrites the header.
5. The build system recompiles the modified sources, `commons/src/globals.cpp`
   and `lsp/src/main.cpp`, then relinks.
6. `--version` shows the current commit followed by `+`.

**Extensions**

4a. The header already has the same commit and `+` (the working tree was
already not clean at the previous build): the header is left untouched, and
only the modified sources are recompiled.

4b. The developer has committed every change since the previous build: the
working tree is clean again, the `+` is removed, as in UC 1.1.

**Before:** the `+` reflected the working tree at the last configure: missing
after a later edit, still present after the changes were committed.

### UC 1.3: Build after a new version tag {#uc-1-3}

**Primary actor:** developer. **Level:** sea level.
**Trigger:** `bin/bump.py` has tagged the current commit as a new version.

**Main success scenario**

1. The developer runs `cmake --build build`.
2. The build system compares the last tag with the configured version.
3. The build system stops the build and asks to configure again.
4. The developer runs `cmake build`, then `cmake --build build`.
5. `--version` shows the new version and the current commit.

**Extensions**

2a. The last tag matches the configured version (CMake already configured
again): the build goes on as in UC 1.1.

**Before:** the build went on and `--version` showed the previous version.

### UC 1.4: Build after a checkout to another tag line {#uc-1-4}

**Primary actor:** developer. **Level:** sea level.
**Trigger:** the developer has checked out, or switched to, a commit whose
last tag differs from the configured version, i.e. a maintenance branch or an
older release to reproduce a bug.

**Main success scenario**

1. The developer runs `cmake --build build`.
2. The build system compares the last tag with the configured version.
3. The build system stops the build and asks to configure again.
4. The developer runs `cmake build`, then `cmake --build build`.
5. `--version` shows the version and the commit of the checked out code.

**Extensions**

2a. The last tag matches the configured version (another commit after the
same tag): the build goes on as in UC 1.1.

2b. The checked out commit predates `git_commit_header()`: its build system
has no check, and `--version` shows the values of the last configure, as
before.

**Before:** the build went on and `--version` showed the version and the
commit of the code checked out before.

## Development builds {#development-builds}

A build from an untagged commit gets the version of the last tag, both in
CMake and in `vscode/scripts/package.js`, so it can't be told from the release.
When such a build meets a release, the server (`serverInfo.version`) and the
extension declare the same version, and `checkVersion()` in
`vscode/src/extension.ts` sees no difference.

The version string is the name of the last tag reachable from HEAD
(`git describe --abbrev=0`): it carries neither the commit nor the distance
from the tag, so every commit between `v1.11.0` and the next tag gets the same
version. The commit alone would not be enough either: a release has a commit
too, and telling a release commit from any other one needs git. The missing
information is the distance from the tag.

### Release and development builds {#release-and-development-builds}

Let:

- **T** be the last version tag reachable from HEAD (`vX.Y.Z`, the annotated
  tag created by `bin/bump.py`);
- **N** be the distance, the number of commits between T and HEAD;
- **H** be the abbreviated HEAD commit;
- **D** be the working tree state, clean or not.

T, N and H come from `git describe --tags --long` (i.e. `v1.11.0-7-g47ab470`),
D from `git status`.

A **release build** has N = 0 and a clean working tree: its code is exactly
the tagged one. Its version is `X.Y.Z`, i.e. `1.11.0`.

A **development build** is any other build: N > 0, or a working tree not
clean, even with N = 0. Its version is `X.Y.Z+N.gH`, followed by `.dirty` for
a working tree not clean:

- `1.11.0+7.g47ab470`: 7 commits after `v1.11.0`, clean working tree;
- `1.11.0+7.g47ab470.dirty`: the same, with uncommitted changes;
- `1.11.0+0.g0aca533.dirty`: on the tag, with uncommitted changes: not the
  release.

The working tree state counts because, with the distance alone, a build of
the tagged commit with local changes would pass for the release while its code
differs: the same reason why `--version` appends `+` to the commit.

**Build version rule:** `X.Y.Z` when N = 0 and the working tree is clean,
`X.Y.Z+N.gH` otherwise, followed by `.dirty` when the working tree is not
clean. The same rule gives the version of the server (`--version`,
`serverInfo.version`) and of the `.vsix`.

`--version` of the executables in the salient cases, with `v1.11.0` on
`0aca533` and a HEAD 7 commits after it on `47ab470`:

| N | D | Build version | `orthodocs-lsp --version` |
|---|---|---|---|
| 0 | clean | `1.11.0` | `orthodocs-lsp version 1.11.0 commit 0aca533` |
| 0 | not clean | `1.11.0+0.g0aca533.dirty` | `orthodocs-lsp version 1.11.0+0.g0aca533.dirty commit 0aca533+` |
| 7 | clean | `1.11.0+7.g47ab470` | `orthodocs-lsp version 1.11.0+7.g47ab470 commit 47ab470` |
| 7 | not clean | `1.11.0+7.g47ab470.dirty` | `orthodocs-lsp version 1.11.0+7.g47ab470.dirty commit 47ab470+` |
| any | any, last tag ≠ configured version | none | none: the build stops (UC 1.3, UC 1.4) |

`orthodocs --version` is the same, with `orthodocs` in place of
`orthodocs-lsp`. `serverInfo.version` and the `.vsix` version are the "Build
version" column.

Consequences:

- the CI builds of a `v*` tag check out a clean tree at N = 0: release
  builds, so the packages and the `.vsix` of the pre-releases keep `X.Y.Z`;
- the CI builds of an untagged push have N > 0: development builds (UC 2.2);
- a local build after `bin/bump.py` has N = 0, but it is a development build
  as long as the working tree is not clean;
- two components match only with the same version string: a release never
  matches a development build, and two development builds of different
  commits never match each other.

A **released** server or extension is one from a release build, pre-releases
included: i.e. the `.vsix` attached by the CI to the `v1.11.0` release.

The format uses the SemVer build metadata (`+…`), checked on 2026-12-13 with
vsce 3.9.2 and Codium 1.143:

- `vsce package <version> --no-update-package-json` (as
  `vscode/scripts/package.js` runs it) writes the whole version, metadata
  included, in the `.vsix` manifest;
- Codium installs a development `.vsix` over the release as a distinct
  version, a development `.vsix` over another one, and the release back over
  a development one, without `--force`.

The SemVer pre-release form (i.e. `1.11.1-dev.7+g47ab470`) is not needed: it
would name a version that may never exist.

Publishing to the VS Marketplace or Open VSX is not concerned: only release
builds are published, with a plain `X.Y.Z`.

Implementation:

- server: `GitCommitHeader.cmake` (cmake-sdk) computes the build version from
  `git describe --long` and `git status` at every build and writes it as
  `ODOX_BUILD_VERSION` in `commons/version_commit.h`; `cli::buildVersion()`
  returns it to `lsp/src/server.cpp` (`serverInfo.version`), which so doesn't
  include the generated header;
- extension: `buildVersion()` in `vscode/src/version.ts` applies the same rule
  for `vscode/scripts/package.js`; `versionWarning()` compares the versions in
  `checkVersion()`, with a dedicated warning when a development build is on
  either side.

### Use cases {#development-builds-use-cases}

The main success scenarios describe the behaviour with the build version
defined above, the "Before" lines the behaviour before it.

Actors:

- **developer**: the primary actor;
- **build system**: CMake and Ninja, building the server;
- **CI**: building the packages and the `.vsix` at every push;
- **extension**: the OrthoDocs extension running in Codium, starting the
  server and checking its version.

Out of scope:

- the Extension Development Host: the extension version is `0.0.0`, the
  check is skipped and the server comes from `build/bin`;
- the CI builds of a `v*` tag: server and `.vsix` have the release version.

#### UC 2.1: Use a locally installed development build with the released extension {#uc-2-1}

**Primary actor:** developer. **Level:** sea level.
**Status:** implemented.

**Main success scenario**

1. The developer builds an untagged commit and runs `cmake --install`.
2. The build system installs a server carrying the development version.
3. The developer opens Codium, with the released extension installed.
4. The extension starts the installed server and receives its version.
5. The extension finds a development server next to a released extension
   and warns the developer.
6. `--version` of the installed executables shows the development version.

**Extensions**

1a. The developer builds a tagged commit: the server has the release version.
If it matches the extension, no warning is shown.

**Before:** server and extension both declare the release version, and no warning
is shown.

#### UC 2.2: Install the CI artifacts of an untagged push {#uc-2-2}

**Primary actor:** developer. **Level:** sea level.
**Status:** implemented.

**Main success scenario**

1. The developer pushes untagged commits.
2. The CI builds the packages and the `.vsix`, all carrying the same
   development version.
3. The developer downloads the artifacts and installs a package and the
   `.vsix`.
4. Codium shows the development version on the extension page.
5. The extension starts the server: their versions match, no warning is
   shown.
6. `--version` of the installed executables shows the development version.

**Extensions**

3a. The developer installs only the package, next to the released extension:
the extension warns as in UC 2.1.

3b. The developer installs only the `.vsix`, next to the released server: the
extension warns as in UC 2.3.

**Before:** packages and `.vsix` carry the release version of the last tag with
later code.

#### UC 2.3: Install a locally packaged `.vsix` with the released server {#uc-2-3}

**Primary actor:** developer. **Level:** sea level.
**Status:** implemented.

**Main success scenario**

1. The developer runs `npm run package` in `vscode/` on an untagged commit.
2. The `.vsix` carries the development version.
3. The developer installs it in Codium, which handles it as a version
   different from the installed release.
4. The extension starts the released server and receives its version.
5. The extension finds a released server next to a development extension and
   warns the developer.

**Extensions**

1a. The developer packages a tagged commit: the `.vsix` has the release
version. If it matches the server, no warning is shown.

**Before:** the `.vsix` declares the release version of the last tag, and no
warning is shown.
