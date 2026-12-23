#include "tests/UxAuditCraftArrangeSelfTests.h"

#include "engine/TempoMapController.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/TextFit.h"
#include "ui/tokens/norma_core.hpp"
#include "ui/views/ArrangeTimelineComponent.h"

#include <cmath>
#include <memory>

namespace kantus::tests {
namespace {

namespace te = tracktion;

class ArrangeCraftFixture {
public:
    explicit ArrangeCraftFixture(te::Engine& engine)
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

bool atLeast(juce::Rectangle<int> rect, int minimum) noexcept
{
    return rect.getWidth() >= minimum && rect.getHeight() >= minimum;
}

juce::TextButton* findTextButton(juce::Component& root, const juce::String& text)
{
    for (auto* child : root.getChildren()) {
        if (auto* button = dynamic_cast<juce::TextButton*>(child)) {
            if (button->getButtonText() == text)
                return button;
        }

        if (auto* nested = findTextButton(*child, text))
            return nested;
    }

    return nullptr;
}

juce::Button* findButtonWithTooltipPrefix(juce::Component& root, const juce::String& prefix)
{
    for (auto* child : root.getChildren()) {
        if (auto* button = dynamic_cast<juce::Button*>(child)) {
            if (button->getTooltip().startsWith(prefix))
                return button;
        }

        if (auto* nested = findButtonWithTooltipPrefix(*child, prefix))
            return nested;
    }

    return nullptr;
}

} // namespace

int runUxAuditCraftArrangeSelfTests(AudioSession& session,
                                    const std::function<void(const juce::String&, bool)>& report)
{
    int failures = 0;
    auto record = [&](const juce::String& name, bool ok) {
        report(name, ok);
        if (!ok)
            ++failures;
    };

    const int minHit = static_cast<int>(norma::core::space::s24);

    // 1. Hit zones for the take header, the chooser pill and the automation badge reach 24 px.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
        view.setSize(1024, 680);
        view.resized();

        const juce::Rectangle<int> folderRect(0, 0, 300, 40);
        const auto takeHeader = view.getTakeFolderHeaderHitBoundsForTest(folderRect);
        const auto chooser = view.getTakeFolderChooserHitBoundsForTest(folderRect);
        const auto badge = view.getAutomationBadgeHitBoundsForTest(juce::Rectangle<int>(0, 0, 400, 60));

        record("UX audit craft arrange: take header hit zone is at least 24 px", atLeast(takeHeader, minHit));
        record("UX audit craft arrange: chooser pill hit zone is at least 24 px", atLeast(chooser, minHit));
        record("UX audit craft arrange: automation badge hit zone is at least 24 px", atLeast(badge, minHit));

        ProjectController::TakeFolderInfo folder;
        folder.takes.resize(1);
        folder.takes[0].name = "Magenta Take 1";
        folder.activeTakeIndex = 0;
        const auto font = laf.makeFont(norma::core::text::label);
        const auto header = juce::Rectangle<int>(0, 0, 600, 20);
        const auto name = view.getTakeFolderChooserRectForTest(header, folder);
        const auto narrow = view.getTakeFolderChooserRectForTest(header.withWidth(90), folder);
        record("UX audit craft arrange: the box of the take in use fits its name, and never leaves the header",
               name.getWidth() >= static_cast<int>(text_fit::widthOf(font, "Magenta Take 1") + norma::core::space::s16)
                   && name.getWidth() < 200 && narrow.getRight() <= 90);
        record("UX audit craft arrange: take header hit zone stays inside its folder",
               takeHeader.getY() == folderRect.getY() && takeHeader.getBottom() <= folderRect.getBottom());
    }

    // 2. Ruler strips are at least 20 px tall, the smallest Norma token that clears the hit
    // rule. The Autopunch strip exists only while Autopunch is on; the Cycle strip always does.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
        view.setSize(1024, 680);
        view.resized();

        const bool cycleTall = view.getCycleStripBounds().getHeight() >= norma::core::space::s20;
        const bool punchHidden = view.getPunchStripBounds().isEmpty();

