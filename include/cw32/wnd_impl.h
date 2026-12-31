#pragma once

#include "msg_traits.h"
#include "routed_event.h"
#include "zorder_host.h"
#include "wnd.h"
#include "virtual_wnd.h"

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <source_location>
#include <type_traits>
#include <utility>

namespace cw32
{
	struct ChildNotifyHookList;

	struct ChildNotifyHook
	{
		using NotifyFn = bool (*)(ChildNotifyHook* hook, Wnd* sender,
			UINT message, WPARAM wp, LPARAM lp) noexcept;

		NotifyFn notify{};
		void* userData{};
		ChildNotifyHook* next{};
		ChildNotifyHook** prevNext{};

		ChildNotifyHook() noexcept = default;
		ChildNotifyHook(const ChildNotifyHook&) = delete;
		ChildNotifyHook& operator=(const ChildNotifyHook&) = delete;
		ChildNotifyHook(ChildNotifyHook&&) = delete;
		ChildNotifyHook& operator=(ChildNotifyHook&&) = delete;

		~ChildNotifyHook() noexcept { Unlink(); }

		void Unlink() noexcept
		{
			if (!prevNext) return;
			if (next) next->prevNext = prevNext;
			*prevNext = next;
			next = nullptr;
			prevNext = nullptr;
		}

		[[nodiscard]] bool IsLinked() const noexcept { return prevNext != nullptr; }
	};

	struct ChildNotifyHookList
	{
		ChildNotifyHook* head{};

		void Add(ChildNotifyHook& hook) noexcept
		{
			if (hook.prevNext) hook.Unlink();
			hook.next = head;
			hook.prevNext = &head;
			if (head) head->prevNext = &hook.next;
			head = &hook;
		}

		void Remove(ChildNotifyHook& hook) noexcept
		{
			if (hook.prevNext) hook.Unlink();
		}

		void Clear() noexcept
		{
			ChildNotifyHook* current = head;
			head = nullptr;
			while (current)
			{
				ChildNotifyHook* next = current->next;
				current->next = nullptr;
				current->prevNext = nullptr;
				current = next;
			}
		}

		[[nodiscard]] bool Empty() const noexcept { return head == nullptr; }

		[[nodiscard]] bool Dispatch(Wnd* sender, UINT message, WPARAM wp, LPARAM lp) noexcept
		{
			ChildNotifyHook* current = head;
			while (current)
			{
				ChildNotifyHook* next = current->next;
				if (current->notify && current->notify(current, sender, message, wp, lp))
					return true;
				current = next;
			}
			return false;
		}
	};

	inline constexpr UINT WM_CW32_GET_CHILD_NOTIFY_LIST = WM_APP + 0x3E00u;

	[[nodiscard]] inline bool IsChildNotifyMessage(UINT message) noexcept
	{
		return message == WM_COMMAND || message == WM_NOTIFY ||
			message == WM_HSCROLL || message == WM_VSCROLL;
	}

	[[nodiscard]] inline Wnd* ChildNotifySender(UINT message, WPARAM, LPARAM lp) noexcept
	{
		if (message == WM_NOTIFY)
		{
			auto* header = reinterpret_cast<NMHDR*>(lp);
			return header ? header->hwndFrom : nullptr;
		}
		if (message == WM_COMMAND || message == WM_HSCROLL || message == WM_VSCROLL)
			return reinterpret_cast<Wnd*>(lp);
		return nullptr;
	}

	[[nodiscard]] inline ChildNotifyHookList* QueryChildNotifyHookList(Wnd* parent) noexcept
	{
		if (!parent) return nullptr;
		auto* view = reinterpret_cast<IWnd*>(parent);
		const LRESULT value = view->SendMessageW(WM_CW32_GET_CHILD_NOTIFY_LIST, 0, 0);
		return reinterpret_cast<ChildNotifyHookList*>(static_cast<ULONG_PTR>(value));
	}

	namespace detail
	{
		template<class T>
		inline constexpr unsigned char virtual_window_type_token = 0;
	}

	template<std::size_t N>
	struct fixed_string
	{
		char value[N]{};
		consteval fixed_string(const char (&source)[N]) noexcept
			{ for (std::size_t i = 0; i < N; ++i) value[i] = source[i]; }
		[[nodiscard]] constexpr std::size_t size() const noexcept { return N; }
		[[nodiscard]] constexpr bool operator==(const fixed_string&) const noexcept = default;
	};

