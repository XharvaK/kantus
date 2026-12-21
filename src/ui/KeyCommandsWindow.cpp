#include "ui/KeyCommandsWindow.h"

#include "engine/UserSettingsStore.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr const char* kSettingsTag = "KEY_MAPPINGS";
constexpr const char* kMappingTag = "MAPPING";
constexpr const char* kCommandAttribute = "command";
constexpr const char* kKeyAttribute = "key";

int panePx(float value)
{
    return static_cast<int>(std::lround(value));
}

juce::String commandLabel(const commands::CommandRegistry& registry, const juce::String& id)
{
    if (const auto* spec = registry.find(id))
        return spec->label;

    return id;
}

} // namespace

KeyCommandsWindow::KeyCommandsWindow(commands::CommandRegistry& registryToUse,
                                     juce::File file,
                                     NormaLookAndFeel& lookAndFeel)
    : registry(registryToUse),
      settingsFile(std::move(file)),
      laf(lookAndFeel)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);

    titleLabel.setText("Key Commands", juce::dontSendNotification);
    titleLabel.setFont(laf.makeFont(norma::core::text::title));
    titleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_primary));
    addAndMakeVisible(titleLabel);

    search.setTextToShowWhenEmpty("Search commands", NormaLookAndFeel::colour(laf.theme().text_tertiary));
    search.setFont(laf.makeFont(norma::core::text::label));
    search.setColour(juce::TextEditor::backgroundColourId,
                     NormaLookAndFeel::colour(laf.theme().surface_overlay));
    search.setColour(juce::TextEditor::textColourId,
                     NormaLookAndFeel::colour(laf.theme().text_primary));
    search.setColour(juce::TextEditor::outlineColourId,
                     NormaLookAndFeel::colour(laf.theme().line_edge));
    search.setColour(juce::TextEditor::focusedOutlineColourId,
                     NormaLookAndFeel::colour(laf.theme().accent_fill));
    search.onTextChange = [this] { rebuildRows(); };
    addAndMakeVisible(search);

    table.setModel(this);
    table.setHeaderHeight(panePx(norma::core::size::controlSm));
    table.setRowHeight(panePx(norma::core::size::row));
    table.setColour(juce::TableListBox::backgroundColourId,
                    NormaLookAndFeel::colour(laf.theme().surface_base));
    table.setColour(juce::TableListBox::outlineColourId,
                    NormaLookAndFeel::colour(laf.theme().line_edge));
    table.getHeader().addColumn("Command", 1, 300, 160, -1, juce::TableHeaderComponent::defaultFlags);
    table.getHeader().addColumn("Category", 2, 120, 80, -1, juce::TableHeaderComponent::defaultFlags);
    table.getHeader().addColumn("Shortcut", 3, 180, 100, -1, juce::TableHeaderComponent::defaultFlags);
    table.getHeader().setStretchToFitActive(true);
    addAndMakeVisible(table);

    statusLabel.setFont(laf.makeFont(norma::core::text::label));
    statusLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_tertiary));
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(statusLabel);

    assignButton.setTooltip("Assign a new key to the selected command");
    assignButton.onClick = [this] {
        if (getSelectedRow() == nullptr) {
            setStatus("Select a command first.");
            return;
        }

        capturingKey = true;
        grabKeyboardFocus();
        setStatus("Press a key for " + commandLabel(registry, getSelectedRow()->id) + ".");
    };
    addAndMakeVisible(assignButton);

    clearButton.setTooltip("Return the selected command to its catalog shortcut");
    clearButton.onClick = [this] {
        auto* row = getSelectedRow();
        if (row == nullptr) {
            setStatus("Select a command first.");
            return;
        }

        juce::String warning;
        if (! clearMapping(row->id, &warning)) {
            setStatus(warning);
            return;
        }

        rebuildRows();
    };
    addAndMakeVisible(clearButton);

    importButton.setTooltip("Load key mappings from a JSON file");
    importButton.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Import Key Commands",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                .getChildFile("Kantus-KeyCommands.json"),
            "*.json");

        juce::Component::SafePointer<KeyCommandsWindow> safe(this);
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode
                                     | juce::FileBrowserComponent::canSelectFiles,
                                 [safe](const juce::FileChooser& chooser) {
                                     if (safe == nullptr)
                                         return;

                                     const auto file = chooser.getResult();
                                     if (file == juce::File{})
                                         return;

                                     const auto parsed = juce::JSON::parse(file);
                                     juce::String warning;

                                     if (safe->importMappingsJson(parsed, &warning))
                                         safe->setStatus("Imported " + file.getFileName() + ".");
                                     else
                                         safe->setStatus(warning);
                                 });
    };
    addAndMakeVisible(importButton);

    exportButton.setTooltip("Save the key mappings as a JSON file");
    exportButton.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Export Key Commands",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                .getChildFile("Kantus-KeyCommands.json"),
            "*.json");

        juce::Component::SafePointer<KeyCommandsWindow> safe(this);
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode
                                     | juce::FileBrowserComponent::canSelectFiles
                                     | juce::FileBrowserComponent::warnAboutOverwriting,
                                 [safe](const juce::FileChooser& chooser) {
                                     if (safe == nullptr)
                                         return;

                                     const auto file = chooser.getResult();
                                     if (file == juce::File{})
                                         return;

                                     if (file.replaceWithText(juce::JSON::toString(
                                             safe->exportMappingsJson(), true)))
                                         safe->setStatus("Exported " + file.getFileName() + ".");
                                     else
                                         safe->setStatus("The mappings could not be written.");
                                 });
    };
    addAndMakeVisible(exportButton);

    rebuildRows();
}

