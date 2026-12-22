#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <map>
#include <vector>

namespace kantus::commands {

/**
 * One named, labeled, discoverable action. Commands are the single path for
 * menus, keyboard shortcuts and future agent or MCP calls: none of them may
 * carry UI-only logic.
 */
struct CommandSpec {
    juce::String id;          // Stable id, for example "kantus.transport.togglePlay".
    juce::String label;       // Human-readable label shown in menus and the help sheet.
    juce::String category;    // Menu category used by the keyboard shortcuts sheet.
    juce::String description; // Optional longer sentence for tooltips and agents.
    std::vector<juce::KeyPress> shortcuts;
    std::function<bool()> isEnabled; // Null means always enabled.
    std::function<bool()> isChecked; // Null means not a checkable command.
    std::function<void()> execute;   // Null means a named placeholder that cannot run yet.
    std::function<juce::String()> dynamicLabel; // Optional label computed when a menu opens.
    bool needsArguments = false; // Works only with a value a program sends, so the search leaves it out.
};

/** Thin command registry with stable ids, unique shortcuts and headless invocation. */
class CommandRegistry {
public:
    CommandRegistry() = default;

    /** Registers a command. Returns false when the id is taken or a shortcut clashes.
        A clashing shortcut is dropped from the command and recorded; the command itself stays. */
    bool add(CommandSpec spec);

    /** One catalog shortcut that add() dropped because another command already used it. */
    struct ShortcutClash {
        juce::String id;
        juce::KeyPress shortcut;
        juce::String existingId;
    };

    /** Clashes recorded by add(), empty for a clean catalog. */
    const std::vector<ShortcutClash>& shortcutClashes() const noexcept { return recordedClashes; }

    /** Binds callbacks to an already registered command. Returns false for an unknown id. */
    bool bind(const juce::String& id,
              std::function<void()> execute,
              std::function<bool()> isEnabled = {},
              std::function<bool()> isChecked = {});

    /** Binds a label computed at display time, such as "Undo Edit Tempo". Returns false for an unknown id. */
    bool bindLabel(const juce::String& id, std::function<juce::String()> label);
    /** The dynamic label when one is bound and not empty, otherwise the static label. */
    juce::String displayLabel(const juce::String& id) const;

    const CommandSpec* find(const juce::String& id) const;
    const std::vector<CommandSpec>& all() const noexcept { return commandList; }
    int size() const noexcept { return static_cast<int>(commandList.size()); }

    bool isEnabled(const juce::String& id) const;
    bool isChecked(const juce::String& id) const;
    bool isPlaceholder(const juce::String& id) const;

    /** Runs a command headlessly. Returns false when it is unknown, disabled or a placeholder. */
    bool invoke(const juce::String& id) const;

    /**
     * Runs the first enabled command whose shortcut matches. Single-key shortcuts
     * are skipped unless allowSingleKeyShortcuts is true, so typing never fires them.
     */
    bool handleKeyPress(const juce::KeyPress& key,
                        bool allowSingleKeyShortcuts,
                        const std::function<bool(const CommandSpec&)>& filter = {}) const;

    /** Every binding of a command, joined with " or ", for example "Ctrl+Shift+Z or Ctrl+Y". */
    juce::String shortcutText(const juce::String& id) const;

    /** The mapped key when the command has one, otherwise its catalog shortcuts. */
    std::vector<juce::KeyPress> effectiveShortcuts(const juce::String& id) const;

    //==========================================================================
    // Key remapping (W3.5). A mapping replaces the catalog shortcuts of one command.

    /** Remaps a command to one key. Returns false for an unknown id, an invalid key or a
        key that another command already uses. A mapping replaces every catalog shortcut
        of the command, so the old keys stop firing it. */
    bool setKeyMapping(const juce::String& id, const juce::KeyPress& key);

    /** Runs before any command, and before its enabled state is read, because it may change that. */
    std::function<void(const juce::String& id)> onBeforeCommand;

    /** Drops a mapping, so the command returns to its catalog shortcuts. Returns false when
        there was no mapping or the id is unknown. */
    bool clearKeyMapping(const juce::String& id);

    /** The mapped key, else the command's first catalog shortcut, else an invalid key. */
    juce::KeyPress keyMappingFor(const juce::String& id) const;

    /** JSON shape: { "<command id>": "<KeyPress::getTextDescription()>", ... }.
        Only remapped commands appear. */
    juce::var exportKeyMappings() const;

    /** Replaces every mapping from the export shape. All entries are validated first, so a
        bad entry leaves the current mappings untouched. */
    bool importKeyMappings(const juce::var& mappings);

    static juce::String keyPressToText(const juce::KeyPress& key);
    static bool isSingleKeyShortcut(const juce::KeyPress& key);

    void clear();

private:
    bool isReady(const juce::String& id) const;

    std::vector<CommandSpec> commandList;
    std::map<juce::String, juce::KeyPress> mappedKeys;
    std::vector<ShortcutClash> recordedClashes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommandRegistry)
};

/** Every core command definition, without UI callbacks. MainComponent binds the implementations. */
std::vector<CommandSpec> makeCoreCommandCatalog();

/** Stable ids of makeCoreCommandCatalog(), in catalog order. */
std::vector<juce::String> coreCommandIds();

} // namespace kantus::commands
