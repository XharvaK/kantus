#include "tests/CraftCheckSelfTests.h"

#include "engine/AudioSession.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/craft/CraftCheck.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::tests {
namespace {

bool listNamesCheck(const juce::StringArray& lines, const juce::String& id)
{
    return std::any_of(lines.begin(), lines.end(), [&id](const juce::String& line) {
        return line.startsWith(id + ":");
    });
}

bool hasFinding(const std::vector<craft::detail::Finding>& findings,
                const juce::String& check,
                const juce::String& severity)
{
    return std::any_of(findings.begin(), findings.end(), [&](const craft::detail::Finding& finding) {
        return finding.check == check && finding.severity == severity;
    });
}

} // namespace

int runCraftCheckSelfTests(AudioSession& session,
                           const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session);

    int failures = 0;
    const auto record = [&check, &failures](const juce::String& name, bool ok) {
        check(name, ok);
        if (! ok)
            ++failures;
    };

    // 1. The check list names every check and says what the walk cannot see.
    {
        const auto lines = craft::listChecks();
        const juce::StringArray ids { "hit-target", "text-fit", "contrast", "tooltip",
                                      "focus-reach", "clipped", "overlap" };
        bool allNamed = true;
        for (const auto& id : ids)
            allNamed = allNamed && listNamesCheck(lines, id);

        const bool sawBlindSpots = std::any_of(lines.begin(), lines.end(), [](const juce::String& line) {
            return line.startsWith("not-seen:") && line.contains("popup menus");
        });

        record("Craft_ListChecksNamesAllSeven", allNamed && sawBlindSpots);
    }

    // 2. The contrast helper follows WCAG: 21:1 for black on white, 1:1 for equal colours.
    {
        const auto black = juce::Colour::fromRGB(0, 0, 0);
        const auto white = juce::Colour::fromRGB(255, 255, 255);
        const double blackOnWhite = craft::detail::contrastRatio(black, white);
        const double equal = craft::detail::contrastRatio(white, white);

        record("Craft_ContrastRatioBlackWhiteAndEqual",
               std::abs(blackOnWhite - 21.0) < 0.01 && std::abs(equal - 1.0) < 1.0e-9);
    }

    // 3. A 10 x 10 TextButton with no text or tooltip fails hit-target and tooltip.
    {
        juce::Component parent;
        parent.setVisible(true);
        parent.setBounds(0, 0, 200, 200);

        juce::TextButton button;
        button.setBounds(10, 10, 10, 10);
        parent.addAndMakeVisible(button);

        const auto report = craft::detail::checkComponentTree(parent);
        record("Craft_TenPixelButtonFailsHitTargetAndTooltip",
               hasFinding(report.findings, "hit-target", "fail")
                   && hasFinding(report.findings, "tooltip", "fail"));

        button.setTooltip("Play");
        const auto withTooltip = craft::detail::checkComponentTree(parent);
        record("Craft_TooltipOnIconButtonSilencesCheck",
               ! hasFinding(withTooltip.findings, "tooltip", "fail"));
    }

    // 4. A tick box that cuts its words fails text-fit; a tall label may wrap its words.
    {
        NormaLookAndFeel laf;
        juce::Component parent;
        parent.setLookAndFeel(&laf);
        parent.setVisible(true);
        parent.setBounds(0, 0, 400, 200);

        juce::ToggleButton toggle { "Follow my tempo beat by beat" };
        parent.addAndMakeVisible(toggle);
        toggle.setBounds(0, 0, 100, 28);
        const bool narrowFails = hasFinding(craft::detail::checkComponentTree(parent).findings, "text-fit", "fail");
        toggle.setBounds(0, 0, laf.fittedWidth(toggle), 28);
        const bool fittedPasses = ! hasFinding(craft::detail::checkComponentTree(parent).findings, "text-fit", "fail");
        record("Craft_TickBoxTextMustFit", narrowFails && fittedPasses);

        juce::Label label;
        label.setText("A sentence that needs more than one line to be read whole", juce::dontSendNotification);
        parent.addAndMakeVisible(label);
        label.setBounds(0, 60, 220, 20);
        const bool oneLineFails = hasFinding(craft::detail::checkComponentTree(parent).findings, "text-fit", "fail");
        label.setBounds(0, 60, 220, 80);
        const bool tallPasses = ! hasFinding(craft::detail::checkComponentTree(parent).findings, "text-fit", "fail");
        record("Craft_TallLabelMayWrap", oneLineFails && tallPasses);
        parent.setLookAndFeel(nullptr);
    }

    return failures;
}

} // namespace kantus::tests
