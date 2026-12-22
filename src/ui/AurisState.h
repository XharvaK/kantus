#pragma once

#include <juce_core/juce_core.h>

namespace kantus {

/** What the ask line, the first screen and the Magenta player show about Auris. */
struct AurisState {
    /** The connection to Auris is up. */
    bool connected = false;
    /** The owner disconnected Auris, so Kantus does not try again by itself. */
    bool switchedOff = false;
    /** Auris may change the song, not only look at it. */
    bool mayChange = true;
    /** A request is running. */
    bool working = false;
    /** Auris waits for an answer in the conversation. */
    bool asking = false;
    double workingSeconds = 0.0;
    /** What Auris does right now, such as "choosing a sound". Empty while thinking. */
    juce::String activity;

    bool canAsk() const noexcept { return connected && ! working && ! asking; }
};

namespace auris_words {

/** What a studio step means to a musician: "live.write" is "asking Magenta for a part". */
juce::String activityFor(const juce::String& op);

/** The placeholder of the ask line. */
juce::String promptFor(const AurisState& state);

/** "Auris is choosing a sound" and the time, while a request runs. */
juce::String progressFor(const AurisState& state);

/** Auris's markdown answer as plain text, for the card above the ask line. */
juce::String plainText(const juce::String& markdown);

} // namespace auris_words

} // namespace kantus
