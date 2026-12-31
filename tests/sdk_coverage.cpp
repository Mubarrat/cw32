#include <cw32.h>

#include <type_traits>

using namespace cw32;

#if !defined(_M_IX86)
static_assert(std::is_same_v<decltype(&Wnd::GetLong), LONG_PTR (Wnd::*)(INT) noexcept>);
static_assert(std::is_same_v<decltype(&Wnd::GetSystemMetrics), INT (*)(INT) noexcept>);
static_assert(std::is_same_v<decltype(&Wnd::ShellExecute),
	INT (Wnd::*)(const WCHAR*, const WCHAR*, const WCHAR*, const WCHAR*, INT) noexcept>);
static_assert(std::is_same_v<decltype(&Wnd::DefWindowProcDwm),
	LRESULT (Wnd::*)(UINT, WPARAM, LPARAM, LRESULT*) noexcept>);
static_assert(std::is_same_v<decltype(&Input::MapVirtualKey), UINT (*)(UINT, UINT) noexcept>);
static_assert(std::is_same_v<decltype(&Menu::Append),
	BOOL (Menu::*)(UINT, UINT_PTR, const WCHAR*) noexcept>);
static_assert(std::is_same_v<decltype(&Cursor::Load), Cursor* (*)(Instance*, const WCHAR*) noexcept>);
static_assert(std::is_same_v<decltype(&Icon::LoadImage),
	Icon* (*)(Instance*, const WCHAR*, UINT, INT, INT, UINT) noexcept>);
static_assert(std::is_same_v<decltype(&Process::IsWow64), BOOL (Process::*)(BOOL*) noexcept>);
static_assert(std::is_same_v<decltype(&Process::EnumerateModules),
	BOOL (Process::*)(Module**, DWORD, DWORD*) noexcept>);
static_assert(std::is_same_v<decltype(&File::FindFirst),
	FindHandle* (*)(const WCHAR*, WIN32_FIND_DATAW*) noexcept>);
static_assert(std::is_same_v<decltype(&System::GetSystemDirectory),
	DWORD (*)(WCHAR*, UINT) noexcept>);
static_assert(std::is_same_v<decltype(&DeviceContext::DrawText),
	INT (DeviceContext::*)(const WCHAR*, INT, RECT*, UINT) noexcept>);
static_assert(std::is_same_v<decltype(&DeviceContext::GradientFill),
	BOOL (DeviceContext::*)(void*, ULONG, void*, ULONG, ULONG) noexcept>);
static_assert(std::is_same_v<decltype(&DeviceContext::StockObject),
	GraphicsObject* (*)(INT) noexcept>);
static_assert(std::is_same_v<decltype(&RegistryKey::GetValue),
	LONG (RegistryKey::*)(const WCHAR*, const WCHAR*, DWORD, DWORD*, void*, DWORD*) noexcept>);
static_assert(std::is_same_v<decltype(&Shell::CommandLineToArgv),
	INT (*)(const WCHAR*, INT*) noexcept>);
static_assert(std::is_same_v<decltype(&Path::FindFileName), WCHAR* (*)(const WCHAR*) noexcept>);
static_assert(std::is_same_v<decltype(&Com::TaskAlloc), void* (*)(SIZE_T) noexcept>);
static_assert(std::is_same_v<decltype(&Dwm::DwmEnableMMCSS), HRESULT (*)(BOOL) noexcept>);
static_assert(std::is_same_v<decltype(&Socket::GetNameInfo),
	INT (*)(const void*, INT, CHAR*, DWORD, CHAR*, DWORD, INT) noexcept>);
static_assert(std::is_same_v<decltype(&BcryptAlgorithm::Open),
	LONG (*)(const WCHAR*, const WCHAR*, DWORD, BcryptAlgorithm**) noexcept>);
static_assert(std::is_same_v<decltype(&BcryptAlgorithm::Random),
	LONG (BcryptAlgorithm::*)(BYTE*, DWORD, DWORD) noexcept>);
static_assert(std::is_same_v<decltype(&Version::Query),
	BOOL (*)(const void*, const WCHAR*, void**, UINT*) noexcept>);
static_assert(std::is_same_v<decltype(&Multimedia::PlaySound),
	BOOL (*)(const WCHAR*, Instance*, DWORD) noexcept>);
static_assert(std::is_same_v<decltype(&HttpSession::Open),
	HttpSession* (*)(const WCHAR*, DWORD, const WCHAR*, const WCHAR*, DWORD) noexcept>);
static_assert(std::is_same_v<decltype(&HttpRequest::Send),
	BOOL (HttpRequest::*)(const WCHAR*, DWORD, void*, DWORD, DWORD, ULONG_PTR) noexcept>);
static_assert(std::is_same_v<decltype(&IpHelper::GetAdapters),
	DWORD (*)(ULONG, ULONG, void*, void*, DWORD*) noexcept>);
static_assert(std::is_same_v<decltype(&Cryptography::Protect),
	BOOL (*)(DataBlob*, const WCHAR*, DataBlob*, void*, void*, DWORD, DataBlob*) noexcept>);
static_assert(std::is_same_v<decltype(&PsApi::EnumerateProcesses),
	BOOL (*)(DWORD*, DWORD, DWORD*) noexcept>);
#endif

static_assert(sizeof(SCROLLINFO) == 28);
static_assert(sizeof(WIN32_FIND_DATAW) == 592);
static_assert(sizeof(DataBlob) == (sizeof(void*) == 8 ? 16 : 8));

int main() noexcept
{
	return 0;
}
