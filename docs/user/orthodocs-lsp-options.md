# orthodocs-lsp options

The output of `orthodocs-lsp --help`, generated at every build: don't edit.

```text
OrthoDocs language server: speaks LSP over stdin/stdout.


orthodocs-lsp [OPTIONS]


OPTIONS:
  -h,     --help              Print this help message and exit
  -s,     --src-root TEXT:DIR source tree root, as for orthodocs (default: the workspace folder
                              received from the editor)
  -d,     --doc-root TEXT:DIR document tree root, as for orthodocs: the relative image paths of
                              the annotations are resolved from the pages generated there (no
                              images in the hover when missing)
          --decorations TEXT [!]
                              prefix marking a comment as an annotation, i.e. '!' in '//!' and
                              '/*!'. When empty (''), every comment is an annotation, the
                              decorated ones ('//!', '///', '/*!', '/**') read without their
                              decoration
  -p,     --private TEXT [__]
                              prefix of the private names (variables, functions and modules),
                              left out of the documentation
  -o,     --orthodox, --unorthodox{false}
                              parameter annotations precede the parameter (--orthodox, the
                              default) or follow it (--unorthodox)
  -V,     --verbosity LEVEL [error]
                              message verbosity: trace, debug, info, warn, error, critical or
                              off. The messages go to stderr, stdout being reserved to the
                              protocol
          --lib-path TEXT ... library directory searched for the include/use files, before
                              OPENSCADPATH and the OpenSCAD library directories (repeatable)
  -v,     --version           Display program version information and exit
```
