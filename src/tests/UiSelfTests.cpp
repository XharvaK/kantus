#include "tests/UiSelfTests.h"

#include "ui/CommandRegistry.h"
#include "ui/MainMenuModel.h"
#include "ui/tokens/kantus.hpp"

#include <cmath>
#include <set>

namespace kantus::tests {

namespace {

double srgbChannelToLinear(double channel) noexcept
{
    return channel <= 0.04045 ? channel / 12.92 : std::pow((channel + 0.055) / 1.055, 2.4);
}

double relativeLuminance(std::uint32_t argb) noexcept
{
    const double r = srgbChannelToLinear(static_cast<double>((argb >> 16) & 0xffu) / 255.0);
    const double g = srgbChannelToLinear(static_cast<double>((argb >> 8) & 0xffu) / 255.0);
    const double b = srgbChannelToLinear(static_cast<double>(argb & 0xffu) / 255.0);
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

double contrastRatio(std::uint32_t foreground, std::uint32_t background) noexcept
{
    const double l1 = relativeLuminance(foreground);
    const double l2 = relativeLuminance(background);
    const double lighter = std::max(l1, l2);
    const double darker = std::min(l1, l2);
    return (lighter + 0.05) / (darker + 0.05);
}

struct Palette {
    const char* name;
    norma::kantus::ThemeColors theme;
    norma::kantus::DawColors daw;
};

std::vector<Palette> allPalettes()
{
    return {
        { "dark", norma::kantus::dark::theme, norma::kantus::dark::daw },
        { "light", norma::kantus::light::theme, norma::kantus::light::daw },
        { "dark_standard", norma::kantus::dark_standard::theme, norma::kantus::dark_standard::daw },
        { "light_standard", norma::kantus::light_standard::theme, norma::kantus::light_standard::daw },
        { "dark_high", norma::kantus::dark_high::theme, norma::kantus::dark_high::daw },
        { "light_high", norma::kantus::light_high::theme, norma::kantus::light_high::daw }
    };
}

juce::File findSourceFile(const juce::String& relativePath)
{
    auto dir = juce::File::getCurrentWorkingDirectory();
    for (int i = 0; i < 6; ++i) {
        const auto candidate = dir.getChildFile(relativePath);
        if (candidate.existsAsFile())
            return candidate;
        dir = dir.getParentDirectory();
    }
    return {};
}

bool sourceContains(const juce::String& relativePath, const juce::String& needle, juce::String& offendingLine)
{
    const auto file = findSourceFile(relativePath);
    if (!file.existsAsFile())
        return false;

    juce::StringArray lines;
    file.readLines(lines);
    for (const auto& line : lines) {
        if (line.contains(needle)) {
            offendingLine = relativePath + ": " + line.trim();
            return true;
        }
    }
    return false;
}

juce::String sourceText(const juce::String& relativePath)
{
    const auto file = findSourceFile(relativePath);
    return file.existsAsFile() ? file.loadFileAsString() : juce::String();
}

bool sourceBlockContains(const juce::String& text, const juce::String& anchor,
                         const juce::String& needle, int blockLength)
{
    const int anchorIndex = text.indexOf(anchor);
    if (anchorIndex < 0)
        return false;

    return text.substring(anchorIndex, anchorIndex + blockLength).contains(needle);
}

} // namespace

void runUiSelfTests(const CheckFn& check)
{
    using namespace kantus;

    // 1. Stable command catalog.
    const auto catalog = commands::makeCoreCommandCatalog();
    check("UI command catalog has at least 40 stable commands", catalog.size() >= 40);

    std::set<juce::String> ids;
    bool labelsPresent = true;
    for (const auto& spec : catalog) {
        ids.insert(spec.id);
        if (spec.label.isEmpty())
            labelsPresent = false;
    }
    check("UI command ids are unique and every command has a label", ids.size() == catalog.size() && labelsPresent);

    commands::CommandRegistry catalogRegistry;
    bool catalogRegistered = true;
    for (const auto& spec : catalog)
        catalogRegistered = catalogRegistry.add(spec) && catalogRegistered;
    check("UI command catalog registers without duplicate ids or shortcuts", catalogRegistered);

    // 2. Menu model: every item resolves to a registered command.
    const auto menu = menus::buildMainMenu();
    check("Main menu defines the nine required top-level menus", menu.size() == 9);

    const auto menuIds = menus::menuCommandIds();
    bool everyMenuIdRegistered = !menuIds.empty();
    for (const auto& id : menuIds) {
        if (catalogRegistry.find(id) == nullptr)
            everyMenuIdRegistered = false;
    }
    check("Every menu item maps to a registered command", everyMenuIdRegistered);

    std::vector<juce::String> missing;
    juce::ignoreUnused(menus::buildPopupMenu(menu.empty() ? menus::MenuDefinition {} : menu.front(),
                                             catalogRegistry,
                                             &missing));
    check("Popup menu build reports no missing command ids", missing.empty());

    // 3. Registry invocation and focus policy.
    commands::CommandRegistry registry;
    int plainRuns = 0;
    int controlRuns = 0;

    commands::CommandSpec plain;
    plain.id = "test.plain";
    plain.label = "Plain";
    plain.shortcuts = { juce::KeyPress('k') };
    plain.execute = [&plainRuns] { ++plainRuns; };

    commands::CommandSpec withModifier;
    withModifier.id = "test.modifier";
    withModifier.label = "Modifier";
    withModifier.shortcuts = { juce::KeyPress('k', juce::ModifierKeys::commandModifier, 0) };
    withModifier.execute = [&controlRuns] { ++controlRuns; };

    const bool addedPlain = registry.add(plain);
    const bool addedModifier = registry.add(withModifier);

    const juce::KeyPress plainKey('k');
    const juce::KeyPress controlKey('k', juce::ModifierKeys::commandModifier, 0);

    const bool blockedInText = !registry.handleKeyPress(plainKey, false);
    const bool plainWorks = registry.handleKeyPress(plainKey, true) && plainRuns == 1;
    const bool modifierWorksInText = registry.handleKeyPress(controlKey, false) && controlRuns == 1;
    check("Command registry dispatches keys and blocks single-key shortcuts while typing",
          addedPlain && addedModifier && blockedInText && plainWorks && modifierWorksInText);

    const bool duplicateIdRejected = !registry.add(plain);
    commands::CommandSpec duplicateKey;
    duplicateKey.id = "test.duplicateKey";
    duplicateKey.label = "Duplicate key";
    duplicateKey.shortcuts = { juce::KeyPress('k') };
    const bool duplicateShortcutRejected = !registry.add(duplicateKey);
    check("Command registry rejects duplicate ids and duplicate shortcuts",
          duplicateIdRejected && duplicateShortcutRejected);

    int directRuns = 0;
    commands::CommandSpec direct;
    direct.id = "test.direct";
    direct.label = "Direct";
    direct.execute = [&directRuns] { ++directRuns; };
    registry.add(direct);
    check("Command registry supports headless invocation by id", registry.invoke("test.direct") && directRuns == 1);

    int viewRuns = 0;
    int editRuns = 0;
    commands::CommandSpec viewCommand;
    viewCommand.id = "test.view";
    viewCommand.label = "View command";
    viewCommand.category = "View";
    viewCommand.shortcuts = { juce::KeyPress('j') };
    viewCommand.execute = [&viewRuns] { ++viewRuns; };
    commands::CommandSpec editCommand;
    editCommand.id = "test.edit";
    editCommand.label = "Edit command";
    editCommand.category = "Edit";
    editCommand.shortcuts = { juce::KeyPress('j', juce::ModifierKeys::shiftModifier, 0) };
    editCommand.execute = [&editRuns] { ++editRuns; };
    registry.add(viewCommand);
    registry.add(editCommand);
    const bool filteredView = registry.handleKeyPress(
        juce::KeyPress('j'), true,
        [](const commands::CommandSpec& spec) { return spec.category != "Edit"; });
    const bool filteredEdit = registry.handleKeyPress(
        juce::KeyPress('j', juce::ModifierKeys::shiftModifier, 0), true,
        [](const commands::CommandSpec& spec) { return spec.category != "Edit"; });
    check("Command registry can scope keys to a view context",
          filteredView && viewRuns == 1 && !filteredEdit && editRuns == 0);

    check("Shortcut text renders modifiers and letters",
          commands::CommandRegistry::keyPressToText(
              juce::KeyPress('O', juce::ModifierKeys::commandModifier, 0)) == "Ctrl+O"
          && commands::CommandRegistry::keyPressToText(
              juce::KeyPress('E', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0))
                 == "Ctrl+Shift+E");
    check("Shift plus a letter still counts as a single-key shortcut",
          commands::CommandRegistry::isSingleKeyShortcut(
              juce::KeyPress('Y', juce::ModifierKeys::shiftModifier, 0)));

    commands::CommandSpec disabled;
    disabled.id = "test.disabled";
    disabled.label = "Disabled";
    disabled.isEnabled = [] { return false; };
    disabled.execute = [] {};
    registry.add(disabled);
    check("Command registry refuses to invoke a disabled command",
          !registry.invoke("test.disabled") && !registry.isEnabled("test.disabled"));

    // 4. Contrast gates for all six appearances.
    bool textContrastPasses = true;
    bool edgeContrastPasses = true;
    juce::String contrastFailure;
    for (const auto& palette : allPalettes()) {
        const auto& t = palette.theme;
        const std::uint32_t surfaces[] = { t.surface_sunken, t.surface_base, t.surface_chrome,
                                           t.surface_overlay, t.surface_raised };
        const std::uint32_t textRoles[] = { t.text_primary, t.text_secondary, t.text_tertiary, t.accent_text };
        for (auto surface : surfaces) {
            for (auto role : textRoles) {
                const double ratio = contrastRatio(role, surface);
                if (ratio < 4.5) {
                    textContrastPasses = false;
                    contrastFailure = juce::String(palette.name) + " text role " + juce::String(ratio, 2);
                }
            }
            if (contrastRatio(t.line_edge, surface) < 3.0) {
                edgeContrastPasses = false;
                contrastFailure = juce::String(palette.name) + " line.edge " + juce::String(contrastRatio(t.line_edge, surface), 2);
            }
        }
        if (contrastRatio(t.accent_onFill, t.accent_fill) < 4.5) {
            textContrastPasses = false;
            contrastFailure = juce::String(palette.name) + " accent.onFill";
        }
    }
    check("Theme text tiers reach 4.5:1 on every surface in all six appearances", textContrastPasses);
    check("Theme control edges reach 3:1 on every surface in all six appearances", edgeContrastPasses);
    juce::ignoreUnused(contrastFailure);

    // Audit32 7.2: active tabs and unselected ruler chips use on-fill text.
    {
        bool lightChipsReadable = true;
        bool oldTokenUnreadable = true;
        juce::String failure;
        for (const auto& palette : allPalettes()) {
            const auto name = juce::String(palette.name);
            if (! name.containsIgnoreCase("light"))
                continue;

            const auto& t = palette.theme;
            const auto& d = palette.daw;
            const double audio = contrastRatio(t.accent_onFill, d.track_audio);
            const double midi = contrastRatio(t.accent_onFill, d.track_midi);
            if (audio < 4.5 || midi < 4.5) {
                lightChipsReadable = false;
                failure = name + " chip on-fill " + juce::String(std::min(audio, midi), 2);
            }
            if (contrastRatio(t.text_primary, d.track_audio) >= 4.5
                || contrastRatio(t.text_primary, d.track_midi) >= 4.5) {
                oldTokenUnreadable = false;
            }
        }

        const auto mainSource = sourceText("src/ui/MainComponent.cpp");
        const auto arrangeSource = sourceText("src/ui/views/ArrangeTimelineComponent.cpp");
        const bool tabOnFill = sourceBlockContains(mainSource,
                                                   "{ &bottomMixerTabBtn, &bottomEditorTabBtn }",
                                                   "juce::TextButton::textColourOnId", 500);
        const bool chipOnFill = sourceBlockContains(arrangeSource,
                                                    "void ArrangeTimelineComponent::paintTempoAndSignatureLanes",
                                                    "getPerceivedBrightness", 4000)
                                && sourceBlockContains(arrangeSource,
                                                       "void ArrangeTimelineComponent::paintTempoAndSignatureLanes",
                                                       "t.accent_onFill", 4000);
        check("Audit32 7.2 light chip and active tab text uses the on-fill token",
              lightChipsReadable && oldTokenUnreadable && tabOnFill && chipOnFill);
        juce::ignoreUnused(failure);
    }

    // Audit32 7.8: global track header labels share one token, weight and title case.
    {
        const auto arrangeSource = sourceText("src/ui/views/ArrangeTimelineComponent.cpp");
        juce::String offending;
        const bool tempoLabel = sourceContains("src/ui/views/ArrangeTimelineComponent.cpp",
                                               "paintGlobalLaneLabel(g, laf, \"Tempo\"", offending);
        const bool signatureLabel = sourceContains("src/ui/views/ArrangeTimelineComponent.cpp",
                                                   "paintGlobalLaneLabel(g, laf, \"Signature\"", offending);
        const bool markerLabel = sourceContains("src/ui/views/ArrangeTimelineComponent.cpp",
                                                "paintGlobalLaneLabel(g, laf, \"Marker\"", offending);
        const bool chordLabel = sourceContains("src/ui/views/ArrangeTimelineComponent.cpp",
                                               "paintGlobalLaneLabel(g, laf, \"Chord\"", offending);
        const bool noUppercaseLabels = ! sourceContains("src/ui/views/ArrangeTimelineComponent.cpp",
                                                        "\"TEMPO\"", offending)
                                       && ! sourceContains("src/ui/views/ArrangeTimelineComponent.cpp",
                                                           "\"SIGNATURE\"", offending);
        const bool sharedStyle = sourceBlockContains(arrangeSource, "void paintGlobalLaneLabel",
                                                     "laf.theme().text_secondary", 400)
                                 && sourceBlockContains(arrangeSource, "void paintGlobalLaneLabel",
                                                        "norma::core::text::strong", 400);
        check("Audit32 7.8 global track labels use one token and weight in title case",
              tempoLabel && signatureLabel && markerLabel && chordLabel && noUppercaseLabels && sharedStyle);
        juce::ignoreUnused(offending);
    }

    // 5. Token discipline: no alpha multipliers on theme tokens in the core chrome files.
    juce::String offending;
    const bool alphaInLookAndFeel = sourceContains("src/ui/NormaLookAndFeel.cpp", ".withAlpha(", offending);
    const bool alphaInMain = sourceContains("src/ui/MainComponent.cpp", ".withAlpha(", offending);
    check("Core chrome paint code uses no alpha multipliers on theme tokens", !alphaInLookAndFeel && !alphaInMain);

    juce::String hexOffence;
    const bool hexInUi = sourceContains("src/ui/MainComponent.cpp", "juce::Colours::", hexOffence)
                         || sourceContains("src/ui/NormaLookAndFeel.cpp", "juce::Colours::", hexOffence);
    check("UI code uses no JUCE literal colours", !hexInUi);
}

} // namespace kantus::tests
