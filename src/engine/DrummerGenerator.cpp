#include "engine/DrummerGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace kantus {

namespace {

// ---------------------------------------------------------------------------
// Deterministic draws. Hash based, so a note's residual never depends on how
// many notes were generated before it, and there is no global random state.
// ---------------------------------------------------------------------------

std::uint32_t mix32 (std::uint32_t value) noexcept
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

std::uint32_t combine (std::uint32_t a, std::uint32_t b) noexcept
{
    return mix32 (a ^ mix32 (b + 0x9e3779b9U));
}

double unitDraw (std::uint32_t seed, std::uint32_t a, std::uint32_t b, std::uint32_t c) noexcept
{
    const auto value = combine (combine (seed, a), combine (b, c));
    return static_cast<double> (value) / 4294967296.0;
}

/** Triangular residual on (-1, 1): mean 0, standard deviation about 0.408. */
double triangularDraw (std::uint32_t seed, std::uint32_t a, std::uint32_t b) noexcept
{
    return unitDraw (seed, a, b, 0x51ed2701U) + unitDraw (seed, a, b, 0x2545f491U) - 1.0;
}

// ---------------------------------------------------------------------------
// Kit notes and small numeric helpers.
// ---------------------------------------------------------------------------

constexpr int kGeneralMidiKick = 36;
constexpr int kGeneralMidiSnare = 38;
constexpr int kGeneralMidiClap = 39;
constexpr int kGeneralMidiTomLow = 45;
constexpr int kGeneralMidiTomMid = 47;
constexpr int kGeneralMidiTomHigh = 50;
constexpr int kDrumChannel = 10;
constexpr int kControllerPitch = 4;

double clamp01 (double value) noexcept
{
    return juce::jlimit (0.0, 1.0, value);
}

bool sameGrid (double a, double b) noexcept
{
    return std::abs (a - b) < 1e-6;
}

bool containsPosition (const std::vector<double>& positions, double value) noexcept
{
    for (double position : positions)
        if (sameGrid (position, value))
            return true;

    return false;
}

bool isOffbeatEighth (double positionInBar) noexcept
{
    const double index = positionInBar * 2.0;
    const auto rounded = std::llround (index);

    return std::abs (index - static_cast<double> (rounded)) < 1e-6
           && (rounded % 2) != 0;
}

/** Intensity is effort, never track volume. It moves velocity and ornament density. */
int intensityShift (double intensity, double amount) noexcept
{
    return juce::roundToInt ((intensity - 0.5) * 30.0 * amount);
}

// ---------------------------------------------------------------------------
// Style vocabulary. Every timing figure is in beats of the written bar.
// ---------------------------------------------------------------------------

struct StyleProfile
{
    juce::String id;

    std::vector<double> kick;
    std::vector<double> kickVariation;
    std::vector<double> snare;
    std::vector<double> snareComp;
    std::vector<double> ghostSlots;
    std::vector<double> hatAccents;

    int hatSubdivision = 2;            // hits per beat, 1 quarter, 2 eighths, 4 sixteenths
    bool ridePattern = false;
    bool clapBackbeat = false;
    bool offbeatHatsOnly = false;
    bool allowSixteenthHats = true;

    int kickVelocity = 110;
    int snareVelocity = 104;
    int hatAccentVelocity = 86;
    int hatNormalVelocity = 68;
    int rideAccentVelocity = 84;
    int rideNormalVelocity = 66;
    int clapVelocity = 104;

    double accentGap = 32.0;           // accent to ghost gap at Dynamics 1
    double ghostBase = 0.4;            // ghost probability before Ghost Amount
    double compChance = 0.0;

    double snareHumanizeMs = 7.5;
    double hatHumanizeMs = 4.5;
    double kickHumanizeMs = 6.0;
    double cymbalHumanizeMs = 4.0;

    double feelScale = 1.0;
    double snareFeelRatio = -1.0;      // positive feel pushes the snare early
    double hatFeelRatio = 0.55;        // and drags the hats the other way
    double velocityCorrelation = 0.6;

    double openHatChance = 0.25;
};

StyleProfile makeRock()
{
    StyleProfile s;
    s.id = "rock";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = { 0.5, 1.5, 2.5, 3.5 };
    s.hatAccents = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVelocity = 110;
    s.snareVelocity = 104;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 68;
    s.accentGap = 32.0;
    s.ghostBase = 0.40;
    s.openHatChance = 0.25;
    return s;
}

StyleProfile makePop()
{
    StyleProfile s;
    s.id = "pop";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.0 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = { 1.5, 2.5, 3.5 };
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };   // pop hats push the off-beats
    s.kickVelocity = 106;
    s.snareVelocity = 100;
    s.hatAccentVelocity = 88;
    s.hatNormalVelocity = 64;
    s.accentGap = 28.0;
    s.ghostBase = 0.35;
    s.openHatChance = 0.35;
    s.velocityCorrelation = 0.4;
    return s;
}

