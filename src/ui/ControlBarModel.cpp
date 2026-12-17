#include "ui/ControlBarModel.h"

#include "engine/UserSettingsStore.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

using norma::core::space::s2;
using norma::core::space::s4;
using norma::core::space::s8;
using norma::core::space::s12;
using norma::core::space::s16;
using norma::core::space::s24;
using norma::core::space::s32;
using norma::core::space::s48;

const juce::Identifier kControlBarNode { "KANTUS_CONTROL_BAR" };
const juce::Identifier kControlBarConfigProp { "config" };

int px(float value, int scale)
{
    return static_cast<int>(std::lround(value * static_cast<float>(std::max(1, scale))));
}

int unscaled(float value)
{
    return static_cast<int>(std::lround(value));
}

bool leftSide(ControlBarModel::Group group)
{
    return group == ControlBarModel::Group::viewLeft || group == ControlBarModel::Group::transport;
}

} // namespace

//==============================================================================
const std::vector<ControlBarModel::ItemSpec>& ControlBarModel::catalog()
{
    using G = Group;
    const int ctrl = unscaled(norma::core::size::controlMd);
    static const std::vector<ItemSpec> items {
        // View, left. Logic: Library (Browser), Inspector, Quick Help, Toolbar | Editors, Smart Controls, Mixer.
        // Kantus has no Quick Help, Toolbar or Smart Controls area yet.
        { "library", "Library", G::viewLeft, ctrl, 0, true, false },
        { "inspector", "Inspector", G::viewLeft, ctrl, 0, true, false },
        { "editor", "Piano Roll", G::viewLeft, ctrl, 0, true, true },
        { "mixer", "Mixer", G::viewLeft, ctrl, 0, true, false },

        // Transport, Logic default set.
        { "rewind", "Rewind", G::transport, ctrl, 0, true, false },
        { "forward", "Forward", G::transport, ctrl, 0, true, false },
        { "stop", "Stop", G::transport, ctrl, 0, true, false },
        { "play", "Play", G::transport, ctrl, 0, true, false },
        { "record", "Record", G::transport, ctrl, 0, true, false },
        { "cycle", "Cycle", G::transport, ctrl, 0, true, false },

        // Modes and Functions. Replace, Autopunch and Low Latency are optional in Logic.
        { "replace", "Replace", G::modes, unscaled(s48 + s16), 3, false, false },
        { "punch", "Autopunch", G::modes, unscaled(s48 + s24), 3, false, false },
        { "lowLatency", "Low Latency Mode", G::modes, ctrl, 4, false, false },
        { "countIn", "Count-in", G::modes, unscaled(s32 + s8), 0, true, true },
        { "metronome", "Metronome", G::modes, ctrl, 0, true, false },
        { "tuner", "Tuner", G::modes, ctrl, 2, false, false },
        { "masterVolume", "Master Volume", G::modes, unscaled(s48 * 1.5f), 5, true, true },
        { "outputMeter", "Output Meter", G::modes, unscaled(s48 * 1.8f), 5, false, true },

        // View, right. Logic: List Editors, Note Pad, Project Files. Kantus adds
        // the loopback agent presence pill.
        { "listEditors", "List Editors", G::viewRight, ctrl, 1, true, false },
        // MainComponent adds the Komites pill and the Jam button to every project's bar (see
        // setup), so the headless default set stays the Logic defaults the control-bar checks
        // pin down.
        // Widths chosen so a project's starting bar shows every item from a 1280 px window
        // with the LCD centred (control-bar and live-ui main check it).
        { "komitesJam", "Jam", G::viewRight, unscaled(s48 + s8), 4, false, true },
        { "komitesLive", "Komites Live", G::viewRight, unscaled(s48 * 2.5f), 2, false, true },
        { "agentPresence", "Agent Presence", G::viewRight, unscaled(s48 * 2.0f + s8), 2, true, true },
        { "snapshots", "Mix Snapshots", G::viewRight, unscaled(s48 * 1.5f), 2, false, true },
    };
    return items;
}

const ControlBarModel::ItemSpec* ControlBarModel::findSpec(const juce::String& id)
{
    for (const auto& spec : catalog()) {
        if (spec.id == id)
            return &spec;
    }
    return nullptr;
}

