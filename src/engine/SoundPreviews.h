#pragma once

#include "engine/KomitesPresets.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <functional>

namespace kantus {

class AudioSession;

/** Lets you hear a Magenta sound before you use it. The first time, Magenta plays a short phrase
    with it: the same four chords and tempo for every sound, so they compare. The phrase is kept, so
    the next time it starts at once, also with Magenta off.

    One sound at a time. Message thread. */
class SoundPreviews final : private juce::Timer {
public:
    enum class State { idle, making, playing };

    explicit SoundPreviews(AudioSession& session);
    ~SoundPreviews() override;

    /** Plays it, or stops it when it is the one playing or being made. */
    void listen(const komites::KomitesPreset& sound);
    void stop();

    State getState() const noexcept { return state; }
    /** The sound being made or played; empty when idle. */
    const juce::String& getSoundId() const noexcept { return soundId; }
    /** Why the last one could not be heard, or empty. */
    const juce::String& getError() const noexcept { return error; }

    /** Something above changed. */
    std::function<void()> onChange;

    /** Makes one without playing it. Tonight's work, for all of them, and the tests' way in. */
    void make(const komites::KomitesPreset& sound, std::function<void(juce::String error)> done);

    /** Where a sound's phrase is kept. Another part, other words or amounts make another file. */
    static juce::File fileFor(const komites::KomitesPreset& sound);
    static bool isMade(const komites::KomitesPreset& sound) { return fileFor(sound).existsAsFile(); }

    /** Brings a phrase to the loudness all of them have, by its louder part: a single peak does not
        make the rest quiet, and rests do not make it loud. False when it is silent. */
    static bool evenLoudness(juce::AudioBuffer<float>& phrase, double sampleRate);
    /** How loud the louder part is: the RMS of 0.4 s that a tenth of the phrase is above. */
    static float loudPartOf(const juce::AudioBuffer<float>& phrase, double sampleRate);

    static constexpr double kPhraseSeconds = 7.2; ///< three bars at 100
    static constexpr double kLeadInSeconds = 2.4; ///< one bar more, to get going

private:
    void timerCallback() override;
    void play(const komites::KomitesPreset& sound);
    void set(State newState, const juce::String& id, const juce::String& newError = {});

    AudioSession& session;
    State state = State::idle;
    juce::String soundId, error;
    int renderId = 0;
    juce::Array<juce::File> temporary; ///< of the phrase being made
};

} // namespace kantus
