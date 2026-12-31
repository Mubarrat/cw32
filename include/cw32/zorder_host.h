#pragma once

#include "routed_event.h"
#include "virtual_wnd.h"
#include "../com/abi.h"

#include <array>
#include <cstddef>

namespace cw32
{
	inline constexpr std::size_t zorder_host_capacity = 64;

	[[nodiscard]] inline bool ContainsPoint(const RECT& bounds, INT x, INT y) noexcept
	{
		return x >= bounds.left && x < bounds.right && y >= bounds.top && y < bounds.bottom;
	}

	[[nodiscard]] inline VirtualWnd* HitTestForegroundVWnd(VirtualWnd* firstHigherSibling,
		INT hostX, INT hostY) noexcept
	{
		for (auto* current = firstHigherSibling; current; current = current->nextSibling)
			if ((current->style & ws_visible) != 0 && !current->promotedHwnd &&
				ContainsPoint(current->bounds, hostX, hostY))
				return current;
		return nullptr;
	}

	class ZOrderHost
	{
		struct Entry
		{
			VirtualWnd* virtualWindow{};
			Wnd* nativeWindow{};
			WNDPROC previousProcedure{};
		};

		Wnd* host_{};
		std::array<Entry, zorder_host_capacity> order_{};
		std::size_t count_{};
		com::abi::IDCompositionDevice* device_{};
		com::abi::IDCompositionTarget* target_{};
		com::abi::IDCompositionVisual* hostVisual_{};
		com::abi::IDCompositionVisual* backgroundVisual_{};
		com::abi::IDCompositionVisual* foregroundVisual_{};
		com::abi::IDCompositionSurface* backgroundSurface_{};
		com::abi::IDCompositionSurface* foregroundSurface_{};
		RECT foregroundDirty_{};
		bool hasForegroundDirty_{};
		inline static constexpr WCHAR propertyName_[] = L"cw32.ZOrderHost";

		static void Release(com::IUnknown*& value) noexcept
		{
			if (value) value->Release();
			value = nullptr;
		}

		template<class T>
		static void Release(T*& value) noexcept
		{
			if (value) value->Release();
			value = nullptr;
		}

		[[nodiscard]] bool IsForeground(std::size_t index) const noexcept
		{
			for (std::size_t i = index + 1; i < count_; ++i)
				if (order_[i].nativeWindow)
					return true;
			return false;
		}

		void Insert(Entry entry) noexcept
		{
			if (count_ == order_.size()) return;
			for (std::size_t i = count_; i != 0; --i)
				order_[i] = order_[i - 1];
			order_[0] = entry;
			++count_;
		}

		void MarkForegroundDirty(const RECT& rect) noexcept
		{
			if (!hasForegroundDirty_)
			{
				foregroundDirty_ = rect;
				hasForegroundDirty_ = true;
				return;
			}
			if (rect.left < foregroundDirty_.left) foregroundDirty_.left = rect.left;
			if (rect.top < foregroundDirty_.top) foregroundDirty_.top = rect.top;
			if (rect.right > foregroundDirty_.right) foregroundDirty_.right = rect.right;
			if (rect.bottom > foregroundDirty_.bottom) foregroundDirty_.bottom = rect.bottom;
		}

		[[nodiscard]] Entry* FindNativeEntry(Wnd* window) noexcept
		{
			for (std::size_t i = 0; i < count_; ++i)
				if (order_[i].nativeWindow == window) return &order_[i];
			return nullptr;
		}

		[[nodiscard]] static LRESULT __stdcall NativeChildProc(Wnd* window, UINT message,
			WPARAM wp, LPARAM lp) noexcept
		{
			auto* host = reinterpret_cast<ZOrderHost*>(window->GetProperty(propertyName_));
			return host ? host->DispatchNativeChild(window, message, wp, lp) : 0;
		}

		[[nodiscard]] LRESULT DispatchNativeChild(Wnd* window, UINT message, WPARAM wp, LPARAM lp) noexcept
		{
			auto* entry = FindNativeEntry(window);
			if (!entry || !entry->previousProcedure) return 0;
			const WNDPROC previous = entry->previousProcedure;
			const auto routed = RoutePointerInput(host_, message, wp, lp);
			if (routed.handled) return routed.value;
			const LRESULT result = CallWindowProcW(previous, window, message, wp, lp);
			if (message == 0x0082u)
			{
				window->RemoveProperty(propertyName_);
				for (std::size_t i = 0; i < count_; ++i)
					if (order_[i].nativeWindow == window)
					{
						for (std::size_t j = i + 1; j < count_; ++j) order_[j - 1] = order_[j];
						order_[--count_] = {};
						break;
					}
			}
			return result;
		}

