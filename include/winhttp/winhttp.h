#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	inline constexpr DWORD winhttp_access_type_default_proxy = 0;
	inline constexpr DWORD winhttp_access_type_no_proxy = 1;
	inline constexpr DWORD winhttp_access_type_named_proxy = 2;
	inline constexpr DWORD winhttp_access_type_automatic_proxy = 4;

	DECLARE_HANDLE_WRAPPER(HttpSession,
		DECLARE_METHOD(BOOL, Close, WinHttpCloseHandle, 4, ())
		DECLARE_METHOD(HttpConnection*, Connect, WinHttpConnect, 16, (const WCHAR* host, WORD port, DWORD reserved))
		DECLARE_METHOD(BOOL, SetOption, WinHttpSetOption, 16, (DWORD option, void* value, DWORD length))
		DECLARE_METHOD(BOOL, SetTimeouts, WinHttpSetTimeouts, 20, (INT resolve, INT connect, INT send, INT receive))
		DECLARE_STATIC_METHOD(HttpSession*, Open, WinHttpOpen, 20, (const WCHAR* agent, DWORD accessType, const WCHAR* proxy, const WCHAR* proxyBypass, DWORD flags))
	)

	DECLARE_HANDLE_WRAPPER(HttpConnection,
		DECLARE_METHOD(BOOL, Close, WinHttpCloseHandle, 4, ())
		DECLARE_METHOD(HttpRequest*, OpenRequest, WinHttpOpenRequest, 28, (const WCHAR* verb, const WCHAR* path, const WCHAR* version, const WCHAR* referrer, const WCHAR* const* acceptTypes, DWORD flags))
		DECLARE_METHOD(BOOL, SetOption, WinHttpSetOption, 16, (DWORD option, void* value, DWORD length))
	)

	DECLARE_HANDLE_WRAPPER(HttpRequest,
		DECLARE_METHOD(BOOL, Close, WinHttpCloseHandle, 4, ())
		DECLARE_METHOD(BOOL, Send, WinHttpSendRequest, 28, (const WCHAR* headers, DWORD headersLength, void* optional, DWORD optionalLength, DWORD totalLength, ULONG_PTR context))
		DECLARE_METHOD(BOOL, ReceiveResponse, WinHttpReceiveResponse, 8, (void* reserved))
		DECLARE_METHOD(BOOL, QueryHeaders, WinHttpQueryHeaders, 24, (DWORD infoLevel, const WCHAR* name, void* buffer, DWORD* bufferLength, DWORD* index))
		DECLARE_METHOD(BOOL, ReadData, WinHttpReadData, 16, (void* buffer, DWORD bytesToRead, DWORD* bytesRead))
		DECLARE_METHOD(BOOL, QueryDataAvailable, WinHttpQueryDataAvailable, 8, (DWORD* bytesAvailable))
		DECLARE_METHOD(BOOL, SetOption, WinHttpSetOption, 16, (DWORD option, void* value, DWORD length))
	)
}
