#include "tests/N7FillSelfTests.h"

#include "engine/BandContext.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/SongEnding.h"

#include <algorithm>
#include <cmath>
#include <set>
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

        // K1: the same render without pocket centring, reported beside the count.
        DrumGrooveOptions uncentredOptions;
        uncentredOptions.centrePocket = false;
        int uncentredBackbeats = 0;
        int uncentredAt127 = 0;

        for (const auto& note : DrumGrooveEngine::generate (request, context, library, uncentredOptions, nullptr))
        {
            const double inBar = std::fmod (note.startBeats, 4.0);

            if ((note.pitch == 38 || note.pitch == 40) && note.startBeats >= context.regionLengthBeats / 2.0
                && (std::abs (inBar - 1.0) <= 0.05 || std::abs (inBar - 3.0) <= 0.05))
            {
                ++uncentredBackbeats;
                uncentredAt127 += note.velocity == 127 ? 1 : 0;
            }
        }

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
                   + juce::String (backbeats) + "; uncentred " + juce::String (uncentredAt127) + " of "
                   + juce::String (uncentredBackbeats) + ")",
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

//==============================================================================
// Part B

struct SectionPlan
{
    SectionRole role;
    const char* name;
    int bars;
    double energy;
};

/** Lays the sections end to end, each a whole number of bars of the context's meter. */
void setSectionsByBars (BandContext& context, const std::vector<SectionPlan>& plan)
{
    const double barLength = context.beatsPerBar();
    double cursor = 0.0;
    context.sections.clear();

    for (const auto& p : plan)
    {
        SectionSpan section;
        section.name = p.name;
        section.role = p.role;
        section.startBeat = cursor;
        section.endBeat = cursor + p.bars * barLength;
        section.energy = p.energy;
        context.sections.push_back (section);
        cursor = section.endBeat;
    }

    context.regionLengthBeats = cursor;
}

/** The bar a note starts in, for a meter of barLength quarter beats. */
int barOfNote (const DrumNote& note, double barLength)
{
    return static_cast<int> (std::floor ((note.startBeats + 1.0e-9) / barLength));
}

bool isFillNote (const DrumNote& note)
{
    return note.articulation.startsWith ("fill");
}

bool isTomNote (const DrumNote& note)
{
    return note.pitch == 41 || note.pitch == 43 || note.pitch == 45 || note.pitch == 47 || note.pitch == 48
           || note.pitch == 50;
}

bool isCrashNote (const DrumNote& note)
{
    return note.pitch == 49 || note.pitch == 52 || note.pitch == 57;
}

/** The request bar length in quarter beats, as the drummer region passes it (PlayerController). */
int requestBarsOf (const BandContext& context)
{
    return static_cast<int> (std::lround (context.beatsPerBar()));
}

double meanVelocityIn (const std::vector<DrumNote>& notes, double from, double to)
{
    double sum = 0.0;
    int count = 0;

    for (const auto& note : notes)
        if (isKitNote (note) && note.startBeats >= from - 1.0e-9 && note.startBeats < to - 1.0e-9)
        {
            sum += note.velocity;
            ++count;
        }

    return count > 0 ? sum / count : 0.0;
}

/** B5: an intro plays no fill in its first bars, in either engine. */
void checkIntroFreeze (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N7B_IntroFreezeBothEngines";

    if (isMissingLibrary (library, name, check))
        return;

    const std::vector<SectionPlan> plan { { SectionRole::intro, "Intro", 4, 0.30 },
                                          { SectionRole::verse, "Verse", 8, 0.45 } };

    {
        auto context = n7Context (4, 1.0, 12);
        setSectionsByBars (context, plan);

        auto request = n7Request ("pop", 12, 4);
        request.fills = 0.7;

        const auto notes = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, nullptr);
        int fills = 0;

        for (const auto& note : notes)
            fills += isFillNote (note) && barOfNote (note, 4.0) <= 2 ? 1 : 0;

        check (juce::String (name) + " corpus pop has no fill in bars 0 to 2 (" + juce::String (fills) + " notes)",
               fills == 0);
    }

    {
        auto context = n7Context (7, 0.5, 12);
        setSectionsByBars (context, plan);

        auto request = n7Request ("rock", 12, requestBarsOf (context));
        request.fills = 0.7;

        const auto notes = DrummerGenerator::generate (request, context);
        int fills = 0;

        for (const auto& note : notes)
            fills += isFillNote (note) && barOfNote (note, context.beatsPerBar()) <= 2 ? 1 : 0;

        check (juce::String (name) + " rules rock 7/8 has no fill in bars 0 to 2 (" + juce::String (fills) + " notes)",
               fills == 0);
    }
}

