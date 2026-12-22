#include "tests/UxAuditDialogsSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "ui/BounceDialog.h"
#include "ui/ChordEditorWindow.h"
#include "ui/CommandSearchList.h"
#include "ui/CommandRegistry.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/NotesPaneComponent.h"
#include "ui/UiSettingsFile.h"
#include "ui/UndoHistoryWindow.h"

#include <cmath>
#include <memory>

namespace kantus::tests {
namespace {

namespace te = tracktion;

bool nearBeat(double a, double b) noexcept
{
    return std::abs(a - b) <= 1.0e-3;
}

juce::TextButton* findTextButton(juce::Component& parent, const juce::String& text)
{
    for (auto* child : parent.getChildren())
        if (auto* button = dynamic_cast<juce::TextButton*>(child))
            if (button->getButtonText() == text)
                return button;

    return nullptr;
}

} // namespace

int runUxAuditDialogsSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    const auto report = [&](const juce::String& name, bool passed) {
        check(name, passed);
        if (! passed)
            ++failures;
    };

    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusUxAuditDialogs_"
                                           + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    // 1. A disabled command stays listed, and choosing it keeps the palette open with a status line.
    {
        commands::CommandRegistry registry;
        bool ran = false;
        commands::CommandSpec disabled;
        disabled.id = "kantus.test.uxAuditDisabledProbe";
        disabled.label = "Zqxv Audit Probe Disabled";
        disabled.category = "Test";
        disabled.isEnabled = [] { return false; };
        disabled.execute = [&ran] { ran = true; };
        registry.add(disabled);

        NormaLookAndFeel laf;
        CommandSearchList palette(session, registry, laf);
        palette.setSize(560, 420);
        palette.open({});
        palette.setQuery("Zqxv Audit Probe");

        const auto* selected = palette.getSelectedItem();
        const bool onTop = selected != nullptr && selected->id == disabled.id;
        palette.activateSelected();

        const bool stillOpen = palette.isOpen();
        const bool statusSet = palette.getStatusText()
                               == "This does not work right now.";
        palette.close();

        report("UX audit dialogs: palette keeps open and shows status for a disabled command",
               onTop && stillOpen && statusSet && ! ran);
    }

    // 2. The selection stays inside the painted rows after moving past the bottom edge.
    {
        commands::CommandRegistry registry;

        for (int i = 1; i <= 24; ++i) {
            commands::CommandSpec spec;
            spec.id = "kantus.test.uxAuditScroll." + juce::String(i);
            spec.label = "UX Audit Scroll " + juce::String(i);
            spec.category = "Test";
            spec.execute = [] {};
            registry.add(spec);
        }

        NormaLookAndFeel laf;
        CommandSearchList palette(session, registry, laf);
        palette.setSize(560, 420);
        palette.open({});
        palette.setQuery("UX Audit Scroll");

        const int visibleRows = palette.getVisibleRowCount();
        const bool enoughRows = visibleRows > 0
                                && static_cast<int>(palette.filteredItems().size()) > visibleRows + 3;
        palette.moveSelection(visibleRows + 3);

        const int selectedRow = palette.getSelectedIndex();
        const int firstRow = palette.getFirstVisibleRow();
        const bool painted = selectedRow >= firstRow && selectedRow < firstRow + visibleRows;
        palette.close();

        report("UX audit dialogs: palette selection stays in the painted rows",
               enoughRows && painted);
    }

