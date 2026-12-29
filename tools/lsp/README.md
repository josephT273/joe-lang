# Joe Language Server

`joe-lsp` is a dependency-free C17 JSON-RPC language server built on the Joe
lexer, parser, AST, and semantic checker.

Current capabilities:

- diagnostics on open/change;
- keyword and declaration completion;
- hover information;
- go to definition;
- document symbols.

Completion is available automatically after typing and can also be invoked
with the editor's normal completion shortcut (`Ctrl+Space`).

Build it from the repository root:

```sh
make lsp
build/joe-lsp
```

The server speaks standard LSP framing over stdin/stdout. It is intended to be
launched by an editor, not run interactively.
