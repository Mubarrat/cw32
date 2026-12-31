#pragma once

#include "msg_traits.h"
#include "wnd.h"
#include "virtual_wnd.h"

#include <cstddef>

namespace cw32
{
	inline constexpr UINT WM_CW32_PREVIEW_FLAG = 0x4000u;

	struct RoutedEventContext
	{
		Wnd* root = nullptr;
		Wnd* originalSource = nullptr;
		LRESULT result = 0;
		bool handled = false;
	};

	[[nodiscard]] constexpr UINT PreviewMessage(UINT message) noexcept
		{ return WM_APP + (message & (WM_CW32_PREVIEW_FLAG - 1u)); }

	namespace detail
	{
		struct RoutedDispatchFrame
		{
			RoutedEventContext* context{};
			Wnd* expectedWindow{};
			UINT expectedMessage{};
			UINT originalMessage{};
			bool preview{};
			RoutedDispatchFrame* previous{};
		};
		inline thread_local RoutedDispatchFrame* activeRoutedDispatch = nullptr;

		class RoutedDispatchScope
		{
			RoutedDispatchFrame frame_{};
		public:
			RoutedDispatchScope(RoutedEventContext& context, Wnd* expected, UINT message, UINT original, bool preview) noexcept
				: frame_{ &context, expected, message, original, preview, activeRoutedDispatch }
				{ activeRoutedDispatch = &frame_; }
			~RoutedDispatchScope() noexcept { activeRoutedDispatch = frame_.previous; }
			RoutedDispatchScope(const RoutedDispatchScope&) = delete;
			RoutedDispatchScope& operator=(const RoutedDispatchScope&) = delete;
		};

		[[nodiscard]] inline RoutedEventContext* PreviewContextFor(Wnd* wnd, UINT message) noexcept
		{
			auto* frame = activeRoutedDispatch;
			return frame && frame->preview && frame->expectedWindow == wnd && frame->expectedMessage == message
				? frame->context : nullptr;
		}
		[[nodiscard]] inline UINT PreviewOriginalMessage(Wnd* wnd, UINT message) noexcept
		{
			auto* frame = activeRoutedDispatch;
			return frame && frame->preview && frame->expectedWindow == wnd && frame->expectedMessage == message
				? frame->originalMessage : 0;
		}
		[[nodiscard]] inline RoutedEventContext* NormalContextFor(Wnd* wnd, UINT message) noexcept
		{
			auto* frame = activeRoutedDispatch;
			return frame && !frame->preview && frame->expectedWindow == wnd && frame->expectedMessage == message
				? frame->context : nullptr;
		}

		[[nodiscard]] inline bool IsVirtualHandle(const Wnd* wnd) noexcept
			{ return (reinterpret_cast<ULONG_PTR>(wnd) & 1u) != 0; }

		[[nodiscard]] inline Wnd* RoutedParent(Wnd* wnd) noexcept
		{
			if (!wnd) return nullptr;
			if (IsVirtualHandle(wnd)) return reinterpret_cast<IWnd*>(wnd)->GetParent();
			return wnd->GetParent();
		}

		[[nodiscard]] inline LRESULT SendRoutedMessage(Wnd* wnd, UINT message, WPARAM wp, LPARAM lp) noexcept
		{
			if (IsVirtualHandle(wnd)) return reinterpret_cast<IWnd*>(wnd)->SendMessageW(message, wp, lp);
			return wnd->SendMessageW(message, wp, lp);
		}
	}

	[[nodiscard]] inline MsgResult RouteInputEvent(Wnd* root, Wnd* target, UINT message, WPARAM wp, LPARAM lp) noexcept
	{
		if (!root || !target || message >= WM_CW32_PREVIEW_FLAG) return MsgResult::Unhandled();
		Wnd* path[64]{};
		std::size_t count = 0;
		bool foundRoot = false;
		for (Wnd* current = target; current && count < 64; current = detail::RoutedParent(current))
		{
			path[count++] = current;
			if (current == root) { foundRoot = true; break; }
		}
		if (!foundRoot) return MsgResult::Unhandled();

		RoutedEventContext context{ root, target, 0, false };
		const UINT previewMessage = PreviewMessage(message);
		for (std::size_t i = count; i != 0; --i)
		{
			context.handled = false;
			context.result = 0;
			Wnd* current = path[i - 1];
			{
				detail::RoutedDispatchScope routeScope(context, current, previewMessage, message, true);
				(void)detail::SendRoutedMessage(current, previewMessage, wp, lp);
			}
			if (context.handled) return MsgResult::Handled(context.result);
		}

		for (std::size_t i = 0; i < count; ++i)
		{
			context.handled = false;
			context.result = 0;
			Wnd* current = path[i];
			{
				detail::RoutedDispatchScope routeScope(context, current, message, message, false);
				(void)detail::SendRoutedMessage(current, message, wp, lp);
			}
			if (context.handled) return MsgResult::Handled(context.result);
		}
		return MsgResult::Unhandled();
	}
}
