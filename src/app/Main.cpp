#include "engine/AudioSession.h"
#include "ui/MainComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdio>
#include <cstring>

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

namespace {

void writeConsoleLine(const juce::String& text)
{
#if JUCE_WINDOWS
    const juce::String line = text + "\n";
    const auto utf8 = line.toUTF8();
    const DWORD len = static_cast<DWORD>(std::strlen(utf8.getAddress()));

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE || hOut == nullptr || GetFileType(hOut) == FILE_TYPE_UNKNOWN) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            hOut = CreateFileA("CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (hOut != INVALID_HANDLE_VALUE) {
                DWORD written = 0;
                WriteFile(hOut, utf8.getAddress(), len, &written, nullptr);
                CloseHandle(hOut);
                return;
            }
        }
    } else {
        DWORD written = 0;
        WriteFile(hOut, utf8.getAddress(), len, &written, nullptr);
    }
#else
    std::fwrite(text.toRawUTF8(), 1, text.getNumBytesAsUTF8(), stdout);
    std::fputc('\n', stdout);
#endif
}

void enableDarkTitleBar(juce::Component& window)
{
#if JUCE_WINDOWS
    if (auto* peer = window.getPeer()) {
        if (auto hwnd = reinterpret_cast<HWND>(peer->getNativeHandle())) {
            const BOOL dark = TRUE;
            constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
            constexpr DWORD kDwmwaUseImmersiveDarkModeBefore20H1 = 19;
            if (FAILED(DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &dark, sizeof(dark))))
                DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkModeBefore20H1, &dark, sizeof(dark));
        }
    }
#else
    juce::ignoreUnused(window);
#endif
}

} // namespace

class KantusApplication final : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "Kantus"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String&) override
    {
        const auto args = getCommandLineParameterArray();

        if (args.contains("--list-devices")) {
            writeConsoleLine(kantus::AudioSession::probeDevicesSilently());
            setApplicationReturnValue(0);
            quit();
            return;
        }

        const int shotIndex = args.indexOf("--screenshot");
        if (shotIndex >= 0) {
            if (shotIndex + 1 >= args.size()) {
                writeConsoleLine("Missing path after --screenshot");
                setApplicationReturnValue(2);
                quit();
                return;
            }
            const juce::File outFile = juce::File::getCurrentWorkingDirectory().getChildFile(args[shotIndex + 1]);
            session = std::make_unique<kantus::AudioSession>(false);
            auto view = std::make_unique<kantus::MainComponent>(*session);
            const bool ok = view->renderToPng(outFile, 1440, 900);
            view.reset();
            session.reset();
            writeConsoleLine(ok ? ("Wrote screenshot: " + outFile.getFullPathName())
                                : ("Failed to write screenshot: " + outFile.getFullPathName()));
            setApplicationReturnValue(ok ? 0 : 1);
            quit();
            return;
        }

        session = std::make_unique<kantus::AudioSession>(true);
        mainWindow = std::make_unique<MainWindow>(getApplicationName(), *session);
    }

    void shutdown() override
    {
        mainWindow.reset();
        session.reset();
    }

    void systemRequestedQuit() override
    {
        quit();
    }

    class MainWindow final : public juce::DocumentWindow {
    public:
        MainWindow(const juce::String& name, kantus::AudioSession& session)
            : DocumentWindow(name,
                             kantus::NormaLookAndFeel::colour(norma::kantus::dark::surface_chrome),
                             DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new kantus::MainComponent(session), true);
            setResizable(true, true);
            setResizeLimits(1024, 680, 7680, 4320);
            centreWithSize(1440, 900);
            setVisible(true);
            enableDarkTitleBar(*this);
        }

        void closeButtonPressed() override
        {
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

private:
    std::unique_ptr<kantus::AudioSession> session;
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION(KantusApplication)
