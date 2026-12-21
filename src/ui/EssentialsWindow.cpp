#include "ui/EssentialsWindow.h"

#include "engine/PluginHostManager.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <string>
#include <utility>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

char lowerAscii(char c) noexcept
{
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : c;
}

/** Row height: two lines of text plus breathing room, from the Norma spacing scale. */
int rowHeight() noexcept
{
    return px(norma::core::space::s48 + norma::core::space::s16);
}

/** The hosts scripts/install-essentials.ps1 downloads release archives from. */
constexpr const char* installerHosts = "api.github.com and github.com";

/** Default confirmation: an async dialog. onConfirm runs only when the user chooses the confirm button. */
void showConfirmation(const juce::String& title,
                      const juce::String& message,
                      const juce::String& confirmText,
                      std::function<void()> onConfirm)
{
    const auto options = juce::MessageBoxOptions()
        .withIconType(juce::MessageBoxIconType::QuestionIcon)
        .withTitle(title)
        .withMessage(message)
        .withButton(confirmText, 1)
        .withButton("Cancel", 0);

    juce::AlertWindow::showAsync(options, [onConfirm = std::move(onConfirm)](int result) {
        if (result == 1 && onConfirm)
            onConfirm();
    });
}

} // namespace

//==============================================================================
juce::File defaultVst3Root()
{
   #if JUCE_WINDOWS
    auto commonFiles = juce::SystemStats::getEnvironmentVariable("CommonProgramFiles",
                                                                 "C:\\Program Files\\Common Files");
    if (commonFiles.isEmpty())
        commonFiles = "C:\\Program Files\\Common Files";

    return juce::File(commonFiles).getChildFile("VST3");
   #elif JUCE_MAC
    return juce::File("/Library/Audio/Plug-Ins/VST3");
   #else
    return juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile(".vst3");
   #endif
}

juce::File userVst3Root()
{
    return PluginHostManager::getUserVst3Directory();
}

juce::File defaultSoundContentRoot()
{
    const auto primary = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                             .getChildFile("Kantus")
                             .getChildFile("Content");
    if (primary.isDirectory())
        return primary;
    const auto legacy = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                            .getChildFile("Documents")
                            .getChildFile("Kantus")
                            .getChildFile("Content");
    return legacy.isDirectory() ? legacy : primary;
}

/** Resolves a sound pack marker through the patch content root. The pack table still uses
    the old fetcher layout, so a legacy path maps to the canonical path through the alias
    table. */
juce::File resolveSoundPackMarker(const juce::String& relativePath)
{
    const juce::File canonical = PatchLibrary::resolveContentFile(relativePath);

    if (canonical.exists())
        return canonical;

    for (const auto& alias : PatchLibrary::contentAliases())
        if (alias.legacy.contains(relativePath)) {
            const auto file = PatchLibrary::contentRoot().getChildFile(alias.canonical);

            if (file.exists())
                return file;
        }

    return canonical;
}

const std::vector<SoundContentPack>& soundContentPacks()
{
    static const std::vector<SoundContentPack> packs {
        { "Salamander Grand Piano V3", "88-key 16-layer stereo acoustic grand (SFZ)",
          "Pianos/SalamanderGrandPiano/Salamander Grand Piano V3.sfz",
          "https://github.com/sfzinstruments/SalamanderGrandPiano" },
        { "Splendid Grand Piano", "Expressive 4-layer concert grand (SFZ)",
          "Pianos/SplendidGrandPiano/Splendid Grand Piano.sfz",
          "https://github.com/sfzinstruments/SplendidGrandPiano" },
        { "Black Pearl Drumkit", "Tight studio acoustic drum kit (SFZ)",
          "Drums/AVLDrumkits/BLACK_PEARL_2023_repack/Black_Pearl_2023_repack.sfz",
          "https://www.bandshed.net/sounds/AVLDrumkits_SFZ/BLACK_PEARL_2023_repack.zip" },
        { "Red Zeppelin Drumkit", "Big room rock acoustic drum kit (SFZ)",
          "Drums/AVLDrumkits/RED_ZEPPELIN_2023_repack/Red_Zeppelin_2023_repack.sfz",
          "https://www.bandshed.net/sounds/AVLDrumkits_SFZ/RED_ZEPPELIN_2023_repack.zip" },
        { "Salamander Drumkit", "Open-room multi-sampled drum kit (SFZ)",
          "Drums/SalamanderDrumkit",
          "https://archive.org/download/SalamanderDrumkit/" },
        { "TR-808 Fischer Kit", "Classic analog drum machine samples & SFZ maps",
          "Drums/TR808_Fischer/sfz-tr808-fischer/TR808.sfz",
          "https://github.com/jlearman/sounds-tr808-fischer" },
        { "GeneralUser GS SoundFont", "Full GM SoundBank (piano, strings, brass, synths, kits)",
          "GM/GeneralUserGS/GeneralUser-GS.sf2",
          "https://schristiancollins.com/generaluser.php" }
    };
    return packs;
}

