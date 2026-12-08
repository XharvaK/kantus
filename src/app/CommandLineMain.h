#pragma once

#include <juce_core/juce_core.h>

namespace kantus {

class AudioSession;

/** True when the argument list asks for the headless command line instead of the GUI. */
bool isCommandLineRequest(const juce::StringArray& args);

/**
    Runs one headless command line request against the session.

    Flags:
      --state
      --command <id> [json]          (the JSON may also follow --args)
      --command-schema
      --list
      --dry-run
      --confirm
      --expected-revision <n>
      --request-id <id>
      --json <path>

    Prints exactly one JSON object to stdout. Returns 0 for applied,
    applied_verified and runtime results, 1 for rejected and needs_confirmation,
    and 2 for bad usage. Opens no windows, dialogs or audio devices.
*/
int runCommandLine(AudioSession& session, const juce::StringArray& args);

/**
    Fast-path CLI entry point (P3 A-01): parses arguments and attempts live loopback
    discovery before constructing a throwaway headless AudioSession.
*/
int runCommandLine(const juce::StringArray& args);

} // namespace kantus