StyleProfile makeFunk()
{
    StyleProfile s;
    s.id = "funk";
    s.kick = { 0.0, 1.75, 2.5 };
    s.kickVariation = { 0.0, 0.75, 1.75, 3.25 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.25 };
    s.ghostSlots = { 0.5, 0.75, 1.5, 1.75, 2.75, 3.5, 3.75 };
    s.hatAccents = { 0.0, 1.5, 2.5, 3.0 };
    s.hatSubdivision = 4;
    s.kickVelocity = 108;
    s.snareVelocity = 100;
    s.hatAccentVelocity = 82;
    s.hatNormalVelocity = 58;
    s.accentGap = 38.0;
    s.ghostBase = 0.55;
    s.compChance = 0.5;
    s.openHatChance = 0.2;
    s.velocityCorrelation = 0.3;
    return s;
}

StyleProfile makeJazz()
{
    StyleProfile s;
    s.id = "jazz";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };   // feathered
    s.snareComp = { 1.6667, 2.6667, 3.6667 };
    s.ghostSlots = { 1.3333, 2.3333 };
    s.hatAccents = { 0.0, 2.0 };
    s.ridePattern = true;
    s.allowSixteenthHats = false;
    s.kickVelocity = 58;
    s.snareVelocity = 96;
    s.rideAccentVelocity = 82;
    s.rideNormalVelocity = 64;
    s.hatNormalVelocity = 66;
    s.accentGap = 26.0;
    s.ghostBase = 0.45;
    s.compChance = 0.5;
    s.feelScale = 1.1;
    s.hatFeelRatio = 0.9;
    s.velocityCorrelation = 0.9;
    s.openHatChance = 0.0;
    return s;
}

StyleProfile makeBallad()
{
    StyleProfile s;
    s.id = "ballad";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = { 1.5, 3.5 };
    s.hatAccents = { 0.0, 2.0 };
    s.hatSubdivision = 1;
    s.allowSixteenthHats = false;
    s.kickVelocity = 96;
    s.snareVelocity = 92;
    s.hatAccentVelocity = 70;
    s.hatNormalVelocity = 58;
    s.accentGap = 30.0;
    s.ghostBase = 0.22;
    s.openHatChance = 0.30;
    s.feelScale = 0.9;
    s.hatFeelRatio = 0.35;
    s.velocityCorrelation = 0.5;
    return s;
}

