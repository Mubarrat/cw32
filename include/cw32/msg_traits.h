#pragma once

#include "../types.h"

#include <concepts>
#include <type_traits>
#include <utility>

namespace cw32
{
	struct MsgResult
	{
		LRESULT value = 0;
		bool handled = false;
		[[nodiscard]] static constexpr MsgResult Handled(LRESULT value = 0) noexcept { return { value, true }; }
		[[nodiscard]] static constexpr MsgResult Unhandled() noexcept { return {}; }
	};
	static_assert(std::is_trivially_copyable_v<MsgResult> && std::is_standard_layout_v<MsgResult>);

	template<UINT... Ids>
	struct MessageList {};

	template<UINT... Left, UINT... Right>
	[[nodiscard]] consteval auto operator+(MessageList<Left...>, MessageList<Right...>) noexcept
		-> MessageList<Left..., Right...> { return {}; }

	inline constexpr UINT WM_CREATE = 0x0001;
	inline constexpr UINT WM_DESTROY = 0x0002;
	inline constexpr UINT WM_MOVE = 0x0003;
	inline constexpr UINT WM_SIZE = 0x0005;
	inline constexpr UINT WM_SETTEXT = 0x000c;
	inline constexpr UINT WM_GETTEXT = 0x000d;
	inline constexpr UINT WM_GETTEXTLENGTH = 0x000e;
	inline constexpr UINT WM_SETFOCUS = 0x0007;
	inline constexpr UINT WM_KILLFOCUS = 0x0008;
	inline constexpr UINT WM_PAINT = 0x000f;
	inline constexpr UINT WM_CLOSE = 0x0010;
	inline constexpr UINT WM_ERASEBKGND = 0x0014;
	inline constexpr UINT WM_SETTINGCHANGE = 0x001a;
	inline constexpr UINT WM_SETCURSOR = 0x0020;
	inline constexpr UINT WM_NCHITTEST = 0x0084;
	inline constexpr UINT WM_GETMINMAXINFO = 0x0024;
	inline constexpr UINT WM_NCCREATE = 0x0081;
	inline constexpr UINT WM_NCDESTROY = 0x0082;
	inline constexpr UINT WM_NCCALCSIZE = 0x0083;
	inline constexpr UINT WM_NOTIFY = 0x004e;
	inline constexpr UINT WM_COMMAND = 0x0111;
	inline constexpr UINT WM_TIMER = 0x0113;
	inline constexpr UINT WM_HSCROLL = 0x0114;
	inline constexpr UINT WM_VSCROLL = 0x0115;
	inline constexpr UINT WM_KEYDOWN = 0x0100;
	inline constexpr UINT WM_KEYUP = 0x0101;
	inline constexpr UINT WM_CHAR = 0x0102;
	inline constexpr UINT WM_MOUSEMOVE = 0x0200;
	inline constexpr UINT WM_LBUTTONDOWN = 0x0201;
	inline constexpr UINT WM_LBUTTONUP = 0x0202;
	inline constexpr UINT WM_LBUTTONDBLCLK = 0x0203;
	inline constexpr UINT WM_RBUTTONDOWN = 0x0204;
	inline constexpr UINT WM_RBUTTONUP = 0x0205;
	inline constexpr UINT WM_MOUSEWHEEL = 0x020a;
	inline constexpr UINT WM_DPICHANGED = 0x02e0;
	inline constexpr UINT EN_CHANGE = 0x0300;
	inline constexpr UINT EN_UPDATE = 0x0400;
	inline constexpr UINT CBN_SELCHANGE = 1;
	inline constexpr UINT CBN_EDITCHANGE = 5;
	inline constexpr UINT BM_GETCHECK = 0x00f0;
	inline constexpr UINT BM_SETCHECK = 0x00f1;
	inline constexpr UINT BST_UNCHECKED = 0;
	inline constexpr UINT BST_CHECKED = 1;
	inline constexpr INT SB_HORZ = 0;
	inline constexpr INT SB_VERT = 1;
	inline constexpr UINT SIF_RANGE = 0x0001;
	inline constexpr UINT SIF_PAGE = 0x0002;
	inline constexpr UINT SIF_POS = 0x0004;
	inline constexpr UINT SIF_ALL = SIF_RANGE | SIF_PAGE | SIF_POS;
	inline constexpr INT SW_HIDE = 0;
	inline constexpr INT SW_SHOW = 5;
	inline constexpr UINT WM_APP = 0x8000;
	inline constexpr UINT BN_CLICKED = 0;

