# Joe Language Sitemap

Docs entry: /docs
Generated: 2026-12-29

## Overview

- [Learning Path](/docs)
  Markdown: /docs.md
  Description: The complete Joe learning sequence from installation to the web-server capstone.
  Last updated: 2026-12-29
  Related: /docs/01-foundations/01-installation, /docs/05-capstone/01-web-mini-server

## 01 Foundations

- [Install Joe](/docs/01-foundations/01-installation)
  Markdown: /docs/01-foundations/01-installation.md
  Description: Build the Joe compiler from source and verify the toolchain.
  Last updated: 2026-12-29
  Related: /docs/01-foundations/02-hello-world, /docs/04-tooling/01-build-test-debug

- [Hello World](/docs/01-foundations/02-hello-world)
  Markdown: /docs/01-foundations/02-hello-world.md
  Description: Write, check, build, and run your first Joe program.
  Last updated: 2026-12-29
  Related: /docs/01-foundations/01-installation, /docs/01-foundations/03-projects

- [Projects and the CLI](/docs/01-foundations/03-projects)
  Markdown: /docs/01-foundations/03-projects.md
  Description: Create a Joe project and learn the compiler commands.
  Last updated: 2026-12-29
  Related: /docs/01-foundations/02-hello-world, /docs/reference/cli

## 02 Language

- [Bindings and Types](/docs/02-language/01-bindings-and-types)
  Markdown: /docs/02-language/01-bindings-and-types.md
  Description: Learn immutable bindings, mutable bindings, inference, and Joe's primitive types.
  Last updated: 2026-12-29
  Related: /docs/02-language/02-functions, /docs/03-safety/01-ownership

- [Functions and Expressions](/docs/02-language/02-functions)
  Markdown: /docs/02-language/02-functions.md
  Description: Define typed Joe functions, pass arguments, return values, and compose expressions.
  Last updated: 2026-12-29
  Related: /docs/02-language/01-bindings-and-types, /docs/02-language/03-control-flow

- [Control Flow](/docs/02-language/03-control-flow)
  Markdown: /docs/02-language/03-control-flow.md
  Description: Use if, else, while, break, and continue in Joe programs.
  Last updated: 2026-12-29
  Related: /docs/02-language/02-functions, /docs/04-tooling/01-build-test-debug

- [Structs and Modules](/docs/02-language/04-structs-and-modules)
  Markdown: /docs/02-language/04-structs-and-modules.md
  Description: Understand Joe's planned nominal types and the current single-file module boundary.
  Last updated: 2026-12-29
  Related: /docs/02-language/01-bindings-and-types, /docs/reference/feature-status

## 03 Safety

- [Ownership and Borrowing](/docs/03-safety/01-ownership)
  Markdown: /docs/03-safety/01-ownership.md
  Description: Learn Joe's safety direction and the conservative ownership checks currently implemented.
  Last updated: 2026-12-29
  Related: /docs/02-language/01-bindings-and-types, /docs/reference/feature-status

## 04 Tooling

- [Build, Test, and Debug](/docs/04-tooling/01-build-test-debug)
  Markdown: /docs/04-tooling/01-build-test-debug.md
  Description: Use the Joe compiler, generated C, sanitizers, LSP, and VS Code extension.
  Last updated: 2026-12-29
  Related: /docs/01-foundations/03-projects, /docs/05-capstone/01-web-mini-server

## 05 Capstone

- [Web Mini-Server Capstone](/docs/05-capstone/01-web-mini-server)
  Markdown: /docs/05-capstone/01-web-mini-server.md
  Description: Plan the final Joe learning project and understand the current networking boundary.
  Last updated: 2026-12-29
  Related: /docs/04-tooling/01-build-test-debug, /docs/reference/feature-status

## 06 Standard Library

- [Standard Library](/docs/06-standard-library)
  Markdown: /docs/06-standard-library.md
  Description: Learn the Joe standard library surface, its implementation status, and the order it will be taught.
  Last updated: 2026-12-29
  Related: /docs/02-language/01-bindings-and-types, /docs/reference/feature-status

- [std.core](/docs/06-standard-library/01-core)
  Markdown: /docs/06-standard-library/01-core.md
  Description: Core Joe library types including Option, Result, formatting, and iteration foundations.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library, /docs/03-safety/01-ownership

- [std.io](/docs/06-standard-library/02-io)
  Markdown: /docs/06-standard-library/02-io.md
  Description: Joe input and output APIs, including the currently available print builtins.
  Last updated: 2026-12-29
  Related: /docs/02-language/02-functions, /docs/06-standard-library

