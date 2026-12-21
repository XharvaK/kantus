#include "ui/PluginManagerWindow.h"

#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr float kRowsPerWheelUnit = 8.0f;

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

int titleStripHeight() noexcept
{
    return px(norma::core::space::s32);
}

int rowHeight() noexcept
{
    return px(norma::core::space::s32 + norma::core::space::s8);
}

int actionWidth() noexcept
{
    return px(norma::core::space::s48);
}

int actionGap() noexcept
{
    return px(norma::core::space::s8);
}

juce::String latencyText(int samples)
{
    if (samples < 0)
        return "Not measured";

    return juce::String(samples) + " smp";
}

juce::String statusWord(const PluginHostManager::ManagedPlugin& entry)
{
    if (! entry.enabled)
        return "Disabled";
    if (entry.hidden)
        return "Hidden";
    return "Enabled";
}

juce::uint32 statusColour(const PluginHostManager::ManagedPlugin& entry,
                          const norma::kantus::ThemeColors& theme)
{
    if (! entry.enabled)
        return theme.status_failed;
    if (entry.hidden)
        return theme.status_idle;
    return theme.status_done;
}

} // namespace

PluginManagerWindow::PluginManagerWindow(PluginHostManager& hostToUse,
                                         NormaLookAndFeel& lookAndFeelToUse)
    : host(hostToUse),
      laf(lookAndFeelToUse)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    setSize(px(norma::core::space::s48 * 20.0f), px(norma::core::space::s48 * 12.5f));

    rescanAllButton.onClick = [this] { rescanAll(); };
    showHiddenButton.onClick = [this] {
        showHidden = ! showHidden;
        showHiddenButton.setButtonText(showHidden ? "Hide Hidden" : "Show Hidden");
        useTestEntries = false;
        refresh();
    };

    addAndMakeVisible(rescanAllButton);
    addAndMakeVisible(showHiddenButton);

    refresh();
}

PluginManagerWindow::~PluginManagerWindow()
{
    setLookAndFeel(nullptr);
}

void PluginManagerWindow::lookAndFeelChanged()
{
    repaint();
}

void PluginManagerWindow::visibilityChanged()
{
    if (isVisible())
        refresh();
}

void PluginManagerWindow::refresh()
{
    if (! useTestEntries)
        entries = host.getManagedPlugins(showHidden);

    selectedRow = juce::jlimit(0, juce::jmax(0, getRowCount() - 1), selectedRow);
    clampFirstVisibleRow();
    repaint();
}

void PluginManagerWindow::setEntriesForTest(std::vector<PluginHostManager::ManagedPlugin> newEntries)
{
    useTestEntries = true;
    entries = std::move(newEntries);
    selectedRow = 0;
    firstVisibleRow = 0;

    // Keep the toolbar label honest when the fixture includes hidden rows.
    showHidden = std::any_of(entries.begin(), entries.end(),
                             [](const PluginHostManager::ManagedPlugin& entry) { return entry.hidden; });
    showHiddenButton.setButtonText(showHidden ? "Hide Hidden" : "Show Hidden");
    clampFirstVisibleRow();
    repaint();
}

void PluginManagerWindow::clampFirstVisibleRow()
{
    const int maxFirst = juce::jmax(0, getRowCount() - getVisibleRowCount());
    firstVisibleRow = juce::jlimit(0, maxFirst, firstVisibleRow);
}

int PluginManagerWindow::getVisibleRowCount() const
{
    return juce::jmax(1, rowsBounds.getHeight() / juce::jmax(1, rowHeight()));
}

juce::String PluginManagerWindow::getRowText(int row) const
{
    if (row < 0 || row >= getRowCount())
        return {};

    const auto& entry = entries[static_cast<std::size_t>(row)];
    auto text = entry.name + " | " + entry.vendor + " | " + entry.category + " | "
                + latencyText(entry.latencySamples) + " | " + statusWord(entry);

    if (! entry.enabled && entry.disabledReason.isNotEmpty())
        text += " | " + entry.disabledReason;

    return text;
}

