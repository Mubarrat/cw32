# Contributing to cw32

Thank you for considering a contribution to `cw32`.

`cw32` is an experimental C++23-native Windows API projection, object runtime,
and hybrid virtual/real windowing framework. Its architecture is intentionally
unusual: changes must preserve its ABI, compile-time, and source-distribution
constraints rather than merely making an example compile.

Before opening a pull request, read this document, [`docs/scope.md`](docs/scope.md),
[`docs/api-placement.md`](docs/api-placement.md), and the relevant architecture
documents. The README and roadmap distinguish implemented functionality from
planned architecture; do not describe a planned subsystem as implemented.

## Non-negotiable engineering principles

1. **No Windows SDK header dependencies in public headers.** Public headers must
   not include `<windows.h>` or other Windows SDK headers. Declare the required
   ABI surface locally. SDK headers and metadata may be used by development
   tools, generators, and validation outside the public include graph.
2. **No accidental runtime dispatch or storage overhead.** Facades and core
   abstractions should not introduce runtime vtables, hidden allocations, or
   per-object state unless the abstraction explicitly requires it. COM ABI
   interfaces are an intentional exception: their vtables are part of that
   external ABI. Measure layout and generated code instead of assuming zero
   overhead.
3. **Resolve what can be resolved at compile time.** Prefer C++23 facilities
   such as `consteval`, concepts, deducing `this`, and compile-time strings for
   metadata, dispatch selection, and API mapping. Runtime work must have a
   demonstrated reason to exist.
4. **Keep distribution source-only and reproducible.** Do not commit generated
   binaries or build products. Any generated source must be reproducible from
   checked-in tooling and a recorded input baseline. Pin external source inputs
   by immutable commit hash or package/version identity; do not rely on moving
   branches for reproducible generation.

## Current status versus target architecture

The current repository is a header-only manual-seed projection with windowing,
routed events, mixed Z-order, stack layout, split containers, reactive
properties/MVVM helpers, compile-time DI, theming, native control property
proxies, and SDK-free WBEM/WMI support implemented and tested. It does not yet
implement the entire Windows SDK surface or full native runtime validation of
all listed architectures. In particular, do not claim that all Win32
declarations, all native control implementations, or complete DPI/focus/
accessibility/rendering validation are finished.

The intended architecture and current status are documented in
[`docs/architecture-roadmap.md`](docs/architecture-roadmap.md) and
[`docs/sdk-coverage.md`](docs/sdk-coverage.md). When contributing to a planned
subsystem, keep the implementation and tests scoped to the milestone actually
delivered, and update the roadmap/status when evidence supports a change.

## Development environment

- Windows 10/11 development environment.
- `clang-cl` in MSVC-compatible mode; `cl.exe` and non-Windows compilers are
  not supported by the current CMake project.
- CMake 3.25 or newer.
- C++23 standard library and Windows SDK/Visual Studio build environment.
- Git with commit sign-off support.

The VS Code workspace enables automatic sign-off through
`.vscode/settings.json` (`git.alwaysSignOff`). If you use another Git client,
configure it to add the same `Signed-off-by` trailer.

### Configure and test

```powershell
cmake --preset windows-clang-tests
cmake --build --preset windows-clang-tests
ctest --test-dir build/windows-clang-tests --output-on-failure
cmake --build build/windows-clang-tests --target cw32_check_public_headers
```

For the SDK inventory, select the exact SDK `Include/<version>` directory in a
separate configure preset or pass `CW32_SDK_INCLUDE_DIR` directly. The current
inventory script lists headers; it is not a declaration-level completeness
audit. See [`coverage/STATUS.md`](coverage/STATUS.md).

Before submitting, run the relevant tests for the changed subsystem. For ABI
changes, include compiler-generated evidence for x86, x64, and ARM64 where
applicable. A compile-only test is not a substitute for a runtime test when
runtime behavior is affected.

## Source and API design rules

### Public headers

- Keep the public include graph free of Windows SDK headers.
- Include only what a header needs; avoid umbrella-header coupling.
- Keep declarations valid for the supported `clang-cl` targets.
- Do not add third-party runtime dependencies without an explicit design
  discussion.
