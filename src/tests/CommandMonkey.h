#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

struct CommandMonkeyResult {
    int ran = 0;      ///< commands that changed or read something
    int refused = 0;  ///< the service said no, which is fine
    int undone = 0;   ///< changes that were taken back and put again
    juce::StringArray problems; ///< one line for each command whose undo or redo left something else
};

/** Random commands with well-formed values, such as Auris sends, on the song that is open. Every
    change is undone and done again, and the song must be the same both times. Leaves out what
    renders, listens to audio or reaches outside the song. The same seed gives the same commands.

    With whilePlaying the song plays all along instead, Cycle comes and goes, the playhead jumps, and
    undo and redo come in between. Nothing is compared then. It is called after every command, waits
    a moment, and says what is wrong with the sound, or nothing. */
CommandMonkeyResult runCommandMonkey(AudioSession& session, int count, int seed, bool printEach,
                                     const std::function<juce::String()>& whilePlaying = {});

/** The suite "random-commands": the same few hundred commands every time. */
void runRandomCommandSelfTests(const std::function<void(const juce::String&, bool)>& check);

/** What this process has asked for, in MB, or 0 where that can't be read. */
double memoryInUse();

} // namespace kantus::tests
