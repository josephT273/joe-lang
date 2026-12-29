# Joe Toolchain

## Command-line interface

The planned executable is `joec`:

```text
joec new | build | run | check | fmt | lint | test | doc | lsp
joec add | clean
```

The initial driver should prioritize `check`, `build`, and `run`. Commands must
return stable nonzero exit codes for invalid source, configuration errors,
backend failures, and test failures. `--json` diagnostics are required for
editor and CI integration; human-readable output is the default.

The current Phase 3 bootstrap additionally provides
`joec --emit-c <source.joe>`, which writes C17 for the supported basic-language
subset. `joec --build` and `joec --run` now invoke a configured compiler
executable (`JOE_CC`, then `CC`, then `cc`) without a shell, but remain
single-file commands until the package model exists.

Project scaffolding is available now:

```sh
joec new hello
cd hello
joec --run src/main.joe
```

This creates `joe.toml`, `src/main.joe`, `README.md`, and `.gitignore`.
`joec init` creates the same files in an existing directory without
overwriting files. Package-aware build, dependency resolution, and lockfiles
remain future work.

## Build model

A project has a manifest, a source root, dependency declarations, and a lock
file once package management exists. Builds should be reproducible: record
compiler version, target, optimization mode, feature flags, dependencies, and
backend command. Network access is never implicit during a normal build.

## Editor tooling

The LSP server should reuse lexer, parser, name-resolution, type, and diagnostic
libraries rather than reimplementing them. Initial capabilities are document
symbols, hover, completion, definition, references, rename, formatting, and
diagnostics. Incremental analysis and cancellation are required before the LSP
is considered production-ready.

Formatter output must be deterministic and should operate on a syntax tree that
retains enough source structure to preserve comments.

## Debugging and testing

The test runner compiles test modules, isolates test cases where possible, and
reports source locations. A future Debug Adapter Protocol implementation should
emit DWARF-compatible information through the selected native backend.

## Integration targets

VS Code, Zed, Helix, and Neovim can consume the LSP and syntax grammars.
Editor-specific extensions must remain thin and must not contain language
semantics.

## Current LSP and VS Code support

`make lsp` builds `build/joe-lsp`. The server currently provides diagnostics,
completion, hover, go to definition, and document symbols over standard LSP
JSON-RPC. `editors/vscode` contains a client extension, Joe syntax grammar,
language configuration, and the Joe logo. The VS Code client automatically
uses `<workspace>/build/joe-lsp`; `joe.lspPath` overrides that location.

