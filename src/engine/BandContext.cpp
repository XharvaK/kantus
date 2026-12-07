#include "engine/BandContext.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace kantus {

//==============================================================================
namespace players {

std::uint32_t mix32 (std::uint32_t value) noexcept
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

std::uint32_t hash (std::uint32_t seed, std::uint32_t a, std::uint32_t b, std::uint32_t c) noexcept
{
    auto h = mix32 (seed ^ 0x9e3779b9U);
    h = mix32 (h ^ (a + 0x85ebca6bU));
    h = mix32 (h ^ (b + 0xc2b2ae35U));
    h = mix32 (h ^ (c + 0x27d4eb2fU));
    return h;
}

double unit (std::uint32_t seed, std::uint32_t a, std::uint32_t b, std::uint32_t c) noexcept
{
    return static_cast<double> (hash (seed, a, b, c)) / 4294967296.0;
}

double normal (std::uint32_t seed, std::uint32_t a, std::uint32_t b, std::uint32_t c) noexcept
{
    // Irwin Hall with four uniforms: variance 4/12, so scale by sqrt(3).
    double sum = 0.0;

    for (std::uint32_t k = 0; k < 4; ++k)
        sum += unit (seed ^ (0x51ed2701U * (k + 1)), a, b, c);

    return juce::jlimit (-3.0, 3.0, (sum - 2.0) * 1.7320508075688772);
}

double white (std::uint32_t seed, std::uint32_t tagValue, std::int64_t t16) noexcept
{
    return normal (seed, tagValue, static_cast<std::uint32_t> (juce::jmax<juce::int64> (0, t16)));
}

double pink (std::uint32_t seed, std::uint32_t tagValue, std::int64_t t16) noexcept
{
    constexpr int kOctaves = 6;
    const auto step = juce::jmax<juce::int64> (0, t16);
    double sum = 0.0;

    for (int k = 0; k < kOctaves; ++k)
        sum += normal (seed, tagValue, static_cast<std::uint32_t> (k),
                       static_cast<std::uint32_t> (step >> k));

    return sum / std::sqrt (static_cast<double> (kOctaves));
}

std::uint32_t stream (std::uint32_t seed, std::uint32_t facet) noexcept
{
    return hash (seed, facet, 0x5eedU, 0x0f1cU);
}

std::uint32_t tag (const char* text) noexcept
{
    std::uint32_t h = 2166136261U;

    if (text != nullptr)
        for (const char* p = text; *p != 0; ++p)
            h = (h ^ static_cast<std::uint8_t> (*p)) * 16777619U;

    return h;
}

int stepIndex (double beat, int stepsPerBeat) noexcept
{
    return static_cast<int> (std::llround (beat * static_cast<double> (stepsPerBeat)));
}

} // namespace players

//==============================================================================
namespace {

double humanizePower (double humanize) noexcept
{
    return std::pow (juce::jlimit (0.0, 1.0, humanize), 1.5);
}

} // namespace

double sigmaKickMs (double humanize) noexcept
{
    return 1.0 + 5.0 * humanizePower (humanize);
}

double sigmaSnareMs (double humanize) noexcept
{
    return 0.8 + 4.0 * humanizePower (humanize);
}

double sigmaHatMs (double humanize) noexcept
{
    return 0.7 * sigmaKickMs (humanize);
}

double sigmaBassMs (double humanize) noexcept
{
    return 1.0 + 4.0 * humanizePower (humanize);
}

double sigmaKeysMs (double humanize) noexcept
{
    return 1.0 + 3.0 * humanizePower (humanize);
}

double BandContext::residualMs (const juce::String& piece, std::int64_t t16) const noexcept
{
    // Start values from R20 S2, UNVERIFIED tuning; the Owner A/B decides.
    constexpr double whiteWeight = 0.6;
    constexpr double pinkWeight = 0.8;

    double sigma = 0.0;

    if (piece == "kick")
        sigma = sigmaKickMs (pocket.humanize);
    else if (piece == "snare")
        sigma = sigmaSnareMs (pocket.humanize);
    else if (piece == "hat")
        sigma = sigmaHatMs (pocket.humanize);
    else if (piece == "bass")
        sigma = sigmaBassMs (pocket.humanize);
    else if (piece == "keys")
        sigma = sigmaKeysMs (pocket.humanize);
    else
        return 0.0;

    const auto pieceTag = players::tag (piece.toRawUTF8());
    const auto pieceSeed = players::stream (pocket.bandSeed, pieceTag);
    const double mixed = whiteWeight * players::white (pieceSeed, players::tag ("w"), t16)
                         + pinkWeight * players::pink (pieceSeed, players::tag ("p"), t16);
    const double residual = sigma * mixed;

    if (piece == "snare")
        return juce::jlimit (-4.0, 10.0, residual); // R20 S2: late allowed more than early

    // 2H-A11: the non snare body stays inside +/-18 ms (UNVERIFIED limit, Owner A/B).
    return juce::jlimit (-18.0, 18.0, residual);
}

//==============================================================================
juce::String playerEventsToCanonicalText (const std::vector<PlayerEvent>& events)
{
    juce::String text;
    text.preallocateBytes (events.size() * 48);

    for (const auto& e : events)
    {
        text << static_cast<int> (e.kind) << "|" << e.pitch << "|"
             << static_cast<juce::int64> (std::llround (e.startBeats * 100000.0)) << "|"
             << static_cast<juce::int64> (std::llround (e.lengthBeats * 100000.0)) << "|"
             << e.velocity << "|" << e.value << "|" << e.channel << "|" << e.articulation << "\n";
    }

    return text;
}