//==============================================================================
ControlBarModel::Config ControlBarModel::Config::defaults()
{
    Config config;
    for (const auto& spec : catalog()) {
        if (spec.defaultVisible)
            config.enabled.add(spec.id);
    }
    return config;
}

ControlBarModel::Config ControlBarModel::Config::allEnabled()
{
    Config config;
    for (const auto& spec : catalog())
        config.enabled.add(spec.id);
    return config;
}

bool ControlBarModel::Config::isEnabled(const juce::String& id) const
{
    return enabled.contains(id);
}

void ControlBarModel::Config::setEnabled(const juce::String& id, bool shouldBeEnabled)
{
    if (findSpec(id) == nullptr)
        return;

    // Logic offers either the master volume or the output meter in that slot.
    if (shouldBeEnabled && id == "outputMeter")
        setEnabled("masterVolume", false);
    else if (shouldBeEnabled && id == "masterVolume")
        setEnabled("outputMeter", false);

    juce::StringArray next;
    for (const auto& spec : catalog()) {
        const bool on = spec.id == id ? shouldBeEnabled : enabled.contains(spec.id);
        if (on)
            next.add(spec.id);
    }
    enabled = next;
}

juce::String ControlBarModel::Config::toString() const
{
    juce::StringArray ids;
    for (const auto& spec : catalog()) {
        if (enabled.contains(spec.id))
            ids.add(spec.id);
    }
    return "ids=" + ids.joinIntoString(",") + ";lcd=" + lcdModeId(lcdMode);
}

ControlBarModel::Config ControlBarModel::Config::fromString(const juce::String& text)
{
    Config config = defaults();
    bool sawIds = false;
    for (const auto& part : juce::StringArray::fromTokens(text, ";", {})) {
        const auto key = part.upToFirstOccurrenceOf("=", false, false).trim();
        const auto value = part.fromFirstOccurrenceOf("=", false, false).trim();
        if (key == "ids") {
            sawIds = true;
            const auto ids = juce::StringArray::fromTokens(value, ",", {});
            config.enabled.clear();
            for (const auto& spec : catalog()) {
                if (ids.contains(spec.id))
                    config.enabled.add(spec.id);
            }
        } else if (key == "lcd") {
            config.lcdMode = lcdModeFromId(value);
        }
    }
    if (!sawIds)
        config.enabled = defaults().enabled;
    return config;
}

bool ControlBarModel::Config::operator==(const Config& other) const
{
    if (lcdMode != other.lcdMode)
        return false;
    for (const auto& spec : catalog()) {
        if (isEnabled(spec.id) != other.isEnabled(spec.id))
            return false;
    }
    return true;
}

ControlBarModel::Config ControlBarModel::StateStore::read(const juce::ValueTree& editState)
{
    const auto node = editState.getChildWithName(kControlBarNode);
    if (!node.isValid() || !node.hasProperty(kControlBarConfigProp))
        return Config::defaults();
    return Config::fromString(node.getProperty(kControlBarConfigProp).toString());
}

void ControlBarModel::StateStore::write(juce::ValueTree& editState, const Config& config)
{
    auto node = editState.getChildWithName(kControlBarNode);
    if (!node.isValid()) {
        node = juce::ValueTree(kControlBarNode);
        editState.addChild(node, -1, nullptr);
    }
    node.setProperty(kControlBarConfigProp, config.toString(), nullptr);
}

std::optional<ControlBarModel::Config> ControlBarModel::StateStore::readIfPresent(
    const juce::ValueTree& editState)
{
    const auto node = editState.getChildWithName(kControlBarNode);
    if (!node.isValid() || !node.hasProperty(kControlBarConfigProp))
        return std::nullopt;
    return Config::fromString(node.getProperty(kControlBarConfigProp).toString());
}

ControlBarModel::Config ControlBarModel::StateStore::readUserDefault()
{
    const auto file = UserSettingsStore::getDefaultFile();
    auto child = UserSettingsStore::readChildCopy(file, "controlBarDefaults");
    if (child == nullptr)
        return Config::defaults();

    const auto text = child->getStringAttribute("config");
    return text.isNotEmpty() ? Config::fromString(text) : Config::defaults();
}

