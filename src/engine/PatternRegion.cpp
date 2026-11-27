#include "engine/PatternRegion.h"

namespace kantus {

const juce::Identifier& PatternRegion::tagProperty()
{
    static const juce::Identifier property("kantusPattern");
    return property;
}

const juce::Identifier& PatternRegion::nodeType()
{
    static const juce::Identifier type("KANTUSPATTERN");
    return type;
}

const juce::Identifier& PatternRegion::rowType()
{
    static const juce::Identifier type("ROW");
    return type;
}

const juce::Identifier& PatternRegion::stepType()
{
    static const juce::Identifier type("STEP");
    return type;
}

bool PatternRegion::isValidRate(const juce::String& rate)
{
    return stepBeatsForRate(rate) > 0.0;
}

double PatternRegion::stepBeatsForRate(const juce::String& rate)
{
    juce::ignoreUnused(rate);
    return 0.25;
}

int PatternRegion::defaultNoteForRow(int row)
{
    return 60 + juce::jlimit(0, kRowCount - 1, row);
}

PatternRegion::Pattern PatternRegion::defaultPattern()
{
    Pattern pattern;
    return pattern;
}

PatternRegion::Pattern PatternRegion::normalised(const Pattern& pattern)
{
    return pattern;
}

juce::ValueTree PatternRegion::toValueTree(const Pattern& pattern)
{
    juce::ignoreUnused(pattern);
    return {};
}

PatternRegion::Pattern PatternRegion::fromValueTree(const juce::ValueTree& tree)
{
    juce::ignoreUnused(tree);
    return defaultPattern();
}

bool PatternRegion::isPatternClip(const te::Clip& clip)
{
    juce::ignoreUnused(clip);
    return false;
}

std::optional<PatternRegion::Pattern> PatternRegion::patternOf(const te::Clip& clip)
{
    juce::ignoreUnused(clip);
    return std::nullopt;
}

bool PatternRegion::store(te::MidiClip& clip, const Pattern& pattern, juce::UndoManager* undoManager)
{
    juce::ignoreUnused(clip, pattern, undoManager);
    return false;
}

te::MidiClip* PatternRegion::createClip(te::Edit& edit, te::AudioTrack& track,
                                        double startBeat, double lengthBeats,
                                        const juce::String& name, const Pattern& pattern,
                                        juce::String* error)
{
    juce::ignoreUnused(edit, track, startBeat, lengthBeats, name, pattern);

    if (error != nullptr)
        *error = "Pattern regions are not implemented yet.";

    return nullptr;
}

int PatternRegion::renderToMidi(te::MidiList& list, const Pattern& pattern,
                                double clipLengthBeats, const RenderOptions& options,
                                juce::UndoManager* undoManager)
{
    juce::ignoreUnused(list, pattern, clipLengthBeats, options, undoManager);
    return 0;
}

} // namespace kantus
