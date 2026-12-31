#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class Input : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(SHORT, GetKeyState, GetKeyState, 4, (INT key))
		DECLARE_STATIC_METHOD(SHORT, GetAsyncKeyState, GetAsyncKeyState, 4, (INT key))
		DECLARE_STATIC_METHOD(BOOL, GetKeyboardState, GetKeyboardState, 4, (BYTE* states))
		DECLARE_STATIC_METHOD(BOOL, SetKeyboardState, SetKeyboardState, 4, (const BYTE* states))
		DECLARE_STATIC_METHOD(UINT, MapVirtualKey, MapVirtualKeyW, 8, (UINT code, UINT mapType))
		DECLARE_STATIC_METHOD(INT, GetKeyNameText, GetKeyNameTextW, 12, (LONG scanCode, WCHAR* buffer, INT capacity))
		DECLARE_STATIC_METHOD(BOOL, GetCursorPos, GetCursorPos, 4, (POINT* point))
		DECLARE_STATIC_METHOD(BOOL, SetCursorPos, SetCursorPos, 8, (INT x, INT y))
		DECLARE_STATIC_METHOD(BOOL, SwapMouseButton, SwapMouseButton, 4, (BOOL swap))
		DECLARE_STATIC_METHOD(UINT, GetDoubleClickTime, GetDoubleClickTime, 0, ())
		DECLARE_STATIC_METHOD(UINT, GetCaretBlinkTime, GetCaretBlinkTime, 0, ())
		DECLARE_STATIC_METHOD(BOOL, SetCaretBlinkTime, SetCaretBlinkTime, 4, (UINT milliseconds))
		DECLARE_STATIC_METHOD(BOOL, GetLastInputInfo, GetLastInputInfo, 4, (void* information))
		DECLARE_STATIC_METHOD(UINT, Send, SendInput, 12, (UINT count, void* inputs, INT inputSize))
		DECLARE_STATIC_METHOD(BOOL, Block, BlockInput, 4, (BOOL block))
	};
}