bool ControlBarModel::StateStore::writeUserDefault(const Config& config)
{
    return UserSettingsStore::updateChild(UserSettingsStore::getDefaultFile(),
                                          "controlBarDefaults",
                                          [&config](juce::XmlElement& child) {
                                              child.setAttribute("config", config.toString());
                                          });
}

bool ControlBarModel::StateStore::hasUserDefault()
{
    return UserSettingsStore::readChildCopy(UserSettingsStore::getDefaultFile(),
                                            "controlBarDefaults") != nullptr;
}

//==============================================================================
const ControlBarModel::Slot* ControlBarModel::Layout::find(const juce::String& id) const
{
    for (const auto& slot : slots) {
        if (slot.id == id)
            return &slot;
    }
    return nullptr;
}

juce::Rectangle<int> ControlBarModel::Layout::fieldBounds(const juce::String& id) const
{
    for (const auto& field : lcdFields) {
        if (field.id == id)
            return field.bounds;
    }
    return {};
}

int ControlBarModel::lcdGap(int scale)
{
    return px(s24, scale);
}

int ControlBarModel::idealLcdWidth(LcdMode mode, int scale)
{
    switch (mode) {
        case LcdMode::beatsAndProject: return px(s48 * 6.0f + s12, scale);
        case LcdMode::beatsAndTime: return px(s48 * 6.0f + s12, scale);
        case LcdMode::beats: return px(s48 * 5.0f, scale);
        case LcdMode::time: return px(s48 * 4.0f + s32, scale);
        case LcdMode::custom: return px(s48 * 10.0f, scale);
    }
    return px(s48 * 6.0f, scale);
}

int ControlBarModel::minLcdWidth(LcdMode mode, int scale)
{
    switch (mode) {
        case LcdMode::beatsAndProject: return px(s48 * 4.0f + s24, scale);
        case LcdMode::beatsAndTime: return px(s48 * 5.0f, scale);
        case LcdMode::beats: return px(s48 * 3.0f + s32, scale);
        case LcdMode::time: return px(s48 * 3.0f + s32, scale);
        case LcdMode::custom: return px(s48 * 7.0f + s24, scale);
    }
    return px(s48 * 4.0f, scale);
}

juce::String ControlBarModel::lcdModeId(LcdMode mode)
{
    switch (mode) {
        case LcdMode::beatsAndProject: return "beatsAndProject";
        case LcdMode::beatsAndTime: return "beatsAndTime";
        case LcdMode::beats: return "beats";
        case LcdMode::time: return "time";
        case LcdMode::custom: return "custom";
    }
    return "beatsAndProject";
}

juce::String ControlBarModel::lcdModeName(LcdMode mode)
{
    switch (mode) {
        case LcdMode::beatsAndProject: return "Beats & Project";
        case LcdMode::beatsAndTime: return "Beats & Time";
        case LcdMode::beats: return "Beats";
        case LcdMode::time: return "Time";
        case LcdMode::custom: return "Custom";
    }
    return {};
}

ControlBarModel::LcdMode ControlBarModel::lcdModeFromId(const juce::String& id)
{
    for (const auto mode : allLcdModes()) {
        if (lcdModeId(mode) == id)
            return mode;
    }
    return LcdMode::beatsAndProject;
}

std::vector<ControlBarModel::LcdMode> ControlBarModel::allLcdModes()
{
    return { LcdMode::beatsAndProject, LcdMode::beatsAndTime, LcdMode::beats, LcdMode::time, LcdMode::custom };
}

//==============================================================================
std::vector<ControlBarModel::LcdField> ControlBarModel::layoutLcd(juce::Rectangle<int> lcd, LcdMode mode, int scale)
{
    std::vector<LcdField> fields;
    if (lcd.isEmpty())
        return fields;

    auto inner = lcd.reduced(px(s4, scale), px(s2, scale));
    fields.push_back({ "menu", inner.removeFromRight(px(s16, scale)) });
    inner.removeFromRight(px(s2, scale));

    // Each entry is a field id and its share of the remaining width, in percent.
    std::vector<std::pair<const char*, int>> plan;
    switch (mode) {
        case LcdMode::beatsAndProject: plan = { { "position", 46 }, { "tempo", 27 }, { "signature", 27 } }; break;
        case LcdMode::beatsAndTime: plan = { { "position", 46 }, { "time", 54 } }; break;
        case LcdMode::beats: plan = { { "position", 100 } }; break;
        case LcdMode::time: plan = { { "time", 100 } }; break;
        case LcdMode::custom:
            plan = { { "position", 24 }, { "time", 26 }, { "tempo", 14 }, { "signature", 18 }, { "midi", 18 } };
            break;
    }

    const int total = inner.getWidth();
    for (std::size_t i = 0; i < plan.size(); ++i) {
        const bool last = i + 1 == plan.size();
        const int w = last ? inner.getWidth() : total * plan[i].second / 100;
        fields.push_back({ plan[i].first, inner.removeFromLeft(w) });
    }
    return fields;
}

