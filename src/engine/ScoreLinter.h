#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** One symbolic finding produced by the score linter. */
struct LintFinding {
    juce::String severity = "warning"; // error, warning, info
    juce::String ruleId;
    double bar = 1.0;
    double beat = 1.0;
    juce::String trackId;
    juce::String trackName;
    juce::String clipId;
    juce::String message;

    juce::var toVar() const;
};

struct LintOptions {
    /** "C minor" and similar. When empty the chord track supplies the harmony. */
    std::optional<juce::String> key;
    juce::StringArray trackIds;
    double startBeat = 0.0;
    /** Zero means the end of the edit. */
    double endBeat = 0.0;
};

struct LintReport {
    std::vector<LintFinding> findings;
    int errors = 0;
    int warnings = 0;
    int infos = 0;

    bool passes() const noexcept { return errors == 0; }
    juce::var toVar() const;
};

/** Runs every symbolic check over the requested range. Never mutates the edit. */
LintReport lintScore(const te::Edit& edit, const LintOptions& options);

/** "3.2" style bar and beat label for a timeline beat. */
juce::String barBeatLabel(const te::Edit& edit, double beat);
/** First beat of a 1-based bar. */
double beatForBar(const te::Edit& edit, int bar);

//==============================================================================
// Text sheets

struct SheetOptions {
    int startBar = 1;
    /** Zero means the last bar of the edit. */
    int endBar = 0;
    juce::StringArray trackIds;
};

struct TextSheet {
    juce::String markdown;
    juce::var json;
    bool ok = false;
};

/** Markers, tempo and meter, and per-track clip spans with a musical role. */
TextSheet arrangementSheet(const te::Edit& edit, const SheetOptions& options);

/** Quantised chord, bass, melody and drum summary, one line per bar. */
TextSheet scoreSheet(const te::Edit& edit, const SheetOptions& options);

} // namespace kantus
