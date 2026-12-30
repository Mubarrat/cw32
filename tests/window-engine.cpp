#include <window.h>

#include <array>
#include <type_traits>

using namespace cw32;
namespace win = cw32::window;

static_assert(sizeof(win::IWnd) == 1);
static_assert(std::is_empty_v<win::IWnd>);
static_assert(std::is_empty_v<win::WndImpl<struct EmptyWindow>>);
static_assert(alignof(win::VirtualWnd) == 64);

struct Handler : win::WndImpl<Handler, 1, 2>
{
	template<UINT Id> requires (Id == 1)
	constexpr win::MessageResult OnMessage(Wnd*, WPARAM, LPARAM) noexcept
	{
		return win::MessageResult::handled_with(17);
	}
};

int main()
{
	alignas(64) std::array<std::byte, 4096> storage{};
	win::VirtualWindowArena arena{ storage.data(), storage.size(), 0 };
	auto* root = arena.create<win::VirtualWnd>();
	auto* child = arena.create<win::VirtualWnd>();
	if (!root || !child || !child->attach(root->handle()))
		return 1;
	if (!win::is_virtual(root->handle()) || win::untag_virtual(root->handle()) != root)
		return 2;
	child->detach();
	if (root->firstChild)
		return 3;

	int promoted = 0;
	if (!child->Promote([&](win::VirtualWnd&, Wnd*) noexcept -> Wnd*
		{ ++promoted; return reinterpret_cast<Wnd*>(static_cast<ULONG_PTR>(0x1000)); }))
		return 4;
	if (child->handle() != reinterpret_cast<Wnd*>(static_cast<ULONG_PTR>(0x1000)))
		return 5;
	if (!child->Demote(false, [&](Wnd*, win::VirtualWnd&, bool) noexcept { --promoted; return true; }) || promoted != 0)
		return 6;

	Handler handler;
	const auto handled = handler.Dispatch({ nullptr, 1, 0, 0 });
	if (!handled.handled || handled.value != 17)
		return 7;

	std::array<Wnd*, 4> path{};
	std::array<UINT, 4> phases{};
	std::size_t phaseCount = 0;
	const auto routed = win::route(root->handle(), 9, 0, 0, path.data(), path.size(),
		[](Wnd*) noexcept -> Wnd* { return nullptr; },
		[&](const win::RouteNode& node) noexcept
		{
			phases[phaseCount++] = static_cast<UINT>(node.phase);
			return win::RouteResult{ 0, true, false };
		});
	if (!routed.handled || phaseCount != 2 || phases[0] != 0 || phases[1] != 1)
		return 8;
	return 0;
}
