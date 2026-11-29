#include "tests/PlayerBeatMapSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/BandContextBuilder.h"
#include "engine/CommandService.h"
#include "engine/PlayerBeatMap.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kTolerance = 1.0e-3;

bool near (double a, double b, double tolerance = kTolerance)
{
    return std::abs (a - b) <= tolerance;
}

juce::var seededParams (int seed)
{
    auto params = juce::var (new juce::DynamicObject());
    params.getDynamicObject()->setProperty ("seed", seed);
    return params;
}

void resetProject (AudioSession& session)
{
    session.getProjectController().resetToEmptyProject (session.getPluginHostManager());
    BandContextBuilder::setBandSeed (session.getEdit(), 4242u);
}

te::AudioTrack* addTrack (AudioSession& session, const juce::String& name)
{
    return session.getProjectController().addMidiTrack (name);
}

/** Engine beat of the clip start and end on the edit timeline. */
double clipStartEngine (const te::Edit& edit, const te::MidiClip& clip)
{
    return edit.tempoSequence.toBeats (clip.getPosition().getStart()).inBeats();
}

double clipEndEngine (const te::Edit& edit, const te::MidiClip& clip)
{
    return edit.tempoSequence.toBeats (clip.getPosition().getEnd()).inBeats();
}

/** Quarter beat of a note relative to its clip start, from the stored (engine) note position. */
double noteQuarterFromClip (const te::Edit& edit, const te::MidiClip& clip, const te::MidiNote& note)
{
    const double absolute = clip.getContentStartBeat().inBeats() + note.getStartBeat().inBeats();
    return playerbeats::engineToQuarter (edit.tempoSequence, absolute)
           - playerbeats::engineToQuarter (edit.tempoSequence, clipStartEngine (edit, clip));
}

/** Quarter length of a note: the engine span from its start to its end, in quarter beats. */
double noteQuarterLength (const te::Edit& edit, const te::MidiClip& clip, const te::MidiNote& note)
{
    const double absolute = clip.getContentStartBeat().inBeats() + note.getStartBeat().inBeats();
    return playerbeats::engineSpanToQuarters (edit.tempoSequence, absolute, note.getLengthBeats().inBeats());
}

/** Ticks per beat for the note list hash. 960 is the usual MIDI resolution per quarter. */
constexpr double kHashTicksPerBeat = 960.0;

/** A stable hash of a clip's note list. W1-FIX2: start and length are rounded to whole ticks with
    std::lround and pitch and velocity stay integers, so a last bit difference in std::pow, std::exp
    or std::sin between GCC and MSVC cannot change the text. The earlier 6 decimal text exposed those
    differences, which is why the 4/4 Drummer golden differed on the PC. */
/** One note as integers: pitch, start and length in whole ticks (960 per beat), velocity. */
struct HashNote
{
    int pitch = 0;
    juce::int64 startTick = 0;
    juce::int64 lengthTick = 0;
    int velocity = 0;

    bool operator< (const HashNote& other) const noexcept
    {
        return std::tie (startTick, pitch, lengthTick, velocity)
             < std::tie (other.startTick, other.pitch, other.lengthTick, other.velocity);
    }
};

/** The clip's notes as integers, sorted by start, pitch, length and velocity, so two notes that
    start together hash the same whatever order the sequence holds them in (std::sort and the MIDI
    list may order ties differently on MSVC and GCC). */
std::vector<HashNote> hashNotesOf (const te::MidiClip& clip)
{
    std::vector<HashNote> notes;

    for (const auto* note : clip.getSequence().getNotes())
        notes.push_back ({ note->getNoteNumber(),
                           static_cast<juce::int64> (std::lround (note->getStartBeat().inBeats() * kHashTicksPerBeat)),
                           static_cast<juce::int64> (std::lround (note->getLengthBeats().inBeats() * kHashTicksPerBeat)),
                           note->getVelocity() });

    std::sort (notes.begin(), notes.end());
    return notes;
}

