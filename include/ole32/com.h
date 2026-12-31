#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class Com : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(HRESULT, CoInitializeEx, CoInitializeEx, 8, (void* reserved, DWORD concurrencyModel))
		DECLARE_STATIC_METHOD(VOID, CoUninitialize, CoUninitialize, 0, ())
		DECLARE_STATIC_METHOD(HRESULT, CoCreateInstance, CoCreateInstance, 20, (const GUID& classId, void* outer, DWORD context, const GUID& interfaceId, void** result))
		DECLARE_STATIC_METHOD(HRESULT, CoGetClassObject, CoGetClassObject, 20, (const GUID& classId, DWORD context, void* serverInfo, const GUID& interfaceId, void** result))
		DECLARE_STATIC_METHOD(HRESULT, CoInitializeSecurity, CoInitializeSecurity, 36, (void* securityDescriptor, LONG authenticationServices, void* services, void* reserved1, DWORD authenticationLevel, DWORD impersonationLevel, void* authenticationList, DWORD capabilities, void* reserved3))
		DECLARE_STATIC_METHOD(HRESULT, CoMarshalInterface, CoMarshalInterface, 24, (void* stream, const GUID& interfaceId, void* unknown, DWORD destinationContext, void* destinationContextData, DWORD flags))
		DECLARE_STATIC_METHOD(HRESULT, CoUnmarshalInterface, CoUnmarshalInterface, 12, (void* stream, const GUID& interfaceId, void** result))
		DECLARE_STATIC_METHOD(HRESULT, CoGetApartmentType, CoGetApartmentType, 8, (INT* apartmentType, INT* qualifier))
		DECLARE_STATIC_METHOD(HRESULT, CoIncrementMTAUsage, CoIncrementMTAUsage, 4, (void** cookie))
		DECLARE_STATIC_METHOD(HRESULT, CoDecrementMTAUsage, CoDecrementMTAUsage, 4, (void* cookie))
		DECLARE_STATIC_METHOD(void*, TaskAlloc, CoTaskMemAlloc, 4, (SIZE_T bytes))
		DECLARE_STATIC_METHOD(void*, TaskRealloc, CoTaskMemRealloc, 8, (void* memory, SIZE_T bytes))
		DECLARE_STATIC_METHOD(VOID, TaskFree, CoTaskMemFree, 4, (void* memory))
		DECLARE_STATIC_METHOD(HRESULT, CreateGuid, CoCreateGuid, 4, (GUID* guid))
		DECLARE_STATIC_METHOD(INT, GuidToString, StringFromGUID2, 12, (const GUID& guid, WCHAR* buffer, INT capacity))
		DECLARE_STATIC_METHOD(HRESULT, ClsidToString, StringFromCLSID, 8, (const GUID& clsid, WCHAR** string))
		DECLARE_STATIC_METHOD(HRESULT, StringToClsid, CLSIDFromString, 8, (const WCHAR* string, GUID* clsid))
		DECLARE_STATIC_METHOD(HRESULT, ProgIdToClsid, CLSIDFromProgID, 8, (const WCHAR* progId, GUID* clsid))
		DECLARE_STATIC_METHOD(HRESULT, ClearVariant, PropVariantClear, 4, (void* value))
	};
}