//==============================================================================
const std::vector<EssentialsItem>& essentialsItems()
{
    // Keep in step with scripts/install-essentials.ps1: same names, same hints.
    static const std::vector<EssentialsItem> items {
        { "Surge XT",
          "Tier 1, workhorse hybrid synthesizer",
          "https://surge-synthesizer.github.io/",
          "Surge XT.vst3",
          true },

        { "Dexed",
          "Tier 1, FM synthesizer (classic DX7 EP, bells, bass)",
          "https://asb2m10.github.io/dexed/",
          "Dexed.vst3",
          true },

        { "OB-Xf",
          "Tier 1, analog poly synthesizer (OB-Xd family)",
          "https://github.com/surge-synthesizer/OB-Xf",
          "OB-Xf.vst3",
          true },

        { "Shortcircuit XT",
          "Tier 1, multi-sampler and drum kit host (SFZ, SF2, WAV)",
          "https://github.com/surge-synthesizer/shortcircuit-xt",
          "Shortcircuit XT.vst3",
          true },

        { "Odin 2",
          "Tier 1, dual-oscillator analog synth (official v2.4.1 installer)",
          "https://github.com/TheWaveWarden/odin2",
          "Odin2*.vst3",
          false,
          EssentialsKind::guided },

        { "Neural Amp Modeler",
          "Tier 1, neural guitar and amp modeler",
          "https://github.com/sdatkinson/NeuralAmpModelerPlugin/releases",
          "NeuralAmpModeler*.vst3",
          false,
          EssentialsKind::guided },

        { "Vital Basic",
          "Tier 2, spectral warping wavetable synth",
          "https://vital.audio/",
          "Vital.vst3",
          false,
          EssentialsKind::guided },

        { "Decent Sampler",
          "Tier 2, free sample player for Decent Sampler and SFZ packs",
          "https://www.decentsamples.com/product/decent-sampler-plugin/",
          "DecentSampler*.vst3",
          false,
          EssentialsKind::guided },

        { "sforzando",
          "Tier 2, SFZ and SF2 player from Plogue",
          "https://www.plogue.com/downloads.html",
          "sforzando*.vst3",
          false,
          EssentialsKind::guided },

        { "Tyrell N6",
          "Tier 2, free analog synth from u-he",
          "https://u-he.com/products/tyrelln6/",
          "TyrellN6*.vst3",
          false,
          EssentialsKind::guided },

        { "MT Power Drum Kit 2",
          "Tier 2, free acoustic drum kit with patterns",
          "https://www.powerdrumkit.com/",
          "MT-PowerDrumKit*.vst3",
          false,
          EssentialsKind::guided },

        { "BBC Symphony Orchestra Discover",
          "Tier 2, free orchestral section library (Spitfire account)",
          "https://www.spitfireaudio.com/products/bbc-symphony-orchestra-discover",
          "BBC Symphony Orchestra*.vst3",
          false,
          EssentialsKind::guided },

        { "SINEfactory",
          "Tier 2, free SINE player instruments (Orchestral Tools account)",
          "https://www.orchestraltools.com/sinefactory",
          "SINEfactory*.vst3",
          false,
          EssentialsKind::guided },

        { "Komplete Start",
          "Tier 2, free Komplete bundle (Native Instruments account)",
          "https://www.native-instruments.com/products/komplete-start",
          "Kontakt*.vst3",
          false,
          EssentialsKind::guided },

        { "HALion Sonic 7",
          "Tier 2, free sample player (Steinberg ID)",
          "https://www.steinberg.net/vst-instruments/halion/",
          "HALion Sonic*.vst3",
          false,
          EssentialsKind::guided },

        { "TAL-NoiseMaker",
          "Tier 2, virtual analog synth, legacy v4.7.0",
          "https://tal-software.com/products/tal-noisemaker",
          "TAL-NoiseMaker*.vst3",
          false,
          EssentialsKind::guided },
        { "Valhalla Supermassive",
          "Tier 2, expansive ambient reverbs and space delays",
          "https://valhalladsp.com/shop/reverb/valhalla-supermassive/",
          "ValhallaSupermassive*.vst3",
          false,
          EssentialsKind::guided }
    };

    return items;
}

//==============================================================================
bool essentialsWildcardMatch(const juce::String& pattern, const juce::String& name)
{
    const std::string p = pattern.toStdString();
    const std::string n = name.toStdString();

    std::size_t pi = 0;
    std::size_t ni = 0;
    std::size_t star = std::string::npos;
    std::size_t starMatch = 0;

    while (ni < n.size()) {
        if (pi < p.size() && (p[pi] == '?' || lowerAscii(p[pi]) == lowerAscii(n[ni]))) {
            ++pi;
            ++ni;
        } else if (pi < p.size() && p[pi] == '*') {
            star = pi++;
            starMatch = ni;
        } else if (star != std::string::npos) {
            pi = star + 1;
            ni = ++starMatch;
        } else {
            return false;
        }
    }

    while (pi < p.size() && p[pi] == '*')
        ++pi;

    return pi == p.size();
}

