# Joe Compiler Foundation

This directory contains the Phase 1 C17 frontend foundation.

## Build and test

From the repository root:

```sh
make
make test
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
- AST storage with stable numeric node IDs;
- parser recovery for modules, imports, structs, functions, types, blocks,
  enums, interfaces, `impl` blocks, constants, generic parameter lists,
  `let`, `return`, calls, constructors, closures, field access, indexing,
  `if`, `match`, unary, and binary expressions;
- unit tests and valid/invalid source fixtures.

Not implemented yet:

- name resolution and type checking;
- ownership checking;
- IR, code generation, and native executable generation.

Those belong to later phases or to the remaining Phase 1 parser work and are
not represented as complete functionality by this foundation.
