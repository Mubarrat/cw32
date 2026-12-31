# Windows SDK coverage without SDK headers

`cw32` projects Windows DLL exports into typed header-only facades. No public
header includes `<windows.h>`, `<commctrl.h>`, `<wbemidl.h>`, or other Windows
SDK headers. A declaration records:

- the concise C++ facade/member name;
- the exact native export name used by `WIN32_SYM`;
- the exact x86 `__stdcall` stack-byte count (including the implicit `this`
  handle for instance methods);
- the facade owner derived from the native first parameter.

This is a manual, audited seed — not a claim of complete SDK coverage. See
[`../coverage/STATUS.md`](../coverage/STATUS.md) and
[`scope.md`](scope.md).

## Current facade families

| Module / header | Facade | Representative coverage |
|---|---|---|
| `user32/wnd.h` | `Wnd` | creation, geometry, visibility, state, messaging, dialogs, DPI, DWM attributes, menus, ShellExecute, printing, class/window words |
| `user32/input.h` | `Input` | key state, keyboard state, virtual-key mapping, cursor position, double-click/caret timing, raw `SendInput`, `BlockInput`, `GetLastInputInfo` |
| `user32/menu.h` | `Menu` | create/popup menus, append/insert items, submenus, enable/check state, menu strings, owner-drawn popup tracking |
| `user32/cursor.h` | `Cursor`, `Icon` | load/destroy/activate cursors, show/clip cursor, icon loading, `LoadImageW` |
| `kernel32/process.h` | `Process`, `Thread`, `KernelObject`, `File`, `FindHandle`, `Memory`, `LocalMemory`, `GlobalMemory`, `Event`, `Mutex`, `Semaphore` | processes/threads, handle flags, process/module queries, file I/O/seeking/attributes/find-first, pipes, virtual/local/global memory, synchronization primitives |
| `kernel32/system.h` | `System`, `ModuleLoader` | error state, timers, system/local time, environment, locale, system/Windows directories, memory status, CPU info, firmware tables, module loading |
| `gdi32/device_context.h`, `gdi32/objects.h` | `DeviceContext`, `GraphicsObject`, `Bitmap`, `Brush`, `Font`, `Pen`, `Region`, `Palette` | text output and metrics, bitmaps/DIB sections, blitting, alpha/transparent blits, gradients, clipping, pixels, polygons, icons, pens/brushes/fonts/regions |
| `advapi32/registry.h` | `RegistryKey`, `Identity`, `AccessToken`, `Service`, `ServiceManager` | registry open/create/query/set/delete/enumerate, `RegGetValueW`, token info/duplication/membership, service lifecycle |
| `shell32/shell.h` | `Shell`, `DropHandle` | known folders, file operations, shell execute/browse, icons, command-line parsing, shell change notifications, drag/drop queries |
| `shlwapi/path.h` | `Path` | existence/directory checks, combine/canonicalize/append, filename/extension operations, root/UNC/spec matching, relative paths |
| `ole32/com.h` | `Com` | COM initialization/activation, security, marshaling, GUID creation/conversion, task allocator, `PropVariantClear` |
| `dwmapi/dwm.h` | `Dwm`, `Thumbnail` | composition state, flush, colorization, MMCSS, thumbnail registration/update/query |
| `ws2_32/socket.h` | `Socket` | Winsock startup, socket lifecycle, send/receive, options, non-blocking/overlapped I/O, polling, address conversion, name resolution helpers |
| `bcrypt/bcrypt.h` | `BcryptAlgorithm`, `BcryptHash` | CNG algorithm providers, random generation, properties, hashing, HMAC flags |
| `crypt32/crypt32.h` | `Cryptography` | protect/unprotect data blobs, binary/string and Base64/hex conversion |
| `winhttp/winhttp.h` | `HttpSession`, `HttpConnection`, `HttpRequest` | WinHTTP sessions, connections, requests, headers, send/receive/read, options and timeouts |
| `iphlpapi/iphlpapi.h` | `IpHelper` | network parameters, adapter addresses, interface/IP/TCP/UDP tables, ARP |
| `winmm/multimedia.h` | `Multimedia` | timer resolution, multimedia time, device counts, `PlaySoundW` |
| `version/version.h` | `Version` | file version info size/query/load |
| `psapi/psapi.h` | `PsApi` | process enumeration and working-set query |
| `com/abi.h` | ABI declarations | `IUnknown`, `IClassFactory`, `IStream`, `IMarshal`, `IInspectable`, weak references, DirectComposition visual/surface/device interfaces |
| `cw32/wbem.h` | `WmiSession`, `WmiQuery`, `StaticBstr` | SDK-free WBEM COM interfaces, compile-time BSTR storage, typed WMI field extraction |

## Zero-header ABI rules in practice

1. Prefer `Wnd*`, `DeviceContext*`, `Process*`, `RegistryKey*`, `Socket*`, and
   other typed facades instead of `void*`/`HANDLE`.
2. Put handle-first exports on the matching facade; keep `this` as the native
   first argument and omit it from the C++ parameter list.
3. Keep C++ names concise and store the exact native export separately, e.g.
   `File::SetPointerEx` → `SetFilePointerEx`, `System::GetSystemDirectory` →
   `GetSystemDirectoryW`.
4. Use `void*` only for genuinely opaque SDK structures that are not yet
   modeled, such as `WINDOWINFO`, `TITLEBARINFO`, `BITMAPINFO`, or table
   buffers. This preserves ABI compatibility without importing SDK headers.
5. Keep architecture-specific macro exports explicit: on x86,
   `GetWindowLongPtrW`/`SetWindowLongPtrW` project to `GetWindowLongW`/
   `SetWindowLongW`.
6. Structure layouts owned by the public ABI are asserted at compile time
   (`SCROLLINFO`, `WIN32_FIND_DATAW`, `VARIANT`, `NMHDR`, etc.).

## Validation

`cw32_test_sdk_coverage` compiles all new facade signatures and ABI layouts.
`cw32_check_public_headers` enforces the no-SDK-header boundary. The full CTest
suite exercises the runtime layers that sit on top of these facades.
