# cw32

`cw32` is a header-only, C++23-native Windows API projection and hybrid
virtual/real windowing runtime for `clang-cl` on x86, x64, and ARM64.

The public headers do not include `<windows.h>` or any Windows SDK header.
Native ABI declarations, exact export names, calling conventions, x86 stack
sizes, COM interfaces, and message traits are owned by `cw32` itself. The
runtime layers are designed around stack/L1-resident data, intrusive lists,
compile-time dispatch tables, and zero per-event heap allocation on hot paths.

## Highlights

- **Headerless Win32 facades** — typed zero-state handle facades for User32,
  Kernel32, GDI, Advapi32, Shell32, Shlwapi, OLE32, DWM, Winsock, BCrypt,
  CryptoAPI, WinHTTP, IP Helper, WinMM, Version, and PSAPI. See
  [`docs/sdk-coverage.md`](docs/sdk-coverage.md).
- **Unified window model** — real `HWND` and bit-0-tagged `VirtualWnd*` share the
  `Wnd*` pseudohandle and `IWnd&` reference facade.
- **Compile-time message dispatch** — `WndImpl`, `VirtualWndImpl`, `MsgTraits`,
  `RedirectWndImpl`, child-command routing, and `OnPreview*` tunneling.
- **Two-phase routed input** — bounded-stack `RouteInputEvent` with preview
  (root → target) and bubbling (target → root) passes.
- **Mixed real/virtual Z-order** — `ZOrderHost` layers foreground `VirtualWnd`s
  through DirectComposition visuals without overlay HWNDs or promotion cascades.
- **Single-syscall layout engine** — stack-only `GridLayout`, `VStackLayout`,
  `HStackLayout`, `DockLayout`, `WrapLayout`, `UniformGridLayout`,
  `CanvasLayout`, and RAII `DeferBatch`.
- **Dynamic split containers** — `SplitContainer` supports compile-time or
  runtime `GridSplitModel` / `StackSplitModel` layouts, draggable gaps, and
  double-click collapse/restore.
- **Reactive MVVM core** — zero-vtable `Property<T>`, `ProxyProperty`,
  `Computed`, intrusive `ObserverNode`, and `WndBinding`.
- **Scoped view/resource composition** — `TemplateMap`, `ResourceScope`, and
  keyed compile-time `Resource` entries with fallback scope chaining.
- **Compile-time DI** — `ServiceCollection` → `ServiceProvider` with inline
  singleton slots, transient construction, and `AutoArg` constructor probing.
- **Compile-time theming** — `ThemeMoniker`, `Styler`, `DefaultStyler`, and
  `.rdata` jump-table `Themer`.
- **Native control property proxies** — self-wiring `WndTextProperty`,
  `WndCheckProperty`, `WndScrollProperty`, `WndVisibleProperty`, and
  `WndEnabledProperty`.
- **SDK-free WBEM/WMI** — compile-time `StaticBstr`, `WmiSession`, and typed
  `WmiQuery` field extraction.

## Quick start

```cpp
#include <cw32.h>

using namespace cw32;

void ResizeEditor(Wnd* sidebar, Wnd* editor, INT width, INT height) noexcept
{
    StackItem items[] = {
        { sidebar, GridTrack::Px(180) },
        { editor, GridTrack::Star() }
    };
    HStackLayout::Apply(items, width, height, LayoutOptions{ .colGap = 6, .padding = 8 });
}
```

Reactive state and native controls compose directly:

```cpp
Property<std::wstring> name;
WndTextProperty editName{ editHandle }; // queries parent and wires EN_CHANGE
name.BindTwoWay(editName);
name = L"cw32";
```

Reactive derived values and DI:

```cpp
auto area = Computed([](int w, int h) noexcept { return w * h; }, width, height);

auto provider = ServiceCollection{}
    .AddSingleton<ILogger, Logger>()
    .AddTransient<EditorViewModel>()
    .Build();
auto viewModel = provider.Get<EditorViewModel>();
```

## Documentation

| Document | Purpose |
|---|---|
| [`docs/architecture-roadmap.md`](docs/architecture-roadmap.md) | Runtime architecture, design principles, and current phase status |
| [`docs/sdk-coverage.md`](docs/sdk-coverage.md) | Implemented Windows API families, facades, and declarations |
| [`docs/api-placement.md`](docs/api-placement.md) | Rules for projecting native handles into C++ facades |
| [`docs/native-name-mapping.md`](docs/native-name-mapping.md) | C++ member names versus native export names and `WIN32_SYM` |
| [`docs/com-model.md`](docs/com-model.md) | COM ABI, custom marshaling/RPC, and `cw32::object`/`cw32::nt` |
| [`docs/scope.md`](docs/scope.md) | Completeness contract and coverage limitations |
| [`docs/reference-index.md`](docs/reference-index.md) | Windows API family taxonomy and SDK inventory inputs |
| [`coverage/STATUS.md`](coverage/STATUS.md) | Current manual-seed metrics and validation limits |
| [`tools/README.md`](tools/README.md) | Header-boundary check and SDK header inventory tooling |

## Build and test

```text
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang-cl
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build build --target cw32_check_public_headers
```

Presets are available for `windows-clang-tests`, `windows-clang-x86-tests`,
`windows-clang-arm64-tests`, and `windows-msvc-tests`.

The public-header guard is enforced by `cw32_check_public_headers`. The
installed Windows SDK is used only as an external reference/inventory input:

```text
cmake -S . -B build -DCMAKE_CXX_COMPILER=clang-cl \
    -DCW32_SDK_INCLUDE_DIR="C:/Program Files (x86)/Windows Kits/10/Include/<version>"
cmake --build build --target cw32_sdk_header_inventory
```

## Design notes

- The facade pointer is a zero-state pseudohandle, not a live C++ object.
  Calling a facade method is an explicit compiler-ABI technique and is not
  ordinary C++ object-lifetime semantics. See `tests/abi/`.
- `VirtualWnd` is 64-byte aligned and represented as `address | 1`; callers
  must not dereference a tagged `Wnd*`.
- The COM layer has an ABI-mandated vtable (`IUnknown` etc.) by design. The
  reactive, layout, dispatch, theming, and window-property layers avoid
  runtime vtables and heap allocation per binding/event.
- `cw32` control and runtime layers do not depend on `comctl32.dll`. Legacy
  `include/comctl32/common_controls.h` is optional and not required by the
  runtime.

## References

- [Win32 API reference](https://learn.microsoft.com/windows/win32/api)
- [Windows API index](https://learn.microsoft.com/windows/win32/apiindex/windows-api-list)
- [Microsoft Win32 Metadata](https://github.com/microsoft/win32metadata)

## Contributing

Contributions require a Developer Certificate of Origin sign-off on every
commit (`git commit -s`). See [`CONTRIBUTING.md`](CONTRIBUTING.md) and
[`DCO`](DCO).