PluginManagerWindow::Columns PluginManagerWindow::getColumns(int width) const
{
    Columns columns;
    columns.actions = actionWidth() * 3 + actionGap() * 2;
    columns.latency = px(norma::core::space::s48 * 1.7f);

    // Rows paint inside an s8 inset on both sides, so the text columns must fit that
    // inner width or the status column overflows by the inset.
    const int innerWidth = juce::jmax(0, width - px(norma::core::space::s8) * 2);
    const int remaining = juce::jmax(0, innerWidth - columns.actions - columns.latency);
    columns.name = remaining * 36 / 100;
    columns.vendor = remaining * 22 / 100;
    columns.category = remaining * 18 / 100;
    columns.status = remaining - columns.name - columns.vendor - columns.category;
    return columns;
}

juce::Rectangle<int> PluginManagerWindow::getRowBounds(int row) const
{
    return { rowsBounds.getX(),
             rowsBounds.getY() + (row - firstVisibleRow) * rowHeight(),
             rowsBounds.getWidth(),
             rowHeight() };
}

juce::Rectangle<int> PluginManagerWindow::getActionBounds(int row, RowAction action) const
{
    auto rowBounds = getRowBounds(row);
    auto actions = rowBounds.removeFromRight(getColumns(rowsBounds.getWidth()).actions);

    const int top = actions.getCentreY() - px(norma::core::size::controlSm) / 2;
    const int index = action == RowAction::rescan ? 0 : (action == RowAction::enable ? 1 : 2);

    return { actions.getX() + index * (actionWidth() + actionGap()),
             top,
             actionWidth(),
             px(norma::core::size::controlSm) };
}

int PluginManagerWindow::getRowAt(int y) const
{
    if (! rowsBounds.contains(rowsBounds.getX() + 1, y))
        return -1;

    const int row = firstVisibleRow + (y - rowsBounds.getY()) / juce::jmax(1, rowHeight());
    return (row >= 0 && row < getRowCount()) ? row : -1;
}

void PluginManagerWindow::rescanAll()
{
    if (host.isScanning()) {
        setStatus("A VST3 scan is already running.");
        return;
    }

    useTestEntries = false;
    rescanAllButton.setEnabled(false);
    setStatus("Scanning VST3 plugins...");

    juce::Component::SafePointer<PluginManagerWindow> safeThis(this);
    host.startAsyncScan([safeThis](int count, bool complete) {
        if (safeThis == nullptr)
            return;

        if (complete) {
            safeThis->rescanAllButton.setEnabled(true);
            safeThis->useTestEntries = false;
            safeThis->setStatus("Scan finished: " + juce::String(count)
                                + (count == 1 ? " plugin." : " plugins."));
            safeThis->refresh();
        }
    });
}

void PluginManagerWindow::setStatus(juce::String message)
{
    statusMessage = std::move(message);
    repaint();
}

bool PluginManagerWindow::triggerRowAction(int row, RowAction action)
{
    if (row < 0 || row >= getRowCount())
        return false;

    auto entry = entries[static_cast<std::size_t>(row)];
    const juce::File file(entry.fileOrIdentifier);

    if (action == RowAction::hide) {
        if (! host.setManagedPluginHidden(entry.fileOrIdentifier, ! entry.hidden))
            return false;

        setStatus((entry.hidden ? "Showing " : "Hiding ") + entry.name + ".");
        useTestEntries = false;
        refresh();
        return true;
    }

    if (action == RowAction::enable && entry.enabled)
        return false;

    if (entry.fileOrIdentifier.isEmpty() || ! file.exists()) {
        setStatus("The plugin file for " + entry.name + " is missing.");
        return false;
    }

    if (action == RowAction::enable) {
        juce::String error;

        if (! host.setManagedPluginEnabled(entry.fileOrIdentifier, &error)) {
            setStatus(error.isNotEmpty() ? error : "The plugin could not be re-enabled.");
            return false;
        }
    }

    juce::Component::SafePointer<PluginManagerWindow> safeThis(this);
    const auto name = entry.name;

    if (! host.startAsyncManagedPluginRescan(
            file, [safeThis, name](int typesFound, juce::String message) {
                if (safeThis == nullptr)
                    return;

                if (typesFound < 0) {
                    safeThis->setStatus("Rescan failed: "
                                        + (message.isNotEmpty() ? message
                                                                : juce::String("unknown error")));
                } else {
                    safeThis->setStatus("Rescanned " + name + ": " + juce::String(typesFound)
                                        + (typesFound == 1 ? " type." : " types."));
                }

                safeThis->useTestEntries = false;
                safeThis->refresh();
            })) {
        setStatus("A plugin rescan is already running.");
        return false;
    }

    setStatus("Rescanning " + entry.name + "...");
    return true;
}

