# Windows API documentation map

The Microsoft Windows API index organizes the documented application API into
broad areas. This taxonomy is used as the top-level coverage map for `cw32`.
Current implemented coverage is summarized in
[`sdk-coverage.md`](sdk-coverage.md); SDK header inventory is produced by
[`../tools/scan-sdk-headers.cmake`](../tools/scan-sdk-headers.cmake).

| Area | Technology families | Current cw32 status |
|---|---|---|
| User interface | Windows, controls, menus, cursors/icons, input, DPI, DWM, themes | partial: `Wnd`, `Input`, `Menu`, `Cursor`, `Icon`, `Dwm` |
| Shell and Windows environment | Shell namespace, known folders, file operations, notifications, taskbar | partial: `Shell`, `DropHandle` |
| Kernel, processes, files, memory | Processes, threads, files, pipes, synchronization, virtual/local/global memory, modules | partial: `Process`, `Thread`, `KernelObject`, `File`, `FindHandle`, `Memory`, `System`, `ModuleLoader` |
| GDI and printing | Text, bitmaps, blitting, clipping, regions, pens/brushes/fonts, icons | partial: `DeviceContext`, `GraphicsObject`, `Bitmap`, `Brush`, `Font`, `Pen`, `Region`, `Palette` |
| COM and automation | COM activation, GUIDs, task allocation, custom marshaling/RPC | partial: `Com`, `com/win32.h`, `com/marshal.h` |
| Registry, security, identity | Registry, tokens, services, identity lookup | partial: `RegistryKey`, `Identity`, `AccessToken`, `Service`, `ServiceManager` |
| Networking and Internet | Winsock, WinHTTP, IP Helper | partial: `Socket`, `HttpSession`, `HttpConnection`, `HttpRequest`, `IpHelper` |
| Cryptography | CNG hashing/random, data protection, binary/string encoding | partial: `BcryptAlgorithm`, `BcryptHash`, `Cryptography` |
| Diagnostics and process info | Process enumeration, working set, version resources | partial: `PsApi`, `Version`, `Process` module queries |
| Audio and multimedia | Timer resolution, device counts, sound playback | partial: `Multimedia` |
| Graphics APIs | Direct2D, Direct3D, DirectComposition, DirectWrite, DXGI | partial ABI-only for DirectComposition z-order; other graphics APIs not generated |
| Windows Runtime | WinRT projections | not generated |
| Device and setup APIs | SetupAPI, Configuration Manager, HID, sensors, printing devices | not generated |
| System administration | WMI/WBEM, Task Scheduler, Group Policy, event log, ETW | partial WBEM/WMI ABI and query helper; eventing/scheduling not generated |
| Power and system management | Power profiles, WTS, session APIs | partial `SetThreadExecutionState`; rest not generated |
| Deprecated and legacy | Legacy APIs retained only if present in a selected baseline | tracked only when explicitly added |
| Kernel-mode DDIs | WDK headers | out of scope for the user-mode target |
| Undocumented NT exports | `ntdll` | separate future target |

The official index is the source for the category taxonomy:
<https://learn.microsoft.com/windows/win32/apiindex/windows-api-list>.
The complete reference navigation is at
<https://learn.microsoft.com/windows/win32/api>.

The taxonomy is not itself an API inventory. The actual inventory must be
produced from the selected SDK's declarations and metadata. Optional SDK
packages and platform-specific headers must be identified separately so that
an omitted optional component is not silently reported as covered.
