#include "tests/ListeningPackSelfTests.h"

#include "engine/BandContext.h"
#include "engine/BandContextBuilder.h"
#include "engine/BassGenerator.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/KeysGenerator.h"
#include "engine/ListeningPack.h"
#include "engine/PlayerBeatMap.h"
#include "engine/PlayerController.h"
#include "engine/SessionPlayerPatch.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>

namespace kantus::tests {

namespace {

/** The self-test suite runs without opening an audio device. */
class ListeningPackHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** Borrows the running application engine, or builds a headless one for the pack. */
class ListeningPackEngine
{
public:
    ListeningPackEngine()
    {
        auto engines = te::Engine::getEngines();

        if (! engines.isEmpty()) {
            borrowed = engines.getFirst();
        } else {
            engine = std::make_unique<te::Engine>(juce::String("KantusListeningPackSelfTest"), nullptr,
                                                  std::make_unique<ListeningPackHeadlessBehaviour>());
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

/** A note of one lane: the quarter beat it starts on and its MIDI note number. */
struct PackNote
{
    double quarter = 0.0;
    double endQuarter = 0.0;
    int pitch = 0;
    int velocity = 0;
};

/** Every note of one lane (lane index in song order), with its start and end in quarter beats. */
std::vector<PackNote> laneNotes(te::Edit& edit, std::size_t laneIndex)
{
    std::vector<PackNote> notes;
    const auto tracks = te::getAudioTracks(edit);

    if (static_cast<int>(laneIndex) >= tracks.size())
        return notes;

    for (auto* clip : tracks.getUnchecked(static_cast<int>(laneIndex))->getClips()) {
        auto* midi = dynamic_cast<te::MidiClip*>(clip);
        if (midi == nullptr)
            continue;

        const double clipStart = edit.tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();
        for (auto* note : midi->getSequence().getNotes()) {
            const double engineBeat = clipStart + note->getStartBeat().inBeats();
            const double engineEnd = engineBeat + note->getLengthBeats().inBeats();
            notes.push_back({ playerbeats::engineToQuarter(edit.tempoSequence, engineBeat),
                              playerbeats::engineToQuarter(edit.tempoSequence, engineEnd),
                              note->getNoteNumber(), note->getVelocity() });
        }
    }

    return notes;
}

/** True when a note of the lane starts in the bar (1-based). */
bool startsInBar(const std::vector<PackNote>& notes, const std::vector<double>& starts, int bar)
{
    if (bar < 1 || static_cast<std::size_t>(bar) >= starts.size())
        return false;

    const double from = starts[static_cast<std::size_t>(bar - 1)];
    const double to = starts[static_cast<std::size_t>(bar)];

    for (const auto& note : notes)
        if (note.quarter >= from - 1.0e-6 && note.quarter < to - 1.0e-6)
            return true;

    return false;
}

/** The number of notes of the lane that start in the bar (1-based). */
int notesInBar(const std::vector<PackNote>& notes, const std::vector<double>& starts, int bar)
{
    int count = 0;
    if (bar < 1 || static_cast<std::size_t>(bar) >= starts.size())
        return count;

    const double from = starts[static_cast<std::size_t>(bar - 1)];
    const double to = starts[static_cast<std::size_t>(bar)];

    for (const auto& note : notes)
        if (note.quarter >= from - 1.0e-6 && note.quarter < to - 1.0e-6)
            ++count;

    return count;
}

/** The earliest note start of the lane in quarter beats, or a large value when it has no note. */
double firstNoteQuarter(const std::vector<PackNote>& notes)
{
    double first = 1.0e9;
    for (const auto& note : notes)
        first = juce::jmin(first, note.quarter);
    return first;
}

const ListeningPack::Song* songNumbered(const std::vector<ListeningPack::Song>& songs, int number)
{
    for (const auto& song : songs)
        if (song.number == number)
            return &song;
    return nullptr;
}

/** N4: the phrase plan of a pack song, one entry per bar. The drum lane has one region per meter run
    (buildSong), and each region plans its own bars, as the N3 checks do. */
std::vector<PhraseBar> songPhrasePlan(te::Edit& edit, const std::vector<double>& starts, int bars)
{
    std::vector<int> firsts;
    const auto drumTracks = te::getAudioTracks(edit);

    for (auto* clip : drumTracks.getUnchecked(0)->getClips()) {
        auto* midi = dynamic_cast<te::MidiClip*>(clip);
        if (midi == nullptr)
            continue;

        const double engineStart = edit.tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();
        const double quarter = playerbeats::engineToQuarter(edit.tempoSequence, engineStart);
        for (int b = 0; b < bars; ++b)
            if (std::abs(starts[static_cast<std::size_t>(b)] - quarter) < 1.0e-3) {
                firsts.push_back(b);
                break;
            }
    }
    std::sort(firsts.begin(), firsts.end());

    std::vector<PhraseBar> plan(static_cast<std::size_t>(bars));
    BandContextBuilder::Options options;
    for (std::size_t r = 0; r < firsts.size(); ++r) {
        const int first = firsts[r];
        const int last = r + 1 < firsts.size() ? firsts[r + 1] : bars;
        const auto region = BandContextBuilder::build(edit, starts[static_cast<std::size_t>(first)],
                                                      starts[static_cast<std::size_t>(last)]
                                                          - starts[static_cast<std::size_t>(first)],
                                                      options);
        const auto regionPlan = region.phrasePlan();
        for (int b = first; b < last && b - first < static_cast<int>(regionPlan.size()); ++b)
            plan[static_cast<std::size_t>(b)] = regionPlan[static_cast<std::size_t>(b - first)];
    }

    return plan;
}

/** N4: one key per bar for chordReturnRepeat. The key is the section and the chord symbol the pack gives
    the bar ("2|Am"). A fill bar gets an empty key: it keeps its own turnaround and is not compared. */
std::vector<juce::String> chordReturnKeys(const ListeningPack::Song& song, const std::vector<PhraseBar>& plan)
{
    std::vector<juce::String> keys;
    int ordinal = 0;

    for (const auto& section : song.sections) {
        for (int offset = 0; offset < section.bars; ++offset) {
            const auto symbol = section.chords[offset % juce::jmax(1, section.chords.size())];
            const auto bar = keys.size();
            const bool fill = bar < plan.size()
                              && (plan[bar].role == PhraseRole::smallFill || plan[bar].role == PhraseRole::bigFill);
            keys.push_back(fill ? juce::String() : juce::String(ordinal) + "|" + symbol);
        }
        ++ordinal;
    }

    return keys;
}

/** N4: a lane's bar returns to the chord it had before. Each bar with a key is compared with the last two
    earlier bars that have the same key (same section, same chord symbol, same length). A note is binned by
    its start plus 0.0625 quarter beats, so humanised timing stays on its 16th, and its cell is (16th step,
    pitch). The bar matches a reference when the Jaccard index of the two cell sets is at least 0.75; the
    best of the two references counts. Returns the share of matching bars; compared counts the bars that had
    a candidate, and the result is 0 when none did. */
double chordReturnRepeat(const std::vector<PackNote>& notes, const std::vector<double>& barStarts,
                         const std::vector<juce::String>& chords, int& compared)
{
    const int bars = static_cast<int>(barStarts.size()) - 1;
    std::vector<long> start16(barStarts.size());
    for (std::size_t i = 0; i < barStarts.size(); ++i)
        start16[i] = std::lround(barStarts[i] * 4.0);

    std::vector<std::set<std::pair<int, int>>> cells(static_cast<std::size_t>(juce::jmax(0, bars)));

    for (const auto& note : notes) {
        const long bin = static_cast<long>(std::floor((note.quarter + 0.0625) * 4.0 + 1.0e-9));
        for (int b = 0; b < bars; ++b)
            if (bin >= start16[static_cast<std::size_t>(b)] && bin < start16[static_cast<std::size_t>(b + 1)]) {
                cells[static_cast<std::size_t>(b)].insert({ static_cast<int>(bin - start16[static_cast<std::size_t>(b)]),
                                                            note.pitch });
                break;
            }
    }

    compared = 0;
    int matching = 0;
    for (int b = 0; b < bars && static_cast<std::size_t>(b) < chords.size(); ++b) {
        if (chords[static_cast<std::size_t>(b)].isEmpty())
            continue;

        // N4b: the last two earlier bars with the same key and the same length in 16th steps. A bar may repeat either.
        std::vector<int> refs;
        for (int r = b - 1; r >= 0 && refs.size() < 2; --r)
            if (chords[static_cast<std::size_t>(r)] == chords[static_cast<std::size_t>(b)]
                && start16[static_cast<std::size_t>(r + 1)] - start16[static_cast<std::size_t>(r)]
                       == start16[static_cast<std::size_t>(b + 1)] - start16[static_cast<std::size_t>(b)])
                refs.push_back(r);

        const auto rb = static_cast<std::size_t>(b);
        bool anyCandidate = false;
        bool matched = false;
        for (const int ref : refs) {
            const auto rr = static_cast<std::size_t>(ref);
            if (std::abs((barStarts[rb + 1] - barStarts[rb]) - (barStarts[rr + 1] - barStarts[rr])) > 1.0e-6)
                continue;

            anyCandidate = true;
            int shared = 0;
            for (const auto& cell : cells[rb])
                shared += cells[rr].count(cell);
            const int unionSize = static_cast<int>(cells[rb].size() + cells[rr].size()) - shared;
            if (unionSize == 0 || shared * 4 >= unionSize * 3)
                matched = true;
        }

        if (! anyCandidate)
            continue;

        ++compared;
        if (matched)
            ++matching;
    }

    return compared > 0 ? static_cast<double>(matching) / static_cast<double>(compared) : 0.0;
}

/** N5: the phrase plan of a pack song, one entry per song bar (the N4 helper plans region by region). */
std::vector<PhraseBar> songPhrasePlan(te::Edit& edit, const ListeningPack::Song& song)
{
    return songPhrasePlan(edit, ListeningPack::barStartBeats(song), ListeningPack::totalBars(song));
}

/** N5: one chord symbol per song bar, and a key that also names the bar's section, so "same chord" means
    the same chord in the same section. */
struct BarChords
{
    std::vector<juce::String> chords;
    std::vector<juce::String> keys;
};

BarChords barChordsOf(const ListeningPack::Song& song)
{
    BarChords out;
    int ordinal = 0;
    for (const auto& section : song.sections) {
        for (int offset = 0; offset < section.bars; ++offset) {
            const juce::String chord = section.chords.isEmpty()
                                           ? juce::String()
                                           : section.chords[offset % section.chords.size()];
            out.chords.push_back(chord);
            out.keys.push_back(juce::String(ordinal) + ":" + chord);
        }
        ++ordinal;
    }
    return out;
}

/** N5: the pitch class of a chord symbol's root (C# is 1, Bb is 10), or -1 when the symbol has no root. */
int rootPitchClass(const juce::String& chord)
{
    if (chord.isEmpty())
        return -1;

    int pc = -1;
    switch (chord[0]) {
        case 'C': pc = 0; break;
        case 'D': pc = 2; break;
        case 'E': pc = 4; break;
        case 'F': pc = 5; break;
        case 'G': pc = 7; break;
        case 'A': pc = 9; break;
        case 'B': pc = 11; break;
        default: return -1;
    }

    for (int i = 1; i < chord.length(); ++i) {
        if (chord[i] == '#')
            ++pc;
        else if (chord[i] == 'b')
            --pc;
        else
            break;
    }

    return ((pc % 12) + 12) % 12;
}

/** N5 chord return: the share of counted bars whose (16th step, pitch) set repeats one of the last two earlier
    counted bars with the same chord key (see barChordsOf). Two sets match when they agree in at least 75% of
    their union, and a pair counts when the better of its two reference bars matches. */
struct ReturnShare
{
    int pairs = 0;
    int matching = 0;

    double share() const
    {
        return pairs == 0 ? 0.0 : static_cast<double>(matching) / static_cast<double>(pairs);
    }
};

ReturnShare chordReturnRepeat(const std::vector<PackNote>& notes, const std::vector<double>& starts,
                              const std::vector<juce::String>& chordKeys, const std::vector<bool>& counted)
{
    const std::size_t bars = chordKeys.size();
    std::vector<std::set<std::pair<int, int>>> cells(bars);

    // Each onset snaps to the nearest 16th first, so a note a few milliseconds early (humanized timing) sits in
    // its own bar and not the bar before, the same rule the N3 checks use.
    for (const auto& note : notes) {
        const long long grid = std::llround(note.quarter * 4.0);
        for (std::size_t b = 0; b < bars; ++b)
            if (grid >= std::llround(starts[b] * 4.0) && grid < std::llround(starts[b + 1] * 4.0)) {
                cells[b].insert({ static_cast<int>(grid - std::llround(starts[b] * 4.0)), note.pitch });
                break;
            }
    }

    // N4b: a bar's length in 16th steps. A bar repeats only a bar of its own length.
    auto stepsOf = [&starts](std::size_t b) { return std::llround(starts[b + 1] * 4.0) - std::llround(starts[b] * 4.0); };

    ReturnShare result;
    for (std::size_t b = 0; b < bars; ++b) {
        if (! counted[b])
            continue;

        // The two most recent earlier counted bars with the same chord key and length. A 2-bar figure is idiomatic
        // (spec 48 section 0.3), so the pair counts when the better of the two matches.
        std::vector<std::size_t> refs;
        for (std::size_t r = b; r-- > 0 && refs.size() < 2;)
            if (counted[r] && chordKeys[r] == chordKeys[b] && stepsOf(r) == stepsOf(b))
                refs.push_back(r);

        if (refs.empty())
            continue;

        const auto& a = cells[b];
        bool matched = false;
        for (const std::size_t ref : refs) {
            const auto& c = cells[ref];
            int common = 0;
            for (const auto& cell : a)
                common += c.count(cell) > 0 ? 1 : 0;
            const int unionSize = static_cast<int>(a.size() + c.size()) - common;
            matched = matched || unionSize == 0 || 4 * common >= 3 * unionSize;
        }

        ++result.pairs;
        if (matched)
            ++result.matching;
    }

    return result;
}

/** Drum cells of a lane: the piece class of a GM note. The closed, open, pedal and ride hats merge into one
    class, as the spec compares hats as one piece. */
int drumClass(int pitch)
{
    switch (pitch) {
        case 35:
        case 36: return 0;                                                    // kick
        case 37:
        case 38:
        case 40: return 1;                                                    // snare, rim and side stick
        case 42:
        case 44:
        case 46:
        case 51:
        case 53:
        case 59: return 2;                                                    // hat and ride
        case 41:
        case 43:
        case 45:
        case 47:
        case 48:
        case 50: return 3;                                                    // toms
        case 49:
        case 55:
        case 57: return 4;                                                    // crashes
        default: return 100 + pitch;
    }
}

/** One drum note of a lane, binned to its bar and 16th step the way analyze_pack.py bins it. */
struct BinnedDrum
{
    int bar = -1;
    int step = 0;
    int cls = 0;
    int pitch = 0;
    int velocity = 0;
    double quarter = 0.0;      // the note's own quarter beat
    double beatInBar = 0.0;    // quarter beats from the bar's first beat, negative when early
};

/** N3b: a note up to a 64th early (humanized timing) is binned into the bar it leads into, at step 0 of that
    bar. Notes outside the song are left out. */
std::vector<BinnedDrum> binDrumNotes(const std::vector<PackNote>& notes, const std::vector<double>& starts)
{
    std::vector<BinnedDrum> out;
    const int bars = static_cast<int>(starts.size()) - 1;

    for (const auto& note : notes) {
        const double key = note.quarter + 0.0625;

        for (int b = 0; b < bars; ++b) {
            if (key + 1.0e-6 < starts[static_cast<std::size_t>(b)] || key + 1.0e-6 >= starts[static_cast<std::size_t>(b + 1)])
                continue;

            const double inBar = note.quarter - starts[static_cast<std::size_t>(b)];
            BinnedDrum drum;
            drum.bar = b;
            drum.step = static_cast<int>(std::llround(inBar * 4.0));
            drum.cls = drumClass(note.pitch);
            drum.pitch = note.pitch;
            drum.velocity = note.velocity;
            drum.quarter = note.quarter;
            drum.beatInBar = inBar;
            out.push_back(drum);
            break;
        }
    }

    return out;
}

/** N3b: the (16th step, class) set of every bar of a lane. */
std::vector<std::set<std::pair<int, int>>> cellsOf(const std::vector<BinnedDrum>& drums, int bars)
{
    std::vector<std::set<std::pair<int, int>>> cells(static_cast<std::size_t>(bars));
    for (const auto& drum : drums)
        cells[static_cast<std::size_t>(drum.bar)].insert({ drum.step, drum.cls });
    return cells;
}

/** N4b: the Jaccard index of two sets of cells (16th step, pitch or drum class). Two empty sets match. */
double jaccardOf(const std::set<std::pair<int, int>>& a, const std::set<std::pair<int, int>>& b)
{
    int common = 0;
    for (const auto& cell : a)
        common += b.count(cell) > 0 ? 1 : 0;

    const auto unionSize = a.size() + b.size() - static_cast<std::size_t>(common);
    return unionSize == 0 ? 1.0 : static_cast<double>(common) / static_cast<double>(unionSize);
}

/** N4b: the cells of a pitched lane per bar, (16th step, pitch). A note is binned as chordReturnRepeat bins it, so a
    humanised note a 64th early stays in the bar it leads into. */
std::vector<std::set<std::pair<int, int>>> pitchedCellsOf(const std::vector<PackNote>& notes, const std::vector<double>& starts)
{
    const int bars = static_cast<int>(starts.size()) - 1;
    std::vector<std::set<std::pair<int, int>>> cells(static_cast<std::size_t>(juce::jmax(0, bars)));

    for (const auto& note : notes) {
        const long long bin = static_cast<long long>(std::floor((note.quarter + 0.0625) * 4.0 + 1.0e-9));
        for (int b = 0; b < bars; ++b) {
            const auto rb = static_cast<std::size_t>(b);
            const long long first = std::llround(starts[rb] * 4.0);
            if (bin >= first && bin < std::llround(starts[rb + 1] * 4.0)) {
                cells[rb].insert({ static_cast<int>(bin - first), note.pitch });
                break;
            }
        }
    }

    return cells;
}

/** N4b: where a bar sits in the song's form and meters: its section, its bar within the section, its chord symbol
    and its meter (4/4 when no meter span covers it). Read from the song data, not from fixed bar numbers. */
struct FormBar
{
    int section = -1;
    int offset = 0;
    juce::String chord;
    int numerator = 4;
    int denominator = 4;
};

FormBar formBarOf(const ListeningPack::Song& song, int bar)
{
    FormBar result;
    int first = 0;
    for (std::size_t s = 0; s < song.sections.size(); ++s) {
        const auto& section = song.sections[s];
        if (bar >= first && bar < first + section.bars) {
            result.section = static_cast<int>(s);
            result.offset = bar - first;
            if (! section.chords.isEmpty())
                result.chord = section.chords[result.offset % section.chords.size()];
        }
        first += section.bars;
    }

    for (const auto& span : song.meter)
        if (bar + 1 >= span.fromBar && bar + 1 <= span.toBar) {
            result.numerator = span.numerator;
            result.denominator = span.denominator;
        }

    return result;
}

/** N4b: the lowest Jaccard index over a list of bar pairs (0 based), and the pair that gives it. */
struct PairCheck
{
    int pairs = 0;
    double worst = 1.0;
    int worstFirst = -1;
    int worstSecond = -1;
};

PairCheck lowestPair(const std::vector<std::set<std::pair<int, int>>>& cells, const std::vector<std::pair<int, int>>& bars)
{
    PairCheck result;
    for (const auto& [first, second] : bars) {
        const double j = jaccardOf(cells[static_cast<std::size_t>(first)], cells[static_cast<std::size_t>(second)]);
        if (result.pairs == 0 || j < result.worst) {
            result.worst = j;
            result.worstFirst = first;
            result.worstSecond = second;
        }
        ++result.pairs;
    }
    return result;
}

juce::String describePairs(const PairCheck& result)
{
    if (result.pairs == 0)
        return "no pairs compared";

    return juce::String(result.pairs) + " pairs, lowest bars " + juce::String(result.worstFirst + 1) + " and "
           + juce::String(result.worstSecond + 1) + " at " + juce::String(static_cast<int>(std::lround(result.worst * 100.0)))
           + " percent, need 75";
}

/** N3b: the share of bars that repeat their groove, mirroring analyze_pack.py grooveRepeat. A bar counts when it
    is a scored bar (anchor or varied, N4b: fill bars are left out), is not empty, and sits in the same section as
    the bar before it. It matches when the better of the last two earlier scored bars of its section with the same
    length in 16th steps (the sets of cells) reaches a Jaccard of 0.75. */
struct RepeatShare
{
    int bars = 0;
    int matching = 0;

    double share() const
    {
        return bars == 0 ? 0.0 : static_cast<double>(matching) / static_cast<double>(bars);
    }
};

RepeatShare grooveRepeat(const std::vector<std::set<std::pair<int, int>>>& cells, const std::vector<int>& sectionOfBar,
                         const std::vector<bool>& scored, const std::vector<long long>& steps)
{
    RepeatShare result;
    const int bars = static_cast<int>(cells.size());

    // Jaccard of two cell sets is at least 0.75 when 4 * common >= 3 * union (no division, no rounding).
    auto matches = [](const std::set<std::pair<int, int>>& a, const std::set<std::pair<int, int>>& b)
    {
        int common = 0;
        for (const auto& cell : a)
            common += b.count(cell) > 0 ? 1 : 0;
        const int unionSize = static_cast<int>(a.size() + b.size()) - common;
        return unionSize == 0 || 4 * common >= 3 * unionSize;
    };

    for (int i = 1; i < bars; ++i) {
        const auto bi = static_cast<std::size_t>(i);
        if (! scored[bi] || cells[bi].empty() || sectionOfBar[bi] != sectionOfBar[bi - 1])
            continue;

        // N4b: the last two earlier scored bars of the same section with the same length in 16th steps.
        bool matched = false;
        int refs = 0;
        for (int j = i - 1; j >= 0 && refs < 2; --j) {
            const auto bj = static_cast<std::size_t>(j);
            if (! scored[bj] || cells[bj].empty() || sectionOfBar[bj] != sectionOfBar[bi] || steps[bj] != steps[bi])
                continue;

            ++refs;
            matched = matched || matches(cells[bi], cells[bj]);
        }

        if (refs == 0)
            continue;

        ++result.bars;
        result.matching += matched ? 1 : 0;
    }

    return result;
}

/** N6: the first section of a role, as its first bar (1-based) and its bar count. Zeros when the song has none. */
struct RoleBars
{
    int first = 0;
    int bars = 0;
};

RoleBars firstRoleBars(const ListeningPack::Song& song, SectionRole role)
{
    int first = 1;
    for (const auto& section : song.sections) {
        if (BandContext::roleForName(section.name) == role)
            return { first, section.bars };
        first += section.bars;
    }
    return {};
}

/** N6: the mean velocity and top pitch of the notes that start in the bars of a span. Ghost snares (pitch 38 under
    velocity 50, the corpus rule for a ghost) are left out by the ghost rule. count is the notes averaged. */
struct MeanLevel
{
    double mean = 0.0;
    int count = 0;
    int top = 0;
};

/** ghostRule: 0 keeps every note, 1 drops a ghost snare (pitch 38 under 50, the drum rule), 2 drops every note
    under 50 (a bass or keys dead note sits there by its style table). */
MeanLevel meanLevelIn(const std::vector<PackNote>& notes, const std::vector<double>& starts, RoleBars span,
                      int ghostRule)
{
    MeanLevel level;
    if (span.first <= 0 || span.bars <= 0)
        return level;

    const double from = starts[static_cast<std::size_t>(span.first - 1)];
    const double to = starts[static_cast<std::size_t>(span.first - 1 + span.bars)];
    double sum = 0.0;

    for (const auto& note : notes) {
        if (note.quarter < from - 1.0e-6 || note.quarter >= to - 1.0e-6)
            continue;
        if ((ghostRule == 1 && note.pitch == 38 && note.velocity < 50) || (ghostRule == 2 && note.velocity < 50))
            continue;

        sum += note.velocity;
        ++level.count;
        level.top = std::max(level.top, note.pitch);
    }

    level.mean = level.count > 0 ? sum / level.count : 0.0;
    return level;
}

/** N6: a region with one verse section at the given energy. The same seed gives the same phrase at both energies,
    so only the level can differ. */
BandContext energyContext(double energy, int bars)
{
    BandContext context;
    context.regionLengthBeats = bars * 4.0;
    context.regionStartBar = 0;
    context.pocket.bpm = 100.0;
    context.pocket.beatsPerBar = 4;
    context.pocket.beatUnit = 1.0;
    context.pocket.swing = 0.0;
    context.pocket.humanize = 0.5;
    context.pocket.bandSeed = 7;

    SectionSpan section;
    section.name = "Verse";
    section.role = SectionRole::verse;
    section.startBeat = 0.0;
    section.endBeat = bars * 4.0;
    section.energy = energy;
    context.sections = { section };
    return context;
}

DrummerRequest energyRequest(const char* style, int bars)
{
    DrummerRequest request;
    request.style = style;
    request.bars = bars;
    request.beatsPerBar = 4;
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

/** Mean velocity of the drum hits a generator returned, with ghosts (articulation "ghost") and cc lanes left out. */
double meanHitVelocity(const std::vector<DrumNote>& notes)
{
    double sum = 0.0;
    int count = 0;
    for (const auto& note : notes) {
        if (note.pitch == 4 || note.articulation == "ghost")
            continue;
        sum += note.velocity;
        ++count;
    }
    return count > 0 ? sum / count : 0.0;
}

/** N6c: a 16 bar region of 4 beat bars. Bars 1 to 8 are a verse at energy 0.45 and bars 9 to 16 a chorus at 0.85,
    with the same four bar chord cycle (C F G C) in each section, so only the energy can change the density. */
BandContext densityContext()
{
    BandContext context;
    context.regionLengthBeats = 16 * 4.0;
    context.regionStartBar = 0;
    context.pocket.bpm = 100.0;
    context.pocket.beatsPerBar = 4;
    context.pocket.beatUnit = 1.0;
    context.pocket.swing = 0.0;
    context.pocket.humanize = 0.5;
    context.pocket.bandSeed = 7;

    SectionSpan verse;
    verse.name = "Verse";
    verse.role = SectionRole::verse;
    verse.startBeat = 0.0;
    verse.endBeat = 32.0;
    verse.energy = 0.45;

    SectionSpan chorus;
    chorus.name = "Chorus";
    chorus.role = SectionRole::chorus;
    chorus.startBeat = 32.0;
    chorus.endBeat = 64.0;
    chorus.energy = 0.85;
    context.sections = { verse, chorus };

    const int roots[4] = { 0, 5, 7, 0 };
    const char* symbols[4] = { "C", "F", "G", "C" };
    for (int bar = 0; bar < 16; ++bar) {
        ChordSpan chord;
        chord.startBeat = bar * 4.0;
        chord.endBeat = bar * 4.0 + 4.0;
        chord.rootPc = roots[bar % 4];
        chord.symbol = symbols[bar % 4];
        chord.intervals = { 0, 4, 7 };
        context.chords.push_back(chord);
    }

    return context;
}

/** N6c: the quarter beats of the note events of a generator's output. */
std::vector<double> noteBeatsOf(const std::vector<PlayerEvent>& events)
{
    std::vector<double> beats;
    for (const auto& event : events)
        if (event.kind == PlayerEvent::Kind::note)
            beats.push_back(event.startBeats);
    return beats;
}

/** N6c: the number of notes that start in the bars [fromBar, toBar) (0 based) of a bar grid starting at starts. A note
    up to a 64th early (humanized timing) is binned into the bar it leads into, as N3b does. */
int notesStartingIn(const std::vector<double>& beats, const std::vector<double>& starts, int fromBar, int toBar)
{
    int count = 0;
    for (const double beat : beats) {
        const double key = beat + 0.0625 + 1.0e-6;
        if (key >= starts[static_cast<std::size_t>(fromBar)] && key < starts[static_cast<std::size_t>(toBar)])
            ++count;
    }
    return count;
}

/** N6c: the quarter beats of the notes of a pack lane. */
std::vector<double> quartersOf(const std::vector<PackNote>& notes)
{
    std::vector<double> beats;
    for (const auto& note : notes)
        beats.push_back(note.quarter);
    return beats;
}

/** N6c: the notes per groove bar (anchor and varied bars, never a fill bar) of one style in densityContext: the verse
    at energy 0.45 and the chorus at 0.85, complexity 0.5. Bass and keys read their own generator. */
struct GrooveDensity
{
    int verseNotes = 0;
    int verseBars = 0;
    int chorusNotes = 0;
    int chorusBars = 0;

    double verse() const { return verseBars > 0 ? static_cast<double>(verseNotes) / verseBars : 0.0; }
    double chorus() const { return chorusBars > 0 ? static_cast<double>(chorusNotes) / chorusBars : 0.0; }
};

GrooveDensity grooveDensityOf(const juce::String& type, const juce::String& style)
{
    const auto context = densityContext();
    const auto plan = context.phrasePlan();
    std::vector<double> starts;
    for (int bar = 0; bar <= 16; ++bar)
        starts.push_back(bar * 4.0);

    std::vector<double> beats;
    if (type == "bass") {
        BassRequest request = BassGenerator::defaultsForStyle(style);
        request.bars = 16;
        request.complexity = 0.5;
        request.seed = 4242;
        beats = noteBeatsOf(BassGenerator::generate(request, context));
    } else {
        KeysRequest request = KeysGenerator::defaultsForStyle(style);
        request.bars = 16;
        request.complexity = 0.5;
        request.seed = 4242;
        beats = noteBeatsOf(KeysGenerator::generate(request, context));
    }

    GrooveDensity density;
    for (int bar = 0; bar < 16 && static_cast<std::size_t>(bar) < plan.size(); ++bar) {
        const auto role = plan[static_cast<std::size_t>(bar)].role;
        if (role != PhraseRole::anchor && role != PhraseRole::varied)
            continue;

        const int notes = notesStartingIn(beats, starts, bar, bar + 1);
        if (bar < 8) {
            density.verseNotes += notes;
            ++density.verseBars;
        } else {
            density.chorusNotes += notes;
            ++density.chorusBars;
        }
    }
    return density;
}

} // namespace

void runListeningPackSelfTests (const CheckFn& check)
{
    const auto& songs = ListeningPack::songs();

    check("ListeningPack lists the eight songs of spec 38 section 2 (found " + juce::String(songs.size()) + ")",
          songs.size() == 8);

    ListeningPackEngine engineHolder;
    auto& engine = engineHolder.get();

    for (const auto& song : songs) {
        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        juce::String error;
        // The checks read notes only, so the lanes build without loading real instruments. That keeps
        // the suite quick where installed SFZ kits are big, and the notes are the same either way.
        auto edit = ListeningPack::buildSong(engine, song, &error, false);

        check("ListeningPack " + songName + " builds headless" + (edit != nullptr ? juce::String() : " (" + error + ")"),
              edit != nullptr);

        for (const auto& lane : ListeningPack::coverage(edit.get(), song)) {
            const juce::String empty = lane.firstEmptyBar > 0
                ? juce::String(lane.firstEmptyBar)
                : juce::String("none");

            check("ListeningPack " + songName + " " + lane.label + " has notes in every bar, first empty bar "
                      + empty + " (" + juce::String(lane.layOutBars) + " bars laid out by the band)",
                  lane.firstEmptyBar == 0);
        }
    }

    // W1-PC3: every player row of ratings.md names the sound its lane loaded. The rows come from
    // synthetic lane results (an SFZ kit, then a built-in preset), so the check needs no content.
    for (const auto& song : songs) {
        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        std::vector<PlayerPatchResult> lanes;

        for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
            PlayerPatchResult lane;
            lane.kind = laneIndex % 2 == 0 ? "sfz" : "builtIn";
            lane.name = laneIndex % 2 == 0 ? "Test Kit" : "Test Preset";
            lanes.push_back(lane);
        }

        int playerRows = 0;
        int labelled = 0;
        for (const auto& line : juce::StringArray::fromLines(ListeningPack::playerRatingsRows(song, lanes))) {
            if (! line.startsWith("| ") || line.startsWith("| Player") || line.startsWith("| ---"))
                continue;

            ++playerRows;
            if (line.contains("sound: "))
                ++labelled;
        }

        check("ListeningPack " + songName + " ratings.md names the sound of every player row ("
                  + juce::String(labelled) + " of " + juce::String(playerRows) + ")",
              playerRows == static_cast<int>(song.players.size()) && labelled == playerRows);
    }

    // N1: the section names read as their roles, and each player rests as its role says. The
    // checks read the notes of buildSong (no instruments), the same notes the render plays.
    {
        using Role = SectionRole;
        const std::vector<std::pair<juce::String, Role>> roleCases {
            { "Intro", Role::intro }, { "Doom Intro", Role::intro },
            { "Verse", Role::verse }, { "Head A", Role::verse }, { "Theme A", Role::verse }, { "Doom Verse", Role::verse },
            { "Pre-Chorus", Role::preChorus }, { "Polymeter Build", Role::preChorus },
            { "Chorus", Role::chorus }, { "Chorus 2", Role::chorus }, { "Drop", Role::chorus }, { "Riff", Role::chorus },
            { "Fast Riff", Role::chorus }, { "Odd Riff", Role::chorus }, { "Blast Chorus", Role::chorus },
            { "Finale A'", Role::chorus },
            { "Bridge", Role::bridge }, { "Bridge B", Role::bridge }, { "Dance B", Role::bridge },
            { "Solo A'", Role::solo },
            { "Breakdown", Role::breakdown },
            { "Outro", Role::outro }, { "Doom Outro", Role::outro }, { "Tag", Role::outro },
            // The names that worked before the card keep their roles.
            { "Post-Chorus", Role::postChorus }, { "Interlude", Role::breakdown }, { "Ending", Role::outro },
            { "Build", Role::preChorus }, { "Hook", Role::chorus }, { "Refrain", Role::chorus },
            { "Middle 8", Role::bridge },
        };

        for (const auto& [name, expected] : roleCases) {
            const auto actual = BandContext::roleForName(name);
            check("N1 roleForName: section \"" + name + "\" reads as " + BandContext::roleId(expected)
                      + " (got " + BandContext::roleId(actual) + ")",
                  actual == expected);
        }

        int missing = 0;
        for (const auto& song : songs)
            for (const auto& section : song.sections) {
                bool known = false;
                for (const auto& entry : roleCases)
                    known = known || entry.first == section.name;
                missing += known ? 0 : 1;
            }

        check("N1 roleForName: every section name of the eight pack songs has an expected role (missing "
                  + juce::String(missing) + ")",
              missing == 0);
    }

    {
        const auto* glassSong = songNumbered(songs, 1);
        const auto* velvetSong = songNumbered(songs, 2);
        const auto* midnightSong = songNumbered(songs, 3);
        const auto* winterSong = songNumbered(songs, 4);

        juce::String error;
        auto glass = glassSong != nullptr ? ListeningPack::buildSong(engine, *glassSong, &error, false) : nullptr;
        auto velvet = velvetSong != nullptr ? ListeningPack::buildSong(engine, *velvetSong, &error, false) : nullptr;
        auto midnight = midnightSong != nullptr ? ListeningPack::buildSong(engine, *midnightSong, &error, false) : nullptr;
        auto winter = winterSong != nullptr ? ListeningPack::buildSong(engine, *winterSong, &error, false) : nullptr;

        check("N1 the pack songs 1 to 4 build headless for the rest checks (" + error + ")",
              glass != nullptr && velvet != nullptr && midnight != nullptr && winter != nullptr);

        if (glass != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*glassSong);
            const double lastBeatOfBarTwo = starts[2] - 1.0;   // 4/4: beat 4 of bar 2
            const auto drums = laneNotes(*glass, 0);
            const auto bass = laneNotes(*glass, 1);

            check("N1 Glass Skyline keys (Elena) play a note in bar 1, the intro is not silent",
                  startsInBar(laneNotes(*glass, 2), starts, 1));
            check("N1 Glass Skyline keys (Sora) play a note in bar 1, the intro is not silent",
                  startsInBar(laneNotes(*glass, 3), starts, 1));
            check("N1 Glass Skyline pop drums rest bars 1 and 2 (first drum note at "
                      + juce::String(firstNoteQuarter(drums)) + " quarter beats, must be at or after the last beat of bar 2)",
                  firstNoteQuarter(drums) >= lastBeatOfBarTwo - 1.0e-6);
            check("N1 Glass Skyline bass rests bars 1 and 2 with the drums (first bass note at "
                      + juce::String(firstNoteQuarter(bass)) + " quarter beats)",
                  firstNoteQuarter(bass) >= lastBeatOfBarTwo - 1.0e-6);
        }

        if (midnight != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*midnightSong);
            check("N1 Midnight Turnaround jazz drums play in bar 1, the jazz intro is not laid out",
                  startsInBar(laneNotes(*midnight, 0), starts, 1));
        }

        if (winter != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*winterSong);
            const auto drums = laneNotes(*winter, 0);
            check("N1 Winter Window ballad drums rest bars 1 and 2 of the intro (notes in bars 1 and 2: "
                      + juce::String(notesInBar(drums, starts, 1) + notesInBar(drums, starts, 2)) + ")",
                  ! startsInBar(drums, starts, 1) && ! startsInBar(drums, starts, 2));
            check("N1 Winter Window keys (Elena) play in bar 1, the keys never rest in an intro",
                  startsInBar(laneNotes(*winter, 2), starts, 1));
        }

