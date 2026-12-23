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

    if (spec != nullptr && onBeforeCommand)
        onBeforeCommand(id);

    if (spec == nullptr || !isEnabled(id))
        return false;

    spec->execute();
    return true;
}

bool CommandRegistry::isReady(const juce::String& id) const
{
    if (onBeforeCommand)
        onBeforeCommand(id);

    return isEnabled(id);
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
            if (mapping->second == pressed && isReady(spec.id))
                return invoke(spec.id);

            continue;
        }

        for (const auto& shortcut : spec.shortcuts) {
            if (shortcut == pressed && isReady(spec.id))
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
    add(makeCommand("kantus.file.newProject", "New Song", "File",
                    "Start an empty song. Kantus asks first if this one has changes.",
                    { ctrlKey('N') }));
    add(makeCommand("kantus.file.openProject", "Open Song...", "File",
                    "Open a saved song.", { ctrlKey('O') }));
    add(makeCommand("kantus.file.save", "Save", "File",
                    "Save this song.", { ctrlKey('S') }));
    add(makeCommand("kantus.file.saveAs", "Save As...", "File",
                    "Save this song under a new name.", { key('S', ctrlShift) }));
    add(makeCommand("kantus.file.import", "Import Audio or MIDI...", "File",
                    "Bring in recordings, voice memos or MIDI files at the playhead."));
    add(makeCommand("kantus.file.exportWav", "Bounce...", "File",
                    "Turn the song, the cycle or a region into an audio file.",
                    { key('E', ctrlShift), ctrlKey('B') }));
    add(makeCommand("kantus.file.roughMix", "Quick MP3 Mix", "File",
                    "Make an MP3 of the whole song in its Bounces folder.",
                    { key('B', ctrlShift) }));
    add(makeCommand("kantus.file.exportMidi", "Export MIDI...", "File",
                    "Save the selected MIDI track, or all of them, as a MIDI file."));
    add(makeCommand("kantus.file.clearRecentProjects", "Clear Recent Songs", "File",
                    "Empty the Open Recent list."));
    add(makeCommand("kantus.file.toggleReopenLast", "Open Last Song at Start", "File",
                    "Open the last song when Kantus starts."));
    add(makeCommand("kantus.file.quit", "Quit", "File",
                    "Close Kantus. It asks first if the song has changes.", { ctrlKey('Q') }));

    // Edit
    add(makeCommand("kantus.edit.undo", "Undo", "Edit",
                    "Take back the last change.", { ctrlKey('Z') }));
    add(makeCommand("kantus.edit.redo", "Redo", "Edit",
                    "Do the last undone change again.",
                    { key('Z', ctrlShift), ctrlKey('Y') }));
    add(makeCommand("kantus.edit.cut", "Cut", "Edit",
                    "Cut the selected regions.", { ctrlKey('X') }));
    add(makeCommand("kantus.edit.copy", "Copy", "Edit",
                    "Copy the selected regions.", { ctrlKey('C') }));
    add(makeCommand("kantus.edit.paste", "Paste", "Edit",
                    "Paste the regions at the playhead.", { ctrlKey('V') }));
    add(makeCommand("kantus.edit.duplicate", "Duplicate", "Edit",
                    "Duplicate the selected regions.", { ctrlKey('D') }));
    add(makeCommand("kantus.edit.delete", "Delete", "Edit",
                    "Delete the selected regions.", { key(juce::KeyPress::deleteKey) }));
    add(makeCommand("kantus.edit.splitAtPlayhead", "Split at Playhead", "Edit",
                    "Split the selected regions at the playhead.", { ctrlKey('T') }));
    add(makeCommand("kantus.tool.menu", "Choose a Tool", "Edit",
                    "Choose the tools for the left click and the Ctrl click.", { key('T') }));
    add(makeCommand("kantus.edit.selectAll", "Select All", "Edit",
                    "Select every region in the song.", { ctrlKey('A') }));
    add(makeCommand("kantus.edit.joinRegions", "Join Regions", "Edit",
                    "Make one region of the selected ones on a track: notes, or recordings.", { ctrlKey('J') }));
    add(makeCommand("kantus.edit.repeatRegions", "Repeat...", "Edit",
                    "Repeat the selected regions after themselves.", { ctrlKey('R') }));
    add(makeCommand("kantus.edit.toggleMuteRegions", "Mute Regions", "Edit",
                    "Mute or unmute the selected regions.", { ctrlKey('M') }));
    add(makeCommand("kantus.edit.toggleLoopRegions", "Loop Regions", "Edit",
                    "Repeat the selected regions until the next region, or to the end of the song.", { key('L') }));
    add(makeCommand("kantus.edit.cycleToSelection", "Cycle the Selection", "Edit",
                    "Set the cycle to the selected regions.", { ctrlKey('U') }));
    add(makeCommand("kantus.edit.quantize", "Quantize", "Edit",
                    "Move the selected notes onto the grid.", { key('Q') }));
    add(makeCommand("kantus.edit.normalizeClip", "Normalize Region", "Edit",
                    "Raise the selected audio region until it peaks at -1 dB."));
    add(makeCommand("kantus.edit.convertAudio", "Convert Audio...", "Edit",
                    "Play the recording on another instrument, or turn it into notes."));
    add(makeCommand("kantus.take.selectActive", "Select the Playing Take", "Edit",
                    "Choose which take plays."));
    add(makeCommand("kantus.take.next", "Next Take", "Edit",
                    "Play the next take.",
                    { key(juce::KeyPress::downKey,
                          static_cast<juce::ModifierKeys::Flags>(juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.take.previous", "Previous Take", "Edit",
                    "Play the previous take.",
                    { key(juce::KeyPress::upKey,
                          static_cast<juce::ModifierKeys::Flags>(juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.take.toggleExpand", "Show or Hide Takes", "Edit",
                    "Open or close the takes of a region."));
    add(makeCommand("kantus.take.flatten", "Flatten Takes into Regions", "Edit",
                    "Turn the playing takes into ordinary regions."));
    add(makeCommand("kantus.take.renameComp", "Rename This Comp", "Edit",
                    "Give the comp another name."));

    // Markers
    add(makeCommand("kantus.marker.add", "Add Marker", "Navigate",
                    "Put a yellow flag at the playhead, to find this place again."));
    add(makeCommand("kantus.marker.rename", "Rename Marker", "Navigate",
                    "Give a marker another name."));
    add(makeCommand("kantus.marker.move", "Move Marker", "Navigate",
                    "Move a marker."));
    add(makeCommand("kantus.marker.resize", "End Section at Playhead", "Navigate",
                    "Make the section at the playhead end there."));
    add(makeCommand("kantus.marker.remove", "Delete Marker", "Navigate",
                    "Delete a marker."));
    add(makeCommand("kantus.marker.gotoNext", "Next Marker", "Navigate",
                    "Go to the next marker or section."));
    add(makeCommand("kantus.marker.gotoPrevious", "Previous Marker", "Navigate",
                    "Go to the marker or section before."));
    add(makeCommand("kantus.marker.cycleToMarker", "Cycle This Section", "Navigate",
                    "Set the cycle to the section at the playhead, or from a marker to the next one."));

    for (int index = 1; index <= 9; ++index) {
        add(makeCommand("kantus.marker.goto" + juce::String(index),
                        "Go to Marker " + juce::String(index), "Navigate",
                        "Go to marker " + juce::String(index) + ".",
                        { key('0' + index, ctrlAlt) }));
    }

    add(makeCommand("kantus.view.toggleMarkerLane", "Markers in the Sections Lane", "View",
                    "Show or hide the yellow marker flags above the sections."));

    add(makeCommand("kantus.view.toggleGlobalTracks", "Song Lanes (Sections, Chords, Tempo)", "View",
                    "Show or hide the lanes above the tracks: sections, chords, tempo and time signature.", { key('G') }));

    add(makeCommand("kantus.view.musicalTyping", "Musical Typing", "View",
                    "Play notes on the computer's keyboard.",
                    { key('K', static_cast<Flags>(juce::ModifierKeys::ctrlModifier)) }));
    add(makeCommand("kantus.view.smartControls", "Smart Controls", "View",
                    "Show the eight main knobs of the selected track."));
    add(makeCommand("kantus.pattern.edit", "Edit Pattern…", "Edit",
                    "Open the step grid of the selected pattern."));
    add(makeCommand("kantus.view.composer", "Conversation with Auris", "Magenta",
                    "Show or hide the conversation with Auris.",
                    { key('C', static_cast<Flags>(juce::ModifierKeys::altModifier)) }));

    add(makeCommand("kantus.view.toggleReviewComments", "Comments", "View",
                    "Show or hide the comments and their pins on the timeline."));

    add(makeCommand("kantus.comment.addAtSelection", "Add Comment Here", "View",
                    "Write a comment on the selected region or at the playhead.",
                    { key('C', static_cast<Flags>(juce::ModifierKeys::shiftModifier)) }));

    add(makeCommand("kantus.comment.togglePane", "Comments", "View",
                    "Show or hide the comments."));

    // Track
    add(makeCommand("kantus.track.new", "New Track...", "Track",
                    "Choose a kind of track and add it.",
                    { key('N', static_cast<Flags>(juce::ModifierKeys::ctrlModifier
                                                  | juce::ModifierKeys::altModifier)) }));
    add(makeCommand("kantus.track.duplicate", "New Track, Same Settings", "Track",
                    "Add a track with the same sound, effects and sends, without the regions.",
                    { key('D', static_cast<Flags>(juce::ModifierKeys::ctrlModifier
                                                  | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.track.newAudio", "New Audio Track", "Track",
                    "Add a track for a voice or an instrument."));
    add(makeCommand("kantus.track.newMidi", "New Instrument Track", "Track",
                    "Add a track you play from your keys."));
    add(makeCommand("kantus.pattern.new", "New Pattern", "Track",
                    "Write drums or notes on a step grid."));
    add(makeCommand("kantus.track.newQuickSampler", "New Quick Sampler", "Track",
                    "Add a track that plays a sample from your keys."));
    add(makeCommand("kantus.track.newAuxBus", "New Bus", "Track",
                    "Add a bus, so several tracks can share an effect."));
    add(makeCommand("kantus.track.chordEditor", "Type Chords", "Track",
                    "Type chords in the Chords lane, at the playhead. Magenta players follow them."));
    add(makeCommand("kantus.track.freeze", "Freeze", "Track",
                    "Turn the track into audio for now, so its plugins rest."));
    add(makeCommand("kantus.track.unfreeze", "Unfreeze", "Track",
                    "Bring back the regions and plugins of a frozen track."));
    add(makeCommand("kantus.track.cancelFreeze", "Stop Freezing", "Track",
                    "Stop the freeze that is running."));
    add(makeCommand("kantus.track.delete", "Delete Track", "Track",
                    "Delete the selected track and its regions."));
    add(makeCommand("kantus.track.rename", "Rename", "Track",
                    "Give the selected track another name."));
    add(makeCommand("kantus.track.toggleMute", "Mute", "Track",
                    "Silence the selected track, or bring it back.", { key('M') }));
    add(makeCommand("kantus.track.toggleSolo", "Solo", "Track",
                    "Hear only the selected track.", { key('S') }));
    add(makeCommand("kantus.track.toggleArm", "Record Arm", "Track",
                    "Make the selected track ready to record."));
    add(makeCommand("kantus.track.toggleInputMonitor", "Hear the Input", "Track",
                    "Hear what comes in on the selected track."));

    // Navigate
    add(makeCommand("kantus.navigate.returnToStart", "Go to Start", "Navigate",
                    "Go to the start of the song.",
                    { key(juce::KeyPress::returnKey) }));
    add(makeCommand("kantus.navigate.previousBar", "Back One Bar", "Navigate",
                    "Go back one bar.", { key(',') }));
    add(makeCommand("kantus.navigate.nextBar", "Forward One Bar", "Navigate",
                    "Go forward one bar.", { key('.') }));
    add(makeCommand("kantus.navigate.zoomIn", "Zoom In", "Navigate",
                    "Zoom in around the playhead.",
                    { key(juce::KeyPress::rightKey, ctrl), ctrlKey('=') }));
    add(makeCommand("kantus.navigate.zoomOut", "Zoom Out", "Navigate",
                    "Zoom out around the playhead.",
                    { key(juce::KeyPress::leftKey, ctrl), ctrlKey('-') }));
    add(makeCommand("kantus.navigate.zoomToSelection", "Zoom to Selection", "Navigate",
                    "Fit the selected regions in the window.", { key('Z') }));
    add(makeCommand("kantus.navigate.zoomToSong", "Show the Whole Song", "Navigate",
                    "Fit everything from the first region to the last in the window."));

    // Transport and record
    add(makeCommand("kantus.transport.togglePlay", "Play or Stop", "Transport",
                    "Play or stop the song.", { key(juce::KeyPress::spaceKey) }));
    add(makeCommand("kantus.transport.stop", "Stop", "Transport",
                    "Stop. Press it again to go to the start of the song."));
    add(makeCommand("kantus.transport.toggleRecord", "Record", "Record",
                    "Start or stop recording.", { key('R') }));
    add(makeCommand("kantus.record.discard", "Throw Away Recording", "Record",
                    "Stop, throw away this recording and go back to where it started.",
                    { key('.', ctrl) }));
    add(makeCommand("kantus.record.retry", "Throw Away and Record Again", "Record",
                    "Throw away this recording and record again from the same place, with the count-in.",
                    { key('R', ctrlShift) }));
    add(makeCommand("kantus.record.rehearse", "Rehearse the Cycle", "Magenta",
                    "Repeat the selected section or the cycle with the players live, and record every lap. Shift+R keeps the best one.",
                    { key('L', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.record.markRehearsalLap", "Mark This Lap", "Magenta",
                    "Mark the lap you just played as the one to keep, and play on.",
                    { key('R', static_cast<Flags>(juce::ModifierKeys::altModifier
                                                 | juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.record.sketch", "Hum a Song", "Magenta",
                    "Hum or sing an idea. When you stop, Kantus finds its tempo and chords, and Magenta plays the band.",
                    { key('V', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.record.captureLastTake", "Keep What I Just Played", "Record",
                    "Keep what you just played, even if you were not recording: a lap, the end of a jam, or everything since the last Play.",
                    { key('R', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.record.writePart", "Write a Part", "Magenta",
                    "The selected Magenta player writes its part for the cycle, the section at the playhead or the whole song while you keep working.",
                    { key('W', juce::ModifierKeys::shiftModifier) }));
    add(makeCommand("kantus.transport.toggleCycle", "Cycle", "Record",
                    "Repeat the cycle range, or stop repeating it.", { key('C') }));
    add(makeCommand("kantus.cycle.setRange", "Set Cycle Range", "Record",
                    "Set where the cycle starts and ends."));
    add(makeCommand("kantus.cycle.move", "Move Cycle Range", "Record",
                    "Move the cycle earlier or later."));
    add(makeCommand("kantus.record.setOverlapAudio", "When Recording over Audio", "Record",
                    "What happens when you record over audio."));
    add(makeCommand("kantus.record.setOverlapMidi", "When Recording over MIDI", "Record",
                    "What happens when you record over MIDI."));
    add(makeCommand("kantus.record.setCountIn", "Count-In Length", "Record",
                    "How long Kantus counts before it records."));
    add(makeCommand("kantus.record.toggleCountIn", "Count-In", "Record",
                    "Count one bar before recording, or start at once.",
                    { key('K', static_cast<Flags>(juce::ModifierKeys::shiftModifier)) }));
    add(makeCommand("kantus.record.toggleReplace", "Replace What Is There", "Record",
                    "New recordings replace the regions under them."));
    add(makeCommand("kantus.record.setInput", "Choose Track Input", "Record",
                    "Choose which input a track records."));
    add(makeCommand("kantus.record.setAutoInputMonitoring", "Hear Armed Tracks Automatically", "Record",
                    "Hear a track as soon as it is armed."));
    add(makeCommand("kantus.record.settings", "Recording Settings...", "Record",
                    "What happens when you record over something, the count-in and what you hear."));
    add(makeCommand("kantus.record.toggleMidiFollowsSelection", "Keyboard Plays Selected Track", "Record",
                    "Your keyboard always plays the track you selected."));
    add(makeCommand("kantus.punch.toggle", "Autopunch", "Record",
                    "Record only between the two Autopunch points."));
    add(makeCommand("kantus.punch.setRange", "Set Autopunch Range", "Record",
                    "Set where Autopunch starts and ends."));
    add(makeCommand("kantus.punch.setEnabled", "Set Autopunch Enabled", "Record",
                    "Turn Autopunch on or off."));
    add(makeCommand("kantus.punch.setAllowQuickPunchIn", "Punch In While Playing", "Record",
                    "Press R while the song plays to start recording at once."));
    add(makeCommand("kantus.punch.setLocatorsBySelection", "Autopunch the Selection",
                    "Record", "Set the Autopunch points around the selected regions."));
    add(makeCommand("kantus.transport.toggleMetronome", "Metronome", "Record",
                    "Turn the click on or off.", { key('K') }));
    add(makeCommand("kantus.transport.toggleMetronomeEmphasis", "Accent the First Beat", "Record",
                    "Make the first beat of each bar louder in the click."));
    add(makeCommand("kantus.transport.toggleMetronomeRecordingOnly", "Click Only While Recording", "Record",
                    "Hear the click only while recording."));
    add(makeCommand("kantus.transport.toggleLowLatency", "Low Latency Mode", "Record",
                    "Rest the slow plugins while you record, so you hear yourself sooner."));
    add(makeCommand("kantus.transport.panic", "Stop Stuck Notes", "Record",
                    "Stop every note that is still sounding."));
    add(makeCommand("kantus.transport.setTempo", "Song Tempo...", "Track",
                    "Change the tempo at the playhead."));
    add(makeCommand("kantus.transport.setTimeSignature", "Time Signature...", "Track",
                    "Change the time signature at the playhead."));
    add(makeCommand("kantus.transport.typePosition", "Go to Position...", "Navigate",
                    "Type a bar and beat to go there.", { key('/') }));
    add(makeCommand("kantus.transport.addTempoChange", "Change Tempo from Here", "Track",
                    "Set another tempo from the playhead on."));
    add(makeCommand("kantus.transport.addTimeSignatureChange", "Change Time Signature from Here", "Track",
                    "Set another time signature from the playhead on."));

    // Tempo map. Argument bearing commands with no key; headless callers dispatch
    // them through TempoMapController::applyCommand with the same stable ids.
    add(makeCommand("kantus.tempo.add", "Add Tempo Change", "Tempo",
                    "Add a tempo change."));
    add(makeCommand("kantus.tempo.setBpm", "Set Tempo", "Tempo",
                    "Set the tempo of a change."));
    add(makeCommand("kantus.tempo.move", "Move Tempo Change", "Tempo",
                    "Move a tempo change."));
    add(makeCommand("kantus.tempo.remove", "Delete Tempo Change", "Tempo",
                    "Delete a tempo change."));
    add(makeCommand("kantus.timeSignature.add", "Add Time Signature", "Tempo",
                    "Add a time signature change."));
    add(makeCommand("kantus.timeSignature.set", "Set Time Signature", "Tempo",
                    "Set a time signature."));
    add(makeCommand("kantus.timeSignature.move", "Move Time Signature", "Tempo",
                    "Move a time signature change."));
    add(makeCommand("kantus.timeSignature.remove", "Delete Time Signature", "Tempo",
                    "Delete a time signature change."));

    // Mix
    add(makeCommand("kantus.mix.insertEq", "Add EQ", "Mix",
                    "Add an EQ to the selected track."));
    add(makeCommand("kantus.mix.insertDynamics", "Add Dynamics", "Mix",
                    "Add a gate, compressor and limiter to the selected track."));
    add(makeCommand("kantus.mix.insertMasterLimiter", "Add Master Limiter", "Mix",
                    "Add a limiter to the Stereo Out, so the song never clips."));
    add(makeCommand("kantus.mix.insertTuner", "Add Tuner", "Mix",
                    "Add the tuner to the selected track."));
    add(makeCommand("kantus.mix.insertMelodyne", "Add Melodyne", "Mix",
                    "Add Melodyne to the selected track, if it is installed."));
    add(makeCommand("kantus.mix.setMasterVolume", "Master Volume...", "Mix",
                    "Set how loud the whole song plays."));
    add(makeCommand("kantus.mix.scanVst3", "Look for New Plugins", "Mix",
                    "Look for new VST3 plugins on this PC."));
    add(makeCommand("kantus.plugin.manager", "Plugins...", "Window",
                    "See your plugins, hide the ones you do not use, and look again."));
    add(makeCommand("kantus.plugin.addOutputs", "Add Instrument Output Tracks", "Mix",
                    "Give each extra output of the selected track's instrument its own track."));
    add(makeCommand("kantus.plugin.removeOutputs", "Remove Output Tracks", "Mix",
                    "Join the outputs again and delete their tracks."));
    add(makeCommand("kantus.plugin.loadImpulse", "Load a Reverb Space...", "Mix",
                    "Load the recording of a room into the reverb of the selected track."));

    // View
    add(makeCommand("kantus.view.commandPalette", "Find a Command", "View",
                    "See every command, track, marker and plugin above the ask line.", { key('P', ctrlShift) }));
    add(makeCommand("kantus.view.toggleLibrary", "Library", "View",
                    "Show or hide the Library.", { key('Y') }));
    add(makeCommand("kantus.view.toggleInspector", "Inspector", "View",
                    "Show or hide the Inspector.", { key('I') }));
    add(makeCommand("kantus.view.toggleMixer", "Mixer", "View",
                    "Show or hide the Mixer.", { key('X') }));
    add(makeCommand("kantus.view.togglePianoRoll", "Piano Roll", "View",
                    "Show or hide the Piano Roll.", { key('E') }));
    add(makeCommand("kantus.view.toggleLists", "Event Lists", "View",
                    "Show or hide the lists of events, markers, tempo and time signature.",
                    { key('D') }));
    add(makeCommand("kantus.view.customizeControlBar", "Choose Top Bar Buttons...", "View",
                    "Choose which buttons the top bar shows, and what the display shows."));
    add(makeCommand("kantus.view.automation", "Automation", "View",
                    "Show or hide the automation of the tracks.", { key('A') }));
    add(makeCommand("kantus.view.toggleTuner", "Tuner", "View",
                    "Open or close the tuner."));
    add(makeCommand("kantus.help.essentials", "Get Sounds and Plugins...", "Help",
                    "Get free sounds and plugins that work well with Kantus."));
    add(makeCommand("kantus.mix.finishSong", "Balance and Master...", "Mix",
                    "Kantus listens to the song and suggests the faders, the tone and the loudness. You decide."));
    add(makeCommand("kantus.mix.separateStems", "Split Audio into Stems...", "Mix",
                    "Split a finished recording into voice, drums, bass and the rest."));

    // Automation
    add(makeCommand("kantus.automation.showLane", "Show Automation Lane", "Automation",
                    "Show or hide the automation of the selected track."));
    add(makeCommand("kantus.automation.addPoint", "Add Automation Point", "Automation",
                    "Add a volume point at the playhead on the selected track."));
    add(makeCommand("kantus.automation.clear", "Clear Automation", "Automation",
                    "Delete all automation of the selected track."));
    add(makeCommand("kantus.automation.setMode", "Next Automation Mode", "Automation",
                    "Go through Off, Read, Touch, Latch and Write on the selected track."));
    add(makeCommand("kantus.mixer.dimSolo", "Solo Dims the Others", "Mix",
                    "When you solo a track, the others play softly instead of falling silent."));
    add(makeCommand("kantus.mix.snapshotSaveA", "Save as Mix A", "Mix",
                    "Remember the mix as it is now, as Mix A."));
    add(makeCommand("kantus.mix.snapshotSaveB", "Save as Mix B", "Mix",
                    "Remember the mix as it is now, as Mix B."));
    add(makeCommand("kantus.mix.snapshotToggleAb", "Switch Mix A and B", "Mix",
                    "Hear the other mix."));
    add(makeCommand("kantus.view.searchLibrary", "Search the Library", "View",
                    "Type in the search box of the Library.", { ctrlKey('F') }));
    add(makeCommand("kantus.library.health", "Check the Library...", "View",
                    "See which sounds are missing and what plays in their place."));
    add(makeCommand("kantus.library.savePatch", "Save Sound to Library", "Track",
                    "Save the selected track's instrument and effects in the Library."));
    add(makeCommand("kantus.library.saveChannelStrip", "Save Effects to Library", "Track",
                    "Save the selected track's effects in the Library, without its instrument."));
    add(makeCommand("kantus.view.clearLibrarySearch", "Clear Library Search", "View",
                    "Show every sound in the Library again."));
    add(makeCommand("kantus.view.fullScreen", "Full Screen", "View",
                    "Fill the screen with the Kantus window.", { key(juce::KeyPress::F11Key) }));
    add(makeCommand("kantus.view.catchPlayhead", "Follow Playhead", "View",
                    "The view moves along with the playhead."));
    add(makeCommand("kantus.view.screensets", "Save Screen Layout...", "View",
                    "Keep how the screen looks now under a number. The keys 1 to 9 bring it back."));
    for (int index = 1; index <= 9; ++index) {
        add(makeCommand("kantus.view.screenset" + juce::String(index),
                        "Screen Layout " + juce::String(index), "View",
                        "Bring back layout " + juce::String(index)
                            + ", or save the layout on screen there if it is empty.",
                        { key('0' + index) }));
    }
    add(makeCommand("kantus.view.appearanceSystem", "Same as Windows", "View",
                    "Dark or light, as Windows is set."));
    add(makeCommand("kantus.view.appearanceDark", "Dark", "View",
                    "Always use the dark colours."));
    add(makeCommand("kantus.view.appearanceLight", "Light", "View",
                    "Always use the light colours."));
    add(makeCommand("kantus.edit.undoHistory", "Undo History...", "Edit",
                    "See every change and go back to any of them."));

    // Window
    add(makeCommand("kantus.window.mixerPopOut", "Mixer in Its Own Window", "Window",
                    "Open the Mixer in its own window.", { ctrlKey('2') }));
    add(makeCommand("kantus.window.pianoRollPopOut", "Piano Roll in Its Own Window", "Window",
                    "Open the Piano Roll in its own window.", { ctrlKey('4') }));
    add(makeCommand("kantus.window.audioMidiSettings", "Audio and MIDI Settings...", "Window",
                    "Choose your audio interface, buffer size and MIDI keyboards.", { ctrlKey(',') }));
    add(makeCommand("kantus.komites.settings", "Magenta Settings...", "Magenta",
                    "Start Magenta, and choose how it listens to you."));
    add(makeCommand("kantus.komites.newPlayer", "New Player...", "Magenta",
                    "Add a Magenta player: bass, drums, keys, guitar or anything you describe."));
    add(makeCommand("kantus.auris.ask", "Ask Auris", "Magenta",
                    "Tell Auris what you want to hear or change.",
                    { ctrlKey(juce::KeyPress::spaceKey) }));
    add(makeCommand("kantus.auris.settings", "Auris Settings...", "Magenta",
                    "Choose what Auris may do, and connect again."));
    add(makeCommand("kantus.komites.jam", "Jam", "Magenta",
                    "Play with the Magenta players while the song is stopped."));
    add(makeCommand("kantus.komites.sound", "Change Its Sound...", "Magenta",
                    "Give the selected Magenta track another sound. Listen to them first, or save its own."));
    add(makeCommand("kantus.komites.playNotes", "Play It with Magenta...", "Magenta",
                    "Magenta plays the selected MIDI region as a real instrument."));
    add(makeCommand("kantus.komites.playParts", "Play the Parts with Magenta...", "Magenta",
                    "Magenta plays your MIDI parts, all or the ones you tick, as real instruments."));
    add(makeCommand("kantus.komites.vary", "Try Another Version", "Magenta",
                    "The selected Magenta player tries its part another way.",
                    { key('V', static_cast<Flags>(juce::ModifierKeys::altModifier)) }));

    // Audio device. Argument bearing commands also run headless through
    // AudioSession::applyAudioCommand.
    add(makeCommand("kantus.audio.setDevice", "Choose Audio Device", "Audio",
                    "Choose the audio interface."));
    add(makeCommand("kantus.audio.setSampleRate", "Set Sample Rate", "Audio",
                    "Set the sample rate of the audio interface."));
    add(makeCommand("kantus.audio.setBufferSize", "Set Buffer Size", "Audio",
                    "Set the buffer size of the audio interface."));

    // Help
    add(makeCommand("kantus.help.keyCommands", "Change Shortcuts...", "Help",
                    "Change, clear, export or import the keyboard shortcuts."));
    add(makeCommand("kantus.help.keyboardShortcuts", "Shortcut List", "Help",
                    "See every command and its shortcut.",
                    { key(juce::KeyPress::F1Key) }));
    add(makeCommand("kantus.help.about", "About Kantus", "Help",
                    "See which version of Kantus this is."));

    // These take a value (a bar, a tempo, a name) that only a program can send along.
    static const juce::StringArray valueCommands {
        "kantus.cycle.setRange", "kantus.cycle.move",
        "kantus.punch.setRange", "kantus.punch.setEnabled",
        "kantus.take.selectActive", "kantus.take.renameComp",
        "kantus.record.setOverlapAudio", "kantus.record.setOverlapMidi", "kantus.record.setCountIn",
        "kantus.record.setInput", "kantus.record.setAutoInputMonitoring",
        "kantus.tempo.add", "kantus.tempo.setBpm", "kantus.tempo.move", "kantus.tempo.remove",
        "kantus.timeSignature.add", "kantus.timeSignature.set", "kantus.timeSignature.move",
        "kantus.timeSignature.remove"
    };

    for (auto& spec : catalog)
        spec.needsArguments = valueCommands.contains(spec.id);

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