//==============================================================================
bool isEssentialsItemInstalled(const EssentialsItem& item, const juce::File& vst3Root)
{
    if (! vst3Root.isDirectory())
        return false;

    juce::StringArray patterns;
    patterns.addTokens(item.pluginFileHint, ";", "");
    patterns.removeEmptyStrings();

    if (patterns.isEmpty())
        return false;

    juce::StringArray entries;
    for (const auto& entry : juce::RangedDirectoryIterator(vst3Root, false, "*",
                                                          juce::File::findFilesAndDirectories))
        entries.add(entry.getFile().getFileName());

    if (entries.isEmpty())
        return false;

    for (auto pattern : patterns) {
        pattern = pattern.trim();
        const bool matched = std::any_of(entries.begin(), entries.end(),
                                         [&pattern](const juce::String& entryName) {
                                             return essentialsWildcardMatch(pattern, entryName);
                                         });

        if (! matched)
            return false;
    }

    return true;
}

//==============================================================================
juce::File findScriptRelative(const char* relativePath)
{
    juce::Array<juce::File> starts;
    starts.add(juce::File::getCurrentWorkingDirectory());
    starts.add(juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory());

    for (auto directory : starts) {
        for (int depth = 0; depth < 8; ++depth) {
            const auto candidate = directory.getChildFile(relativePath);
            if (candidate.existsAsFile())
                return candidate;

            const auto parent = directory.getParentDirectory();
            if (parent == directory)
                break;

            directory = parent;
        }
    }

    return {};
}

juce::File findInstallEssentialsScript()
{
    return findScriptRelative("scripts/install-essentials.ps1");
}

juce::File findFetchContentScript()
{
    return findScriptRelative("scripts/fetch-content.ps1");
}

//==============================================================================
struct EssentialsWindow::Row final : public juce::Component {
    Row(const EssentialsItem& itemToShow,
        const NormaLookAndFeel& lookAndFeel,
        std::function<void(const juce::String&)> onOpenUrl)
        : item(itemToShow),
          laf(lookAndFeel),
          openUrl(std::move(onOpenUrl))
    {
        getButton.setButtonText("Get");
        getButton.onClick = [this] {
            if (openUrl)
                openUrl(item.url);
        };

        applyButtonColours();
        addAndMakeVisible(getButton);
    }

    void lookAndFeelChanged() override
    {
        applyButtonColours();
        repaint();
    }

    void applyButtonColours()
    {
        const auto& t = laf.theme();

        getButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
        getButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_primary));
        getButton.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();

        g.fillAll(NormaLookAndFeel::colour(t.surface_base));

        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(0, getHeight() - px(norma::core::border::width), getWidth(),
                   px(norma::core::border::width));

        auto area = getLocalBounds().reduced(px(norma::core::space::s16),
                                             px(norma::core::space::s8));
        const int stateWidth = px(norma::core::space::s48 + norma::core::space::s32);
        auto stateArea = juce::Rectangle<int>(getButton.getX() - px(norma::core::space::s8) - stateWidth,
                                              area.getY(), stateWidth, area.getHeight());
        area.setRight(juce::jmax(area.getX(),
                                 stateArea.getX() - px(norma::core::space::s12)));

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.drawText(item.name,
                   area.removeFromTop(px(norma::core::text::strong.lineHeight)),
                   juce::Justification::centredLeft, true);

        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(item.role, area, juce::Justification::centredLeft, true);

        g.setColour(NormaLookAndFeel::colour(installed ? t.status_done : t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(installed ? "INSTALLED" : "GET", stateArea, juce::Justification::centredRight, false);
    }

    void resized() override
    {
        const int buttonWidth = px(norma::core::space::s48 + norma::core::space::s32);
        const int buttonHeight = px(norma::core::size::controlMd);

        getButton.setBounds(getWidth() - px(norma::core::space::s16) - buttonWidth,
                            (getHeight() - buttonHeight) / 2,
                            buttonWidth, buttonHeight);
    }

    void setInstalled(bool shouldBeInstalled)
    {
        if (installed == shouldBeInstalled)
            return;

        installed = shouldBeInstalled;
        getButton.setButtonText(installed ? "Website" : "Get");
        getButton.setTooltip(installed ? juce::String("Open the developer's website in your browser.")
                                       : juce::String());
        repaint();
    }

    const EssentialsItem& getItem() const noexcept { return item; }

    const EssentialsItem& item;
    const NormaLookAndFeel& laf;
    std::function<void(const juce::String&)> openUrl;
    juce::TextButton getButton;
    bool installed = false;
};

struct EssentialsWindow::PackRow final : public juce::Component {
    PackRow(const SoundContentPack& packToShow,
            const NormaLookAndFeel& lookAndFeel,
            std::function<void(const juce::String&)> onOpenUrl)
        : pack(packToShow),
          laf(lookAndFeel),
          openUrl(std::move(onOpenUrl))
    {
        getButton.setButtonText("Source");
        getButton.onClick = [this] {
            if (openUrl)
                openUrl(pack.url);
        };
        applyButtonColours();
        addAndMakeVisible(getButton);
    }

    void lookAndFeelChanged() override
    {
        applyButtonColours();
        repaint();
    }

