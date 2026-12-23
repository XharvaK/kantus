#pragma once

#include "engine/SongChanges.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <vector>

namespace kantus {

/** One thing worth doing next, as a button beside the ask line. */
struct NextStep {
    enum class Do {
        ask,          ///< Auris does it; `words` is the request
        compareTakes, ///< opens the takes of `regionId`
        otherSound,   ///< opens "Play it on another instrument" for `regionId`, or "Play It with Magenta" for notes
        playParts,    ///< opens "Play the parts with Magenta" for the notes on `trackIds`
        toNotes,      ///< opens Convert Audio for `regionId`
        chords,       ///< writes the chords of `regionId` into the Chords lane
        band,         ///< Magenta's drums and bass join and write their parts
        tempo,        ///< the song takes over the tempo of `regionId`
        write,        ///< Magenta writes a part for each player in `trackIds`
        plain,        ///< Kantus does it; `words` could be typed in the ask line as well
        recordAgain,  ///< one more take of `regionId`, from its start
        update        ///< Magenta's parts that no longer fit are written again
    };

    juce::String label;
    Do what = Do::ask;
    juce::String words;
    juce::StringArray trackIds;
    juce::String regionId;
    double startBeat = 0.0;
    double endBeat = 0.0;
    juce::String placeName; ///< "Chorus"; empty for bars without a name
};

/** Two or three things that fit what the user just finished: a recording, a part by Magenta, new
    players, a new section. */
std::vector<NextStep> nextStepsAfter(const SongPicture& before, const SongPicture& now, bool aurisHere,
                                     const std::function<juce::String(double startBeat, double endBeat)>& barsFor);

/** Watches the song and keeps the steps that fit what was finished last. It looks only when
    something changed, and never while the song plays, records or is being written. */
class NextSteps final {
public:
    static constexpr int maxSteps = 3;

    struct Studio {
        std::function<juce::String()> signature; ///< changes with every step in the history
        std::function<SongPicture()> picture;
        std::function<bool()> isBusy;            ///< plays, records, or someone writes
        std::function<bool()> isAurisTalking;    ///< a request runs or its result is on screen
        std::function<bool()> isAurisHere;
        std::function<juce::String(double, double)> barsFor;
        std::function<juce::String()> partsToUpdate; ///< the button's words while some no longer fit, else empty
        std::function<juce::String(const juce::String&)> tempoLabel; ///< the button's words for a song's only recording, or empty
        std::function<void()> changed;           ///< other steps, or they came or went
    };

    explicit NextSteps(Studio studio);

    void setEnabled(bool shouldSuggest);
    bool isEnabled() const noexcept { return enabled; }

    /** The window calls it a few times a second. */
    void tick();
    /** Another song: nothing was finished in it yet. */
    void songReplaced();
    /** One was chosen. The others come back after a change of tempo, which finishes nothing. */
    void choose(const NextStep& step);

    /** What the buttons show now; empty while they would disturb. */
    const std::vector<NextStep>& getShown() const noexcept { return shown; }

private:
    void show(bool quiet);
    void clear();

    Studio studio;
    SongPicture last;
    juce::String signature;
    bool enabled = true;
    bool started = false;
    bool aurisHere = false;
    std::vector<NextStep> steps, shown;
    SongPicture before; ///< what `steps` came after
    bool offerAgain = false;
    juce::String loneRecording; ///< made while the song held nothing else, and still alone in it
    juce::String update, tempo;
};

} // namespace kantus
