#pragma once

#include "wnd_impl.h"

#include <concepts>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace cw32
{
	template<typename Model, typename View>
	struct TemplateMap
	{
		using ModelType = Model;
		using ViewType = View;
	};

	template<auto Key, typename T>
	struct Resource
	{
		using KeyType = decltype(Key);
		using ValueType = T;
		inline static constexpr auto key = Key;
		T value{};
	};

	namespace detail
	{
		template<auto Left, auto Right>
		[[nodiscard]] consteval bool SameResourceKey() noexcept
		{
			using LeftType = decltype(Left);
			using RightType = decltype(Right);
			if constexpr (!std::same_as<LeftType, RightType>)
				return false;
			else if constexpr (requires { { Left == Right } -> std::convertible_to<bool>; })
				return static_cast<bool>(Left == Right);
			else
				return false;
		}
	}

	template<typename... Entries>
	class ResourceScope
	{
		std::tuple<Entries...> m_entries{};

		template<class Model, std::size_t I>
		[[nodiscard]] static consteval bool EntryMapsModel() noexcept
		{
			using Entry = std::tuple_element_t<I, std::tuple<Entries...>>;
			if constexpr (requires { typename Entry::ModelType; typename Entry::ViewType; })
				return std::same_as<typename Entry::ModelType, Model>;
			else
				return false;
		}

		template<class Model, std::size_t... I>
		[[nodiscard]] static consteval std::size_t FindViewIndex(std::index_sequence<I...>) noexcept
		{
			std::size_t result = sizeof...(Entries);
			bool found = false;
			(([&]
			{
				if (!found && EntryMapsModel<Model, I>())
				{
					result = I;
					found = true;
				}
			}()), ...);
			return result;
		}

		template<auto Key, std::size_t I>
		[[nodiscard]] static consteval bool EntryHasKey() noexcept
		{
			using Entry = std::tuple_element_t<I, std::tuple<Entries...>>;
			if constexpr (requires { typename Entry::KeyType; Entry::key; })
				return detail::SameResourceKey<Entry::key, Key>();
			else
				return false;
		}

		template<auto Key, std::size_t... I>
		[[nodiscard]] static consteval std::size_t FindResourceIndex(std::index_sequence<I...>) noexcept
		{
			std::size_t result = sizeof...(Entries);
			bool found = false;
			(([&]
			{
				if (!found && EntryHasKey<Key, I>())
				{
					result = I;
					found = true;
				}
			}()), ...);
			return result;
		}

	public:
		ResourceScope() noexcept = default;
		explicit ResourceScope(Entries... entries) noexcept(
			(std::is_nothrow_move_constructible_v<Entries> && ...))
			: m_entries(std::move(entries)...) {}
		ResourceScope(const ResourceScope&) = delete;
		ResourceScope& operator=(const ResourceScope&) = delete;

		template<class Model, class FallbackScope = void>
		[[nodiscard]] static consteval auto ResolveViewType() noexcept
		{
			constexpr std::size_t index = FindViewIndex<Model>(
				std::make_index_sequence<sizeof...(Entries)>{});
			if constexpr (index < sizeof...(Entries))
			{
				using Entry = std::tuple_element_t<index, std::tuple<Entries...>>;
				return TemplateMap<Model, typename Entry::ViewType>{};
			}
			else if constexpr (!std::is_void_v<FallbackScope>)
			{
				return FallbackScope::template ResolveViewType<Model>();
			}
			else
			{
				static_assert(index < sizeof...(Entries),
					"ResourceScope has no TemplateMap mapping for the requested model");
				return TemplateMap<Model, void>{};
			}
		}

		template<class Model, class FallbackScope = void, class... Args>
		[[nodiscard]] static auto InstantiateView(const Model& model, Args&&... args) noexcept(
			std::is_nothrow_constructible_v<
				typename decltype(ResolveViewType<Model, FallbackScope>())::ViewType,
				const Model&, Args...>)
		{
			using View = typename decltype(ResolveViewType<Model, FallbackScope>())::ViewType;
			return View(model, std::forward<Args>(args)...);
		}

		template<auto Key>
		[[nodiscard]] auto& Get() noexcept
		{
			constexpr std::size_t index = FindResourceIndex<Key>(
				std::make_index_sequence<sizeof...(Entries)>{});
			static_assert(index < sizeof...(Entries), "ResourceScope has no resource with that key");
			return std::get<index>(m_entries).value;
		}

		template<auto Key>
		[[nodiscard]] const auto& Get() const noexcept
		{
			constexpr std::size_t index = FindResourceIndex<Key>(
				std::make_index_sequence<sizeof...(Entries)>{});
			static_assert(index < sizeof...(Entries), "ResourceScope has no resource with that key");
			return std::get<index>(m_entries).value;
		}
	};

	template<class... Entries>
	ResourceScope(Entries...) -> ResourceScope<Entries...>;
}