KeyCommandsWindow::~KeyCommandsWindow()
{
    table.setModel(nullptr);
    setLookAndFeel(nullptr);
}

void KeyCommandsWindow::setSettingsFile(const juce::File& file)
{
    settingsFile = file;
}

juce::File KeyCommandsWindow::getSettingsFile() const
{
    return settingsFile;
}

bool KeyCommandsWindow::remap(const juce::String& commandId, const juce::KeyPress& key,
                              juce::String* warning)
{
    auto fail = [warning](const juce::String& message) {
        if (warning != nullptr)
            *warning = message;

        return false;
    };

    if (registry.find(commandId) == nullptr)
        return fail("That command is not in the registry.");

    if (key.getKeyCode() == 0)
        return fail("That key cannot be assigned.");

    const auto conflict = findConflict(registry, key, commandId);

    if (conflict.isNotEmpty())
        return fail(commands::CommandRegistry::keyPressToText(key) + " is already used by "
                    + commandLabel(registry, conflict) + ".");

    if (! registry.setKeyMapping(commandId, key))
        return fail("The key could not be assigned to "
                    + commandLabel(registry, commandId) + ".");

    const auto assigned = commands::CommandRegistry::keyPressToText(key) + " assigned to "
                          + commandLabel(registry, commandId) + ".";

    juce::String saveWarning;
    if (saveMappings(&saveWarning))
        setStatus(assigned);
    else
        setStatus(assigned + " " + saveWarning);

    rebuildRows();

    if (onMappingsChanged)
        onMappingsChanged();

    if (warning != nullptr)
        warning->clear();

    return true;
}

bool KeyCommandsWindow::clearMapping(const juce::String& commandId, juce::String* warning)
{
    auto fail = [warning](const juce::String& message) {
        if (warning != nullptr)
            *warning = message;

        return false;
    };

    if (registry.find(commandId) == nullptr)
        return fail("That command is not in the registry.");

    if (! registry.clearKeyMapping(commandId))
        return fail("That command already uses its catalog shortcut.");

    setStatus(commandLabel(registry, commandId) + " returned to its catalog shortcut.");
    saveMappings(nullptr);
    rebuildRows();

    if (onMappingsChanged)
        onMappingsChanged();

    return true;
}

juce::String KeyCommandsWindow::findConflict(const commands::CommandRegistry& registry,
                                             const juce::KeyPress& key,
                                             const juce::String& ignoreId)
{
    if (key.getKeyCode() == 0)
        return {};

    const auto mappings = registry.exportKeyMappings();
    auto* mapped = mappings.getDynamicObject();

    for (const auto& spec : registry.all()) {
        if (spec.id == ignoreId)
            continue;

        if (mapped != nullptr && mapped->hasProperty(spec.id)) {
            if (registry.keyMappingFor(spec.id) == key)
                return spec.id;

            continue;
        }

        for (const auto& shortcut : spec.shortcuts)
            if (shortcut == key)
                return spec.id;
    }

    return {};
}