/** B6: a drop thins bar 7, and the verse lands on bar 8 with no crash near its downbeat. */
void checkDropThins (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N7B_DropThinsAndLandsWithoutCrash";

    if (isMissingLibrary (library, name, check))
        return;

    const std::vector<SectionPlan> plan { { SectionRole::chorus, "Chorus", 8, 0.85 },
                                          { SectionRole::verse, "Verse", 8, 0.45 } };

    auto verify = [&] (const juce::String& label, const std::vector<DrumNote>& notes, double barLength, double bpm)
    {
        const double start7 = 7.0 * barLength;
        const double start8 = 8.0 * barLength;
        const double start1Half = barLength + 0.5 * barLength;

        int toms = 0;
        for (const auto& note : notes)
            toms += isTomNote (note) && barOfNote (note, barLength) == 7 ? 1 : 0;

        const double bar7Half = meanVelocityIn (notes, start7 + 0.5 * barLength, start8);
        const double bar1Half = meanVelocityIn (notes, start1Half, 2.0 * barLength);
        const double window = players::msToBeats (30.0, bpm);

        int crashes = 0;
        for (const auto& note : notes)
            crashes += isCrashNote (note) && std::abs (note.startBeats - start8) <= window + 1.0e-9 ? 1 : 0;

        check (name + juce::String (" ") + label + " bar 7 has no tom notes (" + juce::String (toms) + ")", toms == 0);
        check (name + juce::String (" ") + label + " bar 7 second half under 0.8 of bar 1 (" + juce::String (bar7Half, 1)
                   + " vs " + juce::String (bar1Half, 1) + ")",
               bar1Half > 0.0 && bar7Half < 0.8 * bar1Half);
        check (name + juce::String (" ") + label + " no crash within 30 ms of bar 8 (" + juce::String (crashes) + ")",
               crashes == 0);
    };

    {
        auto context = n7Context (4, 1.0, 16);
        setSectionsByBars (context, plan);
        auto request = n7Request ("rock", 16, 4);
        request.fills = 0.5;
        verify ("corpus rock 4/4", DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, nullptr),
                4.0, request.bpm);
    }

    {
        auto context = n7Context (7, 0.5, 16);
        setSectionsByBars (context, plan);
        auto request = n7Request ("rock", 16, requestBarsOf (context));
        request.fills = 0.5;
        verify ("rules rock 7/8", DrummerGenerator::generate (request, context), context.beatsPerBar(), request.bpm);
    }
}

/** B7: a ballad plays a tom metronome in at most two bars. */
void checkBalladNoTomMetronome (const CheckFn& check)
{
    const char* name = "N7B_BalladNoTomMetronome";

    const std::vector<SectionPlan> plan { { SectionRole::intro, "Intro", 4, 0.30 },
                                          { SectionRole::verse, "Verse", 8, 0.45 },
                                          { SectionRole::chorus, "Chorus", 8, 0.85 },
                                          { SectionRole::verse, "Verse 2", 8, 0.45 },
                                          { SectionRole::outro, "Outro", 4, 0.30 } };

    auto context = n7Context (6, 0.5, 32);
    setSectionsByBars (context, plan);

    auto request = n7Request ("ballad", 32, requestBarsOf (context));
    request.fills = 0.5;

    const auto notes = DrummerGenerator::generate (request, context);
    std::set<int> tomBars;

    for (const auto& note : notes)
        if (isTomNote (note))
            tomBars.insert (barOfNote (note, context.beatsPerBar()));

    check (juce::String (name) + " at most 2 bars hold tom notes (" + juce::String (static_cast<int> (tomBars.size()))
               + " bars)",
           tomBars.size() <= 2);
}

