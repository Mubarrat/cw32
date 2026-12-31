# `cw32` Object and COM Runtime Implementation Plan

> **For agentic workers:** This plan is executed inline in the current session.

**Goal:** Complete the two-layer header layout and add a safe opt-in custom
marshaling/RPC foundation while preserving existing APIs.

**Architecture:** Keep the ABI-neutral core independent. Move the existing
Windows ABI object model to `com/win32.h`, preserve `com.h` as a forwarding
header, and place codecs, framing, object tokens, and transport abstractions in
`com/marshal.h`.

**Tech Stack:** C++23, `std::span`, `std::vector`, atomics, mutexes, existing
Clang-cl CMake test suite.

**Spec:** `docs/superpowers/specs/2026-12-31-cw32-object-com-runtime-design.md`

## Global Constraints

- Keep Layer 1 free of Windows headers and COM ABI types.
- Keep existing `<com.h>` and `<cw32.h>` include compatibility.
- Use explicit traits for arbitrary serialization/RPC; do not claim C++23
  reflection.
- Check all lengths and versions before decoding.

## Review Focus

- Malformed or oversized payloads must fail without reading out of bounds.
- Object tokens must retain/release exactly one COM reference per registration.
- Unsupported value types and RPC interfaces must fail at compile time with a
  direct diagnostic rather than silently copying process-local pointers.
- Interface and method IDs must be stable and independent of addresses.
- Concurrent weak lock/release must not access a destroyed target.

---

### Task 1: Give the Windows COM ABI its own header

**Files:** Move implementation from `include/com.h` to `include/com/win32.h`;
replace `include/com.h` with a compatibility include; update tests to compile
both include paths.

- [ ] Write/extend compile coverage for both `<com.h>` and `<com/win32.h>`.
- [ ] Build `cw32_compile_tests` and observe the test compilation result.
- [ ] Move the existing implementation without changing its public API.
- [ ] Build and run `cw32_compile_tests`.

### Task 2: Add explicit value codecs and framing

**Files:** Create `include/com/marshal.h`; create `tests/marshal.cpp`; register
the test in `CMakeLists.txt`.

- [ ] Test round-trip scalar, enum, and UTF-8 string codecs plus truncated and
  oversized frame rejection.
- [ ] Run the new test to confirm the missing codec/framing API fails to build.
- [ ] Implement bounded byte reader/writer, `marshal_traits`, and a versioned
  frame header with object token, method ID, and payload length.
- [ ] Build and run the focused marshaling test.

### Task 3: Add object-table and transport extension points

**Files:** Extend `include/com/marshal.h` and `tests/marshal.cpp`.

- [ ] Test object-token registration, lookup, release, and transport round-trip.
- [ ] Verify the test fails before the corresponding APIs exist.
- [ ] Implement reference-owning `object_table`, byte-transport interface,
  deterministic in-memory transport, and explicit `rpc_traits<Interface>`
  dispatch customization point.
- [ ] Build and run the focused marshaling test.

### Task 4: Verify integrated runtime and stress coverage

**Files:** `include/com/abi.h`, `include/com/marshal.h`, tests, CMake options.

- [ ] Add the exact `IMarshal` ABI declaration and custom in-process reference
  packet tests, without invoking the system COM runtime.
- [ ] Run the full CTest suite, including the weak-source 8-thread stress case.
- [ ] Run the public-header checks and inspect diagnostics.
- [ ] Run the Clang-cl build; document that MSVC cannot be verified if the
  compiler is unavailable in this environment.

---

## Completion checks

- All registered CTest tests pass.
- Public-header checks pass.
- Existing include forms compile.
- No new warnings are introduced under the available Clang-cl configuration.
