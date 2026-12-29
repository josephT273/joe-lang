# Joe Roadmap

This roadmap is dependency-ordered. A phase is complete only when its
acceptance criteria are met; a feature is not considered complete because a
demo happens to run.

## Phase 0 — specification

**Deliverables:** the documents in this directory, reviewed design decisions,
core grammar, safety model, and unresolved-decision register.

**Acceptance:** grammar has no known contradictions in representative examples;
type and ownership rules have executable-style examples; component boundaries,
testing strategy, and risks are documented; no compiler implementation begins.

## Phase 1 — foundation

**Depends on:** Phase 0 review.  
**Scope:** C17 build, token definitions, lexer, parser, AST/source spans,
diagnostics, unit and golden tests.  
**Acceptance:** valid/invalid fixture corpus, useful recovery diagnostics, and
portable builds on supported compilers.

## Phase 2 — basic language

**Depends on:** Phase 1.  
**Scope:** names, literals, `let`, functions, expressions, conditions, loops,
primitive types, local inference, and type checking.  
**Acceptance:** typed programs compile to a checked internal representation;
negative tests explain every core type error.

## Phase 3 — native compilation

**Depends on:** typed AST/IR from Phase 2.  
**Scope:** backend-neutral IR, C17 emission, GCC/Clang invocation, `build`,
`run`, and artifact tests.  
**Acceptance:** deterministic programs produce native executables on supported
targets; generated C is tested and backend failures are actionable.

## Phase 4 — memory safety

**Depends on:** stable type/layout model and IR.  
**Scope:** moves, drops, borrow checking, lifetimes, bounds checks, unsafe
blocks, and safe resource wrappers.  
**Acceptance:** negative tests cover use-after-move, invalid aliasing, dangling
borrows, double drops, and unsafe boundaries.

## Phase 5 — advanced language

**Depends on:** Phase 4.  
**Scope:** structs, methods, enums, pattern matching, interfaces, generics,
monomorphization, and `Result`-based error handling.  
**Acceptance:** generic and polymorphic examples compile with checked exhaustive
matches and measured code-size behavior.

## Phase 6 — developer tools

**Depends on:** stable syntax/semantic APIs.  
**Scope:** formatter, linter, LSP, test runner, documentation, and debug
integration.  
**Acceptance:** editor workflows operate on incomplete code and reuse compiler
diagnostics.

## Phase 7 — library and ecosystem

**Depends on:** stable ABI/runtime and package model.  
**Scope:** core, collections, strings, I/O, filesystem, testing, time, package
manager, and documentation publishing.  
**Acceptance:** documented APIs, portability tests, and no placeholder modules.

## Phase 8 — platforms

**Depends on:** stable unsafe/FFI model.  
**Scope:** C interoperability, networking, GUI, WebAssembly, and additional
native backends.  
**Acceptance:** each platform has a supported-target matrix, conformance tests,
and explicit limitations.

