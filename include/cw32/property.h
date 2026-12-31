#pragma once

#include "wnd.h"
#include "virtual_wnd.h"

#include <array>
#include <concepts>
#include <cstddef>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

namespace cw32
{
	struct ObserverNode
	{
		using NotifyFn = void (*)(ObserverNode* node, const void* oldValue, const void* newValue) noexcept;

		NotifyFn notify{};
		ObserverNode* next{};
		ObserverNode** prevNext{};

		ObserverNode() noexcept = default;
		ObserverNode(const ObserverNode&) = delete;
		ObserverNode& operator=(const ObserverNode&) = delete;
		ObserverNode(ObserverNode&&) = delete;
		ObserverNode& operator=(ObserverNode&&) = delete;

		~ObserverNode() noexcept { Unsubscribe(); }

		void Unsubscribe() noexcept
		{
			if (!prevNext) return;
			if (next) next->prevNext = prevNext;
			*prevNext = next;
			next = nullptr;
			prevNext = nullptr;
		}

		[[nodiscard]] bool IsSubscribed() const noexcept { return prevNext != nullptr; }
	};

	struct ObserverList
	{
		ObserverNode* head{};

		void Add(ObserverNode& node) noexcept
		{
			if (node.prevNext) node.Unsubscribe();
			node.next = head;
			node.prevNext = &head;
			if (head) head->prevNext = &node.next;
			head = &node;
		}

		void Remove(ObserverNode& node) noexcept
		{
			if (node.prevNext) node.Unsubscribe();
		}

		[[nodiscard]] bool Empty() const noexcept { return head == nullptr; }

		void Notify(const void* oldValue, const void* newValue) noexcept
		{
			ObserverNode* current = head;
			while (current)
			{
				ObserverNode* next = current->next;
				if (current->notify) current->notify(current, oldValue, newValue);
				current = next;
			}
		}
	};

	template<typename T>
	struct PropertyObserver : ObserverNode
	{
		using Callback = void (*)(void* context, const T& oldValue, const T& newValue) noexcept;
		static constexpr std::size_t inline_capacity = 64;

		void* context{};
		Callback callback{};
		alignas(std::max_align_t) unsigned char inlineStorage[inline_capacity]{};
		void (*inlineInvoke)(void* storage, const T& oldValue, const T& newValue) noexcept {};
		bool hasInline{};

		PropertyObserver() noexcept { notify = &Invoke; }

		PropertyObserver(Callback fn, void* fnContext = nullptr) noexcept
			: context(fnContext), callback(fn) { notify = &Invoke; }

		template<class F>
			requires (!std::same_as<std::remove_cvref_t<F>, PropertyObserver>)
				&& std::is_trivially_copyable_v<std::remove_cvref_t<F>>
				&& std::is_trivially_destructible_v<std::remove_cvref_t<F>>
				&& (sizeof(std::remove_cvref_t<F>) <= inline_capacity)
				&& std::is_invocable_v<std::remove_cvref_t<F>&, const T&, const T&>
		explicit PropertyObserver(F&& fn) noexcept
		{
			using Storage = std::remove_cvref_t<F>;
			::new (static_cast<void*>(inlineStorage)) Storage(std::forward<F>(fn));
			inlineInvoke = [](void* storage, const T& oldValue, const T& newValue) noexcept
				{ (*static_cast<Storage*>(storage))(oldValue, newValue); };
			hasInline = true;
			notify = &Invoke;
		}

		void SetCallback(Callback fn, void* fnContext = nullptr) noexcept
		{
			callback = fn;
			context = fnContext;
			hasInline = false;
			inlineInvoke = nullptr;
		}

		void OnChanged(const T& oldValue, const T& newValue) noexcept
		{
			if (hasInline && inlineInvoke) inlineInvoke(inlineStorage, oldValue, newValue);
			else if (callback) callback(context, oldValue, newValue);
		}

		static void Invoke(ObserverNode* node, const void* oldValue, const void* newValue) noexcept
		{
			auto* self = static_cast<PropertyObserver*>(node);
			self->OnChanged(*static_cast<const T*>(oldValue), *static_cast<const T*>(newValue));
		}
	};

	template<class P, typename T>
	concept ReadableProperty = requires(const P& property)
	{
		{ property.Get() } -> std::convertible_to<T>;
	};

