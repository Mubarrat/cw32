#include <cw32.h>

#include <cstdint>
#include <type_traits>

namespace
{
	using TestMessages = decltype(cw32::DefaultMessages{} + cw32::MessageList<cw32::WM_APP + 1>{});
	class TestWnd : public cw32::WndImpl<TestMessages>
	{
	public:
		int paints = 0;
		int sizes = 0;
		int custom = 0;
		cw32::MsgResult OnPaint(cw32::Wnd*) noexcept
			{ ++paints; return cw32::MsgResult::Handled(17); }
		cw32::MsgResult OnSize(cw32::Wnd*, cw32::UINT, cw32::INT width, cw32::INT height) noexcept
			{ sizes += width + height; return cw32::MsgResult::Handled(); }
		template<cw32::UINT Id>
			requires (Id == cw32::WM_APP + 1)
		cw32::MsgResult On(cw32::Wnd*, cw32::WPARAM wp, cw32::LPARAM lp) noexcept
			{ ++custom; return cw32::MsgResult::Handled(static_cast<cw32::LRESULT>(wp + lp)); }
	};

	class SubTestWnd : public TestWnd {};

	class ParentWnd : public cw32::WndImpl<>
	{
	public:
		using ChildCommandRoutes = cw32::ChildCommandRoutes<cw32::ChildCommandRoute<101, cw32::BN_CLICKED>>;
		using ChildCodes = cw32::MessageList<cw32::BN_CLICKED>;
		int exact = 0;
		int wildcard = 0;
		void OnChild(cw32::Wnd*) noexcept { ++exact; }
		template<cw32::UINT Id, cw32::UINT Code>
		void OnChild(cw32::Wnd*) noexcept
			{ if constexpr (Id == 101 && Code == cw32::BN_CLICKED) ++exact; }
		template<cw32::UINT Code>
		void OnChild(cw32::Wnd*) noexcept
			{ if constexpr (Code == cw32::BN_CLICKED) ++wildcard; }
	};

	class ButtonWnd : public cw32::RedirectWndImpl<cw32::u16<"BUTTON">> {};

	class VirtualTestWnd : public cw32::VirtualWndImpl<>
	{
	public:
		int paints = 0;
		cw32::MsgResult OnPaint(cw32::Wnd*) noexcept
			{ ++paints; return cw32::MsgResult::Handled(23); }
	};
}

static_assert(std::is_standard_layout_v<cw32::MsgResult>);
static_assert(sizeof(cw32::WNDCLASSEXW) == (sizeof(void*) == 8 ? 80 : 48));
static_assert(sizeof(cw32::MINMAXINFO) == 40);
static_assert(std::is_same_v<decltype(cw32::MessageList<1, 2>{} + cw32::MessageList<3>{}),
	cw32::MessageList<1, 2, 3>>);

int main()
{
	cw32::CreateParams params{};
	params.width = 120;
	params.height = 80;
	TestWnd window;
	auto* handle = window.Create(params);
	if (!handle || handle->As<TestWnd>() != &window || handle->As<SubTestWnd>() != nullptr ||
		TestWnd::ClassAtom<TestWnd>() == 0)
		return 1;
	if (handle->SendMessageW(cw32::WM_PAINT, 0, 0) != 17 || window.paints != 1)
		return 2;
	const auto packedSize = static_cast<cw32::LPARAM>((20u << 16) | 30u);
	handle->SendMessageW(cw32::WM_SIZE, 0, packedSize);
	if (window.sizes != 50)
		return 3;
	if (handle->SendMessageW(cw32::WM_APP + 1, 5, 7) != 12 || window.custom != 1)
		return 4;
	if (reinterpret_cast<cw32::IWnd*>(handle)->As<TestWnd>() != &window)
		return 5;

	SubTestWnd subclass;
	auto* subHandle = subclass.Create(params);
	if (!subHandle || subHandle->As<SubTestWnd>() != &subclass ||
		SubTestWnd::ClassAtom<SubTestWnd>() == 0 ||
		SubTestWnd::ClassAtom<SubTestWnd>() == TestWnd::ClassAtom<TestWnd>())
		return 6;

	ParentWnd parent;
	if (!parent.Create(params)) return 7;
	parent.Handle()->SendMessageW(cw32::WM_COMMAND,
		static_cast<cw32::WPARAM>((cw32::BN_CLICKED << 16) | 101), 0);
	parent.Handle()->SendMessageW(cw32::WM_COMMAND,
		static_cast<cw32::WPARAM>((cw32::BN_CLICKED << 16) | 202), 0);
	if (parent.exact != 1 || parent.wildcard != 1)
		return 8;

	ButtonWnd button;
	params.parent = parent.Handle();
	params.style = 0x40000000u;
	auto* buttonHandle = button.Create(params);
	cw32::WCHAR className[128]{};
	if (!buttonHandle || buttonHandle->As<ButtonWnd>() != &button ||
		buttonHandle->GetClassName(className, 128) <= 0)
		return 9;
	if ((buttonHandle->SendMessageW(0x0087u, 0, 0) & 0x2000u) == 0) // WM_GETDLGCODE / DLGC_BUTTON
		return 14;

	VirtualTestWnd virtualWindow;
	cw32::IWnd& virtualHandle = virtualWindow;
	if (!virtualHandle.IsVirtual() || virtualHandle.As<VirtualTestWnd>() != &virtualWindow ||
		virtualHandle.As<TestWnd>() != nullptr ||
		virtualHandle.SendMessageW(cw32::WM_PAINT, 0, 0) != 23 || virtualWindow.paints != 1)
		return 10;

	buttonHandle->Destroy();
	if (button.Handle() != nullptr) return 11;
	parent.Handle()->Destroy();
	subHandle->Destroy();
	if (subclass.Handle() != nullptr) return 12;
	handle->Destroy();
	if (window.Handle() != nullptr) return 13;
	return 0;
}