    void applyButtonColours()
    {
        const auto& t = laf.theme();
        getButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
        getButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_primary));
        getButton.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_base));
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(0, getHeight() - px(norma::core::border::width), getWidth(),
                   px(norma::core::border::width));

        auto area = getLocalBounds().reduced(px(norma::core::space::s16), px(norma::core::space::s8));
        const int stateWidth = px(norma::core::space::s48 + norma::core::space::s32);
        auto stateArea = juce::Rectangle<int>(getButton.getX() - px(norma::core::space::s8) - stateWidth,
                                              area.getY(), stateWidth, area.getHeight());
        area.setRight(juce::jmax(area.getX(),
                                 stateArea.getX() - px(norma::core::space::s12)));

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.drawText(pack.name, area.removeFromTop(px(norma::core::text::strong.lineHeight)),
                   juce::Justification::centredLeft, true);

        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(pack.role, area, juce::Justification::centredLeft, true);

        g.setColour(NormaLookAndFeel::colour(installed ? t.status_done : t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(installed ? "INSTALLED" : "MISSING", stateArea, juce::Justification::centredRight, false);
    }

    void resized() override
    {
        const int buttonWidth = px(norma::core::space::s48 + norma::core::space::s32);
        const int buttonHeight = px(norma::core::size::controlMd);
        getButton.setBounds(getWidth() - px(norma::core::space::s16) - buttonWidth,
                            (getHeight() - buttonHeight) / 2,
                            buttonWidth, buttonHeight);
    }

    void setInstalled(bool shouldBeInstalled)
    {
        if (installed == shouldBeInstalled)
            return;
        installed = shouldBeInstalled;
        repaint();
    }

    const SoundContentPack& pack;
    const NormaLookAndFeel& laf;
    std::function<void(const juce::String&)> openUrl;
    juce::TextButton getButton;
    bool installed = false;
};

//==============================================================================
/** One content health row: the patch, its engine state and the reason. */
struct EssentialsWindow::HealthRow final : public juce::Component
{
    HealthRow (const ContentHealthRow& rowToShow, const NormaLookAndFeel& lookAndFeel)
        : row (rowToShow), laf (lookAndFeel) {}

    void paint (juce::Graphics& g) override
    {
        const auto& t = laf.theme();

        g.fillAll (NormaLookAndFeel::colour (t.surface_base));
        g.setColour (NormaLookAndFeel::colour (t.line_divider));
        g.fillRect (0, getHeight() - px (norma::core::border::width), getWidth(),
                    px (norma::core::border::width));

        auto area = getLocalBounds().reduced (px (norma::core::space::s16),
                                             px (norma::core::space::s8));
        auto stateArea = area.removeFromRight (px (norma::core::space::s48 + norma::core::space::s32));
        area.removeFromRight (px (norma::core::space::s12));

        g.setColour (NormaLookAndFeel::colour (t.text_primary));
        g.setFont (laf.makeFont (norma::core::text::strong));
        g.drawText (row.patchName,
                    area.removeFromTop (px (norma::core::text::strong.lineHeight)),
                    juce::Justification::centredLeft, true);

        g.setColour (NormaLookAndFeel::colour (t.text_tertiary));
        g.setFont (laf.makeFont (norma::core::text::label));
        g.drawText (row.category + ", " + row.detail, area, juce::Justification::centredLeft, true);

        g.setColour (NormaLookAndFeel::colour (row.status == "ready" ? t.status_done
                                                                     : t.status_working));
        g.setFont (laf.makeFont (norma::core::text::label));
        g.drawText (row.status == "ready" ? "READY" : "FALLBACK", stateArea,
                    juce::Justification::centredRight, false);
    }

    ContentHealthRow row;
    const NormaLookAndFeel& laf;
};

namespace {

/** Scans the content root on a worker thread and hands the report back on the message thread. */
class HealthScanThread final : public juce::Thread
{
public:
    explicit HealthScanThread (std::function<void (ContentHealthReport)> onDone)
        : juce::Thread ("Kantus content health"), callback (std::move (onDone)) {}

    void run() override
    {
        auto report = PatchLibrary::scanContentHealth();

        if (threadShouldExit())
            return;

        juce::MessageManager::callAsync ([done = callback, report = std::move (report)]() mutable
        {
            if (done != nullptr)
                done (std::move (report));
        });
    }

private:
    std::function<void (ContentHealthReport)> callback;
};

} // namespace

//==============================================================================
EssentialsWindow::EssentialsWindow() : EssentialsWindow(Options{}) {}

