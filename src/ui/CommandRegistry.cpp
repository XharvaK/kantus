#include "ui/CommandRegistry.h"

#include <algorithm>

namespace kantus::commands {

namespace {

juce::KeyPress key(int keyCode, juce::ModifierKeys::Flags flags = juce::ModifierKeys::noModifiers)
{
    return juce::KeyPress(keyCode, juce::ModifierKeys(flags), 0);
}

CommandSpec makeCommand(const juce::String& id,
                        const juce::String& label,
                        const juce::String& category,
                        const juce::String& description,
                        std::vector<juce::KeyPress> shortcuts = {})
{
    CommandSpec spec;
    spec.id = id;
    spec.label = label;
    spec.category = category;
    spec.description = description;
    spec.shortcuts = std::move(shortcuts);
    return spec;
}

/** Appends a spec unless its id is already in the catalog. A shortcut another command
    already uses is dropped from the new spec; the command itself is kept. */
bool addUniqueCommand(std::vector<CommandSpec>& catalog, CommandSpec spec)
{
    for (const auto& existing : catalog)
        if (existing.id == spec.id)
            return false;

    std::vector<juce::KeyPress> kept;
    for (const auto& candidate : spec.shortcuts) {
        bool clash = false;
        for (const auto& existing : catalog) {
            for (const auto& shortcut : existing.shortcuts) {
                if (shortcut == candidate) {
                    clash = true;
                    break;
                }
            }
            if (clash)
                break;
        }

        if (! clash)
            kept.push_back(candidate);
    }
    spec.shortcuts = std::move(kept);
    catalog.push_back(std::move(spec));
    return true;
}

/** True when candidate is the effective key of a command other than ignoreId. A command's
    effective key is its mapping when it has one, else its catalog shortcuts. */
bool keyConflicts(const std::vector<CommandSpec>& commands,
                  const std::map<juce::String, juce::KeyPress>& mappings,
                  const juce::KeyPress& candidate,
                  const juce::String& ignoreId)
{
    for (const auto& spec : commands) {
        if (spec.id == ignoreId)
            continue;

        const auto mapping = mappings.find(spec.id);

        if (mapping != mappings.end()) {
            if (mapping->second == candidate)
                return true;

            continue;
        }

        for (const auto& shortcut : spec.shortcuts)
            if (shortcut == candidate)
                return true;
    }

    return false;
}

} // namespace

bool CommandRegistry::add(CommandSpec spec)
{
    if (spec.id.isEmpty() || spec.label.isEmpty())
        return false;

    const auto idTaken = std::any_of(commandList.begin(), commandList.end(),
                                     [&spec](const CommandSpec& existing) {
                                         return existing.id == spec.id;
                                     });
    if (idTaken)
        return false;

    std::vector<juce::KeyPress> keptShortcuts;
    bool hadClash = false;

    for (const auto& candidate : spec.shortcuts) {
        juce::String existingId;
        for (const auto& existing : commandList) {
            for (const auto& shortcut : existing.shortcuts) {
                if (shortcut == candidate) {
                    existingId = existing.id;
                    break;
                }
            }
            if (existingId.isNotEmpty())
                break;
        }

        if (existingId.isEmpty()) {
            for (const auto& mapping : mappedKeys) {
                if (mapping.second == candidate) {
                    existingId = mapping.first;
                    break;
                }
            }
        }

        if (existingId.isNotEmpty()) {
            recordedClashes.push_back({ spec.id, candidate, existingId });
            hadClash = true;
        } else {
            keptShortcuts.push_back(candidate);
        }
    }

    spec.shortcuts = std::move(keptShortcuts);
    commandList.push_back(std::move(spec));
    return ! hadClash;
}

bool CommandRegistry::bind(const juce::String& id,
                           std::function<void()> execute,
                           std::function<bool()> isEnabled,
                           std::function<bool()> isChecked)
{
    for (auto& spec : commandList) {
        if (spec.id == id) {
            spec.execute = std::move(execute);
            spec.isEnabled = std::move(isEnabled);
            spec.isChecked = std::move(isChecked);
            return true;
        }
    }
    return false;
}

bool CommandRegistry::bindLabel(const juce::String& id, std::function<juce::String()> label)
{
    for (auto& spec : commandList) {
        if (spec.id == id) {
            spec.dynamicLabel = std::move(label);
            return true;
        }
    }
    return false;
}

juce::String CommandRegistry::displayLabel(const juce::String& id) const
{
    const auto* spec = find(id);
    if (spec == nullptr)
        return {};

    if (spec->dynamicLabel != nullptr) {
        const auto text = spec->dynamicLabel();
        if (text.isNotEmpty())
            return text;
    }
    return spec->label;
}

const CommandSpec* CommandRegistry::find(const juce::String& id) const
{
    for (const auto& spec : commandList) {
        if (spec.id == id)
            return &spec;
    }
    return nullptr;
}

bool CommandRegistry::isEnabled(const juce::String& id) const
{
    const auto* spec = find(id);
    if (spec == nullptr)
        return false;
    if (spec->execute == nullptr)
        return false;
    if (spec->isEnabled != nullptr && !spec->isEnabled())
        return false;
    return true;
}

bool CommandRegistry::isChecked(const juce::String& id) const
{
    const auto* spec = find(id);
    return spec != nullptr && spec->isChecked != nullptr && spec->isChecked();
}

bool CommandRegistry::isPlaceholder(const juce::String& id) const
{
    const auto* spec = find(id);
    return spec != nullptr && spec->execute == nullptr;
}

bool CommandRegistry::invoke(const juce::String& id) const
{
    const auto* spec = find(id);
    if (spec == nullptr || !isEnabled(id))
        return false;

    spec->execute();
    return true;
}

bool CommandRegistry::handleKeyPress(const juce::KeyPress& pressed,
                                     bool allowSingleKeyShortcuts,
                                     const std::function<bool(const CommandSpec&)>& filter) const
{
    if (!allowSingleKeyShortcuts && isSingleKeyShortcut(pressed))
        return false;

    for (const auto& spec : commandList) {
        if (filter && !filter(spec))
            continue;

        const auto mapping = mappedKeys.find(spec.id);

        if (mapping != mappedKeys.end()) {
            // A mapping replaces the catalog shortcuts of its command.
            if (mapping->second == pressed && isEnabled(spec.id))
                return invoke(spec.id);

            continue;
        }

        for (const auto& shortcut : spec.shortcuts) {
            if (shortcut == pressed && isEnabled(spec.id))
                return invoke(spec.id);
        }
    }
    return false;
}

juce::String CommandRegistry::shortcutText(const juce::String& id) const
{
    const auto shortcuts = effectiveShortcuts(id);
    if (shortcuts.empty())
        return {};

    juce::StringArray texts;
    for (const auto& shortcut : shortcuts)
        texts.add(keyPressToText(shortcut));
    return texts.joinIntoString(" or ");
}

std::vector<juce::KeyPress> CommandRegistry::effectiveShortcuts(const juce::String& id) const
{
    const auto mapping = mappedKeys.find(id);
    if (mapping != mappedKeys.end())
        return { mapping->second };

    const auto* spec = find(id);
    return spec != nullptr ? spec->shortcuts : std::vector<juce::KeyPress>{};
}

bool CommandRegistry::setKeyMapping(const juce::String& id, const juce::KeyPress& mapping)
{
    if (find(id) == nullptr || mapping.getKeyCode() == 0)
        return false;

    if (keyConflicts(commandList, mappedKeys, mapping, id))
        return false;

    mappedKeys[id] = mapping;
    return true;
}

bool CommandRegistry::clearKeyMapping(const juce::String& id)
{
    if (find(id) == nullptr)
        return false;

    return mappedKeys.erase(id) > 0;
}

juce::KeyPress CommandRegistry::keyMappingFor(const juce::String& id) const
{
    const auto mapping = mappedKeys.find(id);
    if (mapping != mappedKeys.end())
        return mapping->second;

    const auto* spec = find(id);
    return spec != nullptr && !spec->shortcuts.empty() ? spec->shortcuts.front() : juce::KeyPress();
}

juce::var CommandRegistry::exportKeyMappings() const
{
    auto* object = new juce::DynamicObject();

    for (const auto& mapping : mappedKeys)
        object->setProperty(mapping.first, mapping.second.getTextDescription());

    return juce::var(object);
}

bool CommandRegistry::importKeyMappings(const juce::var& mappings)
{
    auto* object = mappings.getDynamicObject();

    if (object == nullptr)
        return false;

    std::map<juce::String, juce::KeyPress> loaded;

    for (const auto& property : object->getProperties()) {
        const auto id = property.name.toString();

        if (find(id) == nullptr)
            continue;

        const auto parsed = juce::KeyPress::createFromDescription(property.value.toString());

        if (parsed.getKeyCode() == 0)
            continue;

        loaded[id] = parsed;
    }

    // Validate the final effective set, so the order of the entries cannot mask a conflict.
    std::map<juce::String, juce::String> usedKeys;

    for (const auto& spec : commandList) {
        const auto mapping = loaded.find(spec.id);

        auto claim = [&usedKeys, &spec](const juce::KeyPress& shortcut) {
            const auto text = shortcut.getTextDescription();
            const auto existing = usedKeys.find(text);

            if (existing != usedKeys.end() && existing->second != spec.id)
                return false;

            usedKeys[text] = spec.id;
            return true;
        };

        if (mapping != loaded.end()) {
            if (! claim(mapping->second))
                return false;

            continue;
        }

        for (const auto& shortcut : spec.shortcuts)
            if (! claim(shortcut))
                return false;
    }

    mappedKeys = std::move(loaded);
    return true;
}

juce::String CommandRegistry::keyPressToText(const juce::KeyPress& pressed)
{
    juce::StringArray parts;
    const auto mods = pressed.getModifiers();

    if (mods.isCommandDown())
        parts.add("Ctrl");
    if (mods.isAltDown())
        parts.add("Alt");
    if (mods.isShiftDown())
        parts.add("Shift");

    const int code = pressed.getKeyCode();
    juce::String keyName;

    if (code == juce::KeyPress::spaceKey)          keyName = "Space";
    else if (code == juce::KeyPress::returnKey)    keyName = "Return";
    else if (code == juce::KeyPress::escapeKey)    keyName = "Esc";
    else if (code == juce::KeyPress::deleteKey)    keyName = "Del";
    else if (code == juce::KeyPress::backspaceKey) keyName = "Backspace";
    else if (code == juce::KeyPress::tabKey)       keyName = "Tab";
    else if (code == juce::KeyPress::leftKey)      keyName = "Left";
    else if (code == juce::KeyPress::rightKey)     keyName = "Right";
    else if (code == juce::KeyPress::upKey)        keyName = "Up";
    else if (code == juce::KeyPress::downKey)      keyName = "Down";
    else if (code == juce::KeyPress::F1Key)        keyName = "F1";
    else if (code == juce::KeyPress::F2Key)        keyName = "F2";
    else if (code == juce::KeyPress::F3Key)        keyName = "F3";
    else if (code == juce::KeyPress::F4Key)        keyName = "F4";
    else if (code == juce::KeyPress::F5Key)        keyName = "F5";
    else if (code == juce::KeyPress::F6Key)        keyName = "F6";
    else if (code == juce::KeyPress::F7Key)        keyName = "F7";
    else if (code == juce::KeyPress::F8Key)        keyName = "F8";
    else if (code == juce::KeyPress::F9Key)        keyName = "F9";
    else if (code == juce::KeyPress::F10Key)       keyName = "F10";
    else if (code == juce::KeyPress::F11Key)       keyName = "F11";
    else if (code == juce::KeyPress::F12Key)       keyName = "F12";
    else if (const auto ch = pressed.getTextCharacter(); ch != 0)
        keyName = juce::String::charToString(ch).toUpperCase();
    else if (code >= 32 && code < 127)
        keyName = juce::String::charToString(static_cast<juce::juce_wchar>(code)).toUpperCase();
    else
        keyName = "Key " + juce::String(code);

    parts.add(keyName);
    return parts.joinIntoString("+");
}

bool CommandRegistry::isSingleKeyShortcut(const juce::KeyPress& pressed)
{
    const auto mods = pressed.getModifiers();
    if (mods.isCommandDown() || mods.isAltDown())
        return false;

    // Function keys type no text, so a text field does not hold them back (F11 full screen).
    const int code = pressed.getKeyCode();
    const bool functionKey = code == juce::KeyPress::F1Key || code == juce::KeyPress::F2Key
                             || code == juce::KeyPress::F3Key || code == juce::KeyPress::F4Key
                             || code == juce::KeyPress::F5Key || code == juce::KeyPress::F6Key
                             || code == juce::KeyPress::F7Key || code == juce::KeyPress::F8Key
                             || code == juce::KeyPress::F9Key || code == juce::KeyPress::F10Key
                             || code == juce::KeyPress::F11Key || code == juce::KeyPress::F12Key;
    return !functionKey;
}

void CommandRegistry::clear()
{
    commandList.clear();
    mappedKeys.clear();
}

std::vector<CommandSpec> makeCoreCommandCatalog()
{
    using Flags = juce::ModifierKeys::Flags;
    constexpr auto ctrl = juce::ModifierKeys::commandModifier;
    constexpr auto ctrlShift = static_cast<Flags>(juce::ModifierKeys::commandModifier
                                                  | juce::ModifierKeys::shiftModifier);
    constexpr auto ctrlAlt = static_cast<Flags>(juce::ModifierKeys::commandModifier
                                                | juce::ModifierKeys::altModifier);

    const auto ctrlKey = [](juce::juce_wchar ch) {
        return key(ch, juce::ModifierKeys::commandModifier);
    };

    std::vector<CommandSpec> catalog;

    auto add = [&catalog](CommandSpec spec) {
        const auto intendedShortcuts = spec.shortcuts.size();
        const bool added = addUniqueCommand(catalog, std::move(spec));
        jassert(added); // A duplicate id would drop a command in setupCommands.
        jassert(! added || catalog.back().shortcuts.size() == intendedShortcuts); // A clashing shortcut must be fixed in the catalog.
        juce::ignoreUnused(added);
    };

    // File
    add(makeCommand("kantus.file.newProject", "New Project", "File",
                    "Start an empty project after the unsaved changes prompt.",
                    { ctrlKey('N') }));
    add(makeCommand("kantus.file.openProject", "Open Project...", "File",
                    "Open a .kantus project bundle.", { ctrlKey('O') }));
    add(makeCommand("kantus.file.save", "Save", "File",
                    "Save the current project bundle.", { ctrlKey('S') }));
    add(makeCommand("kantus.file.saveAs", "Save As...", "File",
                    "Save the project under a new name.", { key('S', ctrlShift) }));
    add(makeCommand("kantus.file.exportWav", "Bounce...", "File",
                    "Bounce the project or cycle range to a stereo WAV file.",
                    { key('E', ctrlShift), ctrlKey('B') }));
    add(makeCommand("kantus.file.roughMix", "Bounce Rough Mix", "File",
                    "Bounce the whole song to an MP3 in the project's Bounces folder, without asking.",
                    { key('B', ctrlShift) }));
    add(makeCommand("kantus.file.exportMidi", "Export MIDI...", "File",
                    "Export the selected MIDI track, or every MIDI track, as a standard MIDI file."));
    add(makeCommand("kantus.file.clearRecentProjects", "Clear Recent Projects", "File",
                    "Empty the File > Open Recent list."));
    add(makeCommand("kantus.file.toggleReopenLast", "Reopen Last Project at Launch", "File",
                    "Open the last project when Kantus starts."));
    add(makeCommand("kantus.file.quit", "Quit", "File",
                    "Close Kantus after the unsaved changes prompt.", { ctrlKey('Q') }));

    // Edit
    add(makeCommand("kantus.edit.undo", "Undo", "Edit",
                    "Undo the last project change.", { ctrlKey('Z') }));
    add(makeCommand("kantus.edit.redo", "Redo", "Edit",
                    "Redo the last undone project change.",
                    { key('Z', ctrlShift), ctrlKey('Y') }));
    add(makeCommand("kantus.edit.cut", "Cut", "Edit",
                    "Cut the selected regions to the clipboard.", { ctrlKey('X') }));
    add(makeCommand("kantus.edit.copy", "Copy", "Edit",
                    "Copy the selected regions to the clipboard.", { ctrlKey('C') }));
    add(makeCommand("kantus.edit.paste", "Paste", "Edit",
                    "Paste regions at the playhead.", { ctrlKey('V') }));
    add(makeCommand("kantus.edit.duplicate", "Duplicate", "Edit",
                    "Duplicate the selected regions.", { ctrlKey('D') }));
    add(makeCommand("kantus.edit.delete", "Delete", "Edit",
                    "Delete the selected regions.", { key(juce::KeyPress::deleteKey) }));
    add(makeCommand("kantus.edit.splitAtPlayhead", "Split at Playhead", "Edit",
                    "Split the selected regions at the playhead.", { ctrlKey('T') }));
    add(makeCommand("kantus.tool.menu", "Tool Menu", "Edit",
                    "Choose the primary and secondary arrange tools.", { key('T') }));
    add(makeCommand("kantus.edit.selectAll", "Select All", "Edit",
                    "Select every region on the tracks area.", { ctrlKey('A') }));
    add(makeCommand("kantus.edit.joinRegions", "Join Regions", "Edit",
                    "Join the selected MIDI regions into one region.", { ctrlKey('J') }));
    add(makeCommand("kantus.edit.repeatRegions", "Repeat", "Edit",
                    "Repeat the selected regions after themselves.", { ctrlKey('R') }));
    add(makeCommand("kantus.edit.toggleMuteRegions", "Mute Regions", "Edit",
                    "Mute or unmute the selected regions.", { ctrlKey('M') }));
    add(makeCommand("kantus.edit.toggleLoopRegions", "Loop Regions", "Edit",
                    "Toggle looping for the selected regions.", { key('L') }));
    add(makeCommand("kantus.edit.cycleToSelection", "Cycle to Selection", "Edit",
                    "Set the cycle range to the selected regions.", { ctrlKey('U') }));
    add(makeCommand("kantus.edit.quantize", "Quantize", "Edit",
                    "Quantize the selected notes to the current grid.", { key('Q') }));
    add(makeCommand("kantus.edit.normalizeClip", "Normalize Region", "Edit",
                    "Peak-normalize the first selected audio region to -1 dBTP."));
    add(makeCommand("kantus.take.selectActive", "Select Active Take", "Edit",
                    "Select a specific take inside a take folder. Arguments: trackIndex, folderId, takeIndex."));
    add(makeCommand("kantus.take.next", "Select Next Take", "Edit",
                    "Select the next take inside the active take folder.",
                    { key(juce::KeyPress::downKey,
                          static_cast<juce::ModifierKeys::Flags>(juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.take.previous", "Select Previous Take", "Edit",
                    "Select the previous take inside the active take folder.",
                    { key(juce::KeyPress::upKey,
                          static_cast<juce::ModifierKeys::Flags>(juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.take.toggleExpand", "Toggle Take Folder Disclosure", "Edit",
                    "Expand or collapse take lanes on the active take folder."));
    add(makeCommand("kantus.take.flatten", "Flatten Take Folder", "Edit",
                    "Flatten the active take folder into permanent regions."));
    add(makeCommand("kantus.take.renameComp", "Rename Active Comp", "Edit",
                    "Rename the active comp segment inside a take folder."));

    // Markers
    add(makeCommand("kantus.marker.add", "Add Marker", "Navigate",
                    "Add a marker at the playhead. Arguments: name, startBeat."));
    add(makeCommand("kantus.marker.rename", "Rename Marker", "Navigate",
                    "Rename a marker. Arguments: markerId or index, name."));
    add(makeCommand("kantus.marker.move", "Move Marker", "Navigate",
                    "Move a marker to a beat. Arguments: markerId or index, startBeat."));
    add(makeCommand("kantus.marker.resize", "Resize Marker", "Navigate",
                    "Resize a marker's length in beats. Arguments: markerId or index, lengthBeats."));
    add(makeCommand("kantus.marker.remove", "Delete Marker", "Navigate",
                    "Delete a marker. Arguments: markerId or index."));
    add(makeCommand("kantus.marker.gotoNext", "Go to Next Marker", "Navigate",
                    "Move the playhead to the next marker."));
    add(makeCommand("kantus.marker.gotoPrevious", "Go to Previous Marker", "Navigate",
                    "Move the playhead to the previous marker."));
    add(makeCommand("kantus.marker.cycleToMarker", "Cycle to Marker", "Navigate",
                    "Set the cycle range from a marker to the next marker. Arguments: markerId or index."));

    for (int index = 1; index <= 9; ++index) {
        add(makeCommand("kantus.marker.goto" + juce::String(index),
                        "Go to Marker " + juce::String(index), "Navigate",
                        "Move the playhead to marker " + juce::String(index) + " in start order.",
                        { key('0' + index, ctrlAlt) }));
    }

    add(makeCommand("kantus.view.toggleMarkerLane", "Marker Lane", "View",
                    "Show or hide the global Marker lane above the tracks."));

    add(makeCommand("kantus.view.toggleGlobalTracks", "Global Tracks", "View",
                    "Show or hide the global Tempo, Signature, Marker and Chord lanes.", { key('G') }));

    add(makeCommand("kantus.view.musicalTyping", "Musical Typing", "View",
                    "Open the Musical Typing keyboard palette.",
                    { key('K', static_cast<Flags>(juce::ModifierKeys::ctrlModifier)) }));
    add(makeCommand("kantus.view.smartControls", "Smart Controls", "View",
                    "Show the eight Smart Control macros of the selected track or stack."));
    add(makeCommand("kantus.pattern.edit", "Edit Pattern Region...", "Edit",
                    "Open the step sequencer for the selected pattern region and convert it to MIDI."));
    add(makeCommand("kantus.view.composer", "Composer", "View",
                    "Show or hide the agent composer pane.",
                    { key('C', static_cast<Flags>(juce::ModifierKeys::altModifier)) }));;

    add(makeCommand("kantus.view.toggleReviewComments", "Show Review Comments", "View",
                    "Show the Notes pane, comment pins on the timeline and Add Note at Selection."));

    add(makeCommand("kantus.comment.addAtSelection", "Add Note at Selection", "View",
                    "Open Notes and write a comment anchored to the selected region or playhead.",
                    { key('C', static_cast<Flags>(juce::ModifierKeys::shiftModifier)) }));

    add(makeCommand("kantus.comment.togglePane", "Notes", "View",
                    "Show or hide the Notes pane."));

    // Track
    add(makeCommand("kantus.track.new", "New Tracks...", "Track",
                    "Open the New Tracks sheet.",
                    { key('N', static_cast<Flags>(juce::ModifierKeys::ctrlModifier
                                                  | juce::ModifierKeys::altModifier)) }));
    add(makeCommand("kantus.track.duplicate", "Duplicate Track Settings", "Track",
                    "Copy the selected track's type, plugins and sends below it without clips.",
                    { key('D', static_cast<Flags>(juce::ModifierKeys::ctrlModifier
                                                  | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.track.newAudio", "New Audio Track", "Track",
                    "Add an audio track to the project."));
    add(makeCommand("kantus.track.newMidi", "New Software Instrument Track", "Track",
                    "Add a MIDI instrument track to the project."));
    add(makeCommand("kantus.track.newQuickSampler", "New Quick Sampler Track", "Track",
                    "Add a MIDI track with the built-in Quick Sampler."));
    add(makeCommand("kantus.track.newAuxBus", "New Aux Channel Strip", "Track",
                    "Add an aux channel strip that receives a new bus."));
    add(makeCommand("kantus.track.chordEditor", "Chord Track...", "Track",
                    "Add, edit and remove the chords that the Drummer and players follow."));
    add(makeCommand("kantus.track.freeze", "Freeze Track", "Track",
                    "Bounce the selected track to audio and bypass its plugins."));
    add(makeCommand("kantus.track.unfreeze", "Unfreeze Track", "Track",
                    "Restore the live regions and plugins of the selected track."));
    add(makeCommand("kantus.track.cancelFreeze", "Cancel Freeze", "Track",
                    "Stop the freeze bounce that is currently running."));
    add(makeCommand("kantus.track.delete", "Delete Selected Track", "Track",
                    "Delete the selected track and its regions."));
    add(makeCommand("kantus.track.rename", "Rename Track", "Track",
                    "Rename the selected track inline in the track header."));
    add(makeCommand("kantus.track.toggleMute", "Mute Selected Track", "Track",
                    "Mute or unmute the selected track.", { key('M') }));
    add(makeCommand("kantus.track.toggleSolo", "Solo Selected Track", "Track",
                    "Solo or unsolo the selected track.", { key('S') }));
    add(makeCommand("kantus.track.toggleArm", "Record Arm Selected Track", "Track",
                    "Arm or disarm the selected track for recording."));
    add(makeCommand("kantus.track.toggleInputMonitor", "Input Monitoring", "Track",
                    "Enable or disable input monitoring on the selected track."));

    // Navigate
    add(makeCommand("kantus.navigate.returnToStart", "Return to Start", "Navigate",
                    "Move the playhead to the start of the project.",
                    { key(juce::KeyPress::returnKey) }));
    add(makeCommand("kantus.navigate.previousBar", "Previous Bar", "Navigate",
                    "Move the playhead one bar back.", { key(',') }));
    add(makeCommand("kantus.navigate.nextBar", "Next Bar", "Navigate",
                    "Move the playhead one bar forward.", { key('.') }));
    add(makeCommand("kantus.navigate.zoomIn", "Zoom In", "Navigate",
                    "Zoom the timeline in around the playhead.",
                    { key(juce::KeyPress::rightKey, ctrl), ctrlKey('=') }));
    add(makeCommand("kantus.navigate.zoomOut", "Zoom Out", "Navigate",
                    "Zoom the timeline out around the playhead.",
                    { key(juce::KeyPress::leftKey, ctrl), ctrlKey('-') }));
    add(makeCommand("kantus.navigate.zoomToSelection", "Zoom to Selection", "Navigate",
                    "Fit the selected regions into the tracks area.", { key('Z') }));

    // Transport and record
    add(makeCommand("kantus.transport.togglePlay", "Play / Stop", "Transport",
                    "Start or stop playback.", { key(juce::KeyPress::spaceKey) }));
    add(makeCommand("kantus.transport.stop", "Stop", "Transport",
                    "Stop playback or recording, or click again while stopped to return to project start."));
    add(makeCommand("kantus.transport.toggleRecord", "Record", "Record",
                    "Start or stop recording.", { key('R') }));
    add(makeCommand("kantus.record.discard", "Discard Recording and Return", "Record",
                    "Stop, throw away the take being recorded and go back to where it started.",
                    { key('.', ctrl) }));
    add(makeCommand("kantus.record.retry", "Discard and Record Again", "Record",
                    "Throw away the take being recorded and record it again from the same place, with the count-in.",
                    { key('R', ctrlShift) }));
    add(makeCommand("kantus.record.rehearse", "Rehearse", "Record",
                    "Cycle the selected section (or the cycle range) with the band live and record every lap. Shift+R keeps the best lap.",
                    { key('L', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.record.markRehearsalLap", "Mark Rehearsal Lap", "Record",
                    "Mark the lap you just played as the keeper and keep rehearsing.",
                    { key('R', static_cast<Flags>(juce::ModifierKeys::altModifier
                                                 | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.record.sketch", "Sketch", "Record",
                    "Hum or sing an idea with the click off. Stop, and Kantus finds its tempo, chords and sections and builds a band around it.",
                    { key('V', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.record.captureLastTake", "Keep", "Record",
                    "Keep what was just played: a rehearsal's lap, the last stretch of a jam, the players' last pass, or the last 60 seconds of audio or MIDI on the selected track.",
                    { key('R', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.record.writePart", "Write Part", "Record",
                    "The selected Komites player writes its part for the cycle range, the section at the playhead or the whole song while you keep working.",
                    { key('W', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.transport.toggleCycle", "Cycle", "Record",
                    "Enable or disable the cycle range.", { key('C') }));
    add(makeCommand("kantus.cycle.setRange", "Set Cycle Range", "Record",
                    "Set the cycle start and end beats. Arguments: startBeat, endBeat, enabled."));
    add(makeCommand("kantus.cycle.move", "Move Cycle Range", "Record",
                    "Move the cycle range by a beat delta. Arguments: deltaBeats."));
    add(makeCommand("kantus.record.setOverlapAudio", "Set Overlapping Audio Recording Mode", "Record",
                    "Set the overlapping audio recording policy. Arguments: mode."));
    add(makeCommand("kantus.record.setOverlapMidi", "Set Overlapping MIDI Recording Mode", "Record",
                    "Set the overlapping MIDI recording policy. Arguments: mode."));
    add(makeCommand("kantus.record.setCountIn", "Count-in Mode", "Record",
                    "Set the count-in: off, 1 to 6 bars, or one or two beats. Arguments: mode."));
    add(makeCommand("kantus.record.toggleCountIn", "Toggle Count-in", "Record",
                    "Turn the count-in on (one bar) or off.",
                    { key('K', static_cast<Flags>(juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.record.toggleReplace", "Replace Recording", "Record",
                    "Replace: new recordings replace the regions under them."));
    add(makeCommand("kantus.record.setInput", "Set Track Audio Input", "Record",
                    "Assign an input device and channel pair to a track. Arguments: trackIndex, device, channel, stereo."));
    add(makeCommand("kantus.record.setAutoInputMonitoring", "Auto Input Monitoring", "Record",
                    "Enable or disable Auto Input Monitoring. Arguments: enabled."));
    add(makeCommand("kantus.record.settings", "Record Settings...", "Record",
                    "Open the record settings for overlap policy, replace, count-in and monitoring."));
    add(makeCommand("kantus.record.toggleMidiFollowsSelection", "MIDI Input Follows Selected Track", "Record",
                    "The keyboard plays the selected MIDI track, as in Logic."));
    add(makeCommand("kantus.punch.toggle", "Autopunch", "Record",
                    "Enable or disable Autopunch. Autopunch is independent of cycle."));
    add(makeCommand("kantus.punch.setRange", "Set Autopunch Range", "Record",
                    "Set the Autopunch in and out beats. Arguments: startBeat, endBeat."));
    add(makeCommand("kantus.punch.setEnabled", "Set Autopunch Enabled", "Record",
                    "Enable or disable Autopunch explicitly. Arguments: enabled."));
    add(makeCommand("kantus.punch.setAllowQuickPunchIn", "Allow Quick Punch-In", "Record",
                    "Record on the fly during playback and keep the rolling pre-roll."));
    add(makeCommand("kantus.punch.setLocatorsBySelection", "Set Autopunch Locators by Selection",
                    "Record", "Set the Autopunch range from the selected regions or marquee."));
    add(makeCommand("kantus.transport.toggleMetronome", "Metronome", "Record",
                    "Enable or disable the metronome click.", { key('K') }));
    add(makeCommand("kantus.transport.toggleMetronomeEmphasis", "Metronome Emphasize Bars", "Record",
                    "Emphasise the first beat of each bar in the click."));
    add(makeCommand("kantus.transport.toggleMetronomeRecordingOnly", "Metronome Only While Recording", "Record",
                    "Play the click only while recording."));
    add(makeCommand("kantus.transport.toggleLowLatency", "Low Latency Mode", "Record",
                    "Bypass latency-heavy plugins while recording live input."));
    add(makeCommand("kantus.transport.panic", "Panic (All Notes Off)", "Record",
                    "Stop all sounding notes and clear stuck MIDI."));
    add(makeCommand("kantus.transport.setTempo", "Set Tempo...", "Record",
                    "Edit the governing tempo at the playhead."));
    add(makeCommand("kantus.transport.setTimeSignature", "Time Signature...", "Record",
                    "Edit the governing time signature at the playhead."));
    add(makeCommand("kantus.transport.typePosition", "Go to Position...", "Record",
                    "Type a bar, beat, division and tick to move the playhead.", { key('/') }));
    add(makeCommand("kantus.transport.addTempoChange", "Add Tempo Change at Playhead", "Record",
                    "Insert a new tempo change point at the playhead bar."));
    add(makeCommand("kantus.transport.addTimeSignatureChange", "Add Time Signature Change at Playhead", "Record",
                    "Insert a new time signature change point at the playhead bar."));

    // Tempo map. Argument bearing commands with no key; headless callers dispatch
    // them through TempoMapController::applyCommand with the same stable ids.
    add(makeCommand("kantus.tempo.add", "Add Tempo Change", "Tempo",
                    "Add or update a tempo change at a beat. Arguments: beat, bpm, curve."));
    add(makeCommand("kantus.tempo.setBpm", "Set Tempo BPM", "Tempo",
                    "Set the BPM of a tempo point by index. Arguments: index, bpm, curve."));
    add(makeCommand("kantus.tempo.move", "Move Tempo Change", "Tempo",
                    "Move a tempo change to a beat. Arguments: index, beat."));
    add(makeCommand("kantus.tempo.remove", "Delete Tempo Change", "Tempo",
                    "Delete a tempo change by index. Arguments: index."));
    add(makeCommand("kantus.timeSignature.add", "Add Time Signature", "Tempo",
                    "Add or update a time signature at a beat. Arguments: beat, numerator, denominator."));
    add(makeCommand("kantus.timeSignature.set", "Set Time Signature", "Tempo",
                    "Set a time signature by index. Arguments: index, numerator, denominator."));
    add(makeCommand("kantus.timeSignature.move", "Move Time Signature", "Tempo",
                    "Move a time signature change to a beat. Arguments: index, beat."));
    add(makeCommand("kantus.timeSignature.remove", "Delete Time Signature", "Tempo",
                    "Delete a time signature change by index. Arguments: index."));

    // Mix
    add(makeCommand("kantus.mix.insertEq", "Insert Channel EQ", "Mix",
                    "Insert the built-in Channel EQ on the selected track."));
    add(makeCommand("kantus.mix.insertDynamics", "Insert Channel Dynamics", "Mix",
                    "Insert the built-in Channel Dynamics on the selected track."));
    add(makeCommand("kantus.mix.insertMasterLimiter", "Insert Master Limiter", "Mix",
                    "Insert the built-in lookahead Master Limiter on the master bus."));
    add(makeCommand("kantus.mix.insertTuner", "Insert Utility Tuner", "Mix",
                    "Insert the built-in Utility Tuner on the selected track."));
    add(makeCommand("kantus.mix.insertMelodyne", "Insert Melodyne", "Mix",
                    "Insert installed Melodyne on the selected track as a normal effect."));
    add(makeCommand("kantus.mix.setMasterVolume", "Set Master Volume", "Mix",
                    "Set the master fader to the value of the control bar master slider."));
    add(makeCommand("kantus.mix.scanVst3", "Scan VST3 Plugins", "Mix",
                    "Scan installed VST3 instruments and effects in the background."));
    add(makeCommand("kantus.plugin.manager", "Plugin Manager...", "Window",
                    "List scanned VST3 plugins, re-enable or hide them, and rescan one or all."));
    add(makeCommand("kantus.plugin.addOutputs", "Add Instrument Outputs", "Mix",
                    "Wrap the selected track's instrument in a rack and add a stereo return for each extra output."));
    add(makeCommand("kantus.plugin.removeOutputs", "Remove Instrument Outputs", "Mix",
                    "Unwrap the selected rack instrument and delete its output return tracks."));
    add(makeCommand("kantus.plugin.loadImpulse", "Load Impulse Response...", "Mix",
                    "Load a WAV or FLAC impulse into the selected track's Impulse Response plugin."));

    // View
    add(makeCommand("kantus.view.commandPalette", "Command Palette", "View",
                    "Search and run commands, tracks, markers and plugins.", { key('P', ctrlShift) }));
    add(makeCommand("kantus.view.toggleLibrary", "Library", "View",
                    "Show or hide the Library browser.", { key('Y') }));
    add(makeCommand("kantus.view.toggleInspector", "Inspector", "View",
                    "Show or hide the Inspector.", { key('I') }));
    add(makeCommand("kantus.view.toggleMixer", "Mixer", "View",
                    "Show or hide the docked Mixer.", { key('X') }));
    add(makeCommand("kantus.view.togglePianoRoll", "Piano Roll", "View",
                    "Show or hide the docked Piano Roll.", { key('E') }));
    add(makeCommand("kantus.view.toggleLists", "List Editors", "View",
                    "Show or hide the List Editors pane with Event, Marker, Tempo and Signature lists.",
                    { key('D') }));
    add(makeCommand("kantus.view.customizeControlBar", "Customize Control Bar and Display...", "View",
                    "Choose the control bar buttons and the LCD display mode."));
    add(makeCommand("kantus.view.automation", "Automation Lanes", "View",
                    "Show or hide the automation lane.", { key('A') }));
    add(makeCommand("kantus.view.toggleTuner", "Tuner", "View",
                    "Open or close the instrument tuner."));
    add(makeCommand("kantus.help.essentials", "Kantus Essentials...", "Help",
                    "Open the free plugin pack page and the install script."));
    add(makeCommand("kantus.mix.masteringAssistant", "Mastering Assistant...", "Mix",
                    "Measure, preview and apply a modest mastering plan."));
    add(makeCommand("kantus.mix.gainStaging", "Gain Staging...", "Mix",
                    "Measure every track and apply the suggested fader moves as one undo step."));
    add(makeCommand("kantus.mix.separateStems", "Separate Stems (Demucs)...", "Mix",
                    "Run the local Demucs sidecar and import the stem tracks."));

    // Automation
    add(makeCommand("kantus.automation.showLane", "Show Automation Lane", "Automation",
                    "Show or hide the automation lane for the selected track."));
    add(makeCommand("kantus.automation.addPoint", "Add Automation Point", "Automation",
                    "Add a volume automation point at the playhead for the selected track."));
    add(makeCommand("kantus.automation.clear", "Clear Automation", "Automation",
                    "Clear every automation point on the selected track, one undo step."));
    add(makeCommand("kantus.automation.setMode", "Cycle Track Automation Mode", "Automation",
                    "Cycle Off, Read, Touch, Latch and Write for the selected track."));
    add(makeCommand("kantus.mixer.dimSolo", "Dim Solo", "Mix",
                    "Attenuate non-soloed tracks instead of muting them."));
    add(makeCommand("kantus.mix.snapshotSaveA", "Save Mix Snapshot A", "Mix",
                    "Capture the current mix as snapshot A, one undo step."));
    add(makeCommand("kantus.mix.snapshotSaveB", "Save Mix Snapshot B", "Mix",
                    "Capture the current mix as snapshot B, one undo step."));
    add(makeCommand("kantus.mix.snapshotToggleAb", "Toggle Mix Snapshot A/B", "Mix",
                    "Recall the other snapshot with loudness matching on the master Trim."));
    add(makeCommand("kantus.view.searchLibrary", "Search Library", "View",
                    "Put the keyboard in the Library search field.", { ctrlKey('F') }));
    add(makeCommand("kantus.library.health", "Content Health...", "View",
                    "Show which preferred content engines resolve, which fall back, and why."));
    add(makeCommand("kantus.library.savePatch", "Save Track as Patch", "Track",
                    "Save the selected track's instrument, MIDI FX, audio FX and sends as a user patch in the Library."));
    add(makeCommand("kantus.library.saveChannelStrip", "Save Channel Strip", "Track",
                    "Save the selected track's MIDI FX, audio FX and sends, without its instrument, as a user patch."));
    add(makeCommand("kantus.view.clearLibrarySearch", "Clear Library Search", "View",
                    "Clear the Library search and show every patch."));
    add(makeCommand("kantus.view.fullScreen", "Enter Full Screen", "View",
                    "Fill the screen with the Kantus window.", { key(juce::KeyPress::F11Key) }));
    add(makeCommand("kantus.view.catchPlayhead", "Catch Playhead", "View",
                    "Scroll the arrange view to keep the playhead in sight."));
    add(makeCommand("kantus.view.screensets", "Screensets", "View",
                    "Save and recall window layouts with the 1 to 9 screenset keys."));
    for (int index = 1; index <= 9; ++index) {
        add(makeCommand("kantus.view.screenset" + juce::String(index),
                        "Screenset " + juce::String(index), "View",
                        "Recall screenset " + juce::String(index)
                            + ", or create it from the layout on screen when it is empty.",
                        { key('0' + index) }));
    }
    add(makeCommand("kantus.view.appearanceSystem", "System", "View",
                    "Follow the Windows app mode for the Kantus appearance."));
    add(makeCommand("kantus.view.appearanceDark", "Dark", "View",
                    "Use the dark Kantus appearance from now on."));
    add(makeCommand("kantus.view.appearanceLight", "Light", "View",
                    "Use the light Kantus appearance from now on."));
    add(makeCommand("kantus.edit.undoHistory", "Undo History...", "Edit",
                    "Open the undo history and jump to any earlier state."));

    // Window
    add(makeCommand("kantus.window.mixerPopOut", "Mixer in New Window", "Window",
                    "Detach the Mixer into its own window.", { ctrlKey('2') }));
    add(makeCommand("kantus.window.pianoRollPopOut", "Piano Roll in New Window", "Window",
                    "Detach the Piano Roll into its own window.", { ctrlKey('4') }));
    add(makeCommand("kantus.window.audioMidiSettings", "Audio & MIDI Settings", "Window",
                    "Open the audio device and MIDI input settings.", { ctrlKey(',') }));
    add(makeCommand("kantus.komites.settings", "Komites Live Settings...", "Komites Live",
                    "Open the Komites Live engine, voice and log settings."));
    add(makeCommand("kantus.komites.jam", "Jam", "Komites Live",
                    "Jam with the transport stopped."));
    add(makeCommand("kantus.komites.vary", "Vary Player", "Komites Live",
                    "Give the selected player a fresh take on its part: new nudges and a fresh start.",
                    { key('V', static_cast<Flags>(juce::ModifierKeys::altModifier)) }));

    // Audio device. Argument bearing commands also run headless through
    // AudioSession::applyAudioCommand.
    add(makeCommand("kantus.audio.setDevice", "Set Audio Device", "Audio",
                    "Select an audio device type, input and output. Arguments: type, input, output."));
    add(makeCommand("kantus.audio.setSampleRate", "Set Sample Rate", "Audio",
                    "Set the audio sample rate. Arguments: sampleRate."));
    add(makeCommand("kantus.audio.setBufferSize", "Set Buffer Size", "Audio",
                    "Set the audio buffer size in samples. Arguments: bufferSize."));

    // Help
    add(makeCommand("kantus.help.keyCommands", "Key Commands...", "Help",
                    "Remap keyboard shortcuts, clear them, and export or import the mapping file."));
    add(makeCommand("kantus.help.keyboardShortcuts", "Keyboard Shortcuts", "Help",
                    "List every command and its shortcut.",
                    { key(juce::KeyPress::F1Key) }));
    add(makeCommand("kantus.help.about", "About Kantus", "Help",
                    "Show the Kantus version and build information."));

    return catalog;
}

std::vector<juce::String> coreCommandIds()
{
    std::vector<juce::String> ids;
    for (const auto& spec : makeCoreCommandCatalog())
        ids.push_back(spec.id);
    return ids;
}

} // namespace kantus::commands
