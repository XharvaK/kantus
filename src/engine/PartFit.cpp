#include "engine/PartFit.h"

#include "engine/ArrangementController.h"
#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/FreezeController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>

namespace kantus::komites {

namespace {

constexpr const char* kMadeFor = "madeFor";
constexpr double kTiny = 1.0e-3;

/** One thing over the length of a part: its value from each of these beats on. */
using Lane = std::vector<std::pair<double, juce::String>>;

juce::String valueAt (const Lane& lane, double beat)
{
    juce::String value;

    for (const auto& [from, text] : lane)
    {
        if (from > beat + kTiny)
            break;

        value = text;
    }

    return value;
}

void add (Lane& lane, double beat, const juce::String& value)
{
    if (lane.empty() || lane.back().second != value)
        lane.push_back ({ beat, value });
}

juce::var toVar (const Lane& lane)
{
    juce::Array<juce::var> points;

    for (const auto& [beat, value] : lane)
        points.add (juce::var (juce::Array<juce::var> { beat, value }));

    return juce::var (points);
}

Lane toLane (const juce::var& points)
{
    Lane lane;

    if (const auto* array = points.getArray())
        for (const auto& point : *array)
            if (point.size() == 2)
                lane.push_back ({ (double) point[0], point[1].toString() });

    return lane;
}

/** The same chord whatever it is spelled like: "Db" is "C#". */
juce::String soundOf (const juce::String& chord)
{
    const auto parsed = ComposeEngine::parseChordSymbol (chord);

    if (! parsed.has_value() || parsed->noChord)
        return parsed.has_value() ? juce::String ("rest") : chord;

    std::set<int> notes;

    for (const auto interval : parsed->intervals)
        notes.insert ((parsed->rootPc + interval) % 12);

    juce::String text (parsed->bassPc >= 0 ? parsed->bassPc : parsed->rootPc);

    for (const auto note : notes)
        text << "," << note;

    return text;
}

/** "?" marks chords that Kantus heard in the music: a part of that music fits them. */
constexpr const char* kHeard = "?";

constexpr const char* kLanes[] { "chords", "silent", "words", "energy", "tempo" };

/** Why two values of a lane do not go together; empty when they do. */
juce::String difference (const juce::String& lane, const juce::String& then, const juce::String& now)
{
    if (lane == "chords")
    {
        // No chord, nothing to follow. The player made up its own harmony before there were any.
        if (now.isEmpty() || then == now || (then.isEmpty() && now.startsWith (kHeard)))
            return {};

        return then.trimCharactersAtStart (kHeard) == now.trimCharactersAtStart (kHeard) ? juce::String()
                                                                                         : juce::String ("Chords changed");
    }

    if (lane == "tempo")
        return std::abs (then.getDoubleValue() - now.getDoubleValue()) > 0.002 * then.getDoubleValue()
                   ? juce::String ("Tempo changed")
                   : juce::String();

    if (then == now)
        return {};

    return lane == "silent" ? (now == "1" ? "Silent here now" : "Plays here now")
           : lane == "words" ? "Style changed"
                             : "Energy changed";
}

struct Bar
{
    double start = 0.0, end = 0.0;
};

/** The song's bars that lie in a range; the first and the last may be cut short by it. */
std::vector<Bar> barsIn (te::Edit& edit, double startBeat, double endBeat)
{
    auto& tempo = edit.tempoSequence;
    std::vector<Bar> bars;
    auto at = tempo.toBarsAndBeats (tempo.toTime (te::BeatPosition::fromBeats (startBeat + kTiny)));
    at.beats = {};

    while (bars.empty() || bars.back().end < endBeat - kTiny)
    {
        const auto start = tempo.toBeats (tempo.toTime (at)).inBeats();
        ++at.bars;
        const auto end = tempo.toBeats (tempo.toTime (at)).inBeats();

        if (end <= start + kTiny || bars.size() > 5000)
            break;

        if (end > startBeat + kTiny)
            bars.push_back ({ std::max (start, startBeat), std::min (end, endBeat) });
    }

    return bars;
}

const ProjectController::TakeInfo* takeOf (const std::optional<ProjectController::TakeFolderInfo>& folder, int index)
{
    return folder.has_value() && juce::isPositiveAndBelow (index, (int) folder->takes.size())
               ? &folder->takes[(std::size_t) index]
               : nullptr;
}

te::AudioTrack* trackOf (te::Edit& edit, const juce::String& id)
{
    return te::findAudioTrackForID (edit, te::EditItemID::fromString (id));
}

/** What the song says about its parts, read once for all of them. */
struct Song
{
    explicit Song (te::Edit& e) : edit (e), sections (MarkerController::getSectionMarkers (e)), oneTempo (e.tempoSequence.getNumTempos() == 1)
    {
        for (const auto& chord : ChordController::getChords (e))
            chords.push_back ({ chord.startBeat, chord.startBeat + chord.lengthBeats, (chord.heard ? kHeard : "") + soundOf (chord.name) });
    }

    struct Chord
    {
        double start = 0.0, end = 0.0;
        juce::String sound;
    };

