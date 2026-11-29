#include "tests/MidiExportSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/BandContextBuilder.h"
#include "engine/ExportController.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <optional>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr int kTicksPerQuarter = 960;
constexpr double kLengthToleranceSeconds = 0.05;

juce::var seededParams (int seed)
{
    auto params = juce::var (new juce::DynamicObject());
    params.getDynamicObject()->setProperty ("seed", seed);
    return params;
}

void resetProject (AudioSession& session)
{
    session.getProjectController().resetToEmptyProject (session.getPluginHostManager());
    BandContextBuilder::setBandSeed (session.getEdit(), 5150u);
}

te::AudioTrack* addTrack (AudioSession& session, const juce::String& name)
{
    return session.getProjectController().addMidiTrack (name);
}

/** Exports the edit with ExportController and reads the file back with juce::MidiFile. */
bool exportAndRead (te::Edit& edit, std::optional<te::TimeRange> range, te::EditItemID onlyTrack,
                    juce::MidiFile& midi, juce::String& error)
{
    const auto file = juce::File::createTempFile (".mid");
    ExportController exporter (edit);
    const bool written = exporter.exportMidi (file, range, onlyTrack, &error);

    bool read = false;
    if (written) {
        juce::FileInputStream input (file);
        read = input.openedOk() && midi.readFrom (input);
        if (! read)
            error = "the file could not be parsed back";
    }

    file.deleteFile();
    return written && read;
}

/** The track at index, or an empty sequence when the file has fewer tracks. */
juce::MidiMessageSequence trackOrEmpty (const juce::MidiFile& midi, int index)
{
    if (const auto* track = midi.getTrack (index))
        return *track;

    return {};
}

juce::String trackName (const juce::MidiMessageSequence& track)
{
    for (int i = 0; i < track.getNumEvents(); ++i) {
        const auto& message = track.getEventPointer (i)->message;
        if (message.isTrackNameEvent())
            return message.getTextFromTextMetaEvent();
    }

    return {};
}

/** Note-on counts of one track: all of them, and those on MIDI channel 10. */
void countNoteOns (const juce::MidiMessageSequence& track, int& total, int& onChannelTen)
{
    total = 0;
    onChannelTen = 0;

    for (int i = 0; i < track.getNumEvents(); ++i) {
        const auto& message = track.getEventPointer (i)->message;
        if (! message.isNoteOn())
            continue;

        ++total;
        if (message.getChannel() == 10)
            ++onChannelTen;
    }
}