StyleProfile makePunk()
{
    StyleProfile s;
    s.id = "punk";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVariation = { 0.0, 2.0, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = { 3.5 };
    s.hatAccents = { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 };
    s.allowSixteenthHats = false;
    s.kickVelocity = 114;
    s.snareVelocity = 112;
    s.hatAccentVelocity = 92;
    s.hatNormalVelocity = 84;
    s.accentGap = 30.0;
    s.ghostBase = 0.12;
    s.openHatChance = 0.05;
    s.feelScale = 0.5;
    s.hatFeelRatio = 0.25;
    s.velocityCorrelation = 0.2;
    return s;
}

StyleProfile makeElectronic()
{
    StyleProfile s;
    s.id = "electronic";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVariation = { 0.0, 1.0, 2.0, 3.0, 3.5 };
    s.clapBackbeat = true;
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.offbeatHatsOnly = true;
    s.allowSixteenthHats = false;
    s.kickVelocity = 116;
    s.clapVelocity = 104;
    s.hatAccentVelocity = 88;
    s.hatNormalVelocity = 72;
    s.accentGap = 36.0;
    s.ghostBase = 0.10;
    s.openHatChance = 0.5;
    s.feelScale = 0.2;
    s.hatFeelRatio = 0.15;
    s.velocityCorrelation = 0.0;
    return s;
}

StyleProfile styleProfileFor (const juce::String& styleName)
{
    const auto id = styleName.trim().toLowerCase();

    if (id == "pop")        return makePop();
    if (id == "funk")       return makeFunk();
    if (id == "jazz")       return makeJazz();
    if (id == "ballad")     return makeBallad();
    if (id == "punk")       return makePunk();
    if (id == "electronic") return makeElectronic();
    return makeRock();
}

// ---------------------------------------------------------------------------
// Events before timing, velocity clamping and materialisation.
// ---------------------------------------------------------------------------

struct RawHit
{
    int pitch = kGeneralMidiKick;
    double beat = 0.0;          // output beats, absolute in the region
    double length = 0.25;
    int velocity = 100;
    int velocityBand = 1;       // 0 accent, 1 normal, 2 ghost
    double feelRatio = 1.0;
    double humanizeMs = 6.0;
    bool swingable = true;
    juce::String articulation;
};

struct FillSpan
{
    double start = 0.0;
    double length = 0.0;
    bool heavy = false;
    bool phraseEnd = true;
};

void appendControllerHit (std::vector<RawHit>& hits, double beat, int value)
{
    RawHit hit;
    hit.pitch = kControllerPitch;
    hit.beat = beat;
    hit.length = 0.0;
    hit.velocity = value;
    hit.velocityBand = 1;
    hit.articulation = "cc4";
    hit.feelRatio = 0.0;
    hit.humanizeMs = 0.0;
    hit.swingable = false;
    hits.push_back (hit);
}

double timeScaleFor (const DrummerRequest& request) noexcept
{
    // Half time wins when both flags are set.
    if (request.halfTime)   return 2.0;
    if (request.doubleTime) return 0.5;
    return 1.0;
}

int hatSubdivisionFor (const StyleProfile& style, double complexity) noexcept
{
    int subdivision = style.hatSubdivision;

    if (style.allowSixteenthHats && complexity > 0.62)
        subdivision = std::max (subdivision, 4);

    if (subdivision == 1 && complexity > 0.7)
        subdivision = 2;

    return subdivision;
}

int gapUnits (const StyleProfile& style, double dynamics) noexcept
{
    return juce::roundToInt (style.accentGap * (0.55 + 0.45 * clamp01 (dynamics)));
}

// ---------------------------------------------------------------------------
// Skeleton.
// ---------------------------------------------------------------------------

void appendSkeleton (std::vector<RawHit>& hits,
                     const DrummerRequest& request,
                     const StyleProfile& style)
{
    const double barLength = static_cast<double> (request.beatsPerBar);
    const double scale = timeScaleFor (request);
    const double outputBarLength = barLength * scale;
    const double totalBeats = static_cast<double> (request.bars) * barLength;
    const int grooveBars = std::max (1, static_cast<int> (std::ceil (totalBeats / outputBarLength)));
    const bool fourFour = request.beatsPerBar == 4;
    const int subdivision = hatSubdivisionFor (style, request.complexity);
    const double hatStep = 1.0 / static_cast<double> (subdivision);
    const int snareAccent = style.snareVelocity + intensityShift (request.intensity, 1.0);
    const int ghostVelocity = std::max (1, snareAccent - gapUnits (style, request.dynamics));
    const double ghostChance = clamp01 (style.ghostBase * request.ghostAmount
                                        * (0.55 + 0.9 * request.complexity)
                                        * (0.8 + 0.4 * request.intensity));

    auto addHit = [&hits, scale] (int pitch, double grooveBeat, double grooveLength,
                                  int velocity, int band, juce::String articulation,
                                  double feelRatio, double humanizeMs, bool swingable = true)
    {
        RawHit hit;
        hit.pitch = pitch;
        hit.beat = grooveBeat * scale;
        hit.length = grooveLength * scale;
        hit.velocity = velocity;
        hit.velocityBand = band;
        hit.articulation = std::move (articulation);
        hit.feelRatio = feelRatio;
        hit.humanizeMs = humanizeMs;
        hit.swingable = swingable;
        hits.push_back (std::move (hit));
    };

    appendControllerHit (hits, 0.0, 0);

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        const double barStart = static_cast<double> (bar) * barLength;
        const bool variationBar = (bar % 2) == 1;
        const auto barIndex = static_cast<std::uint32_t> (bar);

        // Kick: two-bar variation, with a generic fallback for meters other than 4/4.
        std::vector<double> kicks = variationBar ? style.kickVariation : style.kick;

        if (kicks.empty())
            kicks = style.kick;

        if (!fourFour)
        {
            kicks.clear();
            kicks.push_back (0.0);

            if (barLength >= 3.0)
                kicks.push_back (std::floor (barLength * 0.5));
        }

        for (double position : kicks)
        {
            if (position >= barLength - 1e-9)
                continue;

            const bool accent = sameGrid (position, 0.0);
            const int velocity = style.kickVelocity + intensityShift (request.intensity, accent ? 1.0 : 0.75)
                                 - (accent ? 0 : 6);

            addHit (kGeneralMidiKick, barStart + position, 0.25, velocity, accent ? 0 : 1,
                    accent ? "accent" : "normal", -0.2, style.kickHumanizeMs);
        }

        // Four-bar variation: a seeded late pickup on the last bar of the phrase.
        if ((bar % 4) == 3 && request.complexity > 0.35)
        {
            const double lift = unitDraw (request.seed, barIndex, 0x4b1dU, 0x77U);

            if (lift < 0.35 + 0.5 * request.complexity)
                addHit (kGeneralMidiKick, barStart + barLength - 0.25, 0.2,
                        style.kickVelocity + intensityShift (request.intensity, 0.6) - 10,
                        1, "normal", -0.2, style.kickHumanizeMs);
        }

        // Snare backbeat. Other meters place the backbeat on 1 and the last beat.
        std::vector<double> backbeats = style.snare;

        if (!fourFour)
        {
            backbeats.clear();

            if (barLength >= 3.0)
                backbeats.push_back (1.0);

            if (barLength >= 2.0)
                backbeats.push_back (barLength - 1.0);
        }

        for (double position : backbeats)
        {
            if (position >= barLength - 1e-9)
                continue;

            addHit (kGeneralMidiSnare, barStart + position, 0.25, snareAccent, 0,
                    "accent", style.snareFeelRatio, style.snareHumanizeMs);
        }

        // Comping accents, used by jazz and funk.
        for (double position : style.snareComp)
        {
            if (position >= barLength - 1e-9)
                continue;

            const double chance = style.compChance * (0.35 + 0.9 * request.complexity)
                                  * (0.4 + 0.6 * request.intensity);

            if (unitDraw (request.seed, barIndex,
                          static_cast<std::uint32_t> (std::llround (position * 1000.0)), 0x2c1aU) < chance)
                addHit (kGeneralMidiSnare, barStart + position, 0.22, snareAccent - 4, 0,
                        "accent", style.snareFeelRatio, style.snareHumanizeMs);
        }

        // Ghost layer. Ghost Amount sets how often it appears, never how loud the accent is.
        for (double position : style.ghostSlots)
        {
            if (position >= barLength - 1e-9)
                continue;

            const double chance = ghostChance * (isOffbeatEighth (position) ? 1.0 : 0.7);

            if (unitDraw (request.seed, barIndex,
                          static_cast<std::uint32_t> (std::llround (position * 1000.0)), 0x6b0bU) < chance)
                addHit (kGeneralMidiSnare, barStart + position, 0.16, ghostVelocity, 2,
                        "ghost", style.snareFeelRatio * 0.7, style.snareHumanizeMs);
        }

        // Jazz ride pattern with the hi-hat foot on 2 and 4.
        if (style.ridePattern && fourFour)
        {
            const double ridePattern[] = { 0.0, 1.0, 2.0, 2.0 + 2.0 / 3.0, 3.0 };

            for (double position : ridePattern)
            {
                const bool accent = sameGrid (position, 0.0) || sameGrid (position, 2.0)
                                    || sameGrid (position, 3.0);

                addHit (request.rideNote, barStart + position, 0.3,
                        (accent ? style.rideAccentVelocity : style.rideNormalVelocity)
                            + intensityShift (request.intensity, accent ? 0.9 : 0.6),
                        accent ? 0 : 1, accent ? "accent" : "ride", style.hatFeelRatio,
                        style.cymbalHumanizeMs);
            }

            for (double position : { 1.0, 3.0 })
                addHit (request.pedalHatNote, barStart + position, 0.15,
                        style.hatNormalVelocity + 4, 1, "pedal", style.hatFeelRatio * 0.4,
                        style.hatHumanizeMs);
        }
        else
        {
            for (double position = 0.0; position < barLength - 1e-9; position += hatStep)
            {
                if (style.offbeatHatsOnly && !isOffbeatEighth (position))
                    continue;

                const bool accent = containsPosition (style.hatAccents, position);
                const bool lastStep = position + hatStep >= barLength - 1e-9;
                const bool openCandidate = style.offbeatHatsOnly ? isOffbeatEighth (position) : lastStep;
                const double openChance = style.openHatChance * (0.35 + 0.9 * request.intensity);
                const bool open = openCandidate
                                  && unitDraw (request.seed, barIndex,
                                               static_cast<std::uint32_t> (std::llround (position * 1000.0)),
                                               0x0be7U) < openChance;

                const int velocity = (accent ? style.hatAccentVelocity : style.hatNormalVelocity)
                                     + intensityShift (request.intensity, accent ? 0.8 : 0.6);

                addHit (open ? request.openHatNote : request.closedHatNote, barStart + position,
                        open ? 0.75 : 0.12, velocity, accent ? 0 : 1,
                        open ? "open" : (accent ? "accent" : "closed"),
                        style.hatFeelRatio, style.hatHumanizeMs);

                // CC4 openness: open the hats with the note and close them after it.
                if (open)
                {
                    appendControllerHit (hits, (barStart + position) * scale, 110);
                    appendControllerHit (hits, (barStart + position + 0.75) * scale, 4);
                }
            }
        }

        // Electronic backbeat is a clap.
        if (style.clapBackbeat)
        {
            const std::vector<double> claps = fourFour ? std::vector<double> { 1.0, 3.0 } : backbeats;

            for (double position : claps)
                addHit (kGeneralMidiClap, barStart + position, 0.25,
                        style.clapVelocity + intensityShift (request.intensity, 0.9), 0,
                        "clap", style.snareFeelRatio, style.snareHumanizeMs);
        }
    }
}

