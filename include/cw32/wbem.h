#pragma once

#include "../types.h"
#include "../com/win32.h"
#include "../ole32/com.h"
#include "wnd_impl.h"

#include <cstddef>
#include <cstdint>
#include <tuple>
#include <type_traits>
#include <utility>

namespace cw32
{
	using BSTR = WCHAR*;
	using VARIANT_BOOL = SHORT;
}

namespace cw32::com::abi
{
	using ::cw32::BSTR;
	using ::cw32::WCHAR;
	using ::cw32::WORD;
	using ::cw32::LONG;
	using ::cw32::ULONG;
	using ::cw32::UINT;
	using ::cw32::LCID;
	using ::cw32::SHORT;
	using ::cw32::USHORT;
	using ::cw32::LONGLONG;
	using ::cw32::ULONGLONG;
	using ::cw32::BYTE;
	using ::cw32::VARIANT_BOOL;
	using ::cw32::com::IUnknown;
	using ::cw32::com::REFIID;

	inline constexpr WORD VT_EMPTY = 0;
	inline constexpr WORD VT_I2 = 2;
	inline constexpr WORD VT_I4 = 3;
	inline constexpr WORD VT_BSTR = 8;
	inline constexpr WORD VT_BOOL = 11;
	inline constexpr WORD VT_UI2 = 18;
	inline constexpr WORD VT_UI4 = 19;
	inline constexpr WORD VT_I8 = 20;
	inline constexpr WORD VT_UI8 = 21;

	using CIMTYPE = LONG;

	struct __declspec(uuid("00020400-0000-0000-C000-000000000046")) IDispatch : IUnknown
	{
		virtual HRESULT __stdcall GetTypeInfoCount(UINT* count) noexcept = 0;
		virtual HRESULT __stdcall GetTypeInfo(UINT index, LCID lcid, void** typeInfo) noexcept = 0;
		virtual HRESULT __stdcall GetIDsOfNames(REFIID iid, const WCHAR** names,
			UINT count, LCID lcid, LONG* dispatchIds) noexcept = 0;
		virtual HRESULT __stdcall Invoke(LONG dispatchId, REFIID iid, LCID lcid,
			WORD flags, void* parameters, void* result, void* exceptionInfo,
			UINT* argumentError) noexcept = 0;
	};

	struct DECIMAL
	{
		USHORT wReserved;
		union
		{
			struct { BYTE scale; BYTE sign; };
			USHORT signscale;
		};
		ULONG Hi32;
		union
		{
			struct { ULONG Lo32; ULONG Mid32; };
			ULONGLONG Lo64;
		};
	};

	struct VARIANT
	{
		union
		{
			struct
			{
				WORD vt;
				WORD reserved1;
				WORD reserved2;
				WORD reserved3;
				union
				{
					LONG lVal;
					ULONG ulVal;
					LONGLONG llVal;
					ULONGLONG ullVal;
					SHORT iVal;
					VARIANT_BOOL boolVal;
					BSTR bstrVal;
					IUnknown* punkVal;
					void* byref;
					struct { void* record; void* recordInfo; } brecVal;
				};
			};
			DECIMAL decVal;
		};
	};

	static_assert(sizeof(VARIANT) == (sizeof(void*) == 8 ? 24 : 16));

	struct IWbemContext;
	struct IWbemObjectSink;
	struct IWbemCallResult;
	struct IWbemClassObject;
	struct IEnumWbemClassObject;

