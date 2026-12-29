# Joe Memory Model

## Goals

Safe Joe provides deterministic resource management without a garbage
collector. Ownership is a compile-time property; allocation strategy remains
an implementation and library concern. The model must prevent use-after-free,
double-free, dangling safe references, and data races in safe concurrent code.

## Ownership

Every value has one owning place. Assignment of a non-`Copy` value moves it and
invalidates the source. Types that are small, immutable, and explicitly marked
`Copy` may be copied. Function arguments and returns follow the same move/copy
rules.

An owner is dropped at the end of its scope, in reverse declaration order.
Types may implement a destructor-like `drop` operation. Destruction is
deterministic and does not run twice for a moved value.

The current checker implements the first related invariant: local bindings are
immutable by default and mutation requires `let mut`. Full move tracking,
borrowing, and lifetime validation are later compiler phases.

The initial move checker now also rejects use of a non-`Copy` local after it is
moved into another binding. This is deliberately limited to local move paths;
struct field moves, partial moves, borrows, and lifetime regions are not yet
implemented.

The checker also has a conservative lexical borrow pass for `&value` and
`&mut value`: shared borrows may coexist, mutable borrows require `let mut`,
mutable and shared borrows cannot overlap, and mutation while borrowed is
rejected. Borrow release is currently function-scoped rather than
last-use/lifetime based.

## Borrowing

`&T` is a shared borrow and `&mut T` is an exclusive mutable borrow.

- Any number of shared borrows may coexist.
- A mutable borrow excludes all other borrows and access through the owner.
- A borrow cannot outlive the owner.
- A value cannot be moved or dropped while borrowed.
- References cannot be stored in a longer-lived owner unless their lifetime is
  proven sufficient.

The compiler initially uses lexical lifetimes plus non-lexical end-of-use
analysis. Explicit lifetime parameters are required only where inference cannot
prove relationships in a public signature. The exact lifetime syntax is a
pre-implementation design item.

## Ownership of aggregates

Moving a field partially moves a struct; the remaining fields may not be used
as a whole until the type is reconstructed or otherwise handled. Destructors
must account for partially initialized values. This is a substantial compiler
invariant and requires dedicated tests.

## Memory locations

Joe distinguishes:

- stack/local storage, managed by scopes;
- owned heap values, managed by library allocators and ownership;
- borrowed views, which never own their referents;
- raw pointers, which have no safety guarantees;
- foreign resources, represented by owned wrapper types with explicit cleanup.

Bounds checks apply to safe array and slice indexing. An unchecked operation,
including raw pointer arithmetic and dereference, requires `unsafe`.

## Concurrency

Safe shared mutable state is disallowed unless synchronized by an approved
primitive. A value transferred to another thread must be `Send`; a value shared
between threads must be `Sync` (names provisional). Channels and locks provide
ownership transfer or synchronized access. The language must not promise
lock-freedom or a particular memory model until the runtime primitives are
specified.

## Unsafe code and C

`unsafe` is an explicit boundary, not a global escape hatch. It permits raw
pointer operations, selected FFI calls, manual allocation APIs, and other
operations listed by the specification. Unsafe functions must document
preconditions. Safe wrappers are responsible for validating nullability,
alignment, lifetimes, aliasing, and ownership across the boundary.

The C ABI is inherently unsafe at the boundary. C declarations should be
imported through explicit declarations or generated bindings and never inferred
from arbitrary source text.