juce::String noteListHash (const te::MidiClip& clip)
{
    juce::String text;

    for (const auto& note : hashNotesOf (clip))
        text << note.pitch << "|" << note.startTick << "|" << note.lengthTick << "|" << note.velocity << ";";

    return juce::String::toHexString (text.hashCode64()).paddedLeft ('0', 16);
}

/** A compact note list for a failing golden's check name (only the check name reaches the log):
    pitch@startTick+lengthTick:velocity, sorted like the hash. */
juce::String noteListDump (const te::MidiClip& clip)
{
    juce::StringArray parts;

    for (const auto& note : hashNotesOf (clip))
        parts.add (juce::String (note.pitch) + "@" + juce::String (note.startTick) + "+"
                   + juce::String (note.lengthTick) + ":" + juce::String (note.velocity));

    return parts.joinIntoString (" ");
}

//==============================================================================

void testHelperIdentityIn44 (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    const auto& sequence = session.getEdit().tempoSequence;

    check ("PlayerBeatMap 4/4 identity: engine 3.25 is quarter 3.25 (an engine beat is a quarter in x/4)",
           near (playerbeats::engineToQuarter (sequence, 3.25), 3.25));
    check ("PlayerBeatMap 4/4 identity: quarter 7.5 is engine 7.5 (an engine beat is a quarter in x/4)",
           near (playerbeats::quarterToEngine (sequence, 7.5), 7.5));
    check ("PlayerBeatMap 4/4 identity: a 2 engine beat span is 2 quarter beats",
           near (playerbeats::engineSpanToQuarters (sequence, 1.0, 2.0), 2.0));
}

void testHelperSixEight (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    session.setTimeSignature (6, 8);
    const auto& sequence = session.getEdit().tempoSequence;

    check ("PlayerBeatMap 6/8 engine 6.0 is quarter 3.0 (a 6/8 bar is six eighths, three quarters)",
           near (playerbeats::engineToQuarter (sequence, 6.0), 3.0));
    check ("PlayerBeatMap 6/8 quarter 3.0 is engine 6.0 (back to the engine beat of the bar end)",
           near (playerbeats::quarterToEngine (sequence, 3.0), 6.0));
    check ("PlayerBeatMap 6/8 span of 6 engine beats from bar 1 is 3 quarter beats",
           near (playerbeats::engineSpanToQuarters (sequence, 0.0, 6.0), 3.0));
    check ("PlayerBeatMap 6/8 span of 3 quarter beats from bar 1 is 6 engine beats",
           near (playerbeats::quarterSpanToEngine (sequence, 0.0, 3.0), 6.0));
}

void testHelperMixedMeters (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    TempoMapController map (session.getEdit());
    map.setSignatureAtBeat (4.0, 7, 8);   // bar 2, engine beat 4
    map.setSignatureAtBeat (18.0, 6, 8);  // bar 4, engine beat 18
    const auto& sequence = session.getEdit().tempoSequence;

    // Bar starts in quarter beats 0, 4, 7.5 and 11 are engine beats 0, 4, 11 and 18.
    const double quarters[] = { 0.0, 4.0, 7.5, 11.0 };
    const double engines[] = { 0.0, 4.0, 11.0, 18.0 };

    for (int i = 0; i < 4; ++i) {
        const auto label = juce::String (quarters[i], 2);
        check ("PlayerBeatMap mixed meters: bar start quarter " + label + " is engine "
                   + juce::String (engines[i], 1) + " (4/4, 7/8, 6/8 segments)",
               near (playerbeats::quarterToEngine (sequence, quarters[i]), engines[i]));
        check ("PlayerBeatMap mixed meters: bar start engine " + juce::String (engines[i], 1)
                   + " is quarter " + label + " (round trip through the 7/8 and 6/8 segments)",
               near (playerbeats::engineToQuarter (sequence, engines[i]), quarters[i]));
    }
}