ControlBarModel::Layout ControlBarModel::layout(int width, int height, const Config& config, int scale)
{
    auto result = layoutReserving(width, height, config, scale, 0);
    if (result.hidden.isEmpty())
        return result;

    // Items are hidden, so the More button needs its room at the far right. Lay out again with it reserved.
    return layoutReserving(width, height, config, scale, moreButtonWidth(scale));
}

int ControlBarModel::moreButtonWidth(int scale)
{
    return px(norma::core::size::controlMd, scale);
}

ControlBarModel::Layout ControlBarModel::layoutReserving(int width, int height, const Config& config, int scale,
                                                         int reservedRight)
{
    const int capsuleGap = px(s8, scale);
    const int zoneGap = px(s12, scale);
    const int clusterGap = lcdGap(scale);
    const int centre = width / 2;
    const int ideal = idealLcdWidth(config.lcdMode, scale);
    const int minLcd = minLcdWidth(config.lcdMode, scale);

    Layout result;

    // Items shown before any collapse.
    std::vector<const ItemSpec*> shown;
    for (const auto& spec : catalog()) {
        if (config.isEnabled(spec.id))
            shown.push_back(&spec);
    }

    auto isShown = [&shown](const ItemSpec* spec) {
        return std::find(shown.begin(), shown.end(), spec) != shown.end();
    };

    auto groupWidth = [&](Group group) {
        int w = 0;
        bool first = true;
        for (const auto* spec : shown) {
            if (spec->group != group)
                continue;
            if (!first && spec->capsuleBreakBefore)
                w += capsuleGap;
            w += px(static_cast<float>(spec->width), scale);
            first = false;
        }
        return w;
    };

    auto hideHighest = [&](bool onLeft, bool onRight) {
        const ItemSpec* best = nullptr;
        for (auto it = shown.rbegin(); it != shown.rend(); ++it) {
            const auto* spec = *it;
            if (spec->collapsePriority <= 0)
                continue;
            const bool left = leftSide(spec->group);
            if ((left && !onLeft) || (!left && !onRight))
                continue;
            if (best == nullptr || spec->collapsePriority > best->collapsePriority)
                best = spec;
        }
        if (best == nullptr)
            return false;
        shown.erase(std::find(shown.begin(), shown.end(), best));
        result.hidden.add(best->id);
        return true;
    };

    int lcdWidth = ideal;
    int lcdX = centre - ideal / 2;
    bool centred = false;
    bool fits = false;

    // Pass 1: keep the LCD centred, collapsing only on the side that is short.
    for (;;) {
        const int leftW = groupWidth(Group::viewLeft);
        const int rightW = groupWidth(Group::viewRight);
        const int leftAvail = centre - (leftW > 0 ? leftW + zoneGap : 0) - clusterGap - groupWidth(Group::transport);
        const int rightAvail = (width - centre) - (rightW + reservedRight > 0 ? rightW + reservedRight + zoneGap : 0)
                               - clusterGap - groupWidth(Group::modes);
        const int maxLcd = 2 * std::min(leftAvail, rightAvail);
        if (maxLcd >= minLcd) {
            lcdWidth = std::min(ideal, maxLcd);
            lcdX = centre - lcdWidth / 2;
            centred = true;
            fits = true;
            break;
        }
        if (!hideHighest(leftAvail * 2 < minLcd, rightAvail * 2 < minLcd))
            break;
    }

    // Pass 2: the cluster leaves the centre and sits in the free space between the view zones.
    if (!centred) {
        for (;;) {
            const int leftW = groupWidth(Group::viewLeft);
            const int rightW = groupWidth(Group::viewRight) + reservedRight;
            const int clusterStart = leftW > 0 ? leftW + zoneGap : 0;
            const int clusterEnd = width - (rightW > 0 ? rightW + zoneGap : 0);
            const int room = clusterEnd - clusterStart - groupWidth(Group::transport) - groupWidth(Group::modes)
                             - clusterGap * 2;
            if (room >= minLcd) {
                lcdWidth = std::min(ideal, room);
                const int clusterWidth = groupWidth(Group::transport) + clusterGap * 2 + lcdWidth + groupWidth(Group::modes);
                const int start = clusterStart + (clusterEnd - clusterStart - clusterWidth) / 2;
                lcdX = start + groupWidth(Group::transport) + clusterGap;
                fits = true;
                break;
            }
            if (!hideHighest(true, true)) {
                lcdWidth = std::max(0, room);
                lcdX = clusterStart + groupWidth(Group::transport) + clusterGap;
                break;
            }
        }
    }

    result.lcdBounds = { lcdX, 0, lcdWidth, height };
    result.lcdCentred = centred;
    result.fits = fits;

    // Place items. Left view zone from the left edge, right view zone from the right edge,
    // transport ending at the LCD and modes starting after it.
    auto placeRun = [&](Group group, int startX) {
        int x = startX;
        bool first = true;
        for (const auto& spec : catalog()) {
            if (spec.group != group)
                continue;
            if (!isShown(&spec))
                continue;
            if (!first && spec.capsuleBreakBefore)
                x += capsuleGap;
            const int w = px(static_cast<float>(spec.width), scale);
            result.slots.push_back({ spec.id, { x, 0, w, height }, true });
            x += w;
            first = false;
        }
        return x;
    };

    int usedLeft = placeRun(Group::viewLeft, 0);
    placeRun(Group::transport, lcdX - clusterGap - groupWidth(Group::transport));
    const int modesEnd = placeRun(Group::modes, lcdX + lcdWidth + clusterGap);
    placeRun(Group::viewRight, width - groupWidth(Group::viewRight) - reservedRight);

    for (const auto& spec : catalog()) {
        if (!isShown(&spec))
            result.slots.push_back({ spec.id, {}, false });
    }

    const bool moreShown = reservedRight > 0 && !result.hidden.isEmpty();
    result.slots.push_back({ "more", moreShown ? juce::Rectangle<int>(width - reservedRight, 0, reservedRight, height)
                                               : juce::Rectangle<int>(), moreShown });

    result.usedWidth = std::max(usedLeft, modesEnd) + groupWidth(Group::viewRight) + reservedRight;
    result.lcdFields = layoutLcd(result.lcdBounds, config.lcdMode, scale);
    return result;
}

