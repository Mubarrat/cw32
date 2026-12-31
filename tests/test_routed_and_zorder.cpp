#include <cw32.h>

namespace
{
	class RoutedRoot : public cw32::WndImpl<>
	{
	public:
		int previews = 0;
		int bubbles = 0;
		bool OnPreviewKeyDown(cw32::UINT key, cw32::LPARAM) noexcept
			{ ++previews; return key == 0x1bu; }
		bool OnKeyDown(cw32::UINT key, cw32::LPARAM) noexcept
			{ if (key == 0x74u) { ++bubbles; return true; } return false; }
	};

	class RoutedIntermediate : public cw32::VirtualWndImpl<>
	{
	public:
		int keys = 0;
		bool OnKeyDown(cw32::UINT, cw32::LPARAM) noexcept { ++keys; return false; }
	};

	class RoutedChild : public cw32::VirtualWndImpl<>
	{
	public:
		int keys = 0;
		bool OnKeyDown(cw32::UINT, cw32::LPARAM) noexcept { ++keys; return false; }
	};

	class ForegroundBadge : public cw32::VirtualWndImpl<>
	{
	public:
		int clicks = 0;
		bool OnLButtonDown(cw32::UINT, cw32::INT, cw32::INT) noexcept { ++clicks; return true; }
	};
}

int main()
{
	cw32::CreateParams params{};
	params.width = 120;
	params.height = 80;
	RoutedRoot root;
	auto* rootHandle = root.Create(params);
	if (!rootHandle) return 1;
	RoutedIntermediate intermediate;
	RoutedChild child;
	auto* intermediateHandle = static_cast<cw32::Wnd*>(intermediate);
	auto* childHandle = static_cast<cw32::Wnd*>(child);
	reinterpret_cast<cw32::IWnd*>(intermediateHandle)->SetParent(rootHandle);
	reinterpret_cast<cw32::IWnd*>(childHandle)->SetParent(intermediateHandle);

	auto escape = cw32::RouteInputEvent(rootHandle, childHandle, cw32::WM_KEYDOWN, 0x1b, 0);
	if (!escape.handled || root.previews != 1 || child.keys != 0 || intermediate.keys != 0)
		return 2;
	auto f5 = cw32::RouteInputEvent(rootHandle, childHandle, cw32::WM_KEYDOWN, 0x74, 0);
	if (!f5.handled || root.bubbles != 1 || child.keys != 1 || intermediate.keys != 1)
		return 3;

	auto* nativeChild = cw32::Wnd::Create(0, L"STATIC", nullptr,
		cw32::ws_child | cw32::ws_visible, 0, 0, 200, 200, rootHandle, nullptr,
		reinterpret_cast<cw32::Instance*>(&::__ImageBase), nullptr);
	if (!nativeChild) return 4;
	ForegroundBadge badge;
	auto* badgeHandle = static_cast<cw32::Wnd*>(badge);
	auto* badgeNode = reinterpret_cast<cw32::IWnd*>(badgeHandle)->AsVirtual();
	badgeNode->bounds = { 10, 10, 60, 40 };
	badgeNode->style = cw32::ws_visible;
	reinterpret_cast<cw32::IWnd*>(badgeHandle)->SetParent(rootHandle);
	if (!root.ZOrder().RegisterNativeChild(nativeChild) || !root.ZOrder().RegisterVirtualSibling(*badgeNode))
		return 5;
	if (cw32::HitTestForegroundVWnd(badgeNode, 25, 25) != badgeNode ||
		root.ZOrder().HitTest(25, 25) != badgeNode || root.ZOrder().HitTest(100, 100) != nullptr)
		return 6;

	(void)nativeChild->SendMessageW(cw32::WM_LBUTTONDOWN, 0,
		static_cast<cw32::LPARAM>(25u | (25u << 16)));
	if (badge.clicks != 1) return 7;
	cw32::RECT dirty{};
	const cw32::RECT badgeDirty{ 0, 0, 10, 10 };
	if (!reinterpret_cast<cw32::IWnd*>(badgeHandle)->InvalidateRect(&badgeDirty) ||
		!root.ZOrder().TakeForegroundDirty(&dirty) || dirty.left != 10 || dirty.top != 10 ||
		dirty.right != 20 || dirty.bottom != 20)
		return 8;
	if (badgeNode->promotedHwnd) return 9;
	cw32::UINT childWindowCount = 0;
	for (auto* childWindow = rootHandle->GetRelated(5); childWindow; childWindow = childWindow->GetRelated(2))
		++childWindowCount;
	if (childWindowCount != 1) return 10;

	nativeChild->Destroy();
	rootHandle->Destroy();
	return 0;
}