void testDrummerSixEightRegion (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    session.setBpm (72.0);
    session.setTimeSignature (6, 8);
    auto& edit = session.getEdit();
    const auto& sequence = edit.tempoSequence;

    PlayerController::InsertOptions options;
    options.type = "drummer";
    options.startBeat = 0.0;
    options.bars = 4;
    options.params = seededParams (4242);
    options.label = "W1-X8 6/8 Drummer";

    juce::String error;
    auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-X8 Drums"), options, &error);
    check ("W1-X8 6/8 Drummer region is created (" + error + ")", clip != nullptr);

    if (clip == nullptr)
        return;

    const double endEngine = clipEndEngine (edit, *clip);
    check ("W1-X8 6/8 Drummer region ends at engine beat 24 (4 bars of 6 engine beats), got "
               + juce::String (endEngine, 3),
           near (endEngine, 24.0));
    const int drummerBars = static_cast<int> (tempoGrid::buildBars (sequence, 0.0, endEngine).size());
    check ("W1-X8 6/8 Drummer region spans 4 TempoGrid bars, got " + juce::String (drummerBars),
           drummerBars == 4);
    check ("W1-X8 6/8 Drummer region lasts 10.0 s at 72 BPM (2.5 s a bar), got "
               + juce::String (clip->getPosition().getEnd().inSeconds(), 3) + " s",
           near (clip->getPosition().getEnd().inSeconds(), 10.0));

    double lastStart = -1.0;
    double lastEnd = 0.0;
    for (const auto* note : clip->getSequence().getNotes()) {
        const double start = noteQuarterFromClip (edit, *clip, *note);
        if (start > lastStart) {
            lastStart = start;
            lastEnd = start + noteQuarterLength (edit, *clip, *note);
        }
    }

    check ("W1-X8 6/8 Drummer last note starts inside bar 4 (quarter 9 to 12), got "
               + juce::String (lastStart, 3),
           lastStart >= 9.0 - kTolerance && lastStart < 12.0);
    check ("W1-X8 6/8 Drummer last note ends by the region end (quarter 12), got "
               + juce::String (lastEnd, 3),
           lastEnd <= 12.0 + kTolerance);
}

void testThirtyTwoBarSixEightLength (const CheckFn& check)
{
    // The headline symptom: a 32-bar 6/8 song at 72 BPM used to render 40 s instead of 80 s.
    AudioSession session (false);
    resetProject (session);
    session.setBpm (72.0);
    session.setTimeSignature (6, 8);

    PlayerController::InsertOptions options;
    options.type = "drummer";
    options.startBeat = 0.0;
    options.bars = 32;
    options.params = seededParams (4242);
    options.label = "W1-X8 32 bar 6/8";

    juce::String error;
    auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-X8 32 bar"), options, &error);
    check ("W1-X8 32-bar 6/8 Drummer region at 72 BPM lasts 80.0 s (was 40.0 s), got "
               + juce::String (clip != nullptr ? clip->getPosition().getEnd().inSeconds() : -1.0, 3) + " s",
           clip != nullptr && near (clip->getPosition().getEnd().inSeconds(), 80.0));
}

void testBassSevenEightRegion (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    session.setBpm (110.0);
    session.setTimeSignature (7, 8);
    auto& edit = session.getEdit();
    const auto& sequence = edit.tempoSequence;

    PlayerController::InsertOptions options;
    options.type = "bass";
    options.startBeat = 0.0;
    options.bars = 4;
    options.params = seededParams (4242);
    options.params.getDynamicObject()->setProperty ("style", "rockFinger");
    options.label = "W1-X8 7/8 Bass";

    juce::String error;
    auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-X8 Bass"), options, &error);
    check ("W1-X8 7/8 Bass region is created (" + error + ")", clip != nullptr);

    if (clip == nullptr)
        return;

    const double endEngine = clipEndEngine (edit, *clip);
    const int bassBars = static_cast<int> (tempoGrid::buildBars (sequence, 0.0, endEngine).size());
    check ("W1-X8 7/8 Bass region spans 4 TempoGrid bars (engine beat 28), got " + juce::String (endEngine, 3)
               + " over " + juce::String (bassBars) + " bars",
           near (endEngine, 28.0) && bassBars == 4);

    // Downbeats of the four 7/8 bars are quarter beats 0, 3.5, 7 and 10.5.
    const double downbeats[] = { 0.0, 3.5, 7.0, 10.5 };
    for (int bar = 0; bar < 4; ++bar) {
        bool found = false;
        for (const auto* note : clip->getSequence().getNotes())
            if (std::abs (noteQuarterFromClip (edit, *clip, *note) - downbeats[bar]) <= 0.03)
                found = true;

        check ("W1-X8 7/8 Bass bar " + juce::String (bar + 1) + " has a note on its downbeat (quarter "
                   + juce::String (downbeats[bar], 1) + " within 0.03)",
               found);
    }
}