// ---------------------------------------------------------------------------
// Fills.
// ---------------------------------------------------------------------------

double fillStepFor (double fills, double fillComplexity) noexcept
{
    if (fills <= 0.33) return 0.5;
    if (fills <= 0.66) return 0.25;
    return fillComplexity >= 0.6 ? 0.125 : 0.25;
}

std::vector<FillSpan> fillSpansFor (const DrummerRequest& request)
{
    std::vector<FillSpan> spans;

    if (request.fills <= 0.0)
        return spans;

    const double barLength = static_cast<double> (request.beatsPerBar);
    const double step = fillStepFor (request.fills, request.fillComplexity);
    const double endFillBeats = 1.0 + 1.5 * request.fills;
    const double midFactor = request.fills > 0.66 ? 0.5 : 0.4;
    const bool heavy = request.fills > 0.66;
    const int phraseBars = 4;

    auto addSpan = [&spans, barLength, step, heavy] (int bar, double length, bool phraseEnd)
    {
        const double snapped = std::max (step, std::floor (length / step + 1e-6) * step);
        const double safeLength = std::min (snapped, barLength - step * 0.5);

        if (safeLength <= 0.0 || bar < 0)
            return;

        FillSpan span;
        span.start = static_cast<double> (bar + 1) * barLength - safeLength;
        span.length = safeLength;
        span.heavy = heavy;
        span.phraseEnd = phraseEnd;
        spans.push_back (span);
    };

    for (int phraseStart = 0; phraseStart < request.bars; phraseStart += phraseBars)
    {
        const int lastBar = std::min (phraseStart + phraseBars - 1, request.bars - 1);
        addSpan (lastBar, endFillBeats, true);

        // Mid-phrase pickup, shorter and lighter than the phrase-end fill.
        if (request.fills > 0.33 && lastBar - phraseStart >= 3)
            addSpan (phraseStart + 1, endFillBeats * midFactor, false);
    }

    return spans;
}

