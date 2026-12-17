# Installation

OrthoDocs has two parts, installed separately:

- **OrthoDocs**: the `orthodocs` command, which generates the documentation, and the `orthodocs-lsp` language server. Install it to generate documentation, or to use the language server with an editor other than VSCodium and VS Code.
- **OrthoDocs for OpenSCAD**: the VSCodium / VS Code extension. Its packages for Linux, Windows and macOS bundle the language server: to edit OpenSCAD files you don't need OrthoDocs installed.

Both are attached to every [release](https://github.com/ggabbiani/orthodocs/releases). The extension is also on the [VS Marketplace](https://marketplace.visualstudio.com/items?itemName=ggabbiani.orthodocs-openscad) and on [Open VSX](https://open-vsx.org/extension/ggabbiani/orthodocs-openscad).

## OrthoDocs packages

Download the package for your system from the [releases](https://github.com/ggabbiani/orthodocs/releases), then install it as below. The packages need administrator rights and install OrthoDocs for every user.

| System                                    | Package                                   | Installed in
| ----------------------------------------- | ----------------------------------------- | ------------
| Fedora Linux 39 or later, x86-64          | `orthodocs-«version»-«release».fc«N».x86_64.rpm` | `/usr`
| Ubuntu 22.04, Debian 12 or later, x86-64  | `orthodocs_«version»_amd64.deb`           | `/usr`
| macOS 13 or later, Apple Silicon          | `orthodocs_«version»-«release»-darwin_arm64.pkg` | `/opt/OrthoDocs`
| Windows 10 or later, x86-64               | `orthodocs_«version»-«release»-win64.exe` | `C:\Program Files\OrthoDocs`

### Fedora

```bash
sudo dnf install ./orthodocs-«version»-«release».fc«N».x86_64.rpm
```

### Ubuntu and Debian

```bash
sudo apt install ./orthodocs_«version»_amd64.deb
```

The `./` tells `apt` that it is a file, not a package of the repositories.

### macOS

Open the `.pkg` file and follow the installer, or from a terminal:

```bash
sudo installer -pkg orthodocs_«version»-«release»-darwin_arm64.pkg -target /
```

The installer adds `/opt/OrthoDocs/bin` to the system path (a file in `/etc/paths.d`): open a new terminal to use `orthodocs`. Applications started from the Finder don't see that path: the VSCodium / VS Code extension searches `/opt/OrthoDocs/bin` by itself.

### Windows

Run the installer. It can add `C:\Program Files\OrthoDocs\bin` to the system path: accept, to use `orthodocs` from any terminal.

### Check the installation

```bash
orthodocs --version
orthodocs-lsp --version
```

## The VSCodium / VS Code extension

The extension is released in two kinds of packages:

| Package                                         | Language server                            | Systems
| ----------------------------------------------- | ------------------------------------------ | -------
| `orthodocs-openscad-«platform»-«version».vsix`  | bundled: nothing else to install           | `linux-x64` (glibc 2.35 or later: Ubuntu 22.04, Debian 12, Fedora 36 and later), `win32-x64`, `darwin-arm64` (macOS 13 or later)
| `orthodocs-openscad-«version».vsix`             | the installed one: install OrthoDocs first, of the same version | any other

### From the VS Marketplace (VS Code)

In the *Extensions* view, search for **OrthoDocs for OpenSCAD** and install it, or from the command line:

```bash
code --install-extension ggabbiani.orthodocs-openscad
```

VS Code picks the package for your system by itself, and updates it at every release. See its [Marketplace page](https://marketplace.visualstudio.com/items?itemName=ggabbiani.orthodocs-openscad).

### From Open VSX (VSCodium)

In the *Extensions* view, search for **OrthoDocs for OpenSCAD** and install it, or from the command line:

```bash
codium --install-extension ggabbiani.orthodocs-openscad
```

VSCodium picks the package for your system by itself, and updates it at every release. See its [Open VSX page](https://open-vsx.org/extension/ggabbiani/orthodocs-openscad).

### From the releases

To try a pre-release, or with no access to the marketplaces, install the package for your system by hand, in either editor.

1. Download the package for your system from the [releases](https://github.com/ggabbiani/orthodocs/releases).
2. Install it, either from the command line:

   ```bash
   codium --install-extension orthodocs-openscad-linux-x64-«version».vsix   # VSCodium
   code   --install-extension orthodocs-openscad-linux-x64-«version».vsix   # VS Code
   ```

   or from the editor: *Extensions* view → `…` menu → *Install from VSIX…*
3. Reload the window, or restart the editor.

The editor keeps an extension installed from a `.vsix` at that version, and never updates it from the marketplace. To move to the marketplace, uninstall it, then install it from the marketplace, as above. The `orthodocs.*` settings are kept.

Disable any other OpenSCAD extension: otherwise highlighting, errors and outline could show up twice.

The bundled language server is used first. The generic package looks for `orthodocs-lsp` in `PATH`, then in the installation directories of OrthoDocs:

| System    | searched after `PATH`
| --------- | ---------------------
| Linux     | `$HOME/.local/bin`
| macOS     | `$HOME/.local/bin`, `/opt/OrthoDocs/bin`
| Windows   | `%LOCALAPPDATA%\OrthoDocs\bin`, `%PROGRAMFILES%\OrthoDocs\bin`

When `orthodocs-lsp` is somewhere else, set its full path in the `orthodocs.server.path` setting: it wins over the bundled server too. With the generic package, OrthoDocs and the extension must have the same version: a warning is shown when they differ.

The preview in OpenSCAD (F5) needs [OpenSCAD](https://openscad.org/downloads.html): see the [extension settings](https://github.com/ggabbiani/orthodocs/blob/trunk/vscode/README.md#settings).

## Building from sources

On other systems, or to have the latest changes, build OrthoDocs from its sources. It needs:

- a C++20 compiler (gcc), CMake, Java (ANTLR4 generates the parser at build time), Boost 1.71 or later;
- Python 3.10 or later, for the tests only;
- Node.js and npm, for the editor extension only.

```bash
git clone --recurse-submodules https://github.com/ggabbiani/orthodocs.git
cd orthodocs
cmake -S . -B build
cmake --build build
```

Then install it for your user only, with no administrator rights:

```bash
cmake --install build
```

The installation directory is chosen when CMake configures (the `orthodocs` command records it): don't change it with `--prefix` at install time.

| System    | per-user installation      | to add to the command path
| --------- | -------------------------- | --------------------------
| Linux     | `$HOME/.local`             | nothing: `$HOME/.local/bin` is in the path by default
| macOS     | `$HOME/.local`             | `$HOME/.local/bin`, in the profile of your shell
| Windows   | `%LOCALAPPDATA%\OrthoDocs` | `%LOCALAPPDATA%\OrthoDocs\bin`, in the user `PATH`

You can also build the package of your system and install it as above:

```bash
cmake --build build --target package
```

The generic extension package, using the server just installed, is built in `vscode/`: see the [developer notes](https://github.com/ggabbiani/orthodocs/blob/trunk/DEVELOPMENT.md).

## Uninstalling

| Installed with  | Uninstall with
| --------------- | --------------
| `.rpm`          | `sudo dnf remove orthodocs`
| `.deb`          | `sudo apt remove orthodocs`
| `.pkg` (macOS)  | macOS packages have no uninstaller: `sudo rm -rf /opt/OrthoDocs /etc/paths.d/100-orthodocs`, then forget the package receipts with `pkgutil --pkgs \| grep org.gabbiani.orthodocs \| xargs -n1 sudo pkgutil --forget`
| `.exe`          | *Settings → Apps*, *OrthoDocs*, or the uninstaller in `C:\Program Files\OrthoDocs`
| from sources    | remove the files listed in `build/install_manifest.txt`
| the extension   | *Extensions* view → *OrthoDocs for OpenSCAD* → *Uninstall*, or `codium --uninstall-extension ggabbiani.orthodocs-openscad`