bool KeyCommandsWindow::saveMappings(juce::String* warning)
{
    if (settingsFile == juce::File{}) {
        if (warning != nullptr)
            *warning = "No settings file is set.";

        return false;
    }

    const auto mappings = registry.exportKeyMappings();
    auto* object = mappings.getDynamicObject();

    const bool saved = UserSettingsStore::updateChild(
        settingsFile, kSettingsTag, [object](juce::XmlElement& child) {
            child.deleteAllChildElements();
            child.setAttribute("version", 1);

            if (object == nullptr)
                return;

            for (const auto& property : object->getProperties()) {
                auto* entry = child.createNewChildElement(kMappingTag);
                entry->setAttribute(kCommandAttribute, property.name.toString());
                entry->setAttribute(kKeyAttribute, property.value.toString());
            }
        });

    if (! saved && warning != nullptr)
        *warning = "The settings file could not be written.";

    return saved;
}

bool KeyCommandsWindow::loadMappings(juce::String* warning)
{
    if (settingsFile == juce::File{}) {
        if (warning != nullptr)
            *warning = "No settings file is set.";

        return false;
    }

    auto object = std::make_unique<juce::DynamicObject>();
    const auto child = UserSettingsStore::readChildCopy(settingsFile, kSettingsTag);

    if (child != nullptr)
        for (auto* entry : child->getChildIterator())
            if (entry->hasTagName(kMappingTag))
                object->setProperty(entry->getStringAttribute(kCommandAttribute),
                                    entry->getStringAttribute(kKeyAttribute));

    if (! registry.importKeyMappings(juce::var(object.release()))) {
        if (warning != nullptr)
            *warning = "The saved mappings name an unknown command or a conflicting key.";

        return false;
    }

    setStatus("Key mappings loaded.");
    rebuildRows();

    if (onMappingsChanged)
        onMappingsChanged();

    return true;
}

juce::var KeyCommandsWindow::exportMappingsJson() const
{
    return registry.exportKeyMappings();
}

bool KeyCommandsWindow::importMappingsJson(const juce::var& mappings, juce::String* warning)
{
    if (! registry.importKeyMappings(mappings)) {
        if (warning != nullptr)
            *warning = "The file names an unknown command or a conflicting key.";

        return false;
    }

    setStatus("Key mappings imported.");
    saveMappings(nullptr);
    rebuildRows();

    if (onMappingsChanged)
        onMappingsChanged();

    return true;
}

void KeyCommandsWindow::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));
    g.setColour(NormaLookAndFeel::colour(theme.line_edge));
    g.drawRect(getLocalBounds(), panePx(norma::core::border::width));
}

void KeyCommandsWindow::resized()
{
    auto area = getLocalBounds().reduced(panePx(norma::core::space::s12));

    auto title = area.removeFromTop(panePx(norma::core::space::s32));
    titleLabel.setBounds(title);

    area.removeFromTop(panePx(norma::core::space::s4));
    search.setBounds(area.removeFromTop(panePx(norma::core::size::controlMd)));
    area.removeFromTop(panePx(norma::core::space::s8));

    auto buttons = area.removeFromBottom(panePx(norma::core::size::controlMd));
    area.removeFromBottom(panePx(norma::core::space::s6));
    statusLabel.setBounds(area.removeFromBottom(panePx(norma::core::space::s16)));
    area.removeFromBottom(panePx(norma::core::space::s6));

    const int buttonWidth = panePx(norma::core::space::s48 * 2.0f + norma::core::space::s8);
    const int gap = panePx(norma::core::space::s6);
    assignButton.setBounds(buttons.removeFromLeft(buttonWidth));
    buttons.removeFromLeft(gap);
    clearButton.setBounds(buttons.removeFromLeft(buttonWidth));
    buttons.removeFromLeft(gap);
    buttons.removeFromRight(0);
    exportButton.setBounds(buttons.removeFromRight(buttonWidth));
    buttons.removeFromRight(gap);
    importButton.setBounds(buttons.removeFromRight(buttonWidth));

    table.setBounds(area);
}

bool KeyCommandsWindow::keyPressed(const juce::KeyPress& key)
{
    if (! capturingKey)
        return false;

    if (key.getKeyCode() == juce::KeyPress::escapeKey) {
        capturingKey = false;
        setStatus("Assign cancelled.");
        return true;
    }

    if (key.getKeyCode() == 0)
        return false;

    capturingKey = false;
    assignCapturedKey(key);
    return true;
}

juce::String KeyCommandsWindow::getRowCommandIdForTest(int row) const
{
    if (row < 0 || row >= static_cast<int>(rows.size()))
        return {};

    return rows[static_cast<std::size_t>(row)].id;
}

