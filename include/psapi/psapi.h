#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class PsApi : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(BOOL, EnumerateProcesses, EnumProcesses, 12, (DWORD* processIds, DWORD bytes, DWORD* returned))
		DECLARE_STATIC_METHOD(BOOL, QueryWorkingSet, QueryWorkingSet, 12, (Process* process, void* information, DWORD length))
	};
}
