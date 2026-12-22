#include "tests/ControlBarSelfTests.h"

#include "engine/AudioSession.h"
#include "ui/ControlBarModel.h"
#include "ui/MainComponent.h"
#include "ui/tokens/norma_core.hpp"

#include <cmath>
#include <cstdlib>

namespace kantus::tests {

namespace {

using Model = ControlBarModel;

bool centredOn(juce::Rectangle<int> r, int width)
{
    return !r.isEmpty() && std::abs((r.getX() + r.getRight()) - width) <= 2;
}

bool visible(const Model::Layout& layout, const juce::String& id)
{
    const auto* slot = layout.find(id);
    return slot != nullptr && slot->visible && !slot->bounds.isEmpty();
}

juce::Rectangle<int> groupSpan(const Model::Layout& layout, Model::Group group)
{
    juce::Rectangle<int> span;
    for (const auto& spec : Model::catalog()) {
        if (spec.group != group)
            continue;
        const auto* slot = layout.find(spec.id);
        if (slot == nullptr || !slot->visible)
            continue;
        span = span.isEmpty() ? slot->bounds : span.getUnion(slot->bounds);
    }
    return span;
}

bool noOverlapAndInside(const Model::Layout& layout, int width)
{
    for (std::size_t i = 0; i < layout.slots.size(); ++i) {
        const auto& a = layout.slots[i];
        if (!a.visible)
            continue;
        if (a.bounds.getX() < 0 || a.bounds.getRight() > width)
            return false;
        if (a.bounds.intersects(layout.lcdBounds))
            return false;
        for (std::size_t j = i + 1; j < layout.slots.size(); ++j) {
            const auto& b = layout.slots[j];
            if (b.visible && a.bounds.intersects(b.bounds))
                return false;
        }
    }
    return true;
}

/** The two visible gaps around the LCD, in model pixels. */
struct LcdGaps {
    int left = 0;
    int right = 0;
};

LcdGaps lcdGaps(const Model::Layout& layout)
{
    const auto transport = groupSpan(layout, Model::Group::transport);
    const auto modes = groupSpan(layout, Model::Group::modes);
    if (transport.isEmpty() || modes.isEmpty() || layout.lcdBounds.isEmpty())
        return {};
    return { layout.lcdBounds.getX() - transport.getRight(),
             modes.getX() - layout.lcdBounds.getRight() };
}

bool zonesInOrder(const Model::Layout& layout)
{
    const auto left = groupSpan(layout, Model::Group::viewLeft);
    const auto transport = groupSpan(layout, Model::Group::transport);
    const auto modes = groupSpan(layout, Model::Group::modes);
    const auto right = groupSpan(layout, Model::Group::viewRight);
    const auto lcd = layout.lcdBounds;
    if (transport.isEmpty() || lcd.isEmpty() || modes.isEmpty())
        return false;
    bool ok = transport.getRight() <= lcd.getX() && lcd.getRight() <= modes.getX();
    if (!left.isEmpty())
        ok = ok && left.getRight() <= transport.getX();
    if (!right.isEmpty())
        ok = ok && modes.getRight() <= right.getX();

    // Items keep catalog order inside each group.
    int lastX = -1;
    Model::Group lastGroup = Model::Group::viewLeft;
    for (const auto& spec : Model::catalog()) {
        const auto* slot = layout.find(spec.id);
        if (slot == nullptr || !slot->visible)
            continue;
        if (spec.group != lastGroup) {
            lastGroup = spec.group;
            lastX = -1;
        }
        ok = ok && slot->bounds.getX() > lastX;
        lastX = slot->bounds.getX();
    }
    return ok;
}

bool fieldsValid(const Model::Layout& layout)
{
    for (std::size_t i = 0; i < layout.lcdFields.size(); ++i) {
        const auto& f = layout.lcdFields[i];
        if (f.bounds.isEmpty() || !layout.lcdBounds.contains(f.bounds))
            return false;
        for (std::size_t j = i + 1; j < layout.lcdFields.size(); ++j) {
            if (f.bounds.intersects(layout.lcdFields[j].bounds))
                return false;
        }
    }
    return !layout.fieldBounds("menu").isEmpty();
}

} // namespace

void runControlBarSelfTests(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check)
{
    constexpr int kBarHeight = 40;

    // 1. Defaults follow Logic's default control bar, minus areas Kantus does not have. The windows
    //    stand together on the left, and the volume stands on the right, away from the transport.
    {
        juce::StringArray defaults;
        juce::StringArray all;
        for (const auto& spec : Model::catalog()) {
            all.add(spec.id);
            if (spec.defaultVisible)
                defaults.add(spec.id);
        }
        const juce::StringArray expected { "library", "inspector", "editor", "mixer", "listEditors",
                                           "rewind", "forward", "stop", "play", "record", "cycle",
                                           "countIn", "metronome", "masterVolume" };
        const auto config = Model::Config::defaults();
        bool configMatches = config.lcdMode == Model::LcdMode::beatsAndProject;
        for (const auto& id : expected)
            configMatches = configMatches && config.isEnabled(id);
        for (const auto* optional : { "replace", "punch", "lowLatency" })
            configMatches = configMatches && all.contains(optional) && !config.isEnabled(optional);

        check("ControlBar_DefaultsMatchLogic",
              defaults == expected && configMatches
                  && !all.contains("solo")
                  && !all.contains("settings") && !all.contains("devicePill"));
    }

    // 2. The LCD is centred on the bar at 1024, 1440 and 1920 px windows.
    {
        bool ok = true;
        for (const int windowWidth : { 1024, 1440, 1920 }) {
            const int width = windowWidth - 24;
            const auto layout = Model::layout(width, kBarHeight);
            ok = ok && layout.fits && layout.lcdCentred && centredOn(layout.lcdBounds, width)
                 && noOverlapAndInside(layout, width) && zonesInOrder(layout);
            if (windowWidth >= 1440)
                ok = ok && layout.lcdBounds.getWidth() == Model::idealLcdWidth(Model::LcdMode::beatsAndProject);
        }
        check("ControlBar_LcdCentredAtWidths", ok);
    }

    // 3. Side zone weight does not move the LCD.
    {
        auto lighter = Model::Config::defaults();
        lighter.setEnabled("listEditors", false);
        lighter.setEnabled("library", false);
        auto heavier = Model::Config::defaults();
        heavier.setEnabled("replace", true);
        heavier.setEnabled("punch", true);
        const auto a = Model::layout(1416, kBarHeight, Model::Config::defaults());
        const auto b = Model::layout(1416, kBarHeight, lighter);
        const auto c = Model::layout(1416, kBarHeight, heavier);
        check("ControlBar_LcdCentredIgnoresSideWeight",
              a.lcdCentred && b.lcdCentred && c.lcdCentred
                  && a.lcdBounds.getCentreX() == b.lcdBounds.getCentreX()
                  && a.lcdBounds.getCentreX() == c.lcdBounds.getCentreX()
                  && centredOn(c.lcdBounds, 1416));
    }

    // 4. Everything enabled still fits a 1024 px window, centred, required items on screen.
    {
        const int width = 1000;
        const auto layout = Model::layout(width, kBarHeight, Model::Config::allEnabled());
        bool required = true;
        for (const auto& spec : Model::catalog()) {
            if (spec.collapsePriority == 0)
                required = required && visible(layout, spec.id);
        }
        check("ControlBar_AllEnabledFitsAt1024",
              layout.fits && layout.lcdCentred && required && centredOn(layout.lcdBounds, width)
                  && layout.lcdBounds.getWidth() >= Model::minLcdWidth(Model::LcdMode::beatsAndProject)
                  && noOverlapAndInside(layout, width) && zonesInOrder(layout));
    }

    // 5. Collapse order: master volume hides before any mode button, and required items never hide.
    {
        const auto layout = Model::layout(760, kBarHeight, Model::Config::allEnabled());
        bool ordered = layout.hidden.contains("masterVolume");
        for (const auto& id : layout.hidden) {
            const auto* spec = Model::findSpec(id);
            ordered = ordered && spec != nullptr && spec->collapsePriority > 0;
        }
        const auto* master = Model::findSpec("masterVolume");
        for (const auto& spec : Model::catalog()) {
            if (spec.collapsePriority > 0 && layout.hidden.contains(spec.id) && master != nullptr)
                ordered = ordered && spec.collapsePriority <= master->collapsePriority;
        }
        check("ControlBar_CollapseOrder",
              ordered && noOverlapAndInside(layout, 760) && visible(layout, "play")
                  && visible(layout, "record") && !layout.lcdBounds.isEmpty());
    }

    // 6. Config round-trips through text and through the project state tree.
    {
        auto config = Model::Config::defaults();
        config.setEnabled("replace", true);
        config.setEnabled("masterVolume", false);
        config.lcdMode = Model::LcdMode::time;
        const auto parsed = Model::Config::fromString(config.toString());

        juce::ValueTree editState("EDIT");
        const auto unset = Model::StateStore::read(editState);
        Model::StateStore::write(editState, config);
        const auto stored = Model::StateStore::read(editState);

        const auto junk = Model::Config::fromString("ids=nonsense,play;lcd=bogus");
        const auto stale = Model::Config::fromString("ids=play,solo,countIn;lcd=beatsAndProject");
        check("ControlBar_ConfigRoundTrip",
              parsed == config && stored == config && unset == Model::Config::defaults()
                  && junk.isEnabled("play") && !junk.isEnabled("nonsense")
                  && junk.lcdMode == Model::LcdMode::beatsAndProject
                  && stale.isEnabled("play") && stale.isEnabled("countIn")
                  && !stale.isEnabled("solo")
                  && stale.lcdMode == Model::LcdMode::beatsAndProject);
    }

    // 7. LCD fields per display mode.
    {
        bool ok = true;
        for (const auto mode : Model::allLcdModes()) {
            Model::Config config;
            config = Model::Config::defaults();
            config.lcdMode = mode;
            const auto layout = Model::layout(1416, kBarHeight, config);
            ok = ok && fieldsValid(layout) && layout.lcdCentred;
            auto has = [&layout](const char* id) { return !layout.fieldBounds(id).isEmpty(); };
            switch (mode) {
                case Model::LcdMode::beatsAndProject:
                    ok = ok && has("position") && has("tempo") && has("signature") && !has("time");
                    break;
                case Model::LcdMode::beatsAndTime:
                    ok = ok && has("position") && has("time");
                    break;
                case Model::LcdMode::beats:
                    ok = ok && has("position") && !has("time");
                    break;
                case Model::LcdMode::time:
                    ok = ok && has("time") && !has("position");
                    break;
                case Model::LcdMode::custom:
                    ok = ok && has("position") && has("time") && has("tempo") && has("signature") && has("midi");
                    break;
            }
            ok = ok && Model::lcdModeFromId(Model::lcdModeId(mode)) == mode && Model::lcdModeName(mode).isNotEmpty();
        }
        check("ControlBar_LcdFieldsPerMode", ok && Model::allLcdModes().size() == 5);
    }

    // 8. Position and time formatting.
    {
        const auto a = Model::splitBeats("1 1 1 001");
        const auto b = Model::splitBeats("12 3 2 120");
        const auto c = Model::splitBeats("123 4 4 239");
        const auto padded = Model::splitBeats("002 4 2 219");
        check("ControlBar_LcdFormatting",
              a.barPadding == "00" && a.bar == "1" && a.beat == "1" && a.division == "1" && a.tick == "001"
                  && b.barPadding == "0" && b.bar == "12" && b.beat == "3"
                  && c.barPadding.isEmpty() && c.bar == "123" && c.tick == "239"
                  && padded.barPadding == "00" && padded.bar == "2" && padded.beat == "4"
                  && Model::formatTime(0.0) == "0:00:00.000"
                  && Model::formatTime(75.25) == "0:01:15.250"
                  && Model::formatTime(3725.5) == "1:02:05.500");
    }

    // 9. MainComponent: LCD centred on the real window; device readout and Audio/MIDI button gone.
    {
        bool ok = true;
        for (const int windowWidth : { 1024, 1440, 1920 }) {
            MainComponent view(session);
            view.setHeadlessDialogMode(true);
            view.setSize(windowWidth, 800);
            ok = ok && centredOn(view.getLcdBounds(), windowWidth)
                 && view.getControlBarItemBounds("settings").isEmpty()
                 && view.getControlBarItemBounds("devicePill").isEmpty()
                 && !view.getControlBarItemBounds("forward").isEmpty()
                 && !view.getControlBarItemBounds("listEditors").isEmpty()
                 && view.getControlBarBounds().contains(view.getLcdBounds());
        }
        check("ControlBar_MainComponentCentred", ok);
    }

    // 10. Customize applies live and persists in the project.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1440, 800);
        const bool hiddenBefore = view.getControlBarItemBounds("replace").isEmpty();
        auto config = view.getControlBarConfig();
        config.setEnabled("replace", true);
        config.lcdMode = Model::LcdMode::beatsAndTime;
        view.setControlBarConfig(config);
        const bool shownAfter = !view.getControlBarItemBounds("replace").isEmpty();
        const auto stored = Model::StateStore::read(session.getEdit().state);
        const bool centred = centredOn(view.getLcdBounds(), 1440);
        view.setControlBarConfig(Model::Config::defaults());
        check("ControlBar_CustomizeAppliesAndPersists",
              hiddenBefore && shownAfter && stored == config && centred
                  && Model::StateStore::read(session.getEdit().state) == Model::Config::defaults());
    }

