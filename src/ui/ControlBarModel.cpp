#include "ui/ControlBarModel.h"

#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <cmath>

namespace kantus {

const ControlBarModel::Slot* ControlBarModel::Layout::find(const juce::String& id) const
{
    for (const auto& slot : slots) {
        if (slot.id == id)
            return &slot;
    }
    return nullptr;
}

namespace {
struct LegacySpec {
    juce::String id;
    int width = 28;
    int priority = 0;
    bool visible = true;
};

std::vector<LegacySpec> defaultItems()
{
    using namespace norma::core;
    const int ctrl = static_cast<int>(std::lround(size::controlMd));
    return {
        { "library", ctrl, 0, true },
        { "inspector", ctrl, 0, true },
        { "mixer", ctrl, 0, true },
        { "editor", ctrl, 0, true },
        { "rewind", ctrl, 0, true },
        { "play", ctrl + static_cast<int>(std::lround(space::s4)), 0, true },
        { "stop", ctrl, 0, true },
        { "record", ctrl, 0, true },
        { "cycle", ctrl, 0, true },
        { "replace", static_cast<int>(std::lround(space::s48 + space::s16)), 0, true },
        { "punch", static_cast<int>(std::lround(space::s48 + space::s8)), 0, true },
        { "countIn", static_cast<int>(std::lround(space::s48 + space::s24)), 0, true },
        { "metronome", static_cast<int>(std::lround(space::s48 - space::s4)), 2, true },
        { "solo", static_cast<int>(std::lround(space::s48 - space::s4)), 3, true },
        { "masterVolume", static_cast<int>(std::lround(space::s48 * 2.0f - space::s8)), 3, true },
        { "lowLatency", static_cast<int>(std::lround(space::s48 - space::s4)), 1, true },
        { "devicePill", static_cast<int>(std::lround(space::s48 * 3.0f + space::s12)), 2, true },
        { "settings", static_cast<int>(std::lround(space::s48 * 2.0f)), 0, true }
    };
}
} // namespace

// Red stubs for the rework API. The green commit replaces them.
ControlBarModel::Config ControlBarModel::Config::defaults() { return {}; }
ControlBarModel::Config ControlBarModel::Config::allEnabled() { return {}; }
bool ControlBarModel::Config::isEnabled(const juce::String& id) const { return enabled.contains(id); }
void ControlBarModel::Config::setEnabled(const juce::String&, bool) {}
juce::String ControlBarModel::Config::toString() const { return {}; }
ControlBarModel::Config ControlBarModel::Config::fromString(const juce::String&) { return {}; }
bool ControlBarModel::Config::operator==(const Config&) const { return false; }
ControlBarModel::Config ControlBarModel::StateStore::read(const juce::ValueTree&) { return {}; }
void ControlBarModel::StateStore::write(juce::ValueTree&, const Config&) {}
juce::Rectangle<int> ControlBarModel::Layout::fieldBounds(const juce::String&) const { return {}; }
const std::vector<ControlBarModel::ItemSpec>& ControlBarModel::catalog()
{
    static const std::vector<ItemSpec> empty;
    return empty;
}
const ControlBarModel::ItemSpec* ControlBarModel::findSpec(const juce::String&) { return nullptr; }
std::vector<ControlBarModel::LcdField> ControlBarModel::layoutLcd(juce::Rectangle<int>, LcdMode, int) { return {}; }
int ControlBarModel::idealLcdWidth(LcdMode, int) { return 0; }
int ControlBarModel::minLcdWidth(LcdMode, int) { return 0; }
juce::String ControlBarModel::lcdModeId(LcdMode) { return {}; }
juce::String ControlBarModel::lcdModeName(LcdMode) { return {}; }
ControlBarModel::LcdMode ControlBarModel::lcdModeFromId(const juce::String&) { return LcdMode::beatsAndProject; }
std::vector<ControlBarModel::LcdMode> ControlBarModel::allLcdModes() { return {}; }
ControlBarModel::BeatsReadout ControlBarModel::splitBeats(const juce::String&) { return {}; }
juce::String ControlBarModel::formatTime(double) { return {}; }

ControlBarModel::Layout ControlBarModel::layout(int width, int height, const Config&, int scale)
{
    using namespace norma::core;
    const int s = std::max(1, scale);
    auto sc = [s](float v) { return static_cast<int>(std::lround(v * static_cast<float>(s))); };

    const int gap4 = sc(space::s4);
    const int gap8 = sc(space::s8);
    const int gap12 = sc(space::s12);

    auto specs = defaultItems();
    for (auto& spec : specs) {
        spec.width *= s;
        if (spec.id == "replace")
            spec.width = sc(space::s48 + space::s16);
        else if (spec.id == "punch")
            spec.width = sc(space::s48 + space::s8);
        else if (spec.id == "countIn")
            spec.width = sc(space::s48 + space::s24);
        else if (spec.id == "metronome" || spec.id == "solo" || spec.id == "lowLatency")
            spec.width = sc(space::s48 - space::s4);
        else if (spec.id == "masterVolume")
            spec.width = sc(space::s48 * 2.0f - space::s8);
        else if (spec.id == "devicePill")
            spec.width = sc(space::s48 * 3.0f + space::s12);
        else if (spec.id == "settings")
            spec.width = sc(space::s48 * 2.0f);
    }

    auto widthOf = [&specs](const juce::String& id) {
        for (const auto& spec : specs) {
            if (spec.id == id)
                return spec.width;
        }
        return 0;
    };

    const int leftItemsWidth = widthOf("library") + widthOf("inspector") + widthOf("mixer") + widthOf("editor")
                               + gap4 * 3 + gap8
                               + widthOf("rewind") + gap4 + widthOf("play") + gap4
                               + widthOf("stop") + gap4 + widthOf("record") + gap4 + widthOf("cycle");

    int pillWidth = sc(space::s48 * 3.0f + space::s12);
    bool showSolo = width >= sc(1120.0f);
    bool showMaster = width >= sc(1200.0f);
    bool showLowLatency = true;
    bool showPill = true;

    auto rightItemsWidth = [&]() {
        int total = widthOf("settings") + gap8;
        total += showPill ? pillWidth : 0;
        total += showLowLatency ? gap4 + widthOf("lowLatency") : 0;
        total += showMaster ? gap4 + widthOf("masterVolume") : 0;
        total += showSolo ? gap4 + widthOf("solo") : 0;
        total += gap4 + widthOf("metronome");
        total += gap4 + widthOf("countIn");
        total += gap4 + widthOf("punch");
        total += gap4 + widthOf("replace");
        return total;
    };

    int lcdMin = sc(160.0f);
    const int lcdIdeal = sc(340.0f);

    auto fitsNow = [&]() {
        return leftItemsWidth + gap12 * 2 + rightItemsWidth() + lcdMin <= width;
    };

    if (!fitsNow() && showMaster)
        showMaster = false;
    if (!fitsNow() && showSolo)
        showSolo = false;
    if (!fitsNow() && showPill) {
        pillWidth = sc(120.0f);
    }
    if (!fitsNow() && showPill)
        showPill = false;
    if (!fitsNow()) {
        lcdMin = sc(120.0f);
    }

    Layout result;
    result.slots.reserve(specs.size());

    auto pushSlot = [&result](const juce::String& id, juce::Rectangle<int> bounds, bool visible) {
        Slot slot;
        slot.id = id;
        slot.bounds = bounds;
        slot.visible = visible;
        result.slots.push_back(std::move(slot));
    };

    // Left cluster.
    int x = 0;
    const int ctrl = widthOf("library");
    for (const auto* id : { "library", "inspector", "mixer", "editor" }) {
        pushSlot(id, { x, 0, ctrl, height }, true);
        x += ctrl + gap4;
    }
    x += gap8 - gap4; // replace the last item gap with the section gap

    const int playW = widthOf("play");
    pushSlot("rewind", { x, 0, widthOf("rewind"), height }, true);
    x += widthOf("rewind") + gap4;
    pushSlot("play", { x, 0, playW, height }, true);
    x += playW + gap4;
    pushSlot("stop", { x, 0, widthOf("stop"), height }, true);
    x += widthOf("stop") + gap4;
    pushSlot("record", { x, 0, widthOf("record"), height }, true);
    x += widthOf("record") + gap4;
    pushSlot("cycle", { x, 0, widthOf("cycle"), height }, true);
    x += widthOf("cycle");

    const int leftEnd = x;

    // Right cluster, placed from the right edge in display order.
    int rightX = width;
    auto placeRight = [&](const juce::String& id, bool visible, int customWidth, int gapBefore) {
        if (!visible) {
            pushSlot(id, {}, false);
            result.hidden.add(id);
            return;
        }
        const int w = customWidth > 0 ? customWidth : widthOf(id);
        rightX -= w;
        pushSlot(id, { rightX, 0, w, height }, true);
        rightX -= gapBefore;
    };

    placeRight("settings", true, -1, gap8);
    placeRight("devicePill", showPill, showPill ? pillWidth : -1, gap4);
    placeRight("lowLatency", showLowLatency, -1, gap4);
    placeRight("masterVolume", showMaster, -1, gap4);
    placeRight("solo", showSolo, -1, gap4);
    placeRight("metronome", true, -1, gap4);
    placeRight("countIn", true, -1, gap4);
    placeRight("punch", true, -1, gap4);
    placeRight("replace", true, -1, gap4);

    const int lcdX = leftEnd + gap12;
    const int lcdAvailable = std::max(0, rightX + gap4 - gap12 - lcdX);
    const int lcdWidth = std::clamp(lcdAvailable, 0, lcdIdeal);
    result.lcdBounds = { lcdX, 0, lcdWidth, height };
    result.usedWidth = std::max(leftEnd, width - rightX - gap4);
    result.fits = lcdWidth >= lcdMin && leftEnd + gap12 <= rightX + gap4;
    return result;
}

} // namespace kantus
