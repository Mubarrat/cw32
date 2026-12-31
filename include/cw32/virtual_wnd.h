#pragma once

#include "wnd.h"
#include "../kernel32/base.h"
#include "../gdi32/device_context.h"

#include <cstddef>
#include <cstdint>
#include <new>

extern "C" char __ImageBase;

namespace cw32
{
	class ZOrderHost;
	inline constexpr DWORD virtual_mem_commit = 0x1000;
	inline constexpr DWORD virtual_mem_reserve = 0x2000;
	inline constexpr DWORD virtual_mem_release = 0x8000;
	inline constexpr DWORD virtual_page_readwrite = 0x04;
	inline constexpr LONG_PTR gwlp_wndproc = -4;
	inline constexpr LONG_PTR gwlp_userdata = -21;
	inline constexpr DWORD ws_child = 0x40000000u;
	inline constexpr DWORD ws_popup = 0x80000000u;
	inline constexpr DWORD ws_visible = 0x10000000u;
	inline constexpr DWORD ws_ex_noredirectionbitmap = 0x00200000u;
	inline constexpr UINT wm_showwindow = 0x0018u;
	inline constexpr UINT wm_size = 0x0005u;

	struct VirtualWnd;
	using VirtualProc = LRESULT (__stdcall*)(VirtualWnd*, UINT, WPARAM, LPARAM) noexcept;

	struct alignas(64) VirtualWnd
	{
		VirtualProc proc{};
		void* self{};
		union
		{
			WNDPROC previousProc{};
			ZOrderHost* zorderHost;
		};
		const void* typeToken{};
		Wnd* hostHwnd{};
		Wnd* promotedHwnd{};
		VirtualWnd* parent{};
		VirtualWnd* firstChild{};
		VirtualWnd* nextSibling{};
		RECT bounds{};
		DWORD style{};
		INT savedDc{};
		ATOM typeAtom{};
		bool requiresHwnd{};

		[[nodiscard]] operator Wnd*() noexcept
		{
			return reinterpret_cast<Wnd*>(reinterpret_cast<ULONG_PTR>(this) | 1u);
		}

		[[nodiscard]] operator IWnd&() noexcept
		{
			return *reinterpret_cast<IWnd*>(reinterpret_cast<ULONG_PTR>(this) | 1u);
		}

		void AppendChild(VirtualWnd& child) noexcept
		{
			if (&child == this) return;
			for (auto* ancestor = this; ancestor; ancestor = ancestor->parent)
				if (ancestor == &child) return;
			child.RemoveChild();
			child.parent = this;
			child.nextSibling = nullptr;
			if (!firstChild)
			{
				firstChild = &child;
				return;
			}
			auto* tail = firstChild;
			while (tail->nextSibling)
				tail = tail->nextSibling;
			tail->nextSibling = &child;
		}

		void RemoveChild() noexcept
		{
			if (!parent)
				return;
			auto** link = &parent->firstChild;
			while (*link && *link != this)
				link = &(*link)->nextSibling;
			if (*link == this)
				*link = nextSibling;
			parent = nullptr;
			nextSibling = nullptr;
		}

		void SetParentVirtual(VirtualWnd* value) noexcept
		{
			if (value)
				value->AppendChild(*this);
			else
				RemoveChild();
		}

		[[nodiscard]] bool Promote() noexcept;
		[[nodiscard]] bool CanDemoteSubtree() const noexcept
		{
			if (requiresHwnd)
				return false;
			for (auto* child = firstChild; child; child = child->nextSibling)
				if (!child->CanDemoteSubtree())
					return false;
			return true;
		}
		[[nodiscard]] bool Demote(bool force = false) noexcept;
		static LRESULT __stdcall PromotedWndProc(Wnd* window, UINT message, WPARAM wParam, LPARAM lParam) noexcept;
	};

	[[nodiscard]] BOOL InvalidateForegroundVirtual(VirtualWnd* window, const RECT* rect) noexcept;