- Keep source distribution free of compiled artifacts.

### Native API projections

- Preserve the native ABI exactly: parameter order, width, signedness,
  structure layout, callback convention, return type, import DLL, and symbol.
- Keep the C++ facade name separate from the native export name.
- If the native function's first parameter is a supported handle, project it as
  an instance method on that handle facade and represent that first argument
  through `this`.
- If there is no first-parameter handle, place the function as a static member
  of the most relevant facade/subsystem type where that improves discoverability.
- Use concise C++ method names without needlessly repeating the facade type;
  preserve the exact native export spelling in the import declaration.
- For x86 imports, verify the stdcall decoration byte count, including the
  native first handle parameter represented by `this` for instance methods.
- Do not assume a native handle is a live C++ object. The facade-call technique
  relies on the documented compiler ABI behavior and has a C++ object-lifetime
  caveat; preserve that limitation in documentation.

### Object model and subsystem interfaces

- Keep Windows COM ABI compatibility isolated from the ABI-neutral object
  machinery.
- Private subsystem interfaces (for example, `cw32::nt`) must not be forced to
  inherit `IUnknown`, use GUID identity, or require COM initialization unless
  their contract explicitly requires it.
- Make ownership, identity, aggregation, weak-reference, and cross-module
  lifetime rules explicit. A type key with translation-unit or image-local
  identity is not automatically safe across DLL boundaries.
- Avoid adding hidden heap allocation to abstractions advertised as allocation-
  free. State exactly when allocation can occur.

### Windowing and rendering

- Keep the unified `Wnd*` handle contract and the real/virtual distinction
  explicit. Do not dereference a `Wnd*` pseudohandle as an ordinary object.
- Keep virtual-window arena ownership, promotion/demotion, ancestor anchoring,
  subtree validation, and input routing invariants testable.
- Prefer compile-time message discovery and fixed dispatch metadata where
  possible; do not introduce RTTI or per-handler heap storage as a shortcut.
- Layout changes should preserve the single-pass update model and batch native
  window commits rather than introducing avoidable cascades.
- Mixed real/virtual rendering and input redirection must be tested for z-order,
  clipping, focus, and pointer-coordinate correctness.

## Tests and evidence

A good contribution includes tests that fail before the change and pass after
it. Depending on the change, provide:

- compile-time type/constraint tests;
- layout and ABI assertions;
- x86/x64/ARM64 assembly or object-symbol inspection;
- Windows runtime tests covering success and failure paths;
- public-header boundary checks;
- generator reproducibility and baseline-diff evidence;
- performance measurements for claims about dispatch, allocation, or latency.

Do not label an optimization "zero cost", "O(1)", or a specific latency without
identifying the measured operation and test conditions.

## Pull request expectations

- Keep each pull request focused and explain the problem it solves.
- Describe public API changes, ABI changes, compatibility impact, and design
  trade-offs.
- Link related issues and identify the roadmap phase affected.
- List the exact commands/tests run and their results. Clearly identify tests
  not run and why.
- Update documentation, API inventories, and examples alongside behavior.
- Do not include unrelated formatting changes, generated binaries, local build
  directories, or machine-specific paths.
- Every commit must be signed off under the Developer Certificate of Origin.

## Developer Certificate of Origin (DCO)

All contributions must include a `Signed-off-by` trailer certifying the
Developer Certificate of Origin version 1.1. See [`DCO`](DCO).

For each commit, use:

```text
git commit -s -m "Describe the change"
```

For an existing commit that you authored and are authorized to sign off, amend
it with:

```text
git commit --amend -s
```

Do not add a sign-off on behalf of another person. The sign-off must use the
name and email address by which you are willing to be identified as the
contributor. Configure them with `git config user.name` and
`git config user.email` if necessary.

GitHub's **Signed-off-by** check and VS Code's `git.alwaysSignOff` setting help
apply this policy, but the contributor remains responsible for ensuring every
commit in the pull request has a valid trailer.

## Conduct

Be respectful, technical, and constructive. Critique code and proposals rather
than people. See [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md).
