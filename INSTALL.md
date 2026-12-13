# Installing OrthoDocs

This project uses CMake as build system: use a version as recent as possible.

## Per-user installation

For installing OrthoDocs in user-domain proceed as below:

```bash
# change directory where this repo is located
cd /path/to/OrthoDocs/sources
# configure the build
cmake -S . -B build
# build and install
cmake --build build --target install
```

To generate source `.tar.gz` and `.zip` packages:

```bash
cmake --build build --target package_source
```

With this kind of installation remember that:

- no admin privilege is required for [un]install
- the `orthodocs` command will be available to the installer user only
- system-domain is untouched

Even if thought as a temporary installation for developers, there is nothing wrong using this type of installation as 'final'. Only remember that  - depending on the hosting system type - it may be necessary to manually add the BINDIR (the directory containing the executables) to the user command path as described in the table below:

| Os        | installation prefix           | BINDIR                                                |
| --------- | ----------------------------- | ----------------------------------------------------- |
| Linux     | $HOME/.local [^1]             | -                                                     |
| macOS     | $HOME/.local [^2]             | add in command path modifying the user shell profile  |
| Windows   | %LOCALAPPDATA%\OrthoDocs [^4] | add to the user PATH environment variable             |

## System-wide installation

For a system-wide installation use the provided packages on site or generate the OS dependent package by yourself typing the following commands:

```bash
# change directory where this repo is located
cd /path/to/OrthoDocs/sources
# configure the build
cmake -S . -B build
# build and generate the package
cmake --build build --target package
```

The OS dependent packages will use as installation prefix one of the following:

| Os        | installation prefix           |
| --------- | ----------------------------- |
| Linux     | /usr [^1]                     |
| macOS     | /opt/OrthoDocs [^3]           |
| Windows   | %PROGRAMFILES%\Orthodocs [^5] |

With this kind of installation remember that:

- admin privileges are required
- the `orthodocs` command will be available to all users
- system-domain is modified in both the filesystem and - depending on the target OS - the system path

## VSCodium / VS Code extension

The *OrthoDocs for OpenSCAD* extension brings syntax and semantic highlighting, syntax errors, unknown modules and functions, document outline, documentation on hover, go to definition and the preview in OpenSCAD to VSCodium and VS Code. The language features come from `orthodocs-lsp`, the OrthoDocs language server.

The extension is released in two kinds of packages:

| Package                                         | Server                                     | Platforms
| ----------------------------------------------- | ------------------------------------------ | ---------
| `orthodocs-openscad-«platform»-«version».vsix`  | bundled: nothing else to install           | `linux-x64` (glibc 2.35 or later: Ubuntu 22.04, Debian 12, Fedora 36 and later), `win32-x64`, `darwin-arm64` (macOS 13 or later)
| `orthodocs-openscad-«version».vsix`             | the installed one: install OrthoDocs first | any other

With the generic package, install OrthoDocs first (a package, or one of the installations above): the extension and OrthoDocs must have the **same version**, a warning is shown when they differ.

1. Download the package for your platform from the [releases](https://github.com/ggabbiani/orthodocs/releases).
2. Install it, either from the command line:

   ```bash
   codium --install-extension orthodocs-openscad-linux-x64-«version».vsix   # VSCodium
   code   --install-extension orthodocs-openscad-linux-x64-«version».vsix   # VS Code
   ```

   or from the editor: *Extensions* view → `…` menu → *Install from VSIX…*

3. Reload the window, or restart the editor.

The server bundled in a platform package is used first. The generic package looks for `orthodocs-lsp` in `PATH`, then in the installation directories of the OrthoDocs packages, per-user installations first:

| Os        | searched after `PATH`                                                                                     |
| --------- | --------------------------------------------------------------------------------------------------------- |
| Linux     | `$HOME/.local/bin`                                                                                        |
| macOS     | `$HOME/.local/bin`, `/opt/OrthoDocs/bin` [^6]                                                             |
| Windows   | `%LOCALAPPDATA%\OrthoDocs\bin`, `%PROGRAMFILES%\OrthoDocs\bin`                                          |

When `orthodocs-lsp` is somewhere else (i.e. a build directory), set its full path in the `orthodocs.server.path` setting: it wins over the bundled server too.

The preview in OpenSCAD (F5) needs [OpenSCAD](https://openscad.org/downloads.html), searched in `PATH`, then in its installation directories (`%PROGRAMFILES%\OpenSCAD` on Windows, `/Applications/OpenSCAD.app` on macOS, flatpak on Linux). A different command, flags included, can be set in `orthodocs.openscad.command`. In OpenSCAD, enable *Design → Automatic Reload and Preview* to see the preview updated at every save.

Other OpenSCAD extensions are not needed: disable them, otherwise highlighting, errors and outline could show up twice.

[^1]: on Linux systems `$HOME/.local/bin` and `/usr/bin` are assumed to be in system path **by default**

[^2]: on macOS systems `$HOME/.local/bin` is not in user path, to use `orthodocs` either call its full path or modify the **user default-shell profile**

[^3]: on macOS `/opt/OrthoDocs` is not in system path, the installer will modify system PATH populating the `/etc/paths.d/` drop-in directory and refreshing the system by calling the `path_helper`

[^4]: On Windows %LOCALAPPDATA% corresponds to `C:\Users\{user name}\AppData\Local`. The bin directory `C:\Users\{user name}\AppData\Local\OrthoDocs\bin` must be set manually in the **user path**

[^5]: On Windows %PROGRAMFILES% corresponds to `C:\Program Files`. The bin directory `C:\Program Files\OrthoDocs\bin` can be set in **system path** during the package installation

[^6]: on macOS applications started from the Finder don't see the paths added in `/etc/paths.d/`: that's why the extension searches `/opt/OrthoDocs/bin` by itself
