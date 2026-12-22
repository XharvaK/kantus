#pragma once

#include "ui/CommandRegistry.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace kantus {

/**
    Norma window that lists every registered command with its effective shortcut and
    remaps keys through the CommandRegistry remap API.

    A remap replaces the command's catalog shortcuts with one key. A key another
    command already uses raises a conflict warning and changes nothing. Mappings are
    saved in UserSettingsStore under KEY_MAPPINGS and can also be exported to and
    imported from a JSON object of { command id: key text }.
*/
class KeyCommandsWindow final : public juce::Component,
                                private juce::TableListBoxModel {
public:
    KeyCommandsWindow(commands::CommandRegistry& registry,
                      juce::File settingsFile,
                      NormaLookAndFeel& lookAndFeel);
    ~KeyCommandsWindow() override;

    void setSettingsFile(const juce::File& file);
    juce::File getSettingsFile() const;

    /** Assigns one key. Returns false and fills warning for a conflict or a bad key. */
    bool remap(const juce::String& commandId, const juce::KeyPress& key,
               juce::String* warning = nullptr);
    /** Drops the mapping, so the catalog shortcut returns. */
    bool clearMapping(const juce::String& commandId, juce::String* warning = nullptr);

    /** The command whose effective key is key, ignoring ignoreId, or empty. */
    static juce::String findConflict(const commands::CommandRegistry& registry,
                                     const juce::KeyPress& key,
                                     const juce::String& ignoreId = {});

    bool saveMappings(juce::String* warning = nullptr);
    bool loadMappings(juce::String* warning = nullptr);

    juce::var exportMappingsJson() const;
    bool importMappingsJson(const juce::var& mappings, juce::String* warning = nullptr);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;

    /** Test hooks. */
    int getRowCountForTest() const noexcept { return static_cast<int>(rows.size()); }
    juce::String getRowCommandIdForTest(int row) const;
    juce::String getRowShortcutTextForTest(int row) const;
    juce::String getStatusTextForTest() const;
    void selectRowForTest(int row);
    void beginKeyCaptureForTest();

    /** Called after a mapping changes, so the host can refresh menus. */
    std::function<void()> onMappingsChanged;

private:
    struct Row {
        juce::String id;
        juce::String label;
        juce::String category;
        juce::String shortcut;
    };

    void rebuildRows();
    void refreshTable();
    void setStatus(const juce::String& text);
    /** The next key press becomes the selected command's key. */
    void beginKeyCapture();
    void assignCapturedKey(const juce::KeyPress& key);
    Row* getSelectedRow();

    int getNumRows() override;
    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height,
                            bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height,
                   bool rowIsSelected) override;
    void cellDoubleClicked(int rowNumber, int columnId, const juce::MouseEvent& event) override;
    void selectedRowsChanged(int lastRowSelected) override;

    commands::CommandRegistry& registry;
    juce::File settingsFile;
    NormaLookAndFeel& laf;

    juce::TextEditor search;
    juce::TableListBox table;
    juce::Label statusLabel;
    juce::TextButton assignButton { "Change" };
    juce::TextButton clearButton { "Reset key" };
    juce::TextButton importButton { "Import..." };
    juce::TextButton exportButton { "Export..." };

    std::vector<Row> rows;
    int selectedRow = 0;
    bool capturingKey = false;
    juce::String statusText;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyCommandsWindow)
};

} // namespace kantus
