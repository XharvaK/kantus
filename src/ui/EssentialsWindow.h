#pragma once

#include "ui/NormaLookAndFeel.h"

#include "engine/PatchLibrary.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/** How an Essentials item is installed. A guided item opens the vendor page, the Owner
    downloads it, and Kantus detects the install afterwards. */
enum class EssentialsKind {
    automaticInstall,
    guided
};

/** One entry of the Kantus Essentials free plugin pack. */
struct EssentialsItem {
    juce::String name;
    juce::String role;
    juce::String url;
    /** Semicolon separated, case insensitive wildcards matched against entries in the VST3 root.
        An item with several hints (a group such as TAL Free) counts as installed only when
        every hint matches. */
    juce::String pluginFileHint;
    /** True when scripts/install-essentials.ps1 downloads a release archive for this item from GitHub.
        Items without it are opened in the browser by the script instead. */
    bool installerDownloads = false;
    /** Automatic items are downloaded by the script; guided items are the Owner's manual download
        behind a free account or a form. */
    EssentialsKind kind = EssentialsKind::automaticInstall;
};

/** One downloadable SFZ/SF2/IR sound content pack handled by scripts/fetch-content.ps1. */
struct SoundContentPack {
    juce::String name;
    juce::String role;
    juce::String markerRelPath;
    juce::String url;
};

/** Default Windows VST3 root: %CommonProgramFiles%\VST3, normally
    C:\Program Files\Common Files\VST3. */
juce::File defaultVst3Root();

/** User-writable Windows VST3 root: %LOCALAPPDATA%\Kantus\Plugins\VST3 (zero UAC). */
juce::File userVst3Root();

/** Default sampled sound content root: %USERPROFILE%\Documents\Kantus\Content. */
juce::File defaultSoundContentRoot();

/** The Essentials entries, in plan order. Static storage; the reference stays valid. */
const std::vector<EssentialsItem>& essentialsItems();

/** Curated CC0/permissive sound content and impulse packs. */
const std::vector<SoundContentPack>& soundContentPacks();

/** Case insensitive glob match supporting '*' and '?'. Exposed for the self tests. */
bool essentialsWildcardMatch(const juce::String& pattern, const juce::String& name);

/** True when every hint in item.pluginFileHint matches an entry under vst3Root. */
bool isEssentialsItemInstalled(const EssentialsItem& item,
                               const juce::File& vst3Root = defaultVst3Root());

/** scripts/install-essentials.ps1, found next to the executable or above the working directory.
    Returns an invalid file when it is not there. */
juce::File findInstallEssentialsScript();

/** scripts/fetch-content.ps1, found next to the executable or above the working directory. */
juce::File findFetchContentScript();