void PluginManagerWindow::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));

    auto titleStrip = getLocalBounds().removeFromTop(titleStripHeight());
    g.setColour(NormaLookAndFeel::colour(theme.surface_raised));
    g.fillRect(titleStrip);
    g.setColour(NormaLookAndFeel::colour(theme.text_primary));
    g.setFont(laf.makeFont(norma::core::text::title));
    g.drawText("Plugin Manager",
               titleStrip.reduced(px(norma::core::space::s16), 0),
               juce::Justification::centredLeft, true);

    g.setColour(NormaLookAndFeel::colour(theme.line_edge));
    g.drawRect(getLocalBounds(), px(norma::core::border::width));

    if (entries.empty()) {
        auto area = rowsBounds.withSizeKeepingCentre(rowsBounds.getWidth(),
                                                     px(norma::core::space::s48));
        g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawText("No VST3 plugins have been scanned yet.",
                   area.removeFromTop(px(norma::core::space::s24)),
                   juce::Justification::centred, true);
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText("Rescan All to look again.",
                   area,
                   juce::Justification::centred, true);
    } else {
        const auto columns = getColumns(rowsBounds.getWidth());
        auto headerArea = rowsBounds.translated(0, -px(norma::core::space::s24))
                              .withHeight(px(norma::core::space::s24));
        headerArea.removeFromLeft(px(norma::core::space::s8));

        g.setFont(laf.makeFont(norma::core::text::label));
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.drawText("Plugin",
                   headerArea.removeFromLeft(columns.name).reduced(px(norma::core::space::s4), 0),
                   juce::Justification::centredLeft, false);
        g.drawText("Vendor",
                   headerArea.removeFromLeft(columns.vendor).reduced(px(norma::core::space::s4), 0),
                   juce::Justification::centredLeft, false);
        g.drawText("Category",
                   headerArea.removeFromLeft(columns.category).reduced(px(norma::core::space::s4), 0),
                   juce::Justification::centredLeft, false);
        g.drawText("Latency",
                   headerArea.removeFromLeft(columns.latency).reduced(px(norma::core::space::s4), 0),
                   juce::Justification::centredLeft, false);
        g.drawText("Status",
                   headerArea.reduced(px(norma::core::space::s4), 0),
                   juce::Justification::centredLeft, false);

        const int visible = getVisibleRowCount();

        for (int row = firstVisibleRow; row < getRowCount() && row < firstVisibleRow + visible; ++row) {
            const auto& entry = entries[static_cast<std::size_t>(row)];
            auto rowBounds = getRowBounds(row);
            const bool isHovered = row == hoverRow;
            const bool isSelected = row == selectedRow;

            g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
            g.fillRect(rowBounds);

            if (isSelected || isHovered) {
                g.setColour(NormaLookAndFeel::colour(isSelected ? theme.state_selected
                                                                : theme.state_hover));
                g.fillRect(rowBounds);
            }

            g.setColour(NormaLookAndFeel::colour(theme.line_divider));
            g.fillRect(rowBounds.getX(), rowBounds.getBottom() - px(norma::core::border::width),
                       rowBounds.getWidth(), px(norma::core::border::width));

            auto area = rowBounds.reduced(px(norma::core::space::s8), 0);

            g.setFont(laf.makeFont(norma::core::text::body));
            g.setColour(NormaLookAndFeel::colour(entry.hidden ? theme.text_tertiary
                                                              : theme.text_primary));
            text_fit::drawSingleLine(g, entry.name.isNotEmpty() ? entry.name : entry.fileOrIdentifier,
                                     area.removeFromLeft(columns.name).reduced(px(norma::core::space::s4), 0),
                                     juce::Justification::centredLeft, true);

            g.setFont(laf.makeFont(norma::core::text::label));
            g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
            g.drawText(entry.vendor.isNotEmpty() ? entry.vendor : juce::String("Unknown vendor"),
                       area.removeFromLeft(columns.vendor).reduced(px(norma::core::space::s4), 0),
                       juce::Justification::centredLeft, true);
            g.drawText(entry.category.isNotEmpty() ? entry.category : juce::String("Uncategorised"),
                       area.removeFromLeft(columns.category).reduced(px(norma::core::space::s4), 0),
                       juce::Justification::centredLeft, true);
            g.setColour(NormaLookAndFeel::colour(entry.latencySamples >= 0 ? theme.text_secondary
                                                                           : theme.text_tertiary));
            g.drawText(latencyText(entry.latencySamples),
                       area.removeFromLeft(columns.latency).reduced(px(norma::core::space::s4), 0),
                       juce::Justification::centredLeft, true);

            auto statusArea = area.removeFromLeft(columns.status).reduced(px(norma::core::space::s4), 0);
            auto statusLine = statusArea.removeFromTop(rowHeight() / 2);
            auto dot = statusLine.removeFromLeft(px(norma::core::space::s8))
                           .withSizeKeepingCentre(px(norma::core::space::s6),
                                                  px(norma::core::space::s6));
            g.setColour(NormaLookAndFeel::colour(statusColour(entry, theme)));
            g.fillEllipse(dot.toFloat());
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawText(statusWord(entry), statusLine, juce::Justification::centredLeft, false);

            if (! entry.enabled) {
                g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
                text_fit::drawSingleLine(g, entry.disabledReason, statusArea,
                                         juce::Justification::centredLeft, false);
            } else if (entry.hidden) {
                g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
                g.drawText("Not in plugin browsers", statusArea,
                           juce::Justification::centredLeft, true);
            }

            for (auto action : { RowAction::rescan, RowAction::enable, RowAction::hide }) {
                const auto bounds = getActionBounds(row, action);
                const bool enabledAction = action != RowAction::enable || ! entry.enabled;

                g.setColour(NormaLookAndFeel::colour(isHovered ? theme.state_hover
                                                               : theme.surface_sunken));
                g.fillRoundedRectangle(bounds.toFloat(), norma::core::radius::sm);
                g.setColour(NormaLookAndFeel::colour(theme.line_edge));
                g.drawRoundedRectangle(bounds.toFloat(), norma::core::radius::sm,
                                       px(norma::core::border::width));

                juce::String label = "Rescan";

                if (action == RowAction::enable)
                    label = entry.enabled ? "Enabled" : "Enable";
                else if (action == RowAction::hide)
                    label = entry.hidden ? "Show" : "Hide";

                g.setFont(laf.makeFont(norma::core::text::label));
                g.setColour(NormaLookAndFeel::colour(enabledAction ? theme.text_secondary
                                                                   : theme.text_disabled));
                g.drawText(label, bounds, juce::Justification::centred, false);
            }
        }
    }

    auto statusArea = getLocalBounds().reduced(px(norma::core::space::s16))
                          .removeFromBottom(px(norma::core::space::s24));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));

    juce::String summary = statusMessage;
    int enabledCount = 0;
    int disabledCount = 0;
    int hiddenCount = 0;

    for (const auto& entry : entries) {
        if (entry.enabled)
            ++enabledCount;
        else
            ++disabledCount;
        if (entry.hidden)
            ++hiddenCount;
    }

    if (summary.isEmpty()) {
        summary = juce::String(enabledCount) + (enabledCount == 1 ? " plugin enabled, "
                                                                  : " plugins enabled, ")
                  + juce::String(disabledCount) + " disabled";

        if (hiddenCount > 0)
            summary += ", " + juce::String(hiddenCount) + " hidden.";
    }

    g.drawText(summary, statusArea, juce::Justification::centredLeft, true);
}

