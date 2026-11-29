#include "engine/PlayerMetricsReport.h"

#include "engine/BandContext.h"
#include "engine/BandContextBuilder.h"
#include "engine/ChordController.h"
#include "engine/PlayerController.h"
#include "engine/PlayerMetrics.h"
#include "engine/TempoMapController.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <vector>

// W1-4: the --player-metrics report. Each style and type is rendered as a 16 bar region over
// C, Am, F, G (one bar each, repeated) at three seeds and three tempos, through the same generator
// and post passes a real region uses (PlayerController::generatedEventsFor). Metrics are computed
// per window, as the bands were built: 2 bars for the Drummer, 4 bars for bass, keys and synth.
// Scores are medians and shares over every window of a style. Report only: nothing here fails a run.

namespace kantus {

namespace {

constexpr int kRunBars = 16;
constexpr int kLastDrummerPersona = 10;          // drummer values 0..10: 0 lets the engine pick
constexpr double kEps = 1.0e-9;

const std::array<int, 3> kSeeds { 1, 2, 3 };
const std::array<const char*, 4> kProgression { "C", "Am", "F", "G" };
const std::array<const char*, 4> kPlayerTypes { "drummer", "bass", "keys", "synth" };

//==============================================================================
// Bands file

juce::var propertyOf (const juce::var& object, const juce::String& key)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty (juce::Identifier (key));
    return {};
}

double numberOf (const juce::var& value, double fallback)
{
    return value.isVoid() ? fallback : static_cast<double> (value);
}

double medianOf (std::vector<double> values)
{
    std::sort (values.begin(), values.end());
    const auto n = values.size();
    if (n == 0)
        return 0.0;
    if (n % 2 == 1)
        return values[n / 2];
    return 0.5 * (values[n / 2 - 1] + values[n / 2]);
}

//==============================================================================
// Metric rows

// Every scalar metric in the order the report lists them. polskaRatios is an array with no band
// in the contract and is left out of the report.
std::vector<std::pair<juce::String, std::optional<double>>> entriesOf (const PlayerMetrics& metrics)
{
    return {
        { "microtimingSdMs", metrics.microtimingSdMs },
        { "swingRatio8", metrics.swingRatio8 },
        { "swingRatio16", metrics.swingRatio16 },
        { "aksakRatio", metrics.aksakRatio },
        { "ghostVelocityGap", metrics.ghostVelocityGap },
        { "ghostDensityPer2Bars", metrics.ghostDensityPer2Bars },
        { "fillRate", metrics.fillRate },
        { "plainLandingRate", metrics.plainLandingRate },
        { "physicalSpeedViolations", metrics.physicalSpeedViolations },
        { "groupAccentRatio", metrics.groupAccentRatio },
        { "downbeatRootShare", metrics.downbeatRootShare },
        { "chordToneShare", metrics.chordToneShare },
        { "approachShare", metrics.approachShare },
        { "kickLockMeanMs", metrics.kickLockMeanMs },
        { "kickLockJaccard", metrics.kickLockJaccard },
        { "voiceLeadingStep", metrics.voiceLeadingStep },
        { "lowIntervalViolations", metrics.lowIntervalViolations },
        { "pedalLiftClarity", metrics.pedalLiftClarity },
        { "fillClearHits", metrics.fillClearHits },
        { "lowEndViolations", metrics.lowEndViolations },
    };
}

juce::StringArray metricOrder()
{
    juce::StringArray names;
    for (const auto& entry : entriesOf (PlayerMetrics {}))
        names.add (entry.first);
    return names;
}

//==============================================================================
// The matrix

// Tempos: the style's declared typical tempo when the code states one, else 80, 100 and 124.
// The only declared tempo in the player code is the drum and bass breakbeat (DrummerGenerator,
// makeDrumAndBass: written at 170 BPM). Every other style uses the fixed three.
std::array<int, 3> tempiFor (const juce::String& type, const juce::String& style)
{
    if (type == "drummer" && style == "drumandbass") {
        // Integer arithmetic: 0.85 * 170 is 144.49999 in floating point. Half up: 144.5 is 145.
        const int typical = 170;
        return { (85 * typical + 50) / 100, typical, (115 * typical + 50) / 100 };
    }
    return { 80, 100, 124 };
}

// Meter: every style's own declarations are 4/4 (the odd meter drummer layer only plays when the
// song asks for an odd meter), so every run is 4/4 and no x/8 style is skipped.
MetricBar meterFor (const juce::String& /*type*/, const juce::String& /*style*/)
{
    MetricBar bar;
    bar.numerator = 4;
    bar.denominator = 4;
    return bar;
}

// The Drummer in the family default style for a bass, keys or synth run: the visible drummer
// style with the genre's own id, else the first with that family, else pop.
juce::String companionDrummerStyle (const PlayerBands& bands, const juce::String& family,
                                    const juce::StringArray& drummerStyles)
{
    auto genre = family;
    const int dash = genre.lastIndexOfChar ('-');
    if (dash >= 0)
        genre = genre.substring (dash + 1);

    if (genre.isEmpty())
        return "pop";

    if (drummerStyles.contains (genre) && bands.familyFor ("drummer", genre) == genre)
        return genre;

    for (const auto& style : drummerStyles)
        if (bands.familyFor ("drummer", style) == genre)
            return style;

    return "pop";
}

juce::StringArray visibleStyles (const juce::String& type)
{
    juce::StringArray ids;
    const auto described = propertyOf (PlayerController::describeStyles (type), "styles");
    if (auto* array = described.getArray())
        for (const auto& entry : *array)
            ids.add (propertyOf (entry, "id").toString());
    return ids;
}

//==============================================================================
// Rendering one run

std::unique_ptr<te::Edit> makeRunEdit (te::Engine& engine, int seed, double bpm, juce::String& error)
{
    auto edit = te::Edit::createSingleTrackEdit (engine);
    if (edit == nullptr) {
        error = "could not create an edit";
        return nullptr;
    }

    edit->ensureNumberOfAudioTracks (2);
    BandContextBuilder::setBandSeed (*edit, static_cast<juce::uint32> (seed), nullptr);

    TempoMapController tempoMap (*edit);
    const auto tempo = tempoMap.setTempoAtIndex (0, bpm);
    if (! tempo.ok) {
        error = "tempo " + juce::String (bpm) + ": " + tempo.message;
        return nullptr;
    }

    ChordController::ensureChordTrack (*edit, true);
    for (int bar = 0; bar < kRunBars; ++bar) {
        const juce::String chord = kProgression[static_cast<std::size_t> (bar) % kProgression.size()];
        if (ChordController::addChord (*edit, chord, 4.0 * bar, 4.0, true) == nullptr) {
            error = "chord " + chord + " was not accepted";
            return nullptr;
        }
    }

    return edit;
}

te::MidiClip* insertPlayer (te::Edit& edit, int trackIndex, const juce::String& type, const juce::String& style,
                            int persona, int seed, juce::String& error)
{
    const auto tracks = te::getAudioTracks (edit);
    if (trackIndex >= tracks.size()) {
        error = "missing track " + juce::String (trackIndex);
        return nullptr;
    }

    juce::var params (new juce::DynamicObject());
    params.getDynamicObject()->setProperty ("style", style);
    params.getDynamicObject()->setProperty ("seed", seed);
    if (type == "drummer")
        params.getDynamicObject()->setProperty ("drummer", persona);

    PlayerController::InsertOptions options;
    options.type = type;
    options.startBeat = 0.0;
    options.bars = kRunBars;
    options.params = params;
    options.name = type + " " + style;

    juce::String insertError;
    auto* clip = PlayerController::insertRegion (*tracks.getUnchecked (trackIndex), options, &insertError);
    if (clip == nullptr)
        error = type + " " + style + ": " + insertError;
    return clip;
}

// The drum fill spans of a Drummer's events, as PlayerController's fill receipt states them: one
// per bar that holds a fill note, from the first fill start to the last fill end in that bar.
std::vector<MetricFillSpan> fillSpansOf (const std::vector<PlayerEvent>& events, double barBeats)
{
    struct Extent {
        double start = 0.0;
        double end = 0.0;
    };
    std::map<int, Extent> byBar;

    for (const auto& event : events) {
        if (! event.isNote() || ! event.articulation.startsWith ("fill"))
            continue;

        const int bar = static_cast<int> (std::floor (event.startBeats / barBeats + kEps));
        const double end = event.startBeats + juce::jmax (0.01, event.lengthBeats);
        auto it = byBar.find (bar);
        if (it == byBar.end())
            byBar[bar] = { event.startBeats, end };
        else {
            it->second.start = juce::jmin (it->second.start, event.startBeats);
            it->second.end = juce::jmax (it->second.end, end);
        }
    }

    std::vector<MetricFillSpan> spans;
    for (const auto& [bar, extent] : byBar)
        spans.push_back ({ bar, extent.start - bar * barBeats, extent.end - extent.start });
    return spans;
}

// Notes that start inside [from, to), moved so that from is beat 0.
std::vector<MetricNote> sliceNotes (const std::vector<MetricNote>& notes, double from, double to)
{
    std::vector<MetricNote> out;
    for (auto note : notes) {
        if (note.startBeats < from - kEps || note.startBeats >= to - kEps)
            continue;
        note.startBeats -= from;
        out.push_back (note);
    }
    return out;
}

// One window of a whole-region input: the same type, tempo and caps, with the notes, pedal, chords,
// bars and fill spans that fall in bars [firstBar, firstBar + barCount), shifted to start at 0.
PlayerMetricsInput sliceInput (const PlayerMetricsInput& whole, int firstBar, int barCount, double barBeats)
{
    const double from = firstBar * barBeats;
    const double to = (firstBar + barCount) * barBeats;

    PlayerMetricsInput out = whole;
    out.notes = sliceNotes (whole.notes, from, to);
    out.cc64.clear();
    for (auto control : whole.cc64) {
        if (control.beat < from - kEps || control.beat >= to - kEps)
            continue;
        control.beat -= from;
        out.cc64.push_back (control);
    }

    out.chords.clear();
    for (auto chord : whole.chords) {
        if (chord.endBeats <= from + kEps || chord.startBeats >= to - kEps)
            continue;
        chord.startBeats = juce::jmax (chord.startBeats, from) - from;
        chord.endBeats = juce::jmin (chord.endBeats, to) - from;
        out.chords.push_back (chord);
    }

    out.fillSpans.clear();
    for (auto span : whole.fillSpans) {
        if (span.bar < firstBar || span.bar >= firstBar + barCount)
            continue;
        span.bar -= firstBar;
        out.fillSpans.push_back (span);
    }

    out.bars.clear();
    for (int bar = firstBar; bar < firstBar + barCount && bar < static_cast<int> (whole.bars.size()); ++bar)
        out.bars.push_back (whole.bars[static_cast<std::size_t> (bar)]);

    out.regionLengthBeats = to - from;
    return out;
}

// Window values of one run, keyed by metric name.
using WindowValues = std::map<juce::String, std::vector<double>>;

// Renders one run and fills its window values. Returns false with error set when a region fails.
bool runOne (te::Engine& engine, const juce::String& type, const juce::String& style, const juce::String& companion,
             int persona, int seed, double bpm, WindowValues& values, juce::String& error)
{
    auto edit = makeRunEdit (engine, seed, bpm, error);
    if (edit == nullptr)
        return false;

    const bool drummer = type == "drummer";
    std::vector<MetricNote> drumNotes;
    std::vector<MetricFillSpan> drumFills;

    if (! drummer) {
        // The Drummer goes first so the bass, keys or synth region follows it (follow track "auto").
        auto* drumClip = insertPlayer (*edit, 0, "drummer", companion, 0, seed, error);
        if (drumClip == nullptr)
            return false;

        const auto drumEvents = PlayerController::generatedEventsFor (*drumClip);
        drumNotes = metricNotesFromPlayerEvents (drumEvents);
        for (auto& note : drumNotes)
            note.piece = metricPieceForPitch (note.pitch);
        drumFills = fillSpansOf (drumEvents, 4.0);
    }

    const int trackIndex = drummer ? 0 : 1;
    auto* clip = insertPlayer (*edit, trackIndex, type, style, persona, seed, error);
    if (clip == nullptr)
        return false;

    const auto events = PlayerController::generatedEventsFor (*clip);
    const auto context = PlayerController::contextFor (*clip);

    PlayerMetricsInput whole;
    whole.type = metricPlayerTypeFor (type == "synth" ? juce::String ("keys") : type);
    whole.notes = metricNotesFromPlayerEvents (events);
    whole.cc64 = metricCc64FromPlayerEvents (events);
    applyBandContextToMetrics (whole, context);

    // Synth regions are scored with the keys rules and keys windows.
    const double barBeats = whole.bars.empty() ? 4.0 : whole.bars.front().numerator * 4.0 / whole.bars.front().denominator;
    whole.fillSpansProvided = true;
    if (drummer) {
        for (auto& note : whole.notes)
            note.piece = metricPieceForPitch (note.pitch);
        whole.fillSpans = fillSpansOf (events, barBeats);
    } else {
        // Bass, keys and synth read the Drummer's fill spans for fill clear hits.
        whole.fillSpans = drumFills;
    }

    const int windowBars = drummer ? 2 : 4;
    const bool withDrums = ! drummer;

    for (int first = 0; first < kRunBars; first += windowBars) {
        const auto input = sliceInput (whole, first, windowBars, barBeats);
        const auto windowDrums = sliceNotes (drumNotes, first * barBeats, (first + windowBars) * barBeats);

        auto metrics = computePlayerMetrics (input, withDrums ? &windowDrums : nullptr);

        if (! drummer) {
            BandMetricsInput band;
            band.bars = input.bars;
            band.bpm = input.bpm;
            band.fillSpans = input.fillSpans;
            if (type == "bass")
                band.bassNotes = input.notes;
            else
                band.keysNotes = input.notes;
            computeBandMetrics (band, metrics);
        }

        for (const auto& [name, value] : entriesOf (metrics))
            if (value)
                values[name].push_back (*value);
    }

    return true;
}

//==============================================================================
// Scoring and JSON

juce::var bandVar (const PlayerMetricBand& band)
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("p10", band.p10);
    object->setProperty ("p15", band.p15);
    object->setProperty ("p85", band.p85);
    object->setProperty ("p90", band.p90);
    object->setProperty ("source", band.source);
    object->setProperty ("informative", band.informative);
    return juce::var (object);
}

