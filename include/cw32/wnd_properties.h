#pragma once

#include "property.h"
#include "wnd_impl.h"

#include <cstddef>
#include <string>
#include <utility>

namespace cw32
{
	CW32_IMPORT(BOOL, GetScrollInfo, GetScrollInfo, 12, (Wnd* window, INT bar, SCROLLINFO* info));
	CW32_IMPORT(INT, SetScrollInfo, SetScrollInfo, 16, (Wnd* window, INT bar, const SCROLLINFO* info, BOOL redraw));

	namespace detail
	{
		[[nodiscard]] inline IWnd* ViewFromWnd(Wnd* target) noexcept
		{
			return reinterpret_cast<IWnd*>(target);
		}

		[[nodiscard]] inline Wnd* WndFromView(IWnd& view) noexcept
		{
			if (auto* vw = view.AsVirtual()) return static_cast<Wnd*>(*vw);
			return view.AsHwnd();
		}

		[[nodiscard]] inline std::wstring ReadWndText(IWnd* view) noexcept
		{
			if (!view) return {};
			try
			{
				if (view->IsVirtual())
				{
					const auto length = static_cast<INT>(
						view->SendMessageW(WM_GETTEXTLENGTH, 0, 0));
					if (length <= 0) return {};
					std::wstring value(static_cast<std::size_t>(length) + 1, L'\0');
					const auto copied = static_cast<INT>(view->SendMessageW(WM_GETTEXT,
						static_cast<WPARAM>(length + 1),
						reinterpret_cast<LPARAM>(value.data())));
					value.resize(copied > 0 ? static_cast<std::size_t>(copied) : 0);
					return value;
				}
				auto* hwnd = view->AsHwnd();
				if (!hwnd) return {};
				const INT length = hwnd->GetTextLength();
				if (length <= 0) return {};
				std::wstring value(static_cast<std::size_t>(length) + 1, L'\0');
				const INT copied = hwnd->GetText(value.data(), length + 1);
				value.resize(copied > 0 ? static_cast<std::size_t>(copied) : 0);
				return value;
			}
			catch (...)
			{
				return {};
			}
		}

		inline void WriteWndText(IWnd* view, const std::wstring& value) noexcept
		{
			if (!view) return;
			if (view->IsVirtual())
			{
				(void)view->SendMessageW(WM_SETTEXT, 0,
					reinterpret_cast<LPARAM>(value.c_str()));
				return;
			}
			if (auto* hwnd = view->AsHwnd())
				(void)hwnd->SetText(value.c_str());
		}

		struct WndTextGetter
		{
			IWnd* view{};
			[[nodiscard]] std::wstring operator()() const noexcept
				{ return ReadWndText(view); }
		};

		struct WndTextSetter
		{
			IWnd* view{};
			void operator()(const std::wstring& value) const noexcept
				{ WriteWndText(view, value); }
		};

		struct WndCheckGetter
		{
			IWnd* view{};
			[[nodiscard]] bool operator()() const noexcept
			{
				if (!view) return false;
				const auto state = static_cast<UINT>(
					view->SendMessageW(BM_GETCHECK, 0, 0));
				return state == BST_CHECKED;
			}
		};

		struct WndCheckSetter
		{
			IWnd* view{};
			void operator()(bool value) const noexcept
			{
				if (!view) return;
				(void)view->SendMessageW(BM_SETCHECK,
					value ? BST_CHECKED : BST_UNCHECKED, 0);
			}
		};

		struct WndScrollGetter
		{
			IWnd* view{};
			INT bar{ SB_VERT };
			[[nodiscard]] INT operator()() const noexcept
			{
				if (!view || view->IsVirtual()) return 0;
				auto* hwnd = view->AsHwnd();
				if (!hwnd) return 0;
				SCROLLINFO info{};
				info.cbSize = sizeof(SCROLLINFO);
				info.fMask = SIF_ALL;
				if (!cw32::GetScrollInfo(hwnd, bar, &info)) return 0;
				return info.nPos;
			}
		};

		struct WndScrollSetter
		{
			IWnd* view{};
			INT bar{ SB_VERT };
			void operator()(INT value) const noexcept
			{
				if (!view || view->IsVirtual()) return;
				auto* hwnd = view->AsHwnd();
				if (!hwnd) return;
				SCROLLINFO info{};
				info.cbSize = sizeof(SCROLLINFO);
				info.fMask = SIF_POS;
				info.nPos = value;
				(void)cw32::SetScrollInfo(hwnd, bar, &info, 1);
			}
		};

		inline constexpr DWORD ws_disabled_style = 0x08000000u;

		struct WndVisibleGetter
		{
			IWnd* view{};
			[[nodiscard]] bool operator()() const noexcept
			{
				if (!view) return false;
				if (auto* vw = view->AsVirtual())
					return (vw->style & ws_visible) != 0;
				auto* hwnd = view->AsHwnd();
				return hwnd && hwnd->IsVisible() != 0;
			}
		};

