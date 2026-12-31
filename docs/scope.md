# API scope and completeness contract

The intended target is the complete documented **user-mode Windows SDK API
surface** for a selected SDK version, including classic Win32 and the user-mode
component APIs documented alongside it: COM, Shell, networking, security,
graphics, multimedia, diagnostics, devices, and optional SDK components.

"Every possible Win32 API" is not a stable finite set without a baseline.
Windows SDK versions add and retire declarations; APIs are gated by target
version, architecture, feature packages, and optional components. Microsoft's
Windows API reference spans many technology families and includes
legacy/deprecated material. Undocumented `ntdll` exports and kernel-mode DDIs
are not part of the documented Win32 contract and must be tracked separately.

The authoritative coverage baseline is the **latest installed Windows SDK
selected at generation time**. A release must record its exact SDK version and
produce a declaration-level manifest containing, at minimum:

- header and API name;
- native prototype and calling convention;
- import DLL/import library;
- minimum supported Windows version and architecture availability;
- facade owner and instance/static placement;
- x86 stack-byte count;
- generated declaration path;
- ABI verification status.

A release is not "complete" until every eligible declaration in the selected
baseline is either generated or explicitly excluded with a documented reason,
and the diff against the previous baseline is empty of unexplained omissions.

## Current package status

This archive is a header-only manual seed with **48 public headers** and
**588 headerless facade declarations** (568 `DECLARE_METHOD` /
`DECLARE_STATIC_METHOD` declarations plus 20 direct `CW32_IMPORT` declarations).
Implemented families include User32, Kernel32, GDI, Advapi32, Shell32, Shlwapi,
OLE32, DWM, Winsock, BCrypt, CryptoAPI, WinHTTP, IP Helper, WinMM, Version,
PSAPI, plus the `cw32` window/layout/reactivity/DI/theming/WBEM runtime layers.

This is broader than the original manual seed, but it is **not** a complete
SDK projection. The SDK-wide declaration generator and declaration-level
manifest are still future work. The SDK header inventory script is only an
audit input. See [`sdk-coverage.md`](sdk-coverage.md) and
[`../coverage/STATUS.md`](../coverage/STATUS.md).

An isolated `clang-cl` code-generation probe validates the intended member-call
first-argument convention on x86, x64, and ARM64. The full CTest suite and
cross-architecture compile checks validate headers and tests, but they do not
validate every declaration, stack-byte count, runtime behavior, or the C++
object-lifetime model. A native handle is not a live C++ object, so calling a
member through a reinterpreted facade pointer remains an ABI technique outside
ordinary C++ object lifetime.

Do not infer completeness from the number of files or functions in this seed.