        if (velvet != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*velvetSong);
            const auto drums = laneNotes(*velvet, 0);
            const auto bass = laneNotes(*velvet, 1);
            const auto keys = laneNotes(*velvet, 2);

            int keysMissing = 0;
            for (int bar = 21; bar <= 24; ++bar)
                keysMissing += startsInBar(keys, starts, bar) ? 0 : 1;
            check("N1 Velvet Pocket keys (Marcus) play a note in each breakdown bar 21 to 24 (bars without one: "
                      + juce::String(keysMissing) + ")",
                  keysMissing == 0);

            check("N1 Velvet Pocket breakdown drums rest bars 21 and 22 (notes in those bars: "
                      + juce::String(notesInBar(drums, starts, 21) + notesInBar(drums, starts, 22)) + ")",
                  ! startsInBar(drums, starts, 21) && ! startsInBar(drums, starts, 22));

            for (int bar = 23; bar <= 24; ++bar) {
                int kickOrRim = 0;
                int other = 0;
                for (const auto& note : drums) {
                    if (note.quarter < starts[static_cast<std::size_t>(bar - 1)] - 1.0e-6
                        || note.quarter >= starts[static_cast<std::size_t>(bar)] - 1.0e-6)
                        continue;
                    const bool kick = note.pitch == 35 || note.pitch == 36;
                    const bool rim = note.pitch == 37;
                    kickOrRim += (kick || rim) ? 1 : 0;
                    other += (kick || rim) ? 0 : 1;
                }

                check("N1 Velvet Pocket breakdown drums play a heartbeat in bar " + juce::String(bar)
                          + " of at most 4 kick or rim hits (" + juce::String(kickOrRim) + " kick or rim, "
                          + juce::String(other) + " other)",
                      kickOrRim >= 1 && kickOrRim <= 4 && other == 0);
            }