void PluginManagerWindow::resized()
{
    auto content = getLocalBounds();
    content.removeFromTop(titleStripHeight());
    content = content.reduced(px(norma::core::space::s16));

    auto toolbar = content.removeFromTop(px(norma::core::size::controlMd));
    rescanAllButton.setBounds(toolbar.removeFromLeft(px(norma::core::space::s48 * 2.5f)));
    showHiddenButton.setBounds(toolbar.removeFromRight(px(norma::core::space::s48 * 2.5f)));

    content.removeFromTop(px(norma::core::space::s8));
    content.removeFromTop(px(norma::core::space::s24));
    content.removeFromBottom(px(norma::core::space::s24));
    content.removeFromBottom(px(norma::core::space::s4));

    rowsBounds = content;
    clampFirstVisibleRow();
}

void PluginManagerWindow::mouseDown(const juce::MouseEvent& event)
{
    if (! event.mods.isLeftButtonDown() || event.mods.isPopupMenu())
        return;

    grabKeyboardFocus();

    const int row = getRowAt(event.getPosition().y);

    if (row < 0)
        return;

    selectedRow = row;

    for (auto action : { RowAction::rescan, RowAction::enable, RowAction::hide }) {
        if (getActionBounds(row, action).contains(event.getPosition())) {
            triggerRowAction(row, action);
            repaint();
            return;
        }
    }

    repaint();
}

