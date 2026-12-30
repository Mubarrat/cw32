#pragma once

#include "message.h"
#include "virtual.h"
#include "../user32/wnd.h"

namespace cw32::window
{
	class IWnd : public Wnd
	{
	public:
		IWnd() = delete;
		IWnd(const IWnd&) = delete;
		IWnd& operator=(const IWnd&) = delete;
	};

	static_assert(sizeof(IWnd) == 1);
	static_assert(std::is_empty_v<IWnd>);

	template<class Derived, UINT... MessageIds>
	class WndImpl
	{
	public:
		[[nodiscard]] MessageResult Dispatch(const Message& message) noexcept
		{
			return MessageTable<Derived, MessageIds...>::invoke(static_cast<Derived&>(*this), message);
		}

	};

	static_assert(std::is_empty_v<WndImpl<void>>);

	template<class Derived, UINT... MessageIds>
	class RedirectWndImpl : public WndImpl<Derived, MessageIds...>
	{
	public:
		template<class Parent, class... Args>
		[[nodiscard]] MessageResult Redirect(Parent& parent, const Message& message, Args&&... args) noexcept
		{
			if constexpr (requires { parent.OnRedirect(static_cast<Derived&>(*this), message, static_cast<Args&&>(args)...); })
				return parent.OnRedirect(static_cast<Derived&>(*this), message, static_cast<Args&&>(args)...);
			else
				return this->Dispatch(message);
		}
	};
}
