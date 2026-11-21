#include "engine/ScreensetStore.h"

namespace kantus {

namespace {

const juce::Identifier kRoot("KANTUS_SCREEN_SETS");
const juce::Identifier kSet("SET");
const juce::Identifier kIndex("index");
const juce::Identifier kInspector("inspectorOpen");
const juce::Identifier kMixer("mixerOpen");
const juce::Identifier kPianoRoll("pianoRollOpen");
const juce::Identifier kRightPane("rightPane");
const juce::Identifier kZoom("zoom");
const juce::Identifier kScroll("scrollBeats");

juce::ValueTree findSet(const te::Edit& edit, int index)
{
    const auto root = edit.state.getChildWithName(kRoot);

    for (const auto& child : root)
        if (child.hasType(kSet) && static_cast<int>(child.getProperty(kIndex, 0)) == index)
            return child;

    return {};
}

} // namespace

void ScreensetStore::save(te::Edit& edit, int index, const Screenset& screenset)
{
    if (index < 1 || index > kCount)
        return;

    auto root = edit.state.getChildWithName(kRoot);

    if (! root.isValid()) {
        root = juce::ValueTree(kRoot);
        edit.state.addChild(root, -1, nullptr);
    }

    auto set = findSet(edit, index);

    if (! set.isValid()) {
        set = juce::ValueTree(kSet);
        set.setProperty(kIndex, index, nullptr);
        root.addChild(set, -1, nullptr);
    }

    set.setProperty(kInspector, screenset.inspectorOpen, nullptr);
    set.setProperty(kMixer, screenset.mixerOpen, nullptr);
    set.setProperty(kPianoRoll, screenset.pianoRollOpen, nullptr);
    set.setProperty(kRightPane, screenset.rightPane, nullptr);
    set.setProperty(kZoom, screenset.zoom, nullptr);
    set.setProperty(kScroll, screenset.scrollBeats, nullptr);
}

std::optional<Screenset> ScreensetStore::load(const te::Edit& edit, int index)
{
    const auto set = findSet(edit, index);

    if (! set.isValid())
        return std::nullopt;

    Screenset screenset;
    screenset.inspectorOpen = static_cast<bool>(set.getProperty(kInspector, false));
    screenset.mixerOpen = static_cast<bool>(set.getProperty(kMixer, false));
    screenset.pianoRollOpen = static_cast<bool>(set.getProperty(kPianoRoll, false));
    screenset.rightPane = set.getProperty(kRightPane).toString();
    screenset.zoom = static_cast<double>(set.getProperty(kZoom, 1.0));
    screenset.scrollBeats = static_cast<double>(set.getProperty(kScroll, 0.0));
    return screenset;
}

bool ScreensetStore::has(const te::Edit& edit, int index)
{
    return findSet(edit, index).isValid();
}

} // namespace kantus