	template<class P, typename T>
	concept WritableProperty = ReadableProperty<P, T> && requires(P& property, const T& value)
	{
		property.Set(value);
	};

	namespace detail
	{
		struct BindingNode : ObserverNode
		{
			void* target{};
			void (*deliver)(void* target, const void* oldValue, const void* newValue) noexcept {};
			bool active{};

			static void Invoke(ObserverNode* node, const void* oldValue, const void* newValue) noexcept
			{
				auto* self = static_cast<BindingNode*>(node);
				if (self->deliver) self->deliver(self->target, oldValue, newValue);
			}
		};

		struct BindingStorage
		{
			static constexpr std::size_t capacity = 8;
			std::array<BindingNode, capacity> nodes{};

			BindingStorage() noexcept = default;
			BindingStorage(const BindingStorage&) = delete;
			BindingStorage& operator=(const BindingStorage&) = delete;

			[[nodiscard]] BindingNode* Acquire() noexcept
			{
				for (auto& node : nodes)
				{
					if (node.active || node.IsSubscribed()) continue;
					node.active = true;
					node.target = nullptr;
					node.deliver = nullptr;
					node.notify = &BindingNode::Invoke;
					return &node;
				}
				return nullptr;
			}

			void Release(BindingNode& node) noexcept
			{
				node.Unsubscribe();
				node.active = false;
				node.target = nullptr;
				node.deliver = nullptr;
			}
		};

		template<class Target, typename SourceT>
		void DeliverBinding(void* context, const void*, const void* newValue) noexcept
		{
			auto& destination = *static_cast<Target*>(context);
			if (destination.IsPropagating()) return;
			using TargetValue = std::remove_cvref_t<decltype(std::declval<const Target&>().Get())>;
			destination.AssignFromBinding(static_cast<TargetValue>(*static_cast<const SourceT*>(newValue)));
		}
	}

	template<typename T>
	class Property
	{
	public:
		using ValueType = T;
		using CoerceFn = void (*)(T&) noexcept;
		using ValidateFn = bool (*)(const T&) noexcept;

	private:
		T m_value{};
		ObserverList m_observers{};
		detail::BindingStorage m_bindings{};
		CoerceFn m_coerce{};
		ValidateFn m_validate{};
		bool m_propagating{};

		[[nodiscard]] static bool Equal(const T& left, const T& right) noexcept
		{
			if constexpr (requires { { left == right } -> std::convertible_to<bool>; })
				return static_cast<bool>(left == right);
			else
				return false;
		}

		bool Assign(T value) noexcept
		{
			if (m_propagating) return false;
			if (m_coerce) m_coerce(value);
			if (m_validate && !m_validate(value)) return false;
			if (Equal(m_value, value)) return false;
			const T oldValue = m_value;
			m_value = static_cast<T&&>(value);
			m_propagating = true;
			m_observers.Notify(&oldValue, &m_value);
			m_propagating = false;
			return true;
		}

	public:
		Property() noexcept = default;
		explicit Property(const T& value) noexcept : m_value(value) {}
		explicit Property(T&& value) noexcept : m_value(static_cast<T&&>(value)) {}
		Property(const T& value, CoerceFn coerce, ValidateFn validate) noexcept
			: m_value(value), m_coerce(coerce), m_validate(validate) {}
		Property(const Property&) = delete;
		Property& operator=(const Property&) = delete;
		Property(Property&&) = delete;
		Property& operator=(Property&&) = delete;

		[[nodiscard]] const T& Get() const noexcept { return m_value; }
		[[nodiscard]] operator const T&() const noexcept { return m_value; }
		[[nodiscard]] const T* operator->() const noexcept { return &m_value; }

		void SetCoercion(CoerceFn fn) noexcept { m_coerce = fn; }
		void SetValidation(ValidateFn fn) noexcept { m_validate = fn; }
		[[nodiscard]] bool IsPropagating() const noexcept { return m_propagating; }

		Property& operator=(const T& value) noexcept { (void)Assign(value); return *this; }
		Property& operator=(T&& value) noexcept { (void)Assign(static_cast<T&&>(value)); return *this; }
		bool Set(const T& value) noexcept { return Assign(value); }
		bool Set(T&& value) noexcept { return Assign(static_cast<T&&>(value)); }
		bool Send(T value) noexcept { return Assign(static_cast<T&&>(value)); }