void PluginManagerWindow::mouseMove(const juce::MouseEvent& event)
{
    const int row = getRowAt(event.getPosition().y);

    if (row != hoverRow) {
        hoverRow = row;
        repaint();
    }
}

void PluginManagerWindow::mouseExit(const juce::MouseEvent&)
{
    if (hoverRow != -1) {
        hoverRow = -1;
        repaint();
    }
}

void PluginManagerWindow::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    const int rows = juce::jmax(1, juce::roundToInt(std::abs(wheel.deltaY) * kRowsPerWheelUnit));
    firstVisibleRow += wheel.deltaY > 0.0f ? -rows : rows;
    clampFirstVisibleRow();
    repaint();
}

bool PluginManagerWindow::keyPressed(const juce::KeyPress& key)
{
    const int keyCode = key.getKeyCode();

    if (keyCode == juce::KeyPress::upKey || keyCode == juce::KeyPress::downKey) {
        const int step = keyCode == juce::KeyPress::upKey ? -1 : 1;
        selectedRow = juce::jlimit(0, juce::jmax(0, getRowCount() - 1), selectedRow + step);

        if (selectedRow < firstVisibleRow)
            firstVisibleRow = selectedRow;
        else if (selectedRow >= firstVisibleRow + getVisibleRowCount())
            firstVisibleRow = selectedRow - getVisibleRowCount() + 1;

        clampFirstVisibleRow();
        repaint();
        return true;
    }

    if (keyCode == juce::KeyPress::homeKey) {
        selectedRow = 0;
        firstVisibleRow = 0;
        repaint();
        return true;
    }

    if (keyCode == juce::KeyPress::endKey) {
        selectedRow = juce::jmax(0, getRowCount() - 1);
        firstVisibleRow = juce::jmax(0, getRowCount() - getVisibleRowCount());
        clampFirstVisibleRow();
        repaint();
        return true;
    }

    return false;
}

juce::Image PluginManagerWindow::renderPreview(int width, int height)
{
    setSize(width, height);
    return createComponentSnapshot(getLocalBounds(), true, 1.0f);
}

} // namespace kantus
