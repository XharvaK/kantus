#include "tests/OddMeterSelfTests.h"

#include "engine/BandContext.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"

#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

/** A real BandContext for an odd meter, with the quarter-note bar model of 2H-A03:
    beatsPerBar is the numerator and beatUnit is 4 / denominator, so a 9/8 bar is
    4.5 quarter beats and a 5/4 bar is 5. */
BandContext oddContext (int numerator, int denominator, int bars)
{
    BandContext context;
    context.pocket.bpm = 120.0;
    context.pocket.beatsPerBar = numerator;
    context.pocket.beatUnit = 4.0 / static_cast<double> (denominator);
    context.pocket.humanize = 0.0;
    context.pocket.swing = 0.0;
    context.pocket.feel = 0.0;
    context.pocket.bandSeed = 4242;
    context.regionStartBar = 0;
    context.regionLengthBeats = static_cast<double> (bars) * context.beatsPerBar();
    return context;
}

DrummerRequest oddRequest (int bars, int legacyBeatsPerBar, double fills = 0.0)
{
    DrummerRequest request;
    request.style = "rock";
    request.bars = bars;
    request.beatsPerBar = legacyBeatsPerBar;
    request.bpm = 120.0;
    request.complexity = 0.5;
    request.intensity = 0.55;
    request.ghostAmount = 0.5;
    request.dynamics = 0.7;
    request.feel = 0.0;
    request.humanize = 0.0;
    request.swing = 0.0;
    request.fills = fills;
    request.seed = 4242;
    return request;
}

bool hasNoteAt (const std::vector<DrumNote>& notes, int pitch, double beat, double tolerance = 0.02)
{
    for (const auto& note : notes)
        if (note.pitch == pitch && std::abs (note.startBeats - beat) <= tolerance)
            return true;

    return false;
}

int countAt (const std::vector<DrumNote>& notes, int pitch, double beat, double tolerance = 0.02)
{
    int count = 0;

    for (const auto& note : notes)
        if (note.pitch == pitch && std::abs (note.startBeats - beat) <= tolerance)
            ++count;

    return count;
}

double velocityAt (const std::vector<DrumNote>& notes, int pitch, double beat, double tolerance = 0.02)
{
    double velocity = 0.0;

    for (const auto& note : notes)
        if (note.pitch == pitch && std::abs (note.startBeats - beat) <= tolerance)
            velocity = juce::jmax (velocity, static_cast<double> (note.velocity));

    return velocity;
}

/** The first bar of each variant: bar 0 is the first named grouping, bar 1 the second,
    so a region starting at bar 0 exposes both deterministically. */
constexpr int kBar0 = 0;
constexpr int kBar1 = 1;

} // namespace