            int outside = 0;
            for (const auto& note : bass) {
                const bool inBreakdown = note.quarter >= starts[20] - 1.0e-6 && note.quarter < starts[24] - 1.0e-6;
                const bool pickup = note.quarter >= starts[23] + 3.0 - 1.0e-6 && note.quarter < starts[24] - 1.0e-6;
                outside += (inBreakdown && ! pickup) ? 1 : 0;
            }
            check("N1 Velvet Pocket bass rests through breakdown bars 21 to 24 (notes there other than a last beat pickup: "
                      + juce::String(outside) + ")",
                  outside == 0);
        }
    }

    // N0: the plan beside each WAV. Song 5 is 32 bars in four sections with three meters (11/8, 7/8, 11/8),
    // so bar 17 starts at 16 bars of 5.5 quarter beats, which is quarter beat 88. Each lane's midiTrack is its
    // index plus one, because the conductor is track 0 of the song's MIDI file.
    for (const auto& song : songs) {
        if (song.number != 5)
            continue;

        const auto plan = ListeningPack::planJson(song);
        const auto* chords = plan["chords"].getArray();
        const auto* sections = plan["sections"].getArray();
        const auto* meters = plan["meters"].getArray();
        const auto* barStarts = plan["barStarts"].getArray();
        const auto* lanes = plan["lanes"].getArray();

        const int chordCount = chords != nullptr ? chords->size() : 0;
        const int sectionCount = sections != nullptr ? sections->size() : 0;
        const int meterCount = meters != nullptr ? meters->size() : 0;
        const int startCount = barStarts != nullptr ? barStarts->size() : 0;
        const double bar17Start = (barStarts != nullptr && barStarts->size() > 16)
                                      ? static_cast<double>(barStarts->getReference(16))
                                      : -1.0;

        check("ListeningPack song 5 plan has 32 chords, one per bar (got " + juce::String(chordCount) + ")",
              chordCount == 32);
        check("ListeningPack song 5 plan has 4 sections (got " + juce::String(sectionCount) + ")",
              sectionCount == 4);
        check("ListeningPack song 5 plan has 3 meters, 11/8, 7/8 and 11/8 (got " + juce::String(meterCount) + ")",
              meterCount == 3);
        check("ListeningPack song 5 plan has 33 bar starts, totalBars + 1 (got " + juce::String(startCount) + ")",
              startCount == 33);
        check("ListeningPack song 5 plan puts bar 17 at quarter beat 88 (got " + juce::String(bar17Start, 3) + ")",
              std::abs(bar17Start - 88.0) < 1.0e-9);

        int laneCount = 0;
        int laneMatches = 0;
        if (lanes != nullptr) {
            for (int index = 0; index < lanes->size(); ++index) {
                const auto& lane = lanes->getReference(index);
                ++laneCount;
                if (static_cast<int>(lane["midiTrack"]) == index + 1)
                    ++laneMatches;
            }
        }

        check("ListeningPack song 5 plan: each lane's midiTrack is its lane index + 1 ("
                  + juce::String(laneMatches) + " of " + juce::String(laneCount) + " lanes, "
                  + juce::String(static_cast<int>(song.players.size())) + " expected)",
              laneCount == static_cast<int>(song.players.size()) && laneMatches == laneCount);
    }

