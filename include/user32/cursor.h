#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	DECLARE_HANDLE_WRAPPER(Cursor,
		DECLARE_METHOD(BOOL, Destroy, DestroyCursor, 4, ())
		DECLARE_METHOD(Cursor*, Activate, SetCursor, 4, ())
		DECLARE_STATIC_METHOD(Cursor*, Load, LoadCursorW, 8, (Instance* instance, const WCHAR* name))
		DECLARE_STATIC_METHOD(INT, Show, ShowCursor, 4, (BOOL show))
		DECLARE_STATIC_METHOD(BOOL, Clip, ClipCursor, 4, (const RECT* rect))
		DECLARE_STATIC_METHOD(BOOL, GetPos, GetCursorPos, 4, (POINT* point))
		DECLARE_STATIC_METHOD(BOOL, SetPos, SetCursorPos, 8, (INT x, INT y))
	)

	DECLARE_HANDLE_WRAPPER(Icon,
		DECLARE_METHOD(BOOL, Destroy, DestroyIcon, 4, ())
		DECLARE_STATIC_METHOD(Icon*, Load, LoadIconW, 8, (Instance* instance, const WCHAR* name))
		DECLARE_STATIC_METHOD(Icon*, LoadImage, LoadImageW, 24, (Instance* instance, const WCHAR* name, UINT type, INT width, INT height, UINT flags))
	)
}
