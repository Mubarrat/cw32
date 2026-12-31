#include <cw32.h>

#include <type_traits>

namespace
{
	class LayoutVirtual : public cw32::VirtualWndImpl<>
	{
	public:
		void OnGetMinMaxInfo(cw32::MINMAXINFO& info) noexcept
		{
			info.minTrackSize = { 10, 10 };
		}
	};

	cw32::Wnd* Handle(LayoutVirtual& window) noexcept
		{ return static_cast<cw32::Wnd*>(window); }

	cw32::RECT Bounds(cw32::Wnd* handle) noexcept
	{
		cw32::RECT rect{};
		(void)reinterpret_cast<cw32::IWnd*>(handle)->GetRect(&rect);
		return rect;
	}

	bool IsRect(cw32::Wnd* handle, cw32::INT left, cw32::INT top,
		cw32::INT right, cw32::INT bottom) noexcept
	{
		const cw32::RECT rect = Bounds(handle);
		return rect.left == left && rect.top == top && rect.right == right && rect.bottom == bottom;
	}

	struct TaskVM
	{
		int id = 0;
	};

	struct TaskCompactRowView
	{
		const TaskVM* model{};
		TaskCompactRowView(const TaskVM& value) noexcept : model(&value) {}
	};

	struct TaskKanbanCardView
	{
		const TaskVM* model{};
		TaskKanbanCardView(const TaskVM& value) noexcept : model(&value) {}
	};

	struct OtherVM {};
	struct OtherView
	{
		const OtherVM* model{};
		OtherView(const OtherVM& value) noexcept : model(&value) {}
	};

	struct ILogger
	{
		int level = 1;
	};

	struct Logger : ILogger
	{
		Logger() noexcept = default;
	};

	struct IConfig
	{
		int width = 320;
	};

	struct Config : IConfig
	{
		Config() noexcept = default;
	};

	struct EditorViewModel
	{
		ILogger& logger;
		IConfig& config;
		EditorViewModel(ILogger& loggerRef, IConfig& configRef) noexcept
			: logger(loggerRef), config(configRef) {}
	};

	struct ThemeButton
	{
		int style = 0;
	};

	using CustomMoniker = cw32::ThemeMoniker<"Custom">;
}

template<>
struct cw32::Styler<ThemeButton, cw32::FluentDarkMoniker>
{
	static void Paint(ThemeButton& button, cw32::IWnd&, cw32::PAINTSTRUCT&) noexcept
		{ button.style = 1; }
};

template<>
struct cw32::DefaultStyler<ThemeButton, cw32::FluentLightMoniker>
{
	static void Paint(ThemeButton& button, cw32::IWnd&, cw32::PAINTSTRUCT&) noexcept
		{ button.style = 2; }
};

template<>
struct cw32::Styler<ThemeButton, CustomMoniker>
{
	static void Paint(ThemeButton& button, cw32::IWnd&, cw32::PAINTSTRUCT&) noexcept
		{ button.style = 3; }
};

