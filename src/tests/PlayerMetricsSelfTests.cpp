#include "tests/PlayerMetricsSelfTests.h"

#include "engine/BandContext.h"
#include "engine/DrummerGenerator.h"
#include "engine/PlayerMetrics.h"
#include "engine/PlayerMetricsReport.h"

#include <juce_core/juce_core.h>

#include <cmath>
#include <memory>
#include <optional>
#include <vector>

namespace kantus::tests {

namespace {

using Piece = MetricPiece;

MetricNote hit (double beat, int pitch, int velocity, Piece piece, double length = 0.25)
{
    MetricNote note;
    note.startBeats = beat;
    note.lengthBeats = length;
    note.pitch = pitch;
    note.velocity = velocity;
    note.piece = piece;
    return note;
}

MetricNote kick (double beat, int velocity = 100)
{
    return hit (beat, 36, velocity, Piece::kick);
}

MetricNote snare (double beat, int velocity = 100)
{
    return hit (beat, 38, velocity, Piece::snare);
}

MetricNote hat (double beat, int velocity = 90)
{
    return hit (beat, 42, velocity, Piece::hat);
}

MetricNote tom (double beat, int velocity = 100)
{
    return hit (beat, 45, velocity, Piece::tom);
}

MetricNote crash (double beat, int velocity = 110)
{
    return hit (beat, 49, velocity, Piece::crash);
}

MetricNote pitched (double beat, int pitch, int velocity = 100)
{
    return hit (beat, pitch, velocity, Piece::none, 0.5);
}

PlayerMetricsInput inputOf (MetricPlayerType type, double regionBeats)
{
    PlayerMetricsInput input;
    input.type = type;
    input.bpm = 120.0;              // 500 ms per beat
    input.regionLengthBeats = regionBeats;
    return input;
}

MetricChord chord (double start, double end, int rootPc, std::vector<int> intervals, int bassPc = -1)
{
    MetricChord span;
    span.startBeats = start;
    span.endBeats = end;
    span.rootPc = rootPc;
    span.bassPc = bassPc;
    span.intervals = std::move (intervals);
    return span;
}

MetricChord noChordSpan (double start, double end)
{
    MetricChord span;
    span.startBeats = start;
    span.endBeats = end;
    span.noChord = true;
    span.intervals.clear();
    return span;
}

juce::String describe (const std::optional<double>& value)
{
    return value ? juce::String (*value, 4) : juce::String ("absent");
}

void expectNear (const CheckFn& check, const juce::String& what, const std::optional<double>& got,
                 double want, double tolerance)
{
    const bool ok = got.has_value() && std::abs (*got - want) <= tolerance;
    check (ok ? what : what + " failed: got " + describe (got) + ", want " + juce::String (want, 4), ok);
}

void expectAbsent (const CheckFn& check, const juce::String& what, bool isAbsent, const juce::String& got)
{
    check (isAbsent ? what : what + " failed: got " + got + ", want absent (null, not 0)", isAbsent);
}

juce::var vget (const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty (juce::Identifier (name));
    return {};
}

/** The self-test suite runs without opening an audio device. */
class ReportHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** Borrows the running application engine, or builds a headless one for the report. */
class ReportEngine
{
public:
    ReportEngine()
    {
        auto engines = te::Engine::getEngines();

        if (! engines.isEmpty()) {
            borrowed = engines.getFirst();
        } else {
            engine = std::make_unique<te::Engine>(juce::String("KantusPlayerMetricsSelfTest"), nullptr,
                                                  std::make_unique<ReportHeadlessBehaviour>());
        }
    }

