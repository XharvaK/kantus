#include "engine/LegacyPlayerRegions.h"

#include <tracktion_engine/tracktion_engine.h>

#include <juce_core/juce_core.h>

namespace kantus {

namespace te = tracktion;

namespace {

const juce::Identifier kPlayerNode("PLAYER");
const juce::Identifier kTypeProp("type");

/** The old player's type spellings, as PlayerController::normaliseType accepted them. */
juce::String normalisePlayerType(const juce::String& raw)
{
    const auto type = raw.trim().toLowerCase();

    if (type == "keyboard" || type == "piano")
        return "keys";
    if (type == "drums" || type == "drum")
        return "drummer";
    if (type == "synth" || type == "synth player" || type == "synthplayer" || type == "synth-player")
        return "synth";
    if (type == "perc" || type == "percussion" || type == "percussionist")
        return "percussion";
    if (type == "gtr" || type == "guitar" || type == "guitarist")
        return "guitar";
    if (type == "string" || type == "strings")
        return "strings";
    if (type == "horn" || type == "horns" || type == "brass")
        return "horns";

    return type;
}

bool isKnownPlayerType(const juce::String& type)
{
    return juce::StringArray { "drummer", "percussion", "bass", "keys",
                               "guitar", "synth", "strings", "horns" }
        .contains(normalisePlayerType(type));
}

/** The old player state: a PLAYER child holding a known player type. */
juce::ValueTree findPlayerNode(const te::MidiClip& clip)
{
    auto node = clip.state.getChildWithName(kPlayerNode);

    if (! node.isValid() || ! isKnownPlayerType(node.getProperty(kTypeProp).toString()))
        return {};

    return node;
}

} // namespace

int LegacyPlayerRegions::convertToPlainMidi(te::Edit& edit)
{
    int converted = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        for (auto* clip : track->getClips()) {
            auto* midi = dynamic_cast<te::MidiClip*>(clip);

            if (midi == nullptr)
                continue;

            auto player = findPlayerNode(*midi);

            if (! player.isValid())
                continue;

            midi->state.removeChild(player, nullptr);
            ++converted;
        }
    }

    return converted;
}

} // namespace kantus