/** B8: an odd meter's fill starts on one of its group starts. */
void checkOddMeterFillsOnGroups (const CheckFn& check)
{
    const char* name = "N7B_OddMeterFillsStartOnGroups";

    struct MeterCase
    {
        const char* label;
        int numerator;
        double beatUnit;
        std::vector<double> groups;
    };

    const std::vector<MeterCase> cases { { "11/8 2+2+3+2+2", 11, 0.5, { 0.0, 1.0, 2.0, 3.5, 4.5 } },
                                         { "7/8 2+2+3", 7, 0.5, { 0.0, 1.0, 2.0 } },
                                         { "6/8 3+3", 6, 0.5, { 0.0, 1.5 } } };

    for (const auto& c : cases)
    {
        auto context = n7Context (c.numerator, c.beatUnit, 16);
        context.pocket.groupStarts = { c.groups };
        setSectionsByBars (context, { { SectionRole::verse, "Verse", 8, 0.45 },
                                      { SectionRole::chorus, "Chorus", 8, 0.85 } });

        auto request = n7Request ("rock", 16, requestBarsOf (context));
        request.fills = 0.6;

        DrummerGenerator::generate (request, context);
        const auto spans = DrummerGenerator::lastGenerationInfo().fillSpans;
        int offGroup = 0;

        for (const auto& span : spans)
        {
            const int bar = static_cast<int> (std::floor ((span.first + 1.0e-9) / context.beatsPerBar()));
            bool onGroup = false;

            for (const double start : context.groupStartsInBar (bar))
                onGroup = onGroup || std::abs (span.first - start) <= 1.0e-4;

            offGroup += onGroup ? 0 : 1;
        }

        check (juce::String (name) + " " + c.label + " every fill starts on a group start (" + juce::String (static_cast<int> (spans.size()))
                   + " spans, " + juce::String (offGroup) + " off a group)",
               ! spans.empty() && offGroup == 0);
    }
}

/** B9: a corpus fill is not every fourth bar, but a verse to chorus lift holds one and a drop holds none. */
void checkFillBudget (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N7B_FillBudgetNotEveryFourBars";

    if (isMissingLibrary (library, name, check))
        return;

    auto context = n7Context (4, 1.0, 32);
    setSectionsByBars (context, { { SectionRole::verse, "Verse", 8, 0.45 },
                                  { SectionRole::chorus, "Chorus", 8, 0.85 },
                                  { SectionRole::verse, "Verse 2", 8, 0.45 },
                                  { SectionRole::chorus, "Chorus 2", 8, 0.85 } });

    auto request = n7Request ("pop", 32, 4);
    request.fills = 0.5;

    const auto notes = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, nullptr);
    std::set<int> fillBars;

    for (const auto& note : notes)
        if (isFillNote (note))
            fillBars.insert (barOfNote (note, 4.0));

    int internalFour = 0;

    for (const int bar : { 3, 11, 19, 27 })
        internalFour += fillBars.count (bar) > 0 ? 1 : 0;

    check (juce::String (name) + " at most 35 percent of internal bar 4 positions hold fills (" + juce::String (internalFour)
               + " of 4)",
           internalFour * 100 <= 35 * 4);
    check (juce::String (name) + " the verse to chorus lift at bar 7 holds fills", fillBars.count (7) > 0);
    check (juce::String (name) + " the verse to chorus lift at bar 23 holds fills", fillBars.count (23) > 0);
    check (juce::String (name) + " the chorus to verse drop at bar 15 holds no fill", fillBars.count (15) == 0);
}

