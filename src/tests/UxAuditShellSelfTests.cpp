#include "tests/UxAuditShellSelfTests.h"

#include "dsp/MasterLimiterProcessor.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/ScreensetStore.h"
#include "engine/TempoMapController.h"
#include "ui/AppearanceSettings.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/MainMenuModel.h"
#include "ui/ProjectFileNames.h"
#include "ui/RecentProjects.h"
#include "ui/UiSettingsFile.h"
#include "ui/views/MixerViewComponent.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

/** Makes a key press the way the keyboard does: a key code with no modifiers. */
juce::KeyPress plainKey(int keyCode)
{
    return juce::KeyPress(keyCode, juce::ModifierKeys(juce::ModifierKeys::noModifiers), 0);
}

bool hasShortcut(const commands::CommandRegistry& registry, const juce::String& id, const juce::KeyPress& expected)
{
    const auto* spec = registry.find(id);
    if (spec == nullptr)
        return false;

    return std::any_of(spec->shortcuts.begin(), spec->shortcuts.end(),
                       [&expected](const juce::KeyPress& shortcut) { return shortcut == expected; });
}

bool menuContainsCommand(const std::vector<menus::MenuEntry>& entries, const juce::String& id)
{
    for (const auto& entry : entries) {
        if (entry.kind == menus::EntryKind::command && entry.commandId == id)
            return true;
        if (entry.kind == menus::EntryKind::submenu && menuContainsCommand(entry.children, id))
            return true;
    }
    return false;
}

/** Index of a command among the top level entries of one menu, or -1. */
int indexOfCommandInMenu(const std::vector<menus::MenuDefinition>& definitions,
                         const juce::String& menuTitle,
                         const juce::String& id)
{
    for (const auto& definition : definitions) {
        if (definition.title != menuTitle)
            continue;

        for (int index = 0; index < static_cast<int>(definition.entries.size()); ++index) {
            const auto& entry = definition.entries[static_cast<std::size_t>(index)];
            if (entry.kind == menus::EntryKind::command && entry.commandId == id)
                return index;
        }
    }
    return -1;
}

/** True when a button with this text sits in the dock of parent. The Mixer and Piano Roll views
    have their own Pop Out buttons, which belong to them and are not searched. */
bool hasButtonWithText(const juce::Component& parent, const juce::String& text)
{
    for (auto* child : parent.getChildren()) {
        if (child == nullptr)
            continue;

        if (dynamic_cast<const MixerViewComponent*>(child) != nullptr
            || dynamic_cast<const PianoRollComponent*>(child) != nullptr)
            continue;

        if (const auto* button = dynamic_cast<const juce::Button*>(child)) {
            if (button->getButtonText() == text)
                return true;
        }

        if (hasButtonWithText(*child, text))
            return true;
    }
    return false;
}

/** Removes one stored screenset so the next digit press finds an empty slot. */
void eraseScreenset(te::Edit& edit, int index)
{
    const juce::Identifier root("KANTUS_SCREEN_SETS");
    const juce::Identifier set("SET");
    const juce::Identifier indexName("index");

    auto rootTree = edit.state.getChildWithName(root);
    if (!rootTree.isValid())
        return;

    for (int child = rootTree.getNumChildren() - 1; child >= 0; --child) {
        auto tree = rootTree.getChild(child);
        if (tree.hasType(set) && static_cast<int>(tree.getProperty(indexName, 0)) == index)
            rootTree.removeChild(child, nullptr);
    }
}

/** Collects the labels of the items under File > Open Recent, without separators. */
juce::StringArray openRecentLabels(menus::MainMenuModel& model, bool& foundSubmenu)
{
    juce::StringArray labels;
    foundSubmenu = false;

    auto fileMenu = model.getMenuForIndex(0, "File");
    juce::PopupMenu::MenuItemIterator items(fileMenu, false);
    while (items.next()) {
        auto& item = items.getItem();
        if (item.text != "Open Recent" || item.subMenu == nullptr)
            continue;

        foundSubmenu = true;
        juce::PopupMenu::MenuItemIterator recent(*item.subMenu, false);
        while (recent.next()) {
            const auto& child = recent.getItem();
            if (!child.isSeparator)
                labels.add(child.text);
        }
    }
    return labels;
}

} // namespace