EssentialsWindow::EssentialsWindow(const Options& options)
    : vst3Root(options.vst3Root),
      openLinks(options.openLinks),
      openScript(options.openScript),
      onInstallCompleted(options.onInstallCompleted),
      laf(options.lookAndFeel != nullptr ? options.lookAndFeel : &ownedLookAndFeel)
{
    setLookAndFeel(laf);
    setOpaque(true);

    titleLabel.setText("Sound & Plugin Library", juce::dontSendNotification);
    titleLabel.setFont(laf->makeFont(norma::core::text::title));
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    titleLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("Zero-UAC user-space VST3 plugins and studio SFZ/IR packs. Rescans cleanly when finished.",
                          juce::dontSendNotification);
    subtitleLabel.setFont(laf->makeFont(norma::core::text::label));
    subtitleLabel.setJustificationType(juce::Justification::centredLeft);
    subtitleLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(subtitleLabel);

    pluginsTabBtn.setClickingTogglesState(true);
    soundPacksTabBtn.setClickingTogglesState(true);
    healthTabBtn.setClickingTogglesState(true);
    pluginsTabBtn.setConnectedEdges(juce::Button::ConnectedOnRight);
    soundPacksTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    healthTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft);
    pluginsTabBtn.onClick = [this] { setActiveTab(ActiveTab::plugins); };
    soundPacksTabBtn.onClick = [this] { setActiveTab(ActiveTab::soundPacks); };
    healthTabBtn.onClick = [this] { setActiveTab(ActiveTab::health); };
    addAndMakeVisible(pluginsTabBtn);
    addAndMakeVisible(soundPacksTabBtn);
    addAndMakeVisible(healthTabBtn);

    installButton.setButtonText("Install Missing");
    installButton.setTooltip("Download and install missing items without UAC prompts.");
    installButton.onClick = [this] { runInstallScript(); };
    addAndMakeVisible(installButton);

    rescanButton.setButtonText("Rescan");
    rescanButton.setTooltip("Check again for installed plugins.");
    rescanButton.onClick = [this] { refreshInstalledStates(); };
    addAndMakeVisible(rescanButton);

    statusLabel.setFont(laf->makeFont(norma::core::text::label));
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setInterceptsMouseClicks(false, false);
    statusLabel.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(statusLabel);

    viewport.setViewedComponent(&listContent, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);

    const auto& items = essentialsItems();
    rows.reserve(items.size());

    for (const auto& item : items) {
        auto row = std::make_unique<Row>(item, *laf,
                                         [this](const juce::String& url) { openItemUrl(url); });
        listContent.addAndMakeVisible(*row);
        rows.push_back(std::move(row));
    }

    const auto& packs = soundContentPacks();
    packRows.reserve(packs.size());
    for (const auto& pack : packs) {
        auto pRow = std::make_unique<PackRow>(pack, *laf,
                                              [this](const juce::String& url) { openItemUrl(url); });
        listContent.addChildComponent(*pRow);
        packRows.push_back(std::move(pRow));
    }

    confirmAction = showConfirmation;

    applyThemeColours();
    refreshInstalledStates();
    setActiveTab(ActiveTab::plugins);
    setSize(px(norma::core::space::s48 * 16.0f), px(norma::core::space::s48 * 13.0f));
}

EssentialsWindow::~EssentialsWindow()
{
    stopTimer();

    if (healthThread != nullptr)
    {
        healthThread->stopThread(2000);
        healthThread.reset();
    }

    // An installer that is still copying is left alone: the child runs in its own
    // process and finishes on its own. Killing it could leave a half copied bundle.
    scriptProcess.reset();

    rows.clear();
    packRows.clear();
    listContent.removeAllChildren();
    setLookAndFeel(nullptr);
}

void EssentialsWindow::setActiveTab(ActiveTab tab, bool refreshHealth)
{
    activeTab = tab;
    const bool showPlugins = (activeTab == ActiveTab::plugins);
    const bool showPacks = (activeTab == ActiveTab::soundPacks);
    const bool showHealth = (activeTab == ActiveTab::health);

    pluginsTabBtn.setToggleState(showPlugins, juce::dontSendNotification);
    soundPacksTabBtn.setToggleState(showPacks, juce::dontSendNotification);
    healthTabBtn.setToggleState(showHealth, juce::dontSendNotification);

    for (auto& row : rows)
        row->setVisible(showPlugins);
    for (auto& pack : packRows)
        pack->setVisible(showPacks);
    for (auto& row : healthRows)
        row->setVisible(showHealth);

    installButton.setButtonText(showPlugins ? "Install Free Plugins"
                                            : (showPacks ? "Download Sound Packs" : "Rescan Library"));
    rescanButton.setVisible(showPlugins);

    if (showHealth && refreshHealth)
        refreshContentHealth(false);

    updateHeaderStatus();
    resized();
    repaint();
}

//==============================================================================
void EssentialsWindow::paint(juce::Graphics& g)
{
    const auto& t = laf->theme();

    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    const int dividerWidth = px(norma::core::border::width);
    const int headerLineY = viewport.getY() - px(norma::core::space::s8);
    g.fillRect(0, headerLineY, getWidth(), dividerWidth);

    const int statusLineY = statusLabel.getY() - px(norma::core::space::s4);
    g.fillRect(0, statusLineY, getWidth(), dividerWidth);
}

