#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	inline constexpr DWORD bcrypt_use_system_preferred_rng = 0x00000002u;
	inline constexpr DWORD bcrypt_alg_handle_hmac_flag = 0x00000008u;
	inline constexpr DWORD bcrypt_provider_flag_hmac_interface = 0x00000008u;

	DECLARE_HANDLE_WRAPPER(BcryptAlgorithm,
		DECLARE_METHOD(LONG, Close, BCryptCloseAlgorithmProvider, 8, (DWORD flags))
		DECLARE_METHOD(LONG, Random, BCryptGenRandom, 16, (BYTE* buffer, DWORD length, DWORD flags))
		DECLARE_METHOD(LONG, GetProperty, BCryptGetProperty, 24, (const WCHAR* property, BYTE* output, DWORD outputLength, DWORD* result, DWORD flags))
		DECLARE_METHOD(LONG, SetProperty, BCryptSetProperty, 20, (const WCHAR* property, const BYTE* input, DWORD inputLength, DWORD flags))
		DECLARE_METHOD(LONG, CreateHash, BCryptCreateHash, 28, (BYTE* object, DWORD objectSize, const BYTE* secret, DWORD secretSize, DWORD flags, BcryptHash** result))
		DECLARE_STATIC_METHOD(LONG, Open, BCryptOpenAlgorithmProvider, 16, (const WCHAR* algorithm, const WCHAR* implementation, DWORD flags, BcryptAlgorithm** result))
	)

	DECLARE_HANDLE_WRAPPER(BcryptHash,
		DECLARE_METHOD(LONG, AddData, BCryptHashData, 16, (const BYTE* input, DWORD inputLength, DWORD flags))
		DECLARE_METHOD(LONG, Finish, BCryptFinishHash, 16, (BYTE* output, DWORD outputLength, DWORD flags))
		DECLARE_METHOD(LONG, Destroy, BCryptDestroyHash, 4, ())
	)
}
