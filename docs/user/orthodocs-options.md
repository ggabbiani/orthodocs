# orthodocs options

The output of `orthodocs --help`, generated at every build: don't edit.

```text
Automatic documentation generation and static analysis tool.


orthodocs [OPTIONS] [sources...]


POSITIONALS:
  sources TEXT:PATH(existing) ... Needs: --src-root
                              files and sub-trees of the source tree to document, absolute or
                              relative to the source tree root. When missing, every source
                              under the source tree root is documented

OPTIONS:
  -h,     --help              Print this help message and exit
  -a,     --admonitions       enrich the admonitions found in the annotations with the
                              corresponding emoji
  -s,     --src-root TEXT:DIR(existing) REQUIRED
                              source tree root, an existing directory, absolute or relative to
                              the current directory
          --decorations TEXT [!]
                              prefix marking a comment as an annotation, i.e. '!' in '//!' and
                              '/*!'. When empty (''), every comment is an annotation, the
                              decorated ones ('//!', '///', '/*!', '/**') read without their
                              decoration
  -d,     --doc-root TEXT:DIR REQUIRED
                              document tree root, absolute or relative to the current
                              directory: created when missing
  -t,     --toc               generate a Table of Contents (toc.md) in the document tree root
  -i,     --ignore-prefix TEXT ...
                              package name prefix ignored when sorting the Table of Contents
                              (repeatable)
          --pd, --pkg-deps TEXT:{graph,text,svg} [text]
                              package dependencies representation: 'text' (a list of the
                              included and used packages) or 'graph' (a Mermaid graph). 'svg'
                              is accepted and gives the list
          --heading-ids TEXT:{github,explicit} [github]
                              heading anchors: 'github' (the default) for the GitHub Markdown
                              renderer, where links use the anchors GitHub computes from the
                              heading text; 'explicit' for mkdocs with its 'attr_list'
                              extension, where every heading carries an explicit '{#id}'
  -g,     --graphs TEXT:PATH(existing) ... Needs: --src-root
                              directories of the source tree, relative to its root, where a
                              dependency graph of their packages is written
  -p,     --private TEXT [__]
                              prefix of the private names (variables, functions and modules),
                              left out of the documentation
  -v,     --version           Display program version information and exit
  -V,     --verbosity LEVEL [error]
                              message verbosity: trace, debug, info, warn, error, critical or
                              off
  -o,     --orthodox, --unorthodox{false}
                              parameter annotations precede the parameter (--orthodox, the
                              default) or follow it (--unorthodox)
          --data-dir TEXT:DIR data directory (the SPDX license lists): when missing, it is
                              taken from the environment variable 'ODOX_DATADIR', set by the
                              'orthodocs' wrapper. Touch only if you know what you do
          --no-progress       do not show the progress bars: they are shown only when the
                              output is a terminal, and never with '--verbosity off'
```