/** A 6/8 edit at 72 BPM: a drummer region and a bass region of 8 bars each, one track apiece. */
void testSixEightConductorAndTracks (AudioSession& session, const CheckFn& check)
{
    resetProject (session);
    session.setBpm (72.0);
    session.setTimeSignature (6, 8);
    auto& edit = session.getEdit();

    juce::String error;

    PlayerController::InsertOptions drums;
    drums.type = "drummer";
    drums.startBeat = 0.0;
    drums.bars = 8;
    drums.params = seededParams (4242);
    auto* drumTrack = addTrack (session, "MIDI Export Drums");
    auto* drumClip = drumTrack != nullptr ? PlayerController::insertRegion (*drumTrack, drums, &error) : nullptr;
    check ("MIDI export 6/8: the drummer region is created (" + error + ")", drumClip != nullptr);

    PlayerController::InsertOptions bass;
    bass.type = "bass";
    bass.startBeat = 0.0;
    bass.bars = 8;
    bass.params = seededParams (4243);
    auto* bassTrack = addTrack (session, "MIDI Export Bass");
    auto* bassClip = bassTrack != nullptr ? PlayerController::insertRegion (*bassTrack, bass, &error) : nullptr;
    check ("MIDI export 6/8: the bass region is created (" + error + ")", bassClip != nullptr);

    if (drumClip == nullptr || bassClip == nullptr)
        return;

    juce::MidiFile midi;
    juce::String exportError;
    const bool exported = exportAndRead (edit, std::nullopt, {}, midi, exportError);
    check ("MIDI export 6/8 writes a file that reads back (" + exportError + ")", exported);
    if (! exported)
        return;

    check ("MIDI file has 3 tracks (conductor, drums, bass), got " + juce::String (midi.getNumTracks()),
           midi.getNumTracks() == 3);

    // Track 0 is the conductor: the tempo and the meters. A missing track reads as empty, so its checks fail.
    const auto conductor = trackOrEmpty (midi, 0);

    int tempoEvents = 0;
    double firstTempoMicroseconds = -1.0;
    for (int i = 0; i < conductor.getNumEvents(); ++i) {
        const auto& message = conductor.getEventPointer (i)->message;
        if (! message.isTempoMetaEvent())
            continue;

        if (tempoEvents == 0)
            firstTempoMicroseconds = message.getTempoSecondsPerQuarterNote() * 1.0e6;
        ++tempoEvents;
    }

    check ("MIDI tempo meta is 60000000 / 72 = 833333 microseconds per quarter note (72 quarter BPM, not "
               "half of it), got " + juce::String (firstTempoMicroseconds, 1) + " in " + juce::String (tempoEvents)
               + " tempo event(s)",
           tempoEvents >= 1 && std::abs (firstTempoMicroseconds - 60000000.0 / 72.0) < 1.0);

    int numerator = 0;
    int denominator = 0;
    bool sixEightAtStart = false;
    for (int i = 0; i < conductor.getNumEvents(); ++i) {
        const auto& message = conductor.getEventPointer (i)->message;
        if (message.isTimeSignatureMetaEvent() && message.getTimeStamp() < 0.5) {
            message.getTimeSignatureInfo (numerator, denominator);
            sixEightAtStart = numerator == 6 && denominator == 8;
            break;
        }
    }
    check ("MIDI conductor has a 6/8 time signature at tick 0, got " + juce::String (numerator) + "/"
               + juce::String (denominator) + " there",
           sixEightAtStart);

    // Drums on channel 10, bass on a pitched channel.
    const auto drumMidi = trackOrEmpty (midi, 1);
    const auto bassMidi = trackOrEmpty (midi, 2);
    check ("MIDI track 2 is named after the drum track, got '" + trackName (drumMidi) + "'",
           trackName (drumMidi) == "MIDI Export Drums");
    check ("MIDI track 3 is named after the bass track, got '" + trackName (bassMidi) + "'",
           trackName (bassMidi) == "MIDI Export Bass");

    int drumNotes = 0;
    int drumOnTen = 0;
    countNoteOns (drumMidi, drumNotes, drumOnTen);
    check ("MIDI drum notes are all on channel 10 (" + juce::String (drumOnTen) + " of " + juce::String (drumNotes)
               + " note-ons)",
           drumNotes > 0 && drumOnTen == drumNotes);

    int bassNotes = 0;
    int bassOnTen = 0;
    countNoteOns (bassMidi, bassNotes, bassOnTen);
    check ("MIDI bass notes sit on a pitched channel, not 10 (" + juce::String (bassOnTen) + " of "
               + juce::String (bassNotes) + " note-ons on channel 10)",
           bassNotes > 0 && bassOnTen == 0);

    // Notes stay inside the 8 bars of 3 quarters: 8 * 3 * 960 ticks.
    constexpr int songTicks = 8 * 3 * kTicksPerQuarter;
    int latestNoteTick = 0;
    for (int t = 0; t < midi.getNumTracks(); ++t) {
        const auto track = trackOrEmpty (midi, t);
        for (int i = 0; i < track.getNumEvents(); ++i) {
            const auto& message = track.getEventPointer (i)->message;
            if (message.isNoteOn())
                latestNoteTick = juce::jmax (latestNoteTick, juce::roundToInt (message.getTimeStamp()));
        }
    }
    check ("MIDI no note starts at or after tick " + juce::String (songTicks) + " (8 bars of 3 quarters), latest "
               + "note-on starts at tick " + juce::String (latestNoteTick),
           latestNoteTick < songTicks);

    // The song length in seconds, through the tempo map of the file, matches the edit: 24 quarters at 72 BPM.
    midi.convertTimestampTicksToSeconds();
    double lengthSeconds = 0.0;
    for (int t = 0; t < midi.getNumTracks(); ++t) {
        const auto track = trackOrEmpty (midi, t);
        for (int i = 0; i < track.getNumEvents(); ++i)
            lengthSeconds = juce::jmax (lengthSeconds, track.getEventPointer (i)->message.getTimeStamp());
    }

    check ("MIDI song length matches the 20 s edit (8 bars of 3 quarters at 72 BPM) within 0.05 s, got "
               + juce::String (lengthSeconds, 3) + " s",
           std::abs (lengthSeconds - 20.0) <= kLengthToleranceSeconds);
}

