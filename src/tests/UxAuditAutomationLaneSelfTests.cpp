#include "tests/UxAuditAutomationLaneSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

constexpr int kLaneViewWidth = 1024;
constexpr int kLaneViewHeight = 680;
constexpr double kMaxDifferingPixelFraction = 0.005;

class AutomationLaneFixture {
public:
    explicit AutomationLaneFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine)),
          controller(engine, *edit)
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

/** The first parameter of a plugin, or an empty reference when it has none. */
AutomationController::ParameterRef firstParameterOf(const std::vector<AutomationController::ParameterRef>& refs,
                                                    const te::Plugin* plugin)
{
    for (const auto& ref : refs) {
        if (ref.parameter != nullptr && ref.parameter->getPlugin() == plugin)
            return ref;
    }
    return {};
}

/** The parameter with the given paramID on a plugin, or an empty reference. */
AutomationController::ParameterRef parameterOf(const std::vector<AutomationController::ParameterRef>& refs,
                                               const te::Plugin* plugin,
                                               const juce::String& paramId)
{
    for (const auto& ref : refs) {
        if (ref.parameter != nullptr && ref.parameter->getPlugin() == plugin
            && ref.parameter->paramID == paramId)
            return ref;
    }
    return {};
}

juce::Image paintView(ArrangeTimelineComponent& view)
{
    juce::Image image(juce::Image::ARGB, kLaneViewWidth, kLaneViewHeight, true);
    juce::Graphics g(image);
    view.paintEntireComponent(g, false);
    return image;
}

} // namespace

