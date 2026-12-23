#include "engine/SongChanges.h"

#include "engine/ArrangementController.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesPlugins.h"
#include "engine/LeadIns.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"

#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <set>

namespace kantus {

namespace te = tracktion;

namespace {

constexpr double kBeatSlack = 1.0e-3;
constexpr float kDbSlack = 0.05f;
constexpr float kPanSlack = 0.005f;

/** Hashes whatever is written to it (FNV-1a), so a long note list needs no copy in memory. */
class HashStream final : public juce::OutputStream {
public:
    bool write(const void* data, size_t size) override
    {
        const auto* bytes = static_cast<const std::uint8_t*>(data);

        for (size_t i = 0; i < size; ++i)
            hash = (hash ^ bytes[i]) * 1099511628211ull;

        position += static_cast<juce::int64>(size);
        return true;
    }

    void flush() override {}
    bool setPosition(juce::int64) override { return false; }
    juce::int64 getPosition() override { return position; }

    std::int64_t result() const noexcept { return static_cast<std::int64_t>(hash); }

private:
    std::uint64_t hash = 14695981039346656037ull;
    juce::int64 position = 0;
};

/** A state without the properties and children the caller names. */
std::int64_t hashOf(const juce::ValueTree& tree, std::initializer_list<juce::Identifier> without)
{
    const auto skipped = [&without](const juce::Identifier& name) {
        return std::find(without.begin(), without.end(), name) != without.end();
    };
    HashStream stream;

    for (int i = 0; i < tree.getNumProperties(); ++i) {
        const auto name = tree.getPropertyName(i);

        if (! skipped(name)) {
            stream.writeString(name.toString());
            tree.getProperty(name).writeToStream(stream);
        }
    }

    for (const auto& child : tree)
        if (! skipped(child.getType()))
            child.writeToStream(stream);

    return stream.result();
}

void addAutomation(HashStream& stream, const juce::ValueTree& plugin)
{
    for (const auto& child : plugin)
        if (child.hasType(te::IDs::AUTOMATIONCURVE) && child.getNumChildren() > 0)
            child.writeToStream(stream);
}

bool sameMarks(const std::vector<SongPicture::Mark>& a, const std::vector<SongPicture::Mark>& b)
{
    return a == b;
}

/** The bars where two lists of marks differ. */
std::pair<double, double> differingRange(const std::vector<SongPicture::Mark>& a,
                                         const std::vector<SongPicture::Mark>& b)
{
    double start = 0.0;
    double end = 0.0;
    bool any = false;

    const auto widen = [&](const std::vector<SongPicture::Mark>& from, const std::vector<SongPicture::Mark>& other) {
        for (const auto& mark : from) {
            if (std::find(other.begin(), other.end(), mark) != other.end())
                continue;

            start = any ? std::min(start, mark.beat) : mark.beat;
            end = any ? std::max(end, mark.endBeat) : mark.endBeat;
            any = true;
        }
    };

    widen(a, b);
    widen(b, a);
    return { start, end };
}

bool sameLeadIns(const std::map<int, SongPicture::LeadIn>& a, const std::map<int, SongPicture::LeadIn>& b)
{
    return a.size() == b.size()
           && std::equal(a.begin(), a.end(), b.begin(), [](const auto& x, const auto& y) {
                  return x.first == y.first && x.second.words == y.second.words;
              });
}

juce::String amount(float db)
{
    const auto rounded = std::round(std::abs(db) * 10.0f) / 10.0f;
    return juce::String(rounded, std::abs(rounded - std::round(rounded)) < 0.01f ? 0 : 1) + " dB "
           + (db < 0.0f ? "down" : "up");
}

juce::String counted(int count, const juce::String& one, const juce::String& many)
{
    return count == 1 ? one : juce::String(count) + " " + many;
}

bool sameTrack(const SongPicture::Track& a, const SongPicture::Track& b)
{
    const auto sameEffects = a.effects.size() == b.effects.size()
                             && std::equal(a.effects.begin(), a.effects.end(), b.effects.begin(),
                                           [](const auto& x, const auto& y) {
                                               return x.first == y.first && x.second.name == y.second.name
                                                      && x.second.state == y.second.state;
                                           });
    return a.name == b.name && std::abs(a.volumeDb - b.volumeDb) < kDbSlack && std::abs(a.pan - b.pan) < kPanSlack
           && a.muted == b.muted && a.soloed == b.soloed && a.playsWhat == b.playsWhat
           && a.playerSettings == b.playerSettings && sameEffects && a.sends == b.sends
           && a.automation == b.automation;
}

bool sameRegion(const SongPicture::Region& a, const SongPicture::Region& b)
{
    return a.trackId == b.trackId && a.name == b.name && std::abs(a.startBeat - b.startBeat) < kBeatSlack
           && std::abs(a.endBeat - b.endBeat) < kBeatSlack && a.takes == b.takes && a.content == b.content;
}

template <typename Thing, typename Same>
void remember(std::map<juce::String, std::pair<Thing, bool>>& firsts, const std::map<juce::String, Thing>& before,
              const std::map<juce::String, Thing>& after, Same&& same)
{
    for (const auto& [id, was] : before) {
        const auto now = after.find(id);

        if (now == after.end() || ! same(was, now->second))
            firsts.try_emplace(id, was, true);
    }

    for (const auto& [id, is] : after)
        if (before.find(id) == before.end())
            firsts.try_emplace(id, is, false);
}

} // namespace

bool SongPicture::Mark::operator==(const Mark& other) const
{
    return std::abs(beat - other.beat) < kBeatSlack && std::abs(endBeat - other.endBeat) < kBeatSlack
           && text == other.text;
}

bool SongPicture::playsChords(const te::MidiList& notes)
{
    std::vector<double> starts;
    starts.reserve(static_cast<std::size_t>(notes.getNumNotes()));
    for (const auto* note : notes.getNotes())
        starts.push_back(note->getStartBeat().inBeats());
    std::sort(starts.begin(), starts.end());

    std::size_t together = 0;
    for (std::size_t first = 0; first < starts.size();) {
        std::size_t next = first + 1;
        while (next < starts.size() && starts[next] - starts[first] < 0.12)
            ++next;
        if (next - first >= 3)
            together += next - first;
        first = next;
    }
    return together > 0 && together * 3 >= starts.size();
}

SongPicture SongPicture::take(te::Edit& edit, const ProjectController& controller)
{
    SongPicture picture;
    auto& tempo = edit.tempoSequence;
    const auto beatOf = [&tempo](te::TimePosition time) { return tempo.toBeats(time).inBeats(); };
    int order = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        const auto trackId = track->itemID.toString();
        Track one;
        one.name = track->getName();
        one.order = order++;
        one.player = komites::KomitesController::isPlayerTrack(*track);
        one.muted = track->isMuted(false);
        one.soloed = track->isSolo(false);
        one.armed = controller.isTrackArmed(*track);

        if (one.player) {
            const auto state = track->state.getChildWithName(komites::KomitesController::kStateNode);
            const auto player = komites::KomitesController::PlayerState::fromValueTree(state);
            one.playsWhat = player.styleText;
            one.role = player.role;
            // Without what the engine writes back by itself once it has read the words.
            auto settings = player;
            settings.styleText = {};
            settings.styleTokens = {};
            settings.energyBaseText = {};
            settings.lowTokens = {};
            settings.highTokens = {};
            one.playerSettings = hashOf(settings.toValueTree(), {});
        }

        HashStream sends;
        HashStream automation;

        for (auto* plugin : track->pluginList) {
            if (plugin == nullptr)
                continue;

            addAutomation(automation, plugin->state);

            if (auto* volume = dynamic_cast<te::VolumeAndPanPlugin*>(plugin)) {
                one.volumeDb = te::volumeFaderPositionToDB(volume->volume.get());
                one.pan = volume->pan.get();
            } else if (dynamic_cast<te::AuxSendPlugin*>(plugin) != nullptr) {
                plugin->state.writeToStream(sends);
            } else if (dynamic_cast<te::LevelMeterPlugin*>(plugin) == nullptr
                       && ! komites::isListenerPlugin(plugin)
                       && dynamic_cast<komites::KomitesPlayerPlugin*>(plugin) == nullptr) {
                one.effects[plugin->itemID.toString()]
                    = { plugin->getName(), plugin->isSynth(), hashOf(plugin->state, { te::IDs::AUTOMATIONCURVE }) };
            }
        }

        one.sends = sends.result();
        one.automation = automation.result();
        picture.tracks[trackId] = one;

        for (auto* clip : track->getClips()) {
            if (clip == nullptr || ProjectController::isTakeCompClip(*clip))
                continue;

            Region region;
            region.trackId = trackId;
            region.name = clip->getName();
            region.startBeat = beatOf(clip->getPosition().getStart());
            region.endBeat = beatOf(clip->getPosition().getEnd());
            const auto* notes = dynamic_cast<te::MidiClip*>(clip);
            region.notes = notes != nullptr;
            region.chords = notes != nullptr && playsChords(notes->getSequence());
            region.recording = ! region.notes && ! one.player;
            region.content = hashOf(clip->state, { te::IDs::name, te::IDs::start, te::IDs::length, te::IDs::colour });
            picture.regions[clip->itemID.toString()] = region;
        }

        for (const auto& folder : controller.getTakeFolders(*track)) {
            if (folder.takes.empty())
                continue;

            Region region;
            region.trackId = trackId;
            region.name = one.name;
            region.startBeat = folder.startBeat;
            region.endBeat = folder.endBeat;
            region.notes = folder.kind == ProjectController::TakeFolderKind::midi;
            region.recording = ! one.player;
            region.takes = static_cast<int>(folder.takes.size());

            HashStream content;

            for (const auto& take : folder.takes) {
                content.writeString(take.name);
                content.writeString(take.audioFile.getFullPathName());
                content.writeDouble(take.startBeat);
                content.writeDouble(take.sourceOffsetSeconds);

                if (take.midiSequence.isValid())
                    take.midiSequence.writeToStream(content);
            }

            for (const auto& segment : folder.compSegments) {
                content.writeInt(segment.takeIndex);
                content.writeDouble(segment.startBeat);
                content.writeDouble(segment.endBeat);
            }

            content.writeInt(folder.activeTakeIndex);
            region.content = content.result();
            picture.regions[folderKey(region.trackId, folder.id)] = region;
        }
    }

