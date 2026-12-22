#include "engine/PatternKit.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/HumHarmonizer.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace kantus {

namespace {

using Pattern = PatternRegion::Pattern;

struct Drum {
    int note;
    const char* name;
    /** Other notes that do the job when a kit has no sound here. */
    std::array<int, 3> instead;
};

/** From the top row down. The General MIDI notes, which every kit in the library follows. */
constexpr std::array<Drum, 16> kDrums { {
    { 36, "Kick", { 35, -1, -1 } },
    { 38, "Snare", { 40, 37, 39 } },
    { 39, "Clap", { 38, 40, -1 } },
    { 37, "Rimshot", { 38, 40, -1 } },
    { 42, "Closed Hat", { 44, 70, 51 } },
    { 46, "Open Hat", { 51, 42, -1 } },
    { 44, "Pedal Hat", { 42, -1, -1 } },
    { 51, "Ride", { 59, 53, 42 } },
    { 49, "Crash", { 57, 55, 52 } },
    { 50, "High Tom", { 48, 47, -1 } },
    { 47, "Mid Tom", { 45, 48, -1 } },
    { 43, "Low Tom", { 41, 45, -1 } },
    { 54, "Tambourine", { 70, 42, -1 } },
    { 70, "Shaker", { 82, 54, 42 } },
    { 56, "Cowbell", { 37, 51, -1 } },
    { 53, "Ride Bell", { 51, 56, -1 } },
} };

struct BeatRow {
    int note;
    const char* steps;
};
struct BeatData {
    PatternKit::Beat beat;
    std::vector<BeatRow> rows;
};

const std::vector<BeatData>& beatData()
{
    static const std::vector<BeatData> data {
        { { "rock", "Rock" },
          { { 36, "X.......X.x....." }, { 38, "....X.......X..." }, { 42, "X.o.x.o.X.o.x.o." } } },
        { { "funk", "Funk" },
          { { 36, "X.x...x...x..x.." }, { 38, "....X..o.o..X..o" }, { 42, "x.o.x.o.x.o.x..." }, { 46, "..............x." } } },
        { { "hip-hop", "Hip-hop" },
          { { 36, "X......x..X....." }, { 38, "....X.......X..." }, { 42, "x.o.x.o.x.o.x.oo" } } },
        { { "trap", "Trap" },
          { { 36, "X.....x...x....." }, { 39, "........X......." }, { 42, "x.x.x.xrx.x.xrx." }, { 46, "..............o." } } },
        { { "house", "House" },
          { { 36, "X...X...X...X..." }, { 39, "....x.......x..." }, { 42, "o..oo..oo..oo..o" }, { 46, "..x...x...x...x." } } },
        { { "disco", "Disco" },
          { { 36, "X...X...X...X..." }, { 38, "....X.......X..." }, { 42, "x.o.x.o.x.o.x.o." }, { 46, "..x...x...x...x." } } },
        { { "drum-and-bass", "Drum and bass" },
          { { 36, "X.........x....." }, { 38, "....X..o.o..X..." }, { 42, "x.x.x.x.x.x.x.x." } } },
        { { "reggaeton", "Reggaeton" },
          { { 36, "X...X...X...X..." }, { 38, "...x..x....x..x." }, { 42, "o.o.o.o.o.o.o.o." } } },
        { { "bossa-nova", "Bossa nova" },
          { { 36, "x..ox..ox..ox..o" }, { 37, "x..x..x...x..x.." }, { 70, "xoxoxoxoxoxoxoxo" } } },
        { { "half-time", "Half-time" },
          { { 36, "X.....x........." }, { 38, "........X......." }, { 42, "x.o.x.o.x.o.x.o." } } },
        { { "ballad", "Slow ballad" },
          { { 36, "X.........x....." }, { 37, "....x.......x..." }, { 51, "x.o.x.o.x.o.x.o." } } },
    };
    return data;
}

const StarterInstrumentPlugin* instrumentOf(const te::AudioTrack& track)
{
    for (auto* plugin : track.pluginList.getPlugins())
        if (auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin))
            return instrument;
    return nullptr;
}

juce::String drumName(const te::AudioTrack& track, int note)
{
    for (auto* plugin : track.pluginList.getPlugins())
        if (plugin != nullptr && plugin->isSynth()) {
            juce::String name;
            return plugin->hasNameForMidiNoteNumber(note, 1, name) ? name : juce::String();
        }
    return {};
}

/** The usual rows: sixteenths that start again after whole bars. */
bool isPlainRow(const PatternRegion::Row& row)
{
    return row.note >= 0 && row.rate == "1/16";
}

bool isEmpty(const PatternRegion::Row& row)
{
    return std::none_of(row.steps.begin(), row.steps.end(), [](const PatternRegion::Step& step) { return step.enabled; });
}