    // 2b. Without words the list has what ran last, then only what can run now. With words, what
    //     can run comes before what can't.
    {
        const auto settingsBefore = ui_settings::file();
        ui_settings::setFileOverrideForTest(tempDir.getChildFile("list-settings.xml"));

        commands::CommandRegistry registry;
        const auto add = [&registry](const juce::String& id, const juce::String& label, bool enabled) {
            commands::CommandSpec spec;
            spec.id = id;
            spec.label = label;
            spec.category = "Test";
            spec.isEnabled = [enabled] { return enabled; };
            spec.execute = [] {};
            registry.add(spec);
        };
        add("kantus.test.list.a", "Zqxv First", true);
        add("kantus.test.list.b", "Zqxv Greyed", false);
        add("kantus.test.list.c", "Zqxv Greyed Too", true);
        add("kantus.test.list.d", "Zqxv Last", true);

        NormaLookAndFeel laf;
        CommandSearchList palette(session, registry, laf);
        palette.setSize(560, 420);
        palette.onDone = [&palette] { palette.close(); };

        const auto placeOf = [&palette](const juce::String& id) {
            const auto items = palette.filteredItems();
            for (std::size_t i = 0; i < items.size(); ++i)
                if (items[i].id == id)
                    return static_cast<int>(i);
            return -1;
        };

        palette.open({});
        const bool onlyWhatRuns = placeOf("kantus.test.list.a") >= 0 && placeOf("kantus.test.list.b") < 0;
        palette.setQuery("Zqxv Greyed");
        const bool exactFirst = placeOf("kantus.test.list.b") == 0;
        palette.setQuery("Zqxv Gre");
        const bool runsFirst = placeOf("kantus.test.list.c") >= 0
                               && placeOf("kantus.test.list.c") < placeOf("kantus.test.list.b");
        palette.setQuery("Zqxv Last");
        palette.activateSelected();
        palette.open({});
        const bool lastRunFirst = placeOf("kantus.test.list.d") == 0;
        palette.close();
        ui_settings::setFileOverrideForTest(settingsBefore);

        report("Command list: an empty line shows what ran last and what works now", onlyWhatRuns && lastRunFirst);
        report("Command list: what works comes before what doesn't", exactFirst && runsFirst);
    }

    // 3. Undo History lists a transaction made after the window was created.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        edit->getUndoManager().clearUndoHistory();
        NormaLookAndFeel laf;
        UndoHistoryWindow history(*edit, laf);

        const int before = history.getRowCount();
        auto& undoManager = edit->getUndoManager();
        undoManager.beginNewTransaction("UX Audit Probe Edit");
        edit->state.setProperty("uxAuditProbe", 1, &undoManager);
        // The UndoManager announces changes asynchronously; deliver them as the message loop would.
        undoManager.dispatchPendingMessages();

        const bool listed = history.getRowCount() == before + 1
                            && history.getRowText(before).containsIgnoreCase("UX Audit Probe Edit");

        report("UX audit dialogs: Undo History refreshes after a new transaction", listed);

