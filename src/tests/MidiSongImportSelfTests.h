#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus::tests {

/** The suite "midi-import": a MIDI file with several parts becomes tracks, sounds, levels, tempo and
    sections, wherever it lands. */
void runMidiSongImportSelfTests(const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