/**
    Scrollable Kantus Essentials page: one row per item with its role and an INSTALLED or GET
    state, a Get button that opens the official page, and a Run install script button.

    The window is constructible headlessly and never opens a browser on its own. Set
    Options::openLinks to false for tests, which is also what the self tests do.
*/
class EssentialsWindow final : public juce::Component,
                               private juce::Timer {
public:
    struct Options {
        juce::File vst3Root = defaultVst3Root();
        /** When false, Get buttons only report the URL and never launch a browser. */
        bool openLinks = true;
        /** When false, Run install script does not start PowerShell. */
        bool openScript = true;
        /** Optional appearance to borrow. When null the window owns a dark default look. */
        NormaLookAndFeel* lookAndFeel = nullptr;
        /** Optional callback invoked on message thread when a background install finishes cleanly. */
        std::function<void()> onInstallCompleted;
    };

    EssentialsWindow();
    explicit EssentialsWindow(const Options& options);
    ~EssentialsWindow() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Changes the palette of a window that owns its look. A borrowed look follows its owner. */
    void setAppearance(Appearance newAppearance);

    int getItemCount() const noexcept { return static_cast<int>(rows.size()); }
    int getInstalledCount() const noexcept { return installedCount; }
    bool isItemInstalled(int index) const;
    const juce::File& getVst3Root() const noexcept { return vst3Root; }

    /** Rescans the root, updates every row, and rewrites the status line. */
    void refreshInstalledStates();

    /** Opens the Library Health tab and starts its background scan. */
    void showContentHealth();

    /** Asks the user to confirm, then starts scripts/install-essentials.ps1 asynchronously. No console window.
        The script only starts when the confirmation calls onConfirm. */
    void runInstallScript();

    bool isScriptRunning() const noexcept;

    /** Shows the confirmation for runInstallScript. The default is an async AlertWindow that calls
        onConfirm only when the user chooses confirmText. Tests replace it so no window opens. */
    std::function<void(const juce::String& title,
                       const juce::String& message,
                       const juce::String& confirmText,
                       std::function<void()> onConfirm)> confirmAction;

    /** Test hooks: the text of the install button, and of the action button on one row. */
    juce::String getInstallButtonTextForTest() const { return installButton.getButtonText(); }
    juce::String getRowActionTextForTest(int index) const;
    bool isRescanButtonVisibleForTest() const { return rescanButton.isVisible(); }
    void clickRescanForTest()
    {
        if (rescanButton.onClick)
            rescanButton.onClick();
    }

    //==============================================================================
    // Content health test hooks (plan 22, F-03). The window stays constructible headlessly.

    void showHealthTabForTest();
    void applyContentHealthForTest(const ContentHealthReport& report);
    int getHealthRowCountForTest() const noexcept { return static_cast<int>(healthRows.size()); }
    juce::String getHealthRowStatusForTest(int index) const;

    /** Test hook: the health tab's off text colour, to prove applyThemeColours covers it. */
    juce::Colour getHealthTabTextColourForTest() const
    {
        return healthTabBtn.findColour(juce::TextButton::textColourOffId);
    }

    /** Test hook: true when applyThemeColours set the health tab's own colours. This is
        decisive where findColour() alone is not, because NormaLookAndFeel supplies a
        default for an unset button colour. */
    bool healthTabColoursAreExplicitForTest() const
    {
        return healthTabBtn.isColourSpecified(juce::TextButton::buttonOnColourId)
               && healthTabBtn.isColourSpecified(juce::TextButton::textColourOnId)
               && healthTabBtn.isColourSpecified(juce::TextButton::textColourOffId);
    }

    /** Test hook: the health tab's explicit on-fill colour after the last theme pass. */
    juce::Colour getHealthTabOnFillColourForTest() const
    {
        return healthTabBtn.findColour(juce::TextButton::buttonOnColourId);
    }

    /** Test hook: true when the named sound pack row is marked installed. */
    bool isSoundPackInstalledForTest(const juce::String& packName) const;

    /** Test hook: the file the window checks for a sound pack. */
    juce::File getSoundPackMarkerFileForTest(const juce::String& packName) const;

private:
    struct Row;
    struct PackRow;
    struct HealthRow;
    enum class ActiveTab { plugins = 0, soundPacks = 1, health = 2 };

    void setActiveTab(ActiveTab tab, bool refreshHealth = true);
    void refreshContentHealth(bool force);
    void applyContentHealth(ContentHealthReport report);
    void timerCallback() override;
    void openItemUrl(const juce::String& url);
    juce::String installConfirmationMessage() const;
    void startInstallScript(const juce::File& script);
    void startFetchContentScript(const juce::File& script);
    using StatusToken = std::uint32_t norma::kantus::ThemeColors::*;

    void setStatus(const juce::String& text, StatusToken token);
    void applyStatusColour();
    void applyThemeColours();
    void updateHeaderStatus();

    juce::File vst3Root;
    bool openLinks = true;
    bool openScript = true;
    std::function<void()> onInstallCompleted;
    NormaLookAndFeel ownedLookAndFeel;
    NormaLookAndFeel* laf = nullptr;
    ActiveTab activeTab = ActiveTab::plugins;

    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label statusLabel;
    juce::TextButton pluginsTabBtn { "Plugins (VST3)" };
    juce::TextButton soundPacksTabBtn { "Sound Packs & IRs" };
    juce::TextButton healthTabBtn { "Library Health" };
    juce::TextButton installButton { "Run install script" };
    juce::TextButton rescanButton { "Rescan" };
    juce::Viewport viewport;
    juce::Component listContent;
    std::vector<std::unique_ptr<Row>> rows;
    std::vector<std::unique_ptr<PackRow>> packRows;
    std::vector<std::unique_ptr<HealthRow>> healthRows;
    ContentHealthReport healthReport;
    std::unique_ptr<juce::Thread> healthThread;
    std::unique_ptr<juce::ChildProcess> scriptProcess;
    StatusToken statusToken = &norma::kantus::ThemeColors::text_tertiary;
    int installedCount = 0;
    int installedPacksCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EssentialsWindow)
};

} // namespace kantus