		struct WndVisibleSetter
		{
			IWnd* view{};
			void operator()(bool value) const noexcept
			{
				if (!view) return;
				(void)view->Show(value ? SW_SHOW : SW_HIDE);
			}
		};

		struct WndEnabledGetter
		{
			IWnd* view{};
			[[nodiscard]] bool operator()() const noexcept
			{
				if (!view) return false;
				if (auto* vw = view->AsVirtual())
					return (vw->style & ws_disabled_style) == 0;
				auto* hwnd = view->AsHwnd();
				return hwnd && hwnd->IsEnabled() != 0;
			}
		};

		struct WndEnabledSetter
		{
			IWnd* view{};
			void operator()(bool value) const noexcept
			{
				if (!view) return;
				if (auto* vw = view->AsVirtual())
				{
					if (value) vw->style &= ~ws_disabled_style;
					else vw->style |= ws_disabled_style;
					return;
				}
				if (auto* hwnd = view->AsHwnd())
					(void)hwnd->Enable(value ? 1 : 0);
			}
		};

		struct NativeNotifyRegistration
		{
			Wnd* owner{};
			WNDPROC previous{};
			ChildNotifyHookList list{};
		};

		inline constexpr std::size_t native_notify_capacity = 64;
		inline NativeNotifyRegistration native_notify_registry[native_notify_capacity]{};

		[[nodiscard]] inline NativeNotifyRegistration* FindNativeRegistration(Wnd* parent) noexcept
		{
			for (auto& entry : native_notify_registry)
				if (entry.owner == parent) return &entry;
			return nullptr;
		}

		inline LRESULT __stdcall NativeNotifyProc(Wnd* window, UINT message,
			WPARAM wp, LPARAM lp) noexcept
		{
			auto* entry = FindNativeRegistration(window);
			if (!entry) return DefWindowProcW(window, message, wp, lp);
			if (IsChildNotifyMessage(message))
			{
				if (entry->list.Dispatch(ChildNotifySender(message, wp, lp), message, wp, lp))
					return 0;
			}
			const LRESULT result = entry->previous
				? CallWindowProcW(entry->previous, window, message, wp, lp)
				: DefWindowProcW(window, message, wp, lp);
			if (message == WM_NCDESTROY)
			{
				entry->list.Clear();
				entry->previous = nullptr;
				entry->owner = nullptr;
			}
			return result;
		}

		[[nodiscard]] inline ChildNotifyHookList* EnsureNativeNotifyList(Wnd* parent) noexcept
		{
			if (auto* existing = FindNativeRegistration(parent))
				return &existing->list;
			for (auto& entry : native_notify_registry)
			{
				if (entry.owner) continue;
				entry.owner = parent;
				const auto previous = SetWindowLongPtrW(parent,
					static_cast<INT>(gwlp_wndproc),
					reinterpret_cast<LONG_PTR>(&NativeNotifyProc));
				if (!previous)
				{
					entry.owner = nullptr;
					return nullptr;
				}
				entry.previous = reinterpret_cast<WNDPROC>(previous);
				return &entry.list;
			}
			return nullptr;
		}

		inline void AttachChildNotifyHook(ChildNotifyHook& hook, ChildNotifyHook::NotifyFn notify,
			void* owner, Wnd* target) noexcept
		{
			hook.notify = notify;
			hook.userData = owner;
			if (!target) return;
			auto* parent = ViewFromWnd(target)->GetParent();
			if (!parent) return;
			if (auto* list = QueryChildNotifyHookList(parent))
				list->Add(hook);
			else if (auto* fallback = EnsureNativeNotifyList(parent))
				fallback->Add(hook);
		}

		[[nodiscard]] inline bool MatchesChildTarget(Wnd* target, Wnd* sender) noexcept
		{
			return !sender || sender == target;
		}
	}

	class WndTextProperty
		: public ProxyProperty<std::wstring, detail::WndTextGetter, detail::WndTextSetter>
	{
		using Base = ProxyProperty<std::wstring, detail::WndTextGetter, detail::WndTextSetter>;
		Wnd* m_target{};
		ChildNotifyHook m_hook{};

		static bool OnChildNotify(ChildNotifyHook* hook, Wnd* sender,
			UINT message, WPARAM wp, LPARAM) noexcept
		{
			auto* self = static_cast<WndTextProperty*>(hook->userData);
			if (!self || message != WM_COMMAND) return false;
			if (!detail::MatchesChildTarget(self->m_target, sender)) return false;
			const UINT code = HIWORD(wp);
			if (code != EN_CHANGE && code != CBN_EDITCHANGE && code != CBN_SELCHANGE)
				return false;
			self->NotifyChanged();
			return true;
		}

		void Attach() noexcept
		{
			detail::AttachChildNotifyHook(m_hook, &OnChildNotify, this, m_target);
		}

	public:
		using Base::operator=;
		using Base::Set;

		explicit WndTextProperty(Wnd* target) noexcept
			: Base(detail::WndTextGetter{ detail::ViewFromWnd(target) },
				detail::WndTextSetter{ detail::ViewFromWnd(target) }),
			m_target(target)
		{
			Attach();
		}

		explicit WndTextProperty(IWnd& target) noexcept
			: WndTextProperty(detail::WndFromView(target)) {}

		[[nodiscard]] Wnd* Target() const noexcept { return m_target; }
	};

