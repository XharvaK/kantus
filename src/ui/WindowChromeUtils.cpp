#include "ui/WindowChromeUtils.h"

#include "ui/KantusIcons.h"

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

namespace kantus {

namespace {

#if JUCE_WINDOWS
COLORREF argbToColorRef(std::uint32_t argb) noexcept
{
    const auto r = static_cast<BYTE>((argb >> 16) & 0xffu);
    const auto g = static_cast<BYTE>((argb >> 8) & 0xffu);
    const auto b = static_cast<BYTE>(argb & 0xffu);
    return RGB(r, g, b);
}

bool applyWin32DwmAttributes(juce::TopLevelWindow& window,
                             std::uint32_t captionArgb,
                             std::uint32_t textArgb,
                             bool useDarkMode)
{
    auto* peer = window.getPeer();
    if (peer == nullptr)
        return false;

    auto hwnd = reinterpret_cast<HWND>(peer->getNativeHandle());
    if (hwnd == nullptr)
        return false;

    constexpr DWORD kDwmwaImmersiveDarkMode = 20;
    constexpr DWORD kDwmwaImmersiveDarkModeLegacy = 19;
    constexpr DWORD kDwmwaCaptionColor = 35;
    constexpr DWORD kDwmwaTextColor = 36;

    const BOOL darkFlag = useDarkMode ? TRUE : FALSE;
    if (FAILED(DwmSetWindowAttribute(hwnd, kDwmwaImmersiveDarkMode, &darkFlag, sizeof(darkFlag))))
        DwmSetWindowAttribute(hwnd, kDwmwaImmersiveDarkModeLegacy, &darkFlag, sizeof(darkFlag));

    const COLORREF captionColor = argbToColorRef(captionArgb);
    DwmSetWindowAttribute(hwnd, kDwmwaCaptionColor, &captionColor, sizeof(captionColor));

    const COLORREF textColor = argbToColorRef(textArgb);
    DwmSetWindowAttribute(hwnd, kDwmwaTextColor, &textColor, sizeof(textColor));

    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    return true;
}
#endif

} // namespace

void applyKantusWindowChrome(juce::TopLevelWindow& window, const NormaLookAndFeel& laf)
{
    window.setUsingNativeTitleBar(true);

    if (auto* documentWindow = dynamic_cast<juce::DocumentWindow*>(&window))
        documentWindow->setIcon(createKantusAppIcon());

#if JUCE_WINDOWS
    const auto captionArgb = laf.theme().surface_chrome;
    const auto textArgb = laf.theme().text_primary;
    const bool isDark = NormaLookAndFeel::colour(captionArgb).getPerceivedBrightness() < 0.5f;

    if (!applyWin32DwmAttributes(window, captionArgb, textArgb, isDark)) {
        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::Component::SafePointer<juce::TopLevelWindow> safeWindow(&window);
            juce::MessageManager::callAsync([safeWindow, captionArgb, textArgb, isDark]() {
                if (auto* w = safeWindow.getComponent())
                    applyWin32DwmAttributes(*w, captionArgb, textArgb, isDark);
            });
        }
    }
#else
    juce::ignoreUnused(laf);
#endif
}

} // namespace kantus