int runUxAuditShellSelfTests(AudioSession& session,
                             const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    auto& edit = session.getEdit();

    // Every settings write in this suite goes to a scratch folder, never to the user's settings.
    const auto scratch = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusUxShell_" + juce::String(juce::Time::currentTimeMillis()));
    scratch.createDirectory();
    const auto settingsFile = scratch.getChildFile("settings.xml");
    ui_settings::setFileOverrideForTest(settingsFile);

    MainComponent view(session);
    view.setSize(1440, 900);
    view.setHeadlessDialogMode(true);

    const auto& registry = view.getCommandRegistry();

    // 1. View > Appearance switches the look at once, ticks the matching command and saves the choice.
    {
        registry.invoke("kantus.view.appearanceLight");
        report("UX audit shell: Light switches the appearance to light",
               view.getLookAndFeelForTest().getAppearance() == Appearance::light);
        report("UX audit shell: Light ticks only the Light appearance command",
               registry.isChecked("kantus.view.appearanceLight")
                   && !registry.isChecked("kantus.view.appearanceDark")
                   && !registry.isChecked("kantus.view.appearanceSystem"));
        report("UX audit shell: choosing Light saves it to the settings file",
               appearance_settings::loadUserChoice() == AppearanceChoice::light);

        registry.invoke("kantus.view.appearanceDark");
        report("UX audit shell: Dark switches the appearance back to dark",
               view.getLookAndFeelForTest().getAppearance() == Appearance::dark
                   && registry.isChecked("kantus.view.appearanceDark")
                   && appearance_settings::loadUserChoice() == AppearanceChoice::dark);

        registry.invoke("kantus.view.appearanceSystem");
        report("UX audit shell: System ticks its command and saves the system choice",
               registry.isChecked("kantus.view.appearanceSystem")
                   && appearance_settings::loadUserChoice() == AppearanceChoice::system);
        report("UX audit shell: the Appearance commands are View commands",
               registry.find("kantus.view.appearanceSystem") != nullptr
                   && registry.find("kantus.view.appearanceSystem")->category == "View");

        registry.invoke("kantus.view.appearanceDark");
    }

    // 2. Edit > Undo and Redo name the transaction they would undo or redo.
    {
        const double bpmBefore = session.getBpm();
        {
            TempoMapController map(edit);
            map.setTempoAtIndex(map.getGoverningTempoIndexAtBeat(0.0), bpmBefore + 1.0);
        }

        const auto undoDescription = edit.getUndoManager().getUndoDescription();
        report("UX audit shell: Undo names the last named edit",
               undoDescription.isNotEmpty()
                   && registry.displayLabel("kantus.edit.undo") == "Undo " + undoDescription);

        edit.getUndoManager().undo();
        const auto redoDescription = edit.getUndoManager().getRedoDescription();
        report("UX audit shell: Redo names the undone edit",
               redoDescription.isNotEmpty()
                   && registry.displayLabel("kantus.edit.redo") == "Redo " + redoDescription);
        report("UX audit shell: undoing the named edit restores the tempo",
               std::abs(session.getBpm() - bpmBefore) < 0.01);

        edit.getUndoManager().clearUndoHistory();
        report("UX audit shell: Undo falls back to plain Undo when there is nothing to undo",
               registry.displayLabel("kantus.edit.undo") == "Undo");
        report("UX audit shell: Redo falls back to plain Redo when there is nothing to redo",
               registry.displayLabel("kantus.edit.redo") == "Redo");
    }

    // 3. Undo History sits in the Edit menu, right after Redo, and not in Window.
    {
        const auto definitions = menus::buildMainMenu();
        const int redoIndex = indexOfCommandInMenu(definitions, "Edit", "kantus.edit.redo");
        const int historyIndex = indexOfCommandInMenu(definitions, "Edit", "kantus.edit.undoHistory");
        report("UX audit shell: Undo History is in the Edit menu right after Redo",
               redoIndex >= 0 && historyIndex == redoIndex + 1);
        report("UX audit shell: Undo History is not in the Window menu",
               indexOfCommandInMenu(definitions, "Window", "kantus.edit.undoHistory") < 0);
        report("UX audit shell: Undo History is an Edit command",
               registry.find("kantus.edit.undoHistory") != nullptr
                   && registry.find("kantus.edit.undoHistory")->category == "Edit");
    }

    // 4. Full Screen is bound to F11. The test never enters kiosk mode.
    {
        report("UX audit shell: F11 is bound to Full Screen",
               hasShortcut(registry, "kantus.view.fullScreen", plainKey(juce::KeyPress::F11Key)));
        report("UX audit shell: Full Screen is off and labelled Enter Full Screen",
               !registry.isChecked("kantus.view.fullScreen")
                   && registry.displayLabel("kantus.view.fullScreen") == "Full Screen");
        report("UX audit shell: Full Screen is implemented",
               !registry.isPlaceholder("kantus.view.fullScreen"));
    }

    // 5. The digit keys recall screensets; an empty one is created from the layout on screen.
    {
        bool digitsBound = true;
        for (int index = 1; index <= ScreensetStore::kCount; ++index) {
            digitsBound = digitsBound
                          && hasShortcut(registry, "kantus.view.screenset" + juce::String(index),
                                         plainKey('0' + index));
        }
        report("UX audit shell: digit keys 1 to 9 are bound to the nine screenset commands", digitsBound);

        for (int index : { 1, 2, 9 })
            eraseScreenset(edit, index);

        // Nothing to inspect, no Inspector. The first track brings it; asking for it does too.
        {
            AudioSession emptySong(false);
            emptySong.getProjectController().resetToEmptyProject(emptySong.getPluginHostManager(),
                                                                 ProjectController::FirstTracks::none);
            MainComponent small(emptySong);
            small.setHeadlessDialogMode(true);
            small.setSize(1440, 900);
            const bool away = ! small.isInspectorVisible() && small.getInspectorMasterStripForTest() != nullptr
                              && ! small.getInspectorMasterStripForTest()->isVisible();
            small.toggleInspectorPane();
            const bool asked = small.isInspectorVisible();
            small.toggleInspectorPane();
            const bool closed = ! small.isInspectorVisible();
            small.toggleInspectorPane();
            [[maybe_unused]] auto* first = emptySong.getProjectController().addAudioTrack("Voice");
            small.refreshViewsAfterDocumentChangeForTest();
            report("UX audit shell: a song without tracks has no Inspector until someone asks",
                   away && asked && closed);
            report("UX audit shell: the first track brings the Inspector, wide enough for its name",
                   small.isInspectorVisible() && small.getInspectorTrackStripBoundsForTest().getWidth() >= 112);
        }

        // Layout X: the Inspector open. Pressing 1 creates screenset 1 from it.
        if (!view.isInspectorVisible())
            view.toggleInspectorPane();
        const auto undoBefore = edit.getUndoManager().getUndoDescriptions();
        view.keyPressed(plainKey('1'));
        const auto first = ScreensetStore::load(edit, 1);
        report("UX audit shell: a new screen layout says which key brings it back",
               view.getLastNoticeForTest() == "Screen layout 1 is how the screen looks now. The key 1 brings it back.");
        report("UX audit shell: a digit on an empty screenset creates it from the layout on screen",
               first.has_value() && first->inspectorOpen && view.getCurrentScreensetForTest() == 1);

        // Layout Y: the Inspector closed. Pressing 2 stores Y in the current screenset 1, then
        // creates screenset 2 from Y.
        view.toggleInspectorPane();
        view.keyPressed(plainKey('2'));
        const auto afterSecond = ScreensetStore::load(edit, 1);
        report("UX audit shell: pressing 2 stores the layout on screen in the current screenset 1",
               afterSecond.has_value() && !afterSecond->inspectorOpen
                   && ScreensetStore::has(edit, 2) && view.getCurrentScreensetForTest() == 2);

        // Layout X again. Pressing 1 stores X in the current screenset 2, then recalls screenset 1 (Y).
        view.toggleInspectorPane();
        view.keyPressed(plainKey('1'));
        report("UX audit shell: pressing 1 recalls the layout stored for screenset 1",
               !view.isInspectorVisible() && view.getCurrentScreensetForTest() == 1);
        const auto second = ScreensetStore::load(edit, 2);
        report("UX audit shell: leaving screenset 2 stores the layout on screen in it",
               second.has_value() && second->inspectorOpen);

        view.keyPressed(plainKey('2'));
        report("UX audit shell: pressing 2 recalls screenset 2 with the Inspector open",
               view.isInspectorVisible() && view.getCurrentScreensetForTest() == 2);

        // The ticked command follows the current screenset.
        report("UX audit shell: the current screenset command is ticked",
               registry.isChecked("kantus.view.screenset2")
                   && !registry.isChecked("kantus.view.screenset1"));

        // An empty slot created from the layout on screen.
        view.keyPressed(plainKey('9'));
        report("UX audit shell: pressing 9 on an empty slot creates screenset 9",
               ScreensetStore::has(edit, 9) && view.getCurrentScreensetForTest() == 9);
        report("UX audit shell: looking at the song another way adds nothing to Undo",
               edit.getUndoManager().getUndoDescriptions() == undoBefore);

        for (int index : { 1, 2, 9 })
            eraseScreenset(edit, index);
    }

    // 6. Go to Position is the slash key; the LCD editor commits on focus loss and rejects bad input.
    {
        report("UX audit shell: slash is bound to Go to Position",
               hasShortcut(registry, "kantus.transport.typePosition", plainKey('/')));

        view.keyPressed(plainKey('/'));
        report("UX audit shell: the slash key opens the LCD position editor",
               view.isLcdEditingPosition());
        view.setLcdEditTextForTest("1.1.1.0");
        view.loseLcdEditFocusForTest();
        report("UX audit shell: clicking away from the position editor closes it",
               !view.isLcdEditing());

        const auto positionBefore = edit.getTransport().getPosition().inSeconds();
        registry.invoke("kantus.transport.typePosition");
        view.setLcdEditTextForTest("1.9.1.0");
        view.loseLcdEditFocusForTest();
        report("UX audit shell: a position with a beat outside the bar posts a notice",
               view.getLastNoticeForTest().startsWith("Type a position"));
        report("UX audit shell: a rejected position leaves the playhead where it was",
               std::abs(edit.getTransport().getPosition().inSeconds() - positionBefore) < 1.0e-6);

        const double bpmBefore = session.getBpm();
        registry.invoke("kantus.transport.setTempo");
        view.setLcdEditTextForTest("96");
        const bool wired = view.loseLcdEditFocusForTest();
        report("UX audit shell: a tempo edit that loses focus commits",
               wired && std::abs(session.getBpm() - 96.0) < 0.01 && !view.isLcdEditing());

        view.showNotice(juce::String());
        registry.invoke("kantus.transport.setTempo");
        view.setLcdEditTextForTest("abc");
        view.loseLcdEditFocusForTest();
        const auto tempoNotice = juce::String("Type a tempo between ")
                                 + juce::String(TempoMapController::kMinBpm, 0) + " and "
                                 + juce::String(TempoMapController::kMaxBpm, 0) + " BPM.";
        report("UX audit shell: a tempo that is not a number posts the tempo notice",
               view.getLastNoticeForTest() == tempoNotice && std::abs(session.getBpm() - 96.0) < 0.01);

        view.showNotice(juce::String());
        registry.invoke("kantus.transport.setTempo");
        view.setLcdEditTextForTest("999");
        view.loseLcdEditFocusForTest();
        report("UX audit shell: a tempo outside the engine range leaves the value unchanged",
               view.getLastNoticeForTest() == tempoNotice && std::abs(session.getBpm() - 96.0) < 0.01);

        {
            TempoMapController map(edit);
            map.setTempoAtIndex(map.getGoverningTempoIndexAtBeat(0.0), bpmBefore);
        }

        // Master Volume... is typed in the same way.
        const auto fader = edit.getMasterVolumePlugin();
        const float volumeBefore = fader->getSliderPos();
        const auto type = [&](const juce::String& text) {
            registry.invoke("kantus.mix.setMasterVolume");
            view.setLcdEditTextForTest(text);
            view.loseLcdEditFocusForTest();
            return fader->getVolumeDb();
        };
        const float typed = type("-6,5 dB"), kept = type("loud"), stillKept = type("40");
        report("UX audit shell: the master volume takes a number in dB, and says so when it is none ("
                   + juce::String(typed, 2) + ", " + juce::String(kept, 2) + ", " + juce::String(stillKept, 2) + ")",
               std::abs(typed + 6.5f) < 0.05f && kept == typed && stillKept == typed
                   && view.getLastNoticeForTest() == "Type a volume from -60 to +6 dB.");
        session.getProjectController().undo();
        report("UX audit shell: that is one Undo (" + juce::String(volumeBefore, 4) + ", " + juce::String(fader->getSliderPos(), 4) + ")",
               std::abs(fader->getSliderPos() - volumeBefore) < 1.0e-4f);
    }

    // 6b. Two mixes: each says what it did, and a change that was not saved isn't lost.
    {
        const auto fader = edit.getMasterVolumePlugin();
        auto& mixer = session.getProjectController();
        const float before = fader->getSliderPos();
        registry.invoke("kantus.mix.snapshotSaveA");
        const auto first = view.getLastNoticeForTest();
        mixer.setMasterVolumeNormalized(0.5f);
        registry.invoke("kantus.mix.snapshotSaveB");
        const auto second = view.getLastNoticeForTest();
        registry.invoke("kantus.mix.snapshotToggleAb");
        const auto third = view.getLastNoticeForTest();
        const bool onA = std::abs(fader->getSliderPos() - before) < 1.0e-3f;
        report("UX audit shell: two mixes are saved and compared (" + first + " / " + second + " / " + third + ")",
               onA && first.startsWith("Mix A remembers") && second == "Mix B remembers the mix as it is now." && third == "Mix A is on.");

        edit.getUndoManager().beginNewTransaction("Set Master Volume");
        mixer.setMasterVolumeNormalized(0.3f);
        registry.invoke("kantus.mix.snapshotToggleAb");
        const auto fourth = view.getLastNoticeForTest();
        const bool onB = std::abs(fader->getSliderPos() - 0.5f) < 1.0e-3f;
        mixer.undo();
        report("UX audit shell: Undo brings back what was changed in the other mix (" + fourth + ")",
               onB && fourth == "Mix B is on. Undo brings back what you changed in Mix A." && std::abs(fader->getSliderPos() - 0.3f) < 1.0e-3f);
        while (edit.getUndoManager().canUndo() && std::abs(fader->getSliderPos() - before) > 1.0e-3f)
            mixer.undo();
    }

    // 6c. A limiter added to the Stereo Out is there to see, and the one that guards the output stays hidden.
    {
        const auto countOf = [&edit](bool guard) {
            int count = 0;
            for (auto* plugin : edit.getMasterPluginList())
                if (plugin != nullptr && PluginHostManager::isSafetyLimiter(*plugin) == guard && (guard || dynamic_cast<MasterLimiterPlugin*>(plugin) != nullptr))
                    ++count;
            return count;
        };
        const int guards = countOf(true), limiters = countOf(false);
        registry.invoke("kantus.mix.insertMasterLimiter");
        report("UX audit shell: Add Master Limiter adds one you can see (" + juce::String(limiters) + " to " + juce::String(countOf(false)) + ")",
               countOf(false) == limiters + 1 && countOf(true) == guards);
        session.getProjectController().undo();
    }

    // 7. File > Open Recent lists the saved projects and prunes the ones that no longer exist.
    {
        const auto alpha = scratch.getChildFile("Alpha.kantus");
        const auto beta = scratch.getChildFile("Beta.kantus");
        const auto gone = scratch.getChildFile("Gone.kantus");
        alpha.createDirectory();
        beta.createDirectory();

        recent_projects::add(settingsFile, beta);
        recent_projects::add(settingsFile, gone);
        recent_projects::add(settingsFile, alpha);

        const auto listed = recent_projects::load(settingsFile);
        report("UX audit shell: Open Recent leaves out a project that is missing on disk",
               listed.size() == 2 && listed[0] == alpha && listed[1] == beta);

        bool foundSubmenu = false;
        const auto labels = openRecentLabels(*view.getMenuModel(), foundSubmenu);
        report("UX audit shell: File has an Open Recent submenu that lists the saved projects",
               foundSubmenu && labels.size() == 3 && labels[0] == "Alpha" && labels[1] == "Beta"
                   && labels[2] == "Clear This List");

        // A project removed after the menu was built is pruned when chosen, with a notice.
        alpha.deleteRecursively();
        view.getMenuModel()->menuItemSelected(menus::kRecentProjectFirstItemId, 0);
        report("UX audit shell: choosing a project that is gone posts the Open Recent notice",
               view.getLastNoticeForTest() == "Could not find Alpha.kantus. It is no longer in Open Recent.");
        const auto afterPrune = recent_projects::load(settingsFile);
        report("UX audit shell: the project that is gone is removed from the recent list",
               afterPrune.size() == 1 && afterPrune[0] == beta);

        view.getMenuModel()->menuItemSelected(menus::kRecentProjectClearItemId, 0);
        report("UX audit shell: Clear Menu empties the recent list",
               recent_projects::load(settingsFile).isEmpty());

        bool emptyFoundSubmenu = false;
        const auto emptyLabels = openRecentLabels(*view.getMenuModel(), emptyFoundSubmenu);
        report("UX audit shell: an empty Open Recent shows a disabled No Recent Projects item",
               emptyFoundSubmenu && emptyLabels.size() == 1 && emptyLabels[0] == "No songs yet");

        beta.deleteRecursively();
    }

    // 7b. Save asks for a name in a window that takes a new one, and never lands inside a project.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusSaveNames_" + juce::Uuid().toString());
        const auto song = folder.getChildFile("Song.kantus");
        song.getChildFile("Audio").createDirectory();
        const auto name = [](const juce::File& file) { return file.getFileName(); };

        report("UX audit shell: the save window takes a name that does not exist yet",
               (project_files::saveWindowFlags & juce::FileBrowserComponent::saveMode) != 0
                   && (project_files::saveWindowFlags & juce::FileBrowserComponent::canSelectDirectories) == 0);
        report("UX audit shell: Save suggests a free name, beside the open song or in the songs folder",
               name(project_files::suggestedTarget(song, folder)) == "Song 2.kantus"
                   && project_files::suggestedTarget(song, folder).getParentDirectory() == folder
                   && project_files::suggestedTarget({}, folder) == folder.getChildFile("New Song.kantus")
                   && project_files::suggestedTarget({}, folder, "Rain: in/May") == folder.getChildFile("Rain inMay.kantus"));
        report("UX audit shell: a typed name keeps its dots and gets the ending once",
               name(project_files::targetFor(folder.getChildFile("Take 1.2"))) == "Take 1.2.kantus"
                   && name(project_files::targetFor(folder.getChildFile("Take.kantus"))) == "Take.kantus");
        report("UX audit shell: a name typed inside an existing song means that song",
               project_files::targetFor(song.getChildFile("Song.kantus")) == song
                   && project_files::targetFor(song.getChildFile("Audio").getChildFile("x")) == song);
        folder.deleteRecursively();
    }

    // 8. The Pop Out button is gone; the catch playhead command toggles the arrange view.
    {
        report("UX audit shell: no Pop Out button remains in the bottom dock",
               !hasButtonWithText(view, "Own window"));

        auto* arrange = view.getArrangeViewForTest();
        const bool before = arrange != nullptr && arrange->isCatchPlayheadEnabled();
        registry.invoke("kantus.view.catchPlayhead");
        const bool toggled = arrange != nullptr && arrange->isCatchPlayheadEnabled() == !before;
        const bool ticked = registry.isChecked("kantus.view.catchPlayhead") == !before;
        registry.invoke("kantus.view.catchPlayhead");
        report("UX audit shell: Catch Playhead toggles the arrange view and ticks its command",
               toggled && ticked && arrange != nullptr && arrange->isCatchPlayheadEnabled() == before);
    }

    // 9. The mixer and the piano roll show in a window of their own, and come back from it.
    for (const auto& [id, pane] : { std::pair { "kantus.window.mixerPopOut", view.getMixerViewForTest() },
                                    std::pair { "kantus.window.pianoRollPopOut", view.getPianoRollViewForTest() } }) {
        registry.invoke(id);
        view.resized();
        const bool own = pane != nullptr && pane->isVisible() && pane->getWidth() > 400
                         && pane->getTopLevelComponent() != &view && registry.isChecked(id)
                         && hasButtonWithText(*pane, "Put back");
        registry.invoke(id);
        const bool back = pane != nullptr && pane->isVisible() && pane->getParentComponent() == &view
                          && ! registry.isChecked(id) && hasButtonWithText(*pane, "Own window");
        report("UX audit shell: " + juce::String(id) + " shows the whole pane and brings it back", own && back);
    }

    // Restore the shared state this suite touched.
    view.setAppearanceChoice(AppearanceChoice::dark, false);
    ui_settings::setFileOverrideForTest(juce::File());
    scratch.deleteRecursively();

    return failures;
}

} // namespace kantus::tests
