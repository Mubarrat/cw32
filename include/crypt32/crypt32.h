#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	struct DataBlob
	{
		DWORD size;
		BYTE* data;
	};
	using DATA_BLOB = DataBlob;

	inline constexpr DWORD cryptprotect_ui_forbidden = 0x00000001u;
	inline constexpr DWORD cryptprotect_local_machine = 0x00000004u;
	inline constexpr DWORD crypt_string_base64 = 0x00000001u;
	inline constexpr DWORD crypt_string_hex_raw = 0x0000000Cu;

	class Cryptography : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(BOOL, Protect, CryptProtectData, 28, (DataBlob* dataIn, const WCHAR* description, DataBlob* entropy, void* reserved, void* prompt, DWORD flags, DataBlob* dataOut))
		DECLARE_STATIC_METHOD(BOOL, Unprotect, CryptUnprotectData, 28, (DataBlob* dataIn, WCHAR** description, DataBlob* entropy, void* reserved, void* prompt, DWORD flags, DataBlob* dataOut))
		DECLARE_STATIC_METHOD(BOOL, BinaryToString, CryptBinaryToStringW, 20, (const BYTE* binary, DWORD binaryLength, DWORD flags, WCHAR* text, DWORD* textCapacity))
		DECLARE_STATIC_METHOD(BOOL, StringToBinary, CryptStringToBinaryW, 28, (const WCHAR* text, DWORD textLength, DWORD flags, BYTE* binary, DWORD* binaryLength, DWORD* skip, DWORD* flagsUsed))
	};
}