/** A 4/4 edit that changes to 7/8 at bar 3: the file must carry both meters, the second at bar 3. */
void testMeterChangeInTheFile (AudioSession& session, const CheckFn& check)
{
    resetProject (session);
    session.setTimeSignature (4, 4);
    auto& edit = session.getEdit();

    TempoMapController map (edit);
    const auto change = map.setSignatureAtBeat (8.0, 7, 8);
    check ("MIDI export meter change: 7/8 at engine beat 8 (bar 3 of 4/4) is accepted (" + change.errorCode + ")",
           change.ok);
    if (! change.ok)
        return;

    PlayerController::InsertOptions drums;
    drums.type = "drummer";
    drums.startBeat = 0.0;
    drums.bars = 2;
    drums.params = seededParams (4244);
    juce::String error;
    auto* track = addTrack (session, "MIDI Export Meter Drums");
    check ("MIDI export meter change: the drummer region in 4/4 is created (" + error + ")",
           track != nullptr && PlayerController::insertRegion (*track, drums, &error) != nullptr);

    // A region after the change keeps the edit running past bar 3, so the second meter sits inside the file.
    PlayerController::InsertOptions bass;
    bass.type = "bass";
    bass.startBeat = 8.0;
    bass.bars = 2;
    bass.params = seededParams (4245);
    check ("MIDI export meter change: the bass region in 7/8 after bar 3 is created (" + error + ")",
           track != nullptr && PlayerController::insertRegion (*track, bass, &error) != nullptr);

    juce::MidiFile midi;
    juce::String exportError;
    const bool exported = exportAndRead (edit, std::nullopt, {}, midi, exportError);
    check ("MIDI export meter change writes a file that reads back (" + exportError + ")", exported);
    if (! exported)
        return;

    struct Meter {
        int tick = 0;
        int numerator = 0;
        int denominator = 0;
    };

    std::vector<Meter> meters;
    const auto conductor = trackOrEmpty (midi, 0);
    for (int i = 0; i < conductor.getNumEvents(); ++i) {
        const auto& message = conductor.getEventPointer (i)->message;
        if (! message.isTimeSignatureMetaEvent())
            continue;

        Meter meter;
        meter.tick = juce::roundToInt (message.getTimeStamp());
        message.getTimeSignatureInfo (meter.numerator, meter.denominator);
        meters.push_back (meter);
    }

    const int expectedTick = 2 * 4 * kTicksPerQuarter;
    const bool secondIsSevenEight = meters.size() >= 2 && meters[1].numerator == 7 && meters[1].denominator == 8;
    check ("MIDI meter change: a second time signature sits at tick " + juce::String (expectedTick)
               + " (bar 3 of 4/4), got " + juce::String (static_cast<int> (meters.size())) + " meter event(s)"
               + (meters.size() >= 2 ? ", second at tick " + juce::String (meters[1].tick) : juce::String()),
           secondIsSevenEight && meters[1].tick == expectedTick);
}

} // namespace

void runMidiExportSelfTests (const CheckFn& check)
{
    AudioSession session (false);
    testSixEightConductorAndTracks (session, check);
    testMeterChangeInTheFile (session, check);
}

} // namespace kantus::tests