void testKeysStraddlesMeterChange (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    session.setBpm (96.0);
    TempoMapController map (session.getEdit());
    map.setSignatureAtBeat (4.0, 6, 8);   // bar 2 is 6/8, engine beat 4
    auto& edit = session.getEdit();

    PlayerController::InsertOptions options;
    options.type = "keys";
    options.startBeat = 0.0;
    options.bars = 3;                      // 4/4 bar 1 then 6/8 bars 2 and 3 (region is 12 quarter beats)
    options.params = seededParams (4242);
    options.params.getDynamicObject()->setProperty ("style", "blockChords");
    options.label = "W1-X8 Keys straddle";

    juce::String error;
    auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-X8 Keys"), options, &error);
    check ("W1-X8 Keys region straddling 4/4 to 6/8 is created (" + error + ")", clip != nullptr);

    if (clip == nullptr)
        return;

    const double endEngine = clipEndEngine (edit, *clip);
    check ("W1-X8 Keys region ends at engine beat 20 (4/4 bar, then 6/8 bars, 12 quarter beats), got "
               + juce::String (endEngine, 3),
           near (endEngine, 20.0));

    const double regionEnd = endEngine;
    int outside = 0;
    int bar2 = 0;
    int bar3 = 0;
    for (const auto* note : clip->getSequence().getNotes()) {
        const double absolute = clip->getContentStartBeat().inBeats() + note->getStartBeat().inBeats();
        if (absolute < -kTolerance || absolute >= regionEnd - kTolerance)
            ++outside;
        if (absolute >= 4.0 && absolute < 10.0)
            ++bar2;
        if (absolute >= 10.0 && absolute < 16.0)
            ++bar3;
    }

    check ("W1-X8 Keys region has no note outside the region (" + juce::String (outside) + " outside)",
           outside == 0);
    check ("W1-X8 Keys 6/8 bar 2 holds notes inside its TempoGrid span (engine 4 to 10), got "
               + juce::String (bar2),
           bar2 > 0);
    check ("W1-X8 Keys 6/8 bar 3 holds notes inside its TempoGrid span (engine 10 to 16), got "
               + juce::String (bar3),
           bar3 > 0);
}

void testFollowedSixEightKick (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    session.setTimeSignature (6, 8);
    auto& edit = session.getEdit();

    // A two bar 6/8 MIDI clip (engine beats 0 to 12) with a kick on every dotted quarter.
    auto* track = addTrack (session, "W1-X8 Followed");
    const auto start = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (0.0));
    const auto end = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (12.0));
    auto* clip = track->insertMIDIClip ("W1-X8 kicks", te::TimeRange (start, end), nullptr).get();
    check ("W1-X8 followed 6/8 kick clip is created", clip != nullptr);

    if (clip == nullptr)
        return;

    for (double beat : { 0.0, 3.0, 6.0, 9.0 })
        clip->getSequence().addNote (36, te::BeatPosition::fromBeats (beat),
                                     te::BeatDuration::fromBeats (0.25), 100, 0, nullptr);

    const auto frame = BandContextBuilder::build (edit, 0.0, 6.0, BandContextBuilder::Options());
    const auto onsets = BandContextBuilder::rhythmFromTrack (edit, track->itemID, 0.0, 6.0, frame, nullptr);

    int kicks = 0;
    for (const auto& onset : onsets)
        if (onset.kick > 0.0f)
            ++kicks;

    check ("W1-X8 followed 6/8 kick reads four kicks in two 6/8 bars (quarter 0 to 6), got "
               + juce::String (kicks),
           kicks == 4);

    const double expected[] = { 0.0, 1.5, 3.0, 4.5 };
    for (double quarter : expected) {
        bool found = false;
        for (const auto& onset : onsets)
            if (std::abs (onset.beat - quarter) <= 0.02 && onset.kick > 0.0f)
                found = true;

        check ("W1-X8 followed 6/8 kick is read back at quarter beat " + juce::String (quarter, 1)
                   + " (engine beat " + juce::String (quarter * 2.0, 1) + ")",
               found);
    }
}

