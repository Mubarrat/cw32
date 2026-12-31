#pragma once

#include "../user32/wnd.h"

namespace cw32
{
	struct VirtualWnd;

	// A tagged, zero-state view. The reference itself carries the tagged
	// pseudohandle in `this`; no IWnd object is constructed at that address.
	struct IWnd
	{
		IWnd() = delete;
		IWnd(const IWnd&) = delete;
		IWnd& operator=(const IWnd&) = delete;

		[[nodiscard]] bool IsVirtual() const noexcept
		{
			return (reinterpret_cast<ULONG_PTR>(this) & 1u) != 0;
		}

		[[nodiscard]] VirtualWnd* AsVirtual() noexcept;
		[[nodiscard]] const VirtualWnd* AsVirtual() const noexcept;
		[[nodiscard]] Wnd* AsHwnd() noexcept;
		template<class Derived> [[nodiscard]] Derived* As() noexcept;
		template<class Derived> [[nodiscard]] const Derived* As() const noexcept;

		BOOL Show(INT command) noexcept;
		BOOL InvalidateRect(const RECT* rect = nullptr, BOOL erase = 0) noexcept;
		BOOL GetClientRect(RECT* rect) noexcept;
		BOOL GetRect(RECT* rect) noexcept;
		Wnd* GetParent() noexcept;
		Wnd* SetParent(Wnd* parent) noexcept;
		LRESULT SendMessageW(UINT message, WPARAM wParam = 0, LPARAM lParam = 0) noexcept;
		BOOL PostMessageW(UINT message, WPARAM wParam = 0, LPARAM lParam = 0) noexcept;
		DeviceContext* BeginPaint(PAINTSTRUCT* paint) noexcept;
		BOOL EndPaint(const PAINTSTRUCT* paint) noexcept;
		DeviceContext* GetDC() noexcept;
		INT ReleaseDC(DeviceContext* dc) noexcept;
	};

	static_assert(sizeof(IWnd) == 1);
	static_assert(alignof(IWnd) == 1);

}

#include "virtual_wnd.h"
