#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	DECLARE_HANDLE_WRAPPER(Menu,
		DECLARE_METHOD(BOOL, Destroy, DestroyMenu, 4, ())
		DECLARE_METHOD(BOOL, Append, AppendMenuW, 16, (UINT flags, UINT_PTR id, const WCHAR* text))
		DECLARE_METHOD(BOOL, Insert, InsertMenuW, 20, (UINT position, UINT flags, UINT_PTR id, const WCHAR* text))
		DECLARE_METHOD(Menu*, GetSubMenu, GetSubMenu, 8, (INT position))
		DECLARE_METHOD(BOOL, Enable, EnableMenuItem, 12, (UINT id, UINT flags))
		DECLARE_METHOD(BOOL, Check, CheckMenuItem, 12, (UINT id, UINT flags))
		DECLARE_METHOD(INT, GetItemCount, GetMenuItemCount, 4, ())
		DECLARE_METHOD(INT, GetString, GetMenuStringW, 20, (UINT id, WCHAR* buffer, INT capacity, UINT flags))
		DECLARE_METHOD(BOOL, TrackPopup, TrackPopupMenu, 28, (UINT flags, INT x, INT y, INT reserved, Wnd* owner, const RECT* rect))
		DECLARE_STATIC_METHOD(Menu*, Create, CreateMenu, 0, ())
		DECLARE_STATIC_METHOD(Menu*, CreatePopup, CreatePopupMenu, 0, ())
	)
}