void eraseHitsInsideFills (std::vector<RawHit>& hits, const std::vector<FillSpan>& spans)
{
    if (spans.empty())
        return;

    hits.erase (std::remove_if (hits.begin(), hits.end(), [&spans] (const RawHit& hit)
    {
        for (const auto& span : spans)
        {
            if (hit.beat >= span.start - 1e-9 && hit.beat < span.start + span.length - 1e-9)
            {
                // The downbeat kick the fill starts on survives.
                if (hit.pitch == kGeneralMidiKick && std::abs (hit.beat - span.start) < 1e-6)
                    return false;

                return true;
            }
        }

        return false;
    }), hits.end());
}

void appendFillNotes (std::vector<RawHit>& hits,
                      const DrummerRequest& request,
                      const StyleProfile& style,
                      const FillSpan& span)
{
    const double step = fillStepFor (request.fills, request.fillComplexity);
    const int count = std::max (1, static_cast<int> (std::floor (span.length / step + 1e-6)));
    const int baseVelocity = style.snareVelocity + intensityShift (request.intensity, 1.0);

    // The hi-hat foot closes as the fill starts.
    RawHit pedal;
    pedal.pitch = request.pedalHatNote;
    pedal.beat = span.start;
    pedal.length = 0.1;
    pedal.velocity = style.hatNormalVelocity;
    pedal.velocityBand = 1;
    pedal.articulation = "pedal";
    pedal.feelRatio = style.hatFeelRatio * 0.4;
    pedal.humanizeMs = style.hatHumanizeMs;
    pedal.swingable = false;
    hits.push_back (pedal);

    for (int i = 0; i < count; ++i)
    {
        const double progress = count > 1 ? static_cast<double> (i) / static_cast<double> (count - 1) : 1.0;

        int pitch = kGeneralMidiSnare;
        juce::String articulation = "fill.snare";

        if (progress > 0.5 && request.fillComplexity > 0.35)
        {
            pitch = progress < 0.82 ? kGeneralMidiTomHigh
                                    : (progress < 0.94 ? kGeneralMidiTomMid : kGeneralMidiTomLow);
            articulation = "fill.tom";
        }

        RawHit hit;
        hit.pitch = pitch;
        hit.beat = span.start + static_cast<double> (i) * step;
        hit.length = step * 0.85;
        hit.velocity = baseVelocity - 14 + juce::roundToInt (22.0 * progress);

        if (i == count - 1)
            hit.velocity += span.heavy ? 10 : 5;

        // Mid-phrase pickups stay lighter than the phrase-end fill.
        if (!span.phraseEnd)
            hit.velocity -= 6;

        hit.velocityBand = 0;
        hit.articulation = articulation;
        hit.feelRatio = -1.0;
        hit.humanizeMs = style.snareHumanizeMs;
        hit.swingable = false;
        hits.push_back (hit);
    }
}