    const TempoMapController map(edit);

    for (const auto& point : map.getTempoPoints())
        picture.tempos.push_back({ point.startBeat, point.startBeat,
                                   juce::String(std::round(point.bpm * 100.0) / 100.0) + "/" + juce::String(point.curve, 2) });

    for (const auto& point : map.getSignaturePoints())
        picture.signatures.push_back({ point.startBeat, point.startBeat,
                                       juce::String(point.numerator) + "/" + juce::String(point.denominator) });

    for (const auto& section : ArrangementController::getSections(edit))
        picture.sections.push_back({ section.startBeat, section.endBeat, section.name });

    for (const auto& place : LeadIns::places(edit))
        for (const auto& section : ArrangementController::getSections(edit))
            if (section.markerId == place.markerId)
                picture.leadIns[place.markerId] = { section.name, LeadIns::describe(edit, place.markerId), place.from(), place.target };

    for (const auto& chord : ChordController::getChords(edit))
        picture.chords.push_back({ chord.startBeat, chord.startBeat + chord.lengthBeats, chord.name });

    if (auto master = edit.getMasterVolumePlugin())
        picture.masterDb = te::volumeFaderPositionToDB(master->volume.get());

    return picture;
}

//==============================================================================
void SongChangeLog::add(const SongPicture& before, const SongPicture& after)
{
    remember(tracks, before.tracks, after.tracks, sameTrack);
    remember(regions, before.regions, after.regions, sameRegion);

    const auto touch = [](bool& touched, bool differs, auto& kept, const auto& value) {
        if (differs && ! touched) {
            kept = value;
            touched = true;
        }
    };

    touch(tempoTouched, ! sameMarks(before.tempos, after.tempos), first.tempos, before.tempos);
    touch(signatureTouched, ! sameMarks(before.signatures, after.signatures), first.signatures, before.signatures);
    touch(sectionsTouched, ! sameMarks(before.sections, after.sections), first.sections, before.sections);
    touch(leadInsTouched, ! sameLeadIns(before.leadIns, after.leadIns), first.leadIns, before.leadIns);
    touch(chordsTouched, ! sameMarks(before.chords, after.chords), first.chords, before.chords);
    touch(masterTouched, std::abs(before.masterDb - after.masterDb) >= kDbSlack, first.masterDb, before.masterDb);
}