//==============================================================================
ControlBarModel::BeatsReadout ControlBarModel::splitBeats(const juce::String& barsBeatsTicks)
{
    BeatsReadout readout;
    const auto parts = juce::StringArray::fromTokens(barsBeatsTicks.trim(), " ", {});
    if (parts.size() > 0)
        readout.bar = parts[0];
    if (parts.size() > 1)
        readout.beat = parts[1];
    if (parts.size() > 2)
        readout.division = parts[2];
    if (parts.size() > 3)
        readout.tick = parts[3];

    if (readout.bar.isNotEmpty() && !readout.bar.startsWithChar('-')) {
        // The session already pads bars to three digits; Logic draws those zeros dim.
        auto significant = readout.bar.trimCharactersAtStart("0");
        if (significant.isEmpty())
            significant = "0";
        readout.bar = significant;
        const int digits = significant.length();
        if (digits < 3)
            readout.barPadding = juce::String::repeatedString("0", 3 - digits);
    }
    return readout;
}

juce::String ControlBarModel::formatTime(double seconds)
{
    const auto totalMs = static_cast<juce::int64>(std::llround(std::max(0.0, seconds) * 1000.0));
    const auto ms = totalMs % 1000;
    const auto totalSec = totalMs / 1000;
    const auto sec = totalSec % 60;
    const auto min = (totalSec / 60) % 60;
    const auto hours = totalSec / 3600;
    return juce::String(hours) + ":" + juce::String(min).paddedLeft('0', 2) + ":"
           + juce::String(sec).paddedLeft('0', 2) + "." + juce::String(ms).paddedLeft('0', 3);
}

} // namespace kantus