	// The requested field set cannot fit in one 64-byte line on 64-bit:
	// seven pointers + RECT + scalar state already require 84 bytes before
	// alignment. Keep the node cache-line aligned and use two lines.
	static_assert(alignof(VirtualWnd) == 64);
	static_assert(sizeof(VirtualWnd) <= (sizeof(void*) == 8 ? 128 : 64));
	static_assert(std::is_trivially_destructible_v<VirtualWnd>);

	class VirtualWndArena
	{
		void* memory_{};
		SIZE_T capacity_{};
		SIZE_T offset_{};

	public:
		VirtualWndArena() = default;
		VirtualWndArena(const VirtualWndArena&) = delete;
		VirtualWndArena& operator=(const VirtualWndArena&) = delete;
		~VirtualWndArena() noexcept { Reset(); }

		[[nodiscard]] bool Reserve(SIZE_T bytes) noexcept
		{
			if (memory_ || bytes == 0)
				return false;
			memory_ = Memory::VirtualAlloc(nullptr, bytes, virtual_mem_reserve | virtual_mem_commit, virtual_page_readwrite);
			if (!memory_)
				return false;
			capacity_ = bytes;
			offset_ = 0;
			return true;
		}

		[[nodiscard]] void* AllocateBytes(SIZE_T bytes, SIZE_T alignment = alignof(void*)) noexcept
		{
			if (!memory_ || bytes == 0 || alignment == 0) return nullptr;
			const auto mask = alignment - 1u;
			if ((alignment & mask) != 0) return nullptr;
			const auto aligned = (offset_ + mask) & ~mask;
			if (aligned > capacity_ || bytes > capacity_ - aligned) return nullptr;
			void* result = static_cast<std::byte*>(memory_) + aligned;
			offset_ = aligned + bytes;
			return result;
		}

		[[nodiscard]] VirtualWnd* Allocate() noexcept
		{
			if (!memory_)
				return nullptr;
			const auto aligned = (offset_ + 63u) & ~SIZE_T{63u};
			if (aligned > capacity_ || sizeof(VirtualWnd) > capacity_ - aligned)
				return nullptr;
			auto* node = ::new (static_cast<std::byte*>(memory_) + aligned) VirtualWnd{};
			offset_ = aligned + sizeof(VirtualWnd);
			return node;
		}

		void Reset() noexcept
		{
			if (memory_)
				Memory::VirtualFree(memory_, 0, virtual_mem_release);
			memory_ = nullptr;
			capacity_ = 0;
			offset_ = 0;
		}

		[[nodiscard]] SIZE_T Capacity() const noexcept { return capacity_; }
		[[nodiscard]] SIZE_T Used() const noexcept { return offset_; }
	};

	// User32/GDI imports are only called with untagged native handles.
	#if defined(_M_IX86)
	CW32_IMPORT(LONG_PTR, GetWindowLongPtrW, GetWindowLongW, 8, (Wnd* window, INT index));
	CW32_IMPORT(LONG_PTR, SetWindowLongPtrW, SetWindowLongW, 12, (Wnd* window, INT index, LONG_PTR value));
	#else
	CW32_IMPORT(LONG_PTR, GetWindowLongPtrW, GetWindowLongPtrW, 8, (Wnd* window, INT index));
	CW32_IMPORT(LONG_PTR, SetWindowLongPtrW, SetWindowLongPtrW, 12, (Wnd* window, INT index, LONG_PTR value));
	#endif
	CW32_IMPORT(LRESULT, CallWindowProcW, CallWindowProcW, 20, (WNDPROC procedure, Wnd* window, UINT message, WPARAM wParam, LPARAM lParam));
	CW32_IMPORT(INT, IntersectClipRect, IntersectClipRect, 20, (DeviceContext* dc, INT left, INT top, INT right, INT bottom));

