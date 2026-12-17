#pragma once

#include "engine/LoopbackServer.h"

#include <juce_core/juce_core.h>

namespace kantus {

class AudioSession;

/**
    True when the argument list asks for the MCP stdio server instead of the GUI.

    The only required flag is --mcp-stdio. Optional flags:
      --project <bundleOrEdit>   open this project before serving
      --read-only                reject every mutating op
      --json <logPath>           append a local JSON Lines journal of requests and results
*/
bool isMcpRequest(const juce::StringArray& args);

/**
    Answers exactly one line of the JSON-RPC 2.0 stdio protocol.

    The line is one JSON object; the returned var is the response object, or a void
    var when the line is a notification (no id) and must not be answered.

    Supported methods: initialize, notifications/initialized (notification only),
    ping, tools/list and tools/call. Protocol errors use JSON-RPC codes; tool
    execution failures are returned inside the tool result with isError true and a
    CommandResult envelope as the single text content item.

    The per-session command service is kept between calls so requestId idempotency
    and render.status jobs survive across lines. readOnly rejects mutating ops with
    rejected.unsafe before CommandService is reached.

    This is a namespace-scope function (the "public static" of the M5 spec) so the
    self-tests can exercise the protocol without starting the stdio loop.
*/
juce::var processLine(const juce::String& line, AudioSession& session, bool readOnly);

/**
    Sets the optional local journal file. One JSON object per line holds the raw
    request and its response. An empty file disables journaling. Nothing is sent
    anywhere; the journal is the only persistence and it stays at this path.
*/
void setMcpJournalFile(AudioSession& session, const juce::File& journalFile);

/** The journal file currently set for this session, or an empty File. */
juce::File getMcpJournalFile(AudioSession& session);

/** Drops the per-session protocol state (command service and journal settings). */
void resetMcpProtocolState(AudioSession& session);

/**
    Runs the JSON-RPC 2.0 server over stdin/stdout until stdin closes or a
    {"method":"exit"} notification arrives.

    stdout carries protocol messages only; every diagnostic goes to stderr.
    No network port and no HTTP: this is a local stdio transport. Returns 0 on a
    clean stop, 2 on a flag or project-open error.
*/
int runMcpServer(AudioSession& session, const juce::StringArray& args);

/**
    Runs the stdio server, attaching to a live GUI when a discovery file matches
    and falling back to an offline session with --offline or no live instance.
*/
int runMcpServerStandalone(const juce::StringArray& args);

/**
    Handles one JSON-RPC line while attached to a live instance: enforces
    read-only locally, proxies the line, and appends the local journal entry.
    Returns the response var, or void when nothing should be written to stdout.
*/
juce::var processAttachedLine(const LoopbackServer::LiveDiscovery& live,
                              const juce::String& line,
                              bool readOnly,
                              const juce::File& journalFile = {});

} // namespace kantus
