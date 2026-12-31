#pragma once

#include "property.h"
#include "wnd_impl.h"

#include <array>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace cw32
{
	template<fixed_string Name>
	struct ThemeMoniker
	{
		static constexpr fixed_string name = Name;
	};

	inline constexpr fixed_string fluent_dark_key{ "FluentDark" };
	inline constexpr fixed_string fluent_light_key{ "FluentLight" };

	using FluentDarkMoniker = ThemeMoniker<fluent_dark_key>;
	using FluentLightMoniker = ThemeMoniker<fluent_light_key>;

	template<typename Control, typename Moniker>
	struct DefaultStyler
	{
		static void Paint(Control&, IWnd&, PAINTSTRUCT&) noexcept {}
	};

	template<typename Control, typename Moniker>
	struct Styler
	{
		static void Paint(Control& control, IWnd& window, PAINTSTRUCT& paint) noexcept
		{
			DefaultStyler<Control, Moniker>::Paint(control, window, paint);
		}
	};

	template<typename... Monikers>
	class Themer
	{
		static_assert(sizeof...(Monikers) > 0, "Themer requires at least one theme moniker");

		Property<std::size_t> m_activeIndex{ std::size_t{ 0 } };

		template<class Moniker, std::size_t... I>
		[[nodiscard]] static consteval std::size_t FindIndex(std::index_sequence<I...>) noexcept
		{
			std::size_t result = sizeof...(Monikers);
			(([&]
			{
				using Candidate = std::tuple_element_t<I, std::tuple<Monikers...>>;
				if constexpr (std::same_as<Candidate, Moniker>)
				{
					if (result == sizeof...(Monikers)) result = I;
				}
			}()), ...);
			return result;
		}

		template<class Control, class Moniker>
		static void PaintWith(Control& control, IWnd& window, PAINTSTRUCT& paint) noexcept
		{
			Styler<Control, Moniker>::Paint(control, window, paint);
		}

		template<class Control, std::size_t... I>
		[[nodiscard]] static consteval auto MakeTable(std::index_sequence<I...>) noexcept
		{
			return std::array<void (*)(Control&, IWnd&, PAINTSTRUCT&) noexcept, sizeof...(Monikers)>{
				&PaintWith<Control, std::tuple_element_t<I, std::tuple<Monikers...>>>... };
		}

	public:
		Themer() noexcept = default;
		Themer(const Themer&) = delete;
		Themer& operator=(const Themer&) = delete;

		template<class Moniker>
		[[nodiscard]] static consteval std::size_t IndexOf() noexcept
		{
			constexpr std::size_t index = FindIndex<Moniker>(
				std::make_index_sequence<sizeof...(Monikers)>{});
			static_assert(index < sizeof...(Monikers),
				"Theme moniker is not registered in Themer");
			return index;
		}

		template<class Moniker>
		void SetTheme() noexcept
		{
			(void)m_activeIndex.Set(IndexOf<Moniker>());
		}

		[[nodiscard]] std::size_t ActiveIndex() const noexcept { return m_activeIndex.Get(); }
		[[nodiscard]] Property<std::size_t>& ActiveIndexProperty() noexcept { return m_activeIndex; }
		[[nodiscard]] const Property<std::size_t>& ActiveIndexProperty() const noexcept { return m_activeIndex; }

		template<class Control>
		void Paint(Control& control, IWnd& window, PAINTSTRUCT& paint) noexcept
		{
			static constexpr auto table = []<std::size_t... I>(
				std::index_sequence<I...>) consteval
			{
				return MakeTable<Control>(std::index_sequence<I...>{});
			}(std::make_index_sequence<sizeof...(Monikers)>{});
			const std::size_t index = m_activeIndex.Get();
			if (index < table.size())
				table[index](control, window, paint);
		}
	};
}
