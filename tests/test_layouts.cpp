#include <cw32.h>

namespace
{
	class TestVirtual : public cw32::VirtualWndImpl<>
	{
	public:
		cw32::SIZE intrinsic{};
		int sizeMessages = 0;
		cw32::SIZE lastSize{};

		void OnGetMinMaxInfo(cw32::MINMAXINFO& info) noexcept
		{
			info.minTrackSize = { intrinsic.cx, intrinsic.cy };
		}
		cw32::MsgResult OnSize(cw32::Wnd*, cw32::UINT, cw32::INT width, cw32::INT height) noexcept
		{
			++sizeMessages;
			lastSize = { width, height };
			return cw32::MsgResult::Handled();
		}
	};

	class NativeLayoutWnd : public cw32::WndImpl<> {};

	cw32::Wnd* Handle(TestVirtual& window) noexcept
		{ return static_cast<cw32::Wnd*>(window); }

	cw32::RECT Bounds(cw32::Wnd* handle) noexcept
	{
		cw32::RECT rect{};
		(void)reinterpret_cast<cw32::IWnd*>(handle)->GetRect(&rect);
		return rect;
	}

	bool IsRect(cw32::Wnd* handle, cw32::INT left, cw32::INT top, cw32::INT right, cw32::INT bottom) noexcept
	{
		const cw32::RECT rect = Bounds(handle);
		return rect.left == left && rect.top == top && rect.right == right && rect.bottom == bottom;
	}
}

