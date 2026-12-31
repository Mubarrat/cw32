# `cw32` Object and COM Runtime Design

## Intent

Keep `cw32::object` as the ABI-neutral intrusive object layer and expose the
existing Windows COM ABI implementation through `cw32::com` in a dedicated
header. Add opt-in custom serialization and RPC framing without requiring COM
activation, apartment initialization, registry registration, MIDL, or `ole32`.

## Goals

- Preserve current `cw32::object`, `cw32::nt`, and `cw32::com` source APIs.
- Provide `<com/win32.h>` and keep `<com.h>` as a compatibility include.
- Provide explicit C++23 serializer and interface-RPC customization points.
- Define bounded, versioned request/response framing and object-token lifetime.
- Exercise private weak ownership and concurrent lock/release behavior.

## Non-goals

- Do not change the Windows COM ABI or claim that `IMarshal` is callable by the
  OS COM runtime without COM initialization.
- Do not attempt automatic serialization/reflection of arbitrary C++ objects or
  interface methods; C++23 has no standard reflection facility for that.
- Do not add registry activation or proxy/stub DLL generation.

## Approaches

1. Keep the monolithic COM implementation in `<com.h>` and make
   `<com/win32.h>` a forwarding alias. Lowest migration risk, but leaves the
   requested architecture nominal rather than real.
2. Move the implementation into `<com/win32.h>` and preserve `<com.h>` as a
   forwarding compatibility header. This is selected: existing users retain
   source compatibility while new code uses the explicit layer path.
3. Replace the existing COM API with a new implementation. Rejected because
   it would needlessly break existing clients and duplicate mature code.

## Marshaling design

Use opt-in `marshal_traits<T>` to encode values into bounded byte buffers and
`rpc_traits<Interface>` to assign stable interface/method identifiers and
provide explicit method dispatch. The wire format is versioned and length
checked. An object table owns registered `IUnknown` references by opaque token.
Transport is separated from framing so named-pipe and shared-memory adapters
can share the protocol; tests use a deterministic in-memory transport. A
custom in-process reference packet retains an `IUnknown` directly. This is
distinct from system `CoMarshalInterface` behavior.

## Constraints

- C++23, `noexcept` at interface and transport boundaries, no new macro-based
  interface maps, and 32-bit atomic reference counts.
- Keep Layer 1 free of Windows headers and COM ABI types.
- Preserve existing `<com.h>` and `<cw32.h>` include behavior.
- Stress the weak object with concurrent successful locks racing final owner
  release; after release, every subsequent weak lock must fail.

## Builder decisions

- The existing COM declarations and object templates remain the source of
  truth under `<com/win32.h>`.
- Serialization defaults only cover explicitly supported scalar/string types;
  custom types require specialization.
- Cross-process method support requires an explicit `rpc_traits` specialization
  rather than compiler-generated reflection.