	struct __declspec(uuid("9556DC99-828C-11CF-A37E-00AA003240C7")) IWbemServices : IDispatch
	{
		virtual HRESULT __stdcall OpenNamespace(BSTR path, LONG flags,
			IWbemContext* context, IWbemServices** result) noexcept = 0;
		virtual HRESULT __stdcall CancelAsyncCall(IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall QueryObjectSink(LONG flags, IWbemObjectSink** sink) noexcept = 0;
		virtual HRESULT __stdcall GetObject(BSTR path, LONG flags, IWbemContext* context,
			IWbemClassObject** object, IWbemCallResult** callResult) noexcept = 0;
		virtual HRESULT __stdcall GetObjectAsync(BSTR path, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall PutClass(IWbemClassObject* object, LONG flags,
			IWbemContext* context, IWbemCallResult** callResult) noexcept = 0;
		virtual HRESULT __stdcall PutClassAsync(IWbemClassObject* object, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall DeleteClass(BSTR path, LONG flags,
			IWbemContext* context, IWbemCallResult** callResult) noexcept = 0;
		virtual HRESULT __stdcall DeleteClassAsync(BSTR path, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall CreateClassEnum(BSTR superclass, LONG flags,
			IWbemContext* context, IEnumWbemClassObject** enumerator) noexcept = 0;
		virtual HRESULT __stdcall CreateClassEnumAsync(BSTR superclass, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall PutInstance(IWbemClassObject* instance, LONG flags,
			IWbemContext* context, IWbemCallResult** callResult) noexcept = 0;
		virtual HRESULT __stdcall PutInstanceAsync(IWbemClassObject* instance, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall DeleteInstance(BSTR path, LONG flags,
			IWbemContext* context, IWbemCallResult** callResult) noexcept = 0;
		virtual HRESULT __stdcall DeleteInstanceAsync(BSTR path, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall CreateInstanceEnum(BSTR className, LONG flags,
			IWbemContext* context, IEnumWbemClassObject** enumerator) noexcept = 0;
		virtual HRESULT __stdcall CreateInstanceEnumAsync(BSTR className, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall ExecQuery(BSTR queryLanguage, BSTR query, LONG flags,
			IWbemContext* context, IEnumWbemClassObject** enumerator) noexcept = 0;
		virtual HRESULT __stdcall ExecQueryAsync(BSTR queryLanguage, BSTR query, LONG flags,
			IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall ExecNotificationQuery(BSTR queryLanguage, BSTR query,
			LONG flags, IWbemContext* context, IEnumWbemClassObject** enumerator) noexcept = 0;
		virtual HRESULT __stdcall ExecNotificationQueryAsync(BSTR queryLanguage, BSTR query,
			LONG flags, IWbemContext* context, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall ExecMethod(BSTR path, BSTR methodName, LONG flags,
			IWbemContext* context, IWbemClassObject* inParameters,
			IWbemClassObject** outParameters, IWbemCallResult** callResult) noexcept = 0;
		virtual HRESULT __stdcall ExecMethodAsync(BSTR path, BSTR methodName, LONG flags,
			IWbemContext* context, IWbemClassObject* inParameters,
			IWbemObjectSink* sink) noexcept = 0;
	};

	struct __declspec(uuid("DC12A687-737F-11CF-884D-00AA004B2E24")) IWbemLocator : IDispatch
	{
		virtual HRESULT __stdcall ConnectServer(BSTR networkResource, BSTR user, BSTR password,
			BSTR locale, LONG securityFlags, BSTR authority, IWbemContext* context,
			IWbemServices** services) noexcept = 0;
	};

	struct __declspec(uuid("DC12A681-737F-11CF-884D-00AA004B2E24")) IWbemClassObject : IDispatch
	{
		virtual HRESULT __stdcall Get(const WCHAR* name, LONG flags, VARIANT* value,
			CIMTYPE* type, LONG* flavor) noexcept = 0;
		virtual HRESULT __stdcall GetAsync(const WCHAR* name, LONG flags,
			IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall Put(const WCHAR* name, LONG flags, VARIANT* value,
			CIMTYPE type) noexcept = 0;
		virtual HRESULT __stdcall PutAsync(const WCHAR* name, LONG flags, VARIANT* value,
			CIMTYPE type, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall Delete(const WCHAR* name, LONG flags) noexcept = 0;
		virtual HRESULT __stdcall DeleteAsync(const WCHAR* name, LONG flags,
			IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall BeginEnumeration(LONG flags) noexcept = 0;
		virtual HRESULT __stdcall Next(LONG flags, BSTR* name, VARIANT* value,
			CIMTYPE* type, LONG* flavor) noexcept = 0;
		virtual HRESULT __stdcall EndEnumeration() noexcept = 0;
		virtual HRESULT __stdcall GetPropertyQualifierSet(const WCHAR* name,
			void** qualifierSet) noexcept = 0;
		virtual HRESULT __stdcall GetObjectText(LONG flags, BSTR* text) noexcept = 0;
		virtual HRESULT __stdcall SpawnDerivedClass(LONG flags,
			IWbemClassObject** object) noexcept = 0;
		virtual HRESULT __stdcall SpawnInstance(LONG flags,
			IWbemClassObject** object) noexcept = 0;
		virtual HRESULT __stdcall CompareTo(LONG flags, IWbemClassObject* other) noexcept = 0;
		virtual HRESULT __stdcall GetPropertyOrigin(const WCHAR* name, BSTR* className) noexcept = 0;
		virtual HRESULT __stdcall InheritsFrom(const WCHAR* className) noexcept = 0;
		virtual HRESULT __stdcall GetMethod(const WCHAR* name, LONG flags,
			IWbemClassObject** inSignature, IWbemClassObject** outSignature) noexcept = 0;
		virtual HRESULT __stdcall PutMethod(const WCHAR* name, LONG flags,
			IWbemClassObject* inSignature, IWbemClassObject* outSignature) noexcept = 0;
		virtual HRESULT __stdcall DeleteMethod(const WCHAR* name, LONG flags) noexcept = 0;
		virtual HRESULT __stdcall BeginMethodEnumeration(LONG flags) noexcept = 0;
		virtual HRESULT __stdcall NextMethod(LONG flags, BSTR* name,
			IWbemClassObject** inSignature, IWbemClassObject** outSignature) noexcept = 0;
		virtual HRESULT __stdcall EndMethodEnumeration() noexcept = 0;
		virtual HRESULT __stdcall GetMethodQualifierSet(const WCHAR* name,
			void** qualifierSet) noexcept = 0;
		virtual HRESULT __stdcall GetMethodOrigin(const WCHAR* methodName,
			const WCHAR* className) noexcept = 0;
	};

	struct __declspec(uuid("027947E1-D731-11CE-A357-000000000001")) IEnumWbemClassObject : IUnknown
	{
		virtual HRESULT __stdcall Reset() noexcept = 0;
		virtual HRESULT __stdcall Next(LONG timeout, ULONG count,
			IWbemClassObject** objects, ULONG* returned) noexcept = 0;
		virtual HRESULT __stdcall NextAsync(ULONG count, IWbemObjectSink* sink) noexcept = 0;
		virtual HRESULT __stdcall Clone(IEnumWbemClassObject** enumerator) noexcept = 0;
		virtual HRESULT __stdcall Skip(LONG timeout, ULONG count) noexcept = 0;
	};
}

namespace cw32::com
{
	using abi::IDispatch;
	using abi::IWbemLocator;
	using abi::IWbemServices;
	using abi::IWbemClassObject;
	using abi::IEnumWbemClassObject;
	using abi::IWbemContext;
	using abi::VARIANT;
	using abi::CIMTYPE;

	inline constexpr GUID CLSID_WbemLocator{
		0x4590F811u, 0x1D3Au, 0x11D0u,
		{ 0x89u, 0x1Fu, 0x00u, 0xAAu, 0x00u, 0x4Bu, 0x2Eu, 0x24u } };
	inline constexpr GUID IID_IWbemLocator{
		0xDC12A687u, 0x737Fu, 0x11CFu,
		{ 0x88u, 0x4Du, 0x00u, 0xAAu, 0x00u, 0x4Bu, 0x2Eu, 0x24u } };
	inline constexpr GUID IID_IWbemServices{
		0x9556DC99u, 0x828Cu, 0x11CFu,
		{ 0xA3u, 0x7Eu, 0x00u, 0xAAu, 0x00u, 0x32u, 0x40u, 0xC7u } };
	inline constexpr GUID IID_IWbemClassObject{
		0xDC12A681u, 0x737Fu, 0x11CFu,
		{ 0x88u, 0x4Du, 0x00u, 0xAAu, 0x00u, 0x4Bu, 0x2Eu, 0x24u } };
	inline constexpr GUID IID_IEnumWbemClassObject{
		0x027947E1u, 0xD731u, 0x11CEu,
		{ 0xA3u, 0x57u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x01u } };
}

namespace cw32::com::abi
{
	inline constexpr ::cw32::GUID CLSID_WbemLocator = ::cw32::com::CLSID_WbemLocator;
	inline constexpr ::cw32::GUID IID_IWbemLocator = ::cw32::com::IID_IWbemLocator;
	inline constexpr ::cw32::GUID IID_IWbemServices = ::cw32::com::IID_IWbemServices;
	inline constexpr ::cw32::GUID IID_IWbemClassObject = ::cw32::com::IID_IWbemClassObject;
	inline constexpr ::cw32::GUID IID_IEnumWbemClassObject = ::cw32::com::IID_IEnumWbemClassObject;
}

namespace cw32
{
	using com::IWbemLocator;
	using com::IWbemServices;
	using com::IWbemClassObject;
	using com::IEnumWbemClassObject;
	using com::IWbemContext;
	using com::VARIANT;
	using com::CIMTYPE;
	using com::CLSID_WbemLocator;
	using com::IID_IWbemLocator;
	using com::IID_IWbemServices;
	using com::IID_IWbemClassObject;
	using com::IID_IEnumWbemClassObject;

	CW32_IMPORT(HRESULT, VariantClear, VariantClear, 4, (VARIANT* value));
	CW32_IMPORT(HRESULT, CoSetProxyBlanket, CoSetProxyBlanket, 32,
		(com::IUnknown* proxy, DWORD authenticationService, DWORD authorizationService,
			WCHAR* serverPrincipalName, DWORD authenticationLevel, DWORD impersonationLevel,
			void* authenticationInfo, DWORD capabilities));

	template<auto Str>
	struct StaticBstr
	{
		static constexpr std::size_t character_count = Str.size();
		static constexpr std::uint32_t byte_length =
			character_count > 0
				? static_cast<std::uint32_t>((character_count - 1) * sizeof(WCHAR))
				: 0u;

		static consteval WCHAR SourceAt(std::size_t index) noexcept
		{
			if constexpr (requires { Str.data(); })
				return static_cast<WCHAR>(Str.data()[index]);
			else
				return static_cast<WCHAR>(static_cast<unsigned char>(Str.value[index]));
		}

		std::uint32_t byteLength;
		WCHAR chars[character_count > 0 ? character_count : 1];

		constexpr StaticBstr() noexcept
			: byteLength(byte_length), chars{}
		{
			for (std::size_t i = 0; i < character_count; ++i)
				chars[i] = SourceAt(i);
			if (character_count == 0)
				chars[0] = L'\0';
		}

		[[nodiscard]] BSTR Get() const noexcept
		{
			return const_cast<WCHAR*>(chars);
		}

		[[nodiscard]] const WCHAR* Data() const noexcept { return chars; }
		[[nodiscard]] constexpr std::size_t Length() const noexcept
			{ return character_count > 0 ? character_count - 1 : 0; }
		[[nodiscard]] static constexpr std::uint32_t ByteLength() noexcept
			{ return byte_length; }
	};

	template<auto Str>
	inline constexpr StaticBstr<Str> static_bstr{};

	template<auto Name, typename T>
	struct WmiField
	{
		using ValueType = T;
		static constexpr auto name = Name;
		static constexpr BSTR NameBstr() noexcept
			{ return StaticBstr<Name>::Get(); }
	};

	namespace wbem_detail
	{
		struct ScopedVariant
		{
			VARIANT value{};

			ScopedVariant() noexcept = default;
			ScopedVariant(const ScopedVariant&) = delete;
			ScopedVariant& operator=(const ScopedVariant&) = delete;
			~ScopedVariant() noexcept
			{
				if (value.vt != 0) (void)cw32::VariantClear(&value);
			}
		};

		template<typename T>
		[[nodiscard]] inline T ConvertVariant(const VARIANT& value) noexcept
		{
			if constexpr (std::same_as<T, bool>)
			{
				if (value.vt == 11 /*VT_BOOL*/) return value.boolVal != 0;
				if (value.vt == 3 /*VT_I4*/) return value.lVal != 0;
				if (value.vt == 19 /*VT_UI4*/) return value.ulVal != 0;
				return false;
			}
			else if constexpr (std::is_integral_v<T>)
			{
				switch (value.vt)
				{
				case 2: return static_cast<T>(value.iVal);
				case 3: return static_cast<T>(value.lVal);
				case 18: return static_cast<T>(static_cast<USHORT>(value.ulVal));
				case 19: return static_cast<T>(value.ulVal);
				case 20: return static_cast<T>(value.llVal);
				case 21: return static_cast<T>(value.ullVal);
				default: return static_cast<T>(0);
				}
			}
			else if constexpr (std::same_as<T, const WCHAR*> || std::same_as<T, WCHAR*>)
			{
				return value.vt == 8 ? static_cast<T>(value.bstrVal) : static_cast<T>(nullptr);
			}
			else
			{
				return T{};
			}
		}
	}

	template<typename... Fields>
	struct WmiRow
	{
		std::tuple<typename Fields::ValueType...> values{};

		template<std::size_t Index>
		[[nodiscard]] decltype(auto) Get() & noexcept
			{ return std::get<Index>(values); }
		template<std::size_t Index>
		[[nodiscard]] const auto& Get() const& noexcept
			{ return std::get<Index>(values); }
	};

	class WmiSession
	{
		com::com_ptr<IWbemServices> m_services{};

	public:
		WmiSession() noexcept = default;
		WmiSession(const WmiSession&) = delete;
		WmiSession& operator=(const WmiSession&) = delete;

		[[nodiscard]] HRESULT Connect(BSTR resource = nullptr,
			BSTR user = nullptr, BSTR password = nullptr,
			BSTR locale = nullptr, LONG securityFlags = 0,
			BSTR authority = nullptr) noexcept
		{
			com::com_ptr<IWbemLocator> locator;
			HRESULT hr = Com::CoCreateInstance(cw32::com::CLSID_WbemLocator, nullptr,
				0x00000001u /* CLSCTX_INPROC_SERVER */, cw32::com::IID_IWbemLocator,
				locator.put_void());
			if (com::FAILED(hr) || !locator) return hr;
			BSTR target = resource ? resource : static_bstr<u16<"ROOT\\CIMV2">>.Get();
			hr = locator->ConnectServer(target, user, password, locale,
				securityFlags, authority, nullptr, m_services.put());
			if (com::FAILED(hr) || !m_services) return hr;
			return cw32::CoSetProxyBlanket(m_services.get(), 10, 0, nullptr, 3, 3, nullptr, 0);
		}

		[[nodiscard]] bool IsConnected() const noexcept { return static_cast<bool>(m_services); }

		[[nodiscard]] HRESULT ExecQuery(BSTR queryLanguage, BSTR query, LONG flags,
			IEnumWbemClassObject** enumerator) const noexcept
		{
			if (!m_services || !enumerator) return com::E_POINTER;
			*enumerator = nullptr;
			return m_services->ExecQuery(queryLanguage, query, flags, nullptr, enumerator);
		}
	};

	template<auto Wql, typename... Fields>
	class WmiQuery
	{
	public:
		using Row = WmiRow<Fields...>;
		static constexpr auto query = Wql;
		static constexpr std::size_t field_count = sizeof...(Fields);

		[[nodiscard]] static constexpr BSTR QueryText() noexcept
			{ return StaticBstr<Wql>::Get(); }

		template<std::size_t Index>
		static bool ExtractField(Row& row, IWbemClassObject& object) noexcept
		{
			using FieldType = std::tuple_element_t<Index, std::tuple<Fields...>>;
			wbem_detail::ScopedVariant variant;
			CIMTYPE type = 0;
			LONG flavor = 0;
			const HRESULT hr = object.Get(FieldType::NameBstr(), 0,
				&variant.value, &type, &flavor);
			if (com::FAILED(hr)) return false;
			std::get<Index>(row.values) =
				wbem_detail::ConvertVariant<typename FieldType::ValueType>(variant.value);
			return true;
		}

		static bool ExtractRow(Row& row, IWbemClassObject& object) noexcept
		{
			return [&]<std::size_t... I>(std::index_sequence<I...>) noexcept
			{
				bool ok = true;
				((ok = ExtractField<I>(row, object) && ok), ...);
				return ok;
			}(std::make_index_sequence<sizeof...(Fields)>{});
		}

		static HRESULT Execute(const WmiSession& session, Row* rows,
			std::size_t capacity, std::size_t* count = nullptr) noexcept
		{
			if (count) *count = 0;
			if (!rows || capacity == 0) return com::E_POINTER;
			com::com_ptr<IEnumWbemClassObject> enumerator;
			HRESULT hr = session.ExecQuery(
				static_bstr<u16<"WQL">>.Get(), QueryText(), 0x00000020u /* WBEM_FLAG_FORWARD_ONLY */,
				enumerator.put());
			if (com::FAILED(hr) || !enumerator) return hr;

			std::size_t produced = 0;
			while (produced < capacity)
			{
				com::com_ptr<IWbemClassObject> object;
				ULONG returned = 0;
				hr = enumerator->Next(-1, 1, object.put(), &returned);
				if (com::FAILED(hr) || returned == 0 || !object) break;
				Row row{};
				if (ExtractRow(row, *object.get()))
					rows[produced++] = std::move(row);
				if (hr == com::S_FALSE) break;
			}
			if (count) *count = produced;
			return com::S_OK;
		}
	};
}
