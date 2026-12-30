# Window engine foundation

This document describes the first implemented Phase 2 foundation. It is not a
claim that the complete native/virtual window engine is finished.

## Tagged handles

`cw32::window::tag_virtual` stores a `VirtualWnd*` in a `Wnd*` pseudohandle
with bit zero set. `as_real`/`as_native` preserve an untagged native handle.
`VirtualWnd` is 64-byte aligned, so its pointer has the required low bit clear.
Callers must use the helpers and must never dereference a tagged `Wnd*`.

The representation is an ABI convention, not a standard C++ object-lifetime
conversion. The existing facade calls already rely on the same compiler ABI
model. This code does not claim that an integer-tagged pointer is a live `Wnd`
object.

`IWnd` is an empty derived facade of `Wnd`, intended to provide reference
syntax over the same ABI representation. It has no data members or virtual
functions. Like `Wnd*`, an `IWnd&` formed over a native handle is an ABI-level
view, not an ordinary C++ object with an established lifetime.

## Virtual storage and tree

`VirtualWindowArena` is a caller-backed, monotonic bump arena. It performs no
allocation and does not own or release the supplied memory. The caller must
provide storage whose lifetime exceeds every allocated node. `VirtualWnd` is
64-byte aligned and contains parent/child/sibling links, bounds, user data,
identity, flags, and a promotion handle.

`attach`/`detach` maintain links when the parent is another virtual node. A
native parent is recorded but its native child relationship is not modified.
The arena currently has no individual deallocation or compaction.

`Promote` and `Demote` are policy-driven state transitions: the caller supplies
callbacks that perform native creation/destruction and enforce platform-specific
invariants. They do not yet call User32 themselves, anchor ancestor HWNDs,
reparent descendants, transfer focus/capture, or synchronize accessibility.
The callback must reject a transition if those invariants cannot be preserved.
`Demote(false)` conservatively refuses while virtual children remain; forced
subtree handling is the callback's responsibility.

## Compile-time message dispatch

`WndImpl<Derived, MessageIds...>` is an empty CRTP base. `MessageTable` emits a
compile-time dispatch chain for the explicitly listed message IDs. A derived
type may provide `On<Id>(Wnd*, WPARAM, LPARAM)` or `OnMessage<Id>(...)`,
returning `MessageResult`. No runtime registration, heap allocation, RTTI, or
virtual dispatch is involved.

This initial table is compile-time selected but is not yet a generated `.rdata`
jump table. `MsgTraits` currently supplies the message-ID type hook; SDK
message constants and specialized named handler discovery remain future work.
`RedirectWndImpl` offers a compile-time detected parent `OnRedirect` hook.

## Routed traversal

`route` collects the target-to-root chain into caller-provided stack storage,
rejects a truncated path, invokes preview handlers root-to-target, then bubble
handlers target-to-root. The callback defines handler lookup and stop semantics.
The function performs no heap allocation. It does not yet query native parent
handles or implement notification-code decoding; those belong in the native
window integration layer.

## Next integration work

1. Define `WndClassMeta<Self>` and the native `GWLP_USERDATA`/extra-byte binding
   contract, including safe creation/destruction ordering.
2. Add a User32 window-procedure thunk and native class registration.
3. Implement promotion/demotion against native HWNDs with transactional
   ancestor anchoring, subtree validation, focus/capture, DPI, and accessibility
   preservation.
4. Add actual `WM_*` constants and `MsgTraits` specializations, plus child
   notification decoding and routed preview/bubble adapters.
5. Run x86, x64, and ARM64 compile/assembly probes and Windows runtime tests.
