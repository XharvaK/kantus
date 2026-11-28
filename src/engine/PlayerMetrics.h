#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <functional>
#include <optional>
#include <vector>

namespace kantus
{

struct BandContext;
struct ChordSpan;
struct DrumNote;
struct PlayerEvent;

//==============================================================================
/** Drum piece classes of the metric contract (W1_METRIC_DEFINITIONS.md, Input). */
enum class MetricPiece
{
    none,
    kick,
    snare,      // snare family, side stick included
    hat,        // closed, pedal (44) and open hats
    ride,       // ride and bell
    crash,      // crash and china
    tom,
    perc
};

/** Which kind of player the notes came from. Wrong-type metrics are absent. */
enum class MetricPlayerType
{
    drummer,
    bass,
    keys,
    other
};

/** One note as the metrics see it. Beats are quarter note beats from the region start. */
struct MetricNote
{
    double startBeats = 0.0;
    double lengthBeats = 0.25;
    int pitch = 60;             // MIDI, C3 = 60
    int velocity = 100;         // 1..127
    int channel = 1;
    MetricPiece piece = MetricPiece::none;   // drum notes only
};

/** One CC64 (sustain pedal) event. */
struct MetricControl
{
    double beat = 0.0;
    int value = 0;              // 0..127, below 64 is up
};

/** One bar of the region. Groups are additive groups in eighths, for example {2, 2, 3}. */
struct MetricBar
{
    int numerator = 4;
    int denominator = 4;
    std::vector<int> groupEighths;   // empty when the bar has no additive grouping
};

/** A drum fill. startBeats is measured from the start of the bar, not the region. */
struct MetricFillSpan
{
    int bar = 0;
    double startBeats = 0.0;
    double lengthBeats = 0.0;
};

/** One chord over a span of the region. */
struct MetricChord
{
    double startBeats = 0.0;
    double endBeats = 4.0;
    int rootPc = 0;
    int bassPc = -1;                         // slash bass pitch class, -1 when none
    std::vector<int> intervals { 0, 4, 7 }; // semitones above the root
    bool noChord = false;                    // N.C. spans are excluded where the contract says so
};

/** Persona caps for the physical speed check (contract 7). Strokes per second. */
struct MetricPersonaCaps
{
    double alternatingHandsSps = 14.5;
    double singleFootSps = 6.5;
    double doubleKickSps = 12.0;
    bool doubleKickStyle = false;            // double-kick metal: the kick cap is doubleKickSps
};

/** Everything the single-player metrics read. Build it with the adapters below or by hand. */
struct PlayerMetricsInput
{
    MetricPlayerType type = MetricPlayerType::other;
    std::vector<MetricNote> notes;
    std::vector<MetricControl> cc64;

    double bpm = 120.0;
    /** Optional tempo map: absolute region beat to milliseconds from the region start.
        When empty, the milliseconds come from bpm. */
    std::function<double (double)> beatsToMs;

    /** Per-bar meter. Empty means 4/4 for the whole region. The last bar repeats if needed. */
    std::vector<MetricBar> bars;
    double regionLengthBeats = 0.0;          // 0 means: up to the last note start

    std::vector<MetricChord> chords;

    /** True when the generator states its fill spans, even when there are none. False means
        the corpus fill rule (contract 6) decides which bars are fills. */
    bool fillSpansProvided = false;
    std::vector<MetricFillSpan> fillSpans;

    MetricPersonaCaps caps;
};

/** The band-level inputs (contract 16 and 17). */
struct BandMetricsInput
{
    std::vector<MetricNote> bassNotes;
    std::vector<MetricNote> keysNotes;
    std::vector<MetricFillSpan> fillSpans;
    std::vector<MetricBar> bars;
    double bpm = 120.0;
    std::function<double (double)> beatsToMs;

    bool hasBassPlayer = false;
    bool unisonRiffStyle = false;            // unison riff styles are exempt from low-end separation
};

//==============================================================================
/** Every metric of one region. An absent metric is std::nullopt and serialises as JSON null. */
struct PlayerMetrics
{
    /** Arc metrics for the whole song (file 48, card W2-10). Empty in W1. */
    struct PlayerArcMetrics {};

