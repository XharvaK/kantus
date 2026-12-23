#include "tests/UxAuditLabelsArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ProjectController.h"
#include "ui/AutomationModeMenu.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/RegionInspectorComponent.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <memory>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

constexpr int kLabelsViewWidth = 1024;
constexpr int kLabelsViewHeight = 680;

class LabelsArrangeFixture {
public:
    explicit LabelsArrangeFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine)),
          controller(engine, *edit)
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

juce::String modeNameFor(AutomationController::Mode mode)
{
    switch (mode) {
        case AutomationController::Mode::off: return "Off";
        case AutomationController::Mode::read: return "Read";
        case AutomationController::Mode::touch: return "Touch";
        case AutomationController::Mode::latch: return "Latch";
        case AutomationController::Mode::write: return "Write";
    }

    return {};
}

bool mentionsClip(const juce::String& text)
{
    return text.containsIgnoreCase("clip");
}

std::unique_ptr<ArrangeTimelineComponent> makeView(te::Edit& edit, ProjectController& controller, NormaLookAndFeel& laf)
{
    auto view = std::make_unique<ArrangeTimelineComponent>(edit, controller, laf);
    view->setSize(kLabelsViewWidth, kLabelsViewHeight);
    view->resized();
    return view;
}

} // namespace

