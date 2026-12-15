# Credits

The following software is used by OrthoDocs, included via CMake FetchContent,
the bundled sources or the npm dependencies of the VSCodium extension.

## OrthoDocs and orthodocs-lsp

- [ANTLR4 C++ runtime](https://github.com/antlr/antlr4) [^antlr]
- [Boost C++ libraries](https://www.boost.org/) [^boost]
- [CLI11](https://github.com/CLIUtils/CLI11) [^cli11]
- [indicators](https://github.com/p-ranav/indicators) [^indicators]
- [JSON for Modern C++](https://github.com/nlohmann/json) (orthodocs-lsp) [^json]
- [spdlog](https://github.com/gabime/spdlog) [^spdlog]
- [UTF8-CPP](https://github.com/nemtrif/utfcpp) [^utfcpp]
- [github-slugger](https://github.com/Flet/github-slugger): the data of the GitHub heading anchors is generated from it [^slugger]

## VSCodium extension

- [vscode-languageclient](https://github.com/microsoft/vscode-languageserver-node), with vscode-jsonrpc, vscode-languageserver-protocol, vscode-languageserver-types and vscode-languageserver-textdocument [^vscode-lsp]
- [semver](https://github.com/npm/node-semver) [^semver]
- [minimatch](https://github.com/isaacs/minimatch), with @isaacs/nonrecursive-glob-match, brace-expansion and balanced-match [^minimatch]

The license texts of the npm dependencies bundled in the extension are in its `THIRD-PARTY-NOTICES.txt`.

[^antlr]: [BSD-3-Clause license](https://github.com/antlr/antlr4/blob/dev/LICENSE.txt)
[^boost]: [Boost Software License - Version 1.0](https://www.boost.org/users/license.html)
[^cli11]: [CLI11 license](https://github.com/CLIUtils/CLI11/blob/main/LICENSE)
[^indicators]: [MIT license](https://github.com/p-ranav/indicators/blob/master/LICENSE)
[^json]: [MIT license](https://github.com/nlohmann/json/blob/develop/LICENSE.MIT)
[^spdlog]: [MIT license](https://github.com/gabime/spdlog/blob/v1.x/LICENSE)
[^utfcpp]: [Boost Software License - Version 1.0](https://github.com/nemtrif/utfcpp/blob/master/LICENSE)
[^slugger]: ISC license
[^vscode-lsp]: [MIT license](https://github.com/microsoft/vscode-languageserver-node/blob/main/License.txt)
[^semver]: [ISC license](https://github.com/npm/node-semver/blob/main/LICENSE)
[^minimatch]: BlueOak-1.0.0 (minimatch, nonrecursive-glob-match), MIT (brace-expansion, balanced-match)