- [std.strings](/docs/06-standard-library/03-strings)
  Markdown: /docs/06-standard-library/03-strings.md
  Description: Joe UTF-8 strings, string views, and text operations.
  Last updated: 2026-12-29
  Related: /docs/02-language/01-bindings-and-types, /docs/06-standard-library

- [std.collections](/docs/06-standard-library/04-collections)
  Markdown: /docs/06-standard-library/04-collections.md
  Description: Joe vectors, maps, sets, queues, allocation rules, and iteration.
  Last updated: 2026-12-29
  Related: /docs/03-safety/01-ownership, /docs/06-standard-library

- [std.fs and std.path](/docs/06-standard-library/05-filesystem)
  Markdown: /docs/06-standard-library/05-filesystem.md
  Description: Planned filesystem, path, and process APIs for Joe applications.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library/01-core, /docs/05-capstone/01-web-mini-server

- [std.os](/docs/06-standard-library/06-operating-system)
  Markdown: /docs/06-standard-library/06-operating-system.md
  Description: Planned portable operating-system and process APIs for Joe.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library/05-filesystem, /docs/reference/feature-status

- [std.testing, std.time, std.math, and std.logging](/docs/06-standard-library/07-testing-time-math-logging)
  Markdown: /docs/06-standard-library/07-testing-time-math-logging.md
  Description: Planned testing, time, math, and logging modules for Joe projects.
  Last updated: 2026-12-29
  Related: /docs/04-tooling/01-build-test-debug, /docs/06-standard-library

- [std.net and std.http](/docs/06-standard-library/08-networking-http)
  Markdown: /docs/06-standard-library/08-networking-http.md
  Description: The planned networking and HTTP library that enables the final web-server capstone.
  Last updated: 2026-12-29
  Related: /docs/05-capstone/01-web-mini-server, /docs/reference/feature-status

- [std.json](/docs/06-standard-library/09-json)
  Markdown: /docs/06-standard-library/09-json.md
  Description: Planned JSON parsing and serialization APIs for Joe.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library/01-core, /docs/06-standard-library/08-networking-http

- [std.crypto](/docs/06-standard-library/10-crypto)
  Markdown: /docs/06-standard-library/10-crypto.md
  Description: Planned cryptographic primitives and secure randomness for Joe.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library, /docs/reference/feature-status

- [std.sync and std.thread](/docs/06-standard-library/11-sync-thread)
  Markdown: /docs/06-standard-library/11-sync-thread.md
  Description: Planned synchronization and threading APIs for Joe.
  Last updated: 2026-12-29
  Related: /docs/03-safety/01-ownership, /docs/06-standard-library

- [Database adapters](/docs/06-standard-library/12-database-adapters)
  Markdown: /docs/06-standard-library/12-database-adapters.md
  Description: Planned database adapter layer for Joe applications.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library/01-core, /docs/06-standard-library

- [Custom allocators](/docs/06-standard-library/13-allocators)
  Markdown: /docs/06-standard-library/13-allocators.md
  Description: Planned custom allocation interfaces for advanced Joe programs.
  Last updated: 2026-12-29
  Related: /docs/03-safety/01-ownership, /docs/06-standard-library

- [GUI bindings](/docs/06-standard-library/14-gui)
  Markdown: /docs/06-standard-library/14-gui.md
  Description: Planned GUI bindings for Joe applications.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library, /docs/reference/feature-status

- [WebAssembly support](/docs/06-standard-library/15-webassembly)
  Markdown: /docs/06-standard-library/15-webassembly.md
  Description: Planned WebAssembly target and bindings for Joe.
  Last updated: 2026-12-29
  Related: /docs/06-standard-library, /docs/reference/compiler-architecture

## Reference

- [CLI Reference](/docs/reference/cli)
  Markdown: /docs/reference/cli.md
  Description: Complete reference for Joe project, checking, code generation, and native build commands.
  Last updated: 2026-12-29
  Related: /docs/01-foundations/03-projects, /docs/04-tooling/01-build-test-debug

- [Compiler Architecture](/docs/reference/compiler-architecture)
  Markdown: /docs/reference/compiler-architecture.md
  Description: Follow source through lexing, parsing, semantic checking, IR, C generation, and native execution.
  Last updated: 2026-12-29
  Related: /docs/reference/feature-status, /docs/04-tooling/01-build-test-debug

- [Feature Status](/docs/reference/feature-status)
  Markdown: /docs/reference/feature-status.md
  Description: Distinguish implemented Joe features from parsed, designed, and future features.
  Last updated: 2026-12-29
  Related: /docs/reference/compiler-architecture, /docs/05-capstone/01-web-mini-server