	[[nodiscard]] constexpr UINT LOWORD(ULONG_PTR value) noexcept { return static_cast<UINT>(value & 0xffffu); }
	[[nodiscard]] constexpr UINT HIWORD(ULONG_PTR value) noexcept { return static_cast<UINT>((value >> 16) & 0xffffu); }
	[[nodiscard]] constexpr INT GET_WHEEL_DELTA_WPARAM(WPARAM value) noexcept { return static_cast<SHORT>(HIWORD(value)); }
	[[nodiscard]] constexpr INT GET_X_LPARAM(LPARAM value) noexcept { return static_cast<INT>(static_cast<SHORT>(value & 0xffff)); }
	[[nodiscard]] constexpr INT GET_Y_LPARAM(LPARAM value) noexcept { return static_cast<INT>(static_cast<SHORT>((static_cast<ULONG_PTR>(value) >> 16) & 0xffffu)); }

	using DefaultMessages = MessageList<
		WM_NCCREATE, WM_CREATE, WM_DESTROY, WM_NCDESTROY, WM_SIZE, WM_MOVE, WM_NCHITTEST,
		WM_PAINT, WM_ERASEBKGND, WM_GETMINMAXINFO, WM_NCCALCSIZE, WM_COMMAND,
		WM_NOTIFY, WM_KEYDOWN, WM_KEYUP, WM_CHAR, WM_MOUSEMOVE, WM_LBUTTONDOWN,
		WM_LBUTTONUP, WM_LBUTTONDBLCLK, WM_RBUTTONDOWN, WM_RBUTTONUP, WM_MOUSEWHEEL, WM_SETFOCUS,
		WM_KILLFOCUS, WM_TIMER, WM_SETCURSOR, WM_SETTINGCHANGE, WM_DPICHANGED, WM_CLOSE>;

	template<UINT Id, UINT Code>
	struct ChildCommandRoute
	{
		static constexpr UINT id = Id;
		static constexpr UINT code = Code;
	};

	// Windows delivers command IDs/codes at runtime. C++ cannot use those values
	// as template arguments, so exact OnChild<Id, Code> routes are enumerated in
	// Self::ChildCommandRoutes; ChildCodes lists the wildcard codes to probe.
	template<class... Routes>
	struct ChildCommandRoutes {};

	namespace detail
	{
		template<class F>
		[[nodiscard]] MsgResult invoke_handler(F&& function) noexcept
		{
			try
			{
				if constexpr (std::is_void_v<std::invoke_result_t<F>>)
				{
					std::forward<F>(function)();
					return MsgResult::Handled();
				}
				else
			{
					auto result = std::forward<F>(function)();
					if constexpr (std::same_as<std::remove_cvref_t<decltype(result)>, bool>)
						return result ? MsgResult::Handled() : MsgResult::Unhandled();
					else if constexpr (std::same_as<std::remove_cvref_t<decltype(result)>, MsgResult>)
						return result;
					else
						return MsgResult::Handled(static_cast<LRESULT>(result));
				}
			}
			catch (...) { return MsgResult::Unhandled(); }
		}

		template<class F>
		[[nodiscard]] MsgResult invoke_preview_handler(F&& function) noexcept
		{
			try
			{
				if constexpr (std::is_void_v<std::invoke_result_t<F>>)
				{
					std::forward<F>(function)();
					return MsgResult::Handled();
				}
				else
			{
				auto result = std::forward<F>(function)();
				if constexpr (std::same_as<std::remove_cvref_t<decltype(result)>, bool>)
					return result ? MsgResult::Handled() : MsgResult::Unhandled();
				else if constexpr (std::same_as<std::remove_cvref_t<decltype(result)>, MsgResult>)
					return result;
				else
					return MsgResult::Handled(static_cast<LRESULT>(result));
			}
			}
			catch (...) { return MsgResult::Unhandled(); }
		}

		template<class Self, class Routes>
		struct command_route_dispatch;

