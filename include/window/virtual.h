#pragma once

#include "handle.h"
#include "../types.h"

#include <cstddef>
#include <cstdint>
#include <new>

namespace cw32::window
{
	struct VirtualWnd;

	struct VirtualWindowArena
	{
		std::byte* begin{};
		std::size_t capacity{};
		std::size_t used{};

		[[nodiscard]] void* allocate(std::size_t size, std::size_t alignment) noexcept
		{
			if (!begin || used > capacity || alignment == 0 || (alignment & (alignment - 1)) != 0)
				return nullptr;

			const auto base = reinterpret_cast<ULONG_PTR>(begin);
			const auto current = base + used;
			const auto aligned = (current + alignment - 1) & ~(static_cast<ULONG_PTR>(alignment) - 1);
			const auto padding = static_cast<std::size_t>(aligned - current);
			if (padding > capacity - used || size > capacity - used - padding)
				return nullptr;

			used += padding + size;
			return reinterpret_cast<void*>(aligned);
		}

		template<class T, class... Args>
		[[nodiscard]] T* create(Args&&... args) noexcept
		{
			void* memory = allocate(sizeof(T), alignof(T));
			return memory ? ::new (memory) T(static_cast<Args&&>(args)...) : nullptr;
		}
	};

	struct alignas(64) VirtualWnd
	{
		Wnd* parent{};
		VirtualWnd* firstChild{};
		VirtualWnd* nextSibling{};
		VirtualWnd* previousSibling{};
		RECT bounds{};
		void* userData{};
		Wnd* promotedHandle{};
		ULONG_PTR identity{};
		UINT flags{};
		UINT generation{};

		static constexpr UINT promoted = 1u << 0;
		static constexpr UINT destroying = 1u << 1;

		[[nodiscard]] Wnd* handle() noexcept
		{
			return is_promoted() ? promotedHandle : tag_virtual(this);
		}

		[[nodiscard]] const Wnd* handle() const noexcept
		{
			return is_promoted() ? promotedHandle : tag_virtual(const_cast<VirtualWnd*>(this));
		}
		[[nodiscard]] bool is_promoted() const noexcept { return (flags & promoted) != 0; }

		[[nodiscard]] bool attach(Wnd* newParent) noexcept
		{
			if (!newParent || newParent == handle() || (flags & destroying))
				return false;
			if (parent == newParent)
				return true;
			if (parent)
				detach();

			parent = newParent;
			if (is_virtual(newParent))
			{
				auto* owner = static_cast<VirtualWnd*>(untag_virtual(newParent));
				nextSibling = owner->firstChild;
				if (nextSibling)
					nextSibling->previousSibling = this;
				owner->firstChild = this;
			}
			return true;
		}

		void detach() noexcept
		{
			if (parent && is_virtual(parent))
			{
				auto* owner = static_cast<VirtualWnd*>(untag_virtual(parent));
				if (previousSibling)
					previousSibling->nextSibling = nextSibling;
				else if (owner->firstChild == this)
					owner->firstChild = nextSibling;
				if (nextSibling)
					nextSibling->previousSibling = previousSibling;
			}
			parent = nullptr;
			nextSibling = nullptr;
			previousSibling = nullptr;
		}

		template<class PromoteFn>
		[[nodiscard]] bool Promote(PromoteFn&& createNative) noexcept
		{
			if (is_promoted())
				return true;
			if (flags & destroying)
				return false;

			Wnd* native = createNative(*this, parent);
			if (!native || is_virtual(native))
				return false;
			promotedHandle = native;
			flags |= promoted;
			++generation;
			return true;
		}

		template<class DemoteFn>
		[[nodiscard]] bool Demote(bool force, DemoteFn&& destroyNative) noexcept
		{
			if (!is_promoted())
				return true;
			if (!force && firstChild)
				return false;
			if (!destroyNative(promotedHandle, *this, force))
				return false;
			promotedHandle = nullptr;
			flags &= ~promoted;
			++generation;
			return true;
		}
	};

	static_assert(alignof(VirtualWnd) == 64);
	static_assert(sizeof(VirtualWnd) % 64 == 0);
}
