#pragma once

#include "../types.h"

#include <concepts>
#include <utility>
#include <type_traits>

namespace cw32::window
{
	struct Message
	{
		Wnd* target;
		UINT id;
		WPARAM wParam;
		LPARAM lParam;
	};

	struct MessageResult
	{
		LRESULT value{};
		bool handled{};

		[[nodiscard]] static constexpr MessageResult unhandled() noexcept { return {}; }
		[[nodiscard]] static constexpr MessageResult handled_with(LRESULT result = 0) noexcept
		{
			return { result, true };
		}
	};

	template<UINT Id>
	struct MsgTraits
	{
		static constexpr UINT id = Id;
	};

	template<class T, UINT Id>
	concept HasMessageHandler = requires(T& object, Wnd* target, WPARAM wParam, LPARAM lParam)
	{
		{ object.template On<Id>(target, wParam, lParam) } -> std::convertible_to<MessageResult>;
	};

	template<class T, UINT Id>
	concept HasNamedMessageHandler = requires(T& object, Wnd* target, WPARAM wParam, LPARAM lParam)
	{
		{ object.template OnMessage<Id>(target, wParam, lParam) } -> std::convertible_to<MessageResult>;
	};

	template<UINT Id, class T>
	[[nodiscard]] constexpr MessageResult dispatch(T& object, const Message& message) noexcept
	{
		if constexpr (HasMessageHandler<T, Id>)
			return object.template On<Id>(message.target, message.wParam, message.lParam);
		else if constexpr (HasNamedMessageHandler<T, Id>)
			return object.template OnMessage<Id>(message.target, message.wParam, message.lParam);
		else
			return MessageResult::unhandled();
	}

	template<class T, UINT... Ids>
	[[nodiscard]] constexpr MessageResult dispatch_table(T& object, const Message& message,
		std::integer_sequence<UINT, Ids...>) noexcept
	{
		MessageResult result{};
		const bool matched = ((message.id == Ids
			? (result = dispatch<Ids>(object, message), true)
			: false) || ...);
		(void)matched;
		return result;
	}

	template<class T, UINT... Ids>
	struct MessageTable
	{
		[[nodiscard]] static constexpr MessageResult invoke(T& object, const Message& message) noexcept
		{
			return dispatch_table(object, message, std::integer_sequence<UINT, Ids...>{});
		}
	};
}