// ---------------------------------------------------------------------------
// Timing and velocity passes.
// ---------------------------------------------------------------------------

void applyPerformanceTiming (std::vector<RawHit>& hits,
                             const DrummerRequest& request,
                             const StyleProfile& style)
{
    const double barLength = static_cast<double> (request.beatsPerBar) * timeScaleFor (request);
    const double grid = request.swingSixteenths ? 0.25 : 0.5;
    const double feelBeats = request.feel * style.feelScale * 12.0 * (request.bpm / 60000.0);

    for (std::size_t index = 0; index < hits.size(); ++index)
    {
        auto& hit = hits[index];

        // Swing delays off-beat subdivisions. Downbeats do not move.
        if (hit.swingable && request.swing > 0.0)
        {
            const double barStart = std::floor ((hit.beat + 1e-9) / barLength) * barLength;
            const double inBar = hit.beat - barStart;
            const double gridIndex = std::round (inBar / grid);

            if (std::abs (inBar - gridIndex * grid) < 1e-6
                && (std::llround (gridIndex) % 2) != 0)
                hit.beat += request.swing * grid / 3.0;
        }

        // Feel: systematic, piece aware, in opposite directions for snare and hats.
        hit.beat += feelBeats * hit.feelRatio;

        // Humanize: one seeded residual drives timing and velocity, so the two stay
        // correlated. The residual is triangular, never a uniform jitter.
        if (request.humanize > 0.0)
        {
            const auto noteIndex = static_cast<std::uint32_t> (index);
            const double residual = triangularDraw (request.seed, noteIndex, 0x9e37U);

            hit.beat += residual * hit.humanizeMs * request.humanize * (request.bpm / 60000.0);

            if (style.velocityCorrelation > 0.0)
                hit.velocity += juce::roundToInt (residual * 3.0 * request.humanize
                                                  * style.velocityCorrelation);
        }

        if (hit.beat < 0.0)
            hit.beat = 0.0;
    }
}

void enforceVelocityFamilies (std::vector<RawHit>& hits,
                              const DrummerRequest& request,
                              const StyleProfile& style)
{
    const int gap = gapUnits (style, request.dynamics);
    const int accent = style.snareVelocity + intensityShift (request.intensity, 1.0);
    const int ghostCeiling = accent - gap + 2;
    const int accentFloor = accent - gap + 8;

    for (auto& hit : hits)
    {
        if (hit.pitch != kGeneralMidiSnare)
            continue;

        if (hit.velocityBand == 2)
            hit.velocity = std::min (hit.velocity, ghostCeiling);
        else
            hit.velocity = std::max (hit.velocity, accentFloor);
    }
}

std::vector<DrumNote> materialise (std::vector<RawHit> hits, const DrummerRequest& request)
{
    const double totalBeats = static_cast<double> (request.bars) * request.beatsPerBar;

    std::vector<DrumNote> notes;
    notes.reserve (hits.size());

    for (const auto& hit : hits)
    {
        const bool crash = hit.articulation == "crash";

        if (hit.beat > totalBeats + 1e-6 && !crash)
            continue;

        DrumNote note;
        note.pitch = hit.pitch;
        note.startBeats = std::min (hit.beat, totalBeats + 1e-9);

        // The deliberate crash on the next downbeat sits exactly on the region end.
        if (crash && std::abs (hit.beat - totalBeats) < 0.25)
            note.startBeats = totalBeats;

        note.lengthBeats = hit.length <= 0.0 ? 0.0 : std::max (0.03125, hit.length);
        note.velocity = juce::jlimit (1, 127, hit.velocity);
        note.channel = kDrumChannel;
        note.muted = false;
        note.articulation = hit.articulation;
        notes.push_back (note);
    }

    std::stable_sort (notes.begin(), notes.end(), [] (const DrumNote& a, const DrumNote& b)
    {
        if (a.startBeats != b.startBeats)
            return a.startBeats < b.startBeats;

        if (a.pitch != b.pitch)
            return a.pitch < b.pitch;

        return a.articulation < b.articulation;
    });

    return notes;
}