juce::String playerEventsHash (const std::vector<PlayerEvent>& events)
{
    static constexpr char digits[] = "0123456789abcdef";
    const auto text = playerEventsToCanonicalText (events);
    const auto* bytes = reinterpret_cast<const unsigned char*> (text.toRawUTF8());
    const auto numBytes = text.getNumBytesAsUTF8();

    std::uint64_t h = 14695981039346656037ULL;

    for (std::size_t i = 0; i < numBytes; ++i)
    {
        h ^= static_cast<std::uint64_t> (bytes[i]);
        h *= 1099511628211ULL;
    }

    juce::String hex;

    for (int shift = 60; shift >= 0; shift -= 4)
        hex += juce::String::charToString (static_cast<juce::juce_wchar> (digits[(h >> shift) & 0xfu]));

    return hex;
}

//==============================================================================
bool ChordSpan::hasInterval (int semitones) const noexcept
{
    const int wanted = ((semitones % 12) + 12) % 12;

    for (int i : intervals)
        if (((i % 12) + 12) % 12 == wanted)
            return true;

    return false;
}

int ChordSpan::third() const noexcept
{
    if (hasInterval (4)) return 4;
    if (hasInterval (3)) return 3;
    return -1;
}

int ChordSpan::fifth() const noexcept
{
    if (hasInterval (7)) return 7;
    if (hasInterval (6) && third() == 3) return 6;
    if (hasInterval (8) && third() == 4) return 8;
    return 7;
}

int ChordSpan::seventh() const noexcept
{
    if (hasInterval (10)) return 10;
    if (hasInterval (11)) return 11;
    if (hasInterval (9) && hasInterval (6) && third() == 3) return 9;
    return -1;
}

std::vector<int> ChordSpan::pitchClasses() const
{
    std::vector<int> result;

    for (int i : intervals)
    {
        const int pc = (((rootPc + i) % 12) + 12) % 12;

        if (std::find (result.begin(), result.end(), pc) == result.end())
            result.push_back (pc);
    }

    if (result.empty())
        result.push_back (rootPc);

    return result;
}

//==============================================================================
namespace meters {

int groupingVariantCount (int numerator, int denominator) noexcept
{
    return static_cast<int> (groupingVariants (numerator, denominator).size());
}

std::vector<std::vector<double>> groupingVariants (int numerator, int denominator)
{
    // Group starts in quarter note beats. The default grouping is the first entry, the
    // alternate (where the spec names one) is the second. A bar uses the default unless a
    // caller asks for the alternate by name (spec 45 Part C); the bar parity never picks it.
    if (denominator == 8 && numerator == 5)
        return { { 0.0, 1.5 },                  // 3+2 eighths
                 { 0.0, 1.0 } };                // 2+3

    if (denominator == 8 && numerator == 7)
        return { { 0.0, 1.0, 2.0 },             // 2+2+3
                 { 0.0, 1.5, 2.5 } };           // 3+2+2

    if (denominator == 8 && numerator == 9)
        return { { 0.0, 1.0, 2.0, 3.0 },        // 2+2+2+3
                 { 0.0, 1.5, 2.5, 3.5 } };      // 3+2+2+2

    if (denominator == 8 && numerator == 11)
        return { { 0.0, 1.0, 2.0, 3.5, 4.5 },   // 2+2+3+2+2
                 { 0.0, 1.5, 2.5, 3.5, 4.5 } }; // 3+2+2+2+2

    if (denominator == 8 && numerator == 13)
        return { { 0.0, 1.5, 3.0, 4.5, 5.5 } }; // 3+3+3+2+2, no alternate

    if (denominator == 4 && numerator == 5)
        return { { 0.0, 3.0 },                  // 3+2
                 { 0.0, 2.0 } };                // 2+3

    if (denominator == 4 && numerator == 7)
        return { { 0.0, 4.0 },                  // 4+3
                 { 0.0, 3.0 } };                // 3+4

    if (denominator == 4 && numerator == 4)
        return { { 0.0, 1.0, 2.0, 3.0 } };      // four quarter pulses, 2+2+2+2 eighths

    if (denominator == 4 && numerator == 3)
        return { { 0.0, 1.0, 2.0 } };           // three quarter pulses

    if (denominator == 8 && numerator == 6)
        return { { 0.0, 1.5, 3.0 } };           // 3+3 eighths

    if (denominator == 8 && numerator == 12)
        return { { 0.0, 3.0 } };                // two dotted half groups, 6+6 eighths

    return {};
}

bool isAsymmetric (int numerator, int denominator)
{
    // The default grouping's group lengths, the last group running to the end of the bar. A
    // grouping whose lengths are all equal (4/4, 3/4, 6/8, 12/8) is a regular meter.
    const auto variants = groupingVariants (numerator, denominator);

    if (variants.empty())
        return false;

    const double barLength = static_cast<double> (numerator) * 4.0 / static_cast<double> (denominator);
    std::vector<double> starts;

    for (double start : variants.front())
        if (start < barLength - 1.0e-9)
            starts.push_back (start);

    if (starts.size() < 2)
        return false;

    const double first = starts[1] - starts[0];

    for (std::size_t i = 0; i < starts.size(); ++i)
    {
        const double end = i + 1 < starts.size() ? starts[i + 1] : barLength;

        if (std::abs ((end - starts[i]) - first) > 1.0e-9)
            return true;
    }

    return false;
}

juce::String groupingName (int numerator, int denominator, int variant)
{
    if (denominator == 8 && numerator == 5)
        return variant == 1 ? "2+3" : "3+2";

    if (denominator == 8 && numerator == 7)
        return variant == 1 ? "3+2+2" : "2+2+3";

    if (denominator == 8 && numerator == 9)
        return variant == 1 ? "3+2+2+2" : "2+2+2+3";

    if (denominator == 8 && numerator == 11)
        return variant == 1 ? "3+2+2+2+2" : "2+2+3+2+2";

    if (denominator == 8 && numerator == 13)
        return "3+3+3+2+2";

    if (denominator == 4 && numerator == 5)
        return variant == 1 ? "2+3" : "3+2";

    if (denominator == 4 && numerator == 7)
        return variant == 1 ? "3+4" : "4+3";

    if (denominator == 4 && numerator == 4)
        return "2+2+2+2";

    if (denominator == 4 && numerator == 3)
        return "3";

    if (denominator == 8 && numerator == 6)
        return "3+3";

    if (denominator == 8 && numerator == 12)
        return "6+6";

    return {};
}

juce::String signatureId (int numerator, int denominator)
{
    return juce::String (numerator) + "/" + juce::String (denominator);
}

} // namespace meters