		[[nodiscard]] bool RemoveNativeChild(Wnd* child, bool restoreProcedure) noexcept
		{
			for (std::size_t i = 0; i < count_; ++i)
			{
				if (order_[i].nativeWindow != child) continue;
				if (restoreProcedure && child->Is())
				{
					SetWindowLongPtrW(child, static_cast<INT>(gwlp_wndproc),
						reinterpret_cast<LONG_PTR>(order_[i].previousProcedure));
					child->RemoveProperty(propertyName_);
				}
				for (std::size_t j = i + 1; j < count_; ++j) order_[j - 1] = order_[j];
				order_[--count_] = {};
				return true;
			}
			return false;
		}

	public:
		ZOrderHost() noexcept = default;
		ZOrderHost(const ZOrderHost&) = delete;
		ZOrderHost& operator=(const ZOrderHost&) = delete;
		~ZOrderHost() noexcept { Detach(); }

		void Attach(Wnd* host) noexcept { host_ = host; }
		void Detach() noexcept
		{
			while (count_ != 0)
			{
				if (order_[0].nativeWindow) (void)RemoveNativeChild(order_[0].nativeWindow, true);
				else
				{
					auto* window = order_[0].virtualWindow;
					if (window && !window->promotedHwnd && window->zorderHost == this)
						window->zorderHost = nullptr;
					for (std::size_t i = 1; i < count_; ++i) order_[i - 1] = order_[i];
					order_[--count_] = {};
				}
			}
			host_ = nullptr;
			ResetComposition();
		}

		[[nodiscard]] Wnd* Host() const noexcept { return host_; }
		[[nodiscard]] com::abi::IDCompositionVisual* BackgroundVisual() const noexcept { return backgroundVisual_; }
		[[nodiscard]] com::abi::IDCompositionVisual* ForegroundVisual() const noexcept { return foregroundVisual_; }

		[[nodiscard]] bool RegisterNativeChild(Wnd* child) noexcept
		{
			if (!child || count_ == order_.size()) return false;
			for (std::size_t i = 0; i < count_; ++i)
				if (order_[i].nativeWindow == child) return true;
			if (child->GetProperty(propertyName_)) return false;
			if (!child->SetProperty(propertyName_, reinterpret_cast<KernelObject*>(this))) return false;
			const auto previous = SetWindowLongPtrW(child, static_cast<INT>(gwlp_wndproc),
				reinterpret_cast<LONG_PTR>(&NativeChildProc));
			if (!previous)
			{
				child->RemoveProperty(propertyName_);
				return false;
			}
			Insert({ nullptr, child, reinterpret_cast<WNDPROC>(previous) });
			return true;
		}

		[[nodiscard]] bool UnregisterNativeChild(Wnd* child) noexcept
			{ return RemoveNativeChild(child, true); }

		[[nodiscard]] bool RegisterVirtualSibling(VirtualWnd& window) noexcept
		{
			if (count_ == order_.size()) return false;
			for (std::size_t i = 0; i < count_; ++i)
				if (order_[i].virtualWindow == &window) return true;
			Insert({ &window, nullptr });
			window.hostHwnd = host_;
			if (!window.promotedHwnd) window.zorderHost = this;
			return true;
		}

		[[nodiscard]] bool UnregisterVirtualSibling(VirtualWnd& window) noexcept
		{
			for (std::size_t i = 0; i < count_; ++i)
			{
				if (order_[i].virtualWindow != &window) continue;
				for (std::size_t j = i + 1; j < count_; ++j) order_[j - 1] = order_[j];
				order_[--count_] = {};
				if (!window.promotedHwnd && window.zorderHost == this) window.zorderHost = nullptr;
				return true;
			}
			return false;
		}

		[[nodiscard]] VirtualWnd* HitTest(INT hostX, INT hostY) const noexcept
		{
			for (std::size_t i = 0; i < count_; ++i)
			{
				auto* window = order_[i].virtualWindow;
				if (window && IsForeground(i) && (window->style & ws_visible) != 0 &&
					!window->promotedHwnd && ContainsPoint(window->bounds, hostX, hostY))
					return window;
			}
			return nullptr;
		}

		[[nodiscard]] MsgResult RoutePointerInput(Wnd* root, UINT message, WPARAM wp, LPARAM lp) noexcept
		{
			if (!root || !host_ || (message != WM_NCHITTEST && message != WM_MOUSEMOVE &&
				message != WM_LBUTTONDOWN && message != WM_LBUTTONUP && message != WM_MOUSEWHEEL))
				return MsgResult::Unhandled();
			INT x = GET_X_LPARAM(lp);
			INT y = GET_Y_LPARAM(lp);
			if (message == WM_MOUSEWHEEL || message == WM_NCHITTEST)
			{
				POINT point{ x, y };
				if (!host_->ScreenToClient(&point)) return MsgResult::Unhandled();
				x = point.x;
				y = point.y;
			}
			auto* target = HitTest(x, y);
			return target ? RouteInputEvent(root, static_cast<Wnd*>(*target), message, wp, lp) : MsgResult::Unhandled();
		}