	template<class CharT, std::size_t N>
	struct basic_fixed_string
	{
		CharT value[N]{};
		[[nodiscard]] constexpr const CharT* data() const noexcept { return value; }
		[[nodiscard]] constexpr std::size_t size() const noexcept { return N; }
		[[nodiscard]] constexpr bool operator==(const basic_fixed_string&) const noexcept = default;
	};

	template<fixed_string Text>
	[[nodiscard]] consteval auto make_u16_string() noexcept
	{
		basic_fixed_string<WCHAR, Text.size()> result{};
		for (std::size_t i = 0; i < Text.size(); ++i) result.value[i] = static_cast<WCHAR>(static_cast<unsigned char>(Text.value[i]));
		return result;
	}
	template<fixed_string Text>
	inline constexpr auto u16 = make_u16_string<Text>();

	struct CreateParams
	{
		DWORD extendedStyle = 0;
		const WCHAR* title = nullptr;
		DWORD style = 0;
		INT x = 0;
		INT y = 0;
		INT width = 0;
		INT height = 0;
		Wnd* parent = nullptr;
		Menu* menu = nullptr;
		Instance* instance = nullptr;
	};

	inline constexpr INT GCW_ATOM = -32;
	CW32_IMPORT(ATOM, RegisterClassExW, RegisterClassExW, 4, (const WNDCLASSEXW* windowClass));
	CW32_IMPORT(BOOL, GetClassInfoExW, GetClassInfoExW, 12, (Instance* instance, const WCHAR* className, WNDCLASSEXW* windowClass));
	CW32_IMPORT(LRESULT, DefWindowProcW, DefWindowProcW, 16, (Wnd* wnd, UINT message, WPARAM wParam, LPARAM lParam));
	CW32_IMPORT(WORD, GetClassWord, GetClassWord, 8, (Wnd* wnd, INT index));

	namespace detail
	{
		[[nodiscard]] consteval std::array<WCHAR, 256> make_class_name(const char* source)
		{
			std::array<WCHAR, 256> result{};
			constexpr WCHAR prefix[] = L"cw32.Wnd.";
			std::size_t out = 0;
			for (std::size_t i = 0; i + 1 < sizeof(prefix) / sizeof(prefix[0]); ++i) result[out++] = prefix[i];
			std::uint32_t hash = 2166136261u;
			for (std::size_t i = 0; source[i] != '\0'; ++i)
				hash = (hash ^ static_cast<unsigned char>(source[i])) * 16777619u;
			const std::size_t sourceLimit = result.size() - 10;
			for (std::size_t i = 0; source[i] != '\0' && out < sourceLimit;)
			{
				const auto lead = static_cast<unsigned char>(source[i]);
				std::uint32_t codepoint = 0xfffdu;
				std::size_t count = 1;
				if (lead < 0x80u) codepoint = lead;
				else if ((lead & 0xe0u) == 0xc0u) { codepoint = lead & 0x1fu; count = 2; }
				else if ((lead & 0xf0u) == 0xe0u) { codepoint = lead & 0x0fu; count = 3; }
				else if ((lead & 0xf8u) == 0xf0u) { codepoint = lead & 0x07u; count = 4; }
				bool valid = true;
				for (std::size_t j = 1; j < count; ++j)
				{
					const auto trail = static_cast<unsigned char>(source[i + j]);
					if (trail == 0 || (trail & 0xc0u) != 0x80u) { valid = false; break; }
					codepoint = (codepoint << 6) | (trail & 0x3fu);
				}
				if (!valid) { codepoint = 0xfffdu; count = 1; }
				if (codepoint <= 0xffffu && !(codepoint >= 0xd800u && codepoint <= 0xdfffu))
					result[out++] = static_cast<WCHAR>(codepoint);
				else if (codepoint <= 0x10ffffu && out + 1 < sourceLimit)
				{
					codepoint -= 0x10000u;
					result[out++] = static_cast<WCHAR>(0xd800u + (codepoint >> 10));
					result[out++] = static_cast<WCHAR>(0xdc00u + (codepoint & 0x3ffu));
				}
				else result[out++] = L'_';
				i += count;
			}
			result[out++] = L'~';
			for (int shift = 28; shift >= 0; shift -= 4)
			{
				const auto digit = (hash >> shift) & 0xfu;
				result[out++] = static_cast<WCHAR>(digit < 10u ? L'0' + digit : L'A' + digit - 10u);
			}
			result[out] = L'\0';
			return result;
		}

