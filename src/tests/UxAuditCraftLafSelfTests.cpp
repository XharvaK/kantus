#include "tests/UxAuditCraftLafSelfTests.h"

#include "dsp/ChannelEqProcessor.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "ui/CommandSearchList.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/MainMenuModel.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/TextFit.h"
#include "ui/views/BuiltInPluginViews.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

/** Per channel difference that still counts as the same pixel. */
constexpr int kChannelTolerance = 4;

/** Share of pixels allowed to differ, to absorb caret blink and meter movement. */
constexpr double kMaxMismatchFraction = 0.005;

constexpr int kPaletteWidth = 720;
constexpr int kPaletteHeight = 420;
constexpr int kEqViewWidth = 640;
constexpr int kEqViewHeight = 360;
constexpr float kGainTolerance = 0.01f;
constexpr float kEqStepDb = 0.5f;

bool channelDiffers(std::uint8_t a, std::uint8_t b) noexcept
{
    return std::abs(static_cast<int>(a) - static_cast<int>(b)) > kChannelTolerance;
}

bool snapshotsMatch(const juce::Image& a, const juce::Image& b)
{
    if (a.isNull() || b.isNull() || a.getWidth() != b.getWidth() || a.getHeight() != b.getHeight())
        return false;

    std::int64_t differing = 0;
    const auto total = static_cast<std::int64_t>(a.getWidth()) * a.getHeight();

    for (int y = 0; y < a.getHeight(); ++y) {
        for (int x = 0; x < a.getWidth(); ++x) {
            const auto p = a.getPixelAt(x, y);
            const auto q = b.getPixelAt(x, y);

            if (channelDiffers(p.getAlpha(), q.getAlpha())
                || channelDiffers(p.getRed(), q.getRed())
                || channelDiffers(p.getGreen(), q.getGreen())
                || channelDiffers(p.getBlue(), q.getBlue()))
                ++differing;
        }
    }

    return static_cast<double>(differing) <= kMaxMismatchFraction * static_cast<double>(total);
}

commands::CommandSpec makeDisabledProbe()
{
    commands::CommandSpec spec;
    spec.id = "kantus.test.uxAuditCraftDisabledProbe";
    spec.label = "Zqxv Craft Probe";
    spec.category = "Test";
    spec.shortcuts.push_back(juce::KeyPress(juce::KeyPress::F12Key,
                                            juce::ModifierKeys(juce::ModifierKeys::altModifier
                                                               | juce::ModifierKeys::shiftModifier),
                                            0));
    spec.isEnabled = [] { return false; };
    spec.execute = [] {};
    return spec;
}

} // namespace