    te::Edit& edit;
    std::vector<MarkerController::MarkerInfo> sections;
    std::vector<Chord> chords;
    bool oneTempo = false;
};

juce::var madeForIn (const Song& song, const KomitesController::PlayerState& state, double startBeat, double endBeat, bool ownWords)
{
    // Each lane only changes at certain beats, so that is where it is read.
    using Beats = std::set<double>;
    const auto consider = [&] (Beats& beats, double beat)
    {
        if (beat > startBeat + kTiny && beat < endBeat - kTiny)
            beats.insert (beat);
    };

    Lane chords, silent, words, energy, tempo;
    Beats sectionBeats { startBeat }, chordBeats { startBeat }, tempoBeats { startBeat };

    for (const auto& marker : song.sections)
    {
        consider (sectionBeats, marker.startBeat);
        consider (sectionBeats, marker.startBeat + marker.lengthBeats);
    }

    const auto ownText = state.styleText + (state.styleClip.isNotEmpty() ? "\n" + state.styleClip : juce::String());

    for (const auto beat : sectionBeats)
    {
        const auto plays = KomitesController::effectiveStyleAt (state, song.sections, beat + kTiny, false, 0);
        auto text = ownText;

        for (const auto& section : state.sections)
            if (section.markerId == plays.markerId && plays.markerId != 0 && section.styleText.isNotEmpty())
                text = section.styleText;

        add (silent, beat - startBeat, plays.tacet ? "1" : "0");
        add (words, beat - startBeat, text);
        add (energy, beat - startBeat, juce::String (plays.energy));
    }

    if (state.followChords)
    {
        std::vector<const Song::Chord*> here;

        for (const auto& chord : song.chords)
            if (chord.start < endBeat && chord.end > startBeat)
            {
                here.push_back (&chord);
                consider (chordBeats, chord.start);
                consider (chordBeats, chord.end);
            }

        for (const auto beat : chordBeats)
        {
            juce::String sound;

            for (const auto* chord : here)
                if (beat + kTiny >= chord->start && beat + kTiny < chord->end)
                    sound = chord->sound;

            add (chords, beat - startBeat, sound);
        }
    }

    if (! song.oneTempo)
        for (double beat = std::ceil (startBeat); beat < endBeat; beat += 1.0) // it may glide
            consider (tempoBeats, beat);

    const auto& sequence = song.edit.tempoSequence;

    for (const auto beat : tempoBeats)
        add (tempo, beat - startBeat, juce::String (sequence.getBpmAt (sequence.toTime (te::BeatPosition::fromBeats (beat + kTiny))), 3));

    auto* object = new juce::DynamicObject();

    if (state.followChords)
        object->setProperty ("chords", toVar (chords));

    if (! ownWords)
        object->setProperty ("words", toVar (words));

    object->setProperty ("silent", toVar (silent));
    object->setProperty ("energy", toVar (energy));
    object->setProperty ("tempo", toVar (tempo));
    return juce::var (object);
}

} // namespace

juce::var PartFit::madeFor (te::Edit& edit, const KomitesController::PlayerState& state,
                            double startBeat, double endBeat, bool ownWords)
{
    return madeForIn (Song (edit), state, startBeat, endBeat, ownWords);
}

juce::String PartFit::startingLater (const juce::String& metadataJson, double beats)
{
    const auto metadata = juce::JSON::parse (metadataJson);
    const auto then = metadata[kMadeFor];

    if (! then.isObject())
        return metadataJson;

    for (const auto* name : kLanes)
    {
        if (! then.hasProperty (name))
            continue;

        const auto whole = toLane (then[name]);
        Lane rest;
        add (rest, 0.0, valueAt (whole, beats));

        for (const auto& [beat, value] : whole)
            if (beat > beats + kTiny)
                add (rest, beat - beats, value);

        then.getDynamicObject()->setProperty (name, toVar (rest));
    }

    return juce::JSON::toString (metadata, true);
}

std::vector<PartFit::Misfit> PartFit::find (te::Edit& edit, const ProjectController& project)
{
    std::vector<Misfit> all;
    const Song song (edit);

    for (auto* track : te::getAudioTracks (edit))
    {
        if (track == nullptr || ! KomitesController::isPlayerTrack (*track) || project.isTrackMonitoring (*track)
            || FreezeController::isFrozen (*track))
            continue;

        const auto state = KomitesController::PlayerState::fromValueTree (track->state.getChildWithName (KomitesController::kStateNode));

        for (const auto& folder : project.getTakeFolders (*track))
        {
            if (folder.kind != ProjectController::TakeFolderKind::audio)
                continue;

            for (const auto& segment : folder.compSegments)
            {
                if (! juce::isPositiveAndBelow (segment.takeIndex, (int) folder.takes.size()))
                    continue;

                const auto& take = folder.takes[(std::size_t) segment.takeIndex];
                const auto then = juce::JSON::parse (take.metadataJson)[kMadeFor];

                if (! then.isObject())
                    continue;

                const auto now = madeForIn (song, state, take.startBeat, take.startBeat + take.lengthBeats, false);
                std::vector<std::pair<juce::String, std::pair<Lane, Lane>>> lanes;

                for (const auto* name : kLanes)
                    if (then.hasProperty (name) && now.hasProperty (name))
                        lanes.push_back ({ name, { toLane (then[name]), toLane (now[name]) } });

                std::set<juce::String> reasons;
                Misfit open;
                const auto close = [&]
                {
                    if (open.endBeat <= open.startBeat)
                        return;

                    open.why = reasons.size() == 1 ? *reasons.begin() : juce::String ("The song changed");
                    all.push_back (open);
                    open = {};
                    reasons.clear();
                };

                for (const auto& bar : barsIn (edit, segment.startBeat, segment.endBeat))
                {
                    const double from = bar.start - take.startBeat, to = bar.end - take.startBeat;
                    std::set<double> beats { from };

                    for (const auto& [name, lane] : lanes)
                        for (const auto* points : { &lane.first, &lane.second })
                            for (const auto& [beat, value] : *points)
                                if (beat > from + kTiny && beat < to - kTiny)
                                    beats.insert (beat);

                    std::set<juce::String> why;
                    bool playsNow = false, playedThen = false;

                    for (const auto beat : beats)
                    {
                        bool silentThen = false, silentNow = false;

                        for (const auto& [name, lane] : lanes)
                            if (name == "silent")
                            {
                                silentThen = valueAt (lane.first, beat) == "1";
                                silentNow = valueAt (lane.second, beat) == "1";
                            }

                        playsNow = playsNow || ! silentNow;
                        playedThen = playedThen || ! silentThen;

                        for (const auto& [name, lane] : lanes)
                        {
                            // Silence has no chords, no style and no tempo.
                            if (name != "silent" && (silentNow || silentThen))
                                continue;

                            if (const auto reason = difference (name, valueAt (lane.first, beat), valueAt (lane.second, beat));
                                reason.isNotEmpty())
                                why.insert (reason);
                        }
                    }

                    if (why.empty())
                        continue;

                    const bool silent = ! playsNow && playedThen;

                    // Two places with one bar between them are written in one go.
                    if (open.endBeat > open.startBeat
                        && (open.silentNow != silent || bar.start > open.endBeat + (bar.end - bar.start) + kTiny
                            || (silent && bar.start > open.endBeat + kTiny)))
                        close();

                    if (open.endBeat <= open.startBeat)
                        open = { track->itemID.toString(), folder.id, segment.takeIndex, bar.start, bar.end, {}, silent };

                    open.endBeat = bar.end;
                    reasons.insert (why.begin(), why.end());
                }

                close();
            }
        }
    }

    return all;
}

bool PartFit::keepAsTheyAre (te::Edit& edit, ProjectController& project, const std::vector<Misfit>& misfits)
{
    bool changed = false;
    undo::beginTransaction (edit, "Keep Part as It Is");
    undo::BatchScope scope;

    for (const auto& misfit : misfits)
    {
        auto* track = trackOf (edit, misfit.trackId);

        if (track == nullptr)
            continue;

        const auto folder = project.getTakeFolder (*track, misfit.folderId);
        const auto* take = takeOf (folder, misfit.takeIndex);

        if (take == nullptr)
            continue;

        auto metadata = juce::JSON::parse (take->metadataJson);
        const auto then = metadata[kMadeFor];

        if (! then.isObject())
            continue;

        const auto state = KomitesController::PlayerState::fromValueTree (track->state.getChildWithName (KomitesController::kStateNode));
        const auto now = madeFor (edit, state, take->startBeat, take->startBeat + take->lengthBeats, false);
        const double from = misfit.startBeat - take->startBeat, to = misfit.endBeat - take->startBeat;

        for (const auto* name : kLanes)
        {
            if (! then.hasProperty (name) || ! now.hasProperty (name))
                continue;

            const auto old = toLane (then[name]), today = toLane (now[name]);
            std::set<double> beats { 0.0, from, to };

            for (const auto* points : { &old, &today })
                for (const auto& [beat, value] : *points)
                    beats.insert (beat);

            Lane both;

            for (const auto beat : beats)
                add (both, beat, valueAt (beat >= from - kTiny && beat < to - kTiny ? today : old, beat));

            then.getDynamicObject()->setProperty (name, toVar (both));
        }

        changed = project.setTakeMetadata (*track, misfit.folderId, misfit.takeIndex, juce::JSON::toString (metadata, true)) || changed;
    }

    return changed;
}

bool PartFit::silence (te::Edit& edit, ProjectController& project, const std::vector<Misfit>& misfits)
{
    bool changed = false;
    undo::beginTransaction (edit, "Silence Part");
    undo::BatchScope scope;

    for (const auto& misfit : misfits)
        if (auto* track = trackOf (edit, misfit.trackId); track != nullptr && misfit.silentNow)
            changed = project.silenceTakes (*track, misfit.startBeat, misfit.endBeat, ProjectController::TakeFolderKind::audio) || changed;

    return changed;
}

} // namespace kantus::komites
