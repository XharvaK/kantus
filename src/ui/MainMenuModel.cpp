#include "ui/MainMenuModel.h"

#include "ui/RecentProjects.h"

namespace kantus::menus {

namespace {

/** Where the Open Recent items of the menu being built come from. */
struct RecentProjectsSource {
    std::function<juce::Array<juce::File>()> provider;
    juce::Array<juce::File>* shown = nullptr;
};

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

MenuEntry submenu(const juce::String& title, std::vector<MenuEntry> children)
{
    MenuEntry entry;
    entry.kind = EntryKind::submenu;
    entry.title = title;
    entry.children = std::move(children);
    return entry;
}

MenuEntry recentProjectsEntry()
{
    MenuEntry entry;
    entry.kind = EntryKind::recentProjects;
    entry.title = "Open Recent";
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
                  std::vector<juce::String>* missingCommandIds,
                  const RecentProjectsSource& recent);

void appendRecentProjects(juce::PopupMenu& menu, const RecentProjectsSource& recent)
{
    const auto projects = recent.provider ? recent.provider() : juce::Array<juce::File>();
    if (recent.shown != nullptr)
        *recent.shown = projects;

    if (projects.isEmpty()) {
        menu.addItem(0, "No songs yet", false);
        return;
    }

    const auto labels = recent_projects::menuLabels(projects);
    for (int index = 0; index < projects.size(); ++index)
        menu.addItem(kRecentProjectFirstItemId + index, labels[index]);

    menu.addSeparator();
    menu.addItem(kRecentProjectClearItemId, "Clear This List");
}

int appendEntries(const std::vector<MenuEntry>& entries,
                  const commands::CommandRegistry& registry,
                  juce::PopupMenu& menu,
                  std::vector<juce::String>* missingCommandIds,
                  const RecentProjectsSource& recent)
{
    int added = 0;

    for (const auto& entry : entries) {
        if (entry.kind == EntryKind::separator) {
            menu.addSeparator();
            continue;
        }

        if (entry.kind == EntryKind::submenu) {
            juce::PopupMenu child;
            appendEntries(entry.children, registry, child, missingCommandIds, recent);
            menu.addSubMenu(entry.title, child);
            ++added;
            continue;
        }

        if (entry.kind == EntryKind::recentProjects) {
            juce::PopupMenu child;
            appendRecentProjects(child, recent);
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
        item.text = registry.isPlaceholder(spec->id) ? registry.displayLabel(spec->id) + " (not ready yet)"
                                                     : registry.displayLabel(spec->id);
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
        recentProjectsEntry(),
        command("kantus.file.toggleReopenLast"),
        separator(),
        command("kantus.file.save"),
        command("kantus.file.saveAs"),
        separator(),
        command("kantus.file.import"),
        command("kantus.file.exportWav"),
        command("kantus.file.roughMix"),
        command("kantus.file.exportMidi"),
        separator(),
        command("kantus.file.quit")
    } });

    menus.push_back({ "Edit", {
        command("kantus.edit.undo"),
        command("kantus.edit.redo"),
        command("kantus.edit.undoHistory"),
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
        command("kantus.edit.normalizeClip"),
        command("kantus.edit.convertAudio")
    } });

    menus.push_back({ "Track", {
        command("kantus.track.new"),
        command("kantus.track.newAudio"),
        command("kantus.track.newMidi"),
        command("kantus.pattern.new"),
        command("kantus.track.newQuickSampler"),
        command("kantus.track.newAuxBus"),
        command("kantus.track.duplicate"),
        separator(),
        command("kantus.track.chordEditor"),
        command("kantus.transport.setTempo"),
        command("kantus.transport.setTimeSignature"),
        command("kantus.transport.addTempoChange"),
        command("kantus.transport.addTimeSignatureChange"),
        separator(),
        command("kantus.track.freeze"),
        command("kantus.track.unfreeze"),
        command("kantus.track.cancelFreeze"),
        separator(),
        command("kantus.track.rename"),
        command("kantus.track.delete"),
        separator(),
        command("kantus.library.savePatch"),
        command("kantus.library.saveChannelStrip"),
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
        command("kantus.transport.typePosition"),
        separator(),
        command("kantus.navigate.zoomIn"),
        command("kantus.navigate.zoomOut"),
        command("kantus.navigate.zoomToSelection"),
        command("kantus.navigate.zoomToSong"),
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
        command("kantus.record.captureLastTake"),
        command("kantus.record.discard"),
        command("kantus.record.retry"),
        separator(),
        command("kantus.transport.toggleCycle"),
        command("kantus.record.toggleReplace"),
        command("kantus.punch.toggle"),
        command("kantus.punch.setLocatorsBySelection"),
        command("kantus.punch.setAllowQuickPunchIn"),
        separator(),
        command("kantus.record.toggleCountIn"),
        command("kantus.transport.toggleMetronome"),
        command("kantus.transport.toggleMetronomeEmphasis"),
        command("kantus.transport.toggleMetronomeRecordingOnly"),
        separator(),
        command("kantus.record.toggleMidiFollowsSelection"),
        command("kantus.transport.toggleLowLatency"),
        command("kantus.transport.panic"),
        separator(),
        command("kantus.record.settings")
    } });

