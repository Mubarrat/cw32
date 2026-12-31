# Coverage status

- Public headers: **48**.
- Headerless facade declarations: **588** total.
  - `DECLARE_METHOD` / `DECLARE_STATIC_METHOD`: **568**.
  - Direct `CW32_IMPORT` declarations: **20**.
- Module families with declarations: User32, Kernel32, GDI32, Advapi32,
  Shell32, Shlwapi, OLE32, DWM, Winsock (WS2_32), BCrypt, CryptoAPI (Crypt32),
  WinHTTP, IP Helper, WinMM, Version, PSAPI, Comctl32 (legacy optional),
  `cw32` runtime/COM ABI modules.
- Broad SDK family checklist: `api-families.csv` and
  `../docs/reference-index.md`.
- Implemented facade details: `../docs/sdk-coverage.md`.
- SDK header inventory tool: `../tools/scan-sdk-headers.cmake`.
- Declaration-level SDK comparison and automatic C++ projection: **not
  implemented**.

Validation currently includes the full CTest suite (including
`cw32_test_sdk_coverage`, `cw32_test_mvvm_di_themer`, and
`cw32_test_wnd_props_wbem`), the public-header boundary check, and x86/ARM64
`clang-cl` compile checks.

This archive is not a no-miss or complete Win32 API release. A header inventory
alone cannot establish that every function, type, constant, callback, COM
interface, alias, macro, or architecture-gated declaration has been projected.
Each selected SDK baseline still requires declaration-level extraction,
generation, and ABI validation.