		[[nodiscard]] constexpr MsgResult as_message_result(LRESULT result) noexcept
			{ return MsgResult::Handled(result); }

		using ThunkFn = MsgResult (*)(void*, Wnd*, WPARAM, LPARAM) noexcept;

		template<class Self, class Messages>
		struct MessageDispatch;

		template<class Self, UINT... Ids>
		struct MessageDispatch<Self, MessageList<Ids...>>
		{
			template<UINT Id>
			static MsgResult Thunk(void* object, Wnd* wnd, WPARAM wp, LPARAM lp) noexcept
				{ return MsgTraits<Id>::Invoke(*static_cast<Self*>(object), wnd, wp, lp); }

			static consteval UINT MaxStandardMessage() noexcept
			{
				UINT result = 0;
				((Ids < 0x0400u && MsgTraits<Ids>::template CanHandle<Self> ? result = (Ids > result ? Ids : result) : result), ...);
				return result;
			}
			static constexpr UINT max_standard_message = MaxStandardMessage();

			static consteval auto MakeDenseTable() noexcept
			{
				std::array<ThunkFn, static_cast<std::size_t>(max_standard_message) + 1> result{};
				(([&]
				{
					if constexpr (Ids < 0x0400u && MsgTraits<Ids>::template CanHandle<Self>)
						result[Ids] = &Thunk<Ids>;
				}()), ...);
				return result;
			}
			inline static constexpr auto standard = MakeDenseTable();

			template<UINT Id>
			static MsgResult PreviewThunk(void* object, Wnd* wnd, WPARAM wp, LPARAM lp) noexcept
				{ return MsgTraits<Id>::InvokePreview(*static_cast<Self*>(object), wnd, wp, lp); }

			static consteval UINT MaxStandardPreview() noexcept
			{
				UINT result = 0;
				((Ids < 0x0400u && MsgTraits<Ids>::template CanPreview<Self> ? result = (Ids > result ? Ids : result) : result), ...);
				return result;
			}
			static constexpr UINT max_standard_preview = MaxStandardPreview();
			static consteval auto MakeDensePreviewTable() noexcept
			{
				std::array<ThunkFn, static_cast<std::size_t>(max_standard_preview) + 1> result{};
				(([&]
				{
					if constexpr (Ids < 0x0400u && MsgTraits<Ids>::template CanPreview<Self>)
						result[Ids] = &PreviewThunk<Ids>;
				}()), ...);
				return result;
			}
			inline static constexpr auto standardPreview = MakeDensePreviewTable();

			[[nodiscard]] static MsgResult Invoke(Self& self, Wnd* wnd, UINT message, WPARAM wp, LPARAM lp) noexcept
			{
				if (message < standard.size())
				{
					if (const auto thunk = standard[message]) return thunk(&self, wnd, wp, lp);
					return MsgResult::Unhandled();
				}
				MsgResult result = MsgResult::Unhandled();
				bool found = false;
				(([&]
				{
					if constexpr (Ids >= 0x0400u && MsgTraits<Ids>::template CanHandle<Self>)
						if (!found && message == Ids) { result = MsgTraits<Ids>::Invoke(self, wnd, wp, lp); found = true; }
				}()), ...);
				return result;
			}

			[[nodiscard]] static MsgResult InvokePreview(Self& self, Wnd* wnd, UINT message, WPARAM wp, LPARAM lp) noexcept
			{
				if (message < standardPreview.size())
				{
					if (const auto thunk = standardPreview[message]) return thunk(&self, wnd, wp, lp);
					return MsgResult::Unhandled();
				}
				MsgResult result = MsgResult::Unhandled();
				bool found = false;
				(([&]
				{
					if constexpr (Ids >= 0x0400u && MsgTraits<Ids>::template CanPreview<Self>)
						if (!found && message == Ids) { result = MsgTraits<Ids>::InvokePreview(self, wnd, wp, lp); found = true; }
				}()), ...);
				return result;
			}
		};
	}

	template<class Derived>
	struct WndClassMeta
	{
		static inline ATOM atom = 0;
		static inline INT selfOffset = 0;
		static inline WNDPROC originalWndProc = nullptr;
		static inline std::mutex registrationMutex;

		[[nodiscard]] static const WCHAR* DefaultClassName() noexcept
		{
			static constexpr auto name = detail::make_class_name(std::source_location::current().function_name());
			return name.data();
		}
	};