        // The window's own title bar names it, so the list has no second heading and no frame.
        history.setVisible(true);
        const auto snapshot = history.createComponentSnapshot(history.getLocalBounds());
        const auto ground = NormaLookAndFeel::colour(laf.theme().surface_base);
        report("UX audit dialogs: Undo History repeats no heading and draws no frame",
               ! snapshot.isNull() && snapshot.getPixelAt(0, 0) == ground && snapshot.getPixelAt(2, 2) == ground
                   && snapshot.getPixelAt(snapshot.getWidth() - 1, snapshot.getHeight() - 1) == ground);
    }

    // 4. Notes: Reply posts the composer text once and clears the composer.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        NormaLookAndFeel laf;
        NotesPaneComponent notes(*edit, laf);
        notes.setCommentsFile(tempDir.getChildFile("ux-audit-notes.jsonl"));

        const bool added = notes.addComment("UX audit note");
        notes.setComposerTextForTest("UX audit reply");
        const bool replied = notes.replyFromComposer();

        report("UX audit dialogs: Notes Reply clears the composer",
               added && replied && notes.getComposerText().isEmpty());
    }

    // 5. Bounce: an unreadable or reversed Custom range disables the Bounce button.
    {
        NormaLookAndFeel laf;
        BounceDialog dialog(laf, true, {});

        dialog.setCustomRange("8", "4");
        const bool reversedDisabled = ! dialog.isBounceEnabled() && dialog.isRangeErrorShown();

        dialog.setCustomRange("", "4");
        const bool emptyDisabled = ! dialog.isBounceEnabled() && dialog.isRangeErrorShown();

        dialog.setCustomRange("2", "8");
        const bool validEnabled = dialog.isBounceEnabled() && ! dialog.isRangeErrorShown();

        dialog.setRangeSelection(false);
        const bool wholeSongEnabled = dialog.isBounceEnabled();

        report("UX audit dialogs: Bounce disables an invalid custom range",
               reversedDisabled && emptyDisabled && validEnabled && wholeSongEnabled);

        // Audit32 7.7: Bounce is the primary action in the accent fill with on-fill text,
        // and Cancel keeps the theme's neutral button.
        dialog.setLookAndFeel(&laf);
        dialog.setVisible(true);

        const auto& theme = laf.theme();
        const auto accent = NormaLookAndFeel::colour(theme.accent_fill);
        const auto onFill = NormaLookAndFeel::colour(theme.accent_onFill);
        auto* bounceButton = findTextButton(dialog, "Bounce...");
        auto* cancelButton = findTextButton(dialog, "Cancel");

        const bool colourIds = bounceButton != nullptr && cancelButton != nullptr
                               && bounceButton->findColour(juce::TextButton::buttonColourId) == accent
                               && bounceButton->findColour(juce::TextButton::textColourOffId) == onFill
                               && ! cancelButton->isColourSpecified(juce::TextButton::buttonColourId)
                               && ! cancelButton->isColourSpecified(juce::TextButton::textColourOffId);

        const auto snapshot = dialog.createComponentSnapshot(dialog.getLocalBounds());
        bool paintedAccent = false;

        if (bounceButton != nullptr && ! snapshot.isNull()) {
            const auto bounds = bounceButton->getBounds();
            paintedAccent = ! bounds.isEmpty()
                            && snapshot.getPixelAt(bounds.getX() + 6, bounds.getCentreY()) == accent;
        }

        report("Audit32 7.7 the Bounce button is the accent primary and Cancel stays neutral",
               colourIds && paintedAccent);
    }

    // 6. Chord Editor: Update with a new Start moves the chord and keeps its length.
    {
        NormaLookAndFeel laf;
        ChordEditorWindow window(session, laf);
        auto& edit = session.getEdit();

        const bool added = window.addChord("Am", 37.0, 4.0);

        int row = -1;
        const auto before = ChordController::getChords(edit);

        for (int i = 0; i < static_cast<int>(before.size()); ++i) {
            if (nearBeat(before[static_cast<std::size_t>(i)].startBeat, 37.0)) {
                row = i;
                break;
            }
        }

        const bool selected = row >= 0 && window.selectChordRowForTest(row);
        const auto clipId = row >= 0 ? before[static_cast<std::size_t>(row)].clipId : te::EditItemID();
        const bool updated = selected && window.updateSelectedChord("Dm", 41.0, 4.0);

        bool moved = false;
        bool lengthKept = false;

        for (const auto& chord : ChordController::getChords(edit)) {
            if (chord.clipId == clipId) {
                moved = nearBeat(chord.startBeat, 41.0);
                lengthKept = nearBeat(chord.lengthBeats, 4.0);
            }
        }

        // Moving a chord can reorder the list, so the cleanup looks the chord up by its id.
        const auto remaining = ChordController::getChords(edit);

        for (int i = 0; i < static_cast<int>(remaining.size()); ++i) {
            if (remaining[static_cast<std::size_t>(i)].clipId == clipId) {
                window.selectChordRowForTest(i);
                window.removeChordAt(i);
                break;
            }
        }

        report("UX audit dialogs: Chord Editor Update moves the chord to the new Start",
               added && row >= 0 && updated && moved && lengthKept);
    }

    tempDir.deleteRecursively();
    return failures;
}

} // namespace kantus::tests