int stepsPerBar(double beatsPerBar)
{
    return juce::jlimit(1, PatternRegion::kStepCount, juce::roundToInt(beatsPerBar * PatternKit::kStepsPerBeat));
}

} // namespace

//==============================================================================
bool PatternKit::playsDrums(const te::AudioTrack& track)
{
    if (const auto* instrument = instrumentOf(track))
        return instrument->isDrumKit();

    return drumName(track, 36).isNotEmpty() || drumName(track, 38).isNotEmpty();
}

juce::String PatternKit::nameOf(const te::AudioTrack* track, int note)
{
    if (note < 0)
        return {};

    if (track != nullptr && playsDrums(*track)) {
        if (const auto name = drumName(*track, note); name.isNotEmpty())
            return name;

        for (const auto& drum : kDrums)
            if (drum.note == note)
                return drum.name;
    }

    // Middle C is C3, as in the piano roll.
    return juce::MidiMessage::getMidiNoteName(note, true, true, 3);
}

te::AudioTrack* PatternKit::addDrumTrack(AudioSession& session)
{
    auto& controller = session.getProjectController();
    auto* track = controller.addMidiTrack();
    if (track == nullptr)
        return nullptr;

    auto& library = PatchLibrary::shared();
    for (const auto* id : { "drum.studio_tight_kit_black_pearl", "drum.open_room_kit_salamander", "drum.dry_vintage_soul_kit" })
        if (const auto* patch = library.findPatch(id)) {
            juce::String error;
            if (library.loadPatchInto(session.getEdit(), *track, *patch, &error, true, false)) {
                controller.nameTrackAfterSound(*track, patch->name);
                return track;
            }
        }

    // Kantus always has a kit of its own.
    auto plugin = session.getPluginHostManager().insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0);
    if (auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin.get()))
        instrument->setPreset(3);
    controller.nameTrackAfterSound(*track, "Studio Drum Kit");
    return track;
}

PatternRegion::Pattern PatternKit::drumRows(const te::AudioTrack* track)
{
    auto pattern = PatternRegion::defaultPattern();
    std::vector<int> notes;

    for (const auto& drum : kDrums)
        if (track == nullptr || drumName(*track, drum.note).isNotEmpty())
            notes.push_back(drum.note);

    // A kit that names nothing here still gets rows: better a silent one than an empty window.
    if (notes.size() < 3) {
        notes.clear();
        for (const auto& drum : kDrums)
            notes.push_back(drum.note);
    }

    for (int r = 0; r < PatternRegion::kRowCount; ++r)
        pattern.rows[static_cast<std::size_t>(r)].note = r < static_cast<int>(notes.size()) ? notes[static_cast<std::size_t>(r)]
                                                                                           : PatternRegion::kUnusedRow;

    return pattern;
}