	template<class Messages = DefaultMessages>
	class WndImpl
	{
		Wnd* m_wnd_ = nullptr;
		ZOrderHost zorder_{};
		ChildNotifyHookList m_childNotify_{};

		template<class Self>
		[[nodiscard]] static const WCHAR* ClassName() noexcept
		{
			if constexpr (requires { { Self::ClassName() } -> std::convertible_to<const WCHAR*>; })
				return Self::ClassName();
			else
				return WndClassMeta<Self>::DefaultClassName();
		}

		template<class Self>
		[[nodiscard]] static bool Configure(WNDCLASSEXW& wc) noexcept
		{
			if constexpr (requires { Self::template ConfigureClass<Self>(wc); })
			{
				if constexpr (std::same_as<decltype(Self::template ConfigureClass<Self>(wc)), bool>)
					return Self::template ConfigureClass<Self>(wc);
				else { Self::template ConfigureClass<Self>(wc); return true; }
			}
			else if constexpr (requires { Self::ConfigureClass(wc); })
			{
				if constexpr (std::same_as<decltype(Self::ConfigureClass(wc)), bool>) return Self::ConfigureClass(wc);
				else { Self::ConfigureClass(wc); return true; }
			}
			else return true;
		}

		template<class Self>
		[[nodiscard]] static bool RegisterClass() noexcept
		{
			auto& meta = WndClassMeta<Self>::atom;
			if (meta) return true;
			std::lock_guard lock(WndClassMeta<Self>::registrationMutex);
			if (meta) return true;

			WNDCLASSEXW wc{};
			wc.cbSize = sizeof(WNDCLASSEXW);
			wc.style = 0x0001u | 0x0002u; // CS_VREDRAW | CS_HREDRAW
			wc.lpfnWndProc = &WindowProc<Self>;
			wc.cbWndExtra = static_cast<INT>(sizeof(void*));
			wc.hInstance = reinterpret_cast<Instance*>(&::__ImageBase);
			wc.lpszClassName = ClassName<Self>();
			WndClassMeta<Self>::selfOffset = 0;
			if (!Configure<Self>(wc)) return false;
			if (!wc.lpfnWndProc) wc.lpfnWndProc = &WindowProc<Self>;
			if (!wc.lpszClassName) wc.lpszClassName = ClassName<Self>();
			if (!wc.hInstance) wc.hInstance = reinterpret_cast<Instance*>(&::__ImageBase);
			if (wc.cbWndExtra < static_cast<INT>(WndClassMeta<Self>::selfOffset + sizeof(void*)))
				wc.cbWndExtra = static_cast<INT>(WndClassMeta<Self>::selfOffset + sizeof(void*));
			meta = RegisterClassExW(&wc);
			return meta != 0;
		}

	public:
		WndImpl() noexcept = default;
		~WndImpl() noexcept { m_childNotify_.Clear(); }
		WndImpl(const WndImpl&) = delete;
		WndImpl& operator=(const WndImpl&) = delete;
		[[nodiscard]] Wnd* Handle() const noexcept { return m_wnd_; }
		[[nodiscard]] ZOrderHost& ZOrder() noexcept { return zorder_; }
		[[nodiscard]] const ZOrderHost& ZOrder() const noexcept { return zorder_; }
		[[nodiscard]] ChildNotifyHookList& ChildNotifyHooks() noexcept { return m_childNotify_; }
		[[nodiscard]] const ChildNotifyHookList& ChildNotifyHooks() const noexcept { return m_childNotify_; }

		template<class Self>
		[[nodiscard]] Wnd* Create(this Self& self, const CreateParams& params = {}) noexcept
		{
			if (!RegisterClass<Self>()) return nullptr;
			auto* instance = params.instance ? params.instance : reinterpret_cast<Instance*>(&::__ImageBase);
			Wnd* created = Wnd::Create(params.extendedStyle, ClassName<Self>(), params.title,
				params.style, params.x, params.y, params.width, params.height, params.parent,
				params.menu, instance, &self);
			static_cast<WndImpl&>(self).m_wnd_ = created;
			if (created) static_cast<WndImpl&>(self).zorder_.Attach(created);
			return created;
		}

		template<class Derived>
		[[nodiscard]] static ATOM ClassAtom() noexcept { return WndClassMeta<Derived>::atom; }
		template<class Derived>
		[[nodiscard]] static INT SelfOffset() noexcept { return WndClassMeta<Derived>::selfOffset; }

