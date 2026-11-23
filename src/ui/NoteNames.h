#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace kantus::note_names {

/** Logic's note naming: MIDI 60 is C3, so the same name reads the same in the Piano Roll, the
    List Editor and the Session Player editor. */
inline juce::String forMidiNote(int midiNote)
{
    return juce::MidiMessage::getMidiNoteName(juce::jlimit(0, 127, midiNote), true, true, 3);
}

} // namespace kantus::note_names
