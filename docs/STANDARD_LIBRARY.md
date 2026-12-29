# Standard Library Plan

The standard library is a separate Joe package/runtime layer. Compiler internals
must expose only a small, documented intrinsic/ABI surface. Library APIs are
versioned independently where feasible.

## v0.1 priorities

1. `std.core`: `Option`, `Result`, formatting traits, iteration basics.
2. `std.collections`: vectors, maps, sets, queues.
3. `std.strings`: UTF-8 string and view operations.
4. `std.io`: readers, writers, standard streams, formatting.
5. `std.fs`, `std.path`, and `std.os`: portable filesystem/process basics.
6. `std.testing`: assertions, test discovery, and result reporting.
7. `std.time`, `std.math`, and `std.logging`.

## Later modules

`net`, `http`, `json`, `crypto`, `sync`, `thread`, database adapters, custom
allocators, GUI bindings, and WebAssembly support follow platform and safety
designs. They must not be added as unreviewed stubs.

## Library rules

- Safe APIs state ownership and borrowing behavior in their signatures.
- Fallible operations return `Result`, not sentinel values or hidden exceptions.
- Collections document allocation, complexity, invalidation, and thread safety.
- Platform-specific APIs are isolated behind modules and capability checks.
- Cryptography delegates to reviewed implementations rather than novel Joe code.
- APIs must be testable without requiring network access or privileged resources.

The allocator API will eventually support a default allocator, caller-provided
allocators, and explicit allocation failure policy. That policy must be settled
before collection layout is considered stable.