juce::var intArray (const std::vector<int>& values)
{
    juce::Array<juce::var> out;
    for (int value : values)
        out.add (value);
    return juce::var (out);
}

juce::String padded (const juce::String& text, int width)
{
    return text.paddedRight (' ', width);
}

juce::String numberText (double value, int decimals)
{
    return juce::String (value, decimals);
}

} // namespace

//==============================================================================
PlayerBands PlayerBands::load (const juce::File& file, juce::String& error)
{
    if (! file.existsAsFile()) {
        error = "missing " + file.getFullPathName();
        return {};
    }

    const auto text = file.loadFileAsString();
    const auto parsed = juce::JSON::parse (text);
    if (parsed.isVoid()) {
        error = "not JSON: " + file.getFullPathName();
        return {};
    }

    return fromVar (parsed, error);
}

PlayerBands PlayerBands::fromVar (const juce::var& root, juce::String& error)
{
    PlayerBands bands;

    const auto styleFamilies = propertyOf (root, "styleFamilies");
    const auto families = propertyOf (root, "families");
    if (! styleFamilies.isObject() || ! families.isObject()) {
        error = "styleFamilies or families is missing";
        return bands;
    }

    if (auto* types = styleFamilies.getDynamicObject()) {
        for (const auto& type : types->getProperties()) {
            if (auto* styles = type.value.getDynamicObject()) {
                for (const auto& style : styles->getProperties())
                    bands.styleFamilies[type.name.toString()][style.name.toString()] = style.value.toString();
            }
        }
    }

    if (auto* familyObjects = families.getDynamicObject()) {
        for (const auto& family : familyObjects->getProperties()) {
            auto* metrics = family.value.getDynamicObject();
            if (metrics == nullptr)
                continue;

            for (const auto& metric : metrics->getProperties()) {
                const auto& body = metric.value;
                PlayerMetricBand band;
                band.p10 = numberOf (propertyOf (body, "p10"), 0.0);
                band.p15 = numberOf (propertyOf (body, "p15"), 0.0);
                band.p85 = numberOf (propertyOf (body, "p85"), 0.0);
                band.p90 = numberOf (propertyOf (body, "p90"), 0.0);
                band.informative = static_cast<bool> (propertyOf (body, "informative"));
                band.source = propertyOf (body, "source").toString();
                bands.families[family.name.toString()][metric.name.toString()] = band;
            }
        }
    }

    bands.loaded = true;
    error.clear();
    return bands;
}