DrummerRequest normalised (const DrummerRequest& input)
{
    DrummerRequest r = input;

    r.style = input.style.trim().toLowerCase();

    if (r.style.isEmpty())
        r.style = "rock";

    r.bars = juce::jlimit (1, 64, r.bars);
    r.beatsPerBar = juce::jlimit (1, 16, r.beatsPerBar);
    r.bpm = juce::jlimit (20.0, 400.0, r.bpm);
    r.complexity = clamp01 (r.complexity);
    r.intensity = clamp01 (r.intensity);
    r.ghostAmount = clamp01 (r.ghostAmount);
    r.dynamics = clamp01 (r.dynamics);
    r.feel = juce::jlimit (-1.0, 1.0, r.feel);
    r.humanize = clamp01 (r.humanize);
    r.swing = clamp01 (r.swing);
    r.fills = clamp01 (r.fills);
    r.fillComplexity = clamp01 (r.fillComplexity);

    auto clampNote = [] (int value, int fallback)
    {
        return (value >= 0 && value <= 127) ? value : fallback;
    };

    r.crashNote = clampNote (r.crashNote, 49);
    r.rideNote = clampNote (r.rideNote, 51);
    r.openHatNote = clampNote (r.openHatNote, 46);
    r.closedHatNote = clampNote (r.closedHatNote, 42);
    r.pedalHatNote = clampNote (r.pedalHatNote, 44);

    return r;
}

} // namespace

std::vector<DrumNote> DrummerGenerator::generate (const DrummerRequest& rawRequest)
{
    const auto request = normalised (rawRequest);
    const auto style = styleProfileFor (request.style);
    const auto spans = fillSpansFor (request);

    std::vector<RawHit> hits;
    hits.reserve (static_cast<std::size_t> (request.bars) * 24 + 16);

    appendSkeleton (hits, request, style);
    eraseHitsInsideFills (hits, spans);

    for (const auto& span : spans)
    {
        appendFillNotes (hits, request, style, span);

        if (span.heavy)
        {
            RawHit crash;
            crash.pitch = request.crashNote;
            crash.beat = span.start + span.length;
            crash.length = 1.0;
            crash.velocity = 118 + juce::roundToInt (6.0 * request.intensity);
            crash.velocityBand = 0;
            crash.articulation = "crash";
            crash.feelRatio = 0.0;
            crash.humanizeMs = style.cymbalHumanizeMs;
            crash.swingable = false;
            hits.push_back (crash);
        }
    }

    applyPerformanceTiming (hits, request, style);
    enforceVelocityFamilies (hits, request, style);

    return materialise (std::move (hits), request);
}

juce::String DrummerGenerator::notesToCanonicalText (const std::vector<DrumNote>& notes)
{
    juce::String text;
    text.preallocateBytes (static_cast<std::size_t> (notes.size()) * 48);

    for (const auto& note : notes)
    {
        const auto startMicroBeats = static_cast<juce::int64> (std::llround (note.startBeats * 100000.0));
        const auto lengthMicroBeats = static_cast<juce::int64> (std::llround (note.lengthBeats * 100000.0));

        text += juce::String (note.pitch) + "|"
              + juce::String (startMicroBeats) + "|"
              + juce::String (lengthMicroBeats) + "|"
              + juce::String (note.velocity) + "|"
              + juce::String (note.channel) + "|"
              + juce::String (note.muted ? 1 : 0) + "|"
              + note.articulation + "\n";
    }

    return text;
}

juce::String DrummerGenerator::goldenHash (const std::vector<DrumNote>& notes)
{
    static constexpr char digits[] = "0123456789abcdef";

    const auto text = notesToCanonicalText (notes);
    const auto* bytes = reinterpret_cast<const unsigned char*> (text.toRawUTF8());
    const auto numBytes = text.getNumBytesAsUTF8();

    std::uint64_t hash = 14695981039346656037ULL;

    for (std::size_t i = 0; i < numBytes; ++i)
    {
        hash ^= static_cast<std::uint64_t> (bytes[i]);
        hash *= 1099511628211ULL;
    }

    juce::String hex;
    hex.preallocateBytes (16);

    for (int shift = 60; shift >= 0; shift -= 4)
    {
        const auto digit = static_cast<int> ((hash >> shift) & 0xfu);
        hex += juce::String::charToString (static_cast<juce::juce_wchar> (digits[digit]));
    }

    return hex;
}