        PunchController::setRange(fixture.get(), nullptr, 2.0, 6.0);
        PunchController::setEnabled(fixture.get(), nullptr, true);
        view.refreshFromEdit();
        const bool punchTall = view.getPunchStripBounds().getHeight() >= norma::core::space::s20;

        record("UX audit craft arrange: ruler strips are at least 20 px tall",
               cycleTall && punchHidden && punchTall);
    }

    // 3. A long track name is cut in the middle, so both its start and its end stay readable.
    {
        NormaLookAndFeel laf;
        const auto font = laf.makeFont(norma::core::text::strong);
        const juce::String name = "Lead Vocal Take Three Final Mix";
        const float maxWidth = 90.0f;

        const auto cut = text_fit::middleEllipsis(name, font, maxWidth);
        const bool middleCut = text_fit::isCut(name, font, maxWidth)
                               && cut.contains(text_fit::ellipsis())
                               && cut.startsWith("Lead")
                               && cut.endsWith("Mix")
                               && text_fit::widthOf(font, cut) <= maxWidth;
        record("UX audit craft arrange: long track name is cut in the middle", middleCut);

        const bool endCutDiffers = ! text_fit::endEllipsis(name, font, maxWidth).endsWith("Mix");
        record("UX audit craft arrange: end cut would lose the name ending", endCutDiffers);
    }

    // 4. The automation mode pill shows "Touch" in full at the default header width.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, fixture.getController(), laf);
        view.setSize(1024, 680);
        view.resized();

        auto* track = fixture.getController().addAudioTrack("UX audit craft arrange pill");
        const bool set = track != nullptr;
        if (set) {
            AutomationController automation(edit);
            automation.setTrackMode(*track, AutomationController::Mode::touch);
        }