    te::Engine& get()
    {
        return borrowed != nullptr ? *borrowed : *engine;
    }

private:
    te::Engine* borrowed = nullptr;
    std::unique_ptr<te::Engine> engine;
};

juce::var runEntry (const juce::var& runs, const juce::String& type, const juce::String& styleId)
{
    if (! runs.isArray())
        return {};

    for (const auto& run : *runs.getArray())
        if (vget (run, "type").toString() == type && vget (run, "styleId").toString() == styleId)
            return run;

    return {};
}

void expectStatus (const CheckFn& check, const juce::String& what, const std::optional<PlayerMetricScore>& score,
                   const juce::String& want)
{
    const bool ok = score.has_value() && score->status == want;
    check (ok ? what : what + " failed: got " + (score ? score->status : juce::String ("skipped"))
                           + ", want " + want,
           ok);
}

void runPlayerMetricsReportChecks (const CheckFn& check)
{
    PlayerMetricBand band;
    band.p10 = 1.0;
    band.p15 = 2.0;
    band.p85 = 8.0;
    band.p90 = 9.0;
    band.source = "test";

    expectStatus (check, "PlayerMetrics report scorer: median 5 inside [p15 2, p85 8] is in",
                  scorePlayerMetric ({ 5.0 }, band), "in");
    expectStatus (check, "PlayerMetrics report scorer: median 1.5 between p10 1 and p15 2 is edge",
                  scorePlayerMetric ({ 1.5 }, band), "edge");
    expectStatus (check, "PlayerMetrics report scorer: median 0.5 below p10 1 is out",
                  scorePlayerMetric ({ 0.5 }, band), "out");

    auto informative = band;
    informative.informative = true;
    expectStatus (check, "PlayerMetrics report scorer: informative band with median 5 is info-in, never a failure",
                  scorePlayerMetric ({ 5.0 }, informative), "info-in");

    {
        const auto skipped = scorePlayerMetric ({}, band);
        check (! skipped.has_value()
                   ? "PlayerMetrics report scorer: a metric with no window values is skipped, not scored as 0"
                   : "PlayerMetrics report scorer: a metric with no window values is skipped, not scored as 0 failed",
               ! skipped.has_value());
    }

    {
        juce::String error;
        const auto gate = PlayerBands::fromVar (juce::JSON::parse (
            R"({"version":1,"styleFamilies":{"drummer":{"demo":"demo"}},)"
            R"("families":{"demo":{)"
            R"("pedalLiftClarity":{"p10":0.8929,"p15":0.9,"p85":1,"p90":1,"n":0,"source":"fallback"},)"
            R"("pedalLiftClarity.corpus":{"informative":true,"p10":0,"p15":0,"p85":0.3333,"p90":0.4,"n":16029,"source":"POP909"}}}})"),
            error);
        const auto chosen = gate.bandFor ("demo", "pedalLiftClarity");
        const bool ok = error.isEmpty() && chosen.has_value() && ! chosen->informative && chosen->source == "fallback";
        check (ok ? "PlayerMetrics report gate: the fallback band wins over an informative corpus band"
                  : "PlayerMetrics report gate: the fallback band wins over an informative corpus band failed",
               ok);
        expectStatus (check, "PlayerMetrics report gate: median 0.95 is judged by the fallback band (in)",
                      chosen ? scorePlayerMetric ({ 0.95 }, *chosen) : std::nullopt, "in");
    }

    juce::String loadError;
    const auto bands = PlayerBands::load (defaultPlayerBandsFile(), loadError);
    check (bands.isLoaded() && bands.familyFor ("drummer", "pop") == "pop"
               ? "PlayerMetrics report family: drummer pop resolves through styleFamilies to family pop"
               : "PlayerMetrics report family: drummer pop resolves through styleFamilies to family pop failed (" + loadError + ")",
           bands.isLoaded() && bands.familyFor ("drummer", "pop") == "pop");
    check (bands.isLoaded() && bands.familyFor ("drummer", "nosuchstyle").isEmpty()
               ? "PlayerMetrics report family: an unknown drummer style id is unbanded (no family)"
               : "PlayerMetrics report family: an unknown drummer style id is unbanded (no family) failed",
           bands.isLoaded() && bands.familyFor ("drummer", "nosuchstyle").isEmpty());

    ReportEngine engineHolder;
    PlayerMetricsOptions options;
    options.styleFilter = "pop";
    options.typeFilter = "drummer";
    options.bandsFile = defaultPlayerBandsFile();
    const auto report = runPlayerMetricsReport (engineHolder.get(), options);

    const auto pop = runEntry (vget (report.json, "runs"), "drummer", "pop");
    const auto popMetrics = vget (pop, "metrics");
    for (const char* name : { "microtimingSdMs", "ghostDensityPer2Bars", "fillRate" }) {
        const bool ok = ! vget (popMetrics, name).isVoid() && ! vget (vget (popMetrics, name), "median").isVoid();
        check (ok ? juce::String ("PlayerMetrics report end to end: pop drummer has a non-null ") + name
                  : juce::String ("PlayerMetrics report end to end: pop drummer has a non-null ") + name + " failed",
               ok);
    }
    {
        const auto speed = vget (vget (popMetrics, "physicalSpeedViolations"), "median");
        const bool ok = ! speed.isVoid() && static_cast<double> (speed) == 0.0;
        check (ok ? "PlayerMetrics report end to end: pop drummer has physicalSpeedViolations of 0"
                  : "PlayerMetrics report end to end: pop drummer has physicalSpeedViolations of 0 failed",
               ok);
    }

    {
        const auto again = runPlayerMetricsReport (engineHolder.get(), options);
        juce::var first = report.json;
        juce::var second = again.json;
        if (auto* object = first.getDynamicObject()) object->setProperty ("generatedAt", juce::String());
        if (auto* object = second.getDynamicObject()) object->setProperty ("generatedAt", juce::String());
        const bool ok = first.isObject() && juce::JSON::toString (first) == juce::JSON::toString (second);
        check (ok ? "PlayerMetrics report determinism: two runs give byte-identical JSON apart from generatedAt"
                  : "PlayerMetrics report determinism: two runs give byte-identical JSON apart from generatedAt failed",
               ok);
    }

    {
        // The card rounds 0.85 and 1.15 of the declared 170 BPM half up: 144.5 is 145 and 195.5 is 196.
        PlayerMetricsOptions tempoOptions;
        tempoOptions.styleFilter = "drumandbass";
        tempoOptions.typeFilter = "drummer";
        tempoOptions.bandsFile = defaultPlayerBandsFile();
        const auto tempoReport = runPlayerMetricsReport (engineHolder.get(), tempoOptions);
        const auto tempos = vget (runEntry (vget (tempoReport.json, "runs"), "drummer", "drumandbass"), "tempos");
        const bool ok = tempos.isArray() && tempos.size() == 3 && static_cast<int> (tempos[0]) == 145
                        && static_cast<int> (tempos[1]) == 170 && static_cast<int> (tempos[2]) == 196;
        check (ok ? "PlayerMetrics report tempos: drum and bass runs at 145, 170 and 196 BPM (0.85x, x, 1.15x of 170)"
                  : "PlayerMetrics report tempos: drum and bass runs at 145, 170 and 196 BPM (0.85x, x, 1.15x of 170) failed",
               ok);
    }

    {
        const auto summary = vget (report.json, "summary");
        const auto runs = vget (report.json, "runs");
        int metricRows = 0;
        if (runs.isArray())
            for (const auto& run : *runs.getArray())
                if (auto* metrics = vget (run, "metrics").getDynamicObject())
                    metricRows += metrics->getProperties().size();

        const int styleCount = runs.isArray() ? runs.size() : -1;
        const int counted = static_cast<int> (vget (summary, "in")) + static_cast<int> (vget (summary, "edge"))
                            + static_cast<int> (vget (summary, "out")) + static_cast<int> (vget (summary, "info"))
                            + static_cast<int> (vget (summary, "noband"));
        const bool ok = styleCount > 0 && static_cast<int> (vget (summary, "styles")) == styleCount
                        && counted == metricRows && metricRows > 0;
        check (ok ? "PlayerMetrics report summary: style and metric rows add up to the summary counts"
                  : "PlayerMetrics report summary: style and metric rows add up to the summary counts failed",
               ok);
    }
}

} // namespace

void runPlayerMetricsSelfTests (const CheckFn& check)
{
    // 1. microtimingSdMs
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        for (int k = 0; k < 8; ++k)
            input.notes.push_back (kick (k * 2.0));
        expectNear (check, "PlayerMetrics microtimingSdMs quantised notes give 0 ms",
                    playerMetrics::microtimingSdMs (input), 0.0, 1.0e-9);
    }
    {
        // Kicks on bar starts (4/4) with +5 ms and -5 ms alternating in the same slot.
        auto input = inputOf (MetricPlayerType::drummer, 40.0);
        for (int k = 1; k <= 8; ++k)
            input.notes.push_back (kick (4.0 * k + ((k % 2) == 0 ? 0.01 : -0.01)));
        expectNear (check, "PlayerMetrics microtimingSdMs alternating +5 and -5 ms in one slot gives 5.0",
                    playerMetrics::microtimingSdMs (input), 5.0, 1.0e-6);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        for (int k = 0; k < 7; ++k)
            input.notes.push_back (kick (k * 2.0 + 0.01));
        expectAbsent (check, "PlayerMetrics microtimingSdMs with 7 notes (below 8) is absent",
                      !playerMetrics::microtimingSdMs (input).has_value(), describe (playerMetrics::microtimingSdMs (input)));
    }