    // 11. Logic-like gaps of equal width on both sides of the LCD, 1440 and 1920.
    {
        const int lcdGap = static_cast<int>(std::lround(norma::core::space::s24));
        bool ok = true;
        for (const int windowWidth : { 1440, 1920 }) {
            const int width = windowWidth - 24;
            const auto layout = Model::layout(width, kBarHeight);
            const auto gaps = lcdGaps(layout);
            ok = ok && layout.fits && layout.lcdCentred && centredOn(layout.lcdBounds, width)
                 && gaps.left == Model::lcdGap() && gaps.right == Model::lcdGap()
                 && gaps.left == gaps.right && Model::lcdGap() == lcdGap;
        }
        check("ControlBar_EqualLcdGapsAtWidths", ok);
    }

    // 12. 1024 px still fits and keeps both gaps equal.
    {
        const int width = 1000;
        const int target = static_cast<int>(std::lround(norma::core::space::s24));
        const auto layout = Model::layout(width, kBarHeight);
        const auto gaps = lcdGaps(layout);
        check("ControlBar_EqualLcdGapsAt1024",
              layout.fits && gaps.left == gaps.right && gaps.left == Model::lcdGap()
                  && gaps.left == target
                  && noOverlapAndInside(layout, width) && zonesInOrder(layout));
    }
}

} // namespace kantus::tests
