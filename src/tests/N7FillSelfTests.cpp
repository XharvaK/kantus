#include "tests/N7FillSelfTests.h"

#include "engine/BandContext.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/SongEnding.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

/** A meter context: the numerator and the quarter beat unit (4 / denominator), as the odd meter tests build it. */
BandContext n7Context (int numerator, double beatUnit, int bars)
{
    BandContext context;
    context.pocket.bpm = 100.0;
    context.pocket.beatsPerBar = numerator;
    context.pocket.beatUnit = beatUnit;
    context.pocket.humanize = 0.5;
    context.pocket.bandSeed = 7;
    context.regionStartBar = 0;
    context.regionLengthBeats = static_cast<double> (bars) * context.beatsPerBar();
    return context;
}

/** Verse for the first half of the region, chorus for the second (energies 0.45 and 0.85). */
void addVerseAndChorus (BandContext& context)
{
    const double half = context.regionLengthBeats / 2.0;

    SectionSpan verse;
    verse.name = "Verse";
    verse.role = SectionRole::verse;
    verse.startBeat = 0.0;
    verse.endBeat = half;
    verse.energy = 0.45;

    SectionSpan chorus;
    chorus.name = "Chorus";
    chorus.role = SectionRole::chorus;
    chorus.startBeat = half;
    chorus.endBeat = context.regionLengthBeats;
    chorus.energy = 0.85;

    context.sections = { verse, chorus };
}

DrummerRequest n7Request (const char* style, int bars, int beatsPerBar)
{
    DrummerRequest request;
    request.style = style;
    request.bars = bars;
    request.beatsPerBar = beatsPerBar;
    request.bpm = 100.0;
    request.complexity = 0.5;
    request.intensity = 0.5;
    request.ghostAmount = 0.3;
    request.dynamics = 0.5;
    request.feel = 0.0;
    request.humanize = 0.5;
    request.swing = 0.0;
    request.fills = 0.0;
    request.fillComplexity = 0.5;
    request.seed = 4242;
    return request;
}

/** The same kit filter the section level uses: no ghosts, no controllers, no percussion layer. */
bool isKitNote (const DrumNote& note)
{
    return note.pitch != 4 && note.articulation != "ghost" && note.articulation != "cc4"
           && ! note.articulation.startsWith ("percussion.");
}

bool isMissingLibrary (const GrooveLibrary& library, const char* name, const CheckFn& check)
{
    if (library.isLoaded())
        return false;

    check (juce::String (name) + " (library missing)", true);
    return true;
}

/** Notes of one articulation family, sorted by start, for the pickup checks. */
std::vector<PlayerEvent> withArticulation (const std::vector<PlayerEvent>& events, const char* articulation)
{
    std::vector<PlayerEvent> out;

    for (const auto& event : events)
        if (event.isNote() && event.articulation == articulation)
            out.push_back (event);

    std::sort (out.begin(), out.end(), [] (const PlayerEvent& a, const PlayerEvent& b) { return a.startBeats < b.startBeats; });
    return out;
}

//==============================================================================
// Part A

