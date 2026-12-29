# Joe Language Specification v0.1

**Status:** Proposed; not yet frozen

This document is the normative index for the initial Joe design. More detailed
rules live in `SYNTAX.md`, `TYPE_SYSTEM.md`, and `MEMORY_MODEL.md`. If documents
conflict, this document records the intended rule and the conflict is a design
issue to resolve before Phase 1.

## Compilation unit

A Joe source file is a UTF-8 compilation unit containing, in order:

1. one `module` declaration;
2. zero or more `import` declarations;
3. declarations of types, constants, functions, implementations, and tests.

The compiler operates on a package/module graph. Imports are resolved before
type checking; cycles are rejected in v0.1 unless a future specification defines
a sound initialization model.

## Core declarations

- `struct`: product type with named fields.
- `enum`: tagged sum type, with tuple-like or record-like variants.
- `type`: nominal type alias or future defined-type form; v0.1 restricts aliases
  to avoid confusing identity changes.
- `interface`: a set of required methods and associated constraints.
- `impl`: methods for a type, or an implementation of an interface.
- `fn`: function declaration.
- `const`: compile-time constant.

## Core expressions and statements

Expressions include literals, names, calls, field access, indexing, unary and
binary operators, blocks, conditionals, `match`, closures, and constructors.
Statements include `let`, assignment, expression statements, `return`, `break`,
and `continue`.

Blocks return their final expression when one exists. A semicolon may terminate
an expression statement but is not required after a block-valued expression.

## Type rules

Joe has explicit static types, local type inference, generic type parameters,
and trait/interface constraints. There are no implicit numeric conversions and
no implicit truthiness conversions. `if` and `while` require `bool`.

The compiler must reject:

- an unresolved name or import;
- an invalid field, method, operator, or call;
- a mismatched or ambiguous type;
- an invalid move or borrow;
- an unsafe operation outside `unsafe`;
- an unchecked exhaustiveness failure in `match`.

## Evaluation and initialization

Expressions evaluate left to right. A local binding is initialized exactly once
before it can be read. Destructors run at the end of the owner’s lexical scope,
in reverse declaration order, subject to moves and explicit resource transfer.
The specification will define a precise exception-free unwinding policy before
destructors are implemented.

## Safety boundary

Safe Joe excludes raw pointer dereference, unchecked casts, foreign calls whose
contracts are not proven safe, manual deallocation, inline assembly, and
user-defined operations that can violate the ownership model. These operations
require an `unsafe { ... }` block or `unsafe fn`.

Unsafe code does not disable type checking; it opts into a smaller set of
compiler-enforced guarantees and must be clearly auditable.

## Compatibility policy

Before v1.0, changes may be breaking but must be recorded in
`DESIGN_DECISIONS.md` and accompanied by migration notes. After v1.0, syntax,
ABI, and standard-library compatibility require an explicit versioning policy.

