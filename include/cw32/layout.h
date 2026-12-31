#pragma once

#include "msg_traits.h"
#include "wnd.h"
#include "virtual_wnd.h"

namespace cw32
{
	struct DeferWindowPosHandle;
	using HDWP = DeferWindowPosHandle*;

	CW32_IMPORT(DeferWindowPosHandle*, BeginDeferWindowPos, BeginDeferWindowPos, 4, (INT windowCount));
	CW32_IMPORT(DeferWindowPosHandle*, DeferWindowPos, DeferWindowPos, 32,
		(DeferWindowPosHandle* info, Wnd* window, Wnd* insertAfter, INT x, INT y, INT width, INT height, UINT flags));
	CW32_IMPORT(BOOL, EndDeferWindowPos, EndDeferWindowPos, 4, (DeferWindowPosHandle* info));

	inline constexpr UINT SWP_NOZORDER = 0x0004u;
	inline constexpr UINT SWP_NOACTIVATE = 0x0010u;
	inline constexpr UINT SWP_NOCOPYBITS = 0x0100u;

	namespace detail
	{
		[[nodiscard]] inline LPARAM PackLayoutSize(INT width, INT height) noexcept
		{
			const UINT w = static_cast<UINT>(static_cast<WORD>(width));
			const UINT h = static_cast<UINT>(static_cast<WORD>(height));
			return static_cast<LPARAM>(static_cast<ULONG_PTR>(w | (h << 16)));
		}

		[[nodiscard]] inline bool SameRect(const RECT& left, const RECT& right) noexcept
		{
			return left.left == right.left && left.top == right.top &&
				left.right == right.right && left.bottom == right.bottom;
		}
	}

	[[nodiscard]] inline SIZE QueryIntrinsicSize(Wnd* wnd) noexcept
	{
		if (!wnd) return { 0, 0 };
		auto* view = reinterpret_cast<IWnd*>(wnd);
		MINMAXINFO info{};
		(void)view->SendMessageW(WM_GETMINMAXINFO, 0, static_cast<LPARAM>(reinterpret_cast<ULONG_PTR>(&info)));
		if (info.minTrackSize.x > 0 || info.minTrackSize.y > 0)
			return { info.minTrackSize.x, info.minTrackSize.y };
		RECT rect{};
		if (view->GetRect(&rect))
			return { rect.right - rect.left, rect.bottom - rect.top };
		return { 0, 0 };
	}

	class DeferBatch
	{
		DeferWindowPosHandle* m_hdwp_{};
		INT m_expected_{};

		void EnsureBatch() noexcept
		{
			if (m_hdwp_) return;
			m_hdwp_ = BeginDeferWindowPos(m_expected_ > 0 ? m_expected_ : 1);
		}

	public:
		explicit DeferBatch(INT expectedRealHwndCount) noexcept
			: m_expected_(expectedRealHwndCount) {}
		DeferBatch(const DeferBatch&) = delete;
		DeferBatch& operator=(const DeferBatch&) = delete;
		DeferBatch(DeferBatch&&) = delete;
		DeferBatch& operator=(DeferBatch&&) = delete;

		~DeferBatch() noexcept
		{
			if (!m_hdwp_) return;
			(void)EndDeferWindowPos(m_hdwp_);
			m_hdwp_ = nullptr;
		}

		void Place(Wnd* wnd, INT x, INT y, INT width, INT height) noexcept
		{
			if (!wnd) return;
			if (width < 0) width = 0;
			if (height < 0) height = 0;
			auto* view = reinterpret_cast<IWnd*>(wnd);
			if (view->IsVirtual())
			{
				auto* vw = view->AsVirtual();
				if (vw && !vw->promotedHwnd)
				{
					const RECT oldBounds = vw->bounds;
					const INT oldWidth = oldBounds.right - oldBounds.left;
					const INT oldHeight = oldBounds.bottom - oldBounds.top;
					const RECT newBounds{ x, y, x + width, y + height };
					const bool changed = !detail::SameRect(oldBounds, newBounds);
					if (changed)
					{
						vw->bounds = newBounds;
						if (vw->hostHwnd)
						{
							auto* host = reinterpret_cast<IWnd*>(vw->hostHwnd);
							(void)host->InvalidateRect(&oldBounds, 0);
							(void)host->InvalidateRect(&newBounds, 0);
						}
					}
					if (oldWidth != width || oldHeight != height)
						(void)view->SendMessageW(WM_SIZE, 0, detail::PackLayoutSize(width, height));
					return;
				}
				wnd = vw ? vw->promotedHwnd : nullptr;
				if (!wnd) return;
			}
			EnsureBatch();
			if (!m_hdwp_) return;
			m_hdwp_ = DeferWindowPos(m_hdwp_, wnd, nullptr, x, y, width, height,
				SWP_NOZORDER | SWP_NOACTIVATE);
		}
	};
}
