#include "ui/WindowChrome.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <dwmapi.h>
#endif

namespace kantus::window_chrome {

void setTitleBarDark(juce::Component& component, bool dark)
{
#if JUCE_WINDOWS
    auto* topLevel = component.getTopLevelComponent();
    if (topLevel == nullptr)
        return;

    auto* peer = topLevel->getPeer();
    if (peer == nullptr)
        return;

    auto hwnd = reinterpret_cast<HWND>(peer->getNativeHandle());
    if (hwnd == nullptr)
        return;

    const BOOL value = dark ? TRUE : FALSE;
    constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
    constexpr DWORD kDwmwaUseImmersiveDarkModeBefore20H1 = 19;
    if (FAILED(DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &value, static_cast<DWORD>(sizeof(value)))))
        DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkModeBefore20H1, &value, static_cast<DWORD>(sizeof(value)));
#else
    juce::ignoreUnused(component, dark);
#endif
}

} // namespace kantus::window_chrome