double DrummerGenerator::accentGapForStyle (const juce::String& style, double dynamics)
{
    const auto profile = styleProfileFor (style);
    return profile.accentGap * (0.55 + 0.45 * clamp01 (dynamics));
}

juce::var DrummerGenerator::presetToVar (const DrummerRequest& rawRequest)
{
    const auto request = normalised (rawRequest);

    auto* object = new juce::DynamicObject();
    object->setProperty ("style", request.style);
    object->setProperty ("bars", request.bars);
    object->setProperty ("beatsPerBar", request.beatsPerBar);
    object->setProperty ("bpm", request.bpm);
    object->setProperty ("complexity", request.complexity);
    object->setProperty ("intensity", request.intensity);
    object->setProperty ("ghostAmount", request.ghostAmount);
    object->setProperty ("dynamics", request.dynamics);
    object->setProperty ("feel", request.feel);
    object->setProperty ("humanize", request.humanize);
    object->setProperty ("swing", request.swing);
    object->setProperty ("swingSixteenths", request.swingSixteenths);
    object->setProperty ("fills", request.fills);
    object->setProperty ("fillComplexity", request.fillComplexity);
    object->setProperty ("seed", static_cast<juce::int64> (request.seed));
    object->setProperty ("halfTime", request.halfTime);
    object->setProperty ("doubleTime", request.doubleTime);
    object->setProperty ("crashNote", request.crashNote);
    object->setProperty ("rideNote", request.rideNote);
    object->setProperty ("openHatNote", request.openHatNote);
    object->setProperty ("closedHatNote", request.closedHatNote);
    object->setProperty ("pedalHatNote", request.pedalHatNote);

    return juce::var (object);
}

DrummerRequest DrummerGenerator::presetFromVar (const juce::var& preset)
{
    DrummerRequest request;
    const auto* object = preset.getDynamicObject();

    if (object == nullptr)
        return normalised (request);

    auto readString = [object] (const char* key, const juce::String& fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));
        return value.isString() ? value.toString() : fallback;
    };

    auto isNumber = [] (const juce::var& value)
    {
        return value.isInt() || value.isInt64() || value.isDouble() || value.isBool();
    };

    auto readDouble = [object, &isNumber] (const char* key, double fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));
        return isNumber (value) ? static_cast<double> (value) : fallback;
    };

    auto readInt = [&readDouble] (const char* key, int fallback)
    {
        return juce::roundToInt (readDouble (key, static_cast<double> (fallback)));
    };

    auto readInt64 = [object, &isNumber] (const char* key, juce::int64 fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));

        if (value.isInt64())
            return static_cast<juce::int64> (value);

        if (isNumber (value))
            return static_cast<juce::int64> (static_cast<double> (value));

        return fallback;
    };

    auto readBool = [object] (const char* key, bool fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));
        return value.isBool() ? static_cast<bool> (value) : fallback;
    };

    request.style = readString ("style", request.style);
    request.bars = readInt ("bars", request.bars);
    request.beatsPerBar = readInt ("beatsPerBar", request.beatsPerBar);
    request.bpm = readDouble ("bpm", request.bpm);
    request.complexity = readDouble ("complexity", request.complexity);
    request.intensity = readDouble ("intensity", request.intensity);
    request.ghostAmount = readDouble ("ghostAmount", request.ghostAmount);
    request.dynamics = readDouble ("dynamics", request.dynamics);
    request.feel = readDouble ("feel", request.feel);
    request.humanize = readDouble ("humanize", request.humanize);
    request.swing = readDouble ("swing", request.swing);
    request.swingSixteenths = readBool ("swingSixteenths", request.swingSixteenths);
    request.fills = readDouble ("fills", request.fills);
    request.fillComplexity = readDouble ("fillComplexity", request.fillComplexity);
    request.seed = static_cast<juce::uint32> (readInt64 ("seed", static_cast<juce::int64> (request.seed)));
    request.halfTime = readBool ("halfTime", request.halfTime);
    request.doubleTime = readBool ("doubleTime", request.doubleTime);
    request.crashNote = readInt ("crashNote", request.crashNote);
    request.rideNote = readInt ("rideNote", request.rideNote);
    request.openHatNote = readInt ("openHatNote", request.openHatNote);
    request.closedHatNote = readInt ("closedHatNote", request.closedHatNote);
    request.pedalHatNote = readInt ("pedalHatNote", request.pedalHatNote);

    return normalised (request);
}

} // namespace kantus
