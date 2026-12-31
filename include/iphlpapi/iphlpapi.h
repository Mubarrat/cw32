#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class IpHelper : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(DWORD, GetNetworkParameters, GetNetworkParams, 8, (void* info, DWORD* size))
		DECLARE_STATIC_METHOD(DWORD, GetAdapters, GetAdaptersAddresses, 20, (ULONG family, ULONG flags, void* reserved, void* addresses, DWORD* size))
		DECLARE_STATIC_METHOD(DWORD, GetInterfaceTable, GetIfTable, 12, (void* table, DWORD* size, BOOL order))
		DECLARE_STATIC_METHOD(DWORD, GetIpAddressTable, GetIpAddrTable, 12, (void* table, DWORD* size, BOOL order))
		DECLARE_STATIC_METHOD(DWORD, GetTcpTable, GetTcpTable, 12, (void* table, DWORD* size, BOOL order))
		DECLARE_STATIC_METHOD(DWORD, GetUdpTable, GetUdpTable, 12, (void* table, DWORD* size, BOOL order))
		DECLARE_STATIC_METHOD(DWORD, SendArp, SendARP, 16, (ULONG destinationIp, ULONG sourceIp, void* macAddress, DWORD* macLength))
	};
}