	inline VirtualWnd* IWnd::AsVirtual() noexcept
	{
		return IsVirtual() ? reinterpret_cast<VirtualWnd*>(reinterpret_cast<ULONG_PTR>(this) & ~ULONG_PTR{1u}) : nullptr;
	}
	inline const VirtualWnd* IWnd::AsVirtual() const noexcept
	{
		return IsVirtual() ? reinterpret_cast<const VirtualWnd*>(reinterpret_cast<ULONG_PTR>(this) & ~ULONG_PTR{1u}) : nullptr;
	}
	inline Wnd* IWnd::AsHwnd() noexcept
	{
		if (auto* vw = AsVirtual())
			return vw->promotedHwnd ? vw->promotedHwnd : vw->hostHwnd;
		return reinterpret_cast<Wnd*>(reinterpret_cast<ULONG_PTR>(this) & ~ULONG_PTR{1u});
	}

	inline BOOL IWnd::Show(INT command) noexcept
	{
		if (!IsVirtual()) return AsHwnd()->Show(command);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->Show(command);
		if (command == 0) vw->style &= ~ws_visible; else vw->style |= ws_visible;
		if (vw->proc) vw->proc(vw, wm_showwindow, command != 0, 0);
		if (vw->hostHwnd) return reinterpret_cast<IWnd*>(vw->hostHwnd)->InvalidateRect(&vw->bounds, 0);
		return 1;
	}
	inline BOOL IWnd::InvalidateRect(const RECT* rect, BOOL erase) noexcept
	{
		if (!IsVirtual()) return AsHwnd()->InvalidateRect(rect, erase);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->InvalidateRect(rect, erase);
		if (vw->zorderHost && InvalidateForegroundVirtual(vw, rect)) return 1;
		if (!vw->hostHwnd) return 0;
		RECT dirty = rect ? *rect : RECT{0, 0, vw->bounds.right - vw->bounds.left, vw->bounds.bottom - vw->bounds.top};
		dirty.left += vw->bounds.left; dirty.right += vw->bounds.left;
		dirty.top += vw->bounds.top; dirty.bottom += vw->bounds.top;
		return reinterpret_cast<IWnd*>(vw->hostHwnd)->InvalidateRect(&dirty, erase);
	}
	inline BOOL IWnd::GetClientRect(RECT* rect) noexcept
	{
		if (!rect) return 0;
		if (!IsVirtual()) return AsHwnd()->GetClientRect(rect);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->GetClientRect(rect);
		*rect = {0, 0, vw->bounds.right - vw->bounds.left, vw->bounds.bottom - vw->bounds.top};
		return 1;
	}
	inline BOOL IWnd::GetRect(RECT* rect) noexcept
	{
		if (!rect) return 0;
		if (!IsVirtual()) return AsHwnd()->GetRect(rect);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->GetRect(rect);
		*rect = vw->bounds; return 1;
	}
	inline Wnd* IWnd::GetParent() noexcept
	{
		if (!IsVirtual()) return AsHwnd()->GetParent();
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->GetParent();
		return vw->parent ? static_cast<Wnd*>(*vw->parent) : vw->hostHwnd;
	}
	inline Wnd* IWnd::SetParent(Wnd* value) noexcept
	{
		if (!IsVirtual()) return AsHwnd()->SetParent(value);
		auto* vw = AsVirtual();
		Wnd* previous = vw->parent ? static_cast<Wnd*>(*vw->parent) : vw->hostHwnd;
		if (value && (reinterpret_cast<ULONG_PTR>(value) & 1u))
		{
			auto* virtualParent = reinterpret_cast<VirtualWnd*>(reinterpret_cast<ULONG_PTR>(value) & ~ULONG_PTR{1u});
			if (!vw->promotedHwnd)
			{
				virtualParent->AppendChild(*vw);
				return previous;
			}
			if (!virtualParent->promotedHwnd && !virtualParent->Promote()) return nullptr;
			virtualParent->AppendChild(*vw);
			value = virtualParent->promotedHwnd;
		}
		else
		{
			vw->RemoveChild();
			vw->hostHwnd = value;
		}
		if (vw->promotedHwnd) return vw->promotedHwnd->SetParent(value);
		return previous;
	}

