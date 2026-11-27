#include "tests/CommandWiringSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/MarkerController.h"
#include "engine/McpToolCatalog.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/TempoMapController.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/MainMenuModel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::KeyPress key(int keyCode, int modifiers = juce::ModifierKeys::noModifiers)
{
    return juce::KeyPress(keyCode, juce::ModifierKeys(modifiers), 0);
}

bool hasShortcut(const commands::CommandSpec& spec, const juce::KeyPress& expected)
{
    return std::any_of(spec.shortcuts.begin(), spec.shortcuts.end(),
                       [&expected](const juce::KeyPress& shortcut) {
                           return shortcut == expected;
                       });
}

int trackCount(te::Edit& edit)
{
    return te::getAudioTracks(edit).size();
}

} // namespace

void runCommandWiringSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    using namespace kantus::commands;

    constexpr int ctrl = juce::ModifierKeys::commandModifier;
    constexpr int ctrlShift = juce::ModifierKeys::commandModifier
                              | juce::ModifierKeys::shiftModifier;

    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& safety = session.getSessionSafety();

    MainComponent view(session);
    view.setSize(1440, 900);
    view.setHeadlessDialogMode(true);

    const auto& registry = view.getCommandRegistry();

    // 1. Every required command id, category and default key.
    struct Expectation {
        const char* id;
        const char* category;
        int keyCode;
        int modifiers;
    };

    const Expectation required[] = {
        { "kantus.file.newProject", "File", 'N', ctrl },
        { "kantus.file.saveAs", "File", 'S', ctrlShift },
        { "kantus.file.quit", "File", 'Q', ctrl },
        { "kantus.edit.undo", "Edit", 'Z', ctrl },
        { "kantus.edit.redo", "Edit", 'Z', ctrlShift },
        { "kantus.edit.splitAtPlayhead", "Edit", 'T', ctrl },
        { "kantus.edit.quantize", "Edit", 'Q', 0 },
        { "kantus.file.exportWav", "File", 'E', ctrlShift },
        { "kantus.tool.menu", "Edit", 'T', 0 },
        { "kantus.track.toggleMute", "Track", 'M', 0 },
        { "kantus.transport.togglePlay", "Transport", juce::KeyPress::spaceKey, 0 },
        { "kantus.transport.toggleRecord", "Record", 'R', 0 },
        { "kantus.transport.toggleCycle", "Record", 'C', 0 },
        { "kantus.transport.toggleMetronome", "Record", 'K', 0 },
        { "kantus.navigate.returnToStart", "Navigate", juce::KeyPress::returnKey, 0 },
        { "kantus.navigate.zoomToSelection", "Navigate", 'Z', 0 },
        { "kantus.view.toggleLibrary", "View", 'Y', 0 },
        { "kantus.view.toggleInspector", "View", 'I', 0 },
        { "kantus.view.toggleMixer", "View", 'X', 0 },
        { "kantus.view.togglePianoRoll", "View", 'E', 0 },
        { "kantus.view.automation", "View", 'A', 0 },
        { "kantus.view.toggleGlobalTracks", "View", 'G', 0 },
        { "kantus.transport.typePosition", "Record", '/', 0 },
        { "kantus.view.fullScreen", "View", juce::KeyPress::F11Key, 0 },
        { "kantus.view.screenset1", "View", '1', 0 },
        { "kantus.view.screenset9", "View", '9', 0 },
        { "kantus.window.mixerPopOut", "Window", '2', ctrl },
        { "kantus.window.pianoRollPopOut", "Window", '4', ctrl },
        { "kantus.window.audioMidiSettings", "Window", ',', ctrl }
    };

    bool idsPresent = true;
    bool keysCorrect = true;
    bool metadataCorrect = true;
    bool commandsBound = true;

    for (const auto& expectation : required) {
        const auto* spec = registry.find(expectation.id);
        if (spec == nullptr) {
            idsPresent = false;
            continue;
        }

        if (!hasShortcut(*spec, key(expectation.keyCode, expectation.modifiers)))
            keysCorrect = false;
        if (spec->category != expectation.category
            || spec->label.isEmpty()
            || spec->description.isEmpty()) {
            metadataCorrect = false;
        }
        if (registry.isPlaceholder(expectation.id))
            commandsBound = false;
    }

    check("Wiring: every required command id exists", idsPresent);
    check("Wiring: every required command has its default key", keysCorrect);
    check("Wiring: every required command has a category, label and description", metadataCorrect);
    check("Wiring: every required command is bound to an implementation", commandsBound);

    // 1b. Phase 1 merge wiring (M1-01): the new engine commands are in the schema and
    // the new UI entries resolve in the registry.
    {
        const char* engineIds[] = { "player.upgradeAll", "library.health",
                                    "plugin.list", "plugin.enable", "plugin.rescan",
                                    "plugin.hide", "plugin.outputs.add",
                                    "plugin.outputs.remove", "plugin.ir.load" };
        bool enginePresent = true;

        for (const auto* id : engineIds) {
            const auto& specs = CommandService::specs();
            enginePresent = enginePresent
                            && std::any_of(specs.begin(), specs.end(),
                                           [id](const auto& spec) { return spec.id == id; });
        }

        check("Wiring: the Phase 1 engine commands are in the command schema", enginePresent);

        const auto& allSpecs = CommandService::specs();
        const auto hideSpec = std::find_if(allSpecs.begin(), allSpecs.end(),
                                           [](const auto& spec) { return spec.id == "plugin.hide"; });
        check("Wiring: plugin.hide is reversible, not a session change",
              hideSpec != allSpecs.end() && hideSpec->safetyClass == "reversible");

        const char* uiIds[] = { "kantus.plugin.manager", "kantus.library.health",
                                "kantus.plugin.addOutputs", "kantus.plugin.removeOutputs",
                                "kantus.plugin.loadImpulse" };
        bool uiPresent = true;
        bool uiBound = true;
        bool uiMetadata = true;

        for (const auto* id : uiIds) {
            const auto* spec = registry.find(id);
            if (spec == nullptr) {
                uiPresent = false;
                continue;
            }

            uiBound = uiBound && !registry.isPlaceholder(id);
            uiMetadata = uiMetadata && !spec->category.isEmpty()
                         && !spec->label.isEmpty() && !spec->description.isEmpty();
        }

        check("Wiring: the Phase 1 UI commands are in the registry and bound",
              uiPresent && uiBound && uiMetadata);
    }

    const bool editAndWindowEnabled = registry.isEnabled("kantus.edit.splitAtPlayhead")
                                      && registry.isEnabled("kantus.file.exportWav")
                                      && registry.isEnabled("kantus.window.mixerPopOut")
                                      && registry.isEnabled("kantus.window.pianoRollPopOut")
                                      && registry.isEnabled("kantus.window.audioMidiSettings");
    check("Wiring: the Edit and Window commands from the brief are enabled", editAndWindowEnabled);

    const auto* redo = registry.find("kantus.edit.redo");
    check("Wiring: redo accepts both Ctrl+Shift+Z and Ctrl+Y",
          redo != nullptr && hasShortcut(*redo, key('Z', ctrlShift)) && hasShortcut(*redo, key('Y', ctrl)));

    // 2. Tempo map command surface is visible in the registry.
    const auto tempoIds = TempoMapController::getCommandIds();
    bool tempoVisible = tempoIds.size() == 8;
    for (const auto& id : tempoIds) {
        const auto* spec = registry.find(id);
        tempoVisible = tempoVisible
                       && spec != nullptr
                       && spec->category == "Tempo"
                       && spec->shortcuts.empty()
                       && !registry.isPlaceholder(id)
                       && registry.isEnabled(id);
    }
    check("Wiring: eight tempo map commands are visible and invocable in the registry", tempoVisible);

    // 3. The catalog registers cleanly and every menu entry resolves.
    CommandRegistry catalogRegistry;
    bool catalogRegisters = true;
    for (auto spec : makeCoreCommandCatalog())
        catalogRegisters = catalogRegistry.add(std::move(spec)) && catalogRegisters;

    bool menuResolves = !menus::menuCommandIds().empty();
    for (const auto& id : menus::menuCommandIds())
        menuResolves = menuResolves && catalogRegistry.find(id) != nullptr;

    check("Wiring: the command catalog registers without duplicate ids or shortcuts", catalogRegisters);
    check("Wiring: every menu entry resolves to a registered command", menuResolves);

    // 4. Pane toggles through the registry.
    view.configureForScreenshotView("arrange");
    const bool libraryBefore = view.isLibraryVisible();
    const bool inspectorBefore = view.isInspectorVisible();
    const bool mixerBefore = view.isMixerVisible();
    const bool pianoRollBefore = view.isPianoRollVisible();

    const bool libraryRan = registry.invoke("kantus.view.toggleLibrary")
                            && view.isLibraryVisible() != libraryBefore;
    const bool inspectorRan = registry.invoke("kantus.view.toggleInspector")
                              && view.isInspectorVisible() != inspectorBefore;
    const bool mixerRan = registry.invoke("kantus.view.toggleMixer")
                          && view.isMixerVisible() != mixerBefore;
    const bool pianoRollRan = registry.invoke("kantus.view.togglePianoRoll")
                              && view.isPianoRollVisible() != pianoRollBefore;

    check("Wiring: Library, Inspector, Mixer and Piano Roll toggle through the registry",
          libraryRan && inspectorRan && mixerRan && pianoRollRan);

    MarkerController::setGlobalTracksVisible(session.getEdit(), false);
    const bool globalTracksRan = registry.invoke("kantus.view.toggleGlobalTracks");
    const bool globalTracksShown = MarkerController::areGlobalTracksVisible(session.getEdit());
    check("Wiring: Global Tracks toggles through the registry",
          globalTracksRan && globalTracksShown);

    // 5. Automation, zoom and quantize through the registry.
    view.configureForScreenshotView("arrange");
    const bool automationBefore = view.isAutomationVisible();
    const bool automationRan = registry.invoke("kantus.view.automation")
                               && view.isAutomationVisible() != automationBefore;
    const bool zoomRan = registry.invoke("kantus.navigate.zoomToSelection");
    const bool quantizeHidden = !registry.isEnabled("kantus.edit.quantize");

    view.configureForScreenshotView("pianoroll");
    const bool quantizeShown = registry.isEnabled("kantus.edit.quantize");
    const bool quantizeRan = registry.invoke("kantus.edit.quantize");

    check("Wiring: automation, zoom to selection and quantize run through the registry",
          automationRan && zoomRan && quantizeHidden && quantizeShown && quantizeRan);

    // 6. Transport commands through the registry.
    view.configureForScreenshotView("arrange");

    const bool cycleBefore = session.isCycleEnabled();
    const bool cycleRan = registry.invoke("kantus.transport.toggleCycle")
                          && session.isCycleEnabled() != cycleBefore;
    if (session.isCycleEnabled() != cycleBefore)
        registry.invoke("kantus.transport.toggleCycle");

    const bool clickBefore = session.isMetronomeEnabled();
    const bool clickRan = registry.invoke("kantus.transport.toggleMetronome")
                          && session.isMetronomeEnabled() != clickBefore;
    if (session.isMetronomeEnabled() != clickBefore)
        registry.invoke("kantus.transport.toggleMetronome");

    const bool recordBefore = session.isRecording();
    const bool recordRan = registry.invoke("kantus.transport.toggleRecord");
    const bool recordChecked = registry.isChecked("kantus.transport.toggleRecord")
                               == session.isRecording();
    if (session.isRecording() != recordBefore)
        registry.invoke("kantus.transport.toggleRecord");

    session.setPositionBeats(8.0);
    const bool returnRan = registry.invoke("kantus.navigate.returnToStart")
                           && edit.getTransport().getPosition() <= te::TimePosition::fromSeconds(0.01);

    const bool playBefore = session.isPlaying();
    const bool playRan = registry.invoke("kantus.transport.togglePlay");
    const bool playChecked = registry.isChecked("kantus.transport.togglePlay")
                             == session.isPlaying();
    if (session.isPlaying() != playBefore)
        registry.invoke("kantus.transport.togglePlay");

    check("Wiring: record, cycle, metronome, return to start and play run through the registry",
          cycleRan && clickRan && recordRan && recordChecked && returnRan
              && playRan && playChecked && !session.isPlaying());

    // 7. New Project: clean resets headlessly, dirty asks first.
    view.clearDialogRequests();
    controller.addAudioTrack("Wiring Reset Probe");
    safety.markClean();

    const int tracksBeforeNew = trackCount(edit);
    const bool newRan = registry.invoke("kantus.file.newProject");

    bool probeGone = true;
    for (auto* track : te::getAudioTracks(edit))
        probeGone = probeGone && track->getName() != "Wiring Reset Probe";

    const bool templateRebuilt = trackCount(edit) == 2;
    const bool newNoPrompt = !view.hasDialogRequest("kantus.prompt.unsavedChanges");

    check("Wiring: New Project resets a clean session without a prompt",
          newRan && tracksBeforeNew > 2 && probeGone && templateRebuilt && newNoPrompt
              && safety.getProjectFile() == juce::File{});

    controller.addAudioTrack("Wiring Dirty");
    const int tracksBeforePrompt = trackCount(edit);
    const bool dirtyNewRan = registry.invoke("kantus.file.newProject");
    const bool dirtyNewKeptTracks = trackCount(edit) == tracksBeforePrompt;

    check("Wiring: New Project requests the unsaved changes prompt when dirty",
          dirtyNewRan && safety.isDirty() && dirtyNewKeptTracks
              && view.hasDialogRequest("kantus.prompt.unsavedChanges"));

    // 8. Save As request path, including the Ctrl+S fallback for an untitled project.
    safety.setProjectFile({});
    view.clearDialogRequests();
    const bool saveAsRan = registry.invoke("kantus.file.saveAs");

    view.clearDialogRequests();
    const bool saveFallbackRan = registry.invoke("kantus.file.save");

    check("Wiring: Save As and the Ctrl+S fallback request a project target",
          saveAsRan && saveFallbackRan
              && view.hasDialogRequest("kantus.file.saveAs"));

    safety.markClean();
    view.clearDialogRequests();
    const bool openRan = registry.invoke("kantus.file.openProject");
    const bool openRequested = view.hasDialogRequest("kantus.file.openProject");
    view.clearDialogRequests();
    const bool exportRan = registry.invoke("kantus.file.exportWav");
    const bool exportRequested = view.hasDialogRequest("kantus.file.exportWav");
    view.clearDialogRequests();
    const bool midiExportRan = registry.invoke("kantus.file.exportMidi");
    const bool midiExportRequested = view.hasDialogRequest("kantus.file.exportMidi");
    view.clearDialogRequests();
    const bool gainStagingRan = registry.invoke("kantus.mix.gainStaging");
    const bool gainStagingRequested = view.hasDialogRequest("gainStaging");
    view.clearDialogRequests();
    const bool chordRan = registry.invoke("kantus.track.chordEditor");
    const bool chordRequested = view.hasDialogRequest("chordEditor");
    view.clearDialogRequests();
    const bool stemsRan = registry.invoke("kantus.mix.separateStems");
    const bool stemsRequested = view.hasDialogRequest("stemSeparation");

    check("Wiring: Open Project and Bounce request their file dialogs",
          openRan && openRequested && exportRan && exportRequested);
    check("Wiring: Export MIDI requests its file dialog", midiExportRan && midiExportRequested);
    check("Wiring: Gain Staging requests its window",
          gainStagingRan && gainStagingRequested);
    check("Wiring: Chord Track requests its window", chordRan && chordRequested);
    check("Wiring: Separate Stems requests its window", stemsRan && stemsRequested);

    // 9. Quit request path with and without unsaved changes.
    int quitRequests = 0;
    view.setApplicationQuitAction([&quitRequests] { ++quitRequests; });

    safety.markClean();
    view.clearDialogRequests();
    const bool quitRan = registry.invoke("kantus.file.quit");
    const bool quitClean = quitRan && quitRequests == 1
                           && !view.hasDialogRequest("kantus.prompt.quit");

    controller.addAudioTrack("Quit Dirty");
    const int quitBeforeDirty = quitRequests;
    const bool dirtyQuitRan = registry.invoke("kantus.file.quit");

    check("Wiring: Quit reaches the application quit request when the project is clean", quitClean);
    check("Wiring: Quit requests the unsaved changes prompt when dirty",
          dirtyQuitRan && quitRequests == quitBeforeDirty
              && view.hasDialogRequest("kantus.prompt.quit"));

    // 10. Undo and redo refresh the views, session state and window title.
    auto& undoManager = edit.getUndoManager();
    undoManager.clearUndoHistory();
    safety.markClean();
    view.configureForScreenshotView("arrange");

    const int tracksBeforeUndo = trackCount(edit);
    const bool addRan = registry.invoke("kantus.track.newAudio");
    const int tracksAfterAdd = trackCount(edit);
    const juce::String dirtyTitle = view.getName();

    const bool undoRan = registry.invoke("kantus.edit.undo");
    const int tracksAfterUndo = trackCount(edit);
    const juce::String cleanTitle = view.getName();

    const bool keyRedoRan = registry.handleKeyPress(key('Y', ctrl), true);
    const int tracksAfterRedo = trackCount(edit);

    check("Wiring: undo and redo refresh the views and the window title",
          addRan && tracksAfterAdd == tracksBeforeUndo + 1 && dirtyTitle.endsWith("*")
              && undoRan && tracksAfterUndo == tracksBeforeUndo && !cleanTitle.endsWith("*")
              && keyRedoRan && tracksAfterRedo == tracksAfterAdd);

    registry.invoke("kantus.edit.undo");
    safety.markClean();

    // 11. Tempo and time signature commands open the LCD editor.
    view.setSize(1440, 900);
    const bool tempoRan = registry.invoke("kantus.transport.setTempo");
    const bool tempoOpen = view.isLcdEditingTempo();
    const bool signatureRan = registry.invoke("kantus.transport.setTimeSignature");
    const bool signatureOpen = view.isLcdEditingTimeSignature();

    check("Wiring: Set Tempo and Time Signature open the LCD editor",
          tempoRan && tempoOpen && signatureRan && signatureOpen);

    // 12. Text fields keep printable keys while editing. T (Tool Menu) and M (Mute
    // Selected Track) follow Logic; Set Tempo and Time Signature have no single key.
    const bool toolKeyBlocked = !registry.handleKeyPress(key('T'), false);
    const bool muteKeyBlocked = !registry.handleKeyPress(key('M'), false);
    const bool tempoHasNoKey = registry.shortcutText("kantus.transport.setTempo").isEmpty();
    const bool signatureHasNoKey = registry.shortcutText("kantus.transport.setTimeSignature").isEmpty();

    check("Wiring: printable shortcuts stay in text fields while editing",
          toolKeyBlocked && muteKeyBlocked && tempoHasNoKey && signatureHasNoKey);

    // 13. 2M-04: a remapped key triggers its command, the old key does not, and the
    // mapping set round trips through JSON.
    {
        auto makeSpec = [](const juce::String& id, const juce::KeyPress& shortcut, int& runs) {
            commands::CommandSpec spec;
            spec.id = id;
            spec.label = id;
            spec.category = "Test";
            spec.shortcuts = { shortcut };
            spec.execute = [&runs] { ++runs; };
            return spec;
        };

        int remapRuns = 0;
        int otherRuns = 0;

        CommandRegistry remap;
        const bool added = remap.add(makeSpec("test.remap", key('K', ctrl), remapRuns))
                           && remap.add(makeSpec("test.other", key('J', ctrl), otherRuns));

        const auto newKey = key('M', ctrlShift);
        const bool mapped = remap.setKeyMapping("test.remap", newKey);
        const bool conflictRejected = !remap.setKeyMapping("test.other", newKey);
        const bool mappedKeyKept = remap.keyMappingFor("test.remap") == newKey;

        const bool oldKeyRuns = remap.handleKeyPress(key('K', ctrl), true);
        const bool newKeyRuns = remap.handleKeyPress(newKey, true);

        check("2M-04 a remapped key triggers its command and the old key does not",
              added && mapped && conflictRejected && mappedKeyKept && !oldKeyRuns
                  && newKeyRuns && remapRuns == 1 && otherRuns == 0);

        int restoredRuns = 0;
        CommandRegistry restored;
        const bool restoredAdded = restored.add(makeSpec("test.remap", key('K', ctrl), restoredRuns));
        const bool imported = restored.importKeyMappings(remap.exportKeyMappings());
        const bool restoredRunsOnNewKey = restored.handleKeyPress(newKey, true);

        check("2M-04 key mappings round trip through JSON",
              restoredAdded && imported && restoredRunsOnNewKey && restoredRuns == 1
                  && !restored.handleKeyPress(key('K', ctrl), true));
    }

    // 14. 2M-05: every engine command is reachable through MCP or listed in the explicit
    // headless allowlist, and every safety class is one of the five documented values.
    {
        juce::StringArray mcpOps;

        for (const auto& tool : mcp::toolDefinitions())
            for (const auto& op : tool.ops)
                mcpOps.addIfNotAlreadyThere(op);

        // Commands that are deliberately not MCP tools: they expose the command catalog
        // itself, which the MCP server already documents through tool.get.
        const juce::StringArray headlessAllowlist { "schema.list", "command.list" };

        const juce::StringArray safetyClasses { "read", "reversible", "destructive",
                                                "expensive", "runtime" };

        juce::StringArray missingOps;
        juce::StringArray badSafety;

        const auto& specs = CommandService::specs();

        for (const auto& spec : specs) {
            if (! mcpOps.contains(spec.id) && ! headlessAllowlist.contains(spec.id))
                missingOps.add(spec.id);

            if (! safetyClasses.contains(spec.safetyClass))
                badSafety.add(spec.id + "=" + spec.safetyClass);
        }

        juce::StringArray unknownMcpOps;

        for (const auto& op : mcpOps) {
            const bool exists = std::any_of(specs.begin(), specs.end(),
                                            [&op](const auto& spec) { return spec.id == op; });

            if (! exists)
                unknownMcpOps.add(op);
        }

        check("2M-05 every command is reachable through MCP or the documented headless allowlist"
                  + (missingOps.isEmpty() ? juce::String()
                                          : " (missing " + missingOps.joinIntoString(", ") + ")"),
              missingOps.isEmpty());

        check("2M-05 every command safetyClass is read, reversible, destructive, expensive or runtime"
                  + (badSafety.isEmpty() ? juce::String()
                                         : " (bad " + badSafety.joinIntoString(", ") + ")"),
              badSafety.isEmpty());

        check("2M-05 every MCP op exists in the engine command catalog"
                  + (unknownMcpOps.isEmpty() ? juce::String()
                                             : " (unknown " + unknownMcpOps.joinIntoString(", ") + ")"),
              unknownMcpOps.isEmpty());
    }

    // 3M-02: every Phase 3 command is an MCP op, and the Phase 3 UI entries are bound.
    {
        juce::StringArray mcpOps;

        for (const auto& tool : mcp::toolDefinitions())
            for (const auto& op : tool.ops)
                mcpOps.addIfNotAlreadyThere(op);

        const juce::StringArray phase3 {
            "kantus.chord.detect",
            "kantus.project.newFromTemplate", "kantus.project.saveAsTemplate",
            "kantus.track.stack.create", "kantus.track.stack.flatten",
            "kantus.pattern.create", "kantus.pattern.setStep",
            "kantus.pattern.setRow", "kantus.pattern.toMidi",
            "kantus.tempo.analyze",
            "kantus.smart.list", "kantus.smart.map", "kantus.smart.set",
            "kantus.midiLearn.arm", "kantus.midiLearn.bind",
            "kantus.midiLearn.clear", "kantus.midiLearn.list",
            "player.insertSynth"
        };

        juce::StringArray missing;
        for (const auto& id : phase3)
            if (! mcpOps.contains(id))
                missing.add(id);

        check("3M-02 every Phase 3 command is an MCP op"
                  + (missing.isEmpty() ? juce::String()
                                       : " (missing " + missing.joinIntoString(", ") + ")"),
              missing.isEmpty());

        const bool uiBound = ! registry.isPlaceholder("kantus.view.smartControls")
                             && ! registry.isPlaceholder("kantus.help.keyCommands")
                             && ! registry.isPlaceholder("kantus.pattern.edit");
        check("3M-02 the Phase 3 UI commands are registered and bound", uiBound);
    }

    // 4M-01: every Phase 4 command is an MCP op, and the Auris confirmation rule is in
    // the command catalog so an agent cannot convert a region by accident.
    {
        juce::StringArray mcpOps;

        for (const auto& tool : mcp::toolDefinitions())
            for (const auto& op : tool.ops)
                mcpOps.addIfNotAlreadyThere(op);

        const juce::StringArray phase4 {
            "player.newTake", "player.takes.list", "player.takes.pin",
            "player.setPattern",
            "player.preset.save", "player.preset.list", "player.preset.apply",
            "band.inspect", "player.explain"
        };

        juce::StringArray missing;
        for (const auto& id : phase4)
            if (! mcpOps.contains(id))
                missing.add(id);

        check("4M-01 every Phase 4 command is an MCP op"
                  + (missing.isEmpty() ? juce::String()
                                       : " (missing " + missing.joinIntoString(", ") + ")"),
              missing.isEmpty());

        const auto convert = std::find_if(CommandService::specs().begin(), CommandService::specs().end(),
                                          [](const auto& spec) { return spec.id == "player.convertToMidi"; });
        const bool confirmInCatalog = convert != CommandService::specs().end()
                                      && juce::JSON::toString(convert->argumentSchema, true)
                                             .containsIgnoreCase("confirm");

        check("4M-01 player.convertToMidi documents the confirm argument", confirmInCatalog);
    }
}

} // namespace kantus::tests
