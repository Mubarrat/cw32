#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class Version : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(DWORD, Size, GetFileVersionInfoSizeW, 8, (const WCHAR* fileName, DWORD* handle))
		DECLARE_STATIC_METHOD(BOOL, Load, GetFileVersionInfoW, 16, (const WCHAR* fileName, DWORD handle, DWORD length, void* data))
		DECLARE_STATIC_METHOD(BOOL, Query, VerQueryValueW, 16, (const void* block, const WCHAR* subBlock, void** buffer, UINT* length))
	};
}