		template<class Self>
		static LRESULT __stdcall WindowProc(Wnd* wnd, UINT message, WPARAM wp, LPARAM lp) noexcept
		{
			Self* self = nullptr;
			if (message == WM_NCCREATE)
			{
				auto* create = reinterpret_cast<CREATESTRUCTW*>(lp);
				self = create ? static_cast<Self*>(create->createParameters) : nullptr;
				if (!self) return 0;
				SetWindowLongPtrW(wnd, WndClassMeta<Self>::selfOffset, reinterpret_cast<LONG_PTR>(self));
				static_cast<WndImpl&>(*self).m_wnd_ = wnd;
			}
			else
				self = reinterpret_cast<Self*>(GetWindowLongPtrW(wnd, WndClassMeta<Self>::selfOffset));

			if (!self)
				return WndClassMeta<Self>::originalWndProc
					? CallWindowProcW(WndClassMeta<Self>::originalWndProc, wnd, message, wp, lp)
					: DefWindowProcW(wnd, message, wp, lp);

			if (message == WM_CW32_GET_CHILD_NOTIFY_LIST)
				return reinterpret_cast<LRESULT>(&static_cast<WndImpl&>(*self).m_childNotify_);

			if (auto* context = detail::PreviewContextFor(wnd, message))
			{
				const UINT original = detail::PreviewOriginalMessage(wnd, message);
				const MsgResult preview = detail::MessageDispatch<Self, Messages>::InvokePreview(*self, wnd, original, wp, lp);
				if (preview.handled) { context->handled = true; context->result = preview.value; }
				return preview.value;
			}

			const MsgResult result = detail::MessageDispatch<Self, Messages>::Invoke(*self, wnd, message, wp, lp);
			if (auto* context = detail::NormalContextFor(wnd, message))
				{ context->handled = result.handled; context->result = result.value; }
			const bool childHandled = IsChildNotifyMessage(message) &&
				static_cast<WndImpl&>(*self).m_childNotify_.Dispatch(
					ChildNotifySender(message, wp, lp), message, wp, lp);
			LRESULT value = result.value;
			if (WndClassMeta<Self>::originalWndProc)
			{
				if ((!result.handled && !childHandled) || message == WM_NCDESTROY)
					value = CallWindowProcW(WndClassMeta<Self>::originalWndProc, wnd, message, wp, lp);
			}
			else if (!result.handled && !childHandled)
				value = DefWindowProcW(wnd, message, wp, lp);

			if (message == WM_NCDESTROY)
			{
				static_cast<WndImpl&>(*self).m_childNotify_.Clear();
				static_cast<WndImpl&>(*self).zorder_.Detach();
				SetWindowLongPtrW(wnd, WndClassMeta<Self>::selfOffset, 0);
				static_cast<WndImpl&>(*self).m_wnd_ = nullptr;
			}
			return value;
		}
	};

	template<auto BaseClassName, class Messages = DefaultMessages>
	class RedirectWndImpl : public WndImpl<Messages>
	{
	public:
		template<class Derived>
		[[nodiscard]] static bool ConfigureClass(WNDCLASSEXW& wc) noexcept
		{
			WNDCLASSEXW base{};
			base.cbSize = sizeof(WNDCLASSEXW);
			if (!GetClassInfoExW(nullptr, BaseClassName.data(), &base) || !base.lpfnWndProc) return false;
			const auto* className = wc.lpszClassName;
			const auto offset = static_cast<INT>((static_cast<std::size_t>(base.cbWndExtra) + alignof(void*) - 1) & ~(alignof(void*) - 1));
			WndClassMeta<Derived>::selfOffset = offset;
			WndClassMeta<Derived>::originalWndProc = base.lpfnWndProc;
			wc = base;
			wc.cbSize = sizeof(WNDCLASSEXW);
			wc.lpszClassName = className;
			wc.lpfnWndProc = &WndImpl<Messages>::template WindowProc<Derived>;
			wc.cbWndExtra = offset + static_cast<INT>(sizeof(void*));
			wc.hInstance = reinterpret_cast<Instance*>(&::__ImageBase);
			return true;
		}
	};