	inline LRESULT IWnd::SendMessageW(UINT message, WPARAM wp, LPARAM lp) noexcept
	{
		if (!IsVirtual()) return AsHwnd()->SendMessageW(message, wp, lp);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->SendMessageW(message, wp, lp);
		if (message == 0x0003u) // WM_MOVE
		{ vw->bounds.left = static_cast<INT>(static_cast<short>(lp & 0xffff)); vw->bounds.top = static_cast<INT>(static_cast<short>((lp >> 16) & 0xffff)); }
		else if (message == 0x0005u) // WM_SIZE
		{ vw->bounds.right = vw->bounds.left + static_cast<INT>(lp & 0xffff); vw->bounds.bottom = vw->bounds.top + static_cast<INT>((lp >> 16) & 0xffff); }
		return vw->proc ? vw->proc(vw, message, wp, lp) : 0;
	}
	inline BOOL IWnd::PostMessageW(UINT message, WPARAM wp, LPARAM lp) noexcept
	{
		if (!IsVirtual()) return AsHwnd()->PostMessage(message, wp, lp);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->PostMessageW(message, wp, lp);
		if (!vw->proc) return 0;
		vw->proc(vw, message, wp, lp);
		return 1;
	}
	inline DeviceContext* IWnd::BeginPaint(PAINTSTRUCT* paint) noexcept
	{
		if (!paint) return nullptr;
		if (!IsVirtual()) return AsHwnd()->BeginPaint(paint);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->BeginPaint(paint);
		if (!vw->hostHwnd) return nullptr;
		auto* dc = vw->hostHwnd->GetDC();
		if (!dc) return nullptr;
		vw->savedDc = dc->SaveDC();
		if (!vw->savedDc)
		{
			vw->hostHwnd->ReleaseDC(dc);
			return nullptr;
		}
		IntersectClipRect(dc, vw->bounds.left, vw->bounds.top, vw->bounds.right, vw->bounds.bottom);
		dc->SetViewportOrgEx(vw->bounds.left, vw->bounds.top, nullptr);
		paint->hdc = dc; paint->fErase = 0;
		paint->rcPaint = {0, 0, vw->bounds.right - vw->bounds.left, vw->bounds.bottom - vw->bounds.top};
		paint->fRestore = 0; paint->fIncUpdate = 0;
		return dc;
	}
	inline BOOL IWnd::EndPaint(const PAINTSTRUCT* paint) noexcept
	{
		if (!paint) return 0;
		if (!IsVirtual()) return AsHwnd()->EndPaint(paint);
		auto* vw = AsVirtual();
		if (vw->promotedHwnd) return reinterpret_cast<IWnd*>(vw->promotedHwnd)->EndPaint(paint);
		if (!vw->hostHwnd || !paint->hdc) return 0;
		const BOOL restored = paint->hdc->RestoreDC(vw->savedDc);
		const INT released = vw->hostHwnd->ReleaseDC(paint->hdc);
		return restored && released;
	}

	inline DeviceContext* IWnd::GetDC() noexcept
	{
		if (!IsVirtual()) return AsHwnd()->GetDC();
		auto* vw = AsVirtual();
		return vw->promotedHwnd ? vw->promotedHwnd->GetDC() : (vw->hostHwnd ? vw->hostHwnd->GetDC() : nullptr);
	}
	inline INT IWnd::ReleaseDC(DeviceContext* dc) noexcept
	{
		if (!IsVirtual()) return AsHwnd()->ReleaseDC(dc);
		auto* vw = AsVirtual();
		return vw->promotedHwnd ? vw->promotedHwnd->ReleaseDC(dc) : (vw->hostHwnd ? vw->hostHwnd->ReleaseDC(dc) : 0);
	}

