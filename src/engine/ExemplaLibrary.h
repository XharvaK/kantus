#pragma once

#include <juce_core/juce_core.h>

#include <utility>
#include <vector>

namespace kantus {

/** One piece row inside an Exempla pattern block, with per-step levels 0..9 or melodic tokens. */
struct ExemplaPatternTrack
{
    juce::String piece;
    juce::String tag;
    std::vector<int> steps;
    std::vector<juce::String> tokens;
    int landingLevel = 0;

    bool isSymbolic() const noexcept { return ! tokens.empty(); }
};

/** Parsed machine-readable pattern block from an Exempla figures.md file. */
struct ExemplaPattern
{
    juce::String style;
    juce::String card;
    juce::String genre;
    juce::String part;
    juce::String meter;
    int meterNumerator = 4;
    int meterDenominator = 4;
    juce::String grouping;
    juce::String grid = "16th";
    double stepBeats = 0.25;
    int totalSteps = 16;
    int registerLow = 0;
    int registerHigh = 0;
    std::vector<ExemplaPatternTrack> tracks;
};

/** Optional v2 metadata parsed from playbook.json for phase-warps, interplay, and voice leading. */
struct ExemplaV2Meta
{
    bool present = false;
    juce::String trackRole;
    juce::StringArray semanticTags;
    std::vector<double> phaseWarpLowBpm;
    std::vector<double> phaseWarpHighBpm;
    double phaseWarpLowTempo = 100.0;
    double phaseWarpHighTempo = 200.0;
    double swingStraightenSlope = 0.0;
    double pocketLowMs = 0.0;
    double pocketMidMs = 0.0;
    double pocketHighMs = 0.0;
    double jitterLowMs = 4.0;
    double jitterMidMs = 3.0;
    double jitterHighMs = 4.0;
    double kickLockWeight = 0.65;
    double snareDuckWeight = 0.35;
    int bassClearanceSemitones = 4;
    juce::String voiceLeadingMode = "viterbi";
    double parallelPenalty = 0.0;
    bool isSubdivisionWarp = false;
    double pulseBeats = 1.0;
    double maxSnareJitterMs = 10.0;
    juce::String usul;
};

/** One style card from an Exempla playbook.json paired with its groove/fill/melodic patterns. */
struct ExemplaCard
{
    juce::String id;
    juce::String genre;
    juce::String instrument;
    juce::String style;
    juce::String appId;
    juce::StringArray alsoCalled;
    int tempoMin = 80;
    int tempoMax = 140;
    std::vector<std::pair<int, int>> meters;
    juce::String feel;
    juce::String swingText;
    juce::String skeleton;
    juce::String dynamics;
    juce::var sections;
    int registerLow = 0;
    int registerHigh = 0;

    ExemplaPattern grooveA;
    ExemplaPattern grooveB;
    ExemplaPattern fill1Bar;
    bool hasGrooveA = false;
    bool hasGrooveB = false;
    bool hasFill1Bar = false;

    ExemplaPattern verseCell1;
    ExemplaPattern verseCell2;
    ExemplaPattern turnaround;
    bool hasVerseCell1 = false;
    bool hasVerseCell2 = false;
    bool hasTurnaround = false;

    ExemplaV2Meta v2;
    std::vector<ExemplaPattern> verse8Bars;
    std::vector<ExemplaPattern> chorus8Bars;
    juce::StringArray verse8Roles;
    juce::StringArray chorus8Roles;
};

/**
    Data-driven loader and query index for the resources/exempla reference library.

    Loads plain-text playbook.json and figures.md files at startup without requiring C++
    code changes per genre.
*/
class ExemplaLibrary
{
public:
    static const ExemplaLibrary& shared();

    bool loadFromDirectory(const juce::File& rootDir);
    bool isLoaded() const noexcept { return loaded; }
    const std::vector<ExemplaCard>& allCards() const noexcept { return cards; }

    int cardCount(const juce::String& instrument = {}) const noexcept;

    /** Resolves a style name, card id, alias, or genre name (meter-aware when given). */
    const ExemplaCard* findStyle(const juce::String& instrument,
                                 const juce::String& styleQuery,
                                 int meterNumerator = 0,
                                 int meterDenominator = 0) const;

    bool hasStyle(const juce::String& instrument, const juce::String& styleQuery) const;
    static juce::String instrumentForPlayerType(const juce::String& playerType);

    /** Resolves a drum style name, card id, alias, or genre name (meter-aware when given). */
    const ExemplaCard* findDrumStyle(const juce::String& styleQuery,
                                     int meterNumerator = 0,
                                     int meterDenominator = 0) const;

    bool hasDrumStyle(const juce::String& styleQuery) const;
    juce::StringArray drumGenres() const;
    juce::var describeCatalog(const juce::String& instrument = "Drums") const;

    /** Locates resources/exempla from the working directory or executable ancestors. */
    static juce::File locateExemplaDirectory();

private:
    bool loaded = false;
    std::vector<ExemplaCard> cards;
};

} // namespace kantus
