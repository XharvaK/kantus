#include "ui/KeyCommandsWindow.h"

namespace kantus {

KeyCommandsWindow::KeyCommandsWindow(commands::CommandRegistry& registryToUse,
                                     juce::File file,
                                     NormaLookAndFeel& lookAndFeel)
    : registry(registryToUse),
      settingsFile(std::move(file)),
      laf(lookAndFeel)
{
    juce::ignoreUnused(laf);
}

KeyCommandsWindow::~KeyCommandsWindow() = default;

void KeyCommandsWindow::setSettingsFile(const juce::File& file)
{
    settingsFile = file;
}

juce::File KeyCommandsWindow::getSettingsFile() const
{
    return settingsFile;
}

bool KeyCommandsWindow::remap(const juce::String&, const juce::KeyPress&, juce::String* warning)
{
    if (warning != nullptr)
        *warning = "Not implemented.";

    return false;
}

bool KeyCommandsWindow::clearMapping(const juce::String&, juce::String* warning)
{
    if (warning != nullptr)
        *warning = "Not implemented.";

    return false;
}

juce::String KeyCommandsWindow::findConflict(const commands::CommandRegistry&,
                                             const juce::KeyPress&, const juce::String&)
{
    return {};
}

bool KeyCommandsWindow::saveMappings(juce::String* warning)
{
    if (warning != nullptr)
        *warning = "Not implemented.";

    return false;
}

bool KeyCommandsWindow::loadMappings(juce::String* warning)
{
    if (warning != nullptr)
        *warning = "Not implemented.";

    return false;
}

juce::var KeyCommandsWindow::exportMappingsJson() const
{
    return {};
}

bool KeyCommandsWindow::importMappingsJson(const juce::var&, juce::String* warning)
{
    if (warning != nullptr)
        *warning = "Not implemented.";

    return false;
}

void KeyCommandsWindow::paint(juce::Graphics&)
{
}

void KeyCommandsWindow::resized()
{
}

bool KeyCommandsWindow::keyPressed(const juce::KeyPress&)
{
    return false;
}

juce::String KeyCommandsWindow::getRowCommandIdForTest(int) const
{
    return {};
}

juce::String KeyCommandsWindow::getRowShortcutTextForTest(int) const
{
    return {};
}

juce::String KeyCommandsWindow::getStatusTextForTest() const
{
    return statusText;
}

void KeyCommandsWindow::selectRowForTest(int row)
{
    selectedRow = row;
}

void KeyCommandsWindow::beginKeyCaptureForTest()
{
    capturingKey = true;
}

void KeyCommandsWindow::rebuildRows()
{
}

void KeyCommandsWindow::refreshTable()
{
}

void KeyCommandsWindow::setStatus(const juce::String& text)
{
    statusText = text;
}

void KeyCommandsWindow::assignCapturedKey(const juce::KeyPress&)
{
}

KeyCommandsWindow::Row* KeyCommandsWindow::getSelectedRow()
{
    return nullptr;
}

int KeyCommandsWindow::getNumRows()
{
    return static_cast<int>(rows.size());
}

void KeyCommandsWindow::paintRowBackground(juce::Graphics&, int, int, int, bool)
{
}

void KeyCommandsWindow::paintCell(juce::Graphics&, int, int, int, int, bool)
{
}

} // namespace kantus
