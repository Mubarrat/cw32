#pragma once

#include <concepts>
#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace cw32
{
	enum class ServiceLifetime : unsigned char
	{
		Singleton,
		Transient
	};

	template<typename Interface, typename Impl, ServiceLifetime Lifetime>
	struct ServiceDescriptor
	{
		using InterfaceType = Interface;
		using ImplementationType = Impl;
		static constexpr ServiceLifetime lifetime = Lifetime;
	};

	template<class Provider, class Target, std::size_t Index>
	struct AutoArg
	{
		Provider* provider{};

		template<class U>
			requires (!std::same_as<std::remove_cvref_t<U>, Target>)
				&& (!std::same_as<std::remove_cvref_t<U>, AutoArg>)
		operator U&() const noexcept
		{
			if constexpr (std::is_void_v<Provider>)
			{
				return *static_cast<U*>(nullptr);
			}
			else
			{
				using Bare = std::remove_cv_t<U>;
				return static_cast<U&>(provider->template ResolveArg<Bare>());
			}
		}
	};

	namespace detail
	{
		template<class Target, class Provider, std::size_t Count>
		[[nodiscard]] consteval bool ConstructibleWithCount() noexcept
		{
			return []<std::size_t... I>(std::index_sequence<I...>) consteval
			{
				return std::is_constructible_v<Target, AutoArg<Provider, Target, I>...>;
			}(std::make_index_sequence<Count>{});
		}

		template<class Target, class Provider, std::size_t... Counts>
		[[nodiscard]] consteval std::size_t FindGreediestArity(std::index_sequence<Counts...>) noexcept
		{
			std::size_t arity = 17;
			((ConstructibleWithCount<Target, Provider, Counts>() ? (arity = Counts) : std::size_t{ 0 }), ...);
			return arity;
		}

		template<class Target, class Provider>
		[[nodiscard]] consteval std::size_t ConstructorArity() noexcept
		{
			return FindGreediestArity<Target, Provider>(std::make_index_sequence<17>{});
		}
	}

	template<class Interface, class Impl, ServiceLifetime Lifetime>
	struct ServiceSlot;

	template<class Interface, class Impl>
	struct ServiceSlot<Interface, Impl, ServiceLifetime::Singleton>
	{
		std::optional<Impl> instance{};
	};

	template<class Interface, class Impl>
	struct ServiceSlot<Interface, Impl, ServiceLifetime::Transient>
	{
	};

	template<class... Descriptors>
	class ServiceProvider
	{
	public:
		struct BuildTag {};

	private:
		template<class Descriptor>
		using SlotFor = ServiceSlot<
			typename Descriptor::InterfaceType,
			typename Descriptor::ImplementationType,
			Descriptor::lifetime>;

		template<class T, std::size_t... I>
		[[nodiscard]] static consteval std::size_t FindInterfaceIndex(std::index_sequence<I...>) noexcept
		{
			std::size_t result = sizeof...(Descriptors);
			bool found = false;
			(([&]
			{
				using Descriptor = std::tuple_element_t<I, std::tuple<Descriptors...>>;
				if constexpr (std::is_same_v<typename Descriptor::InterfaceType, T>)
				{
					if (!found)
					{
						result = I;
						found = true;
					}
				}
			}()), ...);
			return result;
		}

		template<class T, std::size_t... I>
		[[nodiscard]] static consteval std::size_t FindImplementationIndex(std::index_sequence<I...>) noexcept
		{
			std::size_t result = sizeof...(Descriptors);
			bool found = false;
			(([&]
			{
				using Descriptor = std::tuple_element_t<I, std::tuple<Descriptors...>>;
				if constexpr (std::is_same_v<typename Descriptor::ImplementationType, T>)
				{
					if (!found)
					{
						result = I;
						found = true;
					}
				}
			}()), ...);
			return result;
		}

		template<class T>
		[[nodiscard]] static consteval std::size_t DescriptorIndex() noexcept
		{
			constexpr std::size_t interfaceIndex = FindInterfaceIndex<T>(
				std::make_index_sequence<sizeof...(Descriptors)>{});
			if constexpr (interfaceIndex < sizeof...(Descriptors))
				return interfaceIndex;
			else
				return FindImplementationIndex<T>(
					std::make_index_sequence<sizeof...(Descriptors)>{});
		}

		std::tuple<SlotFor<Descriptors>...> m_slots{};

		template<class Impl, std::size_t... I>
		void EmplaceSingleton(std::optional<Impl>& instance, std::index_sequence<I...>) noexcept
		{
			instance.emplace(AutoArg<ServiceProvider, Impl, I>{ this }...);
		}

		template<std::size_t Index>
		void EnsureSingleton() noexcept
		{
			using Descriptor = std::tuple_element_t<Index, std::tuple<Descriptors...>>;
			if constexpr (Descriptor::lifetime == ServiceLifetime::Singleton)
			{
				auto& slot = std::get<Index>(m_slots);
				if (slot.instance.has_value()) return;
				using Implementation = typename Descriptor::ImplementationType;
				constexpr std::size_t arity = detail::ConstructorArity<Implementation, ServiceProvider>();
				static_assert(arity <= 16,
					"Service constructor requires more than 16 injectable arguments or is not constructible");
				EmplaceSingleton<Implementation>(slot.instance, std::make_index_sequence<arity>{});
			}
		}

		template<class Impl, std::size_t... I>
		[[nodiscard]] Impl ConstructWith(std::index_sequence<I...>) noexcept
		{
			return Impl(AutoArg<ServiceProvider, Impl, I>{ this }...);
		}

		template<class Impl>
		[[nodiscard]] Impl ConstructTransient() noexcept
		{
			constexpr std::size_t arity = detail::ConstructorArity<Impl, ServiceProvider>();
			static_assert(arity <= 16,
				"Service constructor requires more than 16 injectable arguments or is not constructible");
			return ConstructWith<Impl>(std::make_index_sequence<arity>{});
		}

		template<std::size_t Index>
		void BuildSingletons() noexcept
		{
			if constexpr (Index < sizeof...(Descriptors))
			{
				using Descriptor = std::tuple_element_t<Index, std::tuple<Descriptors...>>;
				if constexpr (Descriptor::lifetime == ServiceLifetime::Singleton)
					EnsureSingleton<Index>();
				BuildSingletons<Index + 1>();
			}
		}

	public:
		ServiceProvider() noexcept = default;
		explicit ServiceProvider(BuildTag) noexcept { BuildSingletons<0>(); }
		ServiceProvider(const ServiceProvider&) = delete;
		ServiceProvider& operator=(const ServiceProvider&) = delete;
		ServiceProvider(ServiceProvider&&) = delete;
		ServiceProvider& operator=(ServiceProvider&&) = delete;

		template<class T>
		[[nodiscard]] T& ResolveArg() noexcept
		{
			constexpr std::size_t index = DescriptorIndex<T>();
			static_assert(index < sizeof...(Descriptors),
				"ServiceProvider is missing a constructor dependency");
			using Descriptor = std::tuple_element_t<index, std::tuple<Descriptors...>>;
			static_assert(Descriptor::lifetime == ServiceLifetime::Singleton,
				"Constructor dependencies must be singleton services");
			EnsureSingleton<index>();
			auto& slot = std::get<index>(m_slots);
			if constexpr (std::is_same_v<T, typename Descriptor::ImplementationType>)
				return *slot.instance;
			else
				return static_cast<T&>(*slot.instance);
		}

		template<class T>
		[[nodiscard]] decltype(auto) Get() noexcept
		{
			constexpr std::size_t index = DescriptorIndex<T>();
			static_assert(index < sizeof...(Descriptors),
				"Requested service is not registered in the ServiceProvider");
			using Descriptor = std::tuple_element_t<index, std::tuple<Descriptors...>>;
			using Implementation = typename Descriptor::ImplementationType;
			if constexpr (Descriptor::lifetime == ServiceLifetime::Singleton)
			{
				EnsureSingleton<index>();
				auto& slot = std::get<index>(m_slots);
				if constexpr (std::is_same_v<T, Implementation>)
					return *slot.instance;
				else
					return static_cast<T&>(*slot.instance);
			}
			else
			{
				return ConstructTransient<Implementation>();
			}
		}
	};

	template<class... Descriptors>
	class ServiceCollection
	{
	public:
		using CollectionType = ServiceCollection<Descriptors...>;

		template<class Impl>
		[[nodiscard]] constexpr auto AddSingleton() const noexcept
		{
			return ServiceCollection<Descriptors...,
				ServiceDescriptor<Impl, Impl, ServiceLifetime::Singleton>>{};
		}

		template<class Interface, class Impl>
		[[nodiscard]] constexpr auto AddSingleton() const noexcept
		{
			return ServiceCollection<Descriptors...,
				ServiceDescriptor<Interface, Impl, ServiceLifetime::Singleton>>{};
		}

		template<class Impl>
		[[nodiscard]] constexpr auto AddTransient() const noexcept
		{
			return ServiceCollection<Descriptors...,
				ServiceDescriptor<Impl, Impl, ServiceLifetime::Transient>>{};
		}

		template<class Interface, class Impl>
		[[nodiscard]] constexpr auto AddTransient() const noexcept
		{
			return ServiceCollection<Descriptors...,
				ServiceDescriptor<Interface, Impl, ServiceLifetime::Transient>>{};
		}

		[[nodiscard]] auto Build() const noexcept
		{
			return ServiceProvider<Descriptors...>{
				typename ServiceProvider<Descriptors...>::BuildTag{} };
		}
	};
}
