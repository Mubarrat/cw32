#pragma once

#include "impl.h"

#include <cstddef>
#include <utility>

namespace cw32::window
{
	enum class RoutePhase : BYTE
	{
		preview,
		bubble
	};

	struct RouteNode
	{
		Wnd* target{};
		UINT message{};
		WPARAM wParam{};
		LPARAM lParam{};
		RoutePhase phase{};
	};

	struct RouteResult
	{
		LRESULT value{};
		bool handled{};
		bool stopped{};
	};

	template<class ParentLookup, class Handler>
	[[nodiscard]] RouteResult route(Wnd* target, UINT message, WPARAM wParam, LPARAM lParam,
		Wnd** path, std::size_t capacity, ParentLookup&& getParent, Handler&& invoke) noexcept
	{
		if (!target || !path || capacity == 0)
			return {};

		std::size_t count = 0;
		for (Wnd* current = target; current && count < capacity; current = getParent(current))
			path[count++] = current;

		// A full path buffer means the route may have been truncated. Refuse to
		// dispatch rather than silently skipping ancestors.
		if (count == capacity && getParent(path[count - 1]))
			return {};

		RouteResult result{};
		for (std::size_t i = count; i != 0; --i)
		{
			const RouteNode node{ path[i - 1], message, wParam, lParam, RoutePhase::preview };
			result = invoke(node);
			if (result.stopped)
				return result;
		}

		for (std::size_t i = 0; i < count; ++i)
		{
			const RouteNode node{ path[i], message, wParam, lParam, RoutePhase::bubble };
			result = invoke(node);
			if (result.stopped)
				return result;
		}
		return result;
	}

	template<class Parent, class Child>
	concept HasChildIdHandler = requires(Parent& parent, Child* child)
	{
		parent.template OnChild<0, 0>(child);
	};

	template<class Parent, class Child>
	concept HasChildCodeHandler = requires(Parent& parent, Child* child)
	{
		parent.template OnChild<0>(child);
	};

	template<UINT Id, UINT Code, class Parent, class Child>
	[[nodiscard]] constexpr bool dispatch_child(Parent& parent, Child* child) noexcept
	{
		if constexpr (requires { parent.template OnChild<Id, Code>(child); })
		{
			parent.template OnChild<Id, Code>(child);
			return true;
		}
		else if constexpr (requires { parent.template OnChild<Code>(child); })
		{
			parent.template OnChild<Code>(child);
			return true;
		}
		return false;
	}
}
