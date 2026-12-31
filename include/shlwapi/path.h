#pragma once
#include "../handles.h"
#include "../import.h"

namespace cw32
{
	class Path : public BaseHandle
	{
	public:
		DECLARE_STATIC_METHOD(BOOL, PathFileExistsW, PathFileExistsW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, PathIsDirectoryW, PathIsDirectoryW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, PathCanonicalizeW, PathCanonicalizeW, 8, (WCHAR* destination, const WCHAR* source))
		DECLARE_STATIC_METHOD(WCHAR*, PathCombineW, PathCombineW, 12, (WCHAR* destination, const WCHAR* directory, const WCHAR* file))
		DECLARE_STATIC_METHOD(BOOL, PathIsRelativeW, PathIsRelativeW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, PathRemoveFileSpecW, PathRemoveFileSpecW, 4, (WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, Append, PathAppendW, 8, (WCHAR* path, const WCHAR* more))
		DECLARE_STATIC_METHOD(WCHAR*, FindFileName, PathFindFileNameW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(WCHAR*, FindExtension, PathFindExtensionW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(VOID, StripPath, PathStripPathW, 4, (WCHAR* path))
		DECLARE_STATIC_METHOD(VOID, RemoveExtension, PathRemoveExtensionW, 4, (WCHAR* path))
		DECLARE_STATIC_METHOD(WCHAR*, AddBackslash, PathAddBackslashW, 4, (WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, RemoveBackslash, PathRemoveBackslashW, 4, (WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, RenameExtension, PathRenameExtensionW, 8, (WCHAR* path, const WCHAR* extension))
		DECLARE_STATIC_METHOD(BOOL, MatchSpec, PathMatchSpecW, 8, (const WCHAR* file, const WCHAR* spec))
		DECLARE_STATIC_METHOD(BOOL, IsFileSpec, PathIsFileSpecW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, IsUNC, PathIsUNCW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, IsRoot, PathIsRootW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, StripToRoot, PathStripToRootW, 4, (WCHAR* path))
		DECLARE_STATIC_METHOD(VOID, RemoveArgs, PathRemoveArgsW, 4, (WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, IsSameRoot, PathIsSameRootW, 8, (const WCHAR* first, const WCHAR* second))
		DECLARE_STATIC_METHOD(BOOL, IsDirectoryEmpty, PathIsDirectoryEmptyW, 4, (const WCHAR* path))
		DECLARE_STATIC_METHOD(BOOL, RelativePathTo, PathRelativePathToW, 20, (WCHAR* result, const WCHAR* from, DWORD attributesFrom, const WCHAR* to, DWORD attributesTo))
	};
}
