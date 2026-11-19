#include "tests/UxSelfTests.h"

#include "engine/AudioSession.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <cmath>

namespace kantus::tests {

namespace {

float channelToLinear(float c) noexcept
{
    return (c <= 0.04045f) ? (c / 12.92f)
                           : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

float relativeLuminance(juce::Colour c) noexcept
{
    return 0.2126f * channelToLinear(c.getFloatRed())
           + 0.7152f * channelToLinear(c.getFloatGreen())
           + 0.0722f * channelToLinear(c.getFloatBlue());
}

float contrastRatio(juce::Colour a, juce::Colour b) noexcept
{
    const float la = relativeLuminance(a);
    const float lb = relativeLuminance(b);
    const float hi = std::max(la, lb);
    const float lo = std::min(la, lb);
    return (hi + 0.05f) / (lo + 0.05f);
}

/** Highest WCAG contrast found in a horizontal strip of an image, used to measure an edge. */
float bestStripContrast(const juce::Image& img,
                        int x0, int x1,
                        int y0, int y1,
                        juce::Colour background)
{
    float best = 0.0f;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            best = std::max(best, contrastRatio(img.getPixelAt(x, y), background));

    return best;
}

void countInteractiveControls(juce::Component& root, int& interactive, int& focusable)
{
    for (auto* child : root.getChildren()) {
        if (child == nullptr)
            continue;

        const bool isControl = dynamic_cast<juce::Button*>(child) != nullptr
                               || dynamic_cast<juce::Slider*>(child) != nullptr
                               || dynamic_cast<juce::ComboBox*>(child) != nullptr;

        if (isControl) {
            ++interactive;
            if (child->getWantsKeyboardFocus())
                ++focusable;
        }

        countInteractiveControls(*child, interactive, focusable);
    }
}

int countMenuItems(const juce::PopupMenu& menu)
{
    int count = 0;
    juce::PopupMenu::MenuItemIterator it(menu);
    while (it.next()) {
        if (!it.getItem().isSeparator)
            ++count;
    }
    return count;
}

int countMenuShortcuts(const juce::PopupMenu& menu)
{
    int count = 0;
    juce::PopupMenu::MenuItemIterator it(menu);
    while (it.next()) {
        const auto& item = it.getItem();
        if (!item.isSeparator && item.shortcutKeyDescription.isNotEmpty())
            ++count;
    }
    return count;
}

} // namespace

int runUxSelfTests(AudioSession& session,
                   const std::function<void(const juce::String&, bool)>& check)
{
    const int failuresBefore = 0;
    int failures = failuresBefore;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    const juce::StringArray expectedMenus {
        "File", "Edit", "Track", "Navigate", "Record", "Mix", "View", "Window", "Help"
    };

    const auto& t = norma::kantus::dark::theme;
    const auto chrome = NormaLookAndFeel::colour(t.surface_chrome);
    const auto overlay = NormaLookAndFeel::colour(t.surface_overlay);

    // 1. TooltipWindow and menu bar live inside the main window.
    const int desktopBefore = juce::Desktop::getInstance().getNumComponents();
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.configureForScreenshotView("arrange");

        const int desktopAfter = juce::Desktop::getInstance().getNumComponents();
        report("Discoverability: a TooltipWindow is created with the main window",
               desktopAfter > desktopBefore);

        auto* menuBar = dynamic_cast<juce::MenuBarComponent*>(view.findChildWithID("kantus.menuBar"));
        report("Discoverability: menu bar exists inside the window", menuBar != nullptr);

        if (menuBar != nullptr && menuBar->getModel() != nullptr) {
            auto* model = menuBar->getModel();
            const auto names = model->getMenuBarNames();
            report("Discoverability: menu bar has nine top level menus", names.size() == 9);

            report("Discoverability: menus are File, Edit, Track, Navigate, Record, Mix, View, Window, Help",
                   names == expectedMenus);

            int totalItems = 0;
            int totalShortcuts = 0;
            bool everyMenuHasItems = true;
            for (int i = 0; i < names.size(); ++i) {
                const auto menu = model->getMenuForIndex(i, names[i]);
                const int items = countMenuItems(menu);
                everyMenuHasItems = everyMenuHasItems && (items > 0);
                totalItems += items;
                totalShortcuts += countMenuShortcuts(menu);
            }
            report("Discoverability: every menu has at least one item", everyMenuHasItems);
            report("Discoverability: menus expose at least 30 commands", totalItems >= 30);
            report("Discoverability: menu items show their shortcuts", totalShortcuts >= 10);
        }

        // 2. Keyboard focus and tab order.
        int interactive = 0;
        int focusable = 0;
        countInteractiveControls(view, interactive, focusable);
        report("Keyboard: at least 10 interactive controls are present", interactive >= 10);
        report("Keyboard: every interactive control can take keyboard focus",
               interactive >= 10 && focusable == interactive);

        std::unique_ptr<juce::ComponentTraverser> traverser(view.createFocusTraverser());
        const auto focusOrder = traverser != nullptr
                                    ? traverser->getAllComponents(&view)
                                    : std::vector<juce::Component*> {};
        report("Keyboard: Tab order reaches 20 or more controls", focusOrder.size() >= 20);
    }

    // 3. Contrast of the tokens the LookAndFeel actually paints for edges.
    {
        NormaLookAndFeel laf;

        juce::Image buttonImage(juce::Image::ARGB, 96, 28, true);
        {
            juce::Graphics g(buttonImage);
            g.fillAll(chrome);
            juce::TextButton button("Library");
            button.setLookAndFeel(&laf);
            button.setBounds(0, 0, 96, 28);
            button.setVisible(true);
            button.paintEntireComponent(g, false);
        }
        const float buttonEdge = bestStripContrast(buttonImage, 10, 85, 0, 1, chrome);
        report("Contrast: button border reaches 3:1 against the control bar",
               buttonEdge >= 3.0f);

        juce::Image popupImage(juce::Image::ARGB, 220, 120, true);
        {
            juce::Graphics g(popupImage);
            g.fillAll(overlay);
            laf.drawPopupMenuBackground(g, 220, 120);
        }
        const float popupEdge = bestStripContrast(popupImage, 8, 211, 0, 1, overlay);
        report("Contrast: popup menu border reaches 3:1 against the menu surface",
               popupEdge >= 3.0f);
    }

    return failures;
}

} // namespace kantus::tests