void EssentialsWindow::resized()
{
    const int margin = px(norma::core::space::s20);
    auto area = getLocalBounds().reduced(margin);

    const int buttonWidth = px(norma::core::space::s48 * 3 + norma::core::space::s16);
    const int buttonHeight = px(norma::core::size::controlLg);

    auto headerRow = area.removeFromTop(px(norma::core::text::title.lineHeight
                                           + norma::core::text::label.lineHeight
                                           + norma::core::space::s8));
    const int rescanWidth = px(norma::core::space::s48 * 1.75f);
    const int buttonGap = px(norma::core::space::s8);
    auto buttonArea = headerRow.removeFromRight(buttonWidth + buttonGap + rescanWidth);
    installButton.setBounds(buttonArea.removeFromRight(buttonWidth)
                                .withSizeKeepingCentre(buttonWidth, buttonHeight));
    buttonArea.removeFromRight(buttonGap);
    rescanButton.setBounds(buttonArea.withSizeKeepingCentre(rescanWidth, buttonHeight));

    titleLabel.setBounds(headerRow.removeFromTop(px(norma::core::text::title.lineHeight)));
    subtitleLabel.setBounds(headerRow.removeFromTop(px(norma::core::text::label.lineHeight)));

    area.removeFromTop(px(norma::core::space::s8));
    auto tabRow = area.removeFromTop(px(norma::core::size::controlSm));
    const int tabW = px(norma::core::space::s48 * 2 + norma::core::space::s32);
    pluginsTabBtn.setBounds(tabRow.removeFromLeft(tabW));
    soundPacksTabBtn.setBounds(tabRow.removeFromLeft(tabW));
    healthTabBtn.setBounds(tabRow.removeFromLeft(tabW));

    area.removeFromTop(px(norma::core::space::s12));

    statusLabel.setBounds(area.removeFromBottom(px(norma::core::text::label.lineHeight)));
    area.removeFromBottom(px(norma::core::space::s8));

    viewport.setBounds(area);

    // The scrollbar width is reserved unconditionally; the gap is the same colour as a row.
    const int contentWidth = juce::jmax(0, area.getWidth() - viewport.getScrollBarThickness());
    if (activeTab == ActiveTab::plugins) {
        listContent.setSize(contentWidth, rowHeight() * static_cast<int>(rows.size()));
        for (std::size_t i = 0; i < rows.size(); ++i)
            rows[i]->setBounds(0, rowHeight() * static_cast<int>(i), contentWidth, rowHeight());
    } else if (activeTab == ActiveTab::soundPacks) {
        listContent.setSize(contentWidth, rowHeight() * static_cast<int>(packRows.size()));
        for (std::size_t i = 0; i < packRows.size(); ++i)
            packRows[i]->setBounds(0, rowHeight() * static_cast<int>(i), contentWidth, rowHeight());
    } else {
        listContent.setSize(contentWidth, rowHeight() * static_cast<int>(healthRows.size()));
        for (std::size_t i = 0; i < healthRows.size(); ++i)
            healthRows[i]->setBounds(0, rowHeight() * static_cast<int>(i), contentWidth, rowHeight());
    }
}

//==============================================================================
bool EssentialsWindow::isItemInstalled(int index) const
{
    if (! juce::isPositiveAndBelow(index, static_cast<int>(rows.size())))
        return false;

    const auto& item = rows[static_cast<std::size_t>(index)]->getItem();
    if (vst3Root == defaultVst3Root())
        return isEssentialsItemInstalled(item, vst3Root) || isEssentialsItemInstalled(item, userVst3Root());

    return isEssentialsItemInstalled(item, vst3Root);
}

void EssentialsWindow::refreshInstalledStates()
{
    installedCount = 0;
    const bool checkUserRootToo = (vst3Root == defaultVst3Root());

    for (auto& row : rows) {
        const bool installed = isEssentialsItemInstalled(row->getItem(), vst3Root)
                               || (checkUserRootToo && isEssentialsItemInstalled(row->getItem(), userVst3Root()));
        row->setInstalled(installed);

        if (installed)
            ++installedCount;
    }

    installedPacksCount = 0;
    for (auto& pack : packRows) {
        const bool present = resolveSoundPackMarker(pack->pack.markerRelPath).exists();
        pack->setInstalled(present);
        if (present)
            ++installedPacksCount;
    }

    updateHeaderStatus();
}

void EssentialsWindow::updateHeaderStatus()
{
    if (activeTab == ActiveTab::health) {
        if (healthRows.empty()) {
            setStatus("Scanning the content root in the background.",
                      &norma::kantus::ThemeColors::status_working);
        } else {
            setStatus(juce::String(healthReport.readyCount) + " ready, "
                          + juce::String(healthReport.fallbackCount)
                          + " on the built-in voice. Content root: "
                          + PatchLibrary::contentRoot().getFullPathName(),
                      &norma::kantus::ThemeColors::text_tertiary);
        }
        return;
    }

    if (activeTab == ActiveTab::soundPacks) {
        const int totalPacks = static_cast<int>(packRows.size());
        setStatus(juce::String(installedPacksCount) + " of " + juce::String(totalPacks)
                      + " sound packs present. Folder: " + defaultSoundContentRoot().getFullPathName(),
                  installedPacksCount == totalPacks && totalPacks > 0
                      ? &norma::kantus::ThemeColors::status_done
                      : &norma::kantus::ThemeColors::text_tertiary);
        return;
    }

    const int total = getItemCount();

    if (total > 0 && installedCount == total) {
        setStatus("All " + juce::String(total) + " items installed.", &norma::kantus::ThemeColors::status_done);
        return;
    }

    const juce::File activeInstallRoot = (vst3Root == defaultVst3Root()) ? userVst3Root() : vst3Root;
    setStatus(juce::String(installedCount) + " of " + juce::String(total)
                  + " items installed. User VST3 root: " + activeInstallRoot.getFullPathName(),
              &norma::kantus::ThemeColors::text_tertiary);
}

void EssentialsWindow::setStatus(const juce::String& text, StatusToken token)
{
    statusLabel.setText(text, juce::dontSendNotification);
    statusToken = token;
    applyStatusColour();
}

void EssentialsWindow::applyStatusColour()
{
    statusLabel.setColour(juce::Label::textColourId,
                          NormaLookAndFeel::colour(laf->theme().*statusToken));
}