        const bool fullLabel = set && view.getAutomationModePillTextForTest(*track) == "Touch";
        record("UX audit craft arrange: mode pill shows Touch in full at the default header width", fullLabel);
    }

    // 4b. Showing the automation makes the fader end before the two automation buttons.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
        view.setSize(1024, 680);
        view.resized();
        const int before = view.getTrackHeaderFaderBoundsForTest(0).getWidth();
        view.setAutomationVisible(true);
        const int during = view.getTrackHeaderFaderBoundsForTest(0).getWidth();
        view.setAutomationVisible(false);
        const int after = view.getTrackHeaderFaderBoundsForTest(0).getWidth();
        record("UX audit craft arrange: the fader makes room for the automation buttons",
               before > 0 && during > 0 && during < before - 60 && after == before);
    }

    // 5. Zoom in, then zoom out with the same keys, returns to the original zoom within 1e-6.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
        view.setSize(1024, 680);
        view.resized();

        const double original = view.getPixelsPerBeat();
        view.keyPressed(juce::KeyPress(juce::KeyPress::rightKey, juce::ModifierKeys::commandModifier, 0));
        const double zoomedIn = view.getPixelsPerBeat();
        view.keyPressed(juce::KeyPress(juce::KeyPress::leftKey, juce::ModifierKeys::commandModifier, 0));
        const double restored = view.getPixelsPerBeat();

        const bool changed = std::abs(zoomedIn - original) > 1.0e-6;
        record("UX audit craft arrange: zoom in changes the zoom", changed);
        record("UX audit craft arrange: zoom out after zoom in restores the original zoom",
               changed && std::abs(restored - original) < 1.0e-6);
    }

    // 6. Audit32 7.3, revised in Phase 1.3: Drag mode moved into the Edit menu, so the
    //    toolbar keeps only Snap plus the icon-only Catch. The drag label still tracks the
    //    active policy for the menu and command readback.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        NormaLookAndFeel laf;
        fixture.getController().setDragModePolicy(DragModePolicy::xFade);
        ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
        view.setSize(1024, 680);
        view.resized();

        const auto labelFont = laf.makeFont(norma::core::text::label);
        const auto snapLabel = view.getSnapButtonLabelForTest();
        const int minSnapW = MenuComboButton::widthFor(laf, snapLabel);
        auto* snapButton = findTextButton(view, snapLabel);
        const bool snapFits = snapButton != nullptr
                              && snapButton->getWidth() >= minSnapW
                              && text_fit::widthOf(labelFont, snapLabel)
                                     <= static_cast<float>(snapButton->getWidth())
                                            - 2.0f * std::round(norma::core::space::s6)
                                            - std::round(norma::core::space::s16);
        auto* dragButton = findTextButton(view, "Drag: Crossfade");
        const bool dragIsOutOfTheToolbar = dragButton == nullptr || ! dragButton->isVisible()
                                           || dragButton->getWidth() == 0;
        record("Audit32 7.3 the Snap menu fits its longest label and the drag button left the toolbar",
               snapFits && dragIsOutOfTheToolbar);

        // The toggle says in words what it does and whether it is on, and its words fit.
        view.setSize(1440, 900);
        auto* catchButton = findButtonWithTooltipPrefix(view, "The view ");
        const auto saysState = [&](bool on) {
            view.setCatchPlayhead(on);
            const juce::String words = on ? "Follow playhead: on" : "Follow playhead: off";
            return catchButton->getButtonText() == words && catchButton->getToggleState() == on
                   && text_fit::widthOf(labelFont, words) <= static_cast<float>(catchButton->getWidth());
        };
        const bool catchOk = catchButton != nullptr && catchButton->isVisible()
                             && saysState(false) && saysState(true);
        record("Audit32 7.3 the follow button says what it does and whether it is on", catchOk);
        view.setSize(1024, 680);
    }

    // UI34 B.3, revised in Phase 1.3: Snap stays a labelled toolbar menu and keeps the whole
    //    label plus its chevron at both window sizes. Drag mode moved to the Edit menu.
    {
        const int widths[] { 1440, 1024 };
        const DragModePolicy dragModes[] {
            DragModePolicy::overlap, DragModePolicy::noOverlap, DragModePolicy::xFade,
            DragModePolicy::shuffleLeft, DragModePolicy::shuffleRight
        };
        const SnapDivision snapDivisions[] {
            SnapDivision::smart, SnapDivision::bar, SnapDivision::beat, SnapDivision::eighth,
            SnapDivision::sixteenth, SnapDivision::thirtySecond, SnapDivision::eighthTriplet,
            SnapDivision::sixteenthTriplet, SnapDivision::ticks, SnapDivision::off
        };

        bool labelsOk = true;
        bool sizesOk = true;
        bool dragModelOk = true;

        for (const int width : widths) {
            ArrangeCraftFixture fixture(session.getEngine());
            NormaLookAndFeel laf;
            ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
            view.setSize(width, 680);
            view.resized();

            const auto labelFont = laf.makeFont(norma::core::text::label);
            auto checkSnap = [&](const juce::String& label) {
                auto* button = findTextButton(view, label);
                auto* menu = dynamic_cast<MenuComboButton*>(button);
                labelsOk = labelsOk && label.startsWith("Snap: ");
                sizesOk = sizesOk && menu != nullptr
                          && menu->getWidth() >= MenuComboButton::widthFor(laf, label)
                          && menu->getHeight() >= static_cast<int>(norma::core::space::s24)
                          && text_fit::widthOf(labelFont, label)
                                 <= static_cast<float>(menu->getWidth())
                                        - 2.0f * std::round(norma::core::space::s6)
                                        - std::round(norma::core::space::s16);
            };

            for (const auto mode : dragModes) {
                view.setDragModePolicy(mode);
                dragModelOk = dragModelOk && view.getDragModeButtonLabelForTest().startsWith("Drag: ");
            }

            for (const auto division : snapDivisions) {
                view.setSnapDivision(division);
                checkSnap(view.getSnapButtonLabelForTest());
            }
        }

        record("UI34 B.3 Snap and Drag modes still name their setting", labelsOk && dragModelOk);
        record("UI34 B.3 the Snap menu fits its full label and chevron", sizesOk);
    }

    // UI34 C.1: the header is two token rows, the volume fader is the second row, and a
    // track shorter than two rows hides it.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
        view.setSize(1024, 680);
        view.resized();

        const int ctrlSm = static_cast<int>(std::lround(norma::core::size::controlSm));
        const int twoRows = static_cast<int>(std::lround(norma::core::size::controlSm * 2.0
                                                         + norma::core::space::s2
                                                         + norma::core::space::s8));
        record("UI34 C.1 default track height fits two header rows",
               view.getTrackRowHeightForTest() == twoRows);

        const auto fader = view.getTrackHeaderFaderBoundsForTest(0);
        record("UI34 C.1 the volume fader is the second header row",
               !fader.isEmpty()
                   && fader.getHeight() == ctrlSm
                   && fader.getY() >= ctrlSm);

        view.setTrackRowHeightForTest(ctrlSm + static_cast<int>(std::lround(norma::core::space::s8)));
        view.resized();
        record("UI34 C.1 a one-row track hides the volume fader",
               !view.isTrackHeaderFaderVisibleForTest(0));
    }

    // UI34 C.5: with Global Tracks visible, the tempo and signature lanes start below the
    // Tracks toolbar instead of being painted behind it.
    {
        ArrangeCraftFixture fixture(session.getEngine());
        MarkerController::setGlobalTracksVisible(fixture.get(), true);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(fixture.get(), fixture.getController(), laf);
        view.setSize(1440, 800);
        view.refreshFromEdit();
        view.resized();

        const auto toolbar = view.getHeaderToolbarBoundsForTest();
        const auto tempo = view.getTempoLaneBoundsForTest();
        const auto signature = view.getSignatureLaneBoundsForTest();

        record("UI34 C.5 global lanes start below the Tracks toolbar",
               !toolbar.isEmpty() && !tempo.isEmpty() && !signature.isEmpty()
                   && tempo.getY() >= toolbar.getBottom()
                   && signature.getY() >= tempo.getBottom());

        // A change is there once its value is typed. What isn't a value adds nothing, and says so.
        TempoMapController map(fixture.get());
        juce::String notice;
        view.onNotice = [&notice](const juce::String& text) { notice = text; };
        const auto at = [&](double beat) { fixture.get().getTransport().setPosition(fixture.get().tempoSequence.toTime(te::BeatPosition::fromBeats(beat))); };
        const auto field = [&view]() -> juce::TextEditor* {
            for (auto* child : view.getChildren())
                if (auto* editor = dynamic_cast<juce::TextEditor*>(child))
                    return editor;
            return nullptr;
        };
        const auto counts = [&map] { return juce::String(static_cast<int>(map.getTempoPoints().size())) + "+" + juce::String(static_cast<int>(map.getSignaturePoints().size())); };
        const auto answer = [&](const juce::String& text, bool escape = false) {
            auto* editor = field();
            if (editor == nullptr)
                return;
            editor->setText(text, false);
            const auto pressed = escape ? editor->onEscapeKey : editor->onReturnKey; // the field goes with its key
            pressed();
        };

        at(8.0);
        view.addSignatureChangeAtPlayhead();
        const bool opened = field() != nullptr && field()->getText() == "4/4" && counts() == "1+1";
        answer("96");
        record("A time signature that isn't one adds nothing, and says what to type (" + counts() + "; " + notice + ")",
               opened && counts() == "1+1" && notice == "Type a time signature such as 3/4.");
        view.addSignatureChangeAtPlayhead();
        answer("3/4", true);
        const bool escaped = counts() == "1+1";
        view.addSignatureChangeAtPlayhead();
        answer("3/4");
        at(20.0);
        view.addTempoChangeAtPlayhead();
        answer("96,5");
        const auto tempos = map.getTempoPoints();
        record("Escape takes nothing with it, and a typed value is there in one step (" + counts() + ")",
               escaped && counts() == "2+2" && std::abs(tempos.back().bpm - 96.5) < 0.01);
        fixture.get().getUndoManager().undo();
        const auto afterOne = counts();
        fixture.get().getUndoManager().undo();
        record("Each is one Undo (" + afterOne + ", then " + counts() + ")", afterOne == "1+2" && counts() == "1+1");
        view.onNotice = nullptr;
    }

    return failures;
}

} // namespace kantus::tests
