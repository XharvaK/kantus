#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
 * UI-layer manager for floating VST3 / hosted plugin editor windows.
 * Uses SafeSelectable + SelectableListener to auto-close safely if the plugin
 * or its owning track is deleted/undone, applies Windows 11 dark titlebar chrome
 * + Kantus icon, and forwards global transport/undo shortcuts via KeyListener.
 */
class PluginEditorWindowManager final {
public:
    PluginEditorWindowManager();
    ~PluginEditorWindowManager();

    PluginEditorWindowManager(const PluginEditorWindowManager&) = delete;
    PluginEditorWindowManager& operator=(const PluginEditorWindowManager&) = delete;

    /** Opens or focuses a floating editor window for the given hosted plugin. */
    bool openPluginEditorWindow(te::Plugin& plugin,
                                NormaLookAndFeel& laf,
                                juce::KeyListener* globalKeyListener = nullptr);

    /** Re-applies the current appearance to every open window. Call after a live appearance switch. */
    void refreshAppearance();

    /** Closes and destroys all open floating plugin editor windows. */
    void closeAllEditorWindows();

    /** Returns the number of currently open floating plugin editor windows. */
    int getOpenWindowCount() const noexcept;

private:
    class HostedPluginWindow;

    void removeWindowForPlugin(te::EditItemID pluginId);

    std::shared_ptr<std::atomic<bool>> aliveToken { std::make_shared<std::atomic<bool>>(true) };
    std::vector<std::unique_ptr<HostedPluginWindow>> windows;
};

} // namespace kantus