void EssentialsWindow::applyThemeColours()
{
    const auto& t = laf->theme();

    titleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    subtitleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));

    for (auto* tab : { &pluginsTabBtn, &soundPacksTabBtn, &healthTabBtn }) {
        tab->setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
        tab->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
        tab->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    }

    installButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.accent_fill));
    installButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.accent_onFill));
    installButton.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));

    rescanButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
    rescanButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_primary));
    rescanButton.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));

    applyStatusColour();
}

void EssentialsWindow::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void EssentialsWindow::setAppearance(Appearance newAppearance)
{
    // A window given a look by its owner follows that look. Only a window with its own look changes here.
    if (laf == &ownedLookAndFeel)
        ownedLookAndFeel.setAppearance(newAppearance);

    sendLookAndFeelChange();
}

void EssentialsWindow::openItemUrl(const juce::String& url)
{
    if (! openLinks) {
        setStatus("Link opening is disabled in this window. The page is " + url,
                  &norma::kantus::ThemeColors::text_tertiary);
        return;
    }

    if (juce::URL(url).launchInDefaultBrowser())
        setStatus("Opened " + url, &norma::kantus::ThemeColors::text_secondary);
    else
        setStatus("Could not open a browser. The page is " + url, &norma::kantus::ThemeColors::status_failed);
}

//==============================================================================
juce::String EssentialsWindow::installConfirmationMessage() const
{
    juce::StringArray downloads;
    juce::StringArray pages;

    for (const auto& row : rows) {
        if (row->installed)
            continue;

        const auto& item = row->getItem();
        (item.installerDownloads ? downloads : pages).add(item.name);
    }

    juce::String message;

    if (downloads.isEmpty() && pages.isEmpty())
        message << "All of these plugins are already installed, so nothing is downloaded.\n\n";

    if (! downloads.isEmpty())
        message << "Download and install from GitHub (" << installerHosts << "): "
                << downloads.joinIntoString(", ") << ".\n\n";

    if (! pages.isEmpty())
        message << "These need a manual download. Kantus opens their official pages in your browser: "
                << pages.joinIntoString(", ") << ".\n\n";

    message << "Plugins already installed are skipped. Kantus runs a PowerShell script to do this.";
    return message;
}

void EssentialsWindow::runInstallScript()
{
    if (isScriptRunning()) {
        setStatus("The installer is already running.", &norma::kantus::ThemeColors::status_working);
        return;
    }

    if (activeTab == ActiveTab::health) {
        refreshContentHealth(true);
        return;
    }

    if (! openScript) {
        setStatus("Installing is disabled in this window.", &norma::kantus::ThemeColors::text_tertiary);
        return;
    }

    if (activeTab == ActiveTab::soundPacks) {
        const auto script = findFetchContentScript();
        if (! script.existsAsFile()) {
            setStatus("The sound pack script (scripts/fetch-content.ps1) was not found.",
                      &norma::kantus::ThemeColors::status_failed);
            return;
        }
        juce::Component::SafePointer<EssentialsWindow> safeThis(this);
        confirmAction("Download Sound Packs & IRs",
                      "Downloads curated CC0/permissive SFZ pianos, drums, GeneralUser GS SoundFont, and grooves into "
                          + defaultSoundContentRoot().getFullPathName() + ".",
                      "Download Sound Packs",
                      [safeThis, script] {
                          if (safeThis != nullptr)
                              safeThis->startFetchContentScript(script);
                      });
        return;
    }

    const auto script = findInstallEssentialsScript();
    if (! script.existsAsFile()) {
        setStatus("The free plugin installer was not found next to Kantus.", &norma::kantus::ThemeColors::status_failed);
        return;
    }

    juce::Component::SafePointer<EssentialsWindow> safeThis(this);

    confirmAction("Install Free Plugins",
                  installConfirmationMessage(),
                  "Download and Install",
                  [safeThis, script] {
                      if (safeThis != nullptr)
                          safeThis->startInstallScript(script);
                  });
}

void EssentialsWindow::startInstallScript(const juce::File& script)
{
    if (isScriptRunning()) {
        setStatus("The installer is already running.", &norma::kantus::ThemeColors::status_working);
        return;
    }

    juce::StringArray command;
    command.add("powershell.exe");
    command.add("-NoProfile");
    command.add("-NonInteractive");
    command.add("-ExecutionPolicy");
    command.add("Bypass");
    command.add("-File");
    command.add(script.getFullPathName());

    // Keep the script's install root in step with the one this page inspects.
    // Default production root installs cleanly in user-space (%LOCALAPPDATA%\Kantus\Plugins\VST3) with zero UAC.
    if (vst3Root != defaultVst3Root()) {
        command.add("-Root");
        command.add(vst3Root.getFullPathName());
    } else {
        command.add("-UserSpace");
    }

    auto process = std::make_unique<juce::ChildProcess>();

    // JUCE starts the child with CREATE_NO_WINDOW on Windows, so PowerShell runs
    // without a console window, and the call returns immediately.
    if (! process->start(command)) {
        setStatus("Could not start PowerShell.", &norma::kantus::ThemeColors::status_failed);
        return;
    }

    scriptProcess = std::move(process);
    installButton.setEnabled(false);
    setStatus("Installer started. Downloads and copies run in the background; this page refreshes when it ends.",
              &norma::kantus::ThemeColors::status_working);
    startTimer(500);
}

