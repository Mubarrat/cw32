#pragma once

#if !defined(_WIN32)
#error cw32 targets Windows.
#endif

#include <cstddef>
#include <cstdint>
#include <type_traits>

#ifndef GUID_DEFINED
#define GUID_DEFINED
typedef struct _GUID
{
	std::uint32_t data1;
	std::uint16_t data2;
	std::uint16_t data3;
	std::uint8_t data4[8];
} GUID;
#endif

namespace cw32
{
	using VOID = void;
	using BOOL = std::int32_t;
	using BOOLEAN = std::uint8_t;
	using BYTE = std::uint8_t;
	using CHAR = char;
	using WCHAR = wchar_t;
	using WORD = std::uint16_t;
	using DWORD = std::uint32_t;
	using LONG = std::int32_t;
	using ULONG = std::uint32_t;
	using LONGLONG = std::int64_t;
	using ULONGLONG = std::uint64_t;
	using INT = std::int32_t;
	using UINT = std::uint32_t;
	using SHORT = std::int16_t;
	using USHORT = std::uint16_t;
	using SIZE_T = std::size_t;
	using SSIZE_T = std::intptr_t;
	using LONG_PTR = std::intptr_t;
	using ULONG_PTR = std::uintptr_t;
	using DWORD_PTR = std::uintptr_t;
	using UINT_PTR = std::uintptr_t;
	using INT_PTR = std::intptr_t;
	using LPARAM = LONG_PTR;
	using WPARAM = UINT_PTR;
	using LRESULT = LONG_PTR;
	using HRESULT = std::int32_t;
	using ATOM = WORD;
	using COLORREF = DWORD;
	using ACCESS_MASK = DWORD;
	using LANGID = WORD;
	using LCID = DWORD;
	using HFILE = INT;

	class BaseHandle;
	class Wnd;
	struct IWnd;
	struct VirtualWnd;
	class Instance;
	class Module;
	class KernelObject;
	class Process;
	class Thread;
	class DeviceContext;
	class Bitmap;
	class Brush;
	class Font;
	class Pen;
	class Region;
	class Icon;
	class Cursor;
	class Menu;
	class Monitor;
	class Hook;
	class Palette;
	class GraphicsObject;
	class RegistryKey;
	class Service;
	class ServiceManager;
	class AccessToken;
	class Socket;
	class GlobalMemory;
	class LocalMemory;
	class Desktop;
	class WindowStation;
	class Event;
	class Mutex;
	class Semaphore;
	class FileMapping;
	class FindHandle;
	class Thumbnail;
	class ImageList;
	class DropHandle;
	class DpiAwarenessContext;
	class BcryptAlgorithm;
	class BcryptHash;
	class HttpSession;
	class HttpConnection;
	class HttpRequest;

	using FARPROC = INT_PTR (__stdcall*)();
	using PROC = FARPROC;
	using WNDPROC = LRESULT (__stdcall*)(Wnd*, UINT, WPARAM, LPARAM);
	using TIMERPROC = VOID (__stdcall*)(Wnd*, UINT, UINT_PTR, DWORD);
	using ENUMWINDOWSPROC = BOOL (__stdcall*)(Wnd*, LPARAM);

	struct POINT { LONG x; LONG y; };
	struct SIZE { LONG cx; LONG cy; };
	struct RECT { LONG left; LONG top; LONG right; LONG bottom; };
	struct FILETIME { DWORD low; DWORD high; };
	struct SYSTEMTIME
	{
		WORD year, month, dayOfWeek, day;
		WORD hour, minute, second, milliseconds;
	};
	struct LARGE_INTEGER { LONGLONG quadPart; };
	using GUID = ::GUID;
	struct SECURITY_ATTRIBUTES
	{
		DWORD length;
		void* securityDescriptor;
		BOOL inheritHandle;
	};
	struct OVERLAPPED
	{
		ULONG_PTR internal;
		ULONG_PTR internalHigh;
		union { struct { DWORD offset; DWORD offsetHigh; }; void* pointer; };
		KernelObject* event;
	};
	struct WINDOWPLACEMENT
	{
		UINT length;
		UINT flags;
		UINT showCmd;
		POINT minPosition;
		POINT maxPosition;
		RECT normalPosition;
	};
	struct MSG
	{
		Wnd* window;
		UINT message;
		WPARAM wParam;
		LPARAM lParam;
		DWORD time;
		POINT point;
		DWORD privateValue;
	};
	struct PAINTSTRUCT
	{
		union { DeviceContext* hdc; DeviceContext* dc; };
		union { BOOL fErase; BOOL erase; };
		union { RECT rcPaint; RECT paint; };
		union { BOOL fRestore; BOOL restore; };
		union { BOOL fIncUpdate; BOOL incrementalUpdate; };
		BYTE rgbReserved[32];
	};
	struct CREATESTRUCTW
	{
		void* createParameters;
		Instance* instance;
		Menu* menu;
		Wnd* parent;
		INT height, width, y, x;
		LONG style;
		const WCHAR* name;
		const WCHAR* className;
		DWORD extendedStyle;
	};
	struct MINMAXINFO
	{
		POINT reserved;
		POINT maxSize;
		POINT maxPosition;
		POINT minTrackSize;
		POINT maxTrackSize;
	};
	struct NMHDR
	{
		Wnd* hwndFrom;
		UINT_PTR idFrom;
		UINT code;
	};
	struct SCROLLINFO
	{
		UINT cbSize;
		UINT fMask;
		INT nMin;
		INT nMax;
		UINT nPage;
		INT nPos;
		INT nTrackPos;
	};
	struct WIN32_FIND_DATAW
	{
		DWORD fileAttributes;
		FILETIME creationTime;
		FILETIME lastAccessTime;
		FILETIME lastWriteTime;
		DWORD fileSizeHigh;
		DWORD fileSizeLow;
		DWORD reserved0;
		DWORD reserved1;
		WCHAR fileName[260];
		WCHAR alternateFileName[14];
	};
	struct WNDCLASSEXW
	{
		UINT cbSize;
		UINT style;
		WNDPROC lpfnWndProc;
		INT cbClsExtra;
		INT cbWndExtra;
		Instance* hInstance;
		Icon* hIcon;
		Cursor* hCursor;
		Brush* hbrBackground;
		const WCHAR* lpszMenuName;
		const WCHAR* lpszClassName;
		Icon* hIconSm;
	};

	static_assert(sizeof(BOOL) == 4);
	static_assert(sizeof(DWORD) == 4);
	static_assert(sizeof(LONG) == 4);
	static_assert(sizeof(POINT) == 8);
	static_assert(sizeof(RECT) == 16);
	static_assert(sizeof(GUID) == 16);
	static_assert(sizeof(WCHAR) == 2, "Windows wchar_t must be 16-bit");
	static_assert(sizeof(WNDCLASSEXW) == (sizeof(void*) == 8 ? 80 : 48));
	static_assert(sizeof(MINMAXINFO) == 40);
	static_assert(sizeof(NMHDR) == (sizeof(void*) == 8 ? 24 : 12));
	static_assert(sizeof(SCROLLINFO) == 28);
	static_assert(sizeof(WIN32_FIND_DATAW) == 592);
}
