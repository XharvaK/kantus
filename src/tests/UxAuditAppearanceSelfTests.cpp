#include "tests/UxAuditAppearanceSelfTests.h"

#include "dsp/ChannelEqProcessor.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/BounceDialog.h"
#include "ui/ChordEditorWindow.h"
#include "ui/EssentialsWindow.h"
#include "ui/GainStagingWindow.h"
#include "ui/KantusIcons.h"
#include "ui/KantusKnob.h"
#include "ui/MasteringWindow.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/NotesPaneComponent.h"
#include "ui/RegionInspectorComponent.h"
#include "ui/UndoHistoryWindow.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/MixerViewComponent.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdint>
#include <cstdlib>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

/** Per channel difference that still counts as the same pixel. */
constexpr int kChannelTolerance = 4;

/** Share of pixels allowed to differ, to absorb caret blink and meter movement. */
constexpr double kMaxMismatchFraction = 0.005;

using MakeComponent = std::function<std::unique_ptr<juce::Component>(NormaLookAndFeel&)>;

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

/** The component follows the switch when its Light render matches a fresh Light render, and the
    Dark render differs from the Light one, so the comparison is not trivially true. */
bool followsLiveSwitch(const MakeComponent& make, int width, int height)
{
    // The live look is declared first so the component, which refers to it, is destroyed first.
    NormaLookAndFeel live;
    live.setAppearance(Appearance::dark);

    auto switched = make(live);
    switched->setSize(width, height);
    switched->setVisible(true);
    const auto darkImage = switched->createComponentSnapshot(switched->getLocalBounds());

    live.setAppearance(Appearance::light);
    switched->sendLookAndFeelChange();
    const auto switchedImage = switched->createComponentSnapshot(switched->getLocalBounds());

    NormaLookAndFeel fresh;
    fresh.setAppearance(Appearance::light);

    auto reference = make(fresh);
    reference->setSize(width, height);
    reference->setVisible(true);
    const auto referenceImage = reference->createComponentSnapshot(reference->getLocalBounds());

    return snapshotsMatch(switchedImage, referenceImage) && !snapshotsMatch(darkImage, referenceImage);
}

struct Case {
    juce::String name;
    MakeComponent make;
    int width;
    int height;
};

} // namespace

int runUxAuditAppearanceSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
    auto& edit = *editPtr;
    auto tracks = te::getAudioTracks(edit);
    auto* track = tracks.isEmpty() ? nullptr : tracks.getFirst();

    if (track == nullptr) {
        report("UX audit appearance: test edit has a track", false);
        return failures;
    }

    PluginHostManager host(session.getEngine());
    ProjectController controller(session.getEngine(), edit);

    auto eqPtr = host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);
    auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());

    if (eq == nullptr) {
        report("UX audit appearance: Channel EQ can be inserted on a track", false);
        return failures;
    }

    const auto notesFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getChildFile("kantus-appearance-notes.jsonl");

    const std::vector<Case> cases = {
        { "NotesPaneComponent",
          [&edit, notesFile](NormaLookAndFeel& laf) {
              auto notes = std::make_unique<NotesPaneComponent>(edit, laf);
              notes->setCommentsFile(notesFile);
              return notes;
          },
          420, 600 },
        { "PianoRollComponent",
          [&edit](NormaLookAndFeel& laf) { return std::make_unique<PianoRollComponent>(edit, laf); },
          900, 520 },
        { "MixerViewComponent",
          [&edit, &host, &controller](NormaLookAndFeel& laf) {
              return std::make_unique<MixerViewComponent>(edit, host, controller, laf);
          },
          900, 420 },
        { "ChannelStripComponent",
          [&edit, &host, &controller](NormaLookAndFeel& laf) {
              return std::make_unique<ChannelStripComponent>(edit, host, controller, laf, false);
          },
          120, 520 },
        { "BounceDialog",
          [](NormaLookAndFeel& laf) {
              return std::make_unique<BounceDialog>(laf, true, BounceDialog::BounceCallback {});
          },
          432, 384 },
        { "ChordEditorWindow",
          [&session](NormaLookAndFeel& laf) { return std::make_unique<ChordEditorWindow>(session, laf); },
          432, 360 },
        { "UndoHistoryWindow",
          [&edit](NormaLookAndFeel& laf) { return std::make_unique<UndoHistoryWindow>(edit, laf); },
          420, 360 },
        { "ChannelEqEditorView",
          [eq](NormaLookAndFeel& laf) { return std::make_unique<ChannelEqEditorView>(*eq, laf); },
          640, 360 },
        { "RegionInspectorComponent",
          [&session](NormaLookAndFeel& laf) {
              return std::make_unique<RegionInspectorComponent>(session, laf, std::function<void()> {});
          },
          320, 300 },
        { "EssentialsWindow",
          [](NormaLookAndFeel& laf) {
              EssentialsWindow::Options options;
              options.lookAndFeel = &laf;
              options.openLinks = false;
              options.openScript = false;
              return std::make_unique<EssentialsWindow>(options);
          },
          760, 620 },
        { "GainStagingWindow",
          [&session](NormaLookAndFeel& laf) { return std::make_unique<GainStagingWindow>(session, laf); },
          504, 384 },
        { "MasteringWindow",
          [&session](NormaLookAndFeel& laf) { return std::make_unique<MasteringWindow>(session, laf); },
          504, 360 },
        { "KantusKnob",
          [](NormaLookAndFeel& laf) { return std::make_unique<KantusKnob>(laf); },
          96, 96 },
        { "VectorIconButton",
          [](NormaLookAndFeel& laf) {
              auto button = std::make_unique<VectorIconButton>("Play", KantusIcon::play, laf);
              button->setActiveColorSources(
                  [](const NormaLookAndFeel& look) { return look.daw().meterSafe; },
                  [](const NormaLookAndFeel& look) { return look.theme().solid_onFill; });
              button->setToggleState(true, juce::dontSendNotification);
              return button;
          },
          64, 40 },
    };

    for (const auto& testCase : cases) {
        report("UX audit appearance: " + testCase.name + " follows a live switch to Light",
               followsLiveSwitch(testCase.make, testCase.width, testCase.height));
    }

    return failures;
}

} // namespace kantus::tests