bool PlayerBands::isLoaded() const noexcept
{
    return loaded;
}

juce::String PlayerBands::familyFor (const juce::String& type, const juce::String& styleId) const
{
    const auto byType = styleFamilies.find (type);
    if (byType == styleFamilies.end())
        return {};

    const auto byStyle = byType->second.find (styleId);
    return byStyle == byType->second.end() ? juce::String() : byStyle->second;
}

std::optional<PlayerMetricBand> PlayerBands::bandFor (const juce::String& family, const juce::String& metric) const
{
    const auto byFamily = families.find (family);
    if (byFamily == families.end())
        return std::nullopt;

    // A fallback band gates the metric. An informative corpus band is used only when no fallback
    // band exists for the same metric.
    std::optional<PlayerMetricBand> informativeOnly;
    for (const auto& key : { metric, metric + ".corpus" }) {
        const auto found = byFamily->second.find (key);
        if (found == byFamily->second.end())
            continue;
        if (! found->second.informative)
            return found->second;
        if (! informativeOnly)
            informativeOnly = found->second;
    }

    return informativeOnly;
}

std::optional<PlayerMetricScore> scorePlayerMetric (const std::vector<double>& values, const PlayerMetricBand& band)
{
    if (values.empty())
        return std::nullopt;

    PlayerMetricScore score;
    score.median = medianOf (values);

    int inside = 0;
    for (double value : values)
        if (value >= band.p15 - kEps && value <= band.p85 + kEps)
            ++inside;
    score.inBandShare = static_cast<double> (inside) / static_cast<double> (values.size());

    const bool isIn = score.median >= band.p15 - kEps && score.median <= band.p85 + kEps;
    const bool isEdge = score.median >= band.p10 - kEps && score.median <= band.p90 + kEps;
    const juce::String base = isIn ? "in" : (isEdge ? "edge" : "out");
    score.status = band.informative ? "info-" + base : base;
    return score;
}

