#pragma once

#include "ui/CommandRegistry.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace kantus::menus {

enum class EntryKind {
    command,
    separator,
    submenu
};

struct MenuEntry {
    EntryKind kind = EntryKind::command;
    juce::String commandId;
    juce::String title; // For submenus.
    std::vector<MenuEntry> children;
};

struct MenuDefinition {
    juce::String title;
    std::vector<MenuEntry> entries;
};

/** The window menu bar: File, Edit, Track, Navigate, Record, Mix, View, Window, Help. */
std::vector<MenuDefinition> buildMainMenu();

/**
 * Builds a real popup menu from a definition. Missing command ids are added to
 * missingCommandIds and rendered as disabled so the defect stays visible.
 * Item ids are the registry index plus one, so a selection maps back to a command.
 */
juce::PopupMenu buildPopupMenu(const MenuDefinition& definition,
                               const commands::CommandRegistry& registry,
                               std::vector<juce::String>* missingCommandIds = nullptr);

/** Returns every command id referenced by the menu, in menu order. */
std::vector<juce::String> menuCommandIds();

/** MenuBarModel backed by the command registry; every item invokes a stable command id. */
class MainMenuModel final : public juce::MenuBarModel {
public:
    MainMenuModel(const commands::CommandRegistry& registry,
                  std::function<void()> onCommandInvoked);

    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName) override;
    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

    /** Rebuilds item labels, ticks, enabled states and shortcut text. */
    void refresh();

    const commands::CommandRegistry& getRegistry() const noexcept { return registry; }
    const std::vector<MenuDefinition>& getDefinitions() const noexcept { return definitions; }

private:
    const commands::CommandRegistry& registry;
    std::vector<MenuDefinition> definitions;
    std::function<void()> onCommandInvokedCallback;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainMenuModel)
};

} // namespace kantus::menus
