#pragma once

#include "engine/CommandService.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    Sheets that tell Auris what Kantus can do: an index and one page per group of commands, under
    Commands/ in the capabilities folder. They are written from the list the commands run from, so
    they can't describe an older Kantus.
*/
class CommandSheets final {
public:
    CommandSheets() = delete;

    /** One page, named relative to Commands/. */
    struct Sheet {
        juce::String fileName;
        juce::String text;
    };

    /** INDEX.md first, then a page per group. */
    static std::vector<Sheet> build();

    /** Writes the pages under the capabilities root and removes the pages of groups that are gone.
        A page that did not change keeps its file. */
    static void write(const juce::File& capabilitiesRoot);

    /** The tool Auris calls the command with: kantus_read, kantus_analyze or kantus_act. */
    static juce::String toolFor(const CommandSpec& spec);

    /** False for a second name of the same command, and for the few that are not for Auris. */
    static bool isForAuris(const CommandSpec& spec);

    /** What the command does, in a sentence or two. Empty when its name says it all. */
    static juce::String noteFor(const juce::String& commandId);
};

} // namespace kantus