//==============================================================================
int BandContext::numBars() const noexcept
{
    return juce::jmax (1, static_cast<int> (std::ceil (regionLengthBeats / beatsPerBar() - 1.0e-6)));
}

int BandContext::barOf (double beat) const noexcept
{
    return juce::jmax (0, static_cast<int> (std::floor ((beat + 1.0e-6) / beatsPerBar())));
}

std::vector<double> BandContext::groupStartsRelative (int bar) const
{
    if (bar < 0)
        return {};

    if (pocket.groupStarts.empty())
    {
        // A hand built context (a test, an old receipt, a region built before the builder
        // filled the grouping) still has a meter, so it answers with the meter's default
        // grouping, the same one the builder stores for every bar.
        if (! isOddMeter())
            return {};

        const auto variants = meters::groupingVariants (pocket.beatsPerBar, meterDenominator());

        if (variants.empty())
            return {};

        return variants.front();
    }

    const auto index = static_cast<std::size_t> (bar) % pocket.groupStarts.size();
    return pocket.groupStarts[index];
}

std::vector<double> BandContext::groupStartsInBar (int bar) const
{
    std::vector<double> result;
    const auto relative = groupStartsRelative (bar);
    const double start = barStart (bar);
    result.reserve (relative.size());

    for (double group : relative)
        result.push_back (start + group);

    return result;
}

bool BandContext::isGroupStart (double beat, double tolerance) const noexcept
{
    const int bar = barOf (beat);

    if (groupStartsRelative (bar).empty())
        return false;

    for (double group : groupStartsRelative (bar))
        if (std::abs (beat - (barStart (bar) + group)) <= tolerance)
            return true;

    return false;
}

double BandContext::nextGroupStartAtOrAfter (double beat, double tolerance) const noexcept
{
    const int firstBar = barOf (beat);

    if (groupStartsRelative (firstBar).empty())
        return beat;

    for (int bar = firstBar; bar <= firstBar + 1; ++bar)
    {
        for (double group : groupStartsRelative (bar))
        {
            const double absolute = barStart (bar) + group;

            if (absolute >= beat - tolerance)
                return absolute;
        }
    }

    return barStart (firstBar + 1);
}