void testFourFourGoldens (const CheckFn& check)
{
    // W1-PC1: the gm kit calibration is process wide, and installed SFZ kits fill it in on the
    // PC during earlier suites. Empty it for this block so the goldens read the bare map, as on
    // a machine with no content, and put the saved calibration back afterwards.
    SessionPlayerPatch::KitCalibrationGuard calibrationGuard ("gm", true);

    // Pinned from the 4/4 behaviour before W1-X8. Meters in x/4 must keep these note lists byte
    // identical, because an engine beat is a quarter there and nothing may move.
    {
        AudioSession session (false);
        resetProject (session);
        session.setBpm (120.0);
        PlayerController::InsertOptions options;
        options.type = "drummer";
        options.startBeat = 0.0;
        options.bars = 4;
        options.params = seededParams (4242);
        options.label = "W1-X8 4/4 Drummer golden";

        auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-X8 4/4 Drums"), options, nullptr);
        const auto hash = clip != nullptr ? noteListHash (*clip) : juce::String();
        // W1-FIX2 and W1-FIX4: the hash rounds start and length to whole ticks (960 per beat) and
        // sorts the notes by start, pitch, length and velocity first. The Windows build held notes
        // that start together in a different order than the Linux build, with identical notes, so
        // the unsorted hash differed (Windows bbf473dd69f1f79f, Linux 5ba9786ab45ecc1f). No
        // behaviour change: only the text being hashed changed.
        // N2 (spec 38 section 5.2): this region is the only region in its edit, so it holds the song end and
        // its final bar takes the ending (a beat 1 kick and crash, a fill into it). The golden moved from
        // bbf473dd69f1f79f for that reason only.
        // N3b: anchor bars now replay their section's bar template and varied bars change 1 to 3 steps (spec 48
        // 0.2 and 0.3), so this note list moved from b67c76d457d96dac to 948b038115a88cd3 on purpose. The
        // byte identical pin above no longer holds for the 4/4 corpus drums.
        const bool drummerMatches = hash == "948b038115a88cd3";
        check ("W1-X8 4/4 Drummer note list keeps its golden (actual " + hash + ")"
                   + (drummerMatches || clip == nullptr ? juce::String() : " notes " + noteListDump (*clip)),
               drummerMatches);
    }

    // W1-PC1: the golden must not depend on installed content. A real SFZ kit that calibrates the
    // "gm" map (the Virtuosity soul kit does on the PC) registers per piece velocity curves for
    // the whole process, and those curves reach the Drummer's notes through drumMapFor. This block
    // registers such a kit, as an earlier suite does on the PC, then measures the golden with the
    // calibration cleared, so the note list must match the bare machine. The saved calibration is
    // put back when the block ends.
    {
        SessionPlayerPatch::KitCalibrationGuard calibrationGuard ("gm");

        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("kantus-golden-calibration-" + juce::Uuid().toString());
        folder.createDirectory();
        const auto sfz = folder.getChildFile ("CalibratedKit.sfz");
        sfz.replaceWithText (
            "<region> key=38 lovel=1 hivel=40 sample=snare_soft.wav\n"
            "<region> key=38 lovel=41 hivel=90 sample=snare_mid.wav\n"
            "<region> key=38 lovel=91 hivel=127 sample=snare_hard.wav\n"
            "<region> key=36 lovel=1 hivel=60 sample=kick_soft.wav\n"
            "<region> key=36 lovel=61 hivel=127 sample=kick_hard.wav\n"
            "<region> key=42 lovel=1 hivel=64 sample=hat_soft.wav\n"
            "<region> key=42 lovel=65 hivel=127 sample=hat_hard.wav\n");
        SessionPlayerPatch::calibrateKitFromSfz ("gm", sfz);

        SessionPlayerPatch::KitCalibrationGuard isolated ("gm", true);

        AudioSession session (false);
        resetProject (session);
        session.setBpm (120.0);
        PlayerController::InsertOptions options;
        options.type = "drummer";
        options.startBeat = 0.0;
        options.bars = 4;
        options.params = seededParams (4242);
        options.label = "W1-PC1 4/4 Drummer golden with a calibrated gm kit";

        auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-PC1 4/4 Drums"), options, nullptr);
        const auto hash = clip != nullptr ? noteListHash (*clip) : juce::String();
        // W1-FIX2 and W1-FIX4: the hash rounds start and length to whole ticks (960 per beat) and
        // sorts the notes by start, pitch, length and velocity first. The Windows build held notes
        // that start together in a different order than the Linux build, with identical notes, so
        // the unsorted hash differed (Windows bbf473dd69f1f79f, Linux 5ba9786ab45ecc1f). No
        // behaviour change: only the text being hashed changed.
        // N2: the same song-end ending as the W1-X8 drummer golden above, so the same new value.
        // N3b: the same bar template move as the W1-X8 golden above, so the same new value.
        const bool calibratedMatches = hash == "948b038115a88cd3";
        check ("W1-PC1 4/4 Drummer note list keeps its golden with a calibrated gm kit (actual " + hash + ")"
                   + (calibratedMatches || clip == nullptr ? juce::String() : " notes " + noteListDump (*clip)),
               calibratedMatches);

        folder.deleteRecursively();
    }

    {
        AudioSession session (false);
        resetProject (session);
        session.setBpm (120.0);
        PlayerController::InsertOptions options;
        options.type = "bass";
        options.startBeat = 0.0;
        options.bars = 4;
        options.params = seededParams (4242);
        options.params.getDynamicObject()->setProperty ("style", "rockFinger");
        options.label = "W1-X8 4/4 Bass golden";

        auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-X8 4/4 Bass"), options, nullptr);
        const auto hash = clip != nullptr ? noteListHash (*clip) : juce::String();
        // W1-FIX2: the hash now rounds start and length to whole ticks (960 per beat), so it is
        // stable across GCC and MSVC. Cross-platform stability only, no behaviour change: the notes
        // are the same, only the text being hashed changed. The old value was c6793a4dbe56c40b.
        // N2 (spec 38 section 5.2): the only region in its edit, so its final bar takes the bass ending
        // (the beat 1 note held to the bar end and an approach into it). The golden moved from
        // 165114c71a6e3a8e for that reason only.
        // N4 (figure memory, on purpose): the bar that returns to the chord it had in this 4-bar region replays
        // the notes of its earlier same-chord bar, so the golden moved from ef665bd24c16462e for that reason only.
        check ("W1-X8 4/4 Bass note list keeps its golden (actual " + hash + ")",
               hash == "465c8e7689fe33fc");
    }
}