		template<class Self, class... Routes>
		struct command_route_dispatch<Self, ChildCommandRoutes<Routes...>>
		{
			static MsgResult Invoke(Self& self, UINT id, UINT code, Wnd* child) noexcept
			{
				MsgResult result = MsgResult::Unhandled();
				bool matched = false;
				(([&]
				{
					if (matched || id != Routes::id || code != Routes::code) return;
					matched = true;
					if constexpr (requires { self.template OnChild<Routes::id, Routes::code>(child); })
						result = invoke_handler([&]() -> decltype(auto) { return self.template OnChild<Routes::id, Routes::code>(child); });
					else if constexpr (requires { self.template OnChild<Routes::id, Routes::code>(); })
						result = invoke_handler([&]() -> decltype(auto) { return self.template OnChild<Routes::id, Routes::code>(); });
				}()), ...);
				return matched ? result : MsgResult::Unhandled();
			}
		};

		template<class Self, UINT... Codes>
		[[nodiscard]] MsgResult invoke_wildcard_child(Self& self, Wnd* child, UINT code, MessageList<Codes...>) noexcept
		{
			MsgResult result = MsgResult::Unhandled();
			bool matched = false;
			(([&]
			{
				if (matched || code != Codes) return;
				if constexpr (requires { self.template OnChild<Codes>(child); })
				{
					matched = true;
					result = invoke_handler([&]() -> decltype(auto) { return self.template OnChild<Codes>(child); });
				}
				else if constexpr (requires { self.template OnChild<Codes>(); })
				{
					matched = true;
					result = invoke_handler([&]() -> decltype(auto) { return self.template OnChild<Codes>(); });
				}
			}()), ...);
			return result;
		}
	}

	template<UINT Id>
	struct PreviewMsgTraits
	{
		template<class Self>
		static constexpr bool CanPreview =
			(Id == WM_KEYDOWN && (requires(Self& self, UINT vk, LPARAM lp) { self.OnPreviewKeyDown(vk, lp); } || requires(Self& self, Wnd* wnd, UINT vk, LPARAM lp) { self.OnPreviewKeyDown(wnd, vk, lp); })) ||
			(Id == WM_KEYUP && requires(Self& self, UINT vk, LPARAM lp) { self.OnPreviewKeyUp(vk, lp); }) ||
			(Id == WM_CHAR && requires(Self& self, WCHAR ch, LPARAM lp) { self.OnPreviewChar(ch, lp); }) ||
			(Id == WM_LBUTTONDOWN && requires(Self& self, UINT flags, INT x, INT y) { self.OnPreviewLButtonDown(flags, x, y); }) ||
			(Id == WM_LBUTTONUP && requires(Self& self, UINT flags, INT x, INT y) { self.OnPreviewLButtonUp(flags, x, y); }) ||
			(Id == WM_RBUTTONDOWN && requires(Self& self, UINT flags, INT x, INT y) { self.OnPreviewRButtonDown(flags, x, y); }) ||
			(Id == WM_RBUTTONUP && requires(Self& self, UINT flags, INT x, INT y) { self.OnPreviewRButtonUp(flags, x, y); }) ||
			(Id == WM_MOUSEMOVE && requires(Self& self, UINT flags, INT x, INT y) { self.OnPreviewMouseMove(flags, x, y); }) ||
			(Id == WM_MOUSEWHEEL && requires(Self& self, INT delta, UINT flags, INT x, INT y) { self.OnPreviewMouseWheel(delta, flags, x, y); }) ||
			requires(Self& self, Wnd* wnd, WPARAM wp, LPARAM lp) { self.template OnPreview<Id>(wnd, wp, lp); };