bool SongChangeLog::isEmpty() const noexcept
{
    return tracks.empty() && regions.empty() && ! tempoTouched && ! signatureTouched && ! sectionsTouched
           && ! leadInsTouched && ! chordsTouched && ! masterTouched;
}

bool SongChangeLog::madeRegion(const juce::String& regionId) const
{
    const auto found = regions.find(regionId);
    return found != regions.end() && ! found->second.second;
}

std::map<juce::String, RegionMark> SongChangeLog::regionMarks(const SongPicture& now) const
{
    std::map<juce::String, RegionMark> marks;

    for (const auto& [id, was] : regions) {
        const auto is = now.regions.find(id);

        if (is == now.regions.end())
            continue;

        if (! was.second)
            marks[id] = RegionMark::isNew;
        else if (! sameRegion(was.first, is->second))
            marks[id] = is->second.takes > was.first.takes ? RegionMark::newTake : RegionMark::changed;
    }

    return marks;
}

std::vector<SongChange> SongChangeLog::describe(const SongPicture& now) const
{
    using Kind = SongChange::Kind;
    std::vector<SongChange> changes;

    const auto trackName = [&](const juce::String& id) {
        if (const auto is = now.tracks.find(id); is != now.tracks.end())
            return is->second.name;

        const auto was = tracks.find(id);
        return was != tracks.end() ? was->second.first.name : juce::String("a track");
    };
    const auto isPlayer = [&](const juce::String& id) {
        const auto is = now.tracks.find(id);
        return is != now.tracks.end() && is->second.player;
    };
    const auto isNewTrack = [&](const juce::String& id) {
        const auto was = tracks.find(id);
        return was != tracks.end() && ! was->second.second && now.tracks.count(id) > 0;
    };
    const auto isDeletedTrack = [&](const juce::String& id) {
        const auto was = tracks.find(id);
        return was != tracks.end() && was->second.second && now.tracks.count(id) == 0;
    };

    //------------------------------------------------------------------ regions, one row per track and kind of change
    enum class Did { appeared, anotherTake, rewrote, moved, resized, renamed, removed };
    struct Group {
        std::vector<const SongPicture::Region*> regions;
        juce::StringArray ids;
        double start = 0.0;
        double end = 0.0;
    };
    std::map<std::pair<juce::String, Did>, Group> groups;

    const auto put = [&](const juce::String& id, const SongPicture::Region& region, Did did) {
        auto& group = groups[{ region.trackId, did }];
        group.start = group.regions.empty() ? region.startBeat : std::min(group.start, region.startBeat);
        group.end = group.regions.empty() ? region.endBeat : std::max(group.end, region.endBeat);
        group.regions.push_back(&region);
        group.ids.add(id);
    };

    for (const auto& [id, was] : regions) {
        const auto is = now.regions.find(id);

        if (is == now.regions.end()) {
            if (was.second && ! isDeletedTrack(was.first.trackId))
                put(id, was.first, Did::removed);

            continue;
        }

        const auto& region = is->second;

        if (! was.second)
            put(id, region, Did::appeared);
        else if (region.takes > was.first.takes)
            put(id, region, Did::anotherTake);
        else if (region.content != was.first.content)
            put(id, region, Did::rewrote);
        else if (region.trackId != was.first.trackId || std::abs(region.startBeat - was.first.startBeat) >= kBeatSlack)
            put(id, region, Did::moved);
        else if (std::abs(region.endBeat - was.first.endBeat) >= kBeatSlack)
            put(id, region, Did::resized);
        else if (region.name != was.first.name)
            put(id, region, Did::renamed);
    }

    const auto add = [&changes](Kind kind, const juce::String& text, const juce::String& trackId = {}) -> SongChange& {
        SongChange change;
        change.kind = kind;
        change.text = text;
        change.trackId = trackId;
        changes.push_back(std::move(change));
        return changes.back();
    };

    std::vector<std::pair<int, juce::String>> trackOrder;

    for (const auto& [id, track] : now.tracks)
        trackOrder.emplace_back(track.order, id);

    std::sort(trackOrder.begin(), trackOrder.end());

    for (const auto& [position, id] : trackOrder) {
        juce::ignoreUnused(position);
        const auto name = trackName(id);
        const bool player = isPlayer(id);

        if (isNewTrack(id)) {
            auto& change = add(player ? Kind::magenta : Kind::track, player ? "New player: " + name : "New track: " + name, id);

            if (const auto made = groups.find({ id, Did::appeared }); made != groups.end()) {
                change.startBeat = made->second.start;
                change.endBeat = made->second.end;
                change.regionIds = made->second.ids;
            }

            continue;
        }

        const auto firstOfTrack = static_cast<std::ptrdiff_t>(changes.size());

        for (auto group = groups.lower_bound({ id, Did::appeared }); group != groups.end() && group->first.first == id;
             ++group) {
            const auto& all = group->second.regions;
            const int count = static_cast<int>(all.size());
            const bool notes = std::all_of(all.begin(), all.end(), [](const auto* region) { return region->notes; });
            const auto what = notes ? juce::String("notes") : juce::String("audio");
            juce::String text;

            switch (group->first.second) {
                case Did::appeared:    text = player ? "New part for " + name : "New " + what + " on " + name; break;
                case Did::anotherTake: text = player ? "Another take for " + name : "New take on " + name; break;
                case Did::rewrote:     text = player ? "Changed part for " + name : "Changed " + what + " on " + name; break;
                case Did::moved:       text = "Moved " + counted(count, "a region", "regions") + " on " + name; break;
                case Did::resized:     text = "Changed the length of " + counted(count, "a region", "regions") + " on " + name; break;
                case Did::renamed:     text = "Renamed " + counted(count, "a region", "regions") + " on " + name; break;
                case Did::removed:     text = "Removed " + counted(count, "a region", "regions") + " from " + name; break;
            }

            auto& change = add(player ? Kind::magenta : notes ? Kind::notes : Kind::audio, text, id);
            change.startBeat = group->second.start;
            change.endBeat = group->second.end;
            change.regionIds = group->second.ids;
        }

        // In the order of the song.
        std::stable_sort(changes.begin() + firstOfTrack, changes.end(),
                         [](const SongChange& a, const SongChange& b) { return a.startBeat < b.startBeat; });
    }

    //------------------------------------------------------------------ tracks
    for (const auto& [id, was] : tracks) {
        const auto is = now.tracks.find(id);

        if (is == now.tracks.end()) {
            if (was.second)
                add(Kind::track, "Deleted the track " + was.first.name);

            continue;
        }

        if (! was.second)
            continue;

        if (is->second.name != was.first.name)
            add(Kind::track, "Renamed " + was.first.name + " to " + is->second.name, id);

        if (is->second.playsWhat != was.first.playsWhat)
            add(Kind::magenta, "New description for " + is->second.name, id);
        else if (is->second.playerSettings != was.first.playerSettings)
            add(Kind::magenta, "New settings for " + is->second.name, id);
    }

    //------------------------------------------------------------------ the song
    if (tempoTouched && ! sameMarks(first.tempos, now.tempos)) {
        const auto bpm = [](const SongPicture::Mark& mark) { return mark.text.upToFirstOccurrenceOf("/", false, false); };

        if (first.tempos.size() == 1 && now.tempos.size() == 1) {
            add(Kind::song, "Tempo " + bpm(first.tempos.front()) + " to " + bpm(now.tempos.front()));
        } else {
            auto& change = add(Kind::song, "Changed the tempo");
            const auto range = differingRange(first.tempos, now.tempos);
            change.startBeat = range.first;
            change.endBeat = range.second;
        }
    }

    if (signatureTouched && ! sameMarks(first.signatures, now.signatures))
        add(Kind::song, now.signatures.size() == 1 ? "Time signature " + now.signatures.front().text
                                                   : juce::String("Changed the time signature"));

    if (sectionsTouched && ! sameMarks(first.sections, now.sections)) {
        juce::StringArray added;

        for (const auto& section : now.sections)
            if (std::none_of(first.sections.begin(), first.sections.end(),
                             [&](const auto& old) { return old.text == section.text; }))
                added.addIfNotAlreadyThere(section.text);

        auto text = juce::String("Changed the sections");

        if (first.sections.empty() && now.sections.size() > 3)
            text = "Laid out " + juce::String(static_cast<int>(now.sections.size())) + " sections";
        else if (! added.isEmpty() && added.size() <= 3)
            text = (added.size() == 1 ? "New section: " : "New sections: ") + added.joinIntoString(", ");

        auto& change = add(Kind::song, text);
        const auto range = differingRange(first.sections, now.sections);
        change.startBeat = range.first;
        change.endBeat = range.second;
    }

    if (leadInsTouched) {
        for (const auto& [section, is] : now.leadIns) {
            const auto was = first.leadIns.find(section);
            if (was != first.leadIns.end() && was->second.words == is.words)
                continue;
            auto& change = add(Kind::song, "Before " + is.section + ": " + is.words.substring(0, 1).toLowerCase() + is.words.substring(1));
            change.startBeat = is.startBeat;
            change.endBeat = is.endBeat;
        }
        for (const auto& [section, was] : first.leadIns)
            if (now.leadIns.find(section) == now.leadIns.end()
                && std::any_of(now.sections.begin(), now.sections.end(), [&was = was](const auto& mark) { return mark.text == was.section; }))
                add(Kind::song, "Nothing leads into " + was.section + " any more");
    }

    if (chordsTouched && ! sameMarks(first.chords, now.chords)) {
        auto& change = add(Kind::song, first.chords.empty() ? "New chords"
                                       : now.chords.empty() ? "Removed the chords"
                                                            : "Changed the chords");
        const auto range = differingRange(first.chords, now.chords);
        change.startBeat = range.first;
        change.endBeat = range.second;
    }

    //------------------------------------------------------------------ the mix
    for (const auto& [position, id] : trackOrder) {
        juce::ignoreUnused(position);
        const auto was = tracks.find(id);

        if (was == tracks.end() || ! was->second.second)
            continue;

        const auto& before = was->second.first;
        const auto& after = now.tracks.at(id);
        const auto& name = after.name;

        if (std::abs(after.volumeDb - before.volumeDb) >= kDbSlack) {
            // A fader all the way down has no size in dB worth reading.
            constexpr float silence = -60.0f;
            add(Kind::mix, after.volumeDb <= silence    ? name + " turned all the way down"
                           : before.volumeDb <= silence ? name + " turned up again"
                                                        : name + " " + amount(after.volumeDb - before.volumeDb), id);
        }

        if (std::abs(after.pan - before.pan) >= kPanSlack)
            add(Kind::mix, std::abs(after.pan) < kPanSlack ? name + " moved to the middle"
                           : name + (after.pan < before.pan ? " moved to the left" : " moved to the right"), id);

        if (after.muted != before.muted)
            add(Kind::mix, (after.muted ? "Muted " : "Unmuted ") + name, id);

        if (after.soloed != before.soloed)
            add(Kind::mix, (after.soloed ? "Soloed " : "Solo off for ") + name, id);

        juce::StringArray effectChanges;
        bool newSound = false;

        for (const auto& [effectId, effect] : after.effects) {
            const auto old = before.effects.find(effectId);

            if (old == before.effects.end()) {
                newSound = newSound || effect.instrument;

                if (! effect.instrument)
                    effectChanges.add("Added " + effect.name + " to " + name);
            } else if (old->second.state != effect.state) {
                if (effect.instrument)
                    newSound = true;
                else
                    effectChanges.add("Changed " + effect.name + " on " + name);
            }
        }

        for (const auto& [effectId, effect] : before.effects)
            if (after.effects.find(effectId) == after.effects.end() && ! effect.instrument)
                effectChanges.add("Removed " + effect.name + " from " + name);

        if (newSound)
            add(Kind::track, "New sound for " + name, id);

        if (effectChanges.size() == 1)
            add(Kind::mix, effectChanges[0], id);
        else if (effectChanges.size() > 1)
            add(Kind::mix, "Changed " + juce::String(effectChanges.size()) + " effects on " + name, id);

        if (after.sends != before.sends)
            add(Kind::mix, "Changed the sends of " + name, id);

        if (after.automation != before.automation)
            add(Kind::mix, "Changed the automation on " + name, id);
    }

    if (masterTouched && std::abs(now.masterDb - first.masterDb) >= kDbSlack)
        add(Kind::mix, "The whole song " + amount(now.masterDb - first.masterDb));

    return changes;
}

//==============================================================================
juce::String barsFor(const te::Edit& edit, double startBeat, double endBeat)
{
    if (endBeat <= startBeat)
        return {};

    const auto barAt = [&edit](double beat) {
        const auto time = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, beat)));
        return edit.tempoSequence.toBarsAndBeats(time).bars + 1;
    };
    const int firstBar = barAt(startBeat + kBeatSlack);
    // A region that ends on a bar line does not reach into that bar.
    const int lastBar = std::max(firstBar, barAt(endBeat - kBeatSlack));
    return firstBar == lastBar ? "Bar " + juce::String(firstBar)
                               : "Bars " + juce::String(firstBar) + " to " + juce::String(lastBar);
}

} // namespace kantus