int runUxAuditAutomationLaneSelfTests(AudioSession& session,
                                      const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    AutomationLaneFixture fixture(session.getEngine());
    auto& edit = fixture.get();
    auto& controller = fixture.getController();
    auto& host = session.getPluginHostManager();
    auto tracks = te::getAudioTracks(edit);
    auto* track = tracks.isEmpty() ? nullptr : tracks.getFirst();

    if (track == nullptr) {
        report("UX audit automation lane: test edit has a track", false);
        return failures;
    }

    // Two instances of the same built-in plugin on one track, in insert order. The stock
    // 4-Band EQ exposes automatable parameters; Channel EQ keeps its bands as plain values.
    auto firstEqPtr = host.insertBuiltInOnTrack(*track, te::EqualiserPlugin::xmlTypeName);
    auto secondEqPtr = host.insertBuiltInOnTrack(*track, te::EqualiserPlugin::xmlTypeName);
    const te::Plugin* firstEq = firstEqPtr.get();
    const te::Plugin* secondEq = secondEqPtr.get();

    if (firstEq == nullptr || secondEq == nullptr || firstEq == secondEq) {
        report("UX audit automation lane: two 4-Band EQ instances can be inserted", false);
        return failures;
    }

    const auto refs = AutomationController::collectParameters(*track);
    const auto firstParam = firstParameterOf(refs, firstEq);
    const auto secondParam = firstParam.parameter != nullptr
                                 ? parameterOf(refs, secondEq, firstParam.parameter->paramID)
                                 : AutomationController::ParameterRef {};

    // 1. Identity: the same parameter on two instances gets two keys.
    if (firstParam.parameter == nullptr || secondParam.parameter == nullptr) {
        report("UX audit automation lane: both 4-Band EQ instances expose the same parameter", false);
        return failures;
    }

    const auto firstKey = AutomationController::parameterKey(*firstParam.parameter);
    const auto secondKey = AutomationController::parameterKey(*secondParam.parameter);
    report("UX audit automation lane: parameter keys differ between two instances of one plugin",
           firstKey.isNotEmpty() && secondKey.isNotEmpty() && firstKey != secondKey);
    report("UX audit automation lane: the parameter key carries the plugin item id",
           secondKey.contains(secondEqPtr->itemID.toString()));

    // 2. Parameter menu: track parameters first, then one numbered submenu per plugin instance.
    {
        NormaLookAndFeel look;
        ArrangeTimelineComponent view(edit, controller, look);
        const auto menu = view.buildAutomationParameterMenuForTest(*track);

        juce::StringArray topLevelNames;
        juce::StringArray submenuNames;
        bool sawSeparator = false;

        juce::PopupMenu::MenuItemIterator it(menu);
        while (it.next()) {
            auto& item = it.getItem();

            if (item.isSeparator)
                sawSeparator = true;
            else if (item.subMenu != nullptr)
                submenuNames.add(item.text);
            else
                topLevelNames.add(item.text);
        }

        const auto eqName = firstEqPtr->getShortName(14); // as in its mixer slot
        report("UX audit automation lane: track Volume and Pan sit at the top level",
               topLevelNames.contains("Volume") && topLevelNames.contains("Pan"));
        report("UX audit automation lane: a separator divides track and plugin items", sawSeparator);
        report("UX audit automation lane: repeated plugins are numbered 1 and 2 in insert order",
               submenuNames.size() == 2
                   && submenuNames[0] == eqName + " 1"
                   && submenuNames[1] == eqName + " 2");
    }

    // 3. Ticks and active lane follow the chosen instance.
    {
        NormaLookAndFeel look;
        ArrangeTimelineComponent view(edit, controller, look);
        view.setActiveAutomationParameterForTrack(*track, secondKey);

        const auto menu = view.buildAutomationParameterMenuForTest(*track);
        std::vector<bool> submenuTicked;

        juce::PopupMenu::MenuItemIterator it(menu);
        while (it.next()) {
            auto& item = it.getItem();
            if (item.subMenu != nullptr)
                submenuTicked.push_back(item.isTicked);
        }

        report("UX audit automation lane: only the second instance's submenu is ticked when it is active",
               submenuTicked.size() == 2 && ! submenuTicked[0] && submenuTicked[1]);

        const auto active = AutomationController(edit).getActiveAutomationParameter(*track);
        report("UX audit automation lane: setting the second instance active returns that instance's parameter",
               active.parameter != nullptr && active.parameter.get() == secondParam.parameter.get());
    }

    // 4. Legacy projects stored the plain paramID; it still resolves to the first match.
    {
        AutomationController(edit).setActiveAutomationParameter(*track, firstParam.parameter->paramID);
        const auto legacy = AutomationController(edit).getActiveAutomationParameter(*track);
        report("UX audit automation lane: a legacy plain paramID still resolves",
               legacy.parameter != nullptr && legacy.parameter.get() == firstParam.parameter.get());
    }

    // 5. Arrange colours follow a live Dark to Light switch.
    {
        NormaLookAndFeel liveLook;
        ArrangeTimelineComponent liveView(edit, controller, liveLook);
        liveView.setSize(kLaneViewWidth, kLaneViewHeight);
        liveLook.setAppearance(Appearance::light);
        liveView.sendLookAndFeelChange();
        const auto live = paintView(liveView);

        NormaLookAndFeel lightLook;
        lightLook.setAppearance(Appearance::light);
        ArrangeTimelineComponent freshView(edit, controller, lightLook);
        freshView.setSize(kLaneViewWidth, kLaneViewHeight);
        const auto fresh = paintView(freshView);

        int differing = 0;
        for (int y = 0; y < kLaneViewHeight; ++y) {
            for (int x = 0; x < kLaneViewWidth; ++x) {
                if (live.getPixelAt(x, y) != fresh.getPixelAt(x, y))
                    ++differing;
            }
        }

        const double total = static_cast<double>(kLaneViewWidth) * static_cast<double>(kLaneViewHeight);
        report("UX audit automation lane: arrange follows a live Dark to Light switch",
               static_cast<double>(differing) / total <= kMaxDifferingPixelFraction);
    }

    // 6. Catch button tooltip names its state.
    {
        NormaLookAndFeel look;
        ArrangeTimelineComponent view(edit, controller, look);
        const auto onTip = view.getCatchButtonTooltipForTest();
        view.setCatchPlayhead(false);
        const auto offTip = view.getCatchButtonTooltipForTest();

        report("UX audit automation lane: catch tooltip says on while Catch Playhead is on",
               onTip == "The view follows the playhead.");
        report("UX audit automation lane: catch tooltip says off while Catch Playhead is off",
               offTip == "The view stays where you scroll. Click to follow the playhead.");
    }

    return failures;
}

} // namespace kantus::tests