		template<class Self>
		[[nodiscard]] static MsgResult InvokePreview(Self& self, Wnd* wnd, WPARAM wp, LPARAM lp) noexcept
		{
			if constexpr (Id == WM_KEYDOWN && requires { self.OnPreviewKeyDown(wnd, static_cast<UINT>(wp), lp); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewKeyDown(wnd, static_cast<UINT>(wp), lp); });
			else if constexpr (Id == WM_KEYDOWN && requires { self.OnPreviewKeyDown(static_cast<UINT>(wp), lp); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewKeyDown(static_cast<UINT>(wp), lp); });
			else if constexpr (Id == WM_KEYUP && requires { self.OnPreviewKeyUp(static_cast<UINT>(wp), lp); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewKeyUp(static_cast<UINT>(wp), lp); });
			else if constexpr (Id == WM_CHAR && requires { self.OnPreviewChar(static_cast<WCHAR>(wp), lp); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewChar(static_cast<WCHAR>(wp), lp); });
			else if constexpr (Id == WM_LBUTTONDOWN && requires { self.OnPreviewLButtonDown(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewLButtonDown(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else if constexpr (Id == WM_LBUTTONUP && requires { self.OnPreviewLButtonUp(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewLButtonUp(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else if constexpr (Id == WM_RBUTTONDOWN && requires { self.OnPreviewRButtonDown(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewRButtonDown(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else if constexpr (Id == WM_RBUTTONUP && requires { self.OnPreviewRButtonUp(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewRButtonUp(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else if constexpr (Id == WM_MOUSEMOVE && requires { self.OnPreviewMouseMove(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewMouseMove(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else if constexpr (Id == WM_MOUSEWHEEL && requires { self.OnPreviewMouseWheel(GET_WHEEL_DELTA_WPARAM(wp), LOWORD(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.OnPreviewMouseWheel(GET_WHEEL_DELTA_WPARAM(wp), LOWORD(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else if constexpr (requires { self.template OnPreview<Id>(wnd, wp, lp); })
				return detail::invoke_preview_handler([&]() -> decltype(auto) { return self.template OnPreview<Id>(wnd, wp, lp); });
			else
				return MsgResult::Unhandled();
		}
	};

	template<UINT Id>
	struct MsgTraits : PreviewMsgTraits<Id>
	{
		template<class Self>
		static constexpr bool CanHandle = requires(Self& self, Wnd* wnd, WPARAM wp, LPARAM lp)
		{
			self.template On<Id>(wnd, wp, lp);
		};
		template<class Self>
		[[nodiscard]] static MsgResult Invoke(Self& self, Wnd* wnd, WPARAM wp, LPARAM lp) noexcept
		{
			if constexpr (CanHandle<Self>)
				return detail::invoke_handler([&]() -> decltype(auto) { return self.template On<Id>(wnd, wp, lp); });
			else
				return MsgResult::Unhandled();
		}
	};

	template<>
	struct MsgTraits<WM_PAINT> : PreviewMsgTraits<WM_PAINT>
	{
		template<class Self> static constexpr bool CanHandle = requires(Self& self, Wnd* wnd) { self.OnPaint(wnd); } || requires(Self& self) { self.OnPaint(); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd* wnd, WPARAM, LPARAM) noexcept
		{
			if constexpr (requires { self.OnPaint(wnd); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnPaint(wnd); });
			else if constexpr (requires { self.OnPaint(); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnPaint(); });
			else return MsgResult::Unhandled();
		}
	};

	template<>
	struct MsgTraits<WM_SIZE> : PreviewMsgTraits<WM_SIZE>
	{
		template<class Self> static constexpr bool CanHandle =
			requires(Self& self, Wnd* wnd, UINT code, INT width, INT height) { self.OnSize(wnd, code, width, height); } ||
			requires(Self& self, UINT code, INT width, INT height) { self.OnSize(code, width, height); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd* wnd, WPARAM wp, LPARAM lp) noexcept
		{
			if constexpr (requires { self.OnSize(wnd, static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_handler([&]() -> decltype(auto) { return self.OnSize(wnd, static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else if constexpr (requires { self.OnSize(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); })
				return detail::invoke_handler([&]() -> decltype(auto) { return self.OnSize(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else return MsgResult::Unhandled();
		}
	};

	template<>
	struct MsgTraits<WM_GETMINMAXINFO> : PreviewMsgTraits<WM_GETMINMAXINFO>
	{
		template<class Self> static constexpr bool CanHandle = requires(Self& self, MINMAXINFO& info) { self.OnGetMinMaxInfo(info); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM, LPARAM lp) noexcept
		{
			if constexpr (CanHandle<Self>) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnGetMinMaxInfo(*reinterpret_cast<MINMAXINFO*>(lp)); });
			else return MsgResult::Unhandled();
		}
	};

	template<>
	struct MsgTraits<WM_NCCALCSIZE> : PreviewMsgTraits<WM_NCCALCSIZE>
	{
		template<class Self> static constexpr bool CanHandle = requires(Self& self, BOOL valid, LPARAM data) { self.OnNcCalcSize(valid, data); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM wp, LPARAM lp) noexcept
		{
			if constexpr (CanHandle<Self>) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnNcCalcSize(static_cast<BOOL>(wp), lp); });
			else return MsgResult::Unhandled();
		}
	};

	template<UINT Id>
	struct KeyMsgTraits : PreviewMsgTraits<Id>
	{
		template<class Self> static constexpr bool CanHandle = Id == WM_CHAR
			? (requires(Self& self, WCHAR ch, LPARAM lp) { self.OnChar(ch, lp); })
			: (Id == WM_KEYDOWN ? requires(Self& self, UINT key, LPARAM lp) { self.OnKeyDown(key, lp); }
				: requires(Self& self, UINT key, LPARAM lp) { self.OnKeyUp(key, lp); });
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM wp, LPARAM lp) noexcept
		{
			if constexpr (Id == WM_CHAR)
			{
				if constexpr (requires { self.OnChar(static_cast<WCHAR>(wp), lp); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnChar(static_cast<WCHAR>(wp), lp); });
			}
			else if constexpr (Id == WM_KEYDOWN)
			{
				if constexpr (requires { self.OnKeyDown(static_cast<UINT>(wp), lp); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnKeyDown(static_cast<UINT>(wp), lp); });
			}
			else if constexpr (requires { self.OnKeyUp(static_cast<UINT>(wp), lp); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnKeyUp(static_cast<UINT>(wp), lp); });
			return MsgResult::Unhandled();
		}
	};
	template<> struct MsgTraits<WM_KEYDOWN> : KeyMsgTraits<WM_KEYDOWN> {};
	template<> struct MsgTraits<WM_KEYUP> : KeyMsgTraits<WM_KEYUP> {};
	template<> struct MsgTraits<WM_CHAR> : KeyMsgTraits<WM_CHAR> {};

	template<>
	struct MsgTraits<WM_MOUSEMOVE> : PreviewMsgTraits<WM_MOUSEMOVE>
	{
		template<class Self> static constexpr bool CanHandle = requires(Self& self, UINT keys, INT x, INT y) { self.OnMouseMove(keys, x, y); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM wp, LPARAM lp) noexcept
		{
			if constexpr (CanHandle<Self>) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnMouseMove(static_cast<UINT>(wp), GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else return MsgResult::Unhandled();
		}
	};
	template<>
	struct MsgTraits<WM_NCHITTEST> : PreviewMsgTraits<WM_NCHITTEST>
	{
		template<class Self> static constexpr bool CanHandle = requires(Self& self, INT x, INT y) { self.OnNcHitTest(x, y); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM, LPARAM lp) noexcept
		{
			if constexpr (CanHandle<Self>)
				return detail::invoke_handler([&]() -> decltype(auto) { return self.OnNcHitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); });
			else return MsgResult::Unhandled();
		}
	};

	template<UINT Id>
	struct ButtonMsgTraits : PreviewMsgTraits<Id>
	{
		template<class Self> static constexpr bool CanHandle = Id == WM_LBUTTONDOWN
			? requires(Self& self, UINT keys, INT x, INT y) { self.OnLButtonDown(keys, x, y); }
			: Id == WM_LBUTTONUP ? requires(Self& self, UINT keys, INT x, INT y) { self.OnLButtonUp(keys, x, y); }
			: Id == WM_LBUTTONDBLCLK ? requires(Self& self, UINT keys, INT x, INT y) { self.OnLButtonDblClk(keys, x, y); }
			: Id == WM_RBUTTONDOWN ? requires(Self& self, UINT keys, INT x, INT y) { self.OnRButtonDown(keys, x, y); }
			: requires(Self& self, UINT keys, INT x, INT y) { self.OnRButtonUp(keys, x, y); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM wp, LPARAM lp) noexcept
		{
			const auto keys = static_cast<UINT>(wp); const auto x = GET_X_LPARAM(lp); const auto y = GET_Y_LPARAM(lp);
			if constexpr (Id == WM_LBUTTONDOWN && requires { self.OnLButtonDown(keys, x, y); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnLButtonDown(keys, x, y); });
			else if constexpr (Id == WM_LBUTTONUP && requires { self.OnLButtonUp(keys, x, y); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnLButtonUp(keys, x, y); });
			else if constexpr (Id == WM_LBUTTONDBLCLK && requires { self.OnLButtonDblClk(keys, x, y); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnLButtonDblClk(keys, x, y); });
			else if constexpr (Id == WM_RBUTTONDOWN && requires { self.OnRButtonDown(keys, x, y); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnRButtonDown(keys, x, y); });
			else if constexpr (Id == WM_RBUTTONUP && requires { self.OnRButtonUp(keys, x, y); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnRButtonUp(keys, x, y); });
			else return MsgResult::Unhandled();
		}
	};
	template<> struct MsgTraits<WM_LBUTTONDOWN> : ButtonMsgTraits<WM_LBUTTONDOWN> {};
	template<> struct MsgTraits<WM_LBUTTONUP> : ButtonMsgTraits<WM_LBUTTONUP> {};
	template<> struct MsgTraits<WM_LBUTTONDBLCLK> : ButtonMsgTraits<WM_LBUTTONDBLCLK> {};
	template<> struct MsgTraits<WM_RBUTTONDOWN> : ButtonMsgTraits<WM_RBUTTONDOWN> {};
	template<> struct MsgTraits<WM_RBUTTONUP> : ButtonMsgTraits<WM_RBUTTONUP> {};

	template<>
	struct MsgTraits<WM_DESTROY> : PreviewMsgTraits<WM_DESTROY>
	{
		template<class Self> static constexpr bool CanHandle = requires(Self& self) { self.OnDestroy(); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM, LPARAM) noexcept
			{ if constexpr (CanHandle<Self>) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnDestroy(); }); else return MsgResult::Unhandled(); }
	};
	template<>
	struct MsgTraits<WM_NCDESTROY> : PreviewMsgTraits<WM_NCDESTROY>
	{
		template<class Self> static constexpr bool CanHandle = requires(Self& self) { self.OnNcDestroy(); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM, LPARAM) noexcept
			{ if constexpr (CanHandle<Self>) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnNcDestroy(); }); else return MsgResult::Unhandled(); }
	};

	template<>
	struct MsgTraits<WM_COMMAND> : PreviewMsgTraits<WM_COMMAND>
	{
		template<class Self> static constexpr bool CanHandle = requires { typename Self::ChildCommandRoutes; } || requires { typename Self::ChildCodes; } || requires(Self& self, UINT id, UINT code, Wnd* child) { self.OnCommand(id, code, child); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM wp, LPARAM lp) noexcept
		{
			const UINT id = LOWORD(wp), code = HIWORD(wp); auto* child = reinterpret_cast<Wnd*>(lp);
			if constexpr (requires { typename Self::ChildCommandRoutes; })
			{
				auto result = detail::command_route_dispatch<Self, typename Self::ChildCommandRoutes>::Invoke(self, id, code, child);
				if (result.handled) return result;
			}
			if constexpr (requires { typename Self::ChildCodes; })
			{
				auto result = detail::invoke_wildcard_child(self, child, code, typename Self::ChildCodes{});
				if (result.handled) return result;
			}
			if constexpr (requires { self.OnCommand(id, code, child); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnCommand(id, code, child); });
			else return MsgResult::Unhandled();
		}
	};
	template<>
	struct MsgTraits<WM_NOTIFY> : PreviewMsgTraits<WM_NOTIFY>
	{
		template<class Self> static constexpr bool CanHandle = requires { typename Self::ChildCommandRoutes; } || requires { typename Self::ChildCodes; } || requires(Self& self, UINT id, NMHDR* hdr) { self.OnNotify(id, hdr); };
		template<class Self> [[nodiscard]] static MsgResult Invoke(Self& self, Wnd*, WPARAM, LPARAM lp) noexcept
		{
			auto* hdr = reinterpret_cast<NMHDR*>(lp);
			if (!hdr) return MsgResult::Unhandled();
			const UINT id = static_cast<UINT>(hdr->idFrom), code = hdr->code;
			if constexpr (requires { typename Self::ChildCommandRoutes; })
			{
				auto result = detail::command_route_dispatch<Self, typename Self::ChildCommandRoutes>::Invoke(self, id, code, hdr->hwndFrom);
				if (result.handled) return result;
			}
			if constexpr (requires { typename Self::ChildCodes; })
			{
				auto result = detail::invoke_wildcard_child(self, hdr->hwndFrom, code, typename Self::ChildCodes{});
				if (result.handled) return result;
			}
			if constexpr (requires { self.OnNotify(id, hdr); }) return detail::invoke_handler([&]() -> decltype(auto) { return self.OnNotify(id, hdr); });
			else return MsgResult::Unhandled();
		}
	};
}
