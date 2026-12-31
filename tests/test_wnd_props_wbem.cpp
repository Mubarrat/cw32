#include <cw32.h>

#include <cstdint>
#include <string>
#include <type_traits>

namespace
{
	class HostWnd : public cw32::WndImpl<> {};
	class EditWnd : public cw32::RedirectWndImpl<cw32::u16<"EDIT">> {};
	class ButtonWnd : public cw32::RedirectWndImpl<cw32::u16<"BUTTON">> {};

	cw32::CreateParams ChildParams(cw32::Wnd* parent, cw32::INT width, cw32::INT height) noexcept
	{
		cw32::CreateParams params{};
		params.parent = parent;
		params.style = cw32::ws_child;
		params.width = width;
		params.height = height;
		return params;
	}
}

int main()
{
	// 1. WndTextProperty: self-wires to parent, two-way binding and EN_CHANGE updates.
	{
		HostWnd host;
		cw32::CreateParams hostParams{};
		hostParams.width = 320;
		hostParams.height = 200;
		auto* hostHandle = host.Create(hostParams);
		if (!hostHandle) return 1;

		EditWnd edit;
		auto* editHandle = edit.Create(ChildParams(hostHandle, 180, 24));
		if (!editHandle) { hostHandle->Destroy(); return 2; }

		cw32::Property<std::wstring> name{};
		cw32::WndTextProperty textProp{ editHandle };
		if (!name.BindTwoWay(textProp))
		{
			editHandle->Destroy();
			hostHandle->Destroy();
			return 3;
		}

		name = L"cw32";
		cw32::WCHAR buffer[64]{};
		const int length = editHandle->GetText(buffer, 64);
		if (length != 4 || buffer[0] != L'c' || buffer[1] != L'w' ||
			buffer[2] != L'3' || buffer[3] != L'2')
		{
			editHandle->Destroy();
			hostHandle->Destroy();
			return 4;
		}
		if (textProp.Get() != L"cw32")
		{
			editHandle->Destroy();
			hostHandle->Destroy();
			return 5;
		}

		editHandle->SetText(L"changed");
		hostHandle->SendMessageW(cw32::WM_COMMAND,
			static_cast<cw32::WPARAM>((cw32::EN_CHANGE << 16) | 0u),
			reinterpret_cast<cw32::LPARAM>(editHandle));
		if (name.Get() != L"changed")
		{
			editHandle->Destroy();
			hostHandle->Destroy();
			return 6;
		}

		// 2. WndCheckProperty: BM_GETCHECK/BM_SETCHECK and BN_CLICKED notification.
		ButtonWnd check;
		auto checkParams = ChildParams(hostHandle, 120, 24);
		checkParams.style |= 0x0003u; // BS_AUTOCHECKBOX
		auto* checkHandle = check.Create(checkParams);
		if (!checkHandle)
		{
			editHandle->Destroy();
			hostHandle->Destroy();
			return 7;
		}
		cw32::Property<bool> checked{ false };
		cw32::WndCheckProperty checkProp{ checkHandle };
		if (!checked.BindTwoWay(checkProp) || checked.Get() || checkProp.Get())
		{
			checkHandle->Destroy();
			editHandle->Destroy();
			hostHandle->Destroy();
			return 8;
		}
		checked = true;
		if (!checkProp.Get() ||
			checkHandle->SendMessageW(cw32::BM_GETCHECK, 0, 0) != cw32::BST_CHECKED)
		{
			checkHandle->Destroy();
			editHandle->Destroy();
			hostHandle->Destroy();
			return 9;
		}
		checkHandle->SendMessageW(cw32::BM_SETCHECK, cw32::BST_UNCHECKED, 0);
		hostHandle->SendMessageW(cw32::WM_COMMAND,
			static_cast<cw32::WPARAM>((cw32::BN_CLICKED << 16) | 0u),
			reinterpret_cast<cw32::LPARAM>(checkHandle));
		if (checked.Get())
		{
			checkHandle->Destroy();
			editHandle->Destroy();
			hostHandle->Destroy();
			return 10;
		}

		// 3. State and scroll proxies: native and tagged virtual views.
		cw32::WndEnabledProperty enabledProp{ editHandle };
		if (!enabledProp.Get()) return 14;
		enabledProp = false;
		if (enabledProp.Get() || editHandle->IsEnabled()) return 15;
		enabledProp = true;
		if (!enabledProp.Get()) return 16;

		cw32::WndScrollProperty scrollProp{ editHandle, cw32::SB_VERT };
		if (scrollProp.Get() != 0) return 17;
		scrollProp = 0;

		class VirtualChild : public cw32::VirtualWndImpl<> {};
		VirtualChild virtualChild;
		cw32::IWnd& virtualView = virtualChild;
		cw32::WndVisibleProperty visibleProp{ virtualView };
		if (visibleProp.Get()) return 18;
		visibleProp = true;
		if (!visibleProp.Get()) return 19;
		cw32::WndEnabledProperty virtualEnabled{ virtualView };
		virtualEnabled = false;
		if (virtualEnabled.Get()) return 20;
		virtualEnabled = true;
		if (!virtualEnabled.Get()) return 21;

		checkHandle->Destroy();
		editHandle->Destroy();
		hostHandle->Destroy();
	}

	// 3. Raw native parent fallback: subclassing chains the original WndProc.
	{
		auto* module = reinterpret_cast<cw32::Instance*>(&::__ImageBase);
		auto* rawHost = cw32::Wnd::Create(0, L"STATIC", nullptr,
			cw32::ws_popup, 0, 0, 300, 100, nullptr, nullptr, module, nullptr);
		if (!rawHost) return 22;
		EditWnd edit;
		auto* editHandle = edit.Create(ChildParams(rawHost, 160, 24));
		if (!editHandle) { rawHost->Destroy(); return 23; }
		cw32::Property<std::wstring> name{};
		cw32::WndTextProperty textProp{ editHandle };
		if (!name.BindTwoWay(textProp))
		{
			editHandle->Destroy();
			rawHost->Destroy();
			return 24;
		}
		name = L"initial";
		editHandle->SetText(L"raw-change");
		rawHost->SendMessageW(cw32::WM_COMMAND,
			static_cast<cw32::WPARAM>((cw32::EN_CHANGE << 16) | 0u),
			reinterpret_cast<cw32::LPARAM>(editHandle));
		if (name.Get() != L"raw-change")
		{
			editHandle->Destroy();
			rawHost->Destroy();
			return 25;
		}
		editHandle->Destroy();
		rawHost->Destroy();
	}

	// 4. StaticBstr: read-only layout is [uint32 byteLength][WCHAR chars...][L'\0'].
	{
		constexpr auto namespaceBstr = cw32::StaticBstr<cw32::u16<"ROOT\\CIMV2">>{};
		static_assert(namespaceBstr.byteLength == 20u);
		static_assert(namespaceBstr.Length() == 10u);
		static_assert(cw32::StaticBstr<cw32::u16<"ROOT\\CIMV2">>::ByteLength() == 20u);
		if (namespaceBstr.byteLength != 20u) return 11;

		const cw32::BSTR text = namespaceBstr.Get();
		const auto* prefix = reinterpret_cast<const std::uint32_t*>(
			reinterpret_cast<const cw32::BYTE*>(text) - sizeof(std::uint32_t));
		if (*prefix != 20u) return 12;
		if (text[0] != L'R' || text[4] != L'\\' || text[9] != L'2' || text[10] != L'\0')
			return 13;
	}

	// 4. WmiQuery metadata compiles without SDK headers or runtime allocation.
	{
		using LoadQuery = cw32::WmiQuery<
			cw32::u16<"SELECT LoadPercentage FROM Win32_Processor">,
			cw32::WmiField<cw32::u16<"LoadPercentage">, std::uint32_t>>;
		static_assert(LoadQuery::field_count == 1);
		static_assert(std::is_same_v<
			std::tuple_element_t<0, decltype(LoadQuery::Row{}.values)>,
			std::uint32_t>);
	}

	return 0;
}