	class WndCheckProperty
		: public ProxyProperty<bool, detail::WndCheckGetter, detail::WndCheckSetter>
	{
		using Base = ProxyProperty<bool, detail::WndCheckGetter, detail::WndCheckSetter>;
		Wnd* m_target{};
		ChildNotifyHook m_hook{};

		static bool OnChildNotify(ChildNotifyHook* hook, Wnd* sender,
			UINT message, WPARAM wp, LPARAM) noexcept
		{
			auto* self = static_cast<WndCheckProperty*>(hook->userData);
			if (!self || message != WM_COMMAND) return false;
			if (!detail::MatchesChildTarget(self->m_target, sender)) return false;
			if (HIWORD(wp) != BN_CLICKED) return false;
			self->NotifyChanged();
			return true;
		}

		void Attach() noexcept
		{
			detail::AttachChildNotifyHook(m_hook, &OnChildNotify, this, m_target);
		}

	public:
		using Base::operator=;
		using Base::Set;

		explicit WndCheckProperty(Wnd* target) noexcept
			: Base(detail::WndCheckGetter{ detail::ViewFromWnd(target) },
				detail::WndCheckSetter{ detail::ViewFromWnd(target) }),
			m_target(target)
		{
			Attach();
		}

		explicit WndCheckProperty(IWnd& target) noexcept
			: WndCheckProperty(detail::WndFromView(target)) {}

		[[nodiscard]] Wnd* Target() const noexcept { return m_target; }
	};

	class WndScrollProperty
		: public ProxyProperty<INT, detail::WndScrollGetter, detail::WndScrollSetter>
	{
		using Base = ProxyProperty<INT, detail::WndScrollGetter, detail::WndScrollSetter>;
		Wnd* m_target{};
		INT m_bar{ SB_VERT };
		ChildNotifyHook m_hook{};

		static bool OnChildNotify(ChildNotifyHook* hook, Wnd* sender,
			UINT message, WPARAM, LPARAM) noexcept
		{
			auto* self = static_cast<WndScrollProperty*>(hook->userData);
			if (!self) return false;
			if (!detail::MatchesChildTarget(self->m_target, sender)) return false;
			const UINT expected = self->m_bar == SB_VERT ? WM_VSCROLL : WM_HSCROLL;
			if (message != expected) return false;
			self->NotifyChanged();
			return true;
		}

		void Attach() noexcept
		{
			detail::AttachChildNotifyHook(m_hook, &OnChildNotify, this, m_target);
		}

	public:
		using Base::operator=;
		using Base::Set;

		explicit WndScrollProperty(Wnd* target, INT bar = SB_VERT) noexcept
			: Base(detail::WndScrollGetter{ detail::ViewFromWnd(target), bar },
				detail::WndScrollSetter{ detail::ViewFromWnd(target), bar }),
			m_target(target), m_bar(bar)
		{
			Attach();
		}

		explicit WndScrollProperty(IWnd& target, INT bar = SB_VERT) noexcept
			: WndScrollProperty(detail::WndFromView(target), bar) {}

		[[nodiscard]] Wnd* Target() const noexcept { return m_target; }
		[[nodiscard]] INT Bar() const noexcept { return m_bar; }
	};

	class WndVisibleProperty
		: public ProxyProperty<bool, detail::WndVisibleGetter, detail::WndVisibleSetter>
	{
		using Base = ProxyProperty<bool, detail::WndVisibleGetter, detail::WndVisibleSetter>;
		Wnd* m_target{};

	public:
		using Base::operator=;
		using Base::Set;

		explicit WndVisibleProperty(Wnd* target) noexcept
			: Base(detail::WndVisibleGetter{ detail::ViewFromWnd(target) },
				detail::WndVisibleSetter{ detail::ViewFromWnd(target) }),
			m_target(target) {}

		explicit WndVisibleProperty(IWnd& target) noexcept
			: WndVisibleProperty(detail::WndFromView(target)) {}

		[[nodiscard]] Wnd* Target() const noexcept { return m_target; }
	};

	class WndEnabledProperty
		: public ProxyProperty<bool, detail::WndEnabledGetter, detail::WndEnabledSetter>
	{
		using Base = ProxyProperty<bool, detail::WndEnabledGetter, detail::WndEnabledSetter>;
		Wnd* m_target{};

	public:
		using Base::operator=;
		using Base::Set;

		explicit WndEnabledProperty(Wnd* target) noexcept
			: Base(detail::WndEnabledGetter{ detail::ViewFromWnd(target) },
				detail::WndEnabledSetter{ detail::ViewFromWnd(target) }),
			m_target(target) {}

		explicit WndEnabledProperty(IWnd& target) noexcept
			: WndEnabledProperty(detail::WndFromView(target)) {}

		[[nodiscard]] Wnd* Target() const noexcept { return m_target; }
	};
}
