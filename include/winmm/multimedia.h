#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class Multimedia : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(UINT, BeginPeriod, timeBeginPeriod, 4, (UINT period))
		DECLARE_STATIC_METHOD(UINT, EndPeriod, timeEndPeriod, 4, (UINT period))
		DECLARE_STATIC_METHOD(DWORD, GetTime, timeGetTime, 0, ())
		DECLARE_STATIC_METHOD(UINT, GetDevCaps, timeGetDevCaps, 8, (void* caps, UINT capacity))
		DECLARE_STATIC_METHOD(VOID, GetSystemTime, timeGetSystemTime, 8, (void* time, UINT size))
		DECLARE_STATIC_METHOD(BOOL, PlaySound, PlaySoundW, 12, (const WCHAR* sound, Instance* module, DWORD flags))
		DECLARE_STATIC_METHOD(UINT, OutputDeviceCount, waveOutGetNumDevs, 0, ())
		DECLARE_STATIC_METHOD(UINT, InputDeviceCount, waveInGetNumDevs, 0, ())
		DECLARE_STATIC_METHOD(UINT, MidiOutputDeviceCount, midiOutGetNumDevs, 0, ())
	};
}