void runOddMeterSelfTests (const CheckFn& check)
{
    // K-01: 9/8 is 4.5 quarter beats, grouped 2+2+2+3. The kick follows the group
    // starts, the backbeat lands on the last group, and nothing lands on a rounded
    // 5 beat bar line.
    {
        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        const auto notes = DrummerGenerator::generate (request, context);

        const double bar0 = 0.0;
        const bool groupKicks = hasNoteAt (notes, 36, bar0 + 0.0)
                                && hasNoteAt (notes, 36, bar0 + 1.0)
                                && hasNoteAt (notes, 36, bar0 + 2.0);
        const bool backbeat = hasNoteAt (notes, 38, bar0 + 3.0)
                              && ! hasNoteAt (notes, 38, bar0 + 1.0)
                              && ! hasNoteAt (notes, 38, bar0 + 4.0);
        const bool noRoundedBar = ! hasNoteAt (notes, 36, 5.0)
                                  && ! hasNoteAt (notes, 49, 5.0)
                                  && ! hasNoteAt (notes, 36, 9.0)
                                  && ! hasNoteAt (notes, 49, 9.0);

        check ("OddMeter_9_8KickAndSnareFollow2Plus2Plus2Plus3",
               groupKicks && backbeat && noRoundedBar);
        const int downbeatKickVelocity = static_cast<int> (velocityAt (notes, 36, 0.0));
        const int backbeatVelocity = static_cast<int> (velocityAt (notes, 38, 3.0));
        const int groupHatVelocity = static_cast<int> (velocityAt (notes, 42, 1.0));
        check ("OddMeter_9_8Measured (notes " + juce::String (static_cast<int> (notes.size()))
                   + ", kick " + juce::String (downbeatKickVelocity)
                   + ", snare " + juce::String (backbeatVelocity)
                   + ", hat " + juce::String (groupHatVelocity) + ")",
               downbeatKickVelocity > backbeatVelocity
               && backbeatVelocity > groupHatVelocity && groupHatVelocity > 0);
        check ("OddMeter_9_8GroupStartKickIsAccented",
               velocityAt (notes, 36, 0.0) > velocityAt (notes, 36, 1.0));
    }

    // K-01: the second 9/8 grouping, 3+2+2+2, is the odd bar of the region.
    {
        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        const auto notes = DrummerGenerator::generate (request, context);

        const double bar1 = 4.5;
        const bool groupKicks = hasNoteAt (notes, 36, bar1 + 0.0)
                                && hasNoteAt (notes, 36, bar1 + 1.5)
                                && hasNoteAt (notes, 36, bar1 + 2.5);
        const bool backbeat = hasNoteAt (notes, 38, bar1 + 3.5);

        check ("OddMeter_9_8SecondVariantFollows3Plus2Plus2Plus2", groupKicks && backbeat);
    }

    // K-01: 7/8 (legacy rounded to 4) must still follow 2+2+3 and 3+2+2, never 4/4.
    {
        const auto context = oddContext (7, 8, 2);
        auto request = oddRequest (2, 4);
        const auto notes = DrummerGenerator::generate (request, context);

        const bool firstVariant = hasNoteAt (notes, 36, 0.0)
                                  && hasNoteAt (notes, 36, 1.0)
                                  && hasNoteAt (notes, 38, 2.0)
                                  && ! hasNoteAt (notes, 38, 1.0)
                                  && ! hasNoteAt (notes, 38, 3.0);

        const double bar1 = 3.5;
        const bool secondVariant = hasNoteAt (notes, 36, bar1 + 0.0)
                                   && hasNoteAt (notes, 36, bar1 + 1.5)
                                   && hasNoteAt (notes, 38, bar1 + 2.5);

        check ("OddMeter_7_8FollowsGroupStartsNotFourFour", firstVariant && secondVariant);
    }

    // K-01: 5/4 3+2 and 2+3.
    {
        const auto context = oddContext (5, 4, 2);
        auto request = oddRequest (2, 5);
        const auto notes = DrummerGenerator::generate (request, context);

        const bool firstVariant = hasNoteAt (notes, 36, 0.0)
                                  && hasNoteAt (notes, 38, 3.0)
                                  && ! hasNoteAt (notes, 38, 1.0)
                                  && ! hasNoteAt (notes, 38, 4.0);

        const double bar1 = 5.0;
        const bool secondVariant = hasNoteAt (notes, 36, bar1 + 0.0)
                                   && hasNoteAt (notes, 38, bar1 + 2.0);

        check ("OddMeter_5_4Follows3Plus2And2Plus3", firstVariant && secondVariant);
    }

    // K-01: a fill ends exactly on the bar line and its crash lands on the next
    // downbeat, not on a rounded 5 beat bar.
    {
        const auto context = oddContext (9, 8, 5);
        auto request = oddRequest (5, 5, 1.0);
        const auto notes = DrummerGenerator::generate (request, context);

        const double bar3End = 4.0 * 4.5;
        const double bar4Start = bar3End;
        bool crashOnDownbeat = false;
        bool hitAfterFillEnd = false;

        for (const auto& note : notes)
        {
            if (std::abs (note.startBeats - bar4Start) <= 0.02 && note.pitch == request.crashNote)
                crashOnDownbeat = true;

            if (note.startBeats > bar3End + 0.02 && note.startBeats < bar4Start + 0.25)
                hitAfterFillEnd = true;
        }

        check ("OddMeter_FillEndsAtBarLineAndCrashLandsOnNextDownbeat",
               crashOnDownbeat && ! hitAfterFillEnd
               && ! hasNoteAt (notes, request.crashNote, 20.0));
    }

    // K-01: same seed and context give the identical event hash.
    {
        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        const auto first = DrummerGenerator::generate (request, context);
        const auto second = DrummerGenerator::generate (request, context);

        check ("OddMeter_DrummerIsDeterministic",
               ! first.empty() && first.size() == second.size()
               && DrummerGenerator::goldenHash (first) == DrummerGenerator::goldenHash (second));
    }

    // K-01: zero corpus choice and zero rock fallback in an odd meter, even for a style
    // without a dedicated profile. Both named groupings are reachable and named.
    {
        const auto variants = meters::groupingVariants (9, 8);
        const bool twoVariants = variants.size() == 2
                                 && meters::groupingName (9, 8, 0) == "2+2+2+3"
                                 && meters::groupingName (9, 8, 1) == "3+2+2+2";
        check ("OddMeter_9_8BothGroupingsAreRepresentable", twoVariants);

        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        request.style = "polka";
        const auto notes = DrummerGenerator::generate (request, context);
        const auto info = DrummerGenerator::lastGenerationInfo();

        juce::String corpusReason;
        const bool corpusRefused = ! DrumGrooveEngine::canServe (request, context,
                                                                 GrooveLibrary::shared(),
                                                                 &corpusReason);
        check ("OddMeter_NoCorpusNoRockFallbackForUnknownStyle",
               ! notes.empty() && info.oddMeter && ! info.corpusTablesUsed
               && ! info.rockFallback && info.fallbackWarning.isEmpty()
               && info.rulesProfile == "oddMeter"
               && std::abs (info.barLengthBeats - 4.5) < 1.0e-9
               && corpusRefused && corpusReason.contains ("odd meter"));
    }
}

} // namespace kantus::tests