		bool AssignFromBinding(const T& value) noexcept
		{
			if (m_propagating) return false;
			return Assign(value);
		}

		void Subscribe(ObserverNode& node) noexcept { m_observers.Add(node); }
		void Unsubscribe(ObserverNode& node) noexcept { m_observers.Remove(node); }

		void NotifyChanged() noexcept
		{
			if (m_propagating) return;
			m_propagating = true;
			m_observers.Notify(&m_value, &m_value);
			m_propagating = false;
		}

		void NotifyChanged(const T& oldValue) noexcept
		{
			if (m_propagating) return;
			m_propagating = true;
			m_observers.Notify(&oldValue, &m_value);
			m_propagating = false;
		}

		template<class Target>
			requires WritableProperty<Target, T>
				&& requires(Target& target) { target.IsPropagating(); target.AssignFromBinding(std::declval<const T&>()); }
		bool BindOneWay(Target& target) noexcept
		{
			auto* node = m_bindings.Acquire();
			if (!node) return false;
			node->target = &target;
			node->deliver = &detail::DeliverBinding<Target, T>;
			m_observers.Add(*node);
			return true;
		}

		template<class Source>
			requires ReadableProperty<Source, T>
				&& requires(Source& source, Property& self) { source.BindOneWay(self); }
		bool BindOneWayToSource(Source& source) noexcept
		{
			return source.BindOneWay(*this);
		}

		template<class Other>
			requires ReadableProperty<Other, T>
				&& WritableProperty<Other, T>
				&& requires(Other& other, Property& self)
				{
					other.IsPropagating();
					other.AssignFromBinding(std::declval<const T&>());
					other.BindOneWay(self);
				}
		bool BindTwoWay(Other& other) noexcept
		{
			if (static_cast<const void*>(this) == static_cast<const void*>(&other)) return true;
			const bool forward = BindOneWay(other);
			const bool backward = other.BindOneWay(*this);
			return forward && backward;
		}
	};

	template<typename T, typename Getter, typename Setter>
	class ProxyProperty
	{
	public:
		using ValueType = T;
		using CoerceFn = void (*)(T&) noexcept;
		using ValidateFn = bool (*)(const T&) noexcept;

	private:
		Getter m_getter;
		Setter m_setter;
		ObserverList m_observers{};
		detail::BindingStorage m_bindings{};
		CoerceFn m_coerce{};
		ValidateFn m_validate{};
		bool m_propagating{};

		[[nodiscard]] static bool Equal(const T& left, const T& right) noexcept
		{
			if constexpr (requires { { left == right } -> std::convertible_to<bool>; })
				return static_cast<bool>(left == right);
			else
				return false;
		}

		bool Assign(const T& value) noexcept
		{
			if (m_propagating) return false;
			T next = value;
			if (m_coerce) m_coerce(next);
			if (m_validate && !m_validate(next)) return false;
			const T oldValue = Get();
			if (Equal(oldValue, next)) return false;
			m_setter(next);
			const T newValue = Get();
			m_propagating = true;
			m_observers.Notify(&oldValue, &newValue);
			m_propagating = false;
			return true;
		}

	public:
		ProxyProperty(Getter getter, Setter setter) noexcept(
			std::is_nothrow_move_constructible_v<Getter>
			&& std::is_nothrow_move_constructible_v<Setter>)
			: m_getter(std::move(getter)), m_setter(std::move(setter)) {}
		ProxyProperty(const ProxyProperty&) = delete;
		ProxyProperty& operator=(const ProxyProperty&) = delete;
		ProxyProperty(ProxyProperty&&) = delete;
		ProxyProperty& operator=(ProxyProperty&&) = delete;

		[[nodiscard]] T Get() const noexcept { return static_cast<T>(m_getter()); }
		[[nodiscard]] operator T() const noexcept { return Get(); }

		void SetCoercion(CoerceFn fn) noexcept { m_coerce = fn; }
		void SetValidation(ValidateFn fn) noexcept { m_validate = fn; }
		[[nodiscard]] bool IsPropagating() const noexcept { return m_propagating; }