juce::File defaultPlayerBandsFile()
{
    const juce::String relative = "resources/players/bands.json";
    const juce::File starts[] = {
        juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory(),
        juce::File::getCurrentWorkingDirectory(),
    };

    for (auto dir : starts) {
        for (int depth = 0; depth < 12 && dir.isDirectory(); ++depth) {
            const auto candidate = dir.getChildFile (relative);
            if (candidate.existsAsFile())
                return candidate;
            dir = dir.getParentDirectory();
        }
    }

    return {};
}

//==============================================================================
PlayerMetricsReport runPlayerMetricsReport (te::Engine& engine, const PlayerMetricsOptions& options)
{
    PlayerMetricsReport report;
    const auto started = juce::Time::getMillisecondCounterHiRes();

    juce::String loadError;
    const auto bands = PlayerBands::load (options.bandsFile, loadError);
    if (! bands.isLoaded()) {
        report.error = "could not read the bands file: " + loadError;
        return report;
    }

    const auto typeFilter = options.typeFilter.trim().toLowerCase();
    const auto styleFilter = options.styleFilter.trim();

    if (typeFilter.isNotEmpty() && ! std::any_of (kPlayerTypes.begin(), kPlayerTypes.end(),
                                                  [&typeFilter] (const char* type) { return typeFilter == type; })) {
        report.usageError = true;
        report.error = "unknown --type " + options.typeFilter + " (drummer, bass, keys or synth)";
        return report;
    }

    int matchedStyles = 0;

    juce::Array<juce::var> runs;
    int unbandedStyles = 0;
    int inCount = 0;
    int edgeCount = 0;
    int outCount = 0;
    int infoCount = 0;
    int nobandCount = 0;

    const auto names = metricOrder();

    for (const auto* type : kPlayerTypes) {
        if (typeFilter.isNotEmpty() && typeFilter != type)
            continue;

        const auto drummerStyles = visibleStyles ("drummer");
        for (const auto& style : visibleStyles (type)) {
            if (styleFilter.isNotEmpty() && style != styleFilter)
                continue;
            ++matchedStyles;

            const bool drummer = juce::String (type) == "drummer";
            const auto family = bands.familyFor (type, style);
            const auto companion = drummer ? juce::String() : companionDrummerStyle (bands, family, drummerStyles);
            const auto tempi = tempiFor (type, style);
            const int firstPersona = drummer ? 0 : -1;
            const int lastPersona = drummer ? kLastDrummerPersona : -1;

            WindowValues values;
            std::vector<int> personas;
            for (int persona = firstPersona; persona <= lastPersona; ++persona) {
                personas.push_back (persona);
                for (int seed : kSeeds) {
                    for (int bpm : tempi) {
                        juce::String error;
                        if (! runOne (engine, type, style, companion, persona, seed, bpm, values, error)) {
                            report.error = "run " + juce::String (type) + " " + style + " failed: " + error;
                            return report;
                        }
                    }
                }
            }

            auto* run = new juce::DynamicObject();
            run->setProperty ("type", juce::String (type));
            run->setProperty ("styleId", style);
            run->setProperty ("family", family.isEmpty() ? juce::var() : juce::var (family));
            run->setProperty ("status", family.isEmpty() ? "unbanded" : "banded");
            run->setProperty ("tempos", intArray ({ tempi[0], tempi[1], tempi[2] }));
            run->setProperty ("seeds", intArray ({ kSeeds[0], kSeeds[1], kSeeds[2] }));
            run->setProperty ("personas", drummer ? intArray (personas) : juce::var (juce::Array<juce::var>()));

            auto* metrics = new juce::DynamicObject();
            if (family.isEmpty()) {
                ++unbandedStyles;
            } else {
                for (const auto& name : names) {
                    const auto found = values.find (name);
                    if (found == values.end() || found->second.empty())
                        continue;

                    auto* row = new juce::DynamicObject();
                    const auto band = bands.bandFor (family, name);
                    if (band) {
                        const auto score = scorePlayerMetric (found->second, *band);
                        row->setProperty ("median", score->median);
                        row->setProperty ("inBandShare", score->inBandShare);
                        row->setProperty ("status", score->status);
                        row->setProperty ("band", bandVar (*band));

                        if (score->status == "in") ++inCount;
                        else if (score->status == "edge") ++edgeCount;
                        else if (score->status == "out") ++outCount;
                        else ++infoCount;
                    } else {
                        row->setProperty ("median", medianOf (found->second));
                        row->setProperty ("inBandShare", juce::var());
                        row->setProperty ("status", "noband");
                        row->setProperty ("band", juce::var());
                        ++nobandCount;
                    }

                    metrics->setProperty (juce::Identifier (name), juce::var (row));
                }
            }
            run->setProperty ("metrics", juce::var (metrics));
            runs.add (juce::var (run));
        }
    }

    if (matchedStyles == 0) {
        report.usageError = true;
        report.error = "no style matches --style " + options.styleFilter + " and --type " + options.typeFilter;
        return report;
    }

    auto* summary = new juce::DynamicObject();
    summary->setProperty ("styles", runs.size());
    summary->setProperty ("in", inCount);
    summary->setProperty ("edge", edgeCount);
    summary->setProperty ("out", outCount);
    summary->setProperty ("info", infoCount);
    summary->setProperty ("noband", nobandCount);
    summary->setProperty ("unbanded", unbandedStyles);

    auto* root = new juce::DynamicObject();
    root->setProperty ("version", 1);
    root->setProperty ("commit", options.commit);
    root->setProperty ("generatedAt", juce::Time::getCurrentTime().toISO8601 (true));
    root->setProperty ("gate", "report-only");
    root->setProperty ("runs", juce::var (runs));
    root->setProperty ("summary", juce::var (summary));
    report.json = juce::var (root);

    // The table: one row per style and metric, an unbanded style gets one row.
    juce::StringArray lines;
    lines.add ("Player metrics (report only), commit " + options.commit);
    lines.add (padded ("style", 16) + padded ("type", 8) + padded ("family", 13) + padded ("metric", 24)
               + padded ("median", 11) + padded ("p15", 10) + padded ("p85", 10) + padded ("inBand", 9) + "status");

    for (const auto& runVar : runs) {
        const auto style = propertyOf (runVar, "styleId").toString();
        const auto type = propertyOf (runVar, "type").toString();
        const auto family = propertyOf (runVar, "family").toString();
        const auto* metrics = propertyOf (runVar, "metrics").getDynamicObject();

        if (metrics == nullptr || metrics->getProperties().size() == 0) {
            lines.add (padded (style, 16) + padded (type, 8) + padded (family.isEmpty() ? "-" : family, 13)
                       + padded ("-", 24) + padded ("-", 11) + padded ("-", 10) + padded ("-", 10)
                       + padded ("-", 9) + propertyOf (runVar, "status").toString());
            continue;
        }

        const auto rows = propertyOf (runVar, "metrics");
        for (const auto& name : names) {
            const auto entry = propertyOf (rows, name);
            if (entry.isVoid())
                continue;

            const auto band = propertyOf (entry, "band");
            const auto share = propertyOf (entry, "inBandShare");
            lines.add (padded (style, 16) + padded (type, 8) + padded (family, 13) + padded (name, 24)
                       + padded (numberText (static_cast<double> (propertyOf (entry, "median")), 3), 11)
                       + padded (band.isVoid() ? "-" : numberText (numberOf (propertyOf (band, "p15"), 0.0), 3), 10)
                       + padded (band.isVoid() ? "-" : numberText (numberOf (propertyOf (band, "p85"), 0.0), 3), 10)
                       + padded (share.isVoid() ? "-" : numberText (static_cast<double> (share), 2), 9)
                       + propertyOf (entry, "status").toString());
        }
    }

    report.seconds = (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0;
    lines.add ("");
    lines.add ("Summary: " + juce::String (runs.size()) + " styles, " + juce::String (inCount) + " in, "
               + juce::String (edgeCount) + " edge, " + juce::String (outCount) + " out, "
               + juce::String (infoCount) + " info, " + juce::String (nobandCount) + " noband, "
               + juce::String (unbandedStyles) + " unbanded");
    lines.add ("Run time: " + numberText (report.seconds, 1) + " s");

    report.text = lines.joinIntoString ("\n");
    report.ok = true;
    return report;
}

} // namespace kantus
