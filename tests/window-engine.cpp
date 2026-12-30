#include <window.h>

#include <array>
#include <type_traits>

using namespace cw32;
using namespace cw32::window;

static_assert(sizeof(cw32::window::IWnd) == 1);
static_assert(std::is_empty_v<cw32::window::IWnd>);
static_assert(std::is_empty_v<WndImpl<struct EmptyWindow>>);
static_assert(alignof(cw32::window::VirtualWnd) == 64);

struct Handler : WndImpl<Handler, 1, 2>
{
	template<UINT Id> requires (Id == 1)
	constexpr MessageResult OnMessage(Wnd*, WPARAM, LPARAM) noexcept
	{
		return MessageResult::handled_with(17);
	}
};

int main()
{
	alignas(64) std::array<std::byte, 4096> storage{};
	VirtualWindowArena arena{ storage.data(), storage.size(), 0 };
	auto* root = arena.create<cw32::window::VirtualWnd>();
	auto* child = arena.create<cw32::window::VirtualWnd>();
	if (!root || !child || !child->attach(root->handle()))
		return 1;
	if (!is_virtual(root->handle()) || untag_virtual(root->handle()) != root)
		return 2;
	child->detach();
	if (root->firstChild)
		return 3;

	int promoted = 0;
	if (!child->Promote([&](VirtualWnd&, Wnd*) noexcept -> Wnd*
		{ ++promoted; return reinterpret_cast<Wnd*>(static_cast<ULONG_PTR>(0x1000)); }))
		return 4;
	if (child->handle() != reinterpret_cast<Wnd*>(static_cast<ULONG_PTR>(0x1000)))
		return 5;
	if (!child->Demote(false, [&](Wnd*, VirtualWnd&, bool) noexcept { --promoted; return true; }) || promoted != 0)
		return 6;

	Handler handler;
	const auto handled = handler.Dispatch({ nullptr, 1, 0, 0 });
	if (!handled.handled || handled.value != 17)
		return 7;

	std::array<Wnd*, 4> path{};
	std::array<UINT, 4> phases{};
	std::size_t phaseCount = 0;
	const auto routed = route(root->handle(), 9, 0, 0, path.data(), path.size(),
		[](Wnd*) noexcept -> Wnd* { return nullptr; },
		[&](const RouteNode& node) noexcept
		{
			phases[phaseCount++] = static_cast<UINT>(node.phase);
			return RouteResult{ 0, true, false };
		});
	if (!routed.handled || phaseCount != 2 || phases[0] != 0 || phases[1] != 1)
		return 8;
	return 0;
}