//==============================================================================
const std::vector<PatternKit::Scale>& PatternKit::scales()
{
    static const std::vector<Scale> all {
        { "Major", { 0, 2, 4, 5, 7, 9, 11 } },
        { "Minor", { 0, 2, 3, 5, 7, 8, 10 } },
        { "Major pentatonic", { 0, 2, 4, 7, 9 } },
        { "Minor pentatonic", { 0, 3, 5, 7, 10 } },
        { "Blues", { 0, 3, 5, 6, 7, 10 } },
        { "Dorian", { 0, 2, 3, 5, 7, 9, 10 } },
        { "Mixolydian", { 0, 2, 4, 5, 7, 9, 10 } },
        { "Harmonic minor", { 0, 2, 3, 5, 7, 8, 11 } },
        { "Every note", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    };
    return all;
}

PatternKit::Key PatternKit::keyOf(te::Edit& edit)
{
    std::vector<TranscribedNote> notes;
    const auto add = [&notes](int pitch, double start, double length) {
        TranscribedNote note;
        note.pitch = pitch;
        note.startBeat = start;
        note.lengthBeats = length;
        note.startSeconds = start * 0.5;
        note.durationSeconds = length * 0.5;
        note.confidence = 1.0;
        notes.push_back(note);
    };

    for (const auto& info : ChordController::getChords(edit))
        if (const auto chord = ComposeEngine::parseChordSymbol(info.name); chord.has_value())
            for (const int interval : chord->intervals)
                add(48 + chord->rootPc + interval, info.startBeat, info.lengthBeats);

    // Without chords, the notes that were written say it.
    if (notes.empty())
        for (auto* track : te::getAudioTracks(edit))
            if (track != nullptr && ! playsDrums(*track))
                for (auto* clip : track->getClips())
                    if (auto* midi = dynamic_cast<te::MidiClip*>(clip); midi != nullptr && ! midi->isMuted())
                        for (auto* note : midi->getSequence().getNotes())
                            if (note != nullptr && notes.size() < 2000)
                                add(note->getNoteNumber(), note->getStartBeat().inBeats(), note->getLengthBeats().inBeats());

    if (notes.size() < 3)
        return {};

    const auto estimate = HumHarmonizer::detectKey(notes);
    Key key;
    key.rootPc = ((estimate.tonicPc % 12) + 12) % 12;
    const auto& all = scales();
    for (int i = 0; i < static_cast<int>(all.size()); ++i)
        if (estimate.modeName.equalsIgnoreCase(all[static_cast<std::size_t>(i)].name))
            key.scale = i;
    if (estimate.modeName.equalsIgnoreCase("Phrygian") || estimate.modeName.equalsIgnoreCase("Hijaz"))
        key.scale = 1;
    return key;
}

PatternRegion::Pattern PatternKit::keyRows(const Key& key, int lowest)
{
    auto pattern = PatternRegion::defaultPattern();
    const auto& intervals = scales()[static_cast<std::size_t>(juce::jlimit(0, static_cast<int>(scales().size()) - 1, key.scale))].intervals;
    const int start = lowest + (((key.rootPc - lowest) % 12) + 12) % 12;
    const int perOctave = static_cast<int>(intervals.size());

    for (int i = 0; i < PatternRegion::kRowCount; ++i)
        pattern.rows[static_cast<std::size_t>(PatternRegion::kRowCount - 1 - i)].note =
            juce::jlimit(0, 127, start + 12 * (i / perOctave) + intervals[static_cast<std::size_t>(i % perOctave)]);

    return pattern;
}

std::optional<PatternKit::Key> PatternKit::keyOfRows(const PatternRegion::Pattern& pattern)
{
    const int lowest = pattern.rows.back().note;
    if (lowest < 0)
        return {};

    for (int scale = 0; scale < static_cast<int>(scales().size()); ++scale) {
        const Key key { lowest % 12, scale };
        const auto wanted = keyRows(key, lowest);
        if (std::equal(wanted.rows.begin(), wanted.rows.end(), pattern.rows.begin(),
                       [](const PatternRegion::Row& a, const PatternRegion::Row& b) { return a.note == b.note; }))
            return key;
    }

    return {};
}

void PatternKit::changeKey(PatternRegion::Pattern& pattern, const Key& key)
{
    // The first note of the new key that is nearest to where the rows start now.
    int lowest = 128;
    for (const auto& row : pattern.rows)
        if (row.note >= 0)
            lowest = juce::jmin(lowest, row.note);
    if (lowest > 127)
        lowest = 48;
    const auto next = keyRows(key, juce::jlimit(0, 91, lowest - 5));
    for (std::size_t r = 0; r < pattern.rows.size(); ++r)
        pattern.rows[r].note = next.rows[r].note;
}

//==============================================================================
const std::vector<PatternKit::Beat>& PatternKit::beats()
{
    static const std::vector<Beat> all = [] {
        std::vector<Beat> list;
        for (const auto& data : beatData())
            list.push_back(data.beat);
        return list;
    }();
    return all;
}

bool PatternKit::applyBeat(PatternRegion::Pattern& pattern, const juce::String& beatId, const te::AudioTrack* track)
{
    const auto& data = beatData();
    const auto found = std::find_if(data.begin(), data.end(), [&](const BeatData& entry) { return beatId.equalsIgnoreCase(entry.beat.id); });
    if (found == data.end())
        return false;

    clear(pattern);
    const auto rowWith = [&pattern](int note) {
        for (int r = 0; r < PatternRegion::kRowCount; ++r)
            if (pattern.rows[static_cast<std::size_t>(r)].note == note)
                return r;
        return -1;
    };

    if (rowWith(36) < 0 && rowWith(35) < 0) {
        const auto drums = drumRows(track);
        for (std::size_t r = 0; r < pattern.rows.size(); ++r)
            pattern.rows[r].note = drums.rows[r].note;
    }

    for (const auto& part : found->rows) {
        int row = rowWith(part.note);
        for (const auto& drum : kDrums)
            if (drum.note == part.note)
                for (const int other : drum.instead)
                    if (row < 0 && other >= 0)
                        if (const int candidate = rowWith(other); candidate >= 0 && isEmpty(pattern.rows[static_cast<std::size_t>(candidate)]))
                            row = candidate;
        if (row < 0)
            continue;

        auto& target = pattern.rows[static_cast<std::size_t>(row)];
        const int length = target.length;
        PatternRegion::Row bar = target;
        setSteps(bar, part.steps);
        target.rate = "1/16";
        for (int s = 0; s < PatternRegion::kStepCount; ++s)
            target.steps[static_cast<std::size_t>(s)] = bar.steps[static_cast<std::size_t>(s % 16)];
        target.length = length;
        for (int s = length; s < PatternRegion::kStepCount; ++s)
            target.steps[static_cast<std::size_t>(s)] = {};
    }
    return true;
}

int PatternKit::barsOf(const PatternRegion::Pattern& pattern, double beatsPerBar)
{
    const int bar = stepsPerBar(beatsPerBar);
    int bars = 0;
    for (const auto& row : pattern.rows)
        if (isPlainRow(row) && row.length % bar == 0)
            bars = juce::jmax(bars, row.length / bar);
    return juce::jmax(1, bars);
}

void PatternKit::setBars(PatternRegion::Pattern& pattern, int bars, double beatsPerBar)
{
    const int bar = stepsPerBar(beatsPerBar);
    const int length = juce::jlimit(1, PatternRegion::kStepCount / bar, bars) * bar;
    for (auto& row : pattern.rows) {
        // A row with its own length or speed was made that way on purpose.
        if (row.rate != "1/16" || (row.length % bar != 0 && row.length != 16))
            continue;
        for (int s = row.length; s < length; ++s)
            row.steps[static_cast<std::size_t>(s)] = row.steps[static_cast<std::size_t>(s % row.length)];
        for (int s = length; s < PatternRegion::kStepCount; ++s)
            row.steps[static_cast<std::size_t>(s)] = {};
        row.length = length;
    }
}

void PatternKit::makeRoom(te::Clip& clip, double beats)
{
    const double start = clip.getStartBeat().inBeats();
    double end = start + beats;
    if (clip.getEndBeat().inBeats() >= end - 1.0e-6)
        return;

    if (auto* track = dynamic_cast<te::ClipTrack*>(clip.getTrack()))
        for (auto* other : track->getClips())
            if (other != nullptr && other != &clip && other->getStartBeat().inBeats() >= clip.getEndBeat().inBeats() - 1.0e-6)
                end = juce::jmin(end, other->getStartBeat().inBeats());
    if (end > clip.getEndBeat().inBeats() + 1.0e-6)
        clip.setEnd(clip.edit.tempoSequence.toTime(te::BeatPosition::fromBeats(end)), true);
}

void PatternKit::clear(PatternRegion::Pattern& pattern)
{
    for (auto& row : pattern.rows)
        row.steps.fill({});
}

//==============================================================================
bool PatternKit::setSteps(PatternRegion::Row& row, const juce::String& steps)
{
    const auto text = steps.removeCharacters(" |");
    if (text.isEmpty() || text.length() > PatternRegion::kStepCount || ! text.containsOnly("Xxor.-"))
        return false;

    row.steps.fill({});
    row.length = text.length();
    for (int s = 0; s < text.length(); ++s) {
        auto& step = row.steps[static_cast<std::size_t>(s)];
        const auto mark = text[s];
        step.enabled = mark != '.' && mark != '-';
        step.velocity = mark == 'X' ? 118 : mark == 'o' ? 58 : mark == 'r' ? 80 : 96;
        step.ratchet = mark == 'r' ? 3 : 1;
    }
    return true;
}

juce::String PatternKit::stepsOf(const PatternRegion::Row& row)
{
    juce::String text;
    for (int s = 0; s < row.length; ++s) {
        const auto& step = row.steps[static_cast<std::size_t>(s)];
        text << (! step.enabled ? "." : step.ratchet > 1 ? "r" : step.velocity >= 110 ? "X" : step.velocity < 75 ? "o" : "x");
    }
    return text;
}

int PatternKit::rowFor(PatternRegion::Pattern& pattern, int note)
{
    for (int r = 0; r < PatternRegion::kRowCount; ++r)
        if (pattern.rows[static_cast<std::size_t>(r)].note == note)
            return r;

    for (const bool unusedOnly : { true, false })
        for (int r = 0; r < PatternRegion::kRowCount; ++r) {
            auto& row = pattern.rows[static_cast<std::size_t>(r)];
            if (unusedOnly ? row.note == PatternRegion::kUnusedRow : isEmpty(row)) {
                row.note = note;
                return r;
            }
        }
    return -1;
}

int PatternKit::noteOfDrum(const juce::String& name)
{
    const auto wanted = name.trim().toLowerCase().replaceCharacters("-_", "  ");
    static const std::pair<const char*, int> others[] {
        { "bass drum", 36 }, { "rim", 37 }, { "side stick", 37 }, { "sidestick", 37 }, { "hat", 42 }, { "hihat", 42 }, { "hi hat", 42 },
        { "closed hi hat", 42 }, { "closed hihat", 42 }, { "open hi hat", 46 }, { "open hihat", 46 }, { "tom", 47 }, { "floor tom", 43 },
    };
    for (const auto& drum : kDrums)
        if (wanted == juce::String(drum.name).toLowerCase())
            return drum.note;
    for (const auto& [other, note] : others)
        if (wanted == other)
            return note;
    return -1;
}

} // namespace kantus