/** W1-FIX2: the note list hash must not depend on float noise below a tick. A note a tenth of a
    billionth of a beat either side of the 6 decimal rounding point 0.0000005 must hash the same,
    because that kind of noise is what differs between GCC and MSVC. */
void testNoteListHashIgnoresFloatNoise (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);

    const auto hashOfNoteAt = [&session] (const juce::String& name, double startBeat) {
        auto& edit = session.getEdit();
        auto* track = addTrack (session, name);
        const auto start = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (0.0));
        const auto end = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (4.0));
        auto* clip = track->insertMIDIClip ("W1-FIX2 noise", te::TimeRange (start, end), nullptr).get();

        if (clip == nullptr)
            return juce::String();

        clip->getSequence().addNote (60, te::BeatPosition::fromBeats (startBeat),
                                     te::BeatDuration::fromBeats (0.5), 100, 0, nullptr);
        return noteListHash (*clip);
    };

    const auto below = hashOfNoteAt ("W1-FIX2 below", 0.0000005 - 1.0e-10);
    const auto above = hashOfNoteAt ("W1-FIX2 above", 0.0000005 + 1.0e-10);
    check ("W1-FIX2 note list hash ignores float noise below a tick (below " + below + ", above " + above + ")",
           below.isNotEmpty() && below == above);

    const auto onTick = hashOfNoteAt ("W1-FIX2 tick", 0.5);
    const auto oneTickLater = hashOfNoteAt ("W1-FIX2 next tick", 0.5 + 1.0 / 960.0);
    check ("W1-FIX2 note list hash still sees a one tick move", onTick != oneTickLater);
}

} // namespace