int main()
{
	// 1. Property<T>: coercion, validation, intrusive notification, two-way binding.
	{
		int lastOld = -1;
		int lastNew = -1;
		int notifications = 0;
		cw32::Property<int> value{ 10 };
		value.SetCoercion(+[](int& next) noexcept { if (next < 0) next = 0; });
		value.SetValidation(+[](const int& next) noexcept { return next <= 100; });
		cw32::PropertyObserver<int> observer(
			[&](const int& oldValue, const int& newValue) noexcept
			{
				lastOld = oldValue;
				lastNew = newValue;
				++notifications;
			});
		value.Subscribe(observer);

		value = -5;
		if (value.Get() != 0 || notifications != 1 || lastOld != 10 || lastNew != 0)
			return 1;
		value = 200;
		if (value.Get() != 0 || notifications != 1)
			return 2;
		value = 0;
		if (notifications != 1)
			return 3;
		value = 50;
		if (value.Get() != 50 || notifications != 2 || lastOld != 0 || lastNew != 50)
			return 4;

		cw32::Property<int> source{ 1 };
		cw32::Property<int> target{ 2 };
		int targetNotifications = 0;
		cw32::PropertyObserver<int> targetObserver(
			[&](const int&, const int&) noexcept { ++targetNotifications; });
		target.Subscribe(targetObserver);
		if (!source.BindTwoWay(target))
			return 5;
		source = 8;
		if (target.Get() != 8 || targetNotifications != 1)
			return 6;
		target = 13;
		if (source.Get() != 13 || targetNotifications != 2)
			return 7;
	}

	// 2. ProxyProperty<T>: zero-storage wrapper synchronized with a Property<int>.
	{
		int external = 42;
		auto getter = [&external]() noexcept { return external; };
		auto setter = [&external](int next) noexcept { external = next; };
		cw32::ProxyProperty proxy(getter, setter);
		static_assert(cw32::ReadableProperty<decltype(proxy), int>);
		static_assert(cw32::WritableProperty<decltype(proxy), int>);

		cw32::Property<int> model{ 10 };
		if (!proxy.BindTwoWay(model))
			return 8;
		model = 99;
		if (external != 99 || proxy.Get() != 99)
			return 9;
		proxy = 123;
		if (external != 123 || model.Get() != 123)
			return 10;
		int observed = 0;
		cw32::PropertyObserver<int> observer(
			[&](const int& oldValue, const int& newValue) noexcept
			{
				if (oldValue == 123 && newValue == 123) observed = 1;
			});
		proxy.Subscribe(observer);
		proxy.NotifyChanged();
		if (observed != 1)
			return 11;
	}

	// 3. Dynamic SplitContainer: swap HStack model for a 2x2 Grid model.
	{
		LayoutVirtual left;
		LayoutVirtual right;
		cw32::StackItem stackItems[] = {
			{ Handle(left), cw32::GridTrack::Px(120) },
			{ Handle(right), cw32::GridTrack::Px(120) }
		};
		cw32::StackSplitModel stackModel{
			cw32::Orientation::Horizontal, stackItems, 8, 0 };

		cw32::SplitContainer splitter;
		splitter.SetMinPaneSize(20);
		splitter.SetLayout(stackModel);
		if (!splitter.IsDynamic()) return 12;
		if (!splitter.OnSize(0, 248, 80)) return 13;
		if (!IsRect(Handle(left), 0, 0, 120, 80) ||
			!IsRect(Handle(right), 128, 0, 248, 80))
			return 14;
		if (splitter.HitTest(124, 40) != cw32::IDC_SIZEWE) return 15;
		if (!splitter.OnLButtonDown(0, 124, 40)) return 16;
		if (!splitter.OnMouseMove(0, 144, 40)) return 17;
		if (stackItems[0].size.pixels != 140 || stackItems[1].size.pixels != 100)
			return 18;
		if (!splitter.OnLButtonUp(0, 144, 40)) return 19;
		if (!IsRect(Handle(left), 0, 0, 140, 80) ||
			!IsRect(Handle(right), 148, 0, 248, 80))
			return 20;

		splitter.OnLButtonDblClk(0, 144, 40);
		if (stackItems[0].size.pixels != 0) return 21;
		if (splitter.HitTest(4, 40) != cw32::IDC_SIZEWE) return 22;
		splitter.OnLButtonDblClk(0, 4, 40);
		if (stackItems[0].size.pixels != 140) return 23;

		LayoutVirtual c00;
		LayoutVirtual c01;
		LayoutVirtual c10;
		LayoutVirtual c11;
		cw32::GridTrack gridRows[] = { cw32::GridTrack::Px(40), cw32::GridTrack::Px(40) };
		cw32::GridTrack gridCols[] = { cw32::GridTrack::Px(100), cw32::GridTrack::Px(100) };
		cw32::Wnd* gridCells[] = { Handle(c00), Handle(c01), Handle(c10), Handle(c11) };
		cw32::GridSplitModel gridModel{
			gridRows, gridCols, gridCells, 2, 2, cw32::LayoutOptions{ 4, 8, 0 } };
		splitter.SetLayout(gridModel);
		if (!splitter.OnSize(0, 208, 84)) return 24;
		if (!IsRect(Handle(c00), 0, 0, 100, 40) ||
			!IsRect(Handle(c01), 108, 0, 208, 40) ||
			!IsRect(Handle(c10), 0, 44, 100, 84) ||
			!IsRect(Handle(c11), 108, 44, 208, 84))
			return 25;
		if (splitter.HitTest(104, 20) != cw32::IDC_SIZEWE) return 26;
		if (splitter.HitTest(50, 42) != cw32::IDC_SIZENS) return 27;
		splitter.OnLButtonDblClk(0, 50, 42);
		if (gridRows[0].pixels != 0) return 28;
		splitter.OnLButtonDblClk(0, 50, 2);
		if (gridRows[0].pixels != 40) return 29;
	}

	// 4. Scoped ResourceScope: multi-view mapping, resource lookup, fallback chaining.
	{
		using RowHeightKey = decltype(cw32::u16<"RowHeight">);
		using SidebarScope = cw32::ResourceScope<
			cw32::TemplateMap<TaskVM, TaskCompactRowView>,
			cw32::Resource<cw32::u16<"RowHeight">, int>>;
		using BoardScope = cw32::ResourceScope<
			cw32::TemplateMap<TaskVM, TaskKanbanCardView>>;
		using ExtraScope = cw32::ResourceScope<
			cw32::TemplateMap<OtherVM, OtherView>>;

		SidebarScope sidebar;
		BoardScope board;
		ExtraScope extra;
		sidebar.Get<cw32::u16<"RowHeight">>() = 28;
		if (sidebar.Get<cw32::u16<"RowHeight">>() != 28)
			return 30;
		static_assert(std::is_same_v<
			decltype(sidebar.ResolveViewType<TaskVM>())::ViewType,
			TaskCompactRowView>);
		static_assert(std::is_same_v<
			decltype(board.ResolveViewType<TaskVM>())::ViewType,
			TaskKanbanCardView>);
		static_assert(std::is_same_v<
			decltype(extra.ResolveViewType<TaskVM, SidebarScope>())::ViewType,
			TaskCompactRowView>);
		(void)sizeof(RowHeightKey);

		TaskVM task{};
		task.id = 7;
		auto rowView = sidebar.InstantiateView<TaskVM>(task);
		auto cardView = board.InstantiateView<TaskVM>(task);
		OtherVM other{};
		auto otherView = extra.InstantiateView<OtherVM, SidebarScope>(other);
		if (rowView.model != &task || cardView.model != &task || otherView.model != &other)
			return 31;
	}

	// 5. ServiceCollection -> ServiceProvider: singleton interface injection.
	{
		auto provider = cw32::ServiceCollection{}
			.AddSingleton<ILogger, Logger>()
			.AddSingleton<IConfig, Config>()
			.AddTransient<EditorViewModel>()
			.Build();
		ILogger& logger = provider.Get<ILogger>();
		ILogger& loggerAgain = provider.Get<ILogger>();
		IConfig& config = provider.Get<IConfig>();
		if (&logger != &loggerAgain)
			return 32;
		logger.level = 4;
		config.width = 640;
		auto viewModel = provider.Get<EditorViewModel>();
		if (&viewModel.logger != &logger || &viewModel.config != &config)
			return 33;
		if (viewModel.logger.level != 4 || viewModel.config.width != 640)
			return 34;
		auto secondViewModel = provider.Get<EditorViewModel>();
		if (&secondViewModel == &viewModel || &secondViewModel.logger != &logger)
			return 35;
	}

	// 6. Themer: .rdata jump-table dispatch and DefaultStyler fallback.
	{
		using AppThemer = cw32::Themer<
			cw32::FluentDarkMoniker, cw32::FluentLightMoniker, CustomMoniker>;
		static_assert(AppThemer::IndexOf<cw32::FluentDarkMoniker>() == 0);
		static_assert(AppThemer::IndexOf<cw32::FluentLightMoniker>() == 1);
		static_assert(AppThemer::IndexOf<CustomMoniker>() == 2);

		LayoutVirtual window;
		cw32::IWnd& view = window;
		cw32::PAINTSTRUCT paint{};
		ThemeButton button;
		AppThemer themer;

		themer.SetTheme<cw32::FluentDarkMoniker>();
		themer.Paint(button, view, paint);
		if (button.style != 1 || themer.ActiveIndex() != 0)
			return 36;

		themer.SetTheme<cw32::FluentLightMoniker>();
		themer.Paint(button, view, paint);
		if (button.style != 2 || themer.ActiveIndex() != 1)
			return 37;

		themer.SetTheme<CustomMoniker>();
		themer.Paint(button, view, paint);
		if (button.style != 3 || themer.ActiveIndex() != 2)
			return 38;
	}

	// 7. WndBinding: property changes apply through an IWnd view.
	{
		LayoutVirtual window;
		cw32::IWnd& view = window;
		cw32::Property<int> value{ 3 };
		int applied = 0;
		int calls = 0;
		cw32::WndBinding binding(
			value, view,
			[&](cw32::IWnd& bound, const int& next) noexcept
			{
				if (!bound.IsVirtual()) return;
				applied = next;
				++calls;
			});
		if (applied != 3 || calls != 1)
			return 39;
		value = 12;
		if (applied != 12 || calls != 2)
			return 40;
	}

	// 8. Computed: caches derived values and notifies only when output changes.
	{
		cw32::Property<int> width{ 10 };
		cw32::Property<int> height{ 20 };
		auto area = cw32::Computed(
			[](int w, int h) noexcept { return w * h; }, width, height);
		int oldArea = 0;
		int newArea = 0;
		int notifications = 0;
		cw32::PropertyObserver<int> observer(
			[&](const int& oldValue, const int& newValue) noexcept
			{
				oldArea = oldValue;
				newArea = newValue;
				++notifications;
			});
		area.Subscribe(observer);
		if (area.Get() != 200)
			return 41;
		width = 20;
		if (area.Get() != 400 || notifications != 1 || oldArea != 200 || newArea != 400)
			return 42;
		width = 20;
		if (notifications != 1)
			return 43;
		height = 5;
		if (area.Get() != 100 || notifications != 2 || oldArea != 400 || newArea != 100)
			return 44;
	}

	return 0;
}