		[[nodiscard]] BOOL InvalidateVirtual(VirtualWnd& window, const RECT* rect) noexcept
		{
			bool foreground = false;
			for (std::size_t i = 0; i < count_; ++i)
				if (order_[i].virtualWindow == &window) { foreground = IsForeground(i); break; }
			if (!foreground) return 0;
			RECT dirty = rect ? *rect : RECT{ 0, 0, window.bounds.right - window.bounds.left,
				window.bounds.bottom - window.bounds.top };
			dirty.left += window.bounds.left;
			dirty.right += window.bounds.left;
			dirty.top += window.bounds.top;
			dirty.bottom += window.bounds.top;
			MarkForegroundDirty(dirty);
			return 1;
		}

		[[nodiscard]] bool TakeForegroundDirty(RECT* rect) noexcept
		{
			if (!rect || !hasForegroundDirty_) return false;
			*rect = foregroundDirty_;
			hasForegroundDirty_ = false;
			return true;
		}

		[[nodiscard]] HRESULT BeginForegroundDraw(void** updateObject, POINT* updateOffset) noexcept
		{
			if (!foregroundSurface_ || !hasForegroundDirty_ || !updateObject || !updateOffset)
				return static_cast<HRESULT>(0x8000FFFFu);
			return foregroundSurface_->BeginDraw(&foregroundDirty_, __uuidof(com::abi::IDXGISurface),
				updateObject, updateOffset);
		}

		[[nodiscard]] HRESULT EndForegroundDraw() noexcept
		{
			if (!foregroundSurface_ || !device_) return static_cast<HRESULT>(0x8000FFFFu);
			const HRESULT result = foregroundSurface_->EndDraw();
			if (com::FAILED(result)) return result;
			hasForegroundDirty_ = false;
			return device_->Commit();
		}

		[[nodiscard]] HRESULT ConfigureComposition(com::abi::IDCompositionDevice* device,
			com::abi::IDCompositionTarget* target, com::abi::IDCompositionVisual* hostVisual,
			UINT width, UINT height) noexcept
		{
			if (!device || !target || !hostVisual || width == 0 || height == 0) return static_cast<HRESULT>(0x80004003u);
			ResetComposition();
			device_ = device; device_->AddRef();
			target_ = target; target_->AddRef();
			hostVisual_ = hostVisual; hostVisual_->AddRef();
			HRESULT result = device_->CreateVisual(&backgroundVisual_);
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = device_->CreateVisual(&foregroundVisual_);
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = device_->CreateSurface(width, height, com::abi::DXGI_FORMAT::B8G8R8A8_UNORM,
				com::abi::DXGI_ALPHA_MODE::PREMULTIPLIED, &backgroundSurface_);
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = device_->CreateSurface(width, height, com::abi::DXGI_FORMAT::B8G8R8A8_UNORM,
				com::abi::DXGI_ALPHA_MODE::PREMULTIPLIED, &foregroundSurface_);
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = backgroundVisual_->SetContent(static_cast<com::IUnknown*>(backgroundSurface_));
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = foregroundVisual_->SetContent(static_cast<com::IUnknown*>(foregroundSurface_));
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = hostVisual_->AddVisual(backgroundVisual_, 0, nullptr);
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = hostVisual_->AddVisual(foregroundVisual_, 1, backgroundVisual_);
			if (com::FAILED(result)) { ResetComposition(); return result; }
			result = target_->SetRoot(hostVisual_);
			if (com::FAILED(result)) { ResetComposition(); return result; }
			return device_->Commit();
		}

		void ResetComposition() noexcept
		{
			if (hostVisual_)
			{
				if (backgroundVisual_) hostVisual_->RemoveVisual(backgroundVisual_);
				if (foregroundVisual_) hostVisual_->RemoveVisual(foregroundVisual_);
			}
			Release(backgroundSurface_);
			Release(foregroundSurface_);
			Release(backgroundVisual_);
			Release(foregroundVisual_);
			Release(hostVisual_);
			Release(target_);
			Release(device_);
		}
	};

	[[nodiscard]] inline BOOL InvalidateForegroundVirtual(VirtualWnd* window, const RECT* rect) noexcept
	{
		return window && window->zorderHost ? window->zorderHost->InvalidateVirtual(*window, rect) : 0;
	}
}