/** A1: the section level is a bounded shift, so a chorus keeps its accent headroom. */
void checkChorusHeadroom (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N7A_ChorusKeepsAccentHeadroom";

    if (isMissingLibrary (library, name, check))
        return;

    for (const char* style : { "pop", "rock" })
    {
        auto context = n7Context (4, 1.0, 16);
        addVerseAndChorus (context);

        auto request = n7Request (style, 16, 4);
        request.intensity = 0.6;
        request.fills = 0.5;

        const auto notes = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, nullptr);

        int backbeats = 0;
        int backbeatsAt127 = 0;
        int fills = 0;
        int fillsAt127 = 0;
        double verseSum = 0.0;
        int verseCount = 0;
        double chorusSum = 0.0;
        int chorusCount = 0;

        for (const auto& note : notes)
        {
            const double inBar = std::fmod (note.startBeats, 4.0);
            const bool chorus = note.startBeats >= context.regionLengthBeats / 2.0;

            if ((note.pitch == 38 || note.pitch == 40) && chorus
                && (std::abs (inBar - 1.0) <= 0.05 || std::abs (inBar - 3.0) <= 0.05))
            {
                ++backbeats;
                backbeatsAt127 += note.velocity == 127 ? 1 : 0;
            }

            if (note.articulation.startsWith ("fill"))
            {
                ++fills;
                fillsAt127 += note.velocity == 127 ? 1 : 0;
            }

            if (! isKitNote (note))
                continue;

            if (chorus)
            {
                chorusSum += note.velocity;
                ++chorusCount;
            }
            else
            {
                verseSum += note.velocity;
                ++verseCount;
            }
        }

        const juce::String tag = juce::String (name) + " " + style;
        const double backbeatShare = backbeats > 0 ? static_cast<double> (backbeatsAt127) / backbeats : 1.0;
        const double fillShare = fills > 0 ? static_cast<double> (fillsAt127) / fills : 1.0;
        const double verseMean = verseCount > 0 ? verseSum / verseCount : 0.0;
        const double chorusMean = chorusCount > 0 ? chorusSum / chorusCount : 0.0;

        check (tag + " chorus backbeats at 127 under 15 percent (" + juce::String (backbeatsAt127) + " of "
                   + juce::String (backbeats) + ")",
               backbeats > 0 && backbeatShare < 0.15);
        check (tag + " chorus fills at 127 under 25 percent (" + juce::String (fillsAt127) + " of "
                   + juce::String (fills) + ")",
               fills > 0 && fillShare < 0.25);
        check (tag + " chorus mean kit velocity keeps verse level (" + juce::String (chorusMean, 1) + " vs "
                   + juce::String (verseMean, 1) + ")",
               chorusCount > 0 && verseCount > 0 && chorusMean >= verseMean);
    }
}

/** A2: a rules fill never goes above 120, in an odd meter or a regular one. */
void checkRulesHeadroom (const CheckFn& check)
{
    const char* name = "N7A_RulesFillsKeepHeadroom";

    struct Case
    {
        const char* style;
        int numerator;
        double beatUnit;
        const char* label;
    };

    for (const auto& c : { Case { "ballad", 6, 0.5, "ballad 6/8" }, Case { "rock", 7, 0.5, "rock 7/8" } })
    {
        auto context = n7Context (c.numerator, c.beatUnit, 16);
        addVerseAndChorus (context);

        // The request carries the bar length in quarter beats, as the drummer region does.
        auto request = n7Request (c.style, 16, static_cast<int> (std::lround (context.beatsPerBar())));
        request.fills = 0.6;

        const auto notes = DrummerGenerator::generate (request, context);

        int loud = 0;
        int fills = 0;

        for (const auto& note : notes)
            if (note.articulation.startsWith ("fill"))
            {
                ++fills;
                loud += note.velocity > 120 ? 1 : 0;
            }

        check (juce::String (name) + " " + c.label + " no fill above 120 (" + juce::String (fills) + " fill notes, "
                   + juce::String (loud) + " above 120)",
               fills > 0 && loud == 0);
    }
}