ChordSpan BandContext::tonicChord (double start, double end) const
{
    ChordSpan c;
    c.startBeat = start;
    c.endBeat = end;
    c.rootPc = keyRootPc;
    c.bassPc = -1;
    c.intervals = keyIsMinor ? std::vector<int> { 0, 3, 7 } : std::vector<int> { 0, 4, 7 };
    static const char* names[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    c.symbol = juce::String (names[((keyRootPc % 12) + 12) % 12]) + (keyIsMinor ? "m" : "");
    c.synthesized = true;
    return c;
}

void BandContext::fillNoChordSpans()
{
    for (std::size_t i = 0; i < chords.size(); ++i)
    {
        if (! chords[i].noChord)
            continue;

        const ChordSpan* source = nullptr;

        for (std::size_t j = i; j-- > 0 && source == nullptr;)
            if (! chords[j].noChord)
                source = &chords[j];

        for (std::size_t j = i + 1; j < chords.size() && source == nullptr; ++j)
            if (! chords[j].noChord)
                source = &chords[j];

        const ChordSpan filler = source != nullptr ? *source
                                                   : tonicChord (chords[i].startBeat, chords[i].endBeat);
        chords[i].rootPc = filler.rootPc;
        chords[i].bassPc = filler.bassPc;
        chords[i].intervals = filler.intervals;
    }

    if (hasNextChord && nextChord.noChord)
    {
        const ChordSpan* source = nullptr;

        for (auto it = chords.rbegin(); it != chords.rend() && source == nullptr; ++it)
            if (! it->noChord)
                source = &*it;

        const ChordSpan filler = source != nullptr ? *source
                                                   : tonicChord (nextChord.startBeat, nextChord.endBeat);
        nextChord.rootPc = filler.rootPc;
        nextChord.bassPc = filler.bassPc;
        nextChord.intervals = filler.intervals;
    }
}

void BandContext::dropRestNotes (std::vector<PlayerEvent>& events) const
{
    for (const auto& span : chords)
    {
        if (! span.noChord)
            continue;

        const double from = span.startBeat;
        const double to = span.endBeat;

        for (auto& event : events)
            if (event.isNote() && event.startBeats < from - 1.0e-6 && event.endBeats() > from + 1.0e-6)
                event.lengthBeats = from - event.startBeats;

        events.erase (std::remove_if (events.begin(), events.end(),
                                      [from, to] (const PlayerEvent& event)
                                      {
                                          return event.isNote()
                                                 && event.startBeats >= from - 1.0e-6
                                                 && event.startBeats < to - 1.0e-6;
                                      }),
                      events.end());
    }
}

void BandContext::normalise()
{
    std::vector<ChordSpan> sorted;

    for (auto c : chords)
    {
        c.startBeat = juce::jmax (0.0, c.startBeat);
        c.endBeat = juce::jmin (regionLengthBeats, c.endBeat);

        if (c.endBeat - c.startBeat > 1.0e-6)
            sorted.push_back (std::move (c));
    }

    std::stable_sort (sorted.begin(), sorted.end(),
                      [] (const ChordSpan& a, const ChordSpan& b) { return a.startBeat < b.startBeat; });

    std::vector<ChordSpan> filled;
    double cursor = 0.0;

    for (auto& c : sorted)
    {
        if (c.startBeat < cursor - 1.0e-6)
            c.startBeat = cursor; // overlapping chords: the earlier one wins until it ends

        if (c.endBeat - c.startBeat <= 1.0e-6)
            continue;

        if (c.startBeat > cursor + 1.0e-6)
            filled.push_back (tonicChord (cursor, c.startBeat));

        cursor = c.endBeat;
        filled.push_back (c);
    }

    if (cursor < regionLengthBeats - 1.0e-6)
        filled.push_back (tonicChord (cursor, regionLengthBeats));

    chords = std::move (filled);

    // Nothing known after the region: assume it repeats, so the turn leads back to its start.
    if (! hasNextChord && ! chords.empty())
    {
        nextChord = chords.front();
        nextChord.synthesized = true;
        hasNextChord = true;
    }

    if (hasNextChord)
    {
        const double length = juce::jmax (0.25, nextChord.endBeat - nextChord.startBeat);
        nextChord.startBeat = regionLengthBeats;
        nextChord.endBeat = regionLengthBeats + juce::jmin (length, beatsPerBar());
    }

    std::stable_sort (sections.begin(), sections.end(),
                      [] (const SectionSpan& a, const SectionSpan& b) { return a.startBeat < b.startBeat; });
    std::stable_sort (followRhythm.begin(), followRhythm.end(),
                      [] (const RhythmOnset& a, const RhythmOnset& b) { return a.beat < b.beat; });
}

const ChordSpan& BandContext::chordAt (double beat) const noexcept
{
    static const ChordSpan fallback {};

    if (chords.empty())
        return fallback;

    for (const auto& c : chords)
        if (beat >= c.startBeat - 1.0e-6 && beat < c.endBeat - 1.0e-6)
            return c;

    return beat < chords.front().startBeat ? chords.front() : chords.back();
}

const ChordSpan* BandContext::chordAfter (double beat) const noexcept
{
    for (std::size_t i = 0; i < chords.size(); ++i)
        if (beat >= chords[i].startBeat - 1.0e-6 && beat < chords[i].endBeat - 1.0e-6)
            return i + 1 < chords.size() ? &chords[i + 1] : nullptr;

    return nullptr;
}

const ChordSpan& BandContext::chordForAnticipation (double beat, double lookaheadBeats) const noexcept
{
    const auto& current = chordAt (beat);

    if (const auto* next = chordAfter (beat))
        if (next->startBeat > beat + 1.0e-6 && next->startBeat <= beat + lookaheadBeats + 1.0e-6)
            return *next;

    return current;
}

std::vector<double> BandContext::chordChangeBeats() const
{
    std::vector<double> beats;

    for (std::size_t i = 1; i < chords.size(); ++i)
    {
        const bool samePitch = chords[i].rootPc == chords[i - 1].rootPc
                            && chords[i].bassPc == chords[i - 1].bassPc
                            && chords[i].intervals == chords[i - 1].intervals;

        if (! samePitch)
            beats.push_back (chords[i].startBeat);
    }

    return beats;
}

bool BandContext::chordChangesAt (double beat, double toleranceBeats) const noexcept
{
    for (std::size_t i = 1; i < chords.size(); ++i)
        if (std::abs (chords[i].startBeat - beat) <= toleranceBeats)
            return true;

    return false;
}

//==============================================================================
namespace {

/** The role of one bar of a section, by its place in the section (spec 48 section 0.3). */
PhraseRole phraseRoleInSection (int barInSection, int length) noexcept
{
    if (length <= 3)
        return barInSection == length - 1 ? PhraseRole::smallFill : PhraseRole::anchor;

    if (barInSection == length - 1)
        return length >= 8 ? PhraseRole::bigFill : PhraseRole::smallFill;

    if (((barInSection + 1) % 8 + 8) % 8 == 0)
        return PhraseRole::bigFill;

    switch (((barInSection % 4) + 4) % 4)
    {
        case 2:  return PhraseRole::varied;
        case 3:  return PhraseRole::smallFill;
        default: return PhraseRole::anchor;
    }
}

} // namespace

std::vector<PhraseBar> BandContext::phrasePlan() const
{
    const int bars = numBars();
    const double barLength = beatsPerBar();
    const auto seed = pocket.bandSeed;
    std::vector<PhraseBar> plan (static_cast<std::size_t> (bars));

    for (int bar = 0; bar < bars; ++bar)
    {
        auto& entry = plan[static_cast<std::size_t> (bar)];
        const double start = barStart (bar);
        const int absBar = regionStartBar + bar;
        int sectionLength = bars;

        if (sections.empty())
        {
            // No markers: the whole region is one section.
            entry.sectionIndex = 0;
            entry.barInSection = bar;
            entry.role = phraseRoleInSection (bar, bars);
        }
        else if (const SectionSpan* section = sectionAt (start))
        {
            entry.sectionIndex = static_cast<int> (section - sections.data());

            if (section->firstBar >= 0 && section->bars > 0)
            {
                entry.barInSection = absBar - section->firstBar;
                sectionLength = section->bars;
                entry.role = phraseRoleInSection (entry.barInSection, sectionLength);
            }
            else
            {
                entry.barInSection = static_cast<int> (std::lround ((start - section->startBeat) / barLength));
                sectionLength = juce::jmax (1, static_cast<int> (std::lround ((section->endBeat - section->startBeat) / barLength)));
                entry.role = phraseRoleInSection (entry.barInSection, sectionLength);
            }
        }
        else
        {
            // A bar no marker covers plays as an anchor of its own.
            entry.sectionIndex = -1;
            entry.barInSection = 0;
            entry.role = PhraseRole::anchor;
        }

        // N7B: the covering section's role, and whether this bar ends its section.
        if (entry.sectionIndex >= 0 && ! sections.empty())
            entry.sectionRole = sections[static_cast<std::size_t> (entry.sectionIndex)].role;

        entry.isSectionEnd = entry.sectionIndex >= 0
                             && (entry.barInSection == sectionLength - 1 || (bar == bars - 1 && regionEndsAtSectionChange));

        if (entry.sectionIndex >= 0)
        {
            // Keyed by the section's absolute first bar, not its index here, so a section that a meter
            // change splits into two regions keeps one figure in both. N4: every bar of the section
            // carries its parity key, so varied bars can find the figure they change.
            const auto* figureSection = sections.empty() ? nullptr : &sections[static_cast<std::size_t> (entry.sectionIndex)];
            const int sectionStartBar = figureSection == nullptr ? regionStartBar
                                        : (figureSection->firstBar >= 0 ? figureSection->firstBar
                                                                        : regionStartBar + static_cast<int> (std::lround (figureSection->startBeat / barLength)));
            const auto keyBar = static_cast<std::uint32_t> (sectionStartBar);
            const auto parity = static_cast<std::uint32_t> (((entry.barInSection % 2) + 2) % 2);
            entry.anchorKey = players::hash (seed, players::tag ("phrase.figure"), keyBar, parity);
        }

        if (entry.role == PhraseRole::anchor && entry.sectionIndex >= 0)
            entry.figureKey = entry.anchorKey;
        else
            entry.figureKey = players::hash (seed, players::tag ("phrase.bar"), static_cast<std::uint32_t> (absBar));
    }

    // N7B: the direction of each section end, from the energy of the section after it.
    for (int bar = 0; bar < bars; ++bar)
    {
        auto& entry = plan[static_cast<std::size_t> (bar)];

        if (! entry.isSectionEnd)
            continue;

        if (holdsSongEnd && bar == bars - 1)
        {
            entry.direction = TransitionDirection::end;
            continue;
        }

        double nextEnergy = -1.0;

        if (bar + 1 < bars)
        {
            if (const SectionSpan* next = sectionAt (barStart (bar + 1)))
                nextEnergy = next->energy;
        }
        else
        {
            nextEnergy = nextSectionEnergy;
        }

        if (nextEnergy < 0.0 || entry.sectionIndex < 0 || sections.empty())
            continue;

        const double change = nextEnergy - sections[static_cast<std::size_t> (entry.sectionIndex)].energy;

        if (change >= 0.15 - 1.0e-9)
            entry.direction = TransitionDirection::lift;
        else if (change <= -0.15 + 1.0e-9)
            entry.direction = TransitionDirection::drop;
    }

    return plan;
}

bool BandContext::crashAllowedInBar (const std::vector<PhraseBar>& plan, int bar) const noexcept
{
    if (bar < 0 || static_cast<std::size_t> (bar) >= plan.size())
        return false;

    // N7B: no crash on the bar after a drop, and none on a region's first bar when the section it enters is a
    // drop from the section before (the previous region's energy).
    if (bar > 0 && plan[static_cast<std::size_t> (bar - 1)].direction == TransitionDirection::drop)
        return false;

    if (bar == 0 && previousSectionEnergy >= 0.0 && ! sections.empty()
        && sections.front().energy - previousSectionEnergy <= -0.15 + 1.0e-9)
        return false;

    const auto& entry = plan[static_cast<std::size_t> (bar)];

    if (entry.barInSection == 0)
        return true;

    if (bar > 0 && plan[static_cast<std::size_t> (bar - 1)].role == PhraseRole::bigFill)
        return true;

    return holdsSongEnd && bar == numBars() - 1;
}

juce::String BandContext::phraseRoleId (PhraseRole role)
{
    switch (role)
    {
        case PhraseRole::anchor:    return "anchor";
        case PhraseRole::varied:    return "varied";
        case PhraseRole::smallFill: return "smallFill";
        case PhraseRole::bigFill:   return "bigFill";
    }

    return "anchor";
}

const SectionSpan* BandContext::sectionAt (double beat) const noexcept
{
    for (const auto& s : sections)
        if (beat >= s.startBeat - 1.0e-6 && beat < s.endBeat - 1.0e-6)
            return &s;

    return nullptr;
}

double BandContext::energyAt (double beat) const noexcept
{
    const auto* section = sectionAt (beat);
    double energy = section != nullptr ? section->energy : 0.5;

    const int bar = barOf (beat);

    if (isTransitionBar (bar))
    {
        // Build into the next section: up to +0.12 across the transition bar.
        const double progress = juce::jlimit (0.0, 1.0, (beat - barStart (bar)) / beatsPerBar());
        energy += 0.12 * progress;
    }

    return juce::jlimit (0.0, 1.0, energy);
}

bool BandContext::isTransitionBar (int bar) const noexcept
{
    const double barEnd = barStart (bar + 1);

    if (bar == numBars() - 1 && regionEndsAtSectionChange)
        return true;

    for (std::size_t i = 1; i < sections.size(); ++i)
        if (std::abs (sections[i].startBeat - barEnd) < 0.5 && sections[i].role != sections[i - 1].role)
            return true;

    return false;
}

bool BandContext::isSectionStartBar (int bar) const noexcept
{
    if (bar == 0 && previousRegionEndedWithFill)
        return true;

    const double start = barStart (bar);

    for (const auto& s : sections)
        if (std::abs (s.startBeat - start) < 0.5)
            return true;

    return false;
}

namespace {

/** The lowercase letter words of a section name: "Pre-Chorus 2" gives "pre" and "chorus". */
std::vector<std::string> letterWordsOf (const juce::String& markerName)
{
    std::vector<std::string> words;
    std::string word;

    for (const char c : markerName.toLowerCase().toStdString())
    {
        if (c >= 'a' && c <= 'z')
        {
            word.push_back (c);
            continue;
        }

        if (! word.empty())
            words.push_back (word);

        word.clear();
    }

    if (! word.empty())
        words.push_back (word);

    return words;
}

/** True when a word equals the role word exactly. */
bool hasWord (const std::vector<std::string>& words, const char* exact)
{
    return std::find (words.begin(), words.end(), std::string (exact)) != words.end();
}

/** True when a word starts with the stem. Stems are four or more letters, so a short word
    such as "end" or "tag" never matches a longer word by accident. */
bool hasWordStarting (const std::vector<std::string>& words, const char* stem)
{
    for (const auto& word : words)
        if (word.size() >= std::strlen (stem) && word.compare (0, std::strlen (stem), stem) == 0)
            return true;

    return false;
}

} // namespace

SectionRole BandContext::roleForName (const juce::String& markerName) noexcept
{
    // Role words match anywhere in the name, in this order: a name with a pre-chorus word is a
    // pre-chorus even when it also says chorus. Build and lift lead into the chorus, so they
    // read as pre-chorus; drop and riff are chorus-level energy.
    const auto words = letterWordsOf (markerName);

    if (hasWord (words, "prechorus") || (hasWord (words, "pre") && (hasWord (words, "chorus") || words.size() == 1)))
        return SectionRole::preChorus;
    if (hasWord (words, "postchorus") || hasWord (words, "post"))
        return SectionRole::postChorus;
    if (hasWordStarting (words, "intro"))
        return SectionRole::intro;
    if (hasWordStarting (words, "outro") || hasWordStarting (words, "ending") || hasWord (words, "end")
        || hasWord (words, "coda") || hasWord (words, "tag"))
        return SectionRole::outro;
    if (hasWordStarting (words, "breakdown") || hasWordStarting (words, "break") || hasWordStarting (words, "interlude"))
        return SectionRole::breakdown;
    if (hasWordStarting (words, "build") || hasWordStarting (words, "lift"))
        return SectionRole::preChorus;
    if (hasWordStarting (words, "drop"))
        return SectionRole::chorus;
    if (hasWordStarting (words, "chorus") || hasWordStarting (words, "refrain") || hasWordStarting (words, "hook")
        || hasWordStarting (words, "finale") || hasWordStarting (words, "blast") || hasWordStarting (words, "riff")
        || hasWord (words, "c"))
        return SectionRole::chorus;
    if (hasWordStarting (words, "bridge") || hasWordStarting (words, "middle") || hasWordStarting (words, "dance"))
        return SectionRole::bridge;
    if (hasWordStarting (words, "solo") || hasWordStarting (words, "instrumental"))
        return SectionRole::solo;
    if (hasWordStarting (words, "verse") || hasWordStarting (words, "head") || hasWordStarting (words, "theme")
        || hasWordStarting (words, "strophe") || hasWord (words, "v"))
        return SectionRole::verse;

    return SectionRole::generic;
}

bool BandContext::drummerRestsIntro (const juce::String& style) noexcept
{
    const auto id = style.trim().toLowerCase();
    return id == "pop" || id == "turkishpop" || id == "ballad";
}

double BandContext::levelForEnergy (double energy) noexcept
{
    // 74 at energy 0.30, 112 at 0.90: 38 velocity points over 0.60 of energy.
    return juce::jlimit (40.0, 120.0, 74.0 + (energy - 0.30) * (38.0 / 0.60));
}

double BandContext::drumLevelAt (int bar) const noexcept
{
    if (bar >= 0 && static_cast<std::size_t> (bar) < decisions.drumBarVelocity.size())
        return juce::jmax (0.0, decisions.drumBarVelocity[static_cast<std::size_t> (bar)]);

    return 0.0;
}

double BandContext::energyVelocityOffset (int bar) const noexcept
{
    return levelForEnergy (energyAt (barStart (bar) + 0.01)) - levelForEnergy (0.50);
}

double BandContext::defaultEnergy (SectionRole role) noexcept
{
    switch (role)
    {
        case SectionRole::intro:      return 0.30;
        case SectionRole::verse:      return 0.45;
        case SectionRole::preChorus:  return 0.62;
        case SectionRole::chorus:     return 0.85;
        case SectionRole::postChorus: return 0.75;
        case SectionRole::bridge:     return 0.55;
        case SectionRole::solo:       return 0.80;
        case SectionRole::breakdown:  return 0.25;
        case SectionRole::outro:      return 0.40;
        case SectionRole::generic:    break;
    }

    return 0.5;
}

juce::String BandContext::roleId (SectionRole role)
{
    switch (role)
    {
        case SectionRole::intro:      return "intro";
        case SectionRole::verse:      return "verse";
        case SectionRole::preChorus:  return "preChorus";
        case SectionRole::chorus:     return "chorus";
        case SectionRole::postChorus: return "postChorus";
        case SectionRole::bridge:     return "bridge";
        case SectionRole::solo:       return "solo";
        case SectionRole::breakdown:  return "breakdown";
        case SectionRole::outro:      return "outro";
        case SectionRole::generic:    break;
    }

    return "generic";
}

//==============================================================================
double BandContext::swungBeat (double straightBeat) const noexcept
{
    const double swing = juce::jlimit (0.0, 1.0, pocket.swing);

    if (swing <= 0.0)
        return straightBeat;

    const double grid = pocket.swingSixteenths ? 0.25 : 0.5;   // one swung pair spans 2 * grid
    const double pair = grid * 2.0;
    const double delay = swing * grid / 3.0;                   // off position moves this far
    const double pairStart = std::floor ((straightBeat + 1.0e-9) / pair) * pair;
    const double inPair = straightBeat - pairStart;
    const double split = grid + delay;

    if (inPair < grid)
        return pairStart + inPair * (split / grid);

    return pairStart + split + (inPair - grid) * ((pair - split) / grid);
}

double BandContext::sharedDriftMs (int bar, double beatInBar) const noexcept
{
    constexpr double phi = 0.54;
    const double sigma = 2.0 + 6.0 * juce::jlimit (0.0, 1.0, pocket.humanize);
    const double innovation = std::sqrt (1.0 - phi * phi);
    const int stepsPerBar = juce::jmax (1, pocket.beatsPerBar) * 4;
    const auto seed = players::stream (pocket.bandSeed, players::tag ("bandDrift"));

    // Stationary start for one bar, then step the chain through its 16ths.
    auto runBar = [&] (int absoluteBar, double startValue, int steps)
    {
        double x = startValue;

        for (int k = 1; k <= steps; ++k)
            x = phi * x + innovation * sigma
                    * players::normal (seed, static_cast<std::uint32_t> (absoluteBar + 100000),
                                       static_cast<std::uint32_t> (k));

        return x;
    };

    const int absoluteBar = regionStartBar + bar;

    // Bar anchor: half a fresh stationary draw, half the previous bar's end state,
    // so bars join smoothly without recursing to the start of the song.
    const double previousStart = sigma * players::normal (seed, static_cast<std::uint32_t> (absoluteBar + 99999), 0u);
    const double previousEnd = runBar (absoluteBar - 1, previousStart, stepsPerBar);
    const double fresh = sigma * players::normal (seed, static_cast<std::uint32_t> (absoluteBar + 100000), 0u);
    const double anchor = 0.5 * fresh + 0.5 * previousEnd;

    const double stepPosition = juce::jlimit (0.0, static_cast<double> (stepsPerBar), beatInBar * 4.0);
    const int lower = static_cast<int> (std::floor (stepPosition));
    const double frac = stepPosition - lower;

    const double a = runBar (absoluteBar, anchor, lower);
    if (frac <= 1.0e-9)
        return a;

    const double b = phi * a + innovation * sigma
                         * players::normal (seed, static_cast<std::uint32_t> (absoluteBar + 100000),
                                            static_cast<std::uint32_t> (lower + 1));
    return a + (b - a) * frac;
}

double BandContext::pocketOffsetMs (double beat) const noexcept
{
    if (! followRhythm.empty())
    {
        constexpr double sigmaBeats = 0.35;
        double sum = 0.0;
        double weights = 0.0;

        for (const auto& onset : followRhythm)
        {
            const double distance = onset.gridBeat - beat;

            if (distance < -1.0)
                continue;
            if (distance > 1.0)
                continue; // 2H-A11: search every onset, not only a sorted prefix

            // Large offsets are inherent swing or flams, not the pocket.
            if (std::abs (onset.offsetMs) > 30.0)
                continue;

            const double pieceWeight = 0.15 + onset.kick * 1.0 + onset.snare * 0.8 + onset.hat * 0.5;
            const double w = pieceWeight * std::exp (-0.5 * (distance * distance) / (sigmaBeats * sigmaBeats));
            sum += w * onset.offsetMs;
            weights += w;
        }

        if (weights > 0.05)
            return sum / weights;
    }

    const int bar = barOf (beat);
    return sharedDriftMs (bar, beat - barStart (bar));
}

double BandContext::feelOffsetMs() const noexcept
{
    const double beatMs = 60000.0 / juce::jmax (20.0, pocket.bpm);
    const double limit = juce::jmin (12.0, 0.05 * beatMs);
    return juce::jlimit (-1.0, 1.0, pocket.feel) * limit;
}

double BandContext::performedBeat (double straightBeat, double extraMs, bool usePocket) const noexcept
{
    const double swung = swungBeat (straightBeat);
    double ms = extraMs - feelOffsetMs();   // positive feel pushes ahead, so earlier

    if (usePocket)
        ms += pocketOffsetMs (straightBeat);

    return juce::jmax (0.0, swung + players::msToBeats (ms, juce::jmax (20.0, pocket.bpm)));
}

//==============================================================================
const RhythmOnset* BandContext::onsetNear (double gridBeat, double toleranceBeats) const noexcept
{
    const RhythmOnset* best = nullptr;
    double bestDistance = toleranceBeats + 1.0e-9;

    for (const auto& onset : followRhythm)
    {
        const double d = std::abs (onset.gridBeat - gridBeat);

        if (d <= bestDistance)
        {
            best = &onset;
            bestDistance = d;
        }
    }

    return best;
}

float BandContext::kickAt (double gridBeat, double toleranceBeats) const noexcept
{
    float best = 0.0f;

    for (const auto& onset : followRhythm)
        if (std::abs (onset.gridBeat - gridBeat) <= toleranceBeats)
            best = juce::jmax (best, onset.kick);

    return best;
}

float BandContext::snareAt (double gridBeat, double toleranceBeats) const noexcept
{
    float best = 0.0f;

    for (const auto& onset : followRhythm)
        if (std::abs (onset.gridBeat - gridBeat) <= toleranceBeats)
            best = juce::jmax (best, onset.snare);

    return best;
}

std::vector<RhythmOnset> BandContext::kicksIn (double startBeat, double endBeat) const
{
    std::vector<RhythmOnset> result;

    for (const auto& onset : followRhythm)
        if (onset.kick > 0.5f && onset.gridBeat >= startBeat - 1.0e-6 && onset.gridBeat < endBeat - 1.0e-6)
            result.push_back (onset);

    return result;
}

juce::var BandContext::toVar() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("regionLengthBeats", regionLengthBeats);
    o->setProperty ("regionStartBar", regionStartBar);
    o->setProperty ("bpm", pocket.bpm);
    o->setProperty ("beatsPerBar", pocket.beatsPerBar);
    o->setProperty ("swing", pocket.swing);
    o->setProperty ("swingSixteenths", pocket.swingSixteenths);
    o->setProperty ("feel", pocket.feel);
    o->setProperty ("humanize", pocket.humanize);
    o->setProperty ("bandSeed", static_cast<juce::int64> (pocket.bandSeed));

    juce::Array<juce::var> chordList;
    for (const auto& c : chords)
    {
        auto* co = new juce::DynamicObject();
        co->setProperty ("symbol", c.symbol);
        co->setProperty ("startBeat", c.startBeat);
        co->setProperty ("endBeat", c.endBeat);
        co->setProperty ("synthesized", c.synthesized);
        chordList.add (juce::var (co));
    }
    o->setProperty ("chords", chordList);

    juce::Array<juce::var> sectionList;
    for (const auto& s : sections)
    {
        auto* so = new juce::DynamicObject();
        so->setProperty ("name", s.name);
        so->setProperty ("role", roleId (s.role));
        so->setProperty ("startBeat", s.startBeat);
        so->setProperty ("endBeat", s.endBeat);
        so->setProperty ("energy", s.energy);
        sectionList.add (juce::var (so));
    }
    o->setProperty ("sections", sectionList);

    int kicks = 0;
    for (const auto& r : followRhythm)
        if (r.kick > 0.5f)
            ++kicks;

    o->setProperty ("hasFollowTrack", hasFollowTrack);
    o->setProperty ("followOnsets", static_cast<int> (followRhythm.size()));
    o->setProperty ("followKicks", kicks);
    o->setProperty ("audioFollowUnavailable", audioFollowUnavailable);
    o->setProperty ("chordsFromFollowTrack", chordsFromFollowTrack);
    o->setProperty ("chordsDefaultProgression", chordsDefaultProgression);
    o->setProperty ("chordsSource", chordsSource);
    o->setProperty ("previousRegionEndedWithFill", previousRegionEndedWithFill);
    o->setProperty ("bandHasBass", bandHasBass);
    o->setProperty ("bandHasKeys", bandHasKeys);
    o->setProperty ("bandHasDrums", bandHasDrums);
    o->setProperty ("holdsSongEnd", holdsSongEnd);
    o->setProperty ("regionHasFollower", regionHasFollower);
    return juce::var (o);
}

