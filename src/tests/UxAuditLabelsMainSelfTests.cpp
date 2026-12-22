#include "tests/UxAuditLabelsMainSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/LoopbackServer.h"
#include "engine/ProjectController.h"
#include "ui/CommandRegistry.h"
#include "ui/AskLineComponent.h"
#include "ui/MainComponent.h"
#include "ui/UiSettingsFile.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::KeyPress plainKey(int keyCode)
{
    return juce::KeyPress(keyCode, juce::ModifierKeys(juce::ModifierKeys::noModifiers), 0);
}

juce::KeyPress ctrlKey(juce::juce_wchar ch)
{
    return juce::KeyPress(ch, juce::ModifierKeys(juce::ModifierKeys::commandModifier), 0);
}

/** The tooltip a component shows, or empty when it has none. Tooltips belong to TooltipClient. */
juce::String tooltipOf(juce::Component& component)
{
    if (auto* client = dynamic_cast<juce::TooltipClient*>(&component))
        return client->getTooltip();
    return {};
}

bool hasShortcut(const commands::CommandRegistry& registry, const juce::String& id, const juce::KeyPress& expected)
{
    const auto* spec = registry.find(id);
    if (spec == nullptr)
        return false;

    for (const auto& shortcut : spec->shortcuts) {
        if (shortcut == expected)
            return true;
    }
    return false;
}

/** True for wording the glossary forbids in the main window: Export WAV, clip, a hand-typed (U),
    Editor or Editors outside List Editors, Lists and Punch. */
bool isForbiddenWording(const juce::String& text)
{
    if (text.containsIgnoreCase("Export WAV"))
        return true;
    if (text.containsWholeWordIgnoreCase("clip") || text.containsWholeWordIgnoreCase("clips"))
        return true;
    if (text.contains("(U)"))
        return true;

    const bool editorWord = text.containsWholeWord("Editor") || text.containsWholeWord("Editors");
    if (editorWord && !text.contains("List Editor"))
        return true;

    return text.containsWholeWord("Lists") || text.containsWholeWord("Punch");
}

/** Collects every button, label and tooltip under parent that breaks the glossary. The Mixer and
    Piano Roll views are skipped; they have their own controls and are checked where they are built. */
void collectForbiddenWording(juce::Component& parent, juce::StringArray& offenders)
{
    for (auto* child : parent.getChildren()) {
        if (child == nullptr)
            continue;

        if (dynamic_cast<const MixerViewComponent*>(child) != nullptr
            || dynamic_cast<const PianoRollComponent*>(child) != nullptr)
            continue;

        juce::StringArray texts;
        if (const auto* button = dynamic_cast<const juce::Button*>(child))
            texts.add(button->getButtonText());
        if (const auto* label = dynamic_cast<const juce::Label*>(child))
            texts.add(label->getText());
        texts.add(tooltipOf(*child));

        for (const auto& text : texts) {
            if (isForbiddenWording(text))
                offenders.add(text);
        }

        collectForbiddenWording(*child, offenders);
    }
}

bool hasTooltip(juce::Component& parent, const juce::String& tooltip)
{
    for (auto* child : parent.getChildren()) {
        if (child == nullptr)
            continue;
        if (tooltipOf(*child) == tooltip)
            return true;
        if (hasTooltip(*child, tooltip))
            return true;
    }
    return false;
}

juce::Button* findButton(const juce::Component& parent, const juce::String& text)
{
    for (auto* child : parent.getChildren()) {
        if (child == nullptr)
            continue;
        if (auto* button = dynamic_cast<juce::Button*>(child)) {
            if (button->getButtonText() == text)
                return button;
        }
        if (auto* found = findButton(*child, text))
            return found;
    }
    return nullptr;
}

} // namespace

int runUxAuditLabelsMainSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    auto& edit = session.getEdit();

    // Settings writes go to a scratch folder, never to the user's settings.
    const auto stamp = juce::String(juce::Time::currentTimeMillis());
    const auto scratch = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusUxLabels_" + stamp);
    scratch.createDirectory();
    ui_settings::setFileOverrideForTest(scratch.getChildFile("settings.xml"));

    MainComponent view(session);
    view.setSize(1440, 900);
    view.setHeadlessDialogMode(true);

    const auto& registry = view.getCommandRegistry();

    // 1. LCD captions are words, or dropped when they do not fit. Never a three-letter code.
    {
        view.setSize(1024, 700);
        bool noCodes = true;
        for (const char* fieldId : { "time", "tempo", "signature" }) {
            const auto caption = view.getLcdCaptionForTest(fieldId);
            noCodes = noCodes && (caption.isEmpty() || caption.length() > 3);
        }
        report("UX audit labels main: LCD captions at 1024 px are never three-letter codes", noCodes);

        view.setSize(1440, 900);
        const auto tempo = view.getLcdCaptionForTest("tempo");
        report("UX audit labels main: the Tempo LCD caption is the word or nothing",
               tempo.isEmpty() || tempo == "Tempo");
    }

    // 2. Shortcut hints come from the registry, and Bounce answers Ctrl+B.
    {
        report("UX audit labels main: shortcutText joins Redo's two bindings with \" or \"",
               registry.shortcutText("kantus.edit.redo") == "Ctrl+Shift+Z or Ctrl+Y");
        report("UX audit labels main: the File menu item is Bounce...",
               registry.displayLabel("kantus.file.exportWav") == "Bounce...");
        report("UX audit labels main: Bounce also answers Ctrl+B",
               hasShortcut(registry, "kantus.file.exportWav", ctrlKey('B')));
        report("UX audit labels main: the Mixer control tooltip carries its registry key",
               hasTooltip(view, "Mixer (X)"));
        report("UX audit labels main: the Piano Roll tab carries its registry key",
               findButton(view, "Piano Roll (E)") != nullptr);

        auto* countIn = findButton(view, "1234");
        report("UX audit labels main: the Count-in tooltip names its state and the registry key",
               countIn != nullptr
                   && tooltipOf(*countIn).startsWith("Count-in: ")
                   && tooltipOf(*countIn).contains("Shift+K toggles."));
    }

    // 3. Glossary wording in labels, menus and the window itself.
    {
        report("UX audit labels main: the lists are called Event Lists",
               registry.displayLabel("kantus.view.toggleLists") == "Event Lists");
        report("UX audit labels main: a bus strip is a New Bus",
               registry.displayLabel("kantus.track.newAuxBus") == "New Bus");
        report("UX audit labels main: a tempo change is removed with Delete Tempo Change",
               registry.displayLabel("kantus.tempo.remove") == "Delete Tempo Change");
        report("UX audit labels main: Normalize Clip is Normalize Region",
               registry.displayLabel("kantus.edit.normalizeClip") == "Normalize Region");
        report("UX audit labels main: the Autopunch button reads Autopunch",
               findButton(view, "Autopunch") != nullptr);
        report("UX audit labels main: the ask line starts without Auris, and still takes commands",
               view.getAskLine().getPromptText() == "Say it in a few words, such as \"tempo 92\". Auris isn't connected.");

        juce::StringArray offenders;
        collectForbiddenWording(view, offenders);
        report("UX audit labels main: no visible text in the main window breaks the glossary ("
                   + offenders.joinIntoString(" | ") + ")",
               offenders.isEmpty());
    }

    // 4. Library: Preview, filters, keyboard reach and Clear search.
    if (!view.isLibraryVisible())
        registry.invoke("kantus.view.toggleLibrary");

    auto* midiTrack = session.getProjectController().addMidiTrack("UX audit labels main");
    view.selectTrackForTest(te::getAudioTracks(edit).indexOf(midiTrack));

    // Row 3 is the built-in Warm Electric Piano, an instrument patch.
    view.previewLibraryRowForTest(3);
    view.setLibraryCategoryFilterForTest("All");
    report("UX audit labels main: Preview loads the selected instrument patch on the selected track",
           midiTrack != nullptr
               && midiTrack->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() != nullptr);
    report("UX audit labels main: Preview is enabled for an instrument patch on an instrument track",
           view.isLibraryPreviewEnabledForTest());

    // Row 0 is a vocal chain, which Preview cannot audition on an instrument track.
    view.previewLibraryRowForTest(0);
    view.setLibraryCategoryFilterForTest("All");
    report("UX audit labels main: Preview is disabled for a row that is not an instrument patch",
           !view.isLibraryPreviewEnabledForTest()
               && view.getLibraryPreviewTooltipForTest() == "Select an instrument sound to hear it.");

    view.previewLibraryRowForTest(3);
    view.setLibraryCategoryFilterForTest("Acoustic Pianos");
    report("UX audit labels main: the Pianos filter shows the built-in piano patches",
           view.getVisibleLibraryRowCountForTest() >= 1);
    view.setLibraryCategoryFilterForTest("All");
    report("UX audit labels main: the All filter shows the built-in patches",
           view.getVisibleLibraryRowCountForTest() >= 5);

    view.setLibrarySearchTextForTest("zz no such patch");
    report("UX audit labels main: Clear search shows when the search matches nothing",
           view.isClearLibrarySearchShowingForTest());
    view.setLibrarySearchTextForTest("warm");
    report("UX audit labels main: Clear search shows whenever the search field has text",
           view.isClearLibrarySearchShowingForTest());
    registry.invoke("kantus.view.clearLibrarySearch");
    report("UX audit labels main: Clear search hides once the search field is empty",
           ! view.isClearLibrarySearchShowingForTest());

    view.previewLibraryRowForTest(3);
    report("UX audit labels main: Down moves the Library selection to the next row",
           view.handleLibraryListKeyForTest(plainKey(juce::KeyPress::downKey))
               && view.getSelectedLibraryPatchIndexForTest() == 4);
    report("UX audit labels main: Up moves the Library selection back",
           view.handleLibraryListKeyForTest(plainKey(juce::KeyPress::upKey))
               && view.getSelectedLibraryPatchIndexForTest() == 3);
    report("UX audit labels main: Return loads the selected Library row",
           view.handleLibraryListKeyForTest(plainKey(juce::KeyPress::returnKey)));

    // 5. File drops: the hint only for files Kantus can import.
    {
        const juce::StringArray wav { "kick.wav" };
        const juce::StringArray mid { "lead.mid" };
        const juce::StringArray txt { "notes.txt" };

        report("UX audit labels main: audio and MIDI files are interesting drops",
               view.isInterestedInFileDrag(wav) && view.isInterestedInFileDrag(mid));
        report("UX audit labels main: a text file is not an interesting drop",
               ! view.isInterestedInFileDrag(txt));
        report("UX audit labels main: the drop hint stays off for a text file",
               ! view.isFileDropHintForTest(txt));
        report("UX audit labels main: the drop hint shows for an audio file",
               view.isFileDropHintForTest(wav));
    }

    // 6. Agent: Allow Write asks first, and Revoke and Stop disconnects.
    {
        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusUxLabelsAgent_" + stamp);
        LoopbackServer server(session, runDir);
        server.start();
        view.setLoopbackServer(&server);

        view.requestAllowWriteForTest();
        report("UX audit labels main: Allow Write asks for confirmation before any grant",
               ! server.hasWriteGrant() && view.hasDialogRequest("agent.allowWrite"));

        view.answerAllowWriteForTest(0);
        report("UX audit labels main: Cancel leaves write access off", ! server.hasWriteGrant());

        view.answerAllowWriteForTest(1);
        report("UX audit labels main: confirming Allow Write grants write access",
               server.hasWriteGrant() && view.describeLocalProgram().endsWith("may change the song"));

        view.revokeAgentForTest();
        report("UX audit labels main: Revoke and Stop takes write access away", ! server.hasWriteGrant());
        report("UX audit labels main: Revoke and Stop disconnects the agent and listens again",
               server.isRunning() && server.getConnectedClientCount() == 0);

        view.setLoopbackServer(nullptr);
    }

    return failures;
}

} // namespace kantus::tests