    menus.push_back({ "Magenta", {
        command("kantus.record.sketch"),
        command("kantus.komites.newPlayer"),
        command("kantus.komites.jam"),
        separator(),
        command("kantus.record.writePart"),
        command("kantus.komites.vary"),
        command("kantus.komites.sound"),
        command("kantus.komites.playNotes"),
        command("kantus.komites.playParts"),
        command("kantus.record.rehearse"),
        command("kantus.record.markRehearsalLap"),
        separator(),
        command("kantus.auris.ask"),
        command("kantus.view.composer"),
        command("kantus.auris.settings"),
        separator(),
        command("kantus.komites.settings")
    } });

    menus.push_back({ "Mix", {
        command("kantus.mix.insertEq"),
        command("kantus.mix.insertDynamics"),
        command("kantus.mix.insertTuner"),
        command("kantus.mix.insertMelodyne"),
        separator(),
        command("kantus.mix.finishSong"),
        command("kantus.mix.separateStems"),
        separator(),
        command("kantus.mix.setMasterVolume"),
        command("kantus.mix.snapshotSaveA"),
        command("kantus.mix.snapshotSaveB"),
        command("kantus.mix.snapshotToggleAb"),
        command("kantus.mixer.dimSolo"),
        separator(),
        command("kantus.plugin.addOutputs"),
        command("kantus.plugin.removeOutputs"),
        command("kantus.plugin.loadImpulse"),
        command("kantus.mix.scanVst3")
    } });

    menus.push_back({ "View", {
        command("kantus.view.toggleLibrary"),
        command("kantus.view.toggleInspector"),
        command("kantus.view.toggleMixer"),
        command("kantus.view.togglePianoRoll"),
        command("kantus.view.toggleLists"),
        command("kantus.view.smartControls"),
        command("kantus.view.automation"),
        command("kantus.view.toggleReviewComments"),
        separator(),
        command("kantus.view.musicalTyping"),
        command("kantus.view.catchPlayhead"),
        command("kantus.view.searchLibrary"),
        command("kantus.library.health"),
        command("kantus.view.customizeControlBar"),
        separator(),
        command("kantus.view.fullScreen"),
        submenu("Screen Layouts", {
            command("kantus.view.screenset1"),
            command("kantus.view.screenset2"),
            command("kantus.view.screenset3"),
            command("kantus.view.screenset4"),
            command("kantus.view.screenset5"),
            command("kantus.view.screenset6"),
            command("kantus.view.screenset7"),
            command("kantus.view.screenset8"),
            command("kantus.view.screenset9"),
            separator(),
            command("kantus.view.screensets")
        }),
        submenu("Colours", {
            command("kantus.view.appearanceSystem"),
            command("kantus.view.appearanceDark"),
            command("kantus.view.appearanceLight")
        })
    } });

    menus.push_back({ "Window", {
        command("kantus.window.mixerPopOut"),
        command("kantus.window.pianoRollPopOut"),
        separator(),
        command("kantus.window.audioMidiSettings"),
        command("kantus.plugin.manager")
    } });

    menus.push_back({ "Help", {
        command("kantus.help.keyboardShortcuts"),
        command("kantus.help.keyCommands"),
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
    appendEntries(definition.entries, registry, menu, missingCommandIds, {});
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

    const RecentProjectsSource recent { recentProjectsProvider, &recentProjectsShown };
    juce::PopupMenu menu;
    appendEntries(definitions[static_cast<std::size_t>(topLevelMenuIndex)].entries, registry, menu,
                  nullptr, recent);
    return menu;
}

void MainMenuModel::setRecentProjectsProvider(std::function<juce::Array<juce::File>()> provider)
{
    recentProjectsProvider = std::move(provider);
}

void MainMenuModel::onRecentProjectChosen(std::function<void(const juce::File&)> callback)
{
    recentProjectChosenCallback = std::move(callback);
}

void MainMenuModel::onClearRecentProjects(std::function<void()> callback)
{
    clearRecentProjectsCallback = std::move(callback);
}

void MainMenuModel::menuItemSelected(int menuItemID, int)
{
    if (menuItemID <= 0)
        return;

    if (menuItemID == kRecentProjectClearItemId) {
        if (clearRecentProjectsCallback)
            clearRecentProjectsCallback();
        return;
    }

    if (menuItemID >= kRecentProjectFirstItemId) {
        // Copy the file first: the callback may change the list the menu was built from.
        const int recentIndex = menuItemID - kRecentProjectFirstItemId;
        if (recentIndex >= 0 && recentIndex < recentProjectsShown.size()) {
            const juce::File chosen = recentProjectsShown.getReference(recentIndex);
            if (recentProjectChosenCallback)
                recentProjectChosenCallback(chosen);
        }
        return;
    }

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