		ProxyProperty& operator=(const T& value) noexcept { (void)Assign(value); return *this; }
		ProxyProperty& operator=(T&& value) noexcept { (void)Assign(static_cast<const T&>(value)); return *this; }
		bool Set(const T& value) noexcept { return Assign(value); }
		bool Set(T&& value) noexcept { return Assign(static_cast<const T&>(value)); }

		bool AssignFromBinding(const T& value) noexcept
		{
			if (m_propagating) return false;
			return Assign(value);
		}

		void Subscribe(ObserverNode& node) noexcept { m_observers.Add(node); }
		void Unsubscribe(ObserverNode& node) noexcept { m_observers.Remove(node); }

		void NotifyChanged() noexcept
		{
			if (m_propagating) return;
			const T current = Get();
			m_propagating = true;
			m_observers.Notify(&current, &current);
			m_propagating = false;
		}

		void NotifyChanged(const T& oldValue) noexcept
		{
			if (m_propagating) return;
			const T current = Get();
			m_propagating = true;
			m_observers.Notify(&oldValue, &current);
			m_propagating = false;
		}

		template<class Target>
			requires WritableProperty<Target, T>
				&& requires(Target& target) { target.IsPropagating(); target.AssignFromBinding(std::declval<const T&>()); }
		bool BindOneWay(Target& target) noexcept
		{
			auto* node = m_bindings.Acquire();
			if (!node) return false;
			node->target = &target;
			node->deliver = &detail::DeliverBinding<Target, T>;
			m_observers.Add(*node);
			return true;
		}

		template<class Source>
			requires ReadableProperty<Source, T>
				&& requires(Source& source, ProxyProperty& self) { source.BindOneWay(self); }
		bool BindOneWayToSource(Source& source) noexcept
		{
			return source.BindOneWay(*this);
		}

		template<class Other>
			requires ReadableProperty<Other, T>
				&& WritableProperty<Other, T>
				&& requires(Other& other, ProxyProperty& self)
				{
					other.IsPropagating();
					other.AssignFromBinding(std::declval<const T&>());
					other.BindOneWay(self);
				}
		bool BindTwoWay(Other& other) noexcept
		{
			if (static_cast<const void*>(this) == static_cast<const void*>(&other)) return true;
			const bool forward = BindOneWay(other);
			const bool backward = other.BindOneWay(*this);
			return forward && backward;
		}
	};

	template<typename Getter, typename Setter>
	ProxyProperty(Getter, Setter) -> ProxyProperty<
		std::remove_cvref_t<decltype(std::declval<const Getter&>()())>, Getter, Setter>;

	template<typename OutputT, typename Fn, typename... Deps>
	class Computed
	{
	public:
		using ValueType = OutputT;

	private:
		struct DependencyObserver : ObserverNode
		{
			Computed* owner{};

			DependencyObserver() noexcept { notify = &Invoke; }

			static void Invoke(ObserverNode* node, const void*, const void*) noexcept
			{
				auto* self = static_cast<DependencyObserver*>(node);
				if (self->owner) self->owner->Recompute(true);
			}
		};

		Fn m_fn;
		std::tuple<std::remove_reference_t<Deps>*...> m_deps;
		OutputT m_value{};
		std::array<DependencyObserver, sizeof...(Deps)> m_depObservers{};
		ObserverList m_observers{};
		detail::BindingStorage m_bindings{};
		bool m_propagating{};

		template<std::size_t... I>
		[[nodiscard]] OutputT EvaluateImpl(std::index_sequence<I...>) const noexcept
		{
			return m_fn(std::get<I>(m_deps)->Get()...);
		}

		[[nodiscard]] OutputT Evaluate() const noexcept
		{
			return EvaluateImpl(std::make_index_sequence<sizeof...(Deps)>{});
		}

		template<std::size_t... I>
		void AttachDependencies(std::index_sequence<I...>) noexcept
		{
			((m_depObservers[I].owner = this,
				std::get<I>(m_deps)->Subscribe(m_depObservers[I])), ...);
		}

		void Recompute(bool notify) noexcept
		{
			OutputT next = Evaluate();
			bool changed = true;
			if constexpr (requires(const OutputT& left, const OutputT& right) { { left == right } -> std::convertible_to<bool>; })
				changed = !(next == m_value);
			if (!changed) return;
			OutputT oldValue = m_value;
			m_value = static_cast<OutputT&&>(next);
			if (notify)
			{
				m_propagating = true;
				m_observers.Notify(&oldValue, &m_value);
				m_propagating = false;
			}
		}

