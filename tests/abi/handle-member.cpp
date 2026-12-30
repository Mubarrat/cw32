#include <cw32.h>

#include <type_traits>

using namespace cw32;

static_assert(std::is_same_v<decltype(&IWnd::Show), BOOL (IWnd::*)(INT) noexcept>);
static_assert(std::is_same_v<decltype(&IWnd::GetParent), Wnd* (IWnd::*)() noexcept>);