    // 2. swingRatio8 and swingRatio16
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        for (int b = 0; b < 16; ++b) {
            input.notes.push_back (hat (b));
            input.notes.push_back (hat (b + 2.0 / 3.0));
        }
        expectNear (check, "PlayerMetrics swingRatio8 swung eighths at 2/3 give 0.667",
                    playerMetrics::swingRatio8 (input), 2.0 / 3.0, 1.0e-3);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        for (int b = 0; b < 16; ++b)
            for (int s = 0; s < 4; ++s)
                input.notes.push_back (hat (b + 0.25 * s));
        expectNear (check, "PlayerMetrics swingRatio8 straight sixteenths give 0.5",
                    playerMetrics::swingRatio8 (input), 0.5, 1.0e-3);
        expectNear (check, "PlayerMetrics swingRatio16 straight sixteenths give 0.5",
                    playerMetrics::swingRatio16 (input), 0.5, 1.0e-3);
    }

    // 3. polskaRatios (3/4) and aksakRatio (2+2+3 and 3+2+2 style groups)
    {
        auto input = inputOf (MetricPlayerType::drummer, 15.0);
        input.bars.assign (5, MetricBar { 3, 4, {} });
        for (int k = 0; k < 4; ++k) {
            input.notes.push_back (kick (3.0 * k));
            input.notes.push_back (kick (3.0 * k + 0.9));
            input.notes.push_back (kick (3.0 * k + 2.1));
        }
        input.notes.push_back (kick (12.0));
        const auto ratios = playerMetrics::polskaRatios (input);
        const bool ok = ratios.has_value()
                        && std::abs ((*ratios)[0] - 0.3) < 1.0e-6
                        && std::abs ((*ratios)[1] - 0.4) < 1.0e-6
                        && std::abs ((*ratios)[2] - 0.3) < 1.0e-6;
        check (ok ? "PlayerMetrics polskaRatios onsets at 0, 0.9, 2.1 in 3/4 give 0.3, 0.4, 0.3"
                  : "PlayerMetrics polskaRatios onsets at 0, 0.9, 2.1 in 3/4 give 0.3, 0.4, 0.3 failed",
               ok);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        for (int k = 0; k < 4; ++k) input.notes.push_back (kick (4.0 * k));
        expectAbsent (check, "PlayerMetrics polskaRatios in 4/4 is absent",
                      !playerMetrics::polskaRatios (input).has_value(), "present");
    }
    {
        // 7/8 bars with groups 2+2+3. Straight: the 3-group lasts 1.5 beats, the 2-groups 1.0.
        auto input = inputOf (MetricPlayerType::drummer, 7.0);
        input.bars.assign (2, MetricBar { 7, 8, { 2, 2, 3 } });
        for (double beat : { 0.0, 1.0, 2.0, 3.5, 4.5, 5.5, 7.0 })
            input.notes.push_back (kick (beat));
        expectNear (check, "PlayerMetrics aksakRatio straight 2+2+3 groups give 1.5",
                    playerMetrics::aksakRatio (input), 1.5, 1.0e-6);

        // Stretched: each bar's 3-group ends late, so the 3-group is longer than 1.5 times the 2-group.
        auto stretched = inputOf (MetricPlayerType::drummer, 7.0);
        stretched.bars = input.bars;
        for (double beat : { 0.0, 1.0, 2.0, 3.75, 4.75, 5.75, 7.25 })
            stretched.notes.push_back (kick (beat));
        const auto ratio = playerMetrics::aksakRatio (stretched);
        check (ratio.has_value() && *ratio > 1.5
                   ? "PlayerMetrics aksakRatio with a stretched 3-group is above 1.5"
                   : "PlayerMetrics aksakRatio with a stretched 3-group is above 1.5 failed, got " + describe (ratio),
               ratio.has_value() && *ratio > 1.5);
    }

    // 4. Ghost and accent velocities, ghost density
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        input.notes.push_back (snare (0.0, 90));
        input.notes.push_back (snare (2.0, 90));
        input.notes.push_back (snare (0.5, 30));
        input.notes.push_back (snare (1.5, 30));
        expectNear (check, "PlayerMetrics ghostVelocityGap accents 90 and ghosts 30 give 60",
                    playerMetrics::ghostVelocityGap (input), 60.0, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        input.notes.push_back (snare (0.0, 90));
        input.notes.push_back (snare (2.0, 90));
        input.notes.push_back (snare (0.5, 30));
        expectAbsent (check, "PlayerMetrics ghostVelocityGap with one ghost is absent",
                      !playerMetrics::ghostVelocityGap (input).has_value(), describe (playerMetrics::ghostVelocityGap (input)));
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        for (double beat : { 1.0, 5.0, 9.0, 13.0 }) input.notes.push_back (snare (beat, 30));
        input.notes.push_back (snare (2.0, 100));
        expectNear (check, "PlayerMetrics ghostDensityPer2Bars 4 ghosts over 4 bars give 2.0",
                    playerMetrics::ghostDensityPer2Bars (input), 2.0, 1.0e-9);
    }

    // 5. fillRate and plainLandingRate
    {
        auto input = inputOf (MetricPlayerType::drummer, 32.0);
        input.fillSpansProvided = true;
        input.fillSpans = { { 3, 0.0, 1.0 }, { 6, 0.0, 1.0 } };
        input.notes.push_back (crash (16.0));
        expectNear (check, "PlayerMetrics fillRate two fill spans in 8 bars give 0.25",
                    playerMetrics::fillRate (input), 0.25, 1.0e-9);
        expectNear (check, "PlayerMetrics plainLandingRate one of two landings without a crash gives 0.5",
                    playerMetrics::plainLandingRate (input), 0.5, 1.0e-9);
    }
    {
        // Corpus rule: two toms in the last 2 beats of bar 2 make bar 2 a fill bar.
        auto input = inputOf (MetricPlayerType::drummer, 32.0);
        input.notes.push_back (tom (10.0));
        input.notes.push_back (tom (10.5));
        expectNear (check, "PlayerMetrics fillRate corpus rule (two toms in the last 2 beats) gives 0.125",
                    playerMetrics::fillRate (input), 0.125, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 16.0);
        input.notes.push_back (kick (0.0));
        expectAbsent (check, "PlayerMetrics plainLandingRate with no landings is absent",
                      !playerMetrics::plainLandingRate (input).has_value(), describe (playerMetrics::plainLandingRate (input)));
    }

    // 6. physicalSpeedViolations
    {
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        input.notes.push_back (snare (0.0));
        input.notes.push_back (tom (0.01));          // 5 ms
        input.notes.push_back (snare (0.02));        // 10 ms: three hand hits inside 10 ms
        expectNear (check, "PlayerMetrics physicalSpeedViolations three hand hits inside 10 ms give 1",
                    playerMetrics::physicalSpeedViolations (input), 1.0, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        input.notes.push_back (snare (0.0));
        input.notes.push_back (snare (0.04));        // 20 ms apart
        input.notes.push_back (snare (0.08));
        expectNear (check, "PlayerMetrics physicalSpeedViolations hits 20 ms apart give 0",
                    playerMetrics::physicalSpeedViolations (input), 0.0, 1.0e-9);
    }
    {
        // Fifteen hand hits, 60 ms apart: one 1.0 s window holds 15, above the 14.5 cap.
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        for (int i = 0; i < 15; ++i) input.notes.push_back (snare (0.12 * i));
        expectNear (check, "PlayerMetrics physicalSpeedViolations 15 hand hits in 1 s give 1",
                    playerMetrics::physicalSpeedViolations (input), 1.0, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        for (int i = 0; i < 14; ++i) input.notes.push_back (snare (0.12 * i));
        expectNear (check, "PlayerMetrics physicalSpeedViolations 14 hand hits in 1 s give 0",
                    playerMetrics::physicalSpeedViolations (input), 0.0, 1.0e-9);
    }
    {
        // Hat pedal (44) is not a hand hit, so fifteen pedal hits are valid.
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        for (int i = 0; i < 15; ++i) input.notes.push_back (hit (0.12 * i, 44, 90, Piece::hat));
        expectNear (check, "PlayerMetrics physicalSpeedViolations hat pedal hits are not hand hits",
                    playerMetrics::physicalSpeedViolations (input), 0.0, 1.0e-9);
    }
    {
        // Seven kicks, 100 ms apart: above the single-foot cap of 6.5 per second.
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        for (int i = 0; i < 7; ++i) input.notes.push_back (kick (0.2 * i));
        expectNear (check, "PlayerMetrics physicalSpeedViolations 7 kicks in 1 s give 1",
                    playerMetrics::physicalSpeedViolations (input), 1.0, 1.0e-9);
        input.caps.doubleKickStyle = true;
        expectNear (check, "PlayerMetrics physicalSpeedViolations 7 kicks in double-kick style give 0",
                    playerMetrics::physicalSpeedViolations (input), 0.0, 1.0e-9);
    }

    // 7. groupAccentRatio
    {
        auto input = inputOf (MetricPlayerType::drummer, 3.5);
        input.bars = { MetricBar { 7, 8, { 2, 2, 3 } } };
        for (double beat : { 0.0, 1.0, 2.0 }) input.notes.push_back (snare (beat, 120));
        for (double beat : { 0.5, 1.5, 2.5, 3.0 }) input.notes.push_back (snare (beat, 80));
        expectNear (check, "PlayerMetrics groupAccentRatio group starts 120 over other eighths 80 give 1.5",
                    playerMetrics::groupAccentRatio (input), 1.5, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        input.notes.push_back (snare (0.0, 120));
        input.notes.push_back (snare (0.5, 80));
        expectAbsent (check, "PlayerMetrics groupAccentRatio in 4/4 (no groups) is absent",
                      !playerMetrics::groupAccentRatio (input).has_value(), describe (playerMetrics::groupAccentRatio (input)));
    }

    // 8. Bass: downbeatRootShare, chordToneShare, approachShare
    {
        auto input = inputOf (MetricPlayerType::bass, 16.0);
        input.chords = { chord (0.0, 16.0, 0, { 0, 4, 7 }) };
        input.notes = { pitched (0.0, 36), pitched (4.0, 36), pitched (8.0, 43), pitched (12.0, 36),
                        pitched (1.0, 43) };
        expectNear (check, "PlayerMetrics downbeatRootShare three of four downbeats on the root give 0.75",
                    playerMetrics::downbeatRootShare (input), 0.75, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::bass, 4.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }, 7) };     // C/G
        input.notes = { pitched (0.0, 43) };
        expectNear (check, "PlayerMetrics downbeatRootShare anchors on the slash bass (C/G on G)",
                    playerMetrics::downbeatRootShare (input), 1.0, 1.0e-9);
    }
    {
        // A bass note 0.05 beats before bar 2 belongs to the downbeat it anticipates (G), not to the C
        // chord that is still sounding at the note start.
        auto input = inputOf (MetricPlayerType::bass, 8.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }), chord (4.0, 8.0, 7, { 0, 4, 7 }) };
        input.notes = { pitched (0.0, 36), pitched (3.95, 43) };
        expectNear (check, "PlayerMetrics downbeatRootShare takes the chord of the bar an anticipating note lands on (1.0)",
                    playerMetrics::downbeatRootShare (input), 1.0, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::bass, 16.0);
        input.chords = { noChordSpan (0.0, 16.0) };
        input.notes = { pitched (0.0, 36), pitched (4.0, 40) };
        expectAbsent (check, "PlayerMetrics downbeatRootShare over N.C. only is absent",
                      !playerMetrics::downbeatRootShare (input).has_value(), describe (playerMetrics::downbeatRootShare (input)));
    }
    {
        auto input = inputOf (MetricPlayerType::bass, 4.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }) };
        input.notes = { pitched (0.0, 36), pitched (1.0, 38), pitched (2.0, 40), pitched (3.0, 43) };
        expectNear (check, "PlayerMetrics chordToneShare three of four notes in C major give 0.75",
                    playerMetrics::chordToneShare (input), 0.75, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::bass, 4.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }, 2) };     // C/D: the slash bass counts as a chord tone
        input.notes = { pitched (0.0, 38), pitched (1.0, 36) };
        expectNear (check, "PlayerMetrics chordToneShare counts the slash bass as a chord tone",
                    playerMetrics::chordToneShare (input), 1.0, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::bass, 4.0);
        input.chords = { noChordSpan (0.0, 2.0), chord (2.0, 4.0, 0, { 0, 4, 7 }) };
        input.notes = { pitched (0.0, 37), pitched (1.0, 38), pitched (2.0, 40), pitched (3.0, 41) };
        expectNear (check, "PlayerMetrics chordToneShare excludes N.C. notes",
                    playerMetrics::chordToneShare (input), 0.5, 1.0e-9);
    }
    {
        // Notes: C (tone), B (approach to C), C, G (tone), F# (approach to G), G. Two of six approach.
        auto input = inputOf (MetricPlayerType::bass, 4.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }) };
        input.notes = { pitched (0.0, 36), pitched (0.5, 35), pitched (1.0, 36),
                        pitched (2.0, 43), pitched (2.5, 42), pitched (3.0, 43) };
        expectNear (check, "PlayerMetrics approachShare two of six notes approach a chord tone give 0.333",
                    playerMetrics::approachShare (input), 1.0 / 3.0, 1.0e-3);
    }

    // 9. Kick lock (bass with drums)
    {
        auto input = inputOf (MetricPlayerType::bass, 4.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }) };
        input.notes = { pitched (0.0, 36), pitched (1.0, 36), pitched (2.0, 36), pitched (3.0, 36) };
        std::vector<MetricNote> drums = { kick (0.02), kick (1.0), kick (1.96), kick (3.0), kick (1.5) };
        expectNear (check, "PlayerMetrics kickLockMeanMs bass onsets 10, 0, 20, 0 ms from the kick give 7.5",
                    playerMetrics::kickLockMeanMs (input, drums), 7.5, 1.0e-6);
        expectNear (check, "PlayerMetrics kickLockJaccard four pairs over 4 bass and 5 kick onsets give 0.8",
                    playerMetrics::kickLockJaccard (input, drums), 0.8, 1.0e-6);
        expectAbsent (check, "PlayerMetrics kickLockMeanMs without drum notes is absent",
                      !playerMetrics::kickLockMeanMs (input, {}).has_value(), "present");
    }

    // 10. Keys: voiceLeadingStep, lowIntervalViolations, pedalLiftClarity
    {
        auto input = inputOf (MetricPlayerType::keys, 2.0);
        input.chords = { chord (0.0, 1.0, 0, { 0, 4, 7 }), chord (1.0, 2.0, 5, { 0, 4, 7 }) };
        input.notes = { pitched (0.0, 48), pitched (0.0, 52), pitched (0.0, 55),
                        pitched (1.0, 53), pitched (1.0, 57), pitched (1.0, 60) };
        expectNear (check, "PlayerMetrics voiceLeadingStep C to F with 1, 2, 5 semitone steps gives 8/3",
                    playerMetrics::voiceLeadingStep (input), 8.0 / 3.0, 1.0e-6);
    }
    {
        auto input = inputOf (MetricPlayerType::keys, 1.0);
        input.notes = { pitched (0.0, 48), pitched (0.0, 52) };
        expectAbsent (check, "PlayerMetrics voiceLeadingStep with one chord is absent",
                      !playerMetrics::voiceLeadingStep (input).has_value(), describe (playerMetrics::voiceLeadingStep (input)));
    }
    {
        // Chord at beat 0: 40, 44, 47, 60. Pairs below 52: (40,44) and (44,47) are not 7, 12, 19 or 24.
        auto input = inputOf (MetricPlayerType::keys, 1.0);
        input.notes = { pitched (0.0, 40), pitched (0.0, 44), pitched (0.0, 47), pitched (0.0, 60) };
        expectNear (check, "PlayerMetrics lowIntervalViolations counts two bad pairs below MIDI 52",
                    playerMetrics::lowIntervalViolations (input), 2.0, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::keys, 2.0);
        input.notes = { pitched (0.0, 40), pitched (1.0, 44) };
        expectAbsent (check, "PlayerMetrics lowIntervalViolations with no chord groups is absent",
                      !playerMetrics::lowIntervalViolations (input).has_value(), describe (playerMetrics::lowIntervalViolations (input)));
    }
    {
        // Changes at beat 4 and beat 8. A lift 30 ms after the first, 60 ms after the second.
        auto input = inputOf (MetricPlayerType::keys, 12.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }), chord (4.0, 8.0, 5, { 0, 4, 7 }),
                         chord (8.0, 12.0, 7, { 0, 4, 7 }) };
        input.cc64 = { { 0.0, 127 }, { 4.06, 0 }, { 8.12, 0 } };
        expectNear (check, "PlayerMetrics pedalLiftClarity lifts 30 ms and 60 ms from two changes give 0.5",
                    playerMetrics::pedalLiftClarity (input), 0.5, 1.0e-9);
    }
    {
        auto input = inputOf (MetricPlayerType::keys, 8.0);
        input.chords = { chord (0.0, 4.0, 0, { 0, 4, 7 }), chord (4.0, 8.0, 5, { 0, 4, 7 }) };
        expectAbsent (check, "PlayerMetrics pedalLiftClarity without CC64 is absent",
                      !playerMetrics::pedalLiftClarity (input).has_value(), describe (playerMetrics::pedalLiftClarity (input)));
    }

    // 11. Band: fillClearHits and lowEndViolations
    {
        BandMetricsInput band;
        band.bassNotes = { pitched (12.0, 36), pitched (14.0, 36) };
        band.keysNotes = { pitched (12.5, 60), pitched (13.5, 60) };
        band.fillSpans = { { 3, 0.0, 1.0 } };             // bar 3 starts at beat 12
        expectNear (check, "PlayerMetrics fillClearHits bass and keys starts inside the fill count 2",
                    playerMetrics::fillClearHits (band), 2.0, 1.0e-9);
        band.fillSpans.clear();
        expectAbsent (check, "PlayerMetrics fillClearHits without fill spans is absent",
                      !playerMetrics::fillClearHits (band).has_value(), describe (playerMetrics::fillClearHits (band)));
    }
    {
        BandMetricsInput band;
        band.keysNotes = { pitched (0.0, 40), pitched (1.0, 44), pitched (2.0, 60) };
        band.hasBassPlayer = true;
        expectNear (check, "PlayerMetrics lowEndViolations two keys notes below 52 with a bass give 2",
                    playerMetrics::lowEndViolations (band), 2.0, 1.0e-9);
        band.hasBassPlayer = false;
        expectAbsent (check, "PlayerMetrics lowEndViolations without a bass player is absent",
                      !playerMetrics::lowEndViolations (band).has_value(), describe (playerMetrics::lowEndViolations (band)));
        band.hasBassPlayer = true;
        band.unisonRiffStyle = true;
        expectAbsent (check, "PlayerMetrics lowEndViolations for unison riff styles is absent",
                      !playerMetrics::lowEndViolations (band).has_value(), describe (playerMetrics::lowEndViolations (band)));
    }

    // 12. Player type gating: a drummer region has no chord metrics, a bass region no drum metrics
    {
        auto input = inputOf (MetricPlayerType::drummer, 4.0);
        input.notes = { kick (0.0), snare (1.0), kick (2.0), snare (3.0) };
        const auto result = computePlayerMetrics (input);
        expectAbsent (check, "PlayerMetrics drummer region has no downbeatRootShare",
                      !result.downbeatRootShare.has_value(), describe (result.downbeatRootShare));
        expectAbsent (check, "PlayerMetrics drummer region has no chordToneShare",
                      !result.chordToneShare.has_value(), describe (result.chordToneShare));
    }
    {
        auto input = inputOf (MetricPlayerType::bass, 4.0);
        input.notes = { pitched (0.0, 36), pitched (1.0, 36) };
        const auto result = computePlayerMetrics (input);
        expectAbsent (check, "PlayerMetrics bass region has no ghostVelocityGap",
                      !result.ghostVelocityGap.has_value(), describe (result.ghostVelocityGap));
        expectAbsent (check, "PlayerMetrics bass region has no fillRate",
                      !result.fillRate.has_value(), describe (result.fillRate));
    }

    // 13. toVar: absent metrics are JSON null and arcMetrics is an empty object
    {
        PlayerMetrics metrics;
        metrics.microtimingSdMs = 5.0;
        const auto value = metrics.toVar();
        const auto swing = vget (value, "swingRatio8");
        const auto micro = vget (value, "microtimingSdMs");
        check (swing.isVoid() ? "PlayerMetrics toVar writes JSON null for an absent swingRatio8"
                              : "PlayerMetrics toVar writes JSON null for an absent swingRatio8 failed",
               swing.isVoid());
        check (static_cast<double> (micro) == 5.0 ? "PlayerMetrics toVar writes a present microtimingSdMs"
                                                  : "PlayerMetrics toVar writes a present microtimingSdMs failed",
               static_cast<double> (micro) == 5.0);
        const auto arc = vget (value, "arcMetrics");
        check (arc.isObject() ? "PlayerMetrics toVar writes an empty arcMetrics object"
                              : "PlayerMetrics toVar writes an empty arcMetrics object failed",
               arc.isObject() && arc.getDynamicObject()->getProperties().size() == 0);
    }

    // 14. Adapters
    {
        check (metricPieceForPitch (36) == Piece::kick && metricPieceForPitch (38) == Piece::snare
                   && metricPieceForPitch (44) == Piece::hat && metricPieceForPitch (51) == Piece::ride
                   && metricPieceForPitch (49) == Piece::crash && metricPieceForPitch (45) == Piece::tom
                   && metricPieceForPitch (60) == Piece::perc
                   ? "PlayerMetrics piece classes map from GM pitch"
                   : "PlayerMetrics piece classes map from GM pitch failed",
               metricPieceForPitch (36) == Piece::kick && metricPieceForPitch (38) == Piece::snare
                   && metricPieceForPitch (44) == Piece::hat && metricPieceForPitch (51) == Piece::ride
                   && metricPieceForPitch (49) == Piece::crash && metricPieceForPitch (45) == Piece::tom
                   && metricPieceForPitch (60) == Piece::perc);
    }
    {
        std::vector<DrumNote> drumNotes;
        DrumNote real;
        real.pitch = 38;
        real.startBeats = 1.0;
        real.velocity = 90;
        drumNotes.push_back (real);
        DrumNote pedal;
        pedal.pitch = 4;
        pedal.articulation = "cc4";
        pedal.velocity = 40;
        drumNotes.push_back (pedal);
        const auto notes = metricNotesFromDrumNotes (drumNotes);
        check (notes.size() == 1 && notes[0].piece == Piece::snare
                   ? "PlayerMetrics drum adapter skips CC4 hi-hat pedal messages"
                   : "PlayerMetrics drum adapter skips CC4 hi-hat pedal messages failed",
               notes.size() == 1 && notes[0].piece == Piece::snare);
    }
    {
        std::vector<PlayerEvent> events;
        PlayerEvent noteEvent;
        noteEvent.kind = PlayerEvent::Kind::note;
        noteEvent.pitch = 60;
        noteEvent.startBeats = 1.0;
        events.push_back (noteEvent);
        PlayerEvent pedalEvent;
        pedalEvent.kind = PlayerEvent::Kind::controller;
        pedalEvent.pitch = 64;
        pedalEvent.startBeats = 2.0;
        pedalEvent.value = 0;
        events.push_back (pedalEvent);
        const auto notes = metricNotesFromPlayerEvents (events);
        const auto pedal = metricCc64FromPlayerEvents (events);
        check (notes.size() == 1 && pedal.size() == 1 && pedal[0].beat == 2.0
                   ? "PlayerMetrics player event adapter splits notes and CC64"
                   : "PlayerMetrics player event adapter splits notes and CC64 failed",
               notes.size() == 1 && pedal.size() == 1 && pedal[0].beat == 2.0);
    }
    {
        BandContext context;
        context.pocket.beatsPerBar = 7;
        context.pocket.beatUnit = 0.5;
        context.pocket.bpm = 100.0;
        context.pocket.groupStarts = { { 0.0, 1.0, 2.0 } };
        context.regionLengthBeats = 3.5;
        PlayerMetricsInput input = inputOf (MetricPlayerType::drummer, 3.5);
        applyBandContextToMetrics (input, context);
        const bool ok = input.bpm == 100.0 && input.bars.size() >= 1 && input.bars[0].numerator == 7
                        && input.bars[0].denominator == 8 && input.bars[0].groupEighths == std::vector<int> { 2, 2, 3 };
        check (ok ? "PlayerMetrics BandContext adapter reads tempo and the 7/8 groups 2+2+3"
                  : "PlayerMetrics BandContext adapter reads tempo and the 7/8 groups 2+2+3 failed",
               ok);
    }
    runPlayerMetricsReportChecks (check);
}

} // namespace kantus::tests