	public:
		Computed(Fn fn, std::remove_reference_t<Deps>&... deps) noexcept
			: m_fn(std::move(fn)), m_deps(&deps...)
		{
			AttachDependencies(std::make_index_sequence<sizeof...(Deps)>{});
			Recompute(false);
		}
		Computed(const Computed&) = delete;
		Computed& operator=(const Computed&) = delete;
		Computed(Computed&&) = delete;
		Computed& operator=(Computed&&) = delete;

		[[nodiscard]] const OutputT& Get() const noexcept { return m_value; }
		[[nodiscard]] operator const OutputT&() const noexcept { return m_value; }
		[[nodiscard]] const OutputT* operator->() const noexcept { return &m_value; }
		[[nodiscard]] bool IsPropagating() const noexcept { return m_propagating; }

		void Subscribe(ObserverNode& node) noexcept { m_observers.Add(node); }
		void Unsubscribe(ObserverNode& node) noexcept { m_observers.Remove(node); }

		void NotifyChanged() noexcept { Recompute(true); }

		template<class Target>
			requires WritableProperty<Target, OutputT>
				&& requires(Target& target) { target.IsPropagating(); target.AssignFromBinding(std::declval<const OutputT&>()); }
		bool BindOneWay(Target& target) noexcept
		{
			auto* node = m_bindings.Acquire();
			if (!node) return false;
			node->target = &target;
			node->deliver = &detail::DeliverBinding<Target, OutputT>;
			m_observers.Add(*node);
			return true;
		}
	};

	template<typename Fn, typename... Deps>
	Computed(Fn, Deps&...) -> Computed<
		std::remove_cvref_t<decltype(std::declval<Fn&>()(std::declval<Deps&>().Get()...))>,
		Fn, std::remove_reference_t<Deps>...>;

	template<typename Prop, typename Fn>
	struct WndBinding : ObserverNode
	{
		using ValueType = std::remove_cvref_t<decltype(std::declval<const Prop&>().Get())>;

		Prop* property{};
		Wnd* hwnd{};
		IWnd* view{};
		Fn apply{};

		WndBinding(Prop& source, Wnd* window, Fn fn) noexcept
			: property(&source), hwnd(window),
				view(window ? reinterpret_cast<IWnd*>(window) : nullptr), apply(std::move(fn))
		{
			notify = &Invoke;
			property->Subscribe(*this);
			Apply();
		}

		WndBinding(Prop& source, IWnd& window, Fn fn) noexcept
			: property(&source), hwnd(window.AsHwnd()), view(&window), apply(std::move(fn))
		{
			notify = &Invoke;
			property->Subscribe(*this);
			Apply();
		}

		WndBinding(const WndBinding&) = delete;
		WndBinding& operator=(const WndBinding&) = delete;
		~WndBinding() noexcept { Unsubscribe(); }

		void Apply() noexcept
		{
			if (!property || !view) return;
			InvokeApply(property->Get());
		}

		void InvokeApply(const ValueType& value) noexcept
		{
			if constexpr (std::invocable<Fn&, IWnd&, const ValueType&>)
				apply(*view, value);
			else if constexpr (std::invocable<Fn&, Wnd*, const ValueType&>)
				apply(hwnd, value);
			else if constexpr (std::invocable<Fn&, const ValueType&>)
				apply(value);
			else
				static_assert(std::is_invocable_v<Fn&, const ValueType&>,
					"WndBinding callback must accept (IWnd&, value), (Wnd*, value), or (value)");
		}

		static void Invoke(ObserverNode* node, const void*, const void* newValue) noexcept
		{
			auto* self = static_cast<WndBinding*>(node);
			if (!self->view || !newValue) return;
			self->InvokeApply(*static_cast<const ValueType*>(newValue));
		}
	};

	template<typename Prop, typename Fn>
	WndBinding(Prop&, Wnd*, Fn) -> WndBinding<Prop, Fn>;

	template<typename Prop, typename Fn>
	WndBinding(Prop&, IWnd&, Fn) -> WndBinding<Prop, Fn>;
}