/** B10: a region that starts on a section after a drop opens with no crash, in either engine. */
void checkNoCrashAfterDrop (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N7B_NoCrashAfterDropAcrossRegions";

    if (isMissingLibrary (library, name, check))
        return;

    {
        auto context = n7Context (4, 1.0, 8);
        setSectionsByBars (context, { { SectionRole::verse, "Verse", 8, 0.45 } });
        context.previousSectionEnergy = 0.85;
        context.previousRegionEndedWithFill = true;

        auto request = n7Request ("rock", 8, 4);
        request.fills = 0.5;

        const auto notes = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, nullptr);
        int crashes = 0;

        for (const auto& note : notes)
            crashes += isCrashNote (note) && barOfNote (note, 4.0) == 0 ? 1 : 0;

        check (juce::String (name) + " corpus rock 4/4 has no crash in bar 0 (" + juce::String (crashes) + ")", crashes == 0);
    }

    {
        auto context = n7Context (7, 0.5, 8);
        setSectionsByBars (context, { { SectionRole::verse, "Verse", 8, 0.45 } });
        context.previousSectionEnergy = 0.85;
        context.previousRegionEndedWithFill = true;

        auto request = n7Request ("rock", 8, requestBarsOf (context));
        request.fills = 0.5;

        const auto notes = DrummerGenerator::generate (request, context);
        int crashes = 0;

        for (const auto& note : notes)
            crashes += isCrashNote (note) && barOfNote (note, context.beatsPerBar()) == 0 ? 1 : 0;

        check (juce::String (name) + " rules rock 7/8 has no crash in bar 0 (" + juce::String (crashes) + ")", crashes == 0);
    }
}

/** N7C: a region with no section markers is one section, so its internal bars 4 and 8 and its last bar still
    follow the fill plan; an unmarked region is not silent. */
void checkUnmarkedRegionFills (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N7C_UnmarkedRegionStillFills";

    if (isMissingLibrary (library, name, check))
        return;

    {
        auto context = n7Context (4, 1.0, 16);
        auto request = n7Request ("rock", 16, 4);
        request.fills = 0.5;

        const auto notes = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, nullptr);
        std::set<int> bars;

        for (const auto& note : notes)
            if (isFillNote (note))
                bars.insert (barOfNote (note, 4.0));

        check (juce::String (name) + " corpus rock 4/4 with no markers fills " + juce::String (static_cast<int> (bars.size()))
                   + " bars", ! bars.empty());
    }

    {
        auto context = n7Context (7, 0.5, 16);
        auto request = n7Request ("rock", 16, requestBarsOf (context));
        request.fills = 0.5;

        const auto notes = DrummerGenerator::generate (request, context);
        std::set<int> bars;

        for (const auto& note : notes)
            if (isFillNote (note))
                bars.insert (barOfNote (note, context.beatsPerBar()));

        check (juce::String (name) + " rules rock 7/8 with no markers fills " + juce::String (static_cast<int> (bars.size()))
                   + " bars", ! bars.empty());
    }
}

/** N8: corpus takes that contain their own in-context fill bars harvest and play them instead of
    always splicing a foreign separate fill take. */
void checkInContextFillsHarvested (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N8_InContextFillsHarvestedFromTake";

    if (isMissingLibrary (library, name, check))
        return;

    int stylesWithInContext = 0;

    for (const char* style : { "pop", "funk", "rock", "jazz" })
    {
        auto context = n7Context (4, 1.0, 24);
        context.sections = {
            SectionSpan { "Verse", SectionRole::verse, 0.0, 32.0, 0.45, 0, 8 },
            SectionSpan { "Chorus", SectionRole::chorus, 32.0, 64.0, 0.85, 8, 8 },
            SectionSpan { "Verse 2", SectionRole::verse, 64.0, 96.0, 0.45, 16, 8 }
        };

        auto request = n7Request (style, 24, 4);
        request.fills = 0.7;

        DrumGrooveChoice choice;
        const auto notes = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, &choice);

        bool hasFillNotes = false;

        for (const auto& note : notes)
            if (isFillNote (note))
                hasFillNotes = true;

        if (choice.inContextFillsUsed > 0 && hasFillNotes)
            ++stylesWithInContext;
    }

    check (juce::String (name) + " at least 3 of 4 corpus styles use in-context take fills ("
               + juce::String (stylesWithInContext) + " of 4)",
           stylesWithInContext >= 3);
}