	inline LRESULT __stdcall VirtualWnd::PromotedWndProc(Wnd* window, UINT message, WPARAM wp, LPARAM lp) noexcept
	{
		auto* self = reinterpret_cast<VirtualWnd*>(GetWindowLongPtrW(window, static_cast<INT>(gwlp_userdata)));
		if (!self) return 0;
		if (self->proc) return self->proc(self, message, wp, lp);
		return self->previousProc ? CallWindowProcW(self->previousProc, window, message, wp, lp) : 0;
	}

	inline bool VirtualWnd::Promote() noexcept
	{
		if (promotedHwnd) return true;
		if (parent && !parent->promotedHwnd && !parent->Promote()) return false;
		Wnd* realParent = parent ? parent->promotedHwnd : hostHwnd;
		if (!realParent) return false;
		static constexpr WCHAR staticClass[] = L"STATIC";
		auto* instance = reinterpret_cast<Instance*>(&::__ImageBase);
		const DWORD nativeStyle = (style & ~ws_popup) | ws_child;
		auto* created = Wnd::Create(ws_ex_noredirectionbitmap, staticClass, nullptr, nativeStyle,
			bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top,
			realParent, nullptr, instance, this);
		if (!created) return false;
		const auto previous = SetWindowLongPtrW(created, static_cast<INT>(gwlp_wndproc), reinterpret_cast<LONG_PTR>(&PromotedWndProc));
		if (!previous)
		{
			created->Destroy();
			return false;
		}
		previousProc = reinterpret_cast<WNDPROC>(previous);
		SetWindowLongPtrW(created, static_cast<INT>(gwlp_userdata), reinterpret_cast<LONG_PTR>(this));
		promotedHwnd = created;
		for (auto* child = firstChild; child; child = child->nextSibling)
			if (child->promotedHwnd) reinterpret_cast<IWnd*>(child->promotedHwnd)->SetParent(promotedHwnd);
		return true;
	}

	inline bool VirtualWnd::Demote(bool force) noexcept
	{
		if (!promotedHwnd) return true;
		if (!force && !CanDemoteSubtree()) return false;
		for (auto* child = firstChild; child; child = child->nextSibling)
		{
			// A forced parent demotion must not destroy a descendant that
			// explicitly requires a native HWND. Keep that subtree native and
			// detach its root instead.
			if (child->CanDemoteSubtree() && child->Demote(force)) continue;
			if (child->promotedHwnd)
			{
				const auto oldStyle = GetWindowLongPtrW(child->promotedHwnd,  -16);
				SetWindowLongPtrW(child->promotedHwnd, -16, (oldStyle & ~static_cast<LONG_PTR>(ws_child)) | ws_popup);
				reinterpret_cast<IWnd*>(child->promotedHwnd)->SetParent(nullptr);
				child->hostHwnd = nullptr;
			}
		}
		RECT screen{};
		if (reinterpret_cast<IWnd*>(promotedHwnd)->GetRect(&screen))
		{
			if (hostHwnd)
			{
				POINT topLeft{screen.left, screen.top};
				// ScreenToClient is a direct User32 import on the host facade.
				hostHwnd->ScreenToClient(&topLeft);
				bounds.left = topLeft.x; bounds.top = topLeft.y;
				bounds.right = bounds.left + screen.right - screen.left;
				bounds.bottom = bounds.top + screen.bottom - screen.top;
			}
			else bounds = screen;
		}
		SetWindowLongPtrW(promotedHwnd, static_cast<INT>(gwlp_wndproc), reinterpret_cast<LONG_PTR>(previousProc));
		SetWindowLongPtrW(promotedHwnd, static_cast<INT>(gwlp_userdata), 0);
		promotedHwnd->Destroy();
		promotedHwnd = nullptr;
		previousProc = nullptr;
		if (hostHwnd) reinterpret_cast<IWnd*>(hostHwnd)->InvalidateRect(&bounds, 0);
		return true;
	}
}
