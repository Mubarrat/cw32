# Documentation and coverage tooling

## Public-header boundary check

`check-public-headers.cmake` recursively scans `include/` and rejects any
public header that imports Windows SDK headers such as `<windows.h>`,
`<winuser.h>`, `<windef.h>`, `<winbase.h>`, `<wingdi.h>`, `<unknwn.h>`,
`<oaidl.h>`, or `<objbase.h>`.

Run it through CMake:

```text
cmake --build build --target cw32_check_public_headers
```

## Windows SDK header inventory

`scan-sdk-headers.cmake` inventories headers shipped by a selected Windows SDK
(`um`, `shared`, `ucrt`, and `winrt`). It deliberately does not parse
declarations. A header inventory is an input for declaration-level coverage
work, not proof of API completeness.

```text
cmake -DCW32_SDK_INCLUDE_DIR="C:/Program Files (x86)/Windows Kits/10/Include/<version>" -P ../tools/scan-sdk-headers.cmake
```

The generated list is written under `coverage/` in the current binary
directory.

See [`../docs/sdk-coverage.md`](../docs/sdk-coverage.md) and
[`../coverage/STATUS.md`](../coverage/STATUS.md) for the current manual-seed
facade coverage and limits.