int main()
{
	// 1. GridLayout: Px, Auto, Star and automatic horizontal/vertical/2D spans.
	{
		TestVirtual header, side, left, panel;
		header.intrinsic = { 50, 25 };
		side.intrinsic = { 35, 25 };
		left.intrinsic = { 40, 70 };
		panel.intrinsic = { 90, 50 };
		cw32::Wnd* cells[3][3] = {
			{ Handle(header), Handle(header), Handle(side) },
			{ Handle(left), Handle(panel), Handle(panel) },
			{ Handle(left), Handle(panel), Handle(panel) }
		};
		const cw32::GridTrack rows[] = { cw32::GridTrack::Px(30), cw32::GridTrack::Auto(), cw32::GridTrack::Star(1.0f) };
		const cw32::GridTrack cols[] = { cw32::GridTrack::Px(60), cw32::GridTrack::Auto(), cw32::GridTrack::Star(1.0f) };
		const cw32::LayoutOptions options{ 4, 5, 10 };
		cw32::GridLayout::Apply(rows, cols, cells, 300, 220, options);
		if (!IsRect(Handle(header), 10, 10, 165, 40)) return 1;
		if (!IsRect(Handle(side), 170, 10, 290, 40)) return 2;
		if (!IsRect(Handle(left), 10, 44, 70, 210)) return 3;
		if (!IsRect(Handle(panel), 75, 44, 290, 210)) return 4;
		if (header.sizeMessages != 1 || panel.sizeMessages != 1 ||
			panel.lastSize.cx != 215 || panel.lastSize.cy != 166)
			return 5;
	}

	// 2. VStackLayout and HStackLayout: primary tracks, cross-axis stretch, gaps.
	{
		TestVirtual top, middle, bottom;
		middle.intrinsic = { 50, 40 };
		const cw32::StackItem items[] = {
			{ Handle(top), cw32::GridTrack::Px(30) },
			{ Handle(middle), cw32::GridTrack::Auto() },
			{ Handle(bottom), cw32::GridTrack::Star(1.0f) }
		};
		const cw32::LayoutOptions options{ 4, 0, 5 };
		cw32::VStackLayout::Apply(items, 150, 200, options);
		if (!IsRect(Handle(top), 5, 5, 145, 35)) return 6;
		if (!IsRect(Handle(middle), 5, 39, 145, 79)) return 7;
		if (!IsRect(Handle(bottom), 5, 83, 145, 195)) return 8;
	}

	{
		TestVirtual first, second, third;
		second.intrinsic = { 60, 30 };
		const cw32::StackItem items[] = {
			{ Handle(first), cw32::GridTrack::Px(40) },
			{ Handle(second), cw32::GridTrack::Auto() },
			{ Handle(third), cw32::GridTrack::Star(1.0f) }
		};
		const cw32::LayoutOptions options{ 0, 6, 5 };
		cw32::HStackLayout::Apply(items, 200, 100, options);
		if (!IsRect(Handle(first), 5, 5, 45, 95)) return 9;
		if (!IsRect(Handle(second), 51, 5, 111, 95)) return 10;
		if (!IsRect(Handle(third), 117, 5, 195, 95)) return 11;
	}

	// 3. DockLayout: top intrinsic toolbar, bottom status, left sidebar, fill editor.
	{
		TestVirtual toolbar, status, sidebar, editor;
		toolbar.intrinsic = { 120, 24 };
		const cw32::DockItem items[] = {
			{ Handle(toolbar), cw32::DockEdge::Top, 0 },
			{ Handle(status), cw32::DockEdge::Bottom, 18 },
			{ Handle(sidebar), cw32::DockEdge::Left, 50 },
			{ Handle(editor), cw32::DockEdge::Fill, 0 }
		};
		const cw32::LayoutOptions options{ 4, 6, 10 };
		cw32::DockLayout::Apply(items, 400, 300, options);
		if (!IsRect(Handle(toolbar), 10, 10, 390, 34)) return 12;
		if (!IsRect(Handle(status), 10, 272, 390, 290)) return 13;
		if (!IsRect(Handle(sidebar), 10, 38, 60, 268)) return 14;
		if (!IsRect(Handle(editor), 66, 38, 390, 268)) return 15;
	}

	// 4. WrapLayout: explicit widths wrap after exceeding the right content edge.
	{
		TestVirtual a, b, c, d;
		const cw32::WrapItem items[] = {
			{ Handle(a), 40, 20 },
			{ Handle(b), 40, 30 },
			{ Handle(c), 35, 10 },
			{ Handle(d), 20, 15 }
		};
		const cw32::LayoutOptions options{ 3, 4, 5 };
		cw32::WrapLayout::Apply(items, 100, 100, cw32::Orientation::Horizontal, options);
		if (!IsRect(Handle(a), 5, 5, 45, 25)) return 16;
		if (!IsRect(Handle(b), 49, 5, 89, 35)) return 17;
		if (!IsRect(Handle(c), 5, 38, 40, 48)) return 18;
		if (!IsRect(Handle(d), 44, 38, 64, 53)) return 19;
	}

	// 5. UniformGridLayout and CanvasLayout anchors.
	{
		TestVirtual cells[2][2];
		cw32::Wnd* handles[2][2] = {
			{ Handle(cells[0][0]), Handle(cells[0][1]) },
			{ Handle(cells[1][0]), Handle(cells[1][1]) }
		};
		const cw32::LayoutOptions options{ 6, 4, 2 };
		cw32::UniformGridLayout::Apply<2, 2>(handles, 204, 104, options);
		if (!IsRect(handles[0][0], 2, 2, 100, 49)) return 20;
		if (!IsRect(handles[0][1], 104, 2, 202, 49)) return 21;
		if (!IsRect(handles[1][0], 2, 55, 100, 102)) return 22;
		if (!IsRect(handles[1][1], 104, 55, 202, 102)) return 23;

		TestVirtual stretch, anchored, fixed;
		anchored.intrinsic = { 30, 12 };
		const cw32::CanvasPin pins[] = {
			{ Handle(stretch), 10, 20, 30, 10, 0, 0 },
			{ Handle(anchored), -1, -1, 5, 5, 0, 0 },
			{ Handle(fixed), 5, 5, -1, -1, 30, 10 }
		};
		cw32::CanvasLayout::Apply(pins, 200, 100);
		if (!IsRect(Handle(stretch), 10, 20, 170, 90)) return 24;
		if (!IsRect(Handle(anchored), 165, 83, 195, 95)) return 25;
		if (!IsRect(Handle(fixed), 5, 5, 35, 15)) return 26;
	}

	// 6. SplitContainer<2,2>: gap hit testing, drag mutation and collapse/restore.
	{
		TestVirtual c00, c01, c10, c11;
		cw32::SplitContainer<2, 2> split;
		split.Cell(0, 0) = Handle(c00);
		split.Cell(0, 1) = Handle(c01);
		split.Cell(1, 0) = Handle(c10);
		split.Cell(1, 1) = Handle(c11);
		split.ColTracks()[0] = cw32::GridTrack::Px(100);
		split.ColTracks()[1] = cw32::GridTrack::Px(100);
		split.RowTracks()[0] = cw32::GridTrack::Px(80);
		split.RowTracks()[1] = cw32::GridTrack::Px(80);
		split.Options() = { 6, 8, 0 };
		if (!split.OnSize(0, 208, 166)) return 27;
		if (split.ColPositions()[1] != 108 || split.RowPositions()[1] != 86) return 28;
		if (split.HitTest(104, 50) != cw32::IDC_SIZEWE) return 29;
		if (split.HitTest(50, 83) != cw32::IDC_SIZENS) return 30;
		if (split.HitTest(50, 50) != 0) return 31;

		if (!split.OnLButtonDown(0, 104, 50) || !split.IsDragging()) return 32;
		if (!split.OnMouseMove(0, 124, 50)) return 33;
		if (split.ColTrack(0).kind != cw32::GridTrack::Kind::Pixel || split.ColTrack(0).pixels != 120) return 34;
		if (split.ColTrack(1).kind != cw32::GridTrack::Kind::Pixel || split.ColTrack(1).pixels != 80) return 35;
		if (split.ColPositions()[1] != 128) return 36;
		if (!split.OnLButtonUp(0, 124, 50) || split.IsDragging()) return 37;

		if (!split.OnLButtonDblClk(0, 124, 50)) return 38;
		if (split.ColTrack(0).kind != cw32::GridTrack::Kind::Pixel || split.ColTrack(0).pixels != 0) return 39;
		if (split.ColPositions()[1] != 8) return 40;
		if (!split.OnLButtonDblClk(0, 4, 50)) return 41;
		if (split.ColTrack(0).kind != cw32::GridTrack::Kind::Pixel || split.ColTrack(0).pixels != 120) return 42;
		if (split.ColPositions()[1] != 128) return 43;

		if (!split.OnLButtonDown(0, 50, 83)) return 44;
		if (!split.OnMouseMove(0, 50, 93)) return 45;
		if (split.RowTrack(0).pixels != 90 || split.RowTrack(1).pixels != 70) return 46;
		if (!split.OnLButtonUp(0, 50, 93)) return 47;
		if (!split.OnLButtonDblClk(0, 50, 93)) return 48;
		if (split.RowTrack(0).pixels != 0) return 49;
		if (!split.OnLButtonDblClk(0, 50, 3)) return 50;
		if (split.RowTrack(0).pixels != 90) return 51;
	}

	// 7. Vertical wrapping and std::array grid cell storage.
	{
		TestVirtual a, b, c;
		const cw32::WrapItem items[] = {
			{ Handle(a), 10, 30 },
			{ Handle(b), 20, 20 },
			{ Handle(c), 15, 25 }
		};
		const cw32::LayoutOptions options{ 2, 4, 5 };
		cw32::WrapLayout::Apply(items, 120, 70, cw32::Orientation::Vertical, options);
		if (!IsRect(Handle(a), 5, 5, 15, 35)) return 52;
		if (!IsRect(Handle(b), 5, 37, 25, 57)) return 53;
		if (!IsRect(Handle(c), 29, 5, 44, 30)) return 54;

		TestVirtual g00, g01, g10, g11;
		std::array<std::array<cw32::Wnd*, 2>, 2> cells{};
		cells[0][0] = Handle(g00);
		cells[0][1] = Handle(g01);
		cells[1][0] = Handle(g10);
		cells[1][1] = Handle(g11);
		const cw32::GridTrack rows[] = { cw32::GridTrack::Px(20), cw32::GridTrack::Px(20) };
		const cw32::GridTrack cols[] = { cw32::GridTrack::Px(50), cw32::GridTrack::Px(50) };
		cw32::GridLayout::Apply(rows, cols, cells, 100, 40);
		if (!IsRect(Handle(g01), 50, 0, 100, 20)) return 55;
		if (!IsRect(Handle(g11), 50, 20, 100, 40)) return 56;
	}

	// 8. Real child HWND placement commits through a single DeferBatch.
	{
		NativeLayoutWnd host, child;
		cw32::CreateParams hostParams{};
		hostParams.style = cw32::ws_popup;
		hostParams.width = 220;
		hostParams.height = 120;
		auto* hostHandle = host.Create(hostParams);
		if (!hostHandle) return 57;
		cw32::CreateParams childParams{};
		childParams.parent = hostHandle;
		childParams.style = cw32::ws_child;
		childParams.width = 10;
		childParams.height = 10;
		auto* childHandle = child.Create(childParams);
		if (!childHandle) { hostHandle->Destroy(); return 58; }
		const cw32::StackItem items[] = { { childHandle, cw32::GridTrack::Px(30) } };
		const cw32::LayoutOptions options{ 0, 0, 5 };
		cw32::VStackLayout::Apply(items, 200, 100, options);
		cw32::RECT windowRect{};
		if (!childHandle->GetRect(&windowRect) ||
			windowRect.right - windowRect.left != 190 || windowRect.bottom - windowRect.top != 30)
		{
			childHandle->Destroy();
			hostHandle->Destroy();
			return 59;
		}
		cw32::POINT point{ windowRect.left, windowRect.top };
		if (!hostHandle->ScreenToClient(&point) || point.x != 5 || point.y != 5)
		{
			childHandle->Destroy();
			hostHandle->Destroy();
			return 60;
		}
		childHandle->Destroy();
		hostHandle->Destroy();
	}

	return 0;
}
