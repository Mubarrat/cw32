# Architecture vision and stabilization roadmap

This document records the intended architecture. It is a design target, not a
claim that every listed subsystem is implemented in the current repository.
Implementation status must be established from source, tests, and
[`../coverage/STATUS.md`](../coverage/STATUS.md), not from this roadmap.

## Project definition

`cw32` is intended to become a zero-Windows-SDK-header-dependency, C++23-native
Windows API projection, COM/subsystem object runtime, and hybrid virtual/real
windowing UI framework for `clang-cl` on x86, x64, and ARM64.

Its foundational principles are:

1. No `<windows.h>` or Windows SDK header inclusion in the public header graph.
2. No accidental runtime vtables, hidden object state, or heap overhead in
   zero-overhead abstractions. ABI-mandated COM vtables and explicitly owning
   object types are deliberate exceptions.
3. Compile-time resolution using C++23 facilities (`consteval`, concepts,
   deducing `this`, compile-time strings, and compile-time metadata) wherever
   runtime work is not required.
4. Source-only distribution with reproducible generation and external source
   inputs pinned to immutable commit hashes or exact package/version identities.

## 1. Foundational window and handle primitives

### `Wnd*`: unified opaque pseudohandle

The design uses one public `Wnd*` handle type for real and virtual windows:

- A real `HWND` is represented directly, relying on its required low-bit
  alignment.
- A virtual-window pointer is represented with bit zero tagged (`address | 1`).
- The facade routes operations to User32 or the virtual-window implementation
  without exposing the representation to ordinary callers.
- User code must not dereference a `Wnd*` pseudohandle as a normal C++ object.

The proposed fast-path latency is a performance target, not a guarantee. It
must be measured on documented hardware and compiler configurations before
being advertised as a result.

### `IWnd&`: zero-state ergonomic reference

The proposed `IWnd` reference is a zero-data-member, non-virtual facade with
`sizeof(IWnd) == 1`. Its reference representation is intended to pass the
underlying tagged handle directly through the platform ABI, allowing syntax
such as `wnd.Show()` and `wnd.Invalidate()` without a virtual dispatch layer.

This relies on carefully constrained compiler ABI behavior. It must be tested
with generated assembly and must not be described as ordinary standard C++
polymorphism.

### `vwnd*`: virtual window node

A `VirtualWnd` is intended to be an `alignas(64)` user-mode node allocated from a
`VirtualAlloc`-backed bump arena. It represents a window inside a host HWND's
client area without creating another HWND.

The lifecycle includes:

- `Promote()`: transition to a real HWND, preserving/anchoring the ancestor
  chain as required by the hierarchy model.
- `Demote(bool force)`: transition back to virtual representation, validating
  descendants and unparenting native children when required.

Promotion and demotion must preserve identity, parentage, focus, input,
accessibility, clipping, and destruction invariants. The exact contracts need
runtime tests before stabilization.

### `WndImpl` and `RedirectWndImpl`

These are intended as zero-vtable C++23 window/control bases. Message handlers
such as `OnPaint`, `OnSize`, and `OnChild` are discovered from compile-time
metadata (`MsgTraits`). `WndClassMeta<Self>` and a window extra-byte slot provide
O(1) downcasting without RTTI, with `wnd->As<Derived>()` as the target syntax.

## 2. Subsystem blueprint

### A. Zero-SDK ABI projection

The `include/cw32.h` umbrella is intended to expose typed zero-state facades
for native handles such as `Wnd*`, `DeviceContext*`, `RegistryKey*`,
`Process*`, and `Socket*`.

For native functions whose first parameter is a supported handle, that
parameter is represented by the facade's implicit `this`. C++ method names and
native export names remain separate. Link-time module identity through
`&__ImageBase` is preferred where it avoids a system call.

The longer-term UI direction is to implement controls within cw32 rather than
require a `comctl32.dll` dependency. This is a design goal; the current seed
still contains representative Comctl32 projections and does not yet contain
the proposed native control suite.

### B. Message dispatch and routed events

`MsgTraits` is intended to discover `OnPaint`, `OnSize`, `OnGetMinMaxInfo`, and
user-specialized `On<WM_*>` handlers at compile time. The generated dispatch
metadata should be a compact read-only table, with no per-handler heap
allocation.

Parent-driven child routing should discover both forms:

- `OnChild<ID, Code>(Wnd*)` for ID-specific notifications;
- `OnChild<Code>(Wnd*)` for ID-independent notifications.

