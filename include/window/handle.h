#pragma once

#include "../types.h"

namespace cw32::window
{
	inline constexpr ULONG_PTR virtual_window_tag = 1;

	[[nodiscard]] constexpr bool is_virtual(const Wnd* value) noexcept
	{
		return (reinterpret_cast<ULONG_PTR>(value) & virtual_window_tag) != 0;
	}

	[[nodiscard]] constexpr Wnd* tag_virtual(void* value) noexcept
	{
		return reinterpret_cast<Wnd*>(reinterpret_cast<ULONG_PTR>(value) | virtual_window_tag);
	}

	[[nodiscard]] constexpr void* untag_virtual(const Wnd* value) noexcept
	{
		return reinterpret_cast<void*>(reinterpret_cast<ULONG_PTR>(value) & ~virtual_window_tag);
	}

	[[nodiscard]] constexpr Wnd* as_real(void* nativeWindow) noexcept
	{
		return reinterpret_cast<Wnd*>(nativeWindow);
	}

	[[nodiscard]] constexpr const void* as_native(const Wnd* value) noexcept
	{
		return reinterpret_cast<const void*>(value);
	}

	static_assert(alignof(std::max_align_t) >= 2);
}