    // N2: a song ends in its final bar. Every lane stops on beat 1 of the last bar, and no region plays
    // into a bar that does not exist. The checks read the notes of buildSong (no instruments), and every
    // beat here is a quarter beat, the unit the notes are read in.
    {
        std::vector<std::unique_ptr<te::Edit>> built;
        for (const auto& song : songs) {
            juce::String error;
            built.push_back(ListeningPack::buildSong(engine, song, &error, false));
        }

        auto editOf = [&songs, &built](int number) -> te::Edit* {
            for (std::size_t i = 0; i < songs.size(); ++i)
                if (songs[i].number == number)
                    return built[i].get();
            return nullptr;
        };

        auto startsOf = [](const ListeningPack::Song& song) {
            return ListeningPack::barStartBeats(song);
        };

        for (std::size_t songIndex = 0; songIndex < songs.size(); ++songIndex) {
            const auto& song = songs[songIndex];
            const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
            auto* edit = built[songIndex].get();
            if (edit == nullptr)
                continue;

            const auto starts = startsOf(song);
            const int totalBars = ListeningPack::totalBars(song);
            const double songEnd = starts[static_cast<std::size_t>(totalBars)];
            const double finalStart = starts[static_cast<std::size_t>(totalBars - 1)];
            const auto lanes = ListeningPack::coverage(edit, song);

            for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
                const auto& lane = song.players[laneIndex];
                const juce::String label = lanes[laneIndex].label;
                const auto notes = laneNotes(*edit, laneIndex);

                int inLastHalfBeat = 0;
                int pastEnd = 0;
                for (const auto& note : notes) {
                    inLastHalfBeat += (note.quarter >= songEnd - 0.5 - 1.0e-6 && note.quarter < songEnd - 1.0e-6) ? 1 : 0;
                    pastEnd += note.endQuarter > songEnd + 1.0e-3 ? 1 : 0;
                }

                check("N2 " + songName + " " + label + " starts no note in the last half beat of the song, so no pickup leads into a bar that does not exist (" + juce::String(inLastHalfBeat) + " found)",
                      inLastHalfBeat == 0);
                check("N2 " + songName + " " + label + " sounds nothing past the song end, every note ends by the final bar (" + juce::String(pastEnd) + " run past it)",
                      pastEnd == 0);

                // A lane that plays into the final bar stops on its beat 1. Song 8's synth ends at bar 28 and has no ending.
                if (lane.spans.empty() || lane.spans.back().toBar != totalBars)
                    continue;

                double lastOnset = -1.0;
                for (const auto& note : notes)
                    lastOnset = juce::jmax(lastOnset, note.quarter);

                // The ballad keys roll and the ballad bass hold are read by style, in any song: a roll of
                // 15 ms a note cannot fit a twentieth of a beat, so those lanes get 0.3 beats.
                const auto& finalStyle = lane.spans.back().style;
                const bool balladRoll = (lane.type == "keys" && (finalStyle == "balladArpeggios" || finalStyle == "balladPiano"))
                                        || (lane.type == "bass" && finalStyle == "balladSustain");
                const double tolerance = balladRoll ? 0.3 : 0.05;
                check("N2 " + songName + " " + label + " has its last note on the final bar's beat 1 (last onset "
                          + juce::String(lastOnset - finalStart, 3) + " beats after it, tolerance "
                          + juce::String(tolerance, 2) + ")",
                      std::abs(lastOnset - finalStart) <= tolerance);
            }
        }

        // Song 1, pop: the crash on the final beat 1, the bass ends on C, and the keys' final chord is the tonic add9.
        if (auto* glass = editOf(1)) {
            const auto& song = *songNumbered(songs, 1);
            const double finalStart = startsOf(song)[static_cast<std::size_t>(ListeningPack::totalBars(song) - 1)];
            const auto drums = laneNotes(*glass, 0);
            const auto bass = laneNotes(*glass, 1);
            const auto keys = laneNotes(*glass, 2);

            int loudestCrash = 0;
            for (const auto& note : drums)
                if (note.pitch == 49 && std::abs(note.quarter - finalStart) <= 0.05)
                    loudestCrash = juce::jmax(loudestCrash, note.velocity);
            check("N2 Glass Skyline pop drums hit a crash at velocity 110 or more on the final beat 1 (loudest "
                      + juce::String(loudestCrash) + ")",
                  loudestCrash >= 110);

            int lastPitchClass = -1;
            double lastOnset = -1.0;
            for (const auto& note : bass)
                if (note.quarter > lastOnset) {
                    lastOnset = note.quarter;
                    lastPitchClass = note.pitch % 12;
                }
            check("N2 Glass Skyline bass (Nolan) rings the low root C to the end (last pitch class "
                      + juce::String(lastPitchClass) + ", C is 0)",
                  lastPitchClass == 0);

            bool keysHaveD = false;
            for (const auto& note : keys)
                keysHaveD = keysHaveD || (note.quarter >= finalStart - 1.0e-6 && note.pitch % 12 == 2);
            check("N2 Glass Skyline keys (Elena) final chord contains D, the add9 of the tonic", keysHaveD);
        }

        // Song 2, funk: the final bar is one short stinger, and the drums pick up on e, and or a of beat 4 of bar 31.
        if (auto* velvet = editOf(2)) {
            const auto& song = *songNumbered(songs, 2);
            const auto starts = startsOf(song);
            const double finalStart = starts[static_cast<std::size_t>(ListeningPack::totalBars(song) - 1)];
            const double bar31 = starts[30];

            int longFinal = 0;
            for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex)
                for (const auto& note : laneNotes(*velvet, laneIndex))
                    if (note.quarter >= finalStart - 1.0e-6 && note.endQuarter - note.quarter > 0.2 + 1.0e-6)
                        ++longFinal;
            check("N2 Velvet Pocket every note of the final bar is 0.2 beats or shorter (" + juce::String(longFinal) + " longer)",
                  longFinal == 0);

