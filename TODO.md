# Joe TODO

This list is ordered by dependency. Do not begin a later phase until the
acceptance criteria for the current phase are met.

## Current status

- [x] Phase 0 language and compiler design documents
- [x] C17 build and test target
- [x] Source spans and diagnostic bag
- [x] Lexer with nested comments and core operators
- [x] AST storage with stable node IDs
- [x] Parser foundation and recovery
- [x] Parser coverage for core declarations and expressions
- [x] GCC and Clang build validation
- [x] Phase 1 acceptance review

## Completed: Phase 1

### Parser completeness

- [x] Define and implement explicit terminator/newline handling.
- [x] Parse `while` and `for` statements.
- [x] Parse `break` and `continue` as dedicated AST nodes.
- [x] Parse full patterns: wildcard, literals, paths, tuple patterns, and
  record patterns.
- [x] Parse match-arm guards if they are accepted by the final syntax.
- [x] Parse `unsafe` blocks and `unsafe fn` declarations.
- [ ] Parse visibility modifiers once the module visibility rules are chosen.
- [ ] Parse generic constraints after the constraint syntax is finalized.
- [x] Preserve operator, literal, identifier, and declaration details in AST
  nodes without copying source text unnecessarily.
- [ ] Add parser synchronization points for every declaration and statement
  boundary.

### Lexer completeness

- [x] Validate UTF-8 and report invalid byte sequences.
- [x] Define and test numeric literal rules, including bases, separators,
  suffixes, and overflow.
- [x] Define escape sequences and validate string and character literals.
- [x] Define the v0.1 interpolation boundary; interpolation remains opaque
  string text until a later semantic phase.
- [x] Add lexical tests for core tokens and malformed token cases.

### Diagnostics and testing

- [ ] Add diagnostic labels, notes, and related spans.
- [x] Add machine-readable JSON diagnostic output.
- [x] Add golden diagnostic tests with stable path normalization.
- [x] Add parser fixture tests for implemented grammar productions.
- [x] Add malformed-input recovery tests that ensure parsing continues.
- [x] Run the test suite under GCC, Clang, AddressSanitizer, and Undefined
  Behavior Sanitizer.
- [x] Add a documented supported compiler/platform matrix.

### Phase 1 acceptance gate

Phase 1 is complete only when:

1. valid and invalid fixture coverage exists for the implemented grammar;
2. diagnostics include source locations and useful recovery behavior;
3. the project builds cleanly with supported C17 compilers;
4. sanitizer runs pass;
5. the parser and AST interfaces are documented;
6. no semantic or backend behavior is presented as implemented.

## Phase 2: basic language — in progress

Begin only after the Phase 1 acceptance gate.

- [x] Add symbol tables and lexical scopes.
- [x] Implement single-file module validation and `std.*` import resolution.
- [x] Define duplicate-definition diagnostics. Visibility modifiers remain
  deferred until module visibility rules are finalized.
- [x] Define initial primitive type identities and type representations.
- [x] Implement name resolution for local expressions and declarations.
- [x] Implement initial type checking for literals, operators, calls, and
  returns.
- [x] Check function argument types and basic struct constructors.
- [x] Implement local type inference for `let` bindings.
- [x] Enforce immutable-by-default bindings and `let mut` assignments.
- [x] Add initial `if`, `while`, and `for` type checking.
- [x] Specify and test default i32 integer literal range behavior.
- [x] Add inferred type annotations to AST nodes for later compiler stages.

## Phase 3: native compilation

- [x] Specify the initial backend-neutral IR.
- [ ] Define the Joe runtime ABI boundary.
- [x] Lower checked basic-language arithmetic, locals, calls, and returns into
  IR.
- [x] Lower checked comparisons and `if/else` control flow into IR.
- [x] Lower basic `while`, `break`, and `continue` control flow into IR.
- [x] Emit deterministic, readable C17 for the supported IR subset.
- [x] Invoke GCC or Clang through a controlled compiler-driver API.
- [x] Implement basic single-file `joec build` and `joec run`.
- [x] Add end-to-end executable tests.
- [ ] Capture target, compiler version, command line, stderr, and exit status.

## Phase 4: memory safety — in progress

- [x] Enforce immutable-by-default local bindings.
- [x] Reject use of a moved non-`Copy` local value.
- [x] Add conservative shared and mutable borrow checks for local bindings.
- [ ] Track moves through fields and aggregate paths.
- [ ] Validate lifetimes and reference escape.
- [ ] Add deterministic drop tracking.
- [ ] Define safe concurrency traits and data-race checks.
- [ ] Audit and expand unsafe boundaries.

## Later phases

- [ ] Ownership, moves, borrowing, lifetimes, drops, and unsafe boundaries.
- [ ] Bounds checks and safe collection access.
- [ ] Enums and exhaustive pattern checking.
- [ ] Interfaces and generic constraints.
- [ ] Monomorphization and code-size controls.
- [ ] Formatter, linter, test runner, and documentation generator.
- [ ] Core standard library and package management.
- [x] Add initial `joec new` and `joec init` project scaffolding.
- [ ] C interoperability, networking, GUI, WebAssembly, and additional
  backends.

## Process rules

- [ ] Every completed item gets tests and documentation.
- [ ] Every language change gets a design-decision entry when it affects
  compatibility, safety, ABI, or implementation complexity.
- [ ] Keep commits small and phase-specific.
- [ ] Benchmark before making performance claims.

## Tooling currently in progress

- [x] Build a dependency-light C17 LSP server.
- [x] Provide diagnostics, completion, hover, definitions, and document
  symbols through LSP.
- [x] Provide a VS Code client extension and Joe syntax coloring.
- [x] Add the Joe language logo and VS Code extension icon.
- [ ] Add LSP incremental parsing and cancellation.
- [ ] Add formatter, linting, rename, references, and semantic tokens.
