# Joe Type System

## Design

Joe uses a mostly nominal, statically checked type system with local inference.
The compiler infers types for local bindings and generic call arguments but
does not infer public API types or function parameter types. Public declarations
must state their types.

## Types

### Primitive types

The initial set is:

`bool`, `char`, `i8`, `i16`, `i32`, `i64`, `i128`, `u8`, `u16`, `u32`, `u64`,
`u128`, `f32`, `f64`, `usize`, and `isize`.

`String` is an owned UTF-8 string type supplied by the standard library.
`str` is an unsized string view used behind a reference. `()` is the unit type.

Integer overflow behavior must be chosen before code generation. The proposed
default is checked arithmetic in debug builds and explicitly specified wrapping
operations (`wrapping_add`, etc.) in all builds; release overflow behavior must
not silently change program meaning.

### Composite types

- Structs are named product types.
- Enums are tagged sum types.
- Tuples are ordered product types.
- Arrays have compile-time length: `[T; N]`.
- Slices are borrowed views: `&[T]` or `&mut [T]`.
- Functions are first-class values with function types.
- References carry mutability and a compiler-tracked lifetime.

There is no implicit nullable type. Optional values use `Option<T>`, an enum
defined by the standard library. Error-producing operations use `Result<T, E>`.

## Generics

Generic functions, structs, enums, and interfaces use type parameters:

```joe
fn identity<T>(value: T) -> T { value }
```

Constraints are written with `where` in the future grammar, or an equivalent
bound syntax selected before implementation. A constraint names required
interfaces and associated operations. Generic code is checked once against its
constraints and monomorphized for concrete uses by the native backend.

Monomorphization is the default for performance and simple ABI generation.
The compiler must control code-size growth and report recursive or excessive
instantiation rather than failing unpredictably.

## Interfaces and dispatch

Interfaces are nominal sets of methods. A type implements an interface through
an `impl Interface for Type` declaration; implementation is explicit in v0.1.
Interface values are fat values containing a data pointer/reference and a
method table. Static generic dispatch is preferred when the concrete type is
known; interface values use dynamic dispatch.

There is no implicit class inheritance. Reuse is achieved through composition,
methods, and interfaces. This avoids constructor-order, fragile-base-class, and
subtyping/ownership interactions in the first release.

## Conversions and equality

There are no implicit numeric, pointer, or ownership conversions. Conversions
are named or use explicit `as` syntax subject to safety rules. Equality requires
both operands to have a compatible type and an available equality operation.

## Inference and diagnostics

Inference is local and bidirectional: expected types flow into expressions,
while declarations and literals provide types outward. The compiler should
report the first meaningful mismatch, show inferred types where useful, and
avoid cascades from one unresolved type variable.

## Phase 2 implementation status

The current semantic checker implements the initial subset of this design:

- primitive `bool`, `char`, integer, floating-point, and string identities;
- lexical scopes for function parameters and local `let` bindings;
- unresolved-name and duplicate-local diagnostics;
- local inference from literal, name, operator, and call expressions;
- basic checks for arithmetic, logical operators, comparisons, conditions,
  return expressions, and function argument counts.
- initial named-type registration for structs and aliases, plus struct
  constructor field-name and field-value checks.
- inferred type tags are recorded on expression AST nodes for later typed-HIR
  lowering.

Integer literals default to signed `i32` in this initial checker. Literals
outside that range are rejected until contextual integer typing and explicit
literal suffixes are implemented.

Composite layouts, generic constraints, module resolution, interface checking,
and full coercion rules remain unspecified implementation work. Unknown
user-defined types are therefore retained as unresolved semantic placeholders
until those declarations are implemented; they are not treated as proven
compatible types.

