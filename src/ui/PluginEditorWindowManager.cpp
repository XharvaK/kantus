#include "ui/PluginEditorWindowManager.h"

#include "ui/WindowChromeUtils.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <algorithm>
#include <cmath>
#include <functional>

namespace kantus {

namespace {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

} // namespace

//==============================================================================
class PluginEditorWindowManager::HostedPluginWindow final : public juce::DocumentWindow,
                                                            private te::SelectableListener {
public:
    HostedPluginWindow(te::Plugin& pluginToEdit,
                       std::unique_ptr<juce::Component> content,
                       bool resizable,
                       NormaLookAndFeel& lookAndFeel,
                       juce::KeyListener* globalKeyListener,
                       std::function<void(te::EditItemID)> onCloseRequest)
        : juce::DocumentWindow(makeWindowTitle(pluginToEdit),
                               NormaLookAndFeel::colour(lookAndFeel.theme().surface_chrome),
                               juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton),
          pluginId(pluginToEdit.itemID),
          pluginRef(&pluginToEdit),
          attachedKeyListener(globalKeyListener),
          closeCallback(std::move(onCloseRequest)),
          laf(lookAndFeel)
    {
        setLookAndFeel(&lookAndFeel);
        setUsingNativeTitleBar(true);
        setContentOwned(content.release(), true);
        setResizable(resizable, resizable);

        const int minW = px(norma::core::space::s48 * 5.0f);
        const int minH = px(norma::core::space::s48 * 2.5f);
        const int w = std::max(minW, getWidth());
        const int h = std::max(minH, getHeight());
        centreWithSize(w, h);

        if (attachedKeyListener != nullptr)
            addKeyListener(attachedKeyListener);

        pluginToEdit.addSelectableListener(this);
        listening = true;

        setVisible(true);
        applyKantusWindowChrome(*this, lookAndFeel);
        toFront(true);
    }

    ~HostedPluginWindow() override
    {
        detachListeners();
        clearContentComponent();
        setLookAndFeel(nullptr);
    }

    te::EditItemID getPluginId() const noexcept { return pluginId; }

    void lookAndFeelChanged() override
    {
        // Destruction and construction both pass through here; only a window using this look is refreshed.
        if (&getLookAndFeel() != &laf)
            return;

        setBackgroundColour(NormaLookAndFeel::colour(laf.theme().surface_chrome));
        applyKantusWindowChrome(*this, laf);
    }

    void closeButtonPressed() override
    {
        requestCloseAsync();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey && escapeClosesWindow()) {
            closeButtonPressed();
            return true;
        }
        return juce::DocumentWindow::keyPressed(key);
    }

private:
    /** Escape closes the window only when focus is on the window or its content. A control inside
        the hosted plugin, such as a text field, keeps the key. */
    bool escapeClosesWindow() const
    {
        auto* focused = juce::Component::getCurrentlyFocusedComponent();
        return focused == nullptr || focused == this || focused == getContentComponent();
    }

    static juce::String makeWindowTitle(const te::Plugin& plugin)
    {
        if (auto* ownerTrack = plugin.getOwnerTrack()) {
            const auto trackName = ownerTrack->getName().trim();
            if (trackName.isNotEmpty())
                return plugin.getDisplayName() + juce::String::fromUTF8(" \xc2\xb7 ") + trackName;
        }
        return plugin.getDisplayName();
    }

    void detachListeners()
    {
        if (attachedKeyListener != nullptr) {
            removeKeyListener(attachedKeyListener);
            attachedKeyListener = nullptr;
        }

        if (listening) {
            if (auto* p = pluginRef.get())
                p->removeSelectableListener(this);
            listening = false;
        }
    }

    void requestCloseAsync()
    {
        if (closeRequested)
            return;
        closeRequested = true;

        auto cb = closeCallback;
        const auto id = pluginId;
        if (cb != nullptr) {
            if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
                juce::MessageManager::callAsync([cb = std::move(cb), id]() { cb(id); });
            } else {
                cb(id);
            }
        }
    }

    void selectableObjectChanged(te::Selectable*) override {}

    void selectableObjectAboutToBeDeleted(te::Selectable*) override
    {
        detachListeners();
        // Destroy hosted AudioProcessorEditor synchronously before its AudioPluginInstance tears down.
        clearContentComponent();
        setVisible(false);
        requestCloseAsync();
    }

    te::EditItemID pluginId;
    te::SafeSelectable<te::Plugin> pluginRef;
    juce::KeyListener* attachedKeyListener = nullptr;
    std::function<void(te::EditItemID)> closeCallback;
    NormaLookAndFeel& laf;
    bool listening = false;
    bool closeRequested = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HostedPluginWindow)
};

//==============================================================================

PluginEditorWindowManager::PluginEditorWindowManager() = default;

PluginEditorWindowManager::~PluginEditorWindowManager()
{
    aliveToken->store(false, std::memory_order_release);
    closeAllEditorWindows();
}

int PluginEditorWindowManager::getOpenWindowCount() const noexcept
{
    return static_cast<int>(windows.size());
}

bool PluginEditorWindowManager::openPluginEditorWindow(te::Plugin& plugin,
                                                       NormaLookAndFeel& laf,
                                                       juce::KeyListener* globalKeyListener)
{
    const auto targetId = plugin.itemID;

    for (auto& existing : windows) {
        if (existing != nullptr && existing->getPluginId() == targetId) {
            existing->setVisible(true);
            existing->toFront(true);
            return true;
        }
    }

    std::unique_ptr<juce::Component> content;
    bool resizable = true;

    if (auto customEditor = plugin.createEditor()) {
        resizable = customEditor->allowWindowResizing();
        content = std::move(customEditor);
    } else if (auto* processor = plugin.getWrappedAudioProcessor()) {
        if (processor->hasEditor() && processor->getActiveEditor() == nullptr) {
            if (auto* rawEditor = processor->createEditorAndMakeActive()) {
                resizable = rawEditor->isResizable();
                content.reset(rawEditor);
            }
        }
        if (content == nullptr) {
            content = std::make_unique<juce::GenericAudioProcessorEditor>(*processor);
            resizable = true;
        }
    }

    if (content == nullptr)
        return false;

    auto token = aliveToken;
    auto window = std::make_unique<HostedPluginWindow>(
        plugin,
        std::move(content),
        resizable,
        laf,
        globalKeyListener,
        [this, token = std::move(token)](te::EditItemID id) {
            if (!token->load(std::memory_order_acquire))
                return;
            removeWindowForPlugin(id);
        });

    windows.push_back(std::move(window));
    return true;
}

void PluginEditorWindowManager::refreshAppearance()
{
    for (auto& window : windows) {
        if (window != nullptr)
            window->sendLookAndFeelChange();
    }
}

void PluginEditorWindowManager::closeAllEditorWindows()
{
    windows.clear();
}

void PluginEditorWindowManager::removeWindowForPlugin(te::EditItemID pluginId)
{
    auto it = std::remove_if(windows.begin(), windows.end(),
                             [pluginId](const std::unique_ptr<HostedPluginWindow>& w) {
                                 return w == nullptr || w->getPluginId() == pluginId;
                             });
    windows.erase(it, windows.end());
}

} // namespace kantus