juce::String BandContext::inputsSignature() const
{
    juce::String text;

    // Doubles are written with 12 decimals: enough to tell two musical states apart, and the
    // same text for the same state on every run.
    const auto real = [] (double value) { return juce::String (value, 12) + ";"; };
    const auto flag = [] (bool value) { return juce::String (value ? "1;" : "0;"); };

    text << real (regionLengthBeats) << juce::String (regionStartBar) << ";" << juce::String (keyRootPc) << ";"
         << flag (keyIsMinor);

    text << real (pocket.bpm) << juce::String (pocket.beatsPerBar) << ";" << real (pocket.beatUnit)
         << real (pocket.swing) << flag (pocket.swingSixteenths) << real (pocket.feel) << real (pocket.humanize)
         << juce::String (static_cast<juce::int64> (pocket.bandSeed)) << ";";

    for (const auto& bar : pocket.groupStarts) {
        text << "g";
        for (const double start : bar)
            text << real (start);
        text << "|";
    }

    const auto chordText = [&real, &flag] (const ChordSpan& chord) {
        juce::String out;
        out << real (chord.startBeat) << real (chord.endBeat) << chord.symbol << ";"
            << juce::String (chord.rootPc) << ";" << juce::String (chord.bassPc) << ";";
        for (const int interval : chord.intervals)
            out << juce::String (interval) << ",";
        out << flag (chord.synthesized) << flag (chord.noChord);
        return out;
    };

    for (const auto& chord : chords)
        text << "c" << chordText (chord) << "|";

    text << "n" << flag (hasNextChord) << chordText (nextChord) << "|";

    for (const auto& section : sections) {
        // The drum groove matches sections by this normalised name (see DrumGrooveEngine).
        const auto key = section.name.trim().removeCharacters ("0123456789").trim();
        text << "s" << key << ";" << roleId (section.role) << ";" << real (section.startBeat)
             << real (section.endBeat) << real (section.energy) << "|";
    }

    for (const auto& onset : followRhythm)
        text << "o" << real (onset.beat) << real (onset.gridBeat) << real (onset.offsetMs)
             << real (onset.kick) << real (onset.snare) << real (onset.hat) << real (onset.cymbal)
             << juce::String (onset.velocity) << "|";

    text << flag (hasFollowTrack) << flag (audioFollowUnavailable) << flag (chordsFromFollowTrack)
         << flag (previousRegionEndedWithFill) << flag (regionEndsAtSectionChange) << flag (bandHasBass)
         << flag (bandHasKeys) << flag (bandHasDrums) << flag (bandHasSynth) << flag (bandDrumsRestIntro)
         << flag (holdsSongEnd) << flag (regionHasFollower);

    for (const bool push : decisions.pushIntoSection)
        text << (push ? "1" : "0");
    text << "|";

    for (const auto owner : decisions.fillOwner)
        text << juce::String (static_cast<int> (owner));
    text << "|";

    for (const auto& span : decisions.fillSpans)
        text << real (span.startBeat) << real (span.endBeat);
    text << "|";

    for (const bool lay : decisions.layOut)
        text << (lay ? "1" : "0");
    text << "|";

    for (const auto* rests : { &decisions.layOutBass, &decisions.drumHeartbeat, &decisions.bassHoldRoot })
    {
        for (const bool flagged : *rests)
            text << (flagged ? "1" : "0");
        text << "|";
    }

    for (const int accent : decisions.accentMap)
        text << juce::String (accent) << ",";
    text << "|";

    for (const double velocity : decisions.drumBarVelocity)
        text << real (velocity);

    // N4b: an earlier region's figure changes what this region states, so the memory is part of the inputs.
    text << "f" << juce::JSON::toString (carriedFigures, true) << "|";

    return text;
}

} // namespace kantus
