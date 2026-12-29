# Joe Compiler Foundation

This directory contains the Phase 1 C17 frontend foundation.

## Build and test

From the repository root:

```sh
make
make test
make test-golden
make test-sanitize
CC=clang make clean all test
```

The current `joec` driver accepts one source file, lexes it, parses the
foundation grammar, prints diagnostics, and exits nonzero when diagnostics
contain an error.

## Current scope

Implemented:

- source spans and line/column diagnostics;
- keyword, identifier, numeric, string, character, comment, and operator
  lexing;
- nested block comments;
- UTF-8 validation, numeric-base/separator lexing, and escape validation;
- AST storage with stable numeric node IDs;
- parser recovery for modules, imports, structs, functions, types, blocks,
  enums, interfaces, `impl` blocks, constants, generic parameter lists,
  `let`, `return`, calls, constructors, closures, field access, indexing,
  `if`, `match` patterns, `while`, `for`, `break`, `continue`, `unsafe`,
  unary, and binary expressions;
- human-readable and JSON diagnostics;
- unit tests, valid/invalid fixtures, and a golden diagnostic test;
- GCC, Clang, AddressSanitizer, and UndefinedBehaviorSanitizer validation.
- initial Phase 2 semantic checking for local scopes, primitive types, names,
  function calls, operators, conditions, returns, and `let` inference.
- immutable-by-default local bindings with `let mut` assignment validation;
- initial local move checking for non-`Copy` values;
- conservative shared/mutable borrow checks for local bindings;
- a C17 LSP server is available under `tools/lsp`, with a VS Code client under
  `editors/vscode`;
- initial backend-independent IR and `joec --emit-c` C17 generation for integer
  arithmetic, comparisons, conditionals, `while` loops, locals, parameters,
  returns, and direct function calls.
- IR validation for `break` and `continue` loop context;
- controlled native driver commands: `joec --build` and `joec --run`;
- native `print` and `println` builtins for string literals;
- Cargo-style project scaffolding with `joec new <name>` and `joec init`;

Not implemented yet:

- module/import resolution and visibility;
- complete type checking for composite types, generics, and collections;
- project-wide import resolution; the current single-file driver accepts
  standard-library imports beginning with `std.`;
- semantic string interpolation; interpolation text is currently lexed as part
  of a string literal;
- typed HIR;
- package-aware `joec build` and `joec run`; project scaffolding exists, but
  the current compiler commands still operate on one source file;
- `for` iteration and collection ABI lowering;
- ownership checking;
- IR, code generation, and native executable generation.

Those belong to later phases or to the remaining Phase 1 parser work and are
not represented as complete functionality by this foundation.

## Phase 1 support matrix

| Component | Supported validation target |
| --- | --- |
| Compiler language | C17 |
| Unix-like build | GCC and Clang |
| Diagnostics/tests | Linux x86-64 in this repository environment |
| Memory checks | AddressSanitizer and UndefinedBehaviorSanitizer |

Other operating systems and architectures are not claimed as supported until
they have dedicated CI or reproducible validation.