Two-phase routed events should support preview/tunneling from root to target,
then bubbling from target to root. The route path should use bounded stack
storage or another explicitly justified allocation strategy, not an implicit
heap-backed event system.

### C. Layout, z-order, and DirectComposition

The intended layout pipeline applies `GridLayout::Apply` in a single pass on
resize, computes virtual-window bounds, and commits real HWND changes in a
single `BeginDeferWindowPos` / `EndDeferWindowPos` batch where possible.

Mixed real/virtual z-order is intended to use DirectComposition visual layering
and selective input redirection, avoiding extra overlay HWNDs. Host windows may
use `WS_EX_NOREDIRECTIONBITMAP` and an `IDCompositionDevice`-backed visual tree.

Windows 11 chrome integration is intended to cover DWM-backed Mica, Mica Alt,
Acrylic-style materials, dark-mode attributes, and custom non-client titlebar
handling through `WM_NCCALCSIZE`.

These features require runtime validation across Windows versions, DPI modes,
multiple monitors, clipping, occlusion, focus, accessibility, and composition
state changes.

### D. Reactivity, MVVM, and compile-time themes

`Signal<T>` and `WndBinding` are intended to use intrusive observer nodes for
explicitly managed subscriptions, update bound `Wnd*` targets, and invalidate
precise dirty rectangles without virtual-DOM diffing or idle polling.

`DataTemplate<Model>` should map model types to view types at compile time
through a declared `View` type, keeping model logic independent of the Windows
UI layer. Interop with managed C# may be explored through a separately defined
host boundary; it must not become a mandatory dependency.

`ThemeMoniker`, `Styler<Control, Moniker>`, and `Themer` are intended to use
compile-time monikers and compact dispatch metadata rather than runtime string
lookups.

### E. COM, private subsystem objects, and WBEM

The object model has two deliberately separate layers:

- `include/com.h` provides Windows COM-compatible ABI facilities, including
  multiple-interface implementation, smart pointers, weak references,
  aggregation, tear-offs, class factories, and explicit lifetime policies.
- `include/com/core.h` provides ABI-neutral object mechanics for private
  subsystems such as `cw32::nt`, without requiring GUIDs, `IUnknown`, or COM
  initialization.

Compile-time WBEM/WMI support is a future direction: fixed-string WQL query
metadata, length-prefixed read-only query storage, and typed CIM property
extraction. Runtime BSTR allocation and WMI activation still have to follow the
actual platform API contract; compile-time query storage does not make those
platform operations allocation-free.

## 3. Stabilization roadmap

### Phase 1 — Core ABI and object-model stabilization

- Complete and audit the public handle facades (`Wnd`, `DeviceContext`,
  `KernelObject`, `RegistryKey`, `Socket`, and related types).
- Stabilize `include/com.h` and `include/com/core.h` ownership and identity
  contracts.
- Establish compile-time WBEM design and tests before implementation claims.
- Validate x86, x64, and ARM64 calling conventions and symbol mapping.
- Establish declaration-level SDK coverage generation and a pinned SDK baseline.

### Phase 2 — Unified window and virtual-window engine

Initial foundation implemented (see [`window-engine.md`](window-engine.md)):

- Tagged virtual handle helpers and 64-byte-aligned `VirtualWnd` node.
- Caller-backed monotonic arena and virtual parent/child/sibling links.
- Policy-driven promotion/demotion hooks; native ancestor/subtree invariants
  are not yet implemented by the library.
- Empty `IWnd` facade and empty CRTP `WndImpl` / `RedirectWndImpl` bases.
- Explicit-ID compile-time message dispatch.
- Stack-buffer preview/bubble route traversal and compile-time child-handler
  detection helpers.

Still outstanding: native class registration, window-procedure thunk,
`WndClassMeta<Self>`, native extra-byte storage/downcasting, full native
promotion/demotion, actual SDK message traits, notification decoding, and
Windows runtime validation.

### Phase 3 — Layout, reactivity, and controls

- Implement `GridLayout::Apply` and batched native commits.
- Implement `Signal<T>` and `WndBinding`.
- Implement `DataTemplate<T>`, `Themer`, and `Styler`.
- Build native controls, including menu, ribbon, split-container, text, and list
  controls, without relying on `comctl32.dll` for their implementation.

A phase is complete only when its implementation, tests, documentation, and
measurable acceptance criteria are present. Roadmap wording alone is not
completion evidence.