/** N8: SongFillMotif gives a performance one seeded short/long/climax fill palette and drops the recency penalty,
    so a multi-chorus song reuses its motif instead of picking a random fill on every fill bar. */
void checkSongFillMotifReusesPalette (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N8_SongFillMotifReusesPalette";

    if (isMissingLibrary (library, name, check))
        return;

    auto context = n7Context (4, 1.0, 48);
    context.sections = {
        SectionSpan { "Verse 1", SectionRole::verse, 0.0, 32.0, 0.45, 0, 8 },
        SectionSpan { "Chorus 1", SectionRole::chorus, 32.0, 64.0, 0.85, 8, 8 },
        SectionSpan { "Verse 2", SectionRole::verse, 64.0, 96.0, 0.45, 16, 8 },
        SectionSpan { "Chorus 2", SectionRole::chorus, 96.0, 128.0, 0.85, 24, 8 },
        SectionSpan { "Bridge", SectionRole::bridge, 128.0, 160.0, 0.55, 32, 8 },
        SectionSpan { "Final Chorus", SectionRole::chorus, 160.0, 192.0, 0.90, 40, 8 }
    };

    auto request = n7Request ("rock", 48, 4);
    request.fills = 0.8;

    DrumGrooveChoice first;
    const auto notesA = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, &first);
    DrumGrooveChoice repeat;
    const auto notesB = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, &repeat);

    const std::set<int> distinct (first.fillIndices.begin(), first.fillIndices.end());
    const bool deterministic = first.fillIndices == repeat.fillIndices && notesA.size() == notesB.size();

    check (juce::String (name) + " rock 48-bar song reuses a palette of at most 3 fills across "
               + juce::String (static_cast<int> (first.fillIndices.size())) + " fill bars (distinct "
               + juce::String (static_cast<int> (distinct.size())) + ")",
           first.served && first.fillIndices.size() >= 4 && distinct.size() <= 3 && deterministic);
}

/** N8: removing mutable recency state makes each bar's fill choice invariant to whether an earlier
    non-lift bar spliced a fill or played a drop gesture. */
void checkNoRecencyMutation (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N8_NoRecencyMutationAcrossBars";

    if (isMissingLibrary (library, name, check))
        return;

    auto makeSong = [] (SectionRole firstRole, double firstEnergy)
    {
        auto context = n7Context (4, 1.0, 24);
        context.sections = {
            SectionSpan { firstRole == SectionRole::bridge ? "Bridge" : "Verse A", firstRole, 0.0, 32.0, firstEnergy, 0, 8 },
            SectionSpan { "Verse B", SectionRole::verse, 32.0, 64.0, 0.45, 8, 8 },
            SectionSpan { "Chorus", SectionRole::chorus, 64.0, 96.0, 0.85, 16, 8 }
        };
        return context;
    };

    // In holdCtx, bar 7 is a Hold section end (splices a phrase fill).
    // In dropCtx, bar 7 is a Drop section end (writes a drop gesture, no splice).
    // Neither has a Lift before bar 15, so bar 15 (Verse B to Chorus Lift 0) must produce the exact same fill
    // across every seed (no mutable recency state carried from bar 7).
    const auto holdCtx = makeSong (SectionRole::verse, 0.45);
    const auto dropCtx = makeSong (SectionRole::bridge, 0.65);

    auto fillSignature = [] (const std::vector<DrumNote>& notes, int bar)
    {
        juce::String sig;

        for (const auto& note : notes)
            if (isFillNote (note) && barOfNote (note, 4.0) == bar)
                sig += juce::String (note.pitch) + "@" + juce::String (note.startBeats, 3) + ",";

        return sig;
    };

    int matchingSeeds = 0;
    const std::uint32_t seeds[] = { 101, 202, 303, 404, 505, 606, 707, 4242 };

    for (const auto testSeed : seeds)
    {
        auto request = n7Request ("rock", 24, 4);
        request.fills = 0.7;
        request.seed = testSeed;

        const auto holdNotes = DrumGrooveEngine::generate (request, holdCtx, library, DrumGrooveOptions {}, nullptr);
        const auto dropNotes = DrumGrooveEngine::generate (request, dropCtx, library, DrumGrooveOptions {}, nullptr);
        const auto holdSig = fillSignature (holdNotes, 15);
        const auto dropSig = fillSignature (dropNotes, 15);

        if (holdSig.isNotEmpty() && holdSig == dropSig)
            ++matchingSeeds;
    }

    check (juce::String (name) + " bar 15 lift fill is identical whether bar 7 held or dropped ("
               + juce::String (matchingSeeds) + " of 8 seeds)",
           matchingSeeds == 8);
}

