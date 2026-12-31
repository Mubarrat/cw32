# Architecture and stabilization roadmap

`cw32` is a zero-Windows-SDK-header-dependency, C++23-native Windows API
projection and hybrid virtual/real windowing runtime for `clang-cl` on x86,
x64, and ARM64. This document describes the architecture that is implemented
today and the remaining stabilization work.

## 1. Headerless ABI projection

Public headers declare native exports locally with `CW32_IMPORT` and the
`DECLARE_METHOD` / `DECLARE_STATIC_METHOD` macros. No public header includes
`<windows.h>` or another SDK header.

- Real `HWND` values are represented directly as `Wnd*`.
- A virtual window is represented as `VirtualWnd*` tagged with bit zero
  (`address | 1`) and exposed through the same `Wnd*` pseudohandle type.
- `IWnd&` is a zero-state reference facade over the same handle value.
- Native exports carry their exact x86 stack-byte count; architecture-specific
  aliases are handled explicitly (for example `GetWindowLongW` on x86 versus
  `GetWindowLongPtrW` on x64/ARM64).
- Coverage currently spans 20 module families; see
  [`sdk-coverage.md`](sdk-coverage.md).

## 2. Window and virtual-window engine

- `VirtualWnd` is a 64-byte aligned node with parent/child/sibling links,
  bounds, style flags, host HWND, promoted HWND, and storage hooks.
- `VirtualWndArena` provides caller-backed bump allocation for virtual nodes
  and large track caches.
- `Promote()` / `Demote()` transition between virtual and native HWND
  representation while preserving subtree constraints.
- `WndImpl`, `RedirectWndImpl`, and `VirtualWndImpl` provide class
  registration, window-procedure thunks, and compile-time `MsgTraits` dispatch.
- `MsgTraits` discovers named handlers (`OnPaint`, `OnSize`, `OnKeyDown`,
  `OnLButtonDown`, `OnLButtonDblClk`, etc.) and `OnPreview*` tunnels.
- `ChildNotifyHook` / `ChildNotifyHookList` provide intrusive parent child
  notifications for `WM_COMMAND`, `WM_NOTIFY`, `WM_HSCROLL`, and `WM_VSCROLL`
  before `DefWindowProcW` fallback.

## 3. Routed events and mixed Z-order

- `RouteInputEvent` builds an ancestor path in a fixed 64-entry stack buffer and
  runs a preview pass root → target followed by a bubbling pass target → root.
- `ZOrderHost` partitions virtual siblings against real child HWNDs, keeps
  foreground virtual windows on DirectComposition foreground visuals, routes
  intersecting pointer input through `RouteInputEvent`, and redirects
  foreground invalidation without creating overlay HWNDs.

## 4. Layout and split containers

- `QueryIntrinsicSize` unifies `WM_GETMINMAXINFO` and `GetRect` fallback for
  real and virtual windows.
- `DeferBatch` updates unpromoted virtual bounds in L1 cache and commits all
  real HWND moves in one `BeginDeferWindowPos` / `EndDeferWindowPos` batch.
- Stack-only layouts: `GridLayout` (Px/Star/Auto, automatic 2D cell spans),
  `VStackLayout`, `HStackLayout`, `DockLayout`, `WrapLayout`,
  `UniformGridLayout`, and `CanvasLayout`.
- `SplitContainer` supports both compile-time `SplitContainer<Rows, Cols>` and
  runtime `SetLayout(GridSplitModel)` / `SetLayout(StackSplitModel)`, with
  cached track positions, draggable gap intervals, minimum pane clamping, and
  double-click collapse/restore.

## 5. Reactivity, composition, DI, and theming

- `ObserverNode` and `ObserverList` implement O(1) intrusive subscriptions.
- `Property<T>` adds coercion, validation, change short-circuiting, and
  re-entrancy-guarded one-way/two-way bindings.
- `ProxyProperty` adapts external state and native controls without duplicating
  storage; `Computed` caches derived values; `WndBinding` applies property
  updates through `Wnd*` / `IWnd&`.
- `TemplateMap`, `ResourceScope`, and `Resource` provide scoped multi-view
  mapping and compile-time keyed resource lookup with fallback chaining.
- `ServiceCollection` / `ServiceProvider` provide compile-time singleton and
  transient construction with `AutoArg` constructor probing up to 16 args.
- `ThemeMoniker`, `Styler` / `DefaultStyler`, and `Themer` dispatch painting via
  a `.rdata` table selected by `Property<std::size_t>`.

## 6. Window property proxies and WBEM

- `WndTextProperty`, `WndCheckProperty`, `WndScrollProperty`,
  `WndVisibleProperty`, and `WndEnabledProperty` inherit `ProxyProperty`,
  discover their parent automatically, and react to child notifications.
- `wbem.h` defines SDK-free WBEM COM interfaces, compile-time `StaticBstr`
  storage with BSTR length prefixes, `WmiSession`, and typed `WmiQuery` rows.

## 7. COM and private object models

- `include/com/win32.h` provides the Windows COM ABI framework with
  interface chains, `Implement`, `com_ptr`, weak references, lifetime policies,
  aggregation, tear-offs, class factories, and marshal/RPC framing in
  `com/marshal.h`.
- `include/com/core.h` provides the ABI-neutral `cw32::object` / `cw32::nt`
  intrusive object model without GUIDs or `IUnknown`.
- `include/com/abi.h` owns SDK-free COM/DirectComposition ABI declarations.

## Constraints

1. No Windows SDK header inclusion in the public header graph.
2. Avoid runtime vtables in the reactive/layout/theming/window-property layers;
   COM interfaces intentionally retain ABI-mandated vtables.
3. Avoid per-binding and per-event heap allocation; use intrusive lists, stack
   buffers, and fixed inline storage on hot paths.
4. Keep facade names concise and native export names exact.
5. Treat pseudohandles as an explicit compiler-ABI technique, validated by
   tests and architecture compilation checks, not standard C++ object lifetime.

## Remaining stabilization work

- Add declaration-level SDK extraction and a pinned generated coverage manifest
  to replace manual enumeration.
- Expand validation of native runtime paths: promotion/demotion invariants,
  DirectComposition commit/draw lifecycle, DPI, clipping, focus, and
  accessibility.
- Broaden SDK coverage for families marked partial or not generated in
  [`../coverage/api-families.csv`](../coverage/api-families.csv).
- Continue moving UI controls into `cw32` rather than depending on
  `comctl32.dll`.
