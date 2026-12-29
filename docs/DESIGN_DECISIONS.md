# Design Decisions and Open Questions

## Decisions proposed for v0.1

### D001 — C17 compiler implementation

**Decision:** write the initial compiler in portable C17.  
**Reason:** it matches the project requirement, has broad availability, and
forces clear ownership of compiler data structures.  
**Cost:** more manual infrastructure than C++ or Rust; mitigate with arenas,
IDs, small modules, and sanitizers in development.

### D002 — C as the first native backend

**Decision:** emit controlled C17 and invoke GCC or Clang initially.  
**Reason:** fast bootstrap across platforms and useful interoperability.  
**Cost:** C is not a semantic IR and can obscure diagnostics or introduce
backend-specific behavior. Keep a separate backend-neutral IR and test emitted
contracts.

### D003 — no inheritance in the core

**Decision:** v0.1 has structs, composition, methods, and interfaces; no class
inheritance.  
**Reason:** nominal interfaces provide polymorphism without adding fragile-base
class and ownership complications. A class model can be added after evidence.

### D004 — explicit safety boundary

**Decision:** raw pointers, unchecked operations, and uncertain FFI require
`unsafe`.  
**Reason:** safety claims remain auditable and safe code has a clear contract.

### D005 — explicit error values

**Decision:** use `Option` and `Result` in the core model; do not add exceptions
to v0.1.  
**Reason:** control flow, cleanup, and FFI behavior remain predictable.

## Open decisions blocking a language freeze

1. Exact lifetime syntax and whether public lifetime annotations are required.
2. Whether `Copy` is opt-in, and the precise list of implicitly copyable types.
3. Destructor guarantees during process abort, panic-like failures, and FFI.
4. Integer overflow behavior in optimized builds.
5. Trait/interface syntax, coherence/orphan rules, and associated types.
6. Generic constraint syntax (`where`, inline bounds, or both).
7. Layout guarantees, field reordering, alignment, and `repr` controls.
8. Async model: stackless futures, runtime tasks, or library-only concurrency.
9. Thread memory model and exact `Send`/`Sync` rules.
10. Package identity, semantic versioning, registry trust, and offline builds.
11. C ABI declaration format and safe-wrapper generation.
12. Whether macros are ever needed and what hygienic model they would use.

## Research basis

The design draws on established techniques rather than treating syntax as novel:

- Rust's ownership, borrowing, lifetimes, traits, and explicit unsafe boundary
  are useful reference points, but Joe will adopt only rules it can specify and
  diagnose.
- LLVM's “My First Language Frontend” tutorial demonstrates the value of a
  staged lexer/parser/AST/IR pipeline and incremental backend construction.
- GCC documentation informs the initial driver contract, compiler invocation,
  optimization flags, diagnostics capture, and reproducibility concerns.

References:

- <https://doc.rust-lang.org/book/ch04-02-references-and-borrowing.html>
- <https://doc.rust-lang.org/book/ch10-00-generics.html>
- <https://doc.rust-lang.org/reference/items/traits.html>
- <https://llvm.org/docs/tutorial/MyFirstLanguageFrontend/>
- <https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html>
- <https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html>

## Review gate

Phase 0 is ready for review when each open decision has either a selected
answer, a documented reason to defer it, or a narrow experiment that will
resolve it. Phase 1 must not start merely because the grammar looks plausible;
the ownership, layout, error, and module decisions affect every compiler layer.