	template<class Messages = DefaultMessages>
	class VirtualWndImpl
	{
		alignas(64) VirtualWnd m_vwnd_{};
		ChildNotifyHookList m_childNotify_{};
		template<class Self>
		static LRESULT __stdcall VirtualWindowProc(VirtualWnd* node, UINT message, WPARAM wp, LPARAM lp) noexcept
		{
			if (!node || !node->self) return 0;
			auto& self = *static_cast<Self*>(node->self);
			auto* wnd = static_cast<Wnd*>(*node);
			if (message == WM_CW32_GET_CHILD_NOTIFY_LIST)
				return reinterpret_cast<LRESULT>(&static_cast<VirtualWndImpl&>(self).m_childNotify_);
			if (auto* context = detail::PreviewContextFor(wnd, message))
			{
				const UINT original = detail::PreviewOriginalMessage(wnd, message);
				const MsgResult preview = detail::MessageDispatch<Self, Messages>::InvokePreview(self, wnd, original, wp, lp);
				if (preview.handled) { context->handled = true; context->result = preview.value; }
				return preview.value;
			}
			const auto result = detail::MessageDispatch<Self, Messages>::Invoke(self, wnd, message, wp, lp);
			if (auto* context = detail::NormalContextFor(wnd, message))
				{ context->handled = result.handled; context->result = result.value; }
			const bool childHandled = IsChildNotifyMessage(message) &&
				static_cast<VirtualWndImpl&>(self).m_childNotify_.Dispatch(
					ChildNotifySender(message, wp, lp), message, wp, lp);
			return (result.handled || childHandled) ? result.value : 0;
		}
		template<class Self>
		static void Initialize(Self& self) noexcept
		{
			self.m_vwnd_.self = &self;
			self.m_vwnd_.proc = &VirtualWindowProc<Self>;
			self.m_vwnd_.typeAtom = WndClassMeta<Self>::atom;
			self.m_vwnd_.typeToken = &detail::virtual_window_type_token<Self>;
		}
	public:
		VirtualWndImpl() noexcept = default;
		~VirtualWndImpl() noexcept
		{
			m_childNotify_.Clear();
			if (!m_vwnd_.promotedHwnd && m_vwnd_.zorderHost)
				(void)m_vwnd_.zorderHost->UnregisterVirtualSibling(m_vwnd_);
		}
		[[nodiscard]] ChildNotifyHookList& ChildNotifyHooks() noexcept { return m_childNotify_; }
		[[nodiscard]] const ChildNotifyHookList& ChildNotifyHooks() const noexcept { return m_childNotify_; }
		VirtualWndImpl(const VirtualWndImpl&) = delete;
		VirtualWndImpl& operator=(const VirtualWndImpl&) = delete;
		template<class Self>
		operator Wnd*(this Self& self) noexcept
		{
			Initialize(self);
			return static_cast<Wnd*>(self.m_vwnd_);
		}
		template<class Self>
		operator IWnd&(this Self& self) noexcept
		{
			Initialize(self);
			return static_cast<IWnd&>(self.m_vwnd_);
		}
	};

	template<class Derived>
	[[nodiscard]] Derived* Wnd::As() noexcept
	{
		const auto raw = reinterpret_cast<ULONG_PTR>(this);
		if (raw & 1u)
		{
			auto* node = reinterpret_cast<VirtualWnd*>(raw & ~ULONG_PTR{1});
			return node && node->self && node->typeToken == &detail::virtual_window_type_token<Derived>
				? static_cast<Derived*>(node->self) : nullptr;
		}
		if (GetClassWord(this, GCW_ATOM) != WndClassMeta<Derived>::atom) return nullptr;
		return reinterpret_cast<Derived*>(GetWindowLongPtrW(this, WndClassMeta<Derived>::selfOffset));
	}
	template<class Derived>
	[[nodiscard]] const Derived* Wnd::As() const noexcept
		{ return const_cast<Wnd*>(this)->template As<Derived>(); }

	template<class Derived>
	[[nodiscard]] Derived* IWnd::As() noexcept
	{
		if (IsVirtual())
		{
			auto* node = AsVirtual();
			return node && node->self && node->typeToken == &detail::virtual_window_type_token<Derived>
				? static_cast<Derived*>(node->self) : nullptr;
		}
		auto* wnd = AsHwnd();
		return wnd ? wnd->template As<Derived>() : nullptr;
	}
	template<class Derived>
	[[nodiscard]] const Derived* IWnd::As() const noexcept
		{ return const_cast<IWnd*>(this)->template As<Derived>(); }
}
