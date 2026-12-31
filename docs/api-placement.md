# API placement rules

The facade is organized around the native first parameter, not merely the
function's return type or the DLL that exports it.

1. If the native API's first parameter is a handle represented by a facade,
   expose it as an instance method on that facade and omit the first parameter
   from the C++ parameter list. Use a concise C++ name. Examples:
   - native `ShowWindow(HWND, ...)` → `window->Show(...)`;
   - native `GetParent(HWND)` → `window->GetParent()`;
   - native `DrawTextW(HDC, ...)` → `dc->DrawText(...)`;
   - native `RegGetValueW(HKEY, ...)` → `key->GetValue(...)`;
   - native `BCryptGenRandom(BCRYPT_ALG_HANDLE, ...)` →
     `algorithm->Random(...)`.
2. If the native API has no supported handle as its first parameter but is
   strongly related to a facade, expose it as a static method on that facade.
   Examples: `Wnd::Find` (`FindWindowW`), `Path::Combine` (`PathCombineW`),
   `Wnd::RegisterMessage` (`RegisterWindowMessageW`).
3. If the first parameter is a different facade type, place the method on that
   type. For example, `SelectObject(HDC, HGDIOBJ)` belongs on `DeviceContext`
   and is named `Select`.
4. If no facade is a natural owner, place the API on a subsystem class:
   `System`, `Memory`, `ModuleLoader`, `Com`, `Shell`, `Version`, `Multimedia`,
   `Cryptography`, `IpHelper`, `PsApi`, `Input`.
5. Do not create redundant `Wnd::GetParent(Wnd*)` static overloads. The
   instance form is canonical.
6. For opaque SDK structures not yet modeled as C++ types, keep the parameter
   as `void*` (for example `WINDOWINFO`, `BITMAPINFO`, or table buffers) rather
   than importing SDK headers.

Every declaration records both a concise C++ member name and the exact native
export name. The native name, not the shortened C++ name, is used for `asm`
symbol decoration and ABI auditing.

The import byte count is the exact x86 `__stdcall` stack size including the
native first parameter. For instance methods, that first parameter is
represented by `this`. Counts must be checked against the SDK ABI; they must
not be guessed from source spelling alone.

## Handle representation caveat

The facade pointer is a zero-state pseudohandle representation. A native HWND
is not a live C++ object of type `Wnd`. Calling a non-static member through a
reinterpret-cast pointer is an ABI technique outside ordinary C++ object
lifetime semantics. The compiler's x86/x64/ARM64 code generation is validated
through isolated ABI probes and cross-architecture compile checks.

## Current facade map

| Native handle family | C++ facade |
|---|---|
| `HWND` | `Wnd`, `IWnd` |
| `HDC` | `DeviceContext` |
| `HGDIOBJ` / GDI objects | `GraphicsObject`, `Bitmap`, `Brush`, `Font`, `Pen`, `Region`, `Palette` |
| `HANDLE` process/thread/sync | `Process`, `Thread`, `KernelObject`, `Event`, `Mutex`, `Semaphore`, `File`, `FindHandle` |
| `HKEY` | `RegistryKey` |
| `SC_HANDLE` | `Service`, `ServiceManager` |
| `SOCKET` | `Socket` |
| `HMODULE` / `HINSTANCE` | `Module`, `ModuleLoader`, `Instance` |
| `BCRYPT_*_HANDLE` | `BcryptAlgorithm`, `BcryptHash` |
| `HINTERNET` | `HttpSession`, `HttpConnection`, `HttpRequest` |
| `HCURSOR` / `HICON` / `HMENU` | `Cursor`, `Icon`, `Menu` |
| `HDROP` | `DropHandle` |