void EssentialsWindow::startFetchContentScript(const juce::File& script)
{
    if (isScriptRunning()) {
        setStatus("A download is already running.", &norma::kantus::ThemeColors::status_working);
        return;
    }

    juce::StringArray command;
    command.add("powershell.exe");
    command.add("-NoProfile");
    command.add("-NonInteractive");
    command.add("-ExecutionPolicy");
    command.add("Bypass");
    command.add("-File");
    command.add(script.getFullPathName());
    command.add("-Root");
    command.add(defaultSoundContentRoot().getFullPathName());

    auto process = std::make_unique<juce::ChildProcess>();
    if (! process->start(command)) {
        setStatus("Could not start PowerShell.", &norma::kantus::ThemeColors::status_failed);
        return;
    }

    scriptProcess = std::move(process);
    installButton.setEnabled(false);
    setStatus("Downloading sound packs in the background; this page refreshes when finished.",
              &norma::kantus::ThemeColors::status_working);
    startTimer(500);
}

bool EssentialsWindow::isScriptRunning() const noexcept
{
    return scriptProcess != nullptr && scriptProcess->isRunning();
}

juce::String EssentialsWindow::getRowActionTextForTest(int index) const
{
    if (! juce::isPositiveAndBelow(index, static_cast<int>(rows.size())))
        return {};

    return rows[static_cast<std::size_t>(index)]->getButton.getButtonText();
}

void EssentialsWindow::timerCallback()
{
    if (scriptProcess == nullptr || scriptProcess->isRunning())
        return;

    stopTimer();

    const auto exitCode = scriptProcess->getExitCode();
    scriptProcess.reset();

    refreshInstalledStates();
    refreshContentHealth(true);
    installButton.setEnabled(true);

    if (exitCode == 0) {
        if (activeTab == ActiveTab::soundPacks) {
            setStatus("Sound packs ready. " + juce::String(installedPacksCount) + " of "
                          + juce::String(static_cast<int>(packRows.size())) + " installed.",
                      &norma::kantus::ThemeColors::status_done);
        } else {
            setStatus("Installer finished. " + juce::String(installedCount) + " of "
                          + juce::String(getItemCount()) + " items installed.",
                      &norma::kantus::ThemeColors::status_done);
        }
        if (onInstallCompleted)
            onInstallCompleted();
    } else {
        setStatus("Installer exited with code " + juce::String(static_cast<int>(exitCode))
                      + ". Check the install root and try again.",
                  &norma::kantus::ThemeColors::status_failed);
    }
}

//==============================================================================
// Content health (plan 22, F-03)

void EssentialsWindow::refreshContentHealth(bool force)
{
    if (healthThread != nullptr)
        return;

    const auto stamp = PatchLibrary::contentHealthStamp();

    if (! force && healthReport.rootStamp == stamp && ! healthRows.empty())
        return;

    juce::Component::SafePointer<EssentialsWindow> safeThis(this);

    healthThread = std::make_unique<HealthScanThread>([safeThis](ContentHealthReport report) {
        if (safeThis != nullptr)
            safeThis->applyContentHealth(std::move(report));
    });

    healthThread->startThread();
}

void EssentialsWindow::applyContentHealth(ContentHealthReport report)
{
    if (healthThread != nullptr)
    {
        healthThread->stopThread(1000);
        healthThread.reset();
    }

    for (auto& row : healthRows)
        listContent.removeChildComponent(row.get());

    healthRows.clear();
    healthReport = std::move(report);

    const bool showHealth = (activeTab == ActiveTab::health);

    for (const auto& source : healthReport.rows)
    {
        auto row = std::make_unique<HealthRow>(source, *laf);
        row->setVisible(showHealth);
        listContent.addAndMakeVisible(*row);
        healthRows.push_back(std::move(row));
    }

    if (showHealth)
    {
        resized();
        updateHeaderStatus();
        repaint();
    }
}

void EssentialsWindow::showContentHealth()
{
    setActiveTab(ActiveTab::health, true);
}

void EssentialsWindow::showHealthTabForTest()
{
    setActiveTab(ActiveTab::health, false);
}

bool EssentialsWindow::isSoundPackInstalledForTest(const juce::String& packName) const
{
    for (const auto& pack : packRows)
        if (pack != nullptr && pack->pack.name == packName)
            return pack->installed;

    return false;
}

juce::File EssentialsWindow::getSoundPackMarkerFileForTest(const juce::String& packName) const
{
    for (const auto& pack : packRows)
        if (pack != nullptr && pack->pack.name == packName)
            return resolveSoundPackMarker(pack->pack.markerRelPath);

    return {};
}

void EssentialsWindow::applyContentHealthForTest(const ContentHealthReport& report)
{
    applyContentHealth(report);
}

juce::String EssentialsWindow::getHealthRowStatusForTest(int index) const
{
    if (! juce::isPositiveAndBelow(index, static_cast<int>(healthReport.rows.size())))
        return {};

    return healthReport.rows[static_cast<std::size_t>(index)].status;
}

} // namespace kantus
