#include "tests/GoldenTripwireSelfTests.h"
#include "engine/BandContext.h"
#include "engine/BassGenerator.h"
#include "engine/DrummerGenerator.h"
#include "engine/KeysGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace kantus::tests {
namespace {

// Wave K1.5 (W5b): three fixed player parts, rendered headlessly as MIDI events with no Edit and no
// audio. Each hash is pinned in the constants below. A constant of 0 means unpinned: the test prints
// UNPINNED <name> <hash> and passes, so the hash can be read and then pinned once both waves land.
// Pinned by the re-baseline (report 71) from the batch B build, 4c746e5.
constexpr std::uint64_t kPopDrummerHash = 0x2cb1db101637c18fULL;
constexpr std::uint64_t kFunkBassHash = 0x77b2272f4e9eee69ULL;
constexpr std::uint64_t kBalladKeysHash = 0x4352beb263f60c5eULL;

constexpr double kTicksPerBeat = 480.0;
constexpr int kBars = 8;
constexpr double kBeatsPerBar = 4.0;
constexpr double kRegionBeats = kBars * kBeatsPerBar;
constexpr double kBpm = 120.0;

BandContext frameFor(double beats)
{
    BandContext frame;
    frame.regionLengthBeats = beats;
    frame.pocket.bpm = kBpm;
    frame.pocket.beatsPerBar = 4;
    frame.pocket.beatUnit = 1.0;
    frame.pocket.humanize = 0.0;
    return frame;
}

ChordSpan chordSpan(double start, double end, int root, std::vector<int> intervals, const char* symbol)
{
    ChordSpan c;
    c.startBeat = start;
    c.endBeat = end;
    c.rootPc = root;
    c.bassPc = -1;
    c.intervals = std::move(intervals);
    c.symbol = symbol;
    return c;
}

/** The fixed four chord progression, two bars per chord: C, Am7, F, G7. */
std::vector<ChordSpan> progression()
{
    return { chordSpan(0.0, 8.0, 0, { 0, 4, 7 }, "C"),
             chordSpan(8.0, 16.0, 9, { 0, 3, 7, 10 }, "Am7"),
             chordSpan(16.0, 24.0, 5, { 0, 4, 7 }, "F"),
             chordSpan(24.0, 32.0, 7, { 0, 4, 7, 10 }, "G7") };
}

/** FNV-1a 64 bit over 64 bit words, the same integer mix on every platform. */
std::uint64_t mixWord(std::uint64_t hash, std::int64_t word)
{
    for (int i = 0; i < 8; ++i) {
        hash ^= static_cast<std::uint8_t>(static_cast<std::uint64_t>(word) >> (8 * i));
        hash *= 1099511628211ULL;
    }
    return hash;
}

std::uint64_t mixNote(std::uint64_t hash, int pitch, double startBeats, double lengthBeats, int velocity)
{
    hash = mixWord(hash, pitch);
    hash = mixWord(hash, static_cast<std::int64_t>(std::llround(startBeats * kTicksPerBeat)));
    hash = mixWord(hash, static_cast<std::int64_t>(std::llround(lengthBeats * kTicksPerBeat)));
    return mixWord(hash, velocity);
}

std::uint64_t hashDrums(const std::vector<DrumNote>& notes)
{
    std::uint64_t hash = 14695981039346656037ULL;
    for (const auto& n : notes)
        if (! n.muted)
            hash = mixNote(hash, n.pitch, n.startBeats, n.lengthBeats, n.velocity);
    return hash;
}

std::uint64_t hashEvents(const std::vector<PlayerEvent>& events)
{
    std::uint64_t hash = 14695981039346656037ULL;
    for (const auto& e : events)
        if (e.isNote())
            hash = mixNote(hash, e.pitch, e.startBeats, e.lengthBeats, e.velocity);
    return hash;
}

juce::String hex16(std::uint64_t value)
{
    static const char* digits = "0123456789abcdef";
    std::string text;

    for (int shift = 60; shift >= 0; shift -= 4)
        text += digits[(value >> shift) & 0xFu];

    return juce::String(text);
}

/** Pinned parts check the hash against its constant; an unpinned constant prints the hash and passes. */
void verify(const CheckFn& check, const char* name, std::uint64_t hash, std::uint64_t pinned)
{
    if (pinned == 0) {
        check(juce::String("UNPINNED ") + name + " " + hex16(hash), true);
        return;
    }

    check(juce::String("Golden_") + name + " " + hex16(hash) + " matches the pinned value", hash == pinned);
}

/** Each drum hit a bass follows: the kick, hat and cymbal weights the builder writes for a followed
    drum part. The snare stays out, as it does for a followed track. */
std::vector<RhythmOnset> followFromDrums(const std::vector<DrumNote>& notes)
{
    std::vector<RhythmOnset> onsets;

    for (const auto& n : notes) {
        if (n.muted)
            continue;

        RhythmOnset onset;
        onset.beat = n.startBeats;
        onset.gridBeat = std::round(n.startBeats * 4.0) / 4.0;
        onset.offsetMs = (n.startBeats - onset.gridBeat) * 60000.0 / kBpm;
        onset.velocity = n.velocity;

        if (n.pitch == 35 || n.pitch == 36)
            onset.kick = 1.0f;
        else if (n.pitch == 42 || n.pitch == 44 || n.pitch == 46)
            onset.hat = 1.0f;
        else if (n.pitch == 49 || n.pitch == 51 || n.pitch == 57)
            onset.cymbal = 1.0f;
        else
            continue;

        onsets.push_back(onset);
    }

    std::stable_sort(onsets.begin(), onsets.end(),
                     [](const RhythmOnset& a, const RhythmOnset& b) { return a.beat < b.beat; });
    return onsets;
}

} // namespace

void runGoldenTripwireSelfTests(AudioSession& session, const CheckFn& check)
{
    (void) session;

    // 1. A pop drummer, 8 bars, fixed seed.
    DrummerRequest drumRequest;
    drumRequest.style = "pop";
    drumRequest.bars = kBars;
    drumRequest.seed = 4101;

    auto drumContext = frameFor(kRegionBeats);
    drumContext.normalise();
    const auto drums = DrummerGenerator::generate(drumRequest, drumContext);
    verify(check, "pop drummer 8 bars", hashDrums(drums), kPopDrummerHash);

    // 2. A funk bass following that drummer, 8 bars, fixed seed. The bass reads the drummer's hits
    //    as its followed rhythm, the way a band member follows a drum track.
    auto bassContext = frameFor(kRegionBeats);
    bassContext.chords = progression();
    bassContext.hasFollowTrack = true;
    bassContext.followRole = FollowRole::drums;
    bassContext.followRhythm = followFromDrums(drums);
    bassContext.normalise();

    auto bassRequest = BassGenerator::defaultsForStyle("funkSlap");
    bassRequest.bars = kBars;
    bassRequest.seed = 4202;
    const auto bass = BassGenerator::generate(bassRequest, bassContext);
    verify(check, "funk bass following the drummer 8 bars", hashEvents(bass), kFunkBassHash);

    // 3. A ballad keys part over the fixed four chord progression, 8 bars, fixed seed.
    auto keysContext = frameFor(kRegionBeats);
    keysContext.chords = progression();
    keysContext.normalise();

    auto keysRequest = KeysGenerator::defaultsForStyle("balladPiano");
    keysRequest.bars = kBars;
    keysRequest.seed = 4303;
    const auto keys = KeysGenerator::generate(keysRequest, keysContext);
    verify(check, "ballad keys over four chords 8 bars", hashEvents(keys), kBalladKeysHash);
}

} // namespace kantus::tests