int runUxAuditCraftLafSelfTests(AudioSession& session,
                                const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    // 1. The default minimum horizontal scale is 1.0, so text is cut and never squeezed.
    {
        NormaLookAndFeel look;
        report("UX audit craft laf: default minimum horizontal font scale is 1.0",
               juce::Font::getDefaultMinimumHorizontalScaleFactor() == 1.0f);
    }

    // 2. Tooltip boxes measure the wrapped text, so a three-line tooltip is taller than a one-line one.
    {
        NormaLookAndFeel look;
        const juce::Rectangle<int> parentArea(0, 0, 800, 600);
        const auto oneLine = look.getTooltipBounds("Save", { 100, 100 }, parentArea);
        const auto threeLines = look.getTooltipBounds("First line\nSecond line\nThird line", { 100, 100 }, parentArea);

        report("UX audit craft laf: a three-line tooltip box is taller than a one-line box",
               threeLines.getHeight() > oneLine.getHeight());

        const auto longTip = look.getTooltipBounds(
            "Adjust the band centre frequency, gain and Q for the selected band, then listen to the change in the spectrum graph above",
            { 100, 100 }, parentArea);
        const int maxTextWidth = static_cast<int>(norma::core::space::s48 * 5.0f);
        report("UX audit craft laf: a long tooltip wraps inside the tooltip width",
               longTip.getWidth() <= maxTextWidth + static_cast<int>(norma::core::space::s16)
               && longTip.getHeight() > oneLine.getHeight());
    }

    // 3. Audit32 7.1: an alert with no look of its own resolves to the live MainComponent look,
    // so alerts, progress windows and callouts are drawn by Norma instead of LookAndFeel_V4.
    {
        MainComponent view(session, Appearance::dark);

        juce::AlertWindow darkAlert("Save Changes", "Your project has changes that are not saved.",
                                    juce::MessageBoxIconType::NoIcon);
        report("Audit32 7.1 an alert without its own look resolves to Norma while a MainComponent is alive",
               dynamic_cast<NormaLookAndFeel*>(&darkAlert.getLookAndFeel()) != nullptr);

        darkAlert.addButton("Save", 1);
        const auto darkImage = darkAlert.createComponentSnapshot(darkAlert.getLocalBounds());
        report("Audit32 7.1 an alert box renders at a non-empty size", ! darkImage.isNull());

        view.applyAppearance(Appearance::light);

        juce::AlertWindow lightAlert("Save Changes", "Your project has changes that are not saved.",
                                     juce::MessageBoxIconType::NoIcon);
        report("Audit32 7.1 a second alert also resolves to Norma after the live switch",
               dynamic_cast<NormaLookAndFeel*>(&lightAlert.getLookAndFeel()) != nullptr);

        lightAlert.addButton("Save", 1);
        const auto lightImage = lightAlert.createComponentSnapshot(lightAlert.getLocalBounds());
        report("Audit32 7.1 an alert box follows the live look, so Light differs from Dark",
               ! lightImage.isNull() && ! snapshotsMatch(darkImage, lightImage));
    }

    report("Audit32 7.1 the default look is cleared after the MainComponent is gone",
           dynamic_cast<NormaLookAndFeel*>(&juce::LookAndFeel::getDefaultLookAndFeel()) == nullptr);

    // 4. The palette follows a live switch to Light, and matches a palette built in Light.
    {
        commands::CommandRegistry registry;

        NormaLookAndFeel liveLaf;
        CommandSearchList live(session, registry, liveLaf);
        live.setSize(kPaletteWidth, kPaletteHeight);
        live.setVisible(true);
        const auto darkImage = live.createComponentSnapshot(live.getLocalBounds());

        liveLaf.setAppearance(Appearance::light);
        const auto switchedImage = live.createComponentSnapshot(live.getLocalBounds());

        NormaLookAndFeel lightLaf;
        lightLaf.setAppearance(Appearance::light);
        CommandSearchList fresh(session, registry, lightLaf);
        fresh.setSize(kPaletteWidth, kPaletteHeight);
        fresh.setVisible(true);
        const auto referenceImage = fresh.createComponentSnapshot(fresh.getLocalBounds());

        report("UX audit craft laf: the palette repaints with Light colours after a live switch",
               snapshotsMatch(switchedImage, referenceImage) && ! snapshotsMatch(darkImage, referenceImage));
    }

    // 5. A disabled row keeps its full reason, so the label is cut before the reason.
    {
        commands::CommandRegistry registry;
        const auto probe = makeDisabledProbe();
        registry.add(probe);

        NormaLookAndFeel listLaf;
        CommandSearchList palette(session, registry, listLaf);
        palette.setSize(kPaletteWidth, kPaletteHeight);
        palette.open({});
        palette.setQuery("Zqxv Craft Probe");

        int probeIndex = -1;
        const auto matches = palette.filteredItems();

        for (int i = 0; i < static_cast<int>(matches.size()); ++i) {
            if (matches[static_cast<std::size_t>(i)].id == probe.id)
                probeIndex = i;
        }

        report("UX audit craft laf: the palette lists the disabled probe for the reason check",
               probeIndex >= 0);
        report("UX audit craft laf: a disabled palette row draws its reason without cutting it",
               probeIndex >= 0 && palette.detailTextFits(probeIndex));
        palette.close();
    }

    // 6. Channel EQ: the graph takes keyboard focus, and Up adds one step with one undo step.
    auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
    auto& edit = *editPtr;
    auto tracks = te::getAudioTracks(edit);
    auto* track = tracks.isEmpty() ? nullptr : tracks.getFirst();

    if (track == nullptr) {
        report("UX audit craft laf: test edit has a track", false);
        return failures;
    }

    auto eqPtr = session.getPluginHostManager().insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);
    auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());

    if (eq == nullptr) {
        report("UX audit craft laf: Channel EQ can be inserted on a track", false);
        return failures;
    }

    NormaLookAndFeel look;
    auto& undoManager = edit.getUndoManager();

    {
        auto band = eq->getBand(0);
        band.type = 0;
        band.gainDb = 0.0f;
        band.enabled = true;
        eq->setBand(0, band);

        ChannelEqEditorView view(*eq, look);
        view.setSize(kEqViewWidth, kEqViewHeight);
        report("UX audit craft laf: the EQ graph can take keyboard focus", view.getWantsKeyboardFocus());

        undoManager.clearUndoHistory();
        view.keyPressed(juce::KeyPress(juce::KeyPress::upKey));

        const bool raised = std::abs(eq->getBand(0).gainDb - kEqStepDb) < kGainTolerance;
        const bool namedStep = undoManager.getUndoDescription() == "Adjust EQ Band";

        undoManager.undo();
        const bool restored = std::abs(eq->getBand(0).gainDb) < kGainTolerance;
        const bool oneStep = ! undoManager.canUndo();

        report("UX audit craft laf: EQ graph Up adds 0.5 dB to the selected band", raised);
        report("UX audit craft laf: EQ graph Up is one undo step named Adjust EQ Band",
               namedStep && restored && oneStep);
    }

    // 7. Channel EQ Flat is exactly one undo step: one undo brings back every band.
    {
        auto first = eq->getBand(0);
        first.gainDb = 6.0f;
        eq->setBand(0, first);

        auto second = eq->getBand(1);
        second.gainDb = -3.0f;
        eq->setBand(1, second);

        ChannelEqEditorView view(*eq, look);
        view.setSize(kEqViewWidth, kEqViewHeight);

        undoManager.clearUndoHistory();
        view.pressResetForTests();

        const bool flattened = std::abs(eq->getBand(0).gainDb) < kGainTolerance
                               && std::abs(eq->getBand(1).gainDb) < kGainTolerance;

        undoManager.undo();
        const bool bothRestored = std::abs(eq->getBand(0).gainDb - 6.0f) < kGainTolerance
                                  && std::abs(eq->getBand(1).gainDb + 3.0f) < kGainTolerance;

        report("UX audit craft laf: Channel EQ Flat flattens every band", flattened);
        report("UX audit craft laf: Channel EQ Flat is exactly one undo step",
               bothRestored && ! undoManager.canUndo());
    }

    // 8. Audit32 7.10: at the 1440 window size the palette is 720 px wide, and a short label
    // leaves the description column the rest of the row so the whole description fits.
    {
        commands::CommandRegistry registry;

        for (auto spec : commands::makeCoreCommandCatalog())
        {
            if (spec.execute == nullptr)
                spec.execute = [] {};

            registry.add(std::move(spec));
        }

        NormaLookAndFeel listLaf;
        CommandSearchList palette(session, registry, listLaf);
        palette.setSize(kPaletteWidth, kPaletteHeight);
        palette.open({});
        palette.setQuery({});

        int bounceIndex = -1;
        int newProjectIndex = -1;
        const auto items = palette.filteredItems();

        for (int i = 0; i < static_cast<int>(items.size()); ++i) {
            if (items[static_cast<std::size_t>(i)].id == "kantus.file.exportWav")
                bounceIndex = i;
            if (items[static_cast<std::size_t>(i)].id == "kantus.file.newProject")
                newProjectIndex = i;
        }

        const bool descriptionPresent = bounceIndex >= 0
                                        && items[static_cast<std::size_t>(bounceIndex)].detail
                                               .contains("Turn the song, the cycle or a region into an audio file.");
        const bool fits = descriptionPresent && newProjectIndex >= 0
                          && palette.detailTextFits(bounceIndex)
                          && palette.detailTextFits(newProjectIndex);
        palette.close();

        report("Audit32 7.10 palette descriptions are whole at the 1440 window size", fits);
    }

    // Every menu row is wide enough for its name and its shortcut side by side.
    {
        NormaLookAndFeel look;
        commands::CommandRegistry registry;
        for (auto spec : commands::makeCoreCommandCatalog())
            registry.add(std::move(spec));

        juce::StringArray cut;
        for (const auto& id : menus::menuCommandIds()) {
            const auto name = registry.displayLabel(id);
            const auto shortcut = registry.shortcutText(id);
            if (shortcut.isEmpty())
                continue;

            int width = 0;
            int height = 0;
            look.getIdealPopupMenuItemSize(name + "   " + shortcut, false, 0, width, height);
            const float needed = text_fit::widthOf(look.getPopupMenuFont(), name)
                                 + text_fit::widthOf(look.makeFont(norma::core::text::meta, true), shortcut)
                                 + 2.0f * (norma::core::space::s4 + norma::core::space::s6)
                                 + norma::core::space::s20 + 2.0f * norma::core::space::s8;
            if (static_cast<float>(width) < needed)
                cut.add(name);
        }
        report("UX audit craft laf: every menu row shows its whole name and shortcut (" + cut.joinIntoString(", ") + ")",
               cut.isEmpty());
    }

    return failures;
}

} // namespace kantus::tests