/** Caller-facing timeline positions (startBeat in receipts, region JSON and band.inspect) are edit
    beats, the unit the commands take, the ruler and the clip and marker commands use. Musical
    lengths (lengthBeats, beatsPerBar) are quarter beats. An agent's round trip must agree. */
void testCallerPositionsStayInEditBeats (const CheckFn& check)
{
    AudioSession session (false);
    resetProject (session);
    session.setBpm (72.0);
    session.setTimeSignature (6, 8);
    auto& edit = session.getEdit();

    PlayerController::InsertOptions options;
    options.type = "drummer";
    options.startBeat = 12.0; // bar 3 of 6/8: two bars of six engine beats
    options.bars = 2;
    options.params = seededParams (4242);
    options.label = "W1-X8 edit beat readouts";

    juce::String error;
    auto* clip = PlayerController::insertRegion (*addTrack (session, "W1-X8 Readouts"), options, &error);
    check ("W1-X8 6/8 readout region is created (" + error + ")", clip != nullptr);

    if (clip == nullptr)
        return;

    check ("W1-X8 6/8 region placed at edit beat 12 starts at engine beat 12",
           near (clipStartEngine (edit, *clip), 12.0));

    const auto inspected = PlayerController::toJson (*clip);
    const double inspectStart = static_cast<double> (inspected.getProperty ("startBeat", -1.0));
    check ("W1-X8 6/8 region JSON startBeat is the edit beat 12 the caller passed, not quarter 6, got "
               + juce::String (inspectStart, 3),
           near (inspectStart, 12.0));
    const double inspectLength = static_cast<double> (inspected.getProperty ("lengthBeats", -1.0));
    check ("W1-X8 6/8 region JSON lengthBeats is 6 quarter beats for 2 bars, got " + juce::String (inspectLength, 3),
           near (inspectLength, 6.0));

    const auto band = PlayerController::inspectBand (edit, 12.0, 2);
    const double bandStart = static_cast<double> (band.getProperty ("startBeat", -1.0));
    check ("W1-X8 6/8 band.inspect startBeat echoes the edit beat 12 it was given, got "
               + juce::String (bandStart, 3),
           near (bandStart, 12.0));
    check ("W1-X8 6/8 band.inspect beatsPerBar is 3 quarter beats",
           near (static_cast<double> (band.getProperty ("beatsPerBar", -1.0)), 3.0));

    CommandService service (session);
    const auto trackId = addTrack (session, "W1-X8 Receipt")->itemID.toString();
    auto* args = new juce::DynamicObject();
    args->setProperty ("type", "drummer");
    args->setProperty ("trackId", trackId);
    args->setProperty ("bar", 3);
    args->setProperty ("bars", 2);
    args->setProperty ("params", seededParams (4243));
    const auto result = service.execute ("player.insert", juce::var (args));
    const double receiptStart = static_cast<double> (result.readback.getProperty ("startBeat", -1.0));
    check ("W1-X8 6/8 player.insert at bar 3 reports startBeat as edit beat 12, got "
               + juce::String (receiptStart, 3),
           near (receiptStart, 12.0));
}

void runPlayerBeatMapSelfTests (const CheckFn& check)
{
    testHelperIdentityIn44 (check);
    testHelperSixEight (check);
    testHelperMixedMeters (check);
    testDrummerSixEightRegion (check);
    testThirtyTwoBarSixEightLength (check);
    testBassSevenEightRegion (check);
    testKeysStraddlesMeterChange (check);
    testFollowedSixEightKick (check);
    testFourFourGoldens (check);
    testNoteListHashIgnoresFloatNoise (check);
    testCallerPositionsStayInEditBeats (check);
}

} // namespace kantus::tests
