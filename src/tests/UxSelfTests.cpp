#include "tests/UxSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/TempoMapController.h"
#include "ui/KantusKnob.h"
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
        if (child == nullptr || !child->isVisible())
            continue;

        const bool isControl = dynamic_cast<juce::Button*>(child) != nullptr
                               || dynamic_cast<juce::Slider*>(child) != nullptr
                               || dynamic_cast<juce::ComboBox*>(child) != nullptr;

        if (isControl) {
            ++interactive;
            // A disabled control is allowed to be unfocusable; an enabled one must be reachable.
            if (!child->isEnabled() || child->getWantsKeyboardFocus())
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

int countTooltips(juce::Component& root)
{
    int count = 0;
    for (auto* child : root.getChildren()) {
        if (child == nullptr)
            continue;
        if (auto* tip = dynamic_cast<juce::SettableTooltipClient*>(child); tip != nullptr && tip->getTooltip().isNotEmpty())
            ++count;
        count += countTooltips(*child);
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
        "File", "Edit", "Track", "Navigate", "Record", "Magenta", "Mix", "View", "Window", "Help"
    };

    const auto& t = norma::kantus::dark::theme;
    const auto chrome = NormaLookAndFeel::colour(t.surface_chrome);
    const auto overlay = NormaLookAndFeel::colour(t.surface_overlay);

    // 1. TooltipWindow and menu bar live inside the main window.
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.configureForScreenshotView("arrange");

        report("Discoverability: a TooltipWindow is created with the main window",
               view.getTooltipWindow() != nullptr && view.getTooltipWindow()->getParentComponent() == &view);
        report("Discoverability: at least 40 controls declare tooltip text", countTooltips(view) >= 40);

        auto* menuBar = dynamic_cast<juce::MenuBarComponent*>(view.findChildWithID("kantus.menuBar"));
        report("Discoverability: menu bar exists inside the window", menuBar != nullptr);

        if (menuBar != nullptr && menuBar->getModel() != nullptr) {
            auto* model = menuBar->getModel();
            const auto names = model->getMenuBarNames();
            report("Discoverability: menu bar has ten top level menus", names.size() == 10);

            report("Discoverability: menus are File, Edit, Track, Navigate, Record, Magenta, Mix, View, Window, Help",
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

            // Selecting a menu item must reach the same command as the shortcut or a headless call.
            if (auto* mainModel = dynamic_cast<menus::MainMenuModel*>(model)) {
                int libraryItemId = 0;
                const auto viewMenu = model->getMenuForIndex(7, "View");
                juce::PopupMenu::MenuItemIterator it(viewMenu);
                while (it.next()) {
                    if (it.getItem().text == "Library")
                        libraryItemId = it.getItem().itemID;
                }
                const bool libraryBefore = view.isLibraryVisible();
                mainModel->menuItemSelected(libraryItemId, 7);
                report("Discoverability: selecting a menu item invokes its command",
                       libraryItemId > 0 && view.isLibraryVisible() != libraryBefore);
                mainModel->menuItemSelected(libraryItemId, 7);
            }
        }

        // Command registry is the agent-native backbone: stable ids, labels, shortcuts.
        const auto& registry = view.getCommandRegistry();
        report("Commands: registry exposes at least 40 commands", registry.size() >= 40);

        bool idsWellFormed = true;
        bool idsUnique = true;
        bool labelsPresent = true;
        int shortcutCount = 0;
        juce::StringArray seenIds;
        const auto tempoMapIds = TempoMapController::getCommandIds();
        for (const auto& spec : registry.all()) {
            if (!spec.id.startsWith("kantus.") || spec.id.containsChar(' '))
                idsWellFormed = false;
            for (const auto ch : spec.id) {
                if (!(juce::CharacterFunctions::isLetterOrDigit(ch) || ch == '.'))
                    idsWellFormed = false;
            }
            const auto parts = juce::StringArray::fromTokens(spec.id, ".", "");
            const bool knownCamelCase = parts.size() > 1 && parts[1] == parts[1].toLowerCase();
            if (parts.size() < 3 || parts[0] != "kantus"
                || (!knownCamelCase && !tempoMapIds.contains(spec.id)))
                idsWellFormed = false;
            if (seenIds.contains(spec.id))
                idsUnique = false;
            seenIds.add(spec.id);
            if (spec.label.isEmpty() || spec.description.isEmpty())
                labelsPresent = false;
            if (!spec.shortcuts.empty())
                ++shortcutCount;
        }
        report("Commands: every id is a stable kantus.* identifier", idsWellFormed);
        report("Commands: every id is unique", idsUnique);
        report("Commands: every command has a label and a description", labelsPresent);
        report("Commands: at least 20 commands declare shortcuts", shortcutCount >= 20);

        bool menuIdsResolve = true;
        for (const auto& id : menus::menuCommandIds())
            menuIdsResolve = menuIdsResolve && registry.find(id) != nullptr;
        report("Commands: every menu entry resolves to a registered command", menuIdsResolve);

        const bool libraryBefore = view.isLibraryVisible();
        const bool invoked = registry.invoke("kantus.view.toggleLibrary");
        report("Commands: headless invocation toggles the Library", invoked && view.isLibraryVisible() != libraryBefore);
        registry.invoke("kantus.view.toggleLibrary");

        const bool libraryBeforeKey = view.isLibraryVisible();
        const bool keyHandled = registry.handleKeyPress(juce::KeyPress('Y'), true);
        report("Keyboard: a single-key command goes through the registry",
               keyHandled && view.isLibraryVisible() != libraryBeforeKey);
        registry.handleKeyPress(juce::KeyPress('Y'), true);
        report("Keyboard: a single-key shortcut is blocked while typing",
               !registry.handleKeyPress(juce::KeyPress('Y'), false));

        view.configureForScreenshotView("library");
        const int allLibraryPatches = view.getVisibleLibraryPatchCount();
        view.configureForScreenshotView("library-empty");
        const int emptyLibraryPatches = view.getVisibleLibraryPatchCount();
        report("Library: the search filters the built-in patches down to none",
               allLibraryPatches >= 5 && emptyLibraryPatches == 0);
        view.configureForScreenshotView("library");
        view.configureForScreenshotView("arrange");

        const juce::File shotFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                        .getChildFile("kantus_w3_scale_test.png");
        const bool shotOk = view.renderToPng(shotFile, 320, 200, 1.5f);
        const auto shotImage = shotOk ? juce::ImageFileFormat::loadFrom(shotFile) : juce::Image();
        report("Screenshot harness: 150% scale renders a 480x300 image",
               shotOk && shotImage.isValid()
               && shotImage.getWidth() == 480 && shotImage.getHeight() == 300);
        shotFile.deleteFile();
        view.setSize(1440, 900);
        view.configureForScreenshotView("arrange");

        report("Commands: full screen is bound and refuses to run without a window",
               !registry.isPlaceholder("kantus.view.fullScreen")
                   && !registry.invoke("kantus.view.fullScreen"));
        report("Commands: screensets are implemented",
               !registry.isPlaceholder("kantus.view.screensets"));

        report("Commands: disabled commands refuse headless invocation",
               !registry.invoke("kantus.edit.cut"));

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
        // B.1: the rest button is deliberately quiet. Its divider edge stays visible,
        // while the old 3:1 frame now belongs to keyboard focus alone.
        report("Contrast: the quiet rest button edge stays visible below the old 3:1 frame",
               buttonEdge >= 1.2f && buttonEdge < 3.0f);

        juce::Image hoverImage(juce::Image::ARGB, 96, 28, true);
        {
            juce::Graphics g(hoverImage);
            g.fillAll(chrome);
            juce::TextButton button("Library");
            button.setLookAndFeel(&laf);
            button.setBounds(0, 0, 96, 28);
            laf.drawButtonBackground(g, button, NormaLookAndFeel::colour(t.surface_raised), true, false);
        }
        const auto restFill = buttonImage.getPixelAt(48, 14);
        const auto hoverFill = hoverImage.getPixelAt(48, 14);
        const float fillDelta = std::abs(hoverFill.getFloatRed() - restFill.getFloatRed())
                                + std::abs(hoverFill.getFloatGreen() - restFill.getFloatGreen())
                                + std::abs(hoverFill.getFloatBlue() - restFill.getFloatBlue());
        report("Contrast: hover adds the state layer to the rest fill", fillDelta > 0.02f);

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

    // 4. Rotary behaviour that cannot be clicked in a headless run.
    {
        const double coarse = KantusKnob::computeDragValue(50.0, 0.0, 100.0, 100, false);
        const double fine = KantusKnob::computeDragValue(50.0, 0.0, 100.0, 100, true);
        report("Rotary: Shift fine drag is one sixth of the coarse travel",
               std::abs((coarse - 50.0) - 6.0 * (fine - 50.0)) < 0.001);

        report("Rotary: drag clamps at the range ends",
               std::abs(KantusKnob::computeDragValue(50.0, 0.0, 100.0, 10000, false) - 100.0) < 0.001
               && std::abs(KantusKnob::computeDragValue(50.0, 0.0, 100.0, -10000, false)) < 0.001);

        NormaLookAndFeel laf;
        KantusKnob knob(laf);
        knob.setModulationAmount(2.0f);
        const bool clampHigh = std::abs(knob.getModulationAmount() - 1.0f) < 0.001f;
        knob.setModulationAmount(-1.0f);
        const bool clampLow = std::abs(knob.getModulationAmount()) < 0.001f;
        report("Rotary: modulation ring amount clamps to 0..1", clampHigh && clampLow);

        bool hasValueLabel = false;
        for (auto* child : knob.getChildren())
            if (dynamic_cast<juce::Label*>(child) != nullptr)
                hasValueLabel = true;
        report("UI34 A.1 KantusKnob leaves no hidden value label behind", ! hasValueLabel);
    }

    // 5. Six appearances resolve to their own palettes and round-trip by name.
    {
        const Appearance appearances[] = {
            Appearance::dark, Appearance::light, Appearance::dark_standard,
            Appearance::light_standard, Appearance::dark_high, Appearance::light_high
        };
        bool namesRoundTrip = true;
        bool palettesDiffer = true;
        std::uint32_t previous = 0;
        for (auto appearance : appearances) {
            namesRoundTrip = namesRoundTrip
                             && appearanceFromName(appearanceName(appearance)) == appearance;
            const auto palette = paletteFor(appearance);
            palettesDiffer = palettesDiffer && palette.theme.text_primary != previous;
            previous = palette.theme.text_primary;
            if (isDarkAppearance(appearance))
                palettesDiffer = palettesDiffer && palette.theme.surface_sunken != palette.theme.surface_raised;
        }
        report("Appearance: all six palettes resolve, round-trip and differ",
               namesRoundTrip && palettesDiffer);
    }

    return failures;
}

} // namespace kantus::tests
