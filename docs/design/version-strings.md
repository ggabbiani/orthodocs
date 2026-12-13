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
