# Joe Language Overview

**Status:** Draft, Language Specification v0.1  
**Scope:** Phase 0 design only

Joe is a statically typed, native-compiled systems language with:

- predictable value semantics and no garbage collector;
- ownership, borrowing, moves, and deterministic destruction;
- explicit unsafe operations and C interoperability;
- structs, nominal interfaces, methods, algebraic data types, and generics;
- readable expression-oriented syntax with significant compile-time checking;
- a backend-neutral compiler architecture.

Joe is not intended to be “C with a safer surface” or “Rust with every feature.”
The first implementation must keep the core small enough to specify, test, and
diagnose rigorously.

## v0.1 principles

1. **Safe by default.** Safe Joe has no null references, use-after-free,
   out-of-bounds indexing, or data races caused by ordinary shared state.
2. **Explicit costs.** Allocation, copying, synchronization, dynamic dispatch,
   and unsafe operations should be visible in types or syntax where practical.
3. **Nominal declarations.** Structs, enums, interfaces, and aliases have
   declared identities; accidental structural compatibility is not assumed.
4. **Readable diagnostics.** Every accepted construct should have a clear
   source-level explanation when rejected.
5. **Small foundations.** Classes, async, package management, and advanced
   optimization follow a stable core rather than complicating it prematurely.
6. **Measured performance.** Claims about speed require reproducible benchmarks
   and comparison against stated C, compiler, target, and optimization settings.

## v0.1 deliberately excludes

The following are design directions, not implementation commitments for v0.1:
inheritance-based classes, implicit conversions, reflection, macros, exceptions,
garbage collection, implicit async, a borrow checker based on undocumented
heuristics, and a mandatory LLVM dependency.

## Example

```joe
module main

import std.io

struct User {
    name: String,
    age: u32,
}

impl User {
    fn greet(&self) {
        println("Hello, {self.name}")
    }
}

fn main() -> i32 {
    let user = User { name: "Joe", age: 21 }
    user.greet()
    0
}
```

This example is illustrative. The precise grammar, ownership rules, and
standard-library API are defined by the other Phase 0 documents.