/** A3: the ending pickup follows the feel of the style and of the meter. */
void checkEndingPickup (const CheckFn& check)
{
    const char* name = "N7A_EndingPickupFollowsFeel";

    // Jazz 4/4, 8 bars: the pickup is the last beat of bar 7, which starts at beat 27 of a 32 beat region.
    {
        auto context = n7Context (4, 1.0, 8);
        context.holdsSongEnd = true;
        context.regionHasFollower = true;
        const double pickupStart = context.regionLengthBeats - 4.0 - 1.0;

        const auto pickups = withArticulation (songending::apply ("drummer", "jazz", context, {}), "fill.pickup");
        bool triplets = pickups.size() == 3;

        for (const auto& note : pickups)
        {
            const double offset = note.startBeats - pickupStart;
            const bool onTriplet = std::abs (offset) < 1.0e-6 || std::abs (offset - 1.0 / 3.0) < 1.0e-6
                                   || std::abs (offset - 2.0 / 3.0) < 1.0e-6;
            triplets = triplets && onTriplet;
        }

        check (juce::String (name) + " jazz 4/4 pickup on triplet eighths (" + juce::String (static_cast<int> (pickups.size()))
                   + " notes)",
               triplets);
    }

    // 7/8 grouped 2+2+3, 8 bars: the pickup runs from the last group start of bar 6 and steps by the pulse.
    {
        auto context = n7Context (7, 0.5, 8);
        context.holdsSongEnd = true;
        context.regionHasFollower = true;
        const auto groups = context.groupStartsInBar (context.numBars() - 2);
        const double expectedFirst = groups.empty() ? -1.0 : groups.back();

        const auto pickups = withArticulation (songending::apply ("drummer", "pop", context, {}), "fill.pickup");
        bool stepped = ! pickups.empty() && std::abs (pickups.front().startBeats - expectedFirst) < 1.0e-6;

        for (std::size_t i = 1; i < pickups.size(); ++i)
            stepped = stepped && std::abs (pickups[i].startBeats - pickups[i - 1].startBeats - context.pulseBeats()) < 1.0e-6;

        check (juce::String (name) + " 7/8 pickup from the last group start by the pulse (" + juce::String (static_cast<int> (pickups.size()))
                   + " notes)",
               stepped);
    }

    // Electronic: no pickup notes at all.
    {
        auto context = n7Context (4, 1.0, 8);
        context.holdsSongEnd = true;
        context.regionHasFollower = true;

        const auto pickups = withArticulation (songending::apply ("drummer", "electronic", context, {}), "fill.pickup");
        check (juce::String (name) + " electronic has no pickup notes (" + juce::String (static_cast<int> (pickups.size())) + ")",
               pickups.empty());
    }

    // Pop 4/4: four 16ths in the last beat of the bar before, as today.
    {
        auto context = n7Context (4, 1.0, 8);
        context.holdsSongEnd = true;
        context.regionHasFollower = true;
        const double pickupStart = context.regionLengthBeats - 4.0 - 1.0;

        const auto pickups = withArticulation (songending::apply ("drummer", "pop", context, {}), "fill.pickup");
        bool sixteenths = pickups.size() == 4;

        for (std::size_t k = 0; sixteenths && k < pickups.size(); ++k)
            sixteenths = std::abs (pickups[k].startBeats - (pickupStart + 0.25 * static_cast<double> (k))) < 1.0e-6;

        check (juce::String (name) + " pop 4/4 keeps four 16ths (" + juce::String (static_cast<int> (pickups.size())) + " notes)",
               sixteenths);
    }
}

/** A4: electronic is served by the rules engine, and its rules profile is electronic. */
void checkElectronicRules (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N7A_ElectronicPlaysRules";

    if (isMissingLibrary (library, name, check))
        return;

    const auto context = n7Context (4, 1.0, 8);
    const auto request = n7Request ("electronic", 8, 4);

    check (juce::String (name) + " corpus does not serve electronic",
           ! DrumGrooveEngine::canServe (request, context, library));

    auto rulesRequest = n7Request ("electronic", 8, 4);
    DrummerGenerator::generate (rulesRequest, context);
    check (juce::String (name) + " generated region reports the electronic rules profile",
           DrummerGenerator::lastGenerationInfo().rulesProfile == "electronic");
}

} // namespace

void runN7FillSelfTests (const CheckFn& check)
{
    const auto& library = GrooveLibrary::shared();

    checkChorusHeadroom (check, library);
    checkRulesHeadroom (check);
    checkEndingPickup (check);
    checkElectronicRules (check, library);
}

} // namespace kantus::tests
