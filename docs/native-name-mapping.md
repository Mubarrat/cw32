# C++ facade names and native export names

Every imported declaration records two independent names:

- **C++ name**: concise, idiomatic member name exposed by `cw32`.
- **Native name**: exact exported Windows symbol used by `WIN32_SYM`.

The declaration macros take both explicitly:

```cpp
DECLARE_METHOD(BOOL, Show, ShowWindow, 8, (INT command))
DECLARE_STATIC_METHOD(Wnd*, Find, FindWindowW, 8, (const WCHAR* className, const WCHAR* windowName))
```

The first declaration is called as `window->Show(command)` but imports
`ShowWindow`. The second is called as `Wnd::Find(className, windowName)` but
imports `FindWindowW`. On x86, the decoration uses the native name and the
stack-byte count, including the implicit handle argument for instance methods.

## Examples across facades

| Facade call | Native export |
|---|---|
| `window->Show(5)` | `ShowWindow` |
| `window->GetRect(&rect)` | `GetWindowRect` |
| `window->SetText(text)` | `SetWindowTextW` |
| `window->GetLong(index)` | `GetWindowLongPtrW` (x64/ARM64) / `GetWindowLongW` (x86) |
| `window->ShellExecute(...)` | `ShellExecuteW` |
| `Wnd::Find(className, title)` | `FindWindowW` |
| `Wnd::RegisterMessage(name)` | `RegisterWindowMessageW` |
| `dc->GetCaps(index)` | `GetDeviceCaps` |
| `dc->Select(object)` | `SelectObject` |
| `dc->DrawText(...)` | `DrawTextW` |
| `dc->GradientFill(...)` | `GradientFill` |
| `process->GetId()` | `GetProcessId` |
| `process->IsWow64(&flag)` | `IsWow64Process` |
| `file->SetPointerEx(...)` | `SetFilePointerEx` |
| `file->FindFirst(...)` / `find->FindNext(...)` | `FindFirstFileW` / `FindNextFileW` |
| `key->Open(...)` | `RegOpenKeyExW` |
| `key->GetValue(...)` | `RegGetValueW` |
| `socket->Receive(...)` | `recv` |
| `socket->Close()` | `closesocket` |
| `algorithm->Random(...)` | `BCryptGenRandom` |
| `httpRequest->Send(...)` | `WinHttpSendRequest` |
| `ipHelper->GetAdapters(...)` | `GetAdaptersAddresses` |
| `cryptography->Protect(...)` | `CryptProtectData` |
| `version->Query(...)` | `VerQueryValueW` |
| `multimedia->PlaySound(...)` | `PlaySoundW` |

Names may be overloaded when native variants have distinct signatures. The
projection should not expose a redundant native prefix or character-width
suffix when the facade and C++ type system already communicate that context.
The native spelling must never be altered for linking.

## Architecture-specific exports

Some Win32 APIs are macros on x86. The C++ member name stays stable while the
native symbol switches by architecture:

```cpp
#if defined(_M_IX86)
DECLARE_METHOD(LONG_PTR, GetLong, GetWindowLongW, 8, (INT index))
#else
DECLARE_METHOD(LONG_PTR, GetLong, GetWindowLongPtrW, 8, (INT index))
#endif
```

The x86 byte count always includes the native first argument (`this` for an
instance method) and uses 4-byte stack slots for scalar parameters, including
`WORD`/`SHORT` promotions and 8-byte value structs such as `LARGE_INTEGER`.
