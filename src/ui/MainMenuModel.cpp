#include "ui/MainMenuModel.h"

namespace kantus::menus {

namespace {

MenuEntry command(const juce::String& commandId)
{
    MenuEntry entry;
    entry.kind = EntryKind::command;
    entry.commandId = commandId;
    return entry;
}

MenuEntry separator()
{
    MenuEntry entry;
    entry.kind = EntryKind::separator;
    return entry;
}

int itemIdForCommand(const commands::CommandRegistry& registry, const juce::String& commandId)
{
    const auto& all = registry.all();
    for (int i = 0; i < static_cast<int>(all.size()); ++i) {
        if (all[static_cast<std::size_t>(i)].id == commandId)
            return i + 1;
    }
    return 0;
}

int appendEntries(const std::vector<MenuEntry>& entries,
                  const commands::CommandRegistry& registry,
                  juce::PopupMenu& menu,
                  std::vector<juce::String>* missingCommandIds)
{
    int added = 0;

    for (const auto& entry : entries) {
        if (entry.kind == EntryKind::separator) {
            menu.addSeparator();
            continue;
        }

        if (entry.kind == EntryKind::submenu) {
            juce::PopupMenu child;
            appendEntries(entry.children, registry, child, missingCommandIds);
            menu.addSubMenu(entry.title, child);
            ++added;
            continue;
        }

        const auto* spec = registry.find(entry.commandId);
        if (spec == nullptr) {
            if (missingCommandIds != nullptr)
                missingCommandIds->push_back(entry.commandId);
            menu.addItem(0, "Missing command: " + entry.commandId, false);
            continue;
        }

        juce::PopupMenu::Item item;
        item.itemID = itemIdForCommand(registry, spec->id);
        item.text = registry.isPlaceholder(spec->id) ? spec->label + " (not available)"
                                                     : spec->label;
        item.isEnabled = registry.isEnabled(spec->id);
        item.isTicked = registry.isChecked(spec->id);
        item.shortcutKeyDescription = registry.shortcutText(spec->id);
        menu.addItem(item);
        ++added;
    }

    return added;
}

} // namespace

std::vector<MenuDefinition> buildMainMenu()
{
    std::vector<MenuDefinition> menus;

    menus.push_back({ "File", {
        command("kantus.file.newProject"),
        command("kantus.file.openProject"),
        command("kantus.file.save"),
        command("kantus.file.saveAs"),
        separator(),
        command("kantus.file.exportWav"),
        command("kantus.file.exportMidi"),
        separator(),
        command("kantus.file.quit")
    } });

    menus.push_back({ "Edit", {
        command("kantus.edit.undo"),
        command("kantus.edit.redo"),
        separator(),
        command("kantus.edit.cut"),
        command("kantus.edit.copy"),
        command("kantus.edit.paste"),
        command("kantus.edit.duplicate"),
        command("kantus.edit.delete"),
        separator(),
        command("kantus.edit.splitAtPlayhead"),
        command("kantus.edit.selectAll"),
        command("kantus.edit.joinRegions"),
        command("kantus.edit.repeatRegions"),
        separator(),
        command("kantus.edit.toggleMuteRegions"),
        command("kantus.edit.toggleLoopRegions"),
        command("kantus.edit.cycleToSelection"),
        separator(),
        command("kantus.edit.quantize"),
        command("kantus.edit.normalizeClip")
    } });

    menus.push_back({ "Track", {
        command("kantus.track.newAudio"),
        command("kantus.track.newMidi"),
        command("kantus.track.newQuickSampler"),
        command("kantus.track.newAuxBus"),
        separator(),
        command("kantus.player.insertDrummer"),
        command("kantus.player.insertDrummerPerMarker"),
        command("kantus.player.regenerate"),
        command("kantus.player.convertToMidi"),
        command("kantus.player.editDrummer"),
        separator(),
        command("kantus.track.chordEditor"),
        separator(),
        command("kantus.track.freeze"),
        command("kantus.track.unfreeze"),
        command("kantus.track.cancelFreeze"),
        separator(),
        command("kantus.track.delete"),
        command("kantus.track.rename"),
        separator(),
        command("kantus.track.toggleMute"),
        command("kantus.track.toggleSolo"),
        command("kantus.track.toggleArm"),
        command("kantus.track.toggleInputMonitor")
    } });

    menus.push_back({ "Navigate", {
        command("kantus.navigate.returnToStart"),
        command("kantus.navigate.previousBar"),
        command("kantus.navigate.nextBar"),
        separator(),
        command("kantus.navigate.zoomIn"),
        command("kantus.navigate.zoomOut"),
        command("kantus.navigate.zoomToSelection"),
        separator(),
        command("kantus.marker.add"),
        command("kantus.marker.gotoNext"),
        command("kantus.marker.gotoPrevious"),
        command("kantus.marker.cycleToMarker")
    } });

    menus.push_back({ "Record", {
        command("kantus.transport.togglePlay"),
        command("kantus.transport.stop"),
        command("kantus.transport.toggleRecord"),
        command("kantus.transport.toggleCycle"),
        separator(),
        command("kantus.record.toggleReplace"),
        command("kantus.punch.toggle"),
        command("kantus.punch.setAllowQuickPunchIn"),
        command("kantus.punch.setLocatorsBySelection"),
        command("kantus.record.toggleCountIn"),
        command("kantus.record.settings"),
        separator(),
        command("kantus.transport.toggleMetronome"),
        command("kantus.transport.toggleMetronomeEmphasis"),
        command("kantus.transport.toggleMetronomeRecordingOnly"),
        separator(),
        command("kantus.transport.toggleLowLatency"),
        command("kantus.transport.panic"),
        separator(),
        command("kantus.transport.setTempo"),
        command("kantus.transport.setTimeSignature"),
        command("kantus.transport.addTempoChange"),
        command("kantus.transport.addTimeSignatureChange")
    } });

    menus.push_back({ "Mix", {
        command("kantus.mix.insertEq"),
        command("kantus.mix.insertDynamics"),
        command("kantus.mix.insertTuner"),
        command("kantus.mix.insertMelodyne"),
        separator(),
        command("kantus.mix.masteringAssistant"),
        command("kantus.mix.gainStaging"),
        command("kantus.mix.separateStems"),
        separator(),
        command("kantus.mix.setMasterVolume"),
        command("kantus.mix.snapshotSaveA"),
        command("kantus.mix.snapshotSaveB"),
        command("kantus.mix.snapshotToggleAb"),
        separator(),
        command("kantus.mixer.dimSolo"),
        command("kantus.mix.scanVst3")
    } });

    menus.push_back({ "View", {
        command("kantus.view.toggleLibrary"),
        command("kantus.view.toggleInspector"),
        command("kantus.view.toggleMixer"),
        command("kantus.view.togglePianoRoll"),
        command("kantus.view.toggleLists"),
        command("kantus.view.customizeControlBar"),
        separator(),
        command("kantus.view.automation"),
        command("kantus.view.searchLibrary"),
        separator(),
        command("kantus.view.fullScreen"),
        command("kantus.view.screensets")
    } });

    menus.push_back({ "Window", {
        command("kantus.window.mixerPopOut"),
        command("kantus.window.pianoRollPopOut"),
        separator(),
        command("kantus.edit.undoHistory"),
        command("kantus.window.audioMidiSettings")
    } });

    menus.push_back({ "Help", {
        command("kantus.help.keyboardShortcuts"),
        command("kantus.help.essentials"),
        separator(),
        command("kantus.help.about")
    } });

    return menus;
}

juce::PopupMenu buildPopupMenu(const MenuDefinition& definition,
                               const commands::CommandRegistry& registry,
                               std::vector<juce::String>* missingCommandIds)
{
    juce::PopupMenu menu;
    appendEntries(definition.entries, registry, menu, missingCommandIds);
    return menu;
}

std::vector<juce::String> menuCommandIds()
{
    std::vector<juce::String> ids;
    for (const auto& menu : buildMainMenu()) {
        for (const auto& entry : menu.entries) {
            if (entry.kind == EntryKind::command)
                ids.push_back(entry.commandId);
        }
    }
    return ids;
}

MainMenuModel::MainMenuModel(const commands::CommandRegistry& commandRegistry,
                             std::function<void()> onCommandInvoked)
    : registry(commandRegistry),
      definitions(buildMainMenu()),
      onCommandInvokedCallback(std::move(onCommandInvoked))
{
}

juce::StringArray MainMenuModel::getMenuBarNames()
{
    juce::StringArray names;
    for (const auto& definition : definitions)
        names.add(definition.title);
    return names;
}

juce::PopupMenu MainMenuModel::getMenuForIndex(int topLevelMenuIndex, const juce::String&)
{
    if (topLevelMenuIndex < 0 || topLevelMenuIndex >= static_cast<int>(definitions.size()))
        return {};

    return buildPopupMenu(definitions[static_cast<std::size_t>(topLevelMenuIndex)], registry, nullptr);
}

void MainMenuModel::menuItemSelected(int menuItemID, int)
{
    if (menuItemID <= 0)
        return;

    const auto& all = registry.all();
    const int index = menuItemID - 1;
    if (index < 0 || index >= static_cast<int>(all.size()))
        return;

    if (registry.invoke(all[static_cast<std::size_t>(index)].id)) {
        if (onCommandInvokedCallback)
            onCommandInvokedCallback();
    }
}

void MainMenuModel::refresh()
{
    menuItemsChanged();
}

} // namespace kantus::menus
