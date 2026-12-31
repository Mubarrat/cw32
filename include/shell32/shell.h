#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class Shell : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(HRESULT, SHGetKnownFolderPath, SHGetKnownFolderPath, 16, (const GUID& folderId, DWORD flags, KernelObject* token, WCHAR** path))
		DECLARE_STATIC_METHOD(HRESULT, SHGetKnownFolderIDList, SHGetKnownFolderIDList, 16, (const GUID& folderId, DWORD flags, KernelObject* token, void** itemIdList))
		DECLARE_STATIC_METHOD(INT, SHFileOperationW, SHFileOperationW, 4, (void* operation))
		DECLARE_STATIC_METHOD(BOOL, ShellExecuteExW, ShellExecuteExW, 4, (void* executeInfo))
		DECLARE_STATIC_METHOD(void*, SHBrowseForFolderW, SHBrowseForFolderW, 4, (void* browseInfo))
		DECLARE_STATIC_METHOD(DWORD_PTR, SHGetFileInfoW, SHGetFileInfoW, 20, (const WCHAR* path, DWORD attributes, void* fileInfo, UINT fileInfoSize, UINT flags))
		DECLARE_STATIC_METHOD(HRESULT, SHGetDesktopFolder, SHGetDesktopFolder, 4, (void** folder))
		DECLARE_STATIC_METHOD(VOID, SHChangeNotify, SHChangeNotify, 16, (LONG eventId, UINT flags, const void* item1, const void* item2))
		DECLARE_STATIC_METHOD(INT, CommandLineToArgv, CommandLineToArgvW, 8, (const WCHAR* commandLine, INT* argumentCount))
		DECLARE_STATIC_METHOD(INT, CreateDirectoryEx, SHCreateDirectoryExW, 12, (const Wnd* owner, const WCHAR* path, SECURITY_ATTRIBUTES* attributes))
		DECLARE_STATIC_METHOD(HRESULT, OpenFolderAndSelectItems, SHOpenFolderAndSelectItems, 16, (void* itemIdList, UINT count, const void** folders, DWORD flags))
		DECLARE_STATIC_METHOD(UINT, ExtractIconEx, ExtractIconExW, 20, (const WCHAR* file, INT index, Icon** largeIcons, Icon** smallIcons, UINT count))
	};


	DECLARE_HANDLE_WRAPPER(DropHandle,
		DECLARE_METHOD(UINT, DragQueryFileW, DragQueryFileW, 16, (UINT fileIndex, WCHAR* fileName, UINT capacity))
		DECLARE_METHOD(BOOL, DragQueryPoint, DragQueryPoint, 8, (POINT* point))
		DECLARE_METHOD(VOID, DragFinish, DragFinish, 4, ())
	)
}
