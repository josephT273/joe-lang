# Joe Compiler Architecture

## Pipeline

```text
source files
  -> lexer
  -> parser
  -> lossless syntax tree / AST
  -> name resolution
  -> type checking
  -> ownership and borrow checking
  -> typed high-level IR
  -> lowered core IR
  -> optimization passes
  -> backend (initially C; later LLVM/native/Wasm)
  -> system compiler/linker
```

Each stage has an explicit input/output contract and diagnostics. No frontend
stage should call GCC, emit C, or depend on a backend data structure.

## Components

- **Lexer:** UTF-8 validation, tokenization, source spans, comments, literals.
- **Parser:** syntax validation, recovery, and construction of syntax/AST nodes.
- **AST:** source-oriented declarations and expressions; owns no backend logic.
- **Diagnostics:** structured severity, code, primary span, labels, notes, and
  machine-readable output.
- **Sema:** module loading, name resolution, visibility, declarations, and
  interface implementation checks.
- **Types:** interned type identities, substitutions, constraints, and layout
  queries.
- **Ownership checker:** move paths, borrow regions, drop tracking, and
  thread-safety obligations.
- **IR:** typed operations, control-flow blocks, explicit ownership operations,
  and target-independent calling conventions.
- **Optimizer:** verified, independent passes with opt-in levels.
- **Codegen:** lowers IR to C17 initially. Generated C is an implementation
  artifact, not Joe's semantic definition.
- **Driver:** command-line parsing, dependency discovery, caching, diagnostics,
  backend selection, and process execution.

## Phase 3 bootstrap status

The repository now contains a small backend-independent IR with explicit
integer constants, arithmetic, comparisons, conditionals, `while` loops,
negation, direct calls, parameters, and returns.
The IR builder also rejects loop-control instructions outside a loop before
code generation.
`joec --emit-c file.joe` lowers the checked basic-language subset to readable
C17. The generated C is then compiled by an external GCC or Clang invocation;
the driver does not yet own `build` or `run` commands.

Unsupported AST constructs produce `JOE4xxx` diagnostics in the IR/backend
layer. This is intentional: the C backend must not silently erase language
semantics.

## Representation decisions

Use arena-like compilation allocations with explicit compiler context ownership;
do not expose compiler globals to components. Source files, spans, symbols,
types, and AST nodes should use stable IDs where possible. This makes diagnostics
and incremental tooling less fragile than pervasive raw pointers.

Keep a source-preserving syntax tree separate from a normalized semantic AST if
formatter and LSP requirements justify it. The first parser may construct both
through a shared interface, but semantic analysis must not depend on formatting
trivia.

## Initial C backend

The first native path emits readable, deterministic C17 and invokes a configured
GCC or Clang executable with controlled arguments. Generated code must include
only a small Joe runtime ABI and standard-library support. C compiler stderr,
exit status, target triple, and command line are captured for diagnostics.

The backend is not allowed to “borrow” C's unsafe semantics for safe Joe. It
must emit checks and ownership-compatible layouts required by the IR.

## Testing architecture

Every component gets unit tests. End-to-end tests compile source fixtures and
assert diagnostics, generated artifacts, or program output. Golden files are
appropriate for diagnostics and generated C, but tests must normalize paths and
tool versions. Property and fuzz tests should target lexing, parsing, and
diagnostic recovery before optimization.

## Future backends

The IR should support a C backend without making C concepts semantic. LLVM,
native, and WebAssembly backends can later lower the same typed/lowered IR.
Backend-specific ABI and layout decisions belong after target-independent
semantic checks.