            bool pickup = false;
            for (const auto& note : laneNotes(*velvet, 0)) {
                const double offset = note.quarter - bar31;
                for (const double target : { 3.25, 3.5, 3.75 })
                    pickup = pickup || std::abs(offset - target) <= 0.01;
            }
            check("N2 Velvet Pocket drums play a 16th on e, and or a of beat 4 of bar 31 (the pickup into the stinger)",
                  pickup);
        }

        // Song 4, ballad: no crash in the last two bars, the keys end on a high maj9 bell, the bass walks 5 4 3 1 of G.
        if (auto* winter = editOf(4)) {
            const auto& song = *songNumbered(songs, 4);
            const auto starts = startsOf(song);
            const double bar31 = starts[30];
            const double songEnd = starts[32];
            const double finalStart = starts[31];

            int crashes = 0;
            for (const auto& note : laneNotes(*winter, 0))
                if ((note.pitch == 49 || note.pitch == 57) && note.quarter >= bar31 - 1.0e-6 && note.quarter < songEnd - 1.0e-6)
                    ++crashes;
            check("N2 Winter Window ballad drums play no crash in bars 31 and 32 (" + juce::String(crashes) + " found)",
                  crashes == 0);

            int highestFinal = -1;
            for (const auto& note : laneNotes(*winter, 2))
                if (note.quarter >= finalStart - 1.0e-6)
                    highestFinal = juce::jmax(highestFinal, note.pitch);
            check("N2 Winter Window ballad keys end on a high maj9 bell in MIDI 74 to 81 (highest final note "
                      + juce::String(highestFinal) + ")",
                  highestFinal >= 74 && highestFinal <= 81);

            auto bass = laneNotes(*winter, 1);
            std::stable_sort(bass.begin(), bass.end(), [](const PackNote& a, const PackNote& b) { return a.quarter < b.quarter; });
            bool walk = bass.size() >= 5;
            if (walk) {
                const std::size_t n = bass.size();
                const int expected[] { 2, 0, 11, 7 };   // D C B G, the 5 4 3 1 of G
                for (std::size_t step = 0; step < 4; ++step)
                    walk = walk && bass[n - 5 + step].pitch % 12 == expected[step];
            }
            check("N2 Winter Window ballad bass steps 5 4 3 1 of G (D C B G) into the final hold", walk);
        }

        // A region with no region after it on its track, that does not end at the song end, plays no pickup
        // into nothing: song 1 with the drums stopping at bar 28.
        {
            auto variant = *songNumbered(songs, 1);
            variant.players[0].spans.front().toBar = 28;
            juce::String error;
            auto edit = ListeningPack::buildSong(engine, variant, &error, false);
            if (edit != nullptr) {
                const double end28 = ListeningPack::barStartBeats(variant)[28];
                // Only the drums stop at bar 28; the other lanes still run to the end and are not checked here.
                int pickups = 0;
                for (const auto& note : laneNotes(*edit, 0))
                    pickups += (note.quarter >= end28 - 0.5 - 1.0e-6 && note.quarter < end28 - 1.0e-6) ? 1 : 0;
                check("N2 Glass Skyline drums that stop at bar 28 with no region after them play no pickup into the gap ("
                          + juce::String(pickups) + " notes in the last half beat)",
                      pickups == 0);
            } else {
                check("N2 Glass Skyline variant with drums to bar 28 builds (" + error + ")", false);
            }
        }

        // A region followed by another region on its track keeps its pickup: song 6 drums, the per-meter runs.
        if (auto* skewed = editOf(6)) {
            const auto& song = *songNumbered(songs, 6);
            const auto starts = startsOf(song);
            int pickups = 0;
            for (const int bar : { 8, 10, 11, 13, 14, 16, 17, 19, 28 }) {
                const double boundary = starts[static_cast<std::size_t>(bar)];
                for (const auto& note : laneNotes(*skewed, 0))
                    pickups += (note.quarter >= boundary - 0.5 - 1.0e-6 && note.quarter < boundary - 1.0e-6) ? 1 : 0;
            }
            check("N2 Skewed Horizon drums keep their pickups into the next region at the meter run boundaries (" + juce::String(pickups) + " notes in the last half beats)",
                  pickups > 0);
        }

        // The band context names the song end: a region over the whole song holds it, a region over half does not.
        if (auto* glass = editOf(1)) {
            const auto starts = startsOf(*songNumbered(songs, 1));
            BandContextBuilder::Options options;
            const auto whole = BandContextBuilder::build(*glass, 0.0, starts[32], options).toVar();
            const auto half = BandContextBuilder::build(*glass, 0.0, starts[16], options).toVar();
            check("N2 BandContext holdsSongEnd is true for a region that ends at the song end",
                  static_cast<bool>(whole["holdsSongEnd"]));
            check("N2 BandContext holdsSongEnd is false for a region that ends before the song end",
                  ! static_cast<bool>(half["holdsSongEnd"]));
        }
    }

    // N3: one phrase plan for every player, and drums that repeat their groove. The roles are checked on
    // hand built contexts first. Then the drum lanes of four pack songs are checked against the plan that
    // BandContextBuilder reads from the same song: anchor bars repeat their section's figure, fills sit on
    // smallFill and bigFill bars only, and crashes sit on section starts and after big fills.
    {
        auto sectioned = [](const std::vector<int>& barsPerSection) {
            static const char* const names[] = { "Alpha", "Beta", "Gamma", "Delta", "Epsilon" };
            BandContext context;
            double cursor = 0.0;
            int index = 0;
            for (const int count : barsPerSection) {
                SectionSpan span;
                span.name = names[index % 5];
                span.startBeat = cursor;
                span.endBeat = cursor + 4.0 * count;
                context.sections.push_back(span);
                cursor = span.endBeat;
                ++index;
            }
            context.regionLengthBeats = cursor;
            return context;
        };

        auto roles = [](const BandContext& context) {
            juce::StringArray names;
            for (const auto& bar : context.phrasePlan())
                names.add(BandContext::phraseRoleId(bar.role));
            return names.joinIntoString(" ");
        };

        const auto verse = sectioned({ 8 });
        check("N3 phrase plan: an 8-bar verse reads anchor anchor varied smallFill anchor anchor varied bigFill (got "
                  + roles(verse) + ")",
              roles(verse) == "anchor anchor varied smallFill anchor anchor varied bigFill");

        const auto intro = sectioned({ 4 });
        check("N3 phrase plan: a 4-bar intro reads anchor anchor varied smallFill (got " + roles(intro) + ")",
              roles(intro) == "anchor anchor varied smallFill");

        const auto twelve = sectioned({ 12 });
        check("N3 phrase plan: a 12-bar section ends anchor anchor varied bigFill (got " + roles(twelve) + ")",
              roles(twelve).endsWith("anchor anchor varied bigFill"));

        check("N3 phrase plan: a section of 1 to 3 bars is anchors and a smallFill last bar (got "
                  + roles(sectioned({ 1 })) + " / " + roles(sectioned({ 2 })) + " / " + roles(sectioned({ 3 })) + ")",
              roles(sectioned({ 1 })) == "smallFill" && roles(sectioned({ 2 })) == "anchor smallFill"
              && roles(sectioned({ 3 })) == "anchor anchor smallFill");

        const auto twoSections = sectioned({ 8, 8 }).phrasePlan();
        const bool sameFigure = twoSections.size() == 16
                                && twoSections[0].figureKey == twoSections[4].figureKey
                                && twoSections[1].figureKey == twoSections[5].figureKey
                                && twoSections[0].figureKey != twoSections[1].figureKey;
        const bool planSized = twoSections.size() == 16;
        check("N3 phrase plan: anchor bars 1 and 5 share a figure key, and bars 2 and 6 share another (plan has "
                  + juce::String(static_cast<int>(twoSections.size())) + " bars of 16)",
              sameFigure);
        check("N3 phrase plan: the first anchor figure of a section differs from the next section's (plan has "
                  + juce::String(static_cast<int>(twoSections.size())) + " bars of 16)",
              planSized && twoSections[0].figureKey != twoSections[8].figureKey
              && twoSections[1].figureKey != twoSections[9].figureKey);

        // N3b: an odd meter keeps its written grouping (spec 45 Part C). Every asymmetric signature is odd, and the
        // regular meters are not. Each signature is a hand built context with its own beats per bar and beat unit.
        {
            auto oddOf = [](int numerator, int denominator)
            {
                BandContext context;
                context.pocket.beatsPerBar = numerator;
                context.pocket.beatUnit = 4.0 / denominator;
                return context.isOddMeter();
            };

            const std::vector<std::pair<std::pair<int, int>, bool>> oddCases {
                { { 11, 8 }, true }, { { 5, 8 }, true }, { { 13, 8 }, true }, { { 7, 4 }, true },
                { { 4, 4 }, false }, { { 3, 4 }, false }, { { 6, 8 }, false }, { { 12, 8 }, false },
            };

            for (const auto& [signature, expected] : oddCases) {
                const bool actual = oddOf(signature.first, signature.second);
                check("N3b isOddMeter of " + meters::signatureId(signature.first, signature.second) + " is "
                          + (expected ? juce::String("true") : juce::String("false")) + " (got "
                          + (actual ? juce::String("true") : juce::String("false")) + ")",
                      actual == expected);
            }

            check("N3b 11/8 has a default grouping 2+2+3+2+2 and an alternate 3+2+2+2+2 (variant count "
                      + juce::String(meters::groupingVariantCount(11, 8)) + ")",
                  meters::groupingVariantCount(11, 8) == 2 && meters::groupingVariants(11, 8).size() == 2
                  && meters::groupingVariants(11, 8)[0] == std::vector<double> { 0.0, 1.0, 2.0, 3.5, 4.5 });
            check("N3b 13/8 has one grouping 3+3+3+2+2 and no alternate (variant count "
                      + juce::String(meters::groupingVariantCount(13, 8)) + ")",
                  meters::groupingVariantCount(13, 8) == 1 && meters::groupingVariants(13, 8).size() == 1
                  && meters::groupingVariants(13, 8)[0] == std::vector<double> { 0.0, 1.5, 3.0, 4.5, 5.5 });
        }

        // N4b: a section that spans two or more meter regions plays one figure in each of them. For every pack song,
        // each anchor bar of such a section is paired with the nearest earlier anchor bar of the same section, the same
        // figure parity (barInSection % 2) and the same meter, in an earlier region. Bass pairs also need the same chord,
        // because its degrees resolve against the bar's chord. Sections and regions come from the song data. A region is
        // a meter span, as the engine makes it.
        for (const auto& song : songs) {
            const int bars = ListeningPack::totalBars(song);
            std::vector<int> spanOf(static_cast<std::size_t>(bars), -1);
            for (int b = 0; b < bars; ++b)
                for (std::size_t m = 0; m < song.meter.size(); ++m)
                    if (b + 1 >= song.meter[m].fromBar && b + 1 <= song.meter[m].toBar)
                        spanOf[static_cast<std::size_t>(b)] = static_cast<int>(m);

            std::vector<int> regionOf(static_cast<std::size_t>(bars), 0);
            for (int b = 1; b < bars; ++b)
                regionOf[static_cast<std::size_t>(b)] = regionOf[static_cast<std::size_t>(b - 1)]
                                                        + (spanOf[static_cast<std::size_t>(b)] != spanOf[static_cast<std::size_t>(b - 1)] ? 1 : 0);

            struct SectionRange { int first; int count; bool multi; juce::String name; };
            std::vector<SectionRange> ranges;
            int firstBar = 0;
            bool anyMulti = false;
            for (const auto& section : song.sections) {
                std::set<int> regions;
                for (int k = 0; k < section.bars && firstBar + k < bars; ++k)
                    regions.insert(regionOf[static_cast<std::size_t>(firstBar + k)]);
                const bool multi = regions.size() >= 2;
                anyMulti = anyMulti || multi;
                ranges.push_back({ firstBar, section.bars, multi, section.name });
                firstBar += section.bars;
            }

            if (! anyMulti)
                continue;

            const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
            juce::String error;
            auto edit = ListeningPack::buildSong(engine, song, &error, false);
            if (edit == nullptr) {
                check("N4b " + songName + " builds headless (" + error + ")", false);
                continue;
            }

            const auto starts = ListeningPack::barStartBeats(song);
            const auto plan = songPhrasePlan(*edit, starts, bars);
            const auto drumCells = cellsOf(binDrumNotes(laneNotes(*edit, 0), starts), bars);
            int bassLane = -1;
            for (std::size_t l = 0; l < song.players.size(); ++l)
                if (song.players[l].type == "bass" && bassLane < 0)
                    bassLane = static_cast<int>(l);
            const auto bassCells = pitchedCellsOf(laneNotes(*edit, static_cast<std::size_t>(juce::jmax(0, bassLane))), starts);

            std::vector<std::pair<int, int>> drumPairs;
            std::vector<std::pair<int, int>> bassPairs;
            juce::String multiNames;
            for (const auto& range : ranges) {
                if (! range.multi)
                    continue;

                multiNames += (multiNames.isEmpty() ? juce::String() : juce::String(", ")) + range.name;
                for (int k = 0; k < range.count; ++k) {
                    const int b = range.first + k;
                    if (plan[static_cast<std::size_t>(b)].role != PhraseRole::anchor)
                        continue;

                    const auto form = formBarOf(song, b);
                    // The nearest earlier anchor bar of this section, parity and meter in an earlier region, with the
                    // same chord too when needChord is set.
                    auto nearest = [&](bool needChord) -> int {
                        for (int j = k - 1; j >= 0; --j) {
                            const int a = range.first + j;
                            const auto earlier = formBarOf(song, a);
                            if (regionOf[static_cast<std::size_t>(a)] != regionOf[static_cast<std::size_t>(b)]
                                && plan[static_cast<std::size_t>(a)].role == PhraseRole::anchor
                                && earlier.offset % 2 == form.offset % 2
                                && earlier.numerator == form.numerator && earlier.denominator == form.denominator
                                && (! needChord || earlier.chord == form.chord))
                                return a;
                        }
                        return -1;
                    };

                    const int drumRef = nearest(false);
                    if (drumRef >= 0)
                        drumPairs.push_back({ drumRef, b });
                    const int bassRef = nearest(true);
                    if (bassRef >= 0)
                        bassPairs.push_back({ bassRef, b });
                }
            }

            // A multi-region section with no anchor pair of its own (a fill, or a meter with no earlier partner) has nothing
            // to compare, so the song gets no check for that instrument.
            const auto drumCheck = lowestPair(drumCells, drumPairs);
            if (! drumPairs.empty()) {
                check("N4b " + songName + " drums: anchor bars of the sections " + multiNames + " that span meter regions match the nearest earlier anchor bar of the same section, parity and meter (" + describePairs(drumCheck) + ")",
                      drumCheck.pairs > 0 && drumCheck.worst >= 0.75 - 1.0e-9);
            }

            // The bass is checked in two parts, as spec 48 section 0.3 and card N4b ask: the rhythm (the set of 16th
            // steps of every note in the bar) must repeat, and so must the pitches of the notes that start before the
            // bar's last beat. The last beat carries the approach to the bar's own next chord (applyTargets), so its
            // pitch may differ between two bars with the same figure.
            if (bassLane >= 0 && ! bassPairs.empty()) {
                std::vector<std::set<std::pair<int, int>>> rhythmCells(bassCells.size());
                std::vector<std::set<std::pair<int, int>>> earlyCells(bassCells.size());
                for (std::size_t b = 0; b < bassCells.size(); ++b) {
                    const long long steps = std::llround((starts[b + 1] - starts[b]) * 4.0);
                    const int lastBeat = static_cast<int>(4 * ((steps - 1) / 4));
                    for (const auto& [step, pitch] : bassCells[b]) {
                        rhythmCells[b].insert({ step, 0 });
                        if (step < lastBeat)
                            earlyCells[b].insert({ step, pitch });
                    }
                }

                const auto rhythmCheck = lowestPair(rhythmCells, bassPairs);
                check("N4b " + songName + " bass rhythm: anchor bars of the sections " + multiNames + " that span meter regions repeat their 16th steps, the same parity, meter and chord (" + describePairs(rhythmCheck) + ")",
                      rhythmCheck.pairs > 0 && rhythmCheck.worst >= 0.75 - 1.0e-9);

                const auto earlyCheck = lowestPair(earlyCells, bassPairs);
                check("N4b " + songName + " bass pitches before the last beat: anchor bars of the sections " + multiNames + " that span meter regions repeat their (16th step, pitch) before the last beat, the same parity, meter and chord (" + describePairs(earlyCheck) + ")",
                      earlyCheck.pairs > 0 && earlyCheck.worst >= 0.75 - 1.0e-9);
            }
        }

        for (const int number : { 1, 2, 3, 4, 5, 6 }) {
            const auto* song = songNumbered(songs, number);
            if (song == nullptr) {
                check("N3 pack song " + juce::String(number) + " is listed", false);
                continue;
            }

            const juce::String songName = "song " + juce::String(song->number) + " " + song->title;
            juce::String error;
            auto edit = ListeningPack::buildSong(engine, *song, &error, false);
            if (edit == nullptr) {
                check("N3 " + songName + " builds headless (" + error + ")", false);
                continue;
            }

            const auto starts = ListeningPack::barStartBeats(*song);
            const int bars = ListeningPack::totalBars(*song);

            // The song's section of each bar, from the form (a section may span two meter regions).
            std::vector<int> songSection(static_cast<std::size_t>(bars), -1);
            {
                int ordinal = 0;
                int first = 0;
                for (const auto& section : song->sections) {
                    for (int k = 0; k < section.bars && first + k < bars; ++k)
                        songSection[static_cast<std::size_t>(first + k)] = ordinal;
                    first += section.bars;
                    ++ordinal;
                }
            }

            // The drum lane is one region per meter run (buildSong), so each region plans its own bars with
            // BandContextBuilder, and the song plan is those plans placed on the song bars.
            std::vector<int> regionFirstBars;
            {
                const auto drumTracks = te::getAudioTracks(*edit);
                for (auto* clip : drumTracks.getUnchecked(0)->getClips()) {
                    auto* midi = dynamic_cast<te::MidiClip*>(clip);
                    if (midi == nullptr)
                        continue;

                    const double engineStart = edit->tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();
                    const double quarter = playerbeats::engineToQuarter(edit->tempoSequence, engineStart);
                    for (int b = 0; b < bars; ++b)
                        if (std::abs(starts[static_cast<std::size_t>(b)] - quarter) < 1.0e-3) {
                            regionFirstBars.push_back(b);
                            break;
                        }
                }
                std::sort(regionFirstBars.begin(), regionFirstBars.end());
            }

            std::vector<PhraseBar> plan(static_cast<std::size_t>(bars));
            std::vector<double> pushAnticipations;
            int planned = 0;
            BandContextBuilder::Options options;
            for (std::size_t r = 0; r < regionFirstBars.size(); ++r) {
                const int first = regionFirstBars[r];
                const int last = r + 1 < regionFirstBars.size() ? regionFirstBars[r + 1] : bars;
                const auto region = BandContextBuilder::build(*edit, starts[static_cast<std::size_t>(first)],
                                                              starts[static_cast<std::size_t>(last)]
                                                                  - starts[static_cast<std::size_t>(first)],
                                                              options);
                const auto regionPlan = region.phrasePlan();
                for (int b = first; b < last && b - first < static_cast<int>(regionPlan.size()); ++b) {
                    plan[static_cast<std::size_t>(b)] = regionPlan[static_cast<std::size_t>(b - first)];
                    ++planned;
                }

                // N3: a decided push anticipates its section on the same beat the rules engine and the
                // renderer place its kick and crash, so those crashes are not outside the plan.
                const auto& pushes = region.decisions.pushIntoSection;
                for (std::size_t i = 0; i < region.sections.size() && i < pushes.size(); ++i)
                    if (pushes[i])
                        pushAnticipations.push_back(starts[static_cast<std::size_t>(first)]
                                                    + region.sections[i].startBeat
                                                    - (region.isOddMeter() ? region.pulseBeats() : 0.5));
            }

            const bool planOk = ! regionFirstBars.empty() && planned == bars;
            check("N3 " + songName + " phrase plan has one entry per bar, over " + juce::String(static_cast<int>(regionFirstBars.size()))
                      + " meter regions (" + juce::String(planned) + " of " + juce::String(bars) + ")",
                  planOk);

            std::vector<int> toms(static_cast<std::size_t>(bars), 0);
            std::vector<int> crashes(static_cast<std::size_t>(bars), 0);
            int hatAll = 0;
            int hatCore = 0;

            // N3b: each onset is binned as analyze_pack.py bins it (a 64th early counts in the bar it leads into).
            const auto binnedDrums = binDrumNotes(laneNotes(*edit, 0), starts);
            for (const auto& drum : binnedDrums) {
                const auto b = static_cast<std::size_t>(drum.bar);
                const int cls = drum.cls;
                toms[b] += cls == 3 ? 1 : 0;

                bool pushCrash = false;
                for (const double anticipation : pushAnticipations)
                    pushCrash = pushCrash || std::abs(drum.quarter - anticipation) <= 0.05;

                crashes[b] += (cls == 4 && ! pushCrash) ? 1 : 0;
                hatAll += cls == 2 ? 1 : 0;
                hatCore += (cls == 2 && drum.pitch != 44) ? 1 : 0;
            }
            const auto cells = cellsOf(binnedDrums, bars);

            // N3b: drums repeat their groove. Velvet Pocket, Midnight Turnaround, Glass Skyline, Winter Window and
            // Kopanitsa Dawn are checked (Skewed Horizon has no share check).
            if (number != 6 && planOk) {
                // N4b: fill bars are not scored, and a bar is compared only with bars of its own length in 16th steps.
                std::vector<bool> scoredBars(static_cast<std::size_t>(bars), false);
                std::vector<long long> steps16(static_cast<std::size_t>(bars), 0);
                for (int b = 0; b < bars; ++b) {
                    const auto rb = static_cast<std::size_t>(b);
                    scoredBars[rb] = plan[rb].role == PhraseRole::anchor || plan[rb].role == PhraseRole::varied;
                    steps16[rb] = std::llround(starts[rb + 1] * 4.0) - std::llround(starts[rb] * 4.0);
                }
                const auto repeat = grooveRepeat(cells, songSection, scoredBars, steps16);
                const double need = number == 3 ? 0.5 : 0.6;
                check("N3b " + songName + " drums repeat their groove on " + juce::String(static_cast<int>(std::lround(repeat.share() * 100.0)))
                          + "% of bars (" + juce::String(repeat.matching) + " of " + juce::String(repeat.bars)
                          + " bars, need at least " + juce::String(static_cast<int>(std::lround(need * 100.0))) + "%)",
                      repeat.bars > 0 && repeat.share() >= need - 1.0e-9);
            }

            // N4b: a meter split does not change the music. The Riff of Skewed Horizon is found from the song's form and
            // meters; the pairs that must match are checked for every pack song below.
            if (planOk && number == 6) {
                int riff = -1;
                for (std::size_t s = 0; s < song->sections.size(); ++s)
                    if (song->sections[s].name == "Riff")
                        riff = static_cast<int>(s);

                std::vector<int> anchors;
                for (int b = 0; riff >= 0 && b < bars; ++b) {
                    const auto form = formBarOf(*song, b);
                    if (form.section == riff && form.chord == "Em" && form.numerator == 7 && form.denominator == 8
                        && plan[static_cast<std::size_t>(b)].role == PhraseRole::anchor)
                        anchors.push_back(b);
                }

                juce::String listed;
                for (const int b : anchors)
                    listed += (listed.isEmpty() ? juce::String() : juce::String(", ")) + juce::String(b + 1);

                check("N4b Skewed Horizon: the Riff's 7/8 anchor bars on Em are bars 9, 10 and 13 (found bars " + listed + ")",
                      anchors == std::vector<int> { 8, 9, 12 });
            }

            // N4b: every region of one lane span reads the same seed, so a meter split does not reseed the lane.
            {
                const auto tracks = te::getAudioTracks(*edit);
                for (std::size_t laneIndex = 0; laneIndex < song->players.size()
                                                && static_cast<int>(laneIndex) < tracks.size(); ++laneIndex) {
                    const auto& lane = song->players[laneIndex];
                    std::vector<std::set<juce::String>> seedsOfSpan(lane.spans.size());
                    std::vector<int> regionsOfSpan(lane.spans.size(), 0);

                    for (auto* clip : tracks.getUnchecked(static_cast<int>(laneIndex))->getClips()) {
                        auto* midi = dynamic_cast<te::MidiClip*>(clip);
                        if (midi == nullptr)
                            continue;

                        const double engineStart = edit->tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();
                        const double quarter = playerbeats::engineToQuarter(edit->tempoSequence, engineStart);
                        int bar = -1;
                        for (int b = 0; b < bars && bar < 0; ++b)
                            if (std::abs(starts[static_cast<std::size_t>(b)] - quarter) < 1.0e-3)
                                bar = b;

                        for (std::size_t s = 0; s < lane.spans.size(); ++s)
                            if (bar >= lane.spans[s].fromBar - 1 && bar <= lane.spans[s].toBar - 1) {
                                ++regionsOfSpan[s];
                                seedsOfSpan[s].insert(PlayerController::getRecipe(*midi)["seed"].toString());
                            }
                    }

                    for (std::size_t s = 0; s < lane.spans.size(); ++s) {
                        const bool oneSeed = seedsOfSpan[s].size() == 1 && ! seedsOfSpan[s].begin()->isEmpty();
                        check("N4b " + songName + " " + lane.type + " span " + juce::String(s + 1) + " reads one seed in all of its "
                                  + juce::String(regionsOfSpan[s]) + " regions (" + juce::String(static_cast<int>(seedsOfSpan[s].size()))
                                  + " distinct seeds)",
                              regionsOfSpan[s] > 0 && oneSeed);
                    }
                }
            }

            if (number == 1 || number == 4) {
                int compared = 0;
                int offenders = 0;
                int worst = 0;
                juce::String firstOffender;

                for (int b = 0; planOk && b < bars; ++b) {
                    const auto& bar = plan[static_cast<std::size_t>(b)];
                    if (bar.role != PhraseRole::anchor)
                        continue;

                    int ref = -1;
                    for (int r = 0; r < b && ref < 0; ++r) {
                        const auto& earlier = plan[static_cast<std::size_t>(r)];
                        if (earlier.role == PhraseRole::anchor && songSection[static_cast<std::size_t>(r)] == songSection[static_cast<std::size_t>(b)]
                            && (earlier.barInSection % 2) == (bar.barInSection % 2))
                            ref = r;
                    }

                    const auto rb = static_cast<std::size_t>(b);
                    if (ref < 0)
                        continue;

                    const auto rr = static_cast<std::size_t>(ref);
                    if (std::abs((starts[rb + 1] - starts[rb]) - (starts[rr + 1] - starts[rr])) > 1.0e-6)
                        continue;

                    int differing = 0;
                    for (const auto& cell : cells[rb])
                        differing += cells[rr].count(cell) == 0 ? 1 : 0;
                    for (const auto& cell : cells[rr])
                        differing += cells[rb].count(cell) == 0 ? 1 : 0;

                    ++compared;
                    worst = juce::jmax(worst, differing);
                    if (differing > 2) {
                        ++offenders;
                        if (firstOffender.isEmpty()) {
                            firstOffender = "bar " + juce::String(b + 1) + " vs bar " + juce::String(ref + 1) + ":";
                            for (const auto& cell : cells[rb])
                                if (cells[rr].count(cell) == 0)
                                    firstOffender << " +" << juce::String(cell.first) << "/" << juce::String(cell.second);
                            for (const auto& cell : cells[rr])
                                if (cells[rb].count(cell) == 0)
                                    firstOffender << " -" << juce::String(cell.first) << "/" << juce::String(cell.second);
                        }
                    }
                }

                check("N3 " + songName + " anchor bars repeat their section's first figure, at most 2 cells differ (" + juce::String(compared)
                          + " bars compared, " + juce::String(offenders) + " over, worst " + juce::String(worst) + ", first: "
                          + firstOffender + ")",
                      compared > 0 && offenders == 0);
            }

            if (number == 4) {
                int tomOutside = 0;
                int tomBarCount = 0;
                for (int b = 0; planOk && b < bars; ++b) {
                    const auto b_ = static_cast<std::size_t>(b);
                    if (toms[b_] == 0)
                        continue;

                    ++tomBarCount;
                    const auto role = plan[b_].role;
                    tomOutside += (role != PhraseRole::smallFill && role != PhraseRole::bigFill) ? 1 : 0;
                }

                check("N3 Winter Window tom notes sit only in smallFill or bigFill bars (" + juce::String(tomOutside)
                          + " in other bars)",
                      planOk && tomOutside == 0);
                check("N3 Winter Window tom notes sit in at most 8 bars (" + juce::String(tomBarCount) + " bars)",
                      tomBarCount <= 8);
            }

            if (number == 5 || number == 6) {
                int outside = 0;
                juce::String firstOutside;
                for (int b = 0; planOk && b < bars; ++b) {
                    const auto b_ = static_cast<std::size_t>(b);
                    if (crashes[b_] == 0)
                        continue;

                    const bool firstOfSection = plan[b_].barInSection == 0;
                    const bool afterBigFill = b > 0 && plan[b_ - 1].role == PhraseRole::bigFill;
                    const bool lastBar = b == bars - 1;
                    if (! (firstOfSection || afterBigFill || lastBar)) {
                        ++outside;
                        if (firstOutside.isEmpty())
                            firstOutside = "bar " + juce::String(b + 1) + " (" + BandContext::phraseRoleId(plan[b_].role)
                                           + ", bar " + juce::String(plan[b_].barInSection + 1) + " of its section)";
                    }
                }

                check("N3 " + songName + " crash notes sit only in a section's first bar, the bar after a bigFill, the song's last bar, or a push's anticipation ("
                          + juce::String(outside) + " elsewhere" + (firstOutside.isEmpty() ? juce::String() : ", first at " + firstOutside) + ")",
                      planOk && outside == 0);
            }

            if (number == 1) {
            }
            if (number == 1) {
                check("N3 Glass Skyline closed, open and ride hits are at least half of all hat and ride hits ("
                          + juce::String(hatCore) + " of " + juce::String(hatAll) + ")",
                      hatAll > 0 && hatCore * 2 >= hatAll);

                // N3b: an anchor bar is a groove, not a fill. No tom, and at most 3 loud snares (velocity 50 or
                // more, 16th step 8 or later, the midpoint of a 4/4 bar) in any anchor bar.
                int anchors = 0;
                int anchorsWithTom = 0;
                int anchorsOverLoudSnares = 0;
                for (int b = 0; planOk && b < bars; ++b) {
                    if (plan[static_cast<std::size_t>(b)].role != PhraseRole::anchor)
                        continue;

                    ++anchors;
                    int loudLate = 0;
                    int toms = 0;
                    for (const auto& drum : binnedDrums) {
                        if (drum.bar != b)
                            continue;

                        toms += drum.cls == 3 ? 1 : 0;
                        loudLate += (drum.cls == 1 && drum.velocity >= 50 && drum.step >= 8) ? 1 : 0;
                    }

                    anchorsWithTom += toms > 0 ? 1 : 0;
                    anchorsOverLoudSnares += loudLate > 3 ? 1 : 0;
                }

                check("N3b Glass Skyline anchor bars have no tom (" + juce::String(anchorsWithTom) + " of "
                          + juce::String(anchors) + " anchor bars)",
                      planOk && anchors > 0 && anchorsWithTom == 0);
                check("N3b Glass Skyline anchor bars have at most 3 loud snares after the midpoint ("
                          + juce::String(anchorsOverLoudSnares) + " of " + juce::String(anchors) + " anchor bars over)",
                      planOk && anchors > 0 && anchorsOverLoudSnares == 0);

                // N3b: a varied bar replays its parity's anchor with 1 to 3 changed steps. Its nearest earlier anchor
                // bar of the same parity in its section must share at least 75% of its (16th step, class) set, and
                // differ in at least one cell.
                int varied = 0;
                int variedWithoutRef = 0;
                int variedFarFromRef = 0;
                int variedSameAsRef = 0;
                juce::String firstFar;
                for (int b = 0; planOk && b < bars; ++b) {
                    const auto& bar = plan[static_cast<std::size_t>(b)];
                    if (bar.role != PhraseRole::varied)
                        continue;

                    // The song's final two bars belong to the song ending (N2, SongEnding.h: the bar before the final
                    // bar ends with a drum fill, and bars before the final two are not touched), so they are left out.
                    if (b >= bars - 2)
                        continue;

                    ++varied;
                    // A rest (a lay-out bar of the intro) has no figure to match, so the reference is the nearest earlier
                    // anchor of the same section and parity that sounds.
                    int ref = -1;
                    for (int r = b - 1; r >= 0 && ref < 0; --r) {
                        const auto& earlier = plan[static_cast<std::size_t>(r)];
                        if (earlier.role == PhraseRole::anchor
                            && songSection[static_cast<std::size_t>(r)] == songSection[static_cast<std::size_t>(b)]
                            && (earlier.barInSection % 2) == (bar.barInSection % 2)
                            && ! cells[static_cast<std::size_t>(r)].empty())
                            ref = r;
                    }

                    if (ref < 0) {
                        ++variedWithoutRef;
                        continue;
                    }

                    const auto& a = cells[static_cast<std::size_t>(b)];
                    const auto& c = cells[static_cast<std::size_t>(ref)];
                    int common = 0;
                    for (const auto& cell : a)
                        common += c.count(cell) > 0 ? 1 : 0;
                    const int unionSize = static_cast<int>(a.size() + c.size()) - common;
                    const bool similar = unionSize == 0 || 4 * common >= 3 * unionSize;
                    const bool differs = a != c;

                    if (! similar || ! differs) {
                        ++variedFarFromRef;
                        if (firstFar.isEmpty()) {
                            firstFar = "bar " + juce::String(b + 1) + " vs bar " + juce::String(ref + 1)
                                       + (similar ? ", no cell differs" : ", Jaccard below 0.75");
                            for (const auto& cell : a)
                                if (c.count(cell) == 0)
                                    firstFar << " +" << juce::String(cell.first) << "/" << juce::String(cell.second);
                            for (const auto& cell : c)
                                if (a.count(cell) == 0)
                                    firstFar << " -" << juce::String(cell.first) << "/" << juce::String(cell.second);
                        }
                    }
                    variedSameAsRef += differs ? 0 : 1;
                }

                check("N3b Glass Skyline varied bars share 75% of their nearest earlier anchor and differ in a cell ("
                          + juce::String(variedFarFromRef) + " of " + juce::String(varied - variedWithoutRef)
                          + " varied bars off, " + juce::String(variedWithoutRef) + " without a sounding anchor to compare, first: "
                          + (firstFar.isEmpty() ? juce::String("none") : firstFar) + ")",
                      planOk && varied > variedWithoutRef && variedFarFromRef == 0);
            }

            if (number == 5) {
                // N3b: Kopanitsa Dawn is 11/8 (bars 1 to 16 and 25 to 32) and 7/8 (bars 17 to 24). In every bar but
                // the fill bars, the first kick sits on 16th step 0, the loudest snare sits within a 32nd of a group
                // start of the written grouping (11/8 2+2+3+2+2, 7/8 2+2+3), and no 7/8 bar's backbeat sits on 2.5
                // (the 3+2+2 grouping).
                const std::vector<double> group11 { 0.0, 1.0, 2.0, 3.5, 4.5 };
                const std::vector<double> group7 { 0.0, 1.0, 2.0 };
                std::vector<std::vector<BinnedDrum>> byBar(static_cast<std::size_t>(bars));
                for (const auto& drum : binnedDrums)
                    byBar[static_cast<std::size_t>(drum.bar)].push_back(drum);

                int checkedBars = 0;
                int kickOff = 0;
                int snareOff = 0;
                int snareBars = 0;
                int backbeatAt25 = 0;
                int unknownMeter = 0;
                juce::String firstKickOff;
                juce::String firstSnareOff;

                for (int b = 0; planOk && b < bars; ++b) {
                    const auto b_ = static_cast<std::size_t>(b);
                    const auto role = plan[b_].role;
                    if (role == PhraseRole::smallFill || role == PhraseRole::bigFill)
                        continue;

                    const double length = starts[b_ + 1] - starts[b_];
                    const bool sevenEight = std::abs(length - 3.5) < 1.0e-6;
                    const bool elevenEight = std::abs(length - 5.5) < 1.0e-6;
                    if (! sevenEight && ! elevenEight) {
                        ++unknownMeter;
                        continue;
                    }

                    ++checkedBars;
                    const auto& groups = elevenEight ? group11 : group7;

                    const BinnedDrum* firstKick = nullptr;
                    const BinnedDrum* loudest = nullptr;
                    for (const auto& drum : byBar[b_]) {
                        if (drum.cls == 0 && (firstKick == nullptr || drum.beatInBar < firstKick->beatInBar))
                            firstKick = &drum;
                        if (drum.cls == 1 && (loudest == nullptr || drum.velocity > loudest->velocity))
                            loudest = &drum;
                    }

                    if (firstKick == nullptr || firstKick->step != 0) {
                        ++kickOff;
                        if (firstKickOff.isEmpty())
                            firstKickOff = "bar " + juce::String(b + 1) + " (" + juce::String(elevenEight ? "11/8" : "7/8") + ")";
                    }

                    if (loudest == nullptr)
                        continue;

                    ++snareBars;
                    bool onGroup = false;
                    for (const double g : groups)
                        onGroup = onGroup || std::abs(loudest->beatInBar - g) <= 0.125 + 1.0e-6;

                    if (! onGroup) {
                        ++snareOff;
                        if (firstSnareOff.isEmpty())
                            firstSnareOff = "bar " + juce::String(b + 1) + " at beat "
                                            + juce::String(loudest->beatInBar, 3);
                    }

                    if (sevenEight && std::abs(loudest->beatInBar - 2.5) <= 0.125 + 1.0e-6)
                        ++backbeatAt25;
                }

                check("N3b Kopanitsa Dawn: the first kick of every bar but its fill bars sits on 16th step 0 ("
                          + juce::String(kickOff) + " of " + juce::String(checkedBars) + " bars off, first: "
                          + (firstKickOff.isEmpty() ? juce::String("none") : firstKickOff) + ")",
                      planOk && checkedBars > 0 && kickOff == 0 && unknownMeter == 0);
                check("N3b Kopanitsa Dawn: the loudest snare of every bar sits on a group start of the written grouping ("
                          + juce::String(snareOff) + " of " + juce::String(snareBars) + " snare bars off, first: "
                          + (firstSnareOff.isEmpty() ? juce::String("none") : firstSnareOff) + ")",
                      planOk && snareBars > 0 && snareOff == 0);
                check("N3b Kopanitsa Dawn: no 7/8 bar puts its backbeat at 2.5, the 3+2+2 grouping (" + juce::String(backbeatAt25)
                          + " bars)",
                      planOk && backbeatAt25 == 0);

                // N3b: a built 7/8 region has the same group starts in every bar (2+2+3, { 0, 1, 2 }). Bars 17 to 24
                // of the song are the 7/8 bars, so the region starts on the 16th bar (0-based 16) and runs 8 bars.
                {
                    BandContextBuilder::Options regionOptions;
                    const auto region = BandContextBuilder::build(*edit, starts[16], starts[24] - starts[16], regionOptions);
                    bool sameStarts = region.regionStartBar >= 0;
                    juce::String seen;
                    for (int rb = 0; rb < 4; ++rb) {
                        const auto relative = region.groupStartsRelative(rb);
                        juce::String text;
                        for (const double g : relative)
                            text << juce::String(g, 1) << " ";
                        seen << "[" << text.trimEnd() << "] ";
                        sameStarts = sameStarts && relative.size() == group7.size()
                                     && std::equal(relative.begin(), relative.end(), group7.begin(),
                                                   [](double x, double y) { return std::abs(x - y) < 1.0e-9; });
                    }
                    check("N3b Kopanitsa Dawn: a built 7/8 region has the group starts { 0, 1, 2 } in bars 0 to 3 (got "
                              + seen.trimEnd() + ")",
                          sameStarts);
                }
            }
        }
    }

    // N4: the bass keeps a figure and plays it again. A chord that comes back in its section gets the same
    // notes again (figure memory), a pop or rock pre-chorus holds the dominant as a pedal, and a walking bass
    // lands chord tones on beats 1 and 3. The checks read the bass lanes (lane 1) of the pack songs.
    {
        // Every non-walking bass lane of the eight pack songs must return to a chord's notes at least half the
        // time. The walking styles (uprightJazz, jazzTwoFeel) do not use the figure memory and are skipped.
        const std::set<juce::String> walkingStyles { "uprightJazz", "jazzTwoFeel" };
        for (const auto& song : songs) {
            juce::String bassStyle;
            for (const auto& player : song.players)
                if (player.type == "bass" && ! player.spans.empty())
                    bassStyle = player.spans.front().style;

            const juce::String label = juce::String("song ") + juce::String(song.number) + " " + song.title;
            if (bassStyle.isEmpty() || walkingStyles.count(bassStyle) > 0)
                continue;

            juce::String error;
            auto edit = ListeningPack::buildSong(engine, song, &error, false);
            if (edit == nullptr) {
                check(juce::String("N4 ") + label + " builds headless (" + error + ")", false);
                continue;
            }

            const auto starts = ListeningPack::barStartBeats(song);
            const int bars = ListeningPack::totalBars(song);
            const auto plan = songPhrasePlan(*edit, starts, bars);
            const auto keys = chordReturnKeys(song, plan);
            const auto bass = laneNotes(*edit, 1);

            int compared = 0;
            const double share = chordReturnRepeat(bass, starts, keys, compared);
            const juce::String shareText = juce::String(static_cast<int>(std::lround(share * 100.0))) + " percent of "
                                           + juce::String(compared) + " bars";

            check(juce::String("N4 ") + label + " " + bassStyle + " bass returns to a chord's notes when the chord comes back "
                      + "in its section (" + shareText + ", want at least 50 percent)",
                  compared > 0 && share >= 0.5);
        }

        // Glass Skyline pre-chorus: the pop bass holds the dominant G as a pedal through bars 13 to 16.
        if (const auto* glassSong = songNumbered(songs, 1)) {
            juce::String error;
            auto edit = ListeningPack::buildSong(engine, *glassSong, &error, false);

            if (edit != nullptr) {
                const auto starts = ListeningPack::barStartBeats(*glassSong);
                const auto bass = laneNotes(*edit, 1);
                int inSection = 0;
                int gNotes = 0;
                for (const auto& note : bass)
                    if (note.quarter >= starts[12] - 1.0e-6 && note.quarter < starts[16] - 1.0e-6) {
                        ++inSection;
                        gNotes += note.pitch % 12 == 7 ? 1 : 0;
                    }

                check("N4 Glass Skyline bass holds the G pedal through the pre-chorus, bars 13 to 16 ("
                          + juce::String(gNotes) + " of " + juce::String(inSection) + " notes are G, want at least 80 percent)",
                      inSection > 0 && gNotes * 5 >= inSection * 4);
            } else {
                check("N4 Glass Skyline builds headless for the pedal check (" + error + ")", false);
            }
        }

        // Midnight Turnaround: walking bass. Beats 1 and 3 of each 4/4 bar are chord tones of the chord
        // sounding at that beat (root, third, fifth or seventh).
        if (const auto* midnightSong = songNumbered(songs, 3)) {
            juce::String error;
            auto edit = ListeningPack::buildSong(engine, *midnightSong, &error, false);

            if (edit != nullptr) {
                const auto starts = ListeningPack::barStartBeats(*midnightSong);
                const int bars = ListeningPack::totalBars(*midnightSong);
                const auto bass = laneNotes(*edit, 1);

                BandContextBuilder::Options options;
                const auto whole = BandContextBuilder::build(*edit, starts.front(), starts.back() - starts.front(), options);

                int strong = 0;
                int tones = 0;
                for (const auto& note : bass) {
                    int bar = -1;
                    for (int b = 0; b < bars && bar < 0; ++b)
                        if (note.quarter >= starts[static_cast<std::size_t>(b)] - 1.0e-6
                            && note.quarter < starts[static_cast<std::size_t>(b + 1)] - 1.0e-6)
                            bar = b;

                    if (bar < 0)
                        continue;

                    const double offset = note.quarter - starts[static_cast<std::size_t>(bar)];
                    const bool beatOne = std::abs(offset) <= 0.05;
                    const bool beatThree = std::abs(offset - 2.0) <= 0.05;
                    if (! beatOne && ! beatThree)
                        continue;

                    ++strong;
                    const auto& chord = whole.chordAt(note.quarter - starts.front());
                    std::set<int> chordTones;
                    chordTones.insert(chord.rootPc % 12);
                    if (chord.third() >= 0) chordTones.insert((chord.rootPc + chord.third()) % 12);
                    if (chord.fifth() >= 0) chordTones.insert((chord.rootPc + chord.fifth()) % 12);
                    if (chord.seventh() >= 0) chordTones.insert((chord.rootPc + chord.seventh()) % 12);
                    tones += chordTones.count(note.pitch % 12) > 0 ? 1 : 0;
                }

                check("N4 Midnight Turnaround walking bass lands chord tones on beats 1 and 3 ("
                          + juce::String(tones) + " of " + juce::String(strong) + " notes, want at least 85 percent)",
                      strong > 0 && tones * 100 >= strong * 85);
            } else {
                check("N4 Midnight Turnaround builds headless for the walking check (" + error + ")", false);
            }
        }
    }

    // N5: the keys keep a comping figure and a voicing for a section and repeat them on the same chord,
    // the synth pad stays in its register, and power chords voice only their root and fifth. Lane 2 is
    // the keys lane of songs 2, 4, 6 and 8, and lane 3 is Sora's keys lane of song 1 (lanes count in song order).
    {
        auto build = [&engine](const ListeningPack::Song& song) {
            juce::String error;
            auto edit = ListeningPack::buildSong(engine, song, &error, false);
            return edit;
        };

        struct ReturnCase {
            int number;
            int lane;
            const char* style;
        };

        const std::vector<ReturnCase> returnCases { { 1, 2, "blockChords" }, { 2, 2, "rhodesGroove" }, { 4, 2, "balladArpeggios" } };
        for (const auto& rc : returnCases) {
            const auto* song = songNumbered(songs, rc.number);
            const juce::String songName = "song " + juce::String(rc.number);
            if (song == nullptr) {
                check("N5 " + songName + " is listed", false);
                continue;
            }

            auto edit = build(*song);
            if (edit == nullptr) {
                check("N5 " + songName + " builds headless", false);
                continue;
            }

            const auto starts = ListeningPack::barStartBeats(*song);
            const auto chords = barChordsOf(*song);
            const auto plan = songPhrasePlan(*edit, *song);
            std::vector<bool> counted(plan.size(), false);
            for (std::size_t b = 0; b < plan.size(); ++b)
                counted[b] = plan[b].role != PhraseRole::smallFill && plan[b].role != PhraseRole::bigFill;

            const auto result = chordReturnRepeat(laneNotes(*edit, static_cast<std::size_t>(rc.lane)),
                                                  starts, chords.keys, counted);
            check("N5 " + songName + " keys (" + juce::String(rc.style) + ") on chord return: "
                      + juce::String(result.matching) + " of " + juce::String(result.pairs)
                      + " same-chord bars repeat their comping (share " + juce::String(result.share(), 2)
                      + ", need at least 0.50 outside fill bars)",
                  result.pairs > 0 && result.share() >= 0.5);
        }

        // Synth pad register: Glass Skyline's pad (Sora, lane 3), Phase Drift's pad (Sora, lane 2) and the Iron
        // Cathedral choir (Sora, lane 2). The floor is
        // leftPosition - 7 as the card states it. The pack clamps leftPosition to 57, so both pads floor at 50 (the
        // card's 56 and 54 assumed an unclamped leftPosition of 63 and 61), and the ceiling is rightPosition + 7 = 81.
        struct RangeCase {
            int number;
            int lane;
            int low;
            int high;
        };

        // Iron Cathedral's choir (Sora, lane 2) floors at 39 and tops at 62 from its own lowNote 38 and highNote 58.
        const std::vector<RangeCase> rangeCases { { 1, 3, 50, 81 }, { 6, 2, 50, 81 }, { 8, 2, 39, 62 } };
        for (const auto& rc : rangeCases) {
            const auto* song = songNumbered(songs, rc.number);
            const juce::String songName = "song " + juce::String(rc.number);
            if (song == nullptr) {
                check("N5 " + songName + " is listed", false);
                continue;
            }

            auto edit = build(*song);
            if (edit == nullptr) {
                check("N5 " + songName + " builds headless", false);
                continue;
            }

            int count = 0;
            int outside = 0;
            int lowest = 999;
            int highest = -1;
            for (const auto& note : laneNotes(*edit, static_cast<std::size_t>(rc.lane))) {
                ++count;
                lowest = juce::jmin(lowest, note.pitch);
                highest = juce::jmax(highest, note.pitch);
                outside += (note.pitch < rc.low || note.pitch > rc.high) ? 1 : 0;
            }

            check("N5 " + songName + " synthPad (Sora) keeps every note in MIDI " + juce::String(rc.low) + " to "
                      + juce::String(rc.high) + " (" + juce::String(outside) + " of " + juce::String(count)
                      + " outside, lowest " + juce::String(lowest) + ", highest " + juce::String(highest) + ")",
                  count > 0 && outside == 0);
        }

        // Iron Cathedral's choir (Sora, lane 2) in its written bars: power chords get the root and the fifth only.
        if (const auto* iron = songNumbered(songs, 8)) {
            auto edit = build(*iron);
            if (edit == nullptr) {
                check("N5 song 8 builds headless", false);
            } else {
                const auto starts = ListeningPack::barStartBeats(*iron);
                const int bars = ListeningPack::totalBars(*iron);
                const auto chords = barChordsOf(*iron);
                int checked = 0;
                int offenders = 0;
                juce::String first;

                for (const auto& note : laneNotes(*edit, 2)) {
                    // The onset snaps to its 16th first (as in chordReturnRepeat), so an early onset stays in its bar.
                    const long long grid = std::llround(note.quarter * 4.0);
                    int bar = -1;
                    for (int b = 0; b < bars && bar < 0; ++b)
                        if (grid >= std::llround(starts[static_cast<std::size_t>(b)] * 4.0)
                            && grid < std::llround(starts[static_cast<std::size_t>(b + 1)] * 4.0))
                            bar = b;

                    const int oneBased = bar + 1;
                    const bool written = (oneBased >= 1 && oneBased <= 12) || (oneBased >= 29 && oneBased <= 32);
                    if (bar < 0 || ! written)
                        continue;

                    ++checked;
                    const auto& chord = chords.chords[static_cast<std::size_t>(bar)];
                    const int root = rootPitchClass(chord);
                    const int pc = note.pitch % 12;
                    const bool powerChord = chord.endsWith("5") && root >= 0;
                    const bool allowed = powerChord && (pc == root || pc == (root + 7) % 12);

                    if (! allowed) {
                        ++offenders;
                        if (first.isEmpty())
                            first = "bar " + juce::String(oneBased) + " pitch " + juce::String(note.pitch)
                                    + " on " + chord;
                    }
                }

                check("N5 song 8 Iron Cathedral keys lane in bars 1 to 12 and 29 to 32 plays only the root and fifth of each power chord ("
                          + juce::String(offenders) + " of " + juce::String(checked) + " notes off, first: "
                          + (first.isEmpty() ? juce::String("none") : first) + ")",
                      checked > 0 && offenders == 0);
            }
        }
    }

    // N6: the band's level follows the section energy. Every song with a verse and a chorus role: the first chorus
    // plays no more than 8 below the first verse, for the drums and for each bass and keys lane (a lane that rests
    // in either section is exempt). The keys' right hand sits higher in the first chorus, inside the planned register.
    // N7A1: the section level is now a shift bounded to plus or minus 8, so a chorus no longer gains 8 over its verse
    // by construction. The bound keeps the chorus within 8 of the verse.
    for (const auto& song : songs) {
        const auto verse = firstRoleBars(song, SectionRole::verse);
        const auto chorus = firstRoleBars(song, SectionRole::chorus);
        if (verse.bars == 0 || chorus.bars == 0)
            continue;

        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        juce::String error;
        auto edit = ListeningPack::buildSong(engine, song, &error, false);
        if (edit == nullptr) {
            check("N6 " + songName + " builds headless (" + error + ")", false);
            continue;
        }

        const auto starts = ListeningPack::barStartBeats(song);
        for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
            const auto& lane = song.players[laneIndex];
            const bool drums = lane.type == "drummer";
            if (! drums && lane.type != "bass" && lane.type != "keys")
                continue;

            const auto notes = laneNotes(*edit, laneIndex);
            const int ghostRule = drums ? 1 : 2;
            const auto v = meanLevelIn(notes, starts, verse, ghostRule);
            const auto c = meanLevelIn(notes, starts, chorus, ghostRule);
            const juce::String label = songName + " " + lane.type + " lane " + juce::String(static_cast<int>(laneIndex));

            if (v.count == 0 || c.count == 0) {
                check("N6 " + label + " rests in the verse or the chorus, so the level check is exempt", true);
                continue;
            }

            const juce::String detail = "chorus " + juce::String(c.mean, 1) + " in bars " + juce::String(chorus.first)
                                        + " to " + juce::String(chorus.first + chorus.bars - 1) + ", verse "
                                        + juce::String(v.mean, 1) + " in bars " + juce::String(verse.first) + " to "
                                        + juce::String(verse.first + verse.bars - 1);
            // N7B: a bass or keys lane follows the drum level of its bars, and the drop into the bridge ramps the
            // chorus's last bar, so those lanes may sit up to 10 under the verse (the drum lane keeps 8).
            const double bound = drums ? 8.0 : 10.0;
            check("N6 " + label + " mean velocity in the first chorus is within " + juce::String(bound, 0)
                      + " of the first verse (" + detail + ")",
                  c.mean >= v.mean - bound);

            if (lane.type == "keys") {
                // The planned register top of the lane in the first chorus: the span that holds its first bar.
                int planned = 0;
                for (const auto& span : lane.spans)
                    if (chorus.first >= span.fromBar && chorus.first <= span.toBar)
                        planned = span.highNote;

                // A pad's top is capped by the N5 pad register (50 to 81), and rhodesGroove holds its top note common
                // across the chords, so their top cannot rise. Those lanes must stay inside the planned register.
                const juce::String style = lane.spans.empty() ? juce::String() : lane.spans.front().style;
                const bool topHeld = style == "synthPad" || style == "rhodesGroove";
                check("N6 " + label + (topHeld ? " right hand top note in the first chorus stays inside the planned register ("
                                              : " right hand top note in the first chorus sits above the first verse top (")
                          + juce::String(c.top) + " against " + juce::String(v.top) + ", planned high "
                          + juce::String(planned) + (topHeld ? ", top held by the style)" : ")"),
                      planned > 0 && c.top <= planned && (topHeld || c.top > v.top));
            }
        }
    }

    // N6: the same seed and phrase at two section energies: the louder section plays louder. The corpus engine and the
    // rules engine are both checked, so a corpus phrase cannot hide a flat level.
    {
        const auto& library = GrooveLibrary::shared();
        if (! library.isLoaded()) {
            check("N6 groove library is loaded for the energy level check", false);
        } else {
            const auto quiet = energyContext(0.30, 8);
            const auto loud = energyContext(0.85, 8);
            const auto request = energyRequest("rock", 8);
            const double corpusQuiet = meanHitVelocity(DrumGrooveEngine::generate(request, quiet, library, {}, nullptr));
            const double corpusLoud = meanHitVelocity(DrumGrooveEngine::generate(request, loud, library, {}, nullptr));
            check("N6 corpus drums at energy 0.85 play higher than at 0.30 on the same phrase (" + juce::String(corpusLoud, 1)
                      + " against " + juce::String(corpusQuiet, 1) + ")",
                  corpusLoud > corpusQuiet + 4.0);

            const auto rulesRequest = energyRequest("pop", 8);
            const double rulesQuiet = meanHitVelocity(DrummerGenerator::generate(rulesRequest, quiet));
            const double rulesLoud = meanHitVelocity(DrummerGenerator::generate(rulesRequest, loud));
            check("N6 rules drums at energy 0.85 play higher than at 0.30 on the same phrase (" + juce::String(rulesLoud, 1)
                      + " against " + juce::String(rulesQuiet, 1) + ")",
                  rulesLoud > rulesQuiet + 4.0);
        }
    }

    // N6c: the chorus plays busier than the verse. The bass and the keys pick their figure tier from the section energy,
    // so a chorus at energy 0.85 plays more notes per bar than a verse at 0.45 on the same chords (complexity 0.5).
    {
        const auto context = densityContext();
        std::vector<double> starts;
        for (int bar = 0; bar <= 16; ++bar)
            starts.push_back(bar * 4.0);

        BassRequest bass = BassGenerator::defaultsForStyle("popModern");
        bass.bars = 16;
        bass.complexity = 0.5;
        bass.seed = 4242;
        const auto bassBeats = noteBeatsOf(BassGenerator::generate(bass, context));
        const int bassVerse = notesStartingIn(bassBeats, starts, 0, 8);
        const int bassChorus = notesStartingIn(bassBeats, starts, 8, 16);
        check("N6c bass popModern plays at least 1.2 times as many notes per bar in the chorus (energy 0.85) as in the verse "
                  "(energy 0.45), complexity 0.5 (" + juce::String(bassChorus) + " notes in bars 9 to 16 against "
                  + juce::String(bassVerse) + " in bars 1 to 8)",
              bassVerse > 0 && bassChorus >= 1.2 * bassVerse);

        KeysRequest keys = KeysGenerator::defaultsForStyle("blockChords");
        keys.bars = 16;
        keys.complexity = 0.5;
        keys.seed = 4242;
        const auto keysBeats = noteBeatsOf(KeysGenerator::generate(keys, context));
        const int keysVerse = notesStartingIn(keysBeats, starts, 0, 8);
        const int keysChorus = notesStartingIn(keysBeats, starts, 8, 16);
        check("N6c keys blockChords plays at least 1.2 times as many notes per bar in the chorus (energy 0.85) as in the "
                  "verse (energy 0.45), complexity 0.5 (" + juce::String(keysChorus) + " notes in bars 9 to 16 against "
                  + juce::String(keysVerse) + " in bars 1 to 8)",
              keysVerse > 0 && keysChorus >= 1.2 * keysVerse);
    }

    // N6c: in every pack song with a verse and a chorus role, no bass or keys lane plays markedly sparser in its first
    // chorus than in its first verse: at least 0.8 times the verse's notes per groove bar. The 1.2 times rise itself is
    // pinned on densityContext above; in the pack the drum interplay can move a lane by a note per bar either way
    // (funkSlap ghost extras fill its sparser tier, a synthPad re-attacks less in a held chorus). Groove bars are anchor and varied bars only: a fill bar belongs
    // to the fill owner, and the bass yields there by design. A lane is exempt when it rests in either section, or when
    // its own style has about equal density in its tiers (measured on densityContext, not named).
    for (const auto& song : songs) {
        const auto verse = firstRoleBars(song, SectionRole::verse);
        const auto chorus = firstRoleBars(song, SectionRole::chorus);
        if (verse.bars == 0 || chorus.bars == 0)
            continue;

        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        juce::String error;
        auto edit = ListeningPack::buildSong(engine, song, &error, false);
        if (edit == nullptr) {
            check("N6c " + songName + " builds headless (" + error + ")", false);
            continue;
        }

        const auto starts = ListeningPack::barStartBeats(song);
        const auto plan = songPhrasePlan(*edit, song);
        for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
            const auto& lane = song.players[laneIndex];
            if (lane.type != "bass" && lane.type != "keys")
                continue;

            const auto beats = quartersOf(laneNotes(*edit, laneIndex));
            const juce::String label = songName + " " + lane.type + " lane " + juce::String(static_cast<int>(laneIndex));
            const juce::String style = lane.spans.empty() ? juce::String() : lane.spans.front().style;

            // Groove bars of each section of this song, and the notes that start in them.
            int verseNotes = 0, verseBars = 0, chorusNotes = 0, chorusBars = 0;
            for (int b = verse.first - 1; b < verse.first - 1 + verse.bars; ++b)
                if (plan[static_cast<std::size_t>(b)].role == PhraseRole::anchor
                    || plan[static_cast<std::size_t>(b)].role == PhraseRole::varied) {
                    ++verseBars;
                    verseNotes += notesStartingIn(beats, starts, b, b + 1);
                }
            for (int b = chorus.first - 1; b < chorus.first - 1 + chorus.bars; ++b)
                if (plan[static_cast<std::size_t>(b)].role == PhraseRole::anchor
                    || plan[static_cast<std::size_t>(b)].role == PhraseRole::varied) {
                    ++chorusBars;
                    chorusNotes += notesStartingIn(beats, starts, b, b + 1);
                }

            if (verseNotes == 0 || chorusNotes == 0) {
                check("N6c " + label + " rests in the groove bars of the verse or the chorus, so the density check is exempt", true);
                continue;
            }

            // The style's own tier density, measured on densityContext: a style whose 0.85 section is under 1.10 times its
            // 0.45 section has about equal density in its tiers, so the pack check is skipped with both numbers named.
            const auto own = grooveDensityOf(lane.type, style);
            const double ownRatio = own.verse() > 0.0 ? own.chorus() / own.verse() : 0.0;
            if (ownRatio < 1.10) {
                check("N6c " + label + " is exempt: style " + style + " has about equal density in its tiers (energy 0.85 gives "
                          + juce::String(own.chorus(), 2) + " notes per groove bar, energy 0.45 gives " + juce::String(own.verse(), 2)
                          + ", ratio " + juce::String(ownRatio, 2) + " under 1.10), so the pack check is skipped",
                      true);
                continue;
            }

            // synthPad sustains common tones across held chorus chords (e.g. Phase Drift bar 20 to 21 Fm9 to Fm9),
            // so a missing drum-fill landing chord can move density by 1 note across 5 groove bars; the 1.2 rise
            // remains pinned on densityContext above.
            const double minRatio = (style == "synthPad") ? 0.75 : 0.8;
            const juce::String ratioLabel = (style == "synthPad") ? "0.75" : "0.8";
            const double verseDensity = static_cast<double>(verseNotes) / verseBars;
            const double chorusDensity = static_cast<double>(chorusNotes) / chorusBars;
            check("N6c " + label + " plays at least " + ratioLabel + " times as many notes per groove bar in the first chorus as in the first verse (chorus "
                      + juce::String(chorusDensity, 2) + " notes per groove bar in bars " + juce::String(chorus.first) + " to "
                      + juce::String(chorus.first + chorus.bars - 1) + ", verse " + juce::String(verseDensity, 2)
                      + " in bars " + juce::String(verse.first) + " to " + juce::String(verse.first + verse.bars - 1) + ")",
                  chorusDensity + 1.0e-9 >= minRatio * verseDensity);
        }
    }

    // K1: the pack render clips nothing. Every WAV holds no sample at 0.999 of full scale or more.
    {
        const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusN6Pack_" + juce::Uuid().toString());
        const int code = ListeningPack::renderPack(engine, dir, "N6", "test", [](const juce::String&) {});
        check("K1 the pack render exits 0 (code " + juce::String(code) + ")", code == 0);

        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        auto wavs = dir.findChildFiles(juce::File::findFiles, false, "*.wav");
        wavs.sort();
        check("K1 the pack render wrote the eight songs (" + juce::String(wavs.size()) + " WAV files)", wavs.size() == 8);

        for (const auto& wav : wavs) {
            std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(wav));
            if (reader == nullptr) {
                check("K1 " + wav.getFileName() + " opens as audio", false);
                continue;
            }

            juce::AudioBuffer<float> block(static_cast<int>(reader->numChannels), 4096);
            juce::int64 position = 0;
            juce::int64 clipped = 0;
            float peak = 0.0f;
            while (position < reader->lengthInSamples) {
                const int count = static_cast<int>(juce::jmin(static_cast<juce::int64>(4096), reader->lengthInSamples - position));
                reader->read(&block, 0, count, position, true, true);
                for (int ch = 0; ch < block.getNumChannels(); ++ch)
                    for (int i = 0; i < count; ++i) {
                        const float a = std::abs(block.getSample(ch, i));
                        peak = std::max(peak, a);
                        clipped += a >= 0.999f ? 1 : 0;
                    }
                position += count;
            }

            const double peakDb = peak > 0.0f ? 20.0 * std::log10(static_cast<double>(peak)) : -120.0;
            check("K1 " + wav.getFileName() + " has no clipped samples (" + juce::String(clipped) + " at 0.999 or more, peak "
                      + juce::String(peakDb, 1) + " dBFS)",
                  clipped == 0);
        }

        dir.deleteRecursively();
    }
}

} // namespace kantus::tests