    std::optional<double> microtimingSdMs;
    std::optional<double> swingRatio8;
    std::optional<double> swingRatio16;
    std::optional<std::array<double, 3>> polskaRatios;
    std::optional<double> aksakRatio;
    std::optional<double> ghostVelocityGap;
    std::optional<double> ghostDensityPer2Bars;
    std::optional<double> fillRate;
    std::optional<double> plainLandingRate;
    std::optional<double> physicalSpeedViolations;
    std::optional<double> groupAccentRatio;
    std::optional<double> downbeatRootShare;
    std::optional<double> chordToneShare;
    std::optional<double> approachShare;
    std::optional<double> kickLockMeanMs;
    std::optional<double> kickLockJaccard;
    std::optional<double> voiceLeadingStep;
    std::optional<double> lowIntervalViolations;
    std::optional<double> pedalLiftClarity;

    /** Band metrics, filled by computeBandMetrics. Absent for a single player. */
    std::optional<double> fillClearHits;
    std::optional<double> lowEndViolations;

    PlayerArcMetrics arc;

    /** One object with every metric, JSON null for absent ones, and an empty arcMetrics object. */
    juce::var toVar() const;
};

//==============================================================================
/** Computes every single-player metric. drumNotes is the optional second input for kick lock:
    pass the drum notes of the same band when a bass region is measured against them. */
PlayerMetrics computePlayerMetrics (const PlayerMetricsInput& input,
                                    const std::vector<MetricNote>* drumNotes = nullptr);

/** Band metrics (fill clear hits and low end violations). */
void computeBandMetrics (const BandMetricsInput& band, PlayerMetrics& target);

//==============================================================================
// One function per metric, individually callable. Each returns std::nullopt when the
// metric does not apply to the input.
namespace playerMetrics
{
std::optional<double> microtimingSdMs (const PlayerMetricsInput& input);
std::optional<double> swingRatio8 (const PlayerMetricsInput& input);
std::optional<double> swingRatio16 (const PlayerMetricsInput& input);
std::optional<std::array<double, 3>> polskaRatios (const PlayerMetricsInput& input);
std::optional<double> aksakRatio (const PlayerMetricsInput& input);
std::optional<double> ghostVelocityGap (const PlayerMetricsInput& input);
std::optional<double> ghostDensityPer2Bars (const PlayerMetricsInput& input);
std::optional<double> fillRate (const PlayerMetricsInput& input);
std::optional<double> plainLandingRate (const PlayerMetricsInput& input);
std::optional<double> physicalSpeedViolations (const PlayerMetricsInput& input);
std::optional<double> groupAccentRatio (const PlayerMetricsInput& input);
std::optional<double> downbeatRootShare (const PlayerMetricsInput& input);
std::optional<double> chordToneShare (const PlayerMetricsInput& input);
std::optional<double> approachShare (const PlayerMetricsInput& input);
std::optional<double> kickLockMeanMs (const PlayerMetricsInput& input, const std::vector<MetricNote>& drumNotes);
std::optional<double> kickLockJaccard (const PlayerMetricsInput& input, const std::vector<MetricNote>& drumNotes);
std::optional<double> voiceLeadingStep (const PlayerMetricsInput& input);
std::optional<double> lowIntervalViolations (const PlayerMetricsInput& input);
std::optional<double> pedalLiftClarity (const PlayerMetricsInput& input);
std::optional<double> fillClearHits (const BandMetricsInput& band);
std::optional<double> lowEndViolations (const BandMetricsInput& band);
} // namespace playerMetrics

/** The piece class of a GM drum pitch (contract Input). Unknown pitches are perc. */
MetricPiece metricPieceForPitch (int gmPitch);

//==============================================================================
// Adapters from the engine types.

MetricPlayerType metricPlayerTypeFor (const juce::String& playerType);

/** Note events only (kind note). */
std::vector<MetricNote> metricNotesFromPlayerEvents (const std::vector<PlayerEvent>& events);

/** CC64 events only (controller 64). */
std::vector<MetricControl> metricCc64FromPlayerEvents (const std::vector<PlayerEvent>& events);

/** Drum notes, skipping the hi-hat pedal CC4 messages. Piece classes come from the GM pitch. */
std::vector<MetricNote> metricNotesFromDrumNotes (const std::vector<DrumNote>& notes);

std::vector<MetricChord> metricChordsFromChordSpans (const std::vector<ChordSpan>& chords);

/** Fills tempo, meter, chords and region length from a BandContext. Groups come from the
    pocket's odd meter grouping and are used only for an asymmetric meter. */
void applyBandContextToMetrics (PlayerMetricsInput& input, const BandContext& context);

} // namespace kantus