juce::String KeyCommandsWindow::getRowShortcutTextForTest(int row) const
{
    if (row < 0 || row >= static_cast<int>(rows.size()))
        return {};

    return rows[static_cast<std::size_t>(row)].shortcut;
}

juce::String KeyCommandsWindow::getStatusTextForTest() const
{
    return statusText;
}

void KeyCommandsWindow::selectRowForTest(int row)
{
    if (rows.empty())
        return;

    selectedRow = juce::jlimit(0, static_cast<int>(rows.size()) - 1, row);
    table.selectRow(selectedRow);
}

void KeyCommandsWindow::beginKeyCaptureForTest()
{
    capturingKey = true;
}

void KeyCommandsWindow::rebuildRows()
{
    const auto previous = selectedRow >= 0 && selectedRow < static_cast<int>(rows.size())
                              ? rows[static_cast<std::size_t>(selectedRow)].id
                              : juce::String();
    const auto query = search.getText().trim();

    rows.clear();

    for (const auto& spec : registry.all()) {
        if (query.isNotEmpty() && ! spec.label.containsIgnoreCase(query)
            && ! spec.id.containsIgnoreCase(query) && ! spec.category.containsIgnoreCase(query))
            continue;

        Row row;
        row.id = spec.id;
        row.label = spec.label;
        row.category = spec.category;
        row.shortcut = registry.shortcutText(spec.id);
        rows.push_back(std::move(row));
    }

    int restored = -1;
    for (int row = 0; row < static_cast<int>(rows.size()); ++row)
        if (rows[static_cast<std::size_t>(row)].id == previous) {
            restored = row;
            break;
        }

    selectedRow = restored >= 0 ? restored
                                : juce::jlimit(0, juce::jmax(0, static_cast<int>(rows.size()) - 1),
                                               selectedRow);
    refreshTable();
}

void KeyCommandsWindow::refreshTable()
{
    table.updateContent();
    table.repaint();
}

void KeyCommandsWindow::setStatus(const juce::String& text)
{
    statusText = text;
    statusLabel.setText(text, juce::dontSendNotification);
}

void KeyCommandsWindow::assignCapturedKey(const juce::KeyPress& key)
{
    auto* row = getSelectedRow();

    if (row == nullptr) {
        setStatus("Select a command first.");
        return;
    }

    const auto id = row->id;
    juce::String warning;

    if (! remap(id, key, &warning))
        setStatus(warning);
}

KeyCommandsWindow::Row* KeyCommandsWindow::getSelectedRow()
{
    if (selectedRow < 0 || selectedRow >= static_cast<int>(rows.size()))
        return nullptr;

    return &rows[static_cast<std::size_t>(selectedRow)];
}

int KeyCommandsWindow::getNumRows()
{
    return static_cast<int>(rows.size());
}

void KeyCommandsWindow::paintRowBackground(juce::Graphics& g, int rowNumber, int width,
                                           int height, bool rowIsSelected)
{
    const auto& theme = laf.theme();

    if (rowIsSelected)
        g.fillAll(NormaLookAndFeel::colour(theme.state_selected));
    else if (rowNumber % 2 == 1)
        g.fillAll(NormaLookAndFeel::colour(theme.surface_overlay));
    else
        g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));

    juce::ignoreUnused(width, height);
}

void KeyCommandsWindow::paintCell(juce::Graphics& g, int rowNumber, int columnId, int width,
                                  int height, bool rowIsSelected)
{
    if (rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()))
        return;

    const auto& row = rows[static_cast<std::size_t>(rowNumber)];
    const auto& theme = laf.theme();

    juce::String text;

    switch (columnId) {
        case 1: text = row.label; break;
        case 2: text = row.category; break;
        case 3: text = row.shortcut; break;
        default: break;
    }

    if (rowIsSelected)
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
    else if (columnId == 3)
        g.setColour(NormaLookAndFeel::colour(theme.accent_text));
    else
        g.setColour(NormaLookAndFeel::colour(theme.text_secondary));

    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(text, 0, 0, width, height, juce::Justification::centredLeft, 1);
}

void KeyCommandsWindow::selectedRowsChanged(int lastRowSelected)
{
    if (lastRowSelected >= 0 && lastRowSelected < static_cast<int>(rows.size()))
        selectedRow = lastRowSelected;
}

} // namespace kantus