/** N8: lift fills keep non-landing headroom <= 122 across a 3-chorus song and escalate from lift 0 to lift 2. */
void checkLiftEscalationHeadroom (const CheckFn& check, const GrooveLibrary& library)
{
    const char* name = "N8_LiftEscalationHeadroom";

    if (isMissingLibrary (library, name, check))
        return;

    auto context = n7Context (4, 1.0, 48);
    context.sections = {
        SectionSpan { "Verse 1", SectionRole::verse, 0.0, 32.0, 0.45, 0, 8 },
        SectionSpan { "Chorus 1", SectionRole::chorus, 32.0, 64.0, 0.85, 8, 8 },
        SectionSpan { "Verse 2", SectionRole::verse, 64.0, 96.0, 0.45, 16, 8 },
        SectionSpan { "Chorus 2", SectionRole::chorus, 96.0, 128.0, 0.85, 24, 8 },
        SectionSpan { "Bridge", SectionRole::bridge, 128.0, 160.0, 0.55, 32, 8 },
        SectionSpan { "Final Chorus", SectionRole::chorus, 160.0, 192.0, 0.90, 40, 8 }
    };

    auto request = n7Request ("pop", 48, 4);
    request.fills = 0.7;
    request.intensity = 0.6;

    const auto notes = DrumGrooveEngine::generate (request, context, library, DrumGrooveOptions {}, nullptr);

    auto barPeakFillVel = [&notes] (int bar)
    {
        int peak = 0;

        for (const auto& note : notes)
            if (isFillNote (note) && barOfNote (note, 4.0) == bar)
                peak = juce::jmax (peak, note.velocity);

        return peak;
    };

    int above122 = 0;

    for (const auto& note : notes)
        if (isFillNote (note) && note.velocity > 122)
            ++above122;

    const int lift0Peak = barPeakFillVel (7);
    const int lift1Peak = barPeakFillVel (23);
    const int lift2Peak = barPeakFillVel (39);

    check (juce::String (name) + " pop 3-chorus lifts keep ceiling <= 122 and escalate (lift0 "
               + juce::String (lift0Peak) + ", lift1 " + juce::String (lift1Peak)
               + ", lift2 " + juce::String (lift2Peak) + ", >122 " + juce::String (above122) + ")",
           above122 == 0 && lift0Peak > 0 && lift0Peak <= 114 && lift1Peak >= lift0Peak && lift2Peak >= lift0Peak + 4);
}

} // namespace



void runN7FillSelfTests (const CheckFn& check)
{
    const auto& library = GrooveLibrary::shared();

    checkChorusHeadroom (check, library);
    checkRulesHeadroom (check);
    checkEndingPickup (check);
    checkElectronicRules (check, library);

    checkIntroFreeze (check, library);
    checkDropThins (check, library);
    checkBalladNoTomMetronome (check);
    checkOddMeterFillsOnGroups (check);
    checkFillBudget (check, library);
    checkNoCrashAfterDrop (check, library);
    checkUnmarkedRegionFills (check, library);

    checkInContextFillsHarvested (check, library);
    checkSongFillMotifReusesPalette (check, library);
    checkNoRecencyMutation (check, library);
    checkLiftEscalationHeadroom (check, library);
}

} // namespace kantus::tests
