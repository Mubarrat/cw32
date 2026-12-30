#include <cw32.h>

#include <cassert>
#include <cstdint>
#include <type_traits>

using namespace cw32;

static_assert(sizeof(IWnd) == 1);
static_assert(alignof(VirtualWnd) == 64);
static_assert(sizeof(VirtualWnd) <= 128);
static_assert(std::is_trivially_destructible_v<VirtualWnd>);

static LRESULT __stdcall TestProc(VirtualWnd* window, UINT message, WPARAM wParam, LPARAM lParam) noexcept
{
	if (message == 0x0018u)
		window->style = wParam ? (window->style | ws_visible) : (window->style & ~ws_visible);
	return static_cast<LRESULT>(message + wParam + static_cast<ULONG_PTR>(lParam));
}

int main()
{
	VirtualWnd window{};
	window.proc = &TestProc;
	window.bounds = {10, 20, 110, 70};
	window.style = 0;

	Wnd* tagged = static_cast<Wnd*>(window);
	assert((reinterpret_cast<ULONG_PTR>(tagged) & 1u) == 1u);
	IWnd& reference = static_cast<IWnd&>(window);
	assert(reference.IsVirtual());
	assert(reference.AsVirtual() == &window);
	assert(reference.AsHwnd() == nullptr);
	auto* realHandle = reinterpret_cast<IWnd*>(static_cast<ULONG_PTR>(0x1000));
	assert(!realHandle->IsVirtual());
	assert(realHandle->AsVirtual() == nullptr);

	RECT client{};
	assert(reference.GetClientRect(&client));
	assert(client.left == 0 && client.top == 0 && client.right == 100 && client.bottom == 50);
	assert(reference.Show(5));
	assert((window.style & ws_visible) != 0);
	assert(reference.SendMessageW(0x0018u, 0, 0) == 24);
	assert((window.style & ws_visible) == 0);

	VirtualWnd parent{};
	VirtualWnd child{};
	parent.AppendChild(child);
	assert(child.parent == &parent);
	assert(parent.firstChild == &child);
	child.RemoveChild();
	assert(parent.firstChild == nullptr && child.parent == nullptr);

	VirtualWndArena arena;
	assert(arena.Reserve(4096));
	auto* allocated = arena.Allocate();
	assert(allocated != nullptr);
	assert((reinterpret_cast<ULONG_PTR>(allocated) & 63u) == 0);
	arena.Reset();

	// Native promotion/demotion is tested against the built-in STATIC class.
	auto* module = reinterpret_cast<Instance*>(&::__ImageBase);
	auto* host = Wnd::Create(0, L"STATIC", nullptr, ws_popup, 0, 0, 640, 480, nullptr, nullptr, module, nullptr);
	assert(host != nullptr);
	auto& hostView = *reinterpret_cast<IWnd*>(host);
	assert(!hostView.IsVirtual());
	assert(hostView.AsVirtual() == nullptr);
	assert(hostView.AsHwnd() == host);
	VirtualWnd nativeParent{};
	VirtualWnd nativeChild{};
	nativeParent.hostHwnd = host;
	nativeParent.bounds = {20, 30, 320, 230};
	nativeParent.style = ws_visible;
	nativeChild.bounds = {5, 6, 105, 56};
	nativeChild.style = ws_visible;
	nativeParent.AppendChild(nativeChild);
	assert(nativeChild.Promote());
	assert(nativeParent.promotedHwnd != nullptr);
	assert(nativeChild.promotedHwnd != nullptr);
	assert(nativeChild.requiresHwnd == false);
	nativeChild.requiresHwnd = true;
	auto* parentHandle = nativeParent.promotedHwnd;
	auto* childHandle = nativeChild.promotedHwnd;
	assert(!nativeParent.Demote(false));
	assert(nativeParent.promotedHwnd == parentHandle);
	assert(nativeChild.promotedHwnd == childHandle);
	assert(nativeParent.Demote(true));
	assert(nativeParent.promotedHwnd == nullptr);
	assert(nativeChild.promotedHwnd == childHandle);
	assert(childHandle->Is());
	assert(reinterpret_cast<IWnd*>(childHandle)->GetParent() == nullptr);
	const auto detachedStyle = GetWindowLongPtrW(childHandle, -16);
	assert((detachedStyle & static_cast<LONG_PTR>(ws_popup)) != 0);
	childHandle->Destroy();
	host->Destroy();
	return 0;
}