int runUxAuditLabelsArrangeSelfTests(AudioSession& session,
                                     const std::function<void(const juce::String&, bool)>& report)
{
    int failures = 0;
    auto check = [&](const juce::String& name, bool ok) {
        report(name, ok);
        if (!ok)
            ++failures;
    };

    // 1. Toolbar words: no single letters or three-letter codes for Automation, Catch and drag mode.
    {
        LabelsArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;

        auto view = makeView(edit, controller, laf);
        check("UX audit labels arrange: automation button is named Automation",
              view->getAutomationButtonNameForTest() == "Automation");
        check("UX audit labels arrange: the follow button says what it does and whether it is on",
              view->getCatchButtonLabelForTest() == "Follow playhead: on"
                  && view->getCatchButtonTooltipForTest().startsWith("The view "));

        const std::vector<std::pair<DragModePolicy, juce::String>> policies {
            { DragModePolicy::overlap, "Drag: Overlap" },
            { DragModePolicy::noOverlap, "Drag: No Overlap" },
            { DragModePolicy::xFade, "Drag: Crossfade" },
            { DragModePolicy::shuffleLeft, "Drag: Shuffle Left" },
            { DragModePolicy::shuffleRight, "Drag: Shuffle Right" }
        };

        bool dragWords = true;
        for (const auto& [policy, expected] : policies) {
            controller.setDragModePolicy(policy);
            auto policyView = makeView(edit, controller, laf);
            dragWords = dragWords && policyView->getDragModeButtonLabelForTest() == expected
                        && policyView->getDragModeTooltipForTest().startsWith("When regions meet: ");
        }
        check("UX audit labels arrange: drag mode button shows a word and a tooltip for every policy", dragWords);
    }

    // 2. Automation mode and scope pills name what they set; tooltips use the mode names.
    {
        LabelsArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;

        auto* track = controller.addMidiTrack("UX audit labels arrange pills");
        auto view = makeView(edit, controller, laf);
        view->setAutomationVisible(true);
        view->resized();
        view->refreshFromEdit();

        const std::vector<AutomationController::Mode> modes {
            AutomationController::Mode::off,
            AutomationController::Mode::read,
            AutomationController::Mode::touch,
            AutomationController::Mode::latch,
            AutomationController::Mode::write
        };

        bool modeOk = track != nullptr;
        for (const auto mode : modes) {
            if (track == nullptr)
                break;

            AutomationController automation(edit);
            automation.setTrackMode(*track, mode);

            const auto name = modeNameFor(mode);
            const auto pillText = view->getAutomationModePillTextForTest(*track);
            const bool textOk = pillText == name || pillText == name.substring(0, 1);
            const bool tipOk = view->getAutomationModeTooltipForTest(*track)
                               == "Automation mode: " + name + ". Click to change.";
            modeOk = modeOk && textOk && tipOk;
        }
        check("UX audit labels arrange: automation pill shows the mode, with a tooltip that names it", modeOk);

        int offered = 0;
        const auto modeMenu = automationModeMenu(AutomationController::Mode::latch);
        bool latchTicked = false;
        for (juce::PopupMenu::MenuItemIterator it(modeMenu); it.next();) {
            const auto& item = it.getItem();
            if (item.isSeparator)
                continue;
            offered += item.text.startsWith(modeNameFor(static_cast<AutomationController::Mode>(item.itemID - 1)) + ": ") ? 1 : 0;
            latchTicked = latchTicked || (item.isTicked && item.text.startsWith("Latch"));
        }
        check("UX audit labels arrange: the mode menu offers all five with what they do, and ticks the current one",
              offered == 5 && latchTicked);

        const bool scopeDefault = view->getAutomationScopePillTextForTest() == "Track";
        view->setAutomationScope(ArrangeTimelineComponent::AutomationScope::region);
        const bool scopeRegion = view->getAutomationScopePillTextForTest() == "Region"
                                 && view->getAutomationScopeTooltipForTest().startsWith("Automation belongs to: Region.");
        check("UX audit labels arrange: scope pill says Track or Region with a tooltip", scopeDefault && scopeRegion);

        const auto modeCentre = view->getAutomationPillCentreForTest(false);
        const auto scopeCentre = view->getAutomationPillCentreForTest(true);
        check("UX audit labels arrange: hovering the automation pill gives its mode tooltip",
              view->getHeaderTooltipAtForTest(modeCentre).startsWith("Automation mode: "));
        check("UX audit labels arrange: hovering the scope pill gives its scope tooltip",
              view->getHeaderTooltipAtForTest(scopeCentre).startsWith("Automation belongs to: "));
    }

    // 3. Track type badges use words; each has a tooltip.
    {
        LabelsArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        auto view = makeView(edit, controller, laf);

        auto* audio = controller.addAudioTrack("UX audit labels arrange audio");
        auto* midi = controller.addMidiTrack("UX audit labels arrange midi");
        auto* aux = controller.addAuxBusTrack("Aux 1", 0);

        const bool audioBadge = audio != nullptr && view->getTrackTypeBadgeForTest(*audio) == "Audio";
        const bool midiBadge = midi != nullptr && view->getTrackTypeBadgeForTest(*midi) == "MIDI";
        const bool auxBadge = aux != nullptr && view->getTrackTypeBadgeForTest(*aux) == "Bus";
        check("UX audit labels arrange: track badges read Audio, MIDI and Bus", audioBadge && midiBadge && auxBadge);

        const bool badgeTips = audio != nullptr && midi != nullptr && aux != nullptr
                               && view->getTrackTypeBadgeTooltipForTest(*audio).isNotEmpty()
                               && view->getTrackTypeBadgeTooltipForTest(*midi).isNotEmpty()
                               && view->getTrackTypeBadgeTooltipForTest(*aux).startsWith("A bus:");
        check("UX audit labels arrange: every track badge has a tooltip", badgeTips);
    }

    // 4. Shortcut hints come from the provider only; no provider means no hint.
    {
        LabelsArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;

        auto* track = controller.addMidiTrack("UX audit labels arrange hints");
        auto view = makeView(edit, controller, laf);
        view->setAutomationVisible(false);
        view->refreshFromEdit();

        check("UX audit labels arrange: no provider means no shortcut hint in the automation tooltip",
              view->getAutomationButtonTooltipForTest().startsWith("Automation:")
                  && !view->getAutomationButtonTooltipForTest().containsChar('('));
        check("UX audit labels arrange: no provider means no shortcut hint in a label",
              view->getShortcutLabelForTest("Cycle the Selection", "kantus.edit.cycleToSelection")
                  == "Cycle the Selection");

        view->setShortcutTextProvider([](const juce::String& commandId) {
            if (commandId == "kantus.edit.cycleToSelection")
                return juce::String("Ctrl+U");
            if (commandId == "kantus.track.toggleMute")
                return juce::String("M");
            return juce::String();
        });

        check("UX audit labels arrange: the provider feeds the Cycle the Selection hint",
              view->getShortcutLabelForTest("Cycle the Selection", "kantus.edit.cycleToSelection")
                  == "Cycle the Selection (Ctrl+U)");
        check("UX audit labels arrange: a command the provider does not know gets no hint",
              view->getAutomationButtonTooltipForTest().startsWith("Automation:")
                  && !view->getAutomationButtonTooltipForTest().containsChar('('));
        check("UX audit labels arrange: the provider reaches the mute tooltip of a track",
              track != nullptr && view->getTrackMuteTooltipForTest(track->itemID) == "Mute Track (M)");
    }

    // 5. Visible wording: no clip, and the region inspector captions are words with full tooltips.
    {
        LabelsArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;

        auto* track = controller.addMidiTrack("UX audit labels arrange wording");
        auto view = makeView(edit, controller, laf);
        view->setAutomationVisible(true);
        view->resized();
        view->refreshFromEdit();

        const std::vector<juce::String> visible {
            view->getAutomationButtonTooltipForTest(),
            view->getDragModeTooltipForTest(),
            view->getPrimaryToolTooltipForTest(),
            track != nullptr ? view->getAutomationModeTooltipForTest(*track) : juce::String(),
            view->getAutomationScopeTooltipForTest(),
            view->getCatchButtonTooltipForTest(),
            view->getDragModeButtonLabelForTest(),
            view->getTrackMuteTooltipForTest(track != nullptr ? track->itemID : te::EditItemID{})
        };

        bool noClip = true;
        for (const auto& text : visible)
            noClip = noClip && ! mentionsClip(text);
        check("UX audit labels arrange: no visible arrange tooltip or label mentions a clip", noClip);

        RegionInspectorComponent inspector(session, laf, [] {});
        const auto captions = inspector.getRowCaptionsForTest();
        bool captionsOk = captions.size() == 4;
        for (const auto& caption : captions)
            captionsOk = captionsOk && caption.length() >= 4;
        check("UX audit labels arrange: region inspector row captions are words", captionsOk);
        check("UX audit labels arrange: region inspector transpose caption names semitones in full",
              inspector.getTransposeCaptionTooltipForTest().contains("semitones"));
    }

    return failures;
}

} // namespace kantus::tests
