#pragma once

#include "engine/ChordController.h"

#include <optional>
#include <vector>

namespace kantus {

/** Chords the way people type or say them:

        Am Dm7 F G            one a bar
        C | Am F | G          with bar lines, several in a bar; an empty bar or % holds the last one
        am dm7 f g            in small letters
        A minor, F, G major   in words
        Am F C G x2           played twice

    The ask line, the Chords lane and Auris all read them here. */
struct ChordLine {
    std::vector<juce::StringArray> bars;

    /** Reads the whole text or nothing: one word that is no chord, and it is not a line of chords. */
    static std::optional<ChordLine> read(const juce::String& text);
    /** "am7" is "Am7". Empty when the word is no chord. */
    static juce::String asChord(const juce::String& word);

    int getNumBars() const noexcept { return static_cast<int>(bars.size()); }
    int getNumChords() const noexcept;
    /** "Am Dm7 F G", or "C | Am F | G" when a bar has more than one. */
    juce::String toText() const;
    /** The line again and again, until it is this many bars long. A longer line stays whole. */
    ChordLine filling(int numBars) const;

    /** Where they land when the first bar is firstBar (from 1), whatever the time signature there. */
    std::vector<ChordController::ChordInfo> layOut(const te::Edit& edit, int firstBar) const;
    /** Writes them over what is there. A chord that reaches in from outside keeps its part outside.
        One undo step. */
    bool write(te::Edit& edit, int firstBar, const juce::String& undoName = "Write Chords") const;
};

} // namespace kantus
