#include "ui/NextSteps.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace kantus {

namespace {

using Region = SongPicture::Region;

struct Added {
    juce::String id;
    Region region;
};

double overlap(double startA, double endA, double startB, double endB)
{
    const double shared = std::min(endA, endB) - std::max(startA, startB);
    return shared > 0.01 ? shared : 0.0; // a take that ends a hair late is not in the next section
}

/** True when the track has something in most of these bars. */
bool playsIn(const SongPicture& song, const juce::String& trackId, double startBeat, double endBeat)
{
    double covered = 0.0;

    for (const auto& [id, region] : song.regions)
        if (region.trackId == trackId)
            covered += overlap(region.startBeat, region.endBeat, startBeat, endBeat);

    return covered > (endBeat - startBeat) * 0.5;
}

juce::StringArray playersIn(const SongPicture& song)
{
    juce::StringArray ids;

    for (const auto& [id, track] : song.tracks)
        if (track.player)
            ids.add(id);

    return ids;
}

juce::StringArray playersWithout(const SongPicture& song, double startBeat, double endBeat)
{
    auto ids = playersIn(song);

    for (int i = ids.size(); --i >= 0;)
        if (playsIn(song, ids[i], startBeat, endBeat))
            ids.remove(i);

    return ids;
}

juce::String nameOf(const SongPicture& song, const juce::String& trackId)
{
    const auto found = song.tracks.find(trackId);
    return found != song.tracks.end() ? found->second.name : juce::String();
}

/** The most takes the track held in these bars. A single region is one. */
int takesIn(const SongPicture& song, const juce::String& trackId, double startBeat, double endBeat)
{
    int most = 0;

    for (const auto& [id, region] : song.regions)
        if (region.trackId == trackId && overlap(region.startBeat, region.endBeat, startBeat, endBeat) > 0.0)
            most = std::max({ most, region.takes, 1 });

    return most;
}

/** Something that fills bars where its track had nothing, or one more take: the second one turns
    the region into a take folder, which is another thing. Cutting, moving and renaming finish
    nothing. */
std::vector<Added> addedParts(const SongPicture& before, const SongPicture& now)
{
    std::vector<Added> added;

    for (const auto& [id, region] : now.regions) {
        const auto old = before.regions.find(id);
        const bool isMore = old != before.regions.end()
                                ? region.takes > old->second.takes
                                : ! playsIn(before, region.trackId, region.startBeat, region.endBeat)
                                      || region.takes > takesIn(before, region.trackId, region.startBeat, region.endBeat);

        if (isMore && region.endBeat > region.startBeat)
            added.push_back({ id, region });
    }

    return added;
}

const SongPicture::Mark* sectionAt(const SongPicture& song, double beat)
{
    for (const auto& section : song.sections)
        if (beat >= section.beat - 1.0e-6 && beat < section.endBeat - 1.0e-6)
            return &section;

    return nullptr;
}

NextStep writeStep(juce::String label, juce::StringArray players, double startBeat, double endBeat, juce::String place)
{
    NextStep step;
    step.label = std::move(label);
    step.what = NextStep::Do::write;
    step.trackIds = std::move(players);
    step.startBeat = startBeat;
    step.endBeat = endBeat;
    step.placeName = std::move(place);
    return step;
}

NextStep askStep(juce::String label, juce::String words)
{
    NextStep step;
    step.label = std::move(label);
    step.words = std::move(words);
    return step;
}

NextStep plainStep(juce::String label, juce::String words)
{
    auto step = askStep(std::move(label), std::move(words));
    step.what = NextStep::Do::plain;
    return step;
}

bool isBass(const SongPicture::Track& track)
{
    return (track.role + " " + track.name).containsIgnoreCase("bass");
}

bool isDrums(const SongPicture::Track& track)
{
    const auto called = (track.role + " " + track.name).toLowerCase();
    return called.contains("drum") || called.contains("kit") || called.contains("beat") || called.contains("percussion");
}

/** The other half of the rhythm section, while only one of the two is there. */
std::optional<NextStep> missingHalf(const SongPicture& now)
{
    const auto has = [&now](bool (*is)(const SongPicture::Track&)) {
        return std::any_of(now.tracks.begin(), now.tracks.end(), [is](const auto& track) { return is(track.second); });
    };
    const bool bass = has(isBass), drums = has(isDrums);

    if (bass == drums)
        return {};
    return bass ? plainStep("Add drums", "add drums") : plainStep("Add a bass", "add a bass");
}

/** The song has a rhythm section, or half of one, that isn't Magenta's. */
bool hasOwnRhythm(const SongPicture& now)
{
    return std::any_of(now.regions.begin(), now.regions.end(), [&now](const auto& region) {
        const auto track = now.tracks.find(region.second.trackId);
        return track != now.tracks.end() && (isBass(track->second) || isDrums(track->second));
    });
}

using BarsFor = std::function<juce::String(double, double)>;

/** "in bars 5 to 12" */
juce::String inBars(const BarsFor& barsFor, double startBeat, double endBeat)
{
    const auto bars = barsFor(startBeat, endBeat);
    return bars.isEmpty() ? juce::String() : " in " + bars.substring(0, 1).toLowerCase() + bars.substring(1);
}

/** The user recorded, played or imported something; `alone` when it was one part. `withNotes` are the
    tracks that got notes. */
std::vector<NextStep> afterRecording(const SongPicture& now, const Added& part, bool alone, const juce::StringArray& withNotes,
                                     bool aurisHere, const BarsFor& barsFor)
{
    std::vector<NextStep> steps;
    const auto& region = part.region;
    const auto track = nameOf(now, region.trackId);
    const auto where = inBars(barsFor, region.startBeat, region.endBeat);

    if (region.takes > 1) {
        NextStep compare;
        compare.label = "Compare the " + juce::String(region.takes) + " takes";
        compare.what = NextStep::Do::compareTakes;
        compare.trackIds.add(region.trackId);
        compare.regionId = part.id;
        steps.push_back(std::move(compare));
    }

    // Only what was recorded here: an import has no second take.
    const auto recorded = now.tracks.find(region.trackId);
    if (region.takes <= 1 && recorded != now.tracks.end() && recorded->second.armed) {
        NextStep again;
        again.label = "Record another take";
        again.what = NextStep::Do::recordAgain;
        again.trackIds.add(region.trackId);
        again.regionId = part.id;
        again.startBeat = region.startBeat;
        again.endBeat = region.endBeat;
        steps.push_back(std::move(again));
    }

    // Magenta plays by the chords, so a part that has them comes first.
    if (region.chords && now.chords.empty()) {
        NextStep chords;
        chords.label = "Write down the chords";
        chords.what = NextStep::Do::chords;
        chords.trackIds.add(region.trackId);
        chords.regionId = part.id;
        steps.push_back(std::move(chords));
    }

    if (playersIn(now).isEmpty() && ! hasOwnRhythm(now)) {
        NextStep band;
        band.label = "Add bass and drums";
        band.what = NextStep::Do::band;
        steps.push_back(std::move(band));
    } else if (const auto silent = playersWithout(now, region.startBeat, region.endBeat); ! silent.isEmpty()) {
        steps.push_back(writeStep(silent.size() == 1 ? "Let " + nameOf(now, silent[0]) + " play along"
                                                     : juce::String("Let the players play along"),
                                  silent, region.startBeat, region.endBeat, {}));
    } else if (auto half = missingHalf(now)) {
        steps.push_back(std::move(*half));
    }

    if (region.notes) {
        if (aurisHere && alone)
            steps.push_back(askStep("Tighten the timing", "Tighten the timing of what I just played on \"" + track + "\"" + where
                                                              + " a little. Keep the feel."));
        if (alone && region.takes == 0) {
            NextStep real;
            real.label = "Play it with Magenta";
            real.what = NextStep::Do::otherSound;
            real.trackIds.add(region.trackId);
            real.regionId = part.id;
            steps.push_back(std::move(real));
        } else if (withNotes.size() > 1) {
            NextStep all;
            all.label = "Play them with Magenta";
            all.what = NextStep::Do::playParts;
            all.trackIds = withNotes;
            steps.push_back(std::move(all));
        }
    } else if (region.takes == 0) { // a take has no region of its own to open
        NextStep convert;
        convert.trackIds.add(region.trackId);
        convert.regionId = part.id;
        convert.label = "Play it on another instrument";
        convert.what = NextStep::Do::otherSound;
        steps.push_back(convert);
        convert.label = "Turn it into notes";
        convert.what = NextStep::Do::toNotes;
        steps.push_back(std::move(convert));
    }

    return steps;
}

/** Magenta finished a part. */
std::vector<NextStep> afterMagenta(const SongPicture& now, const Added& part, bool aurisHere, const BarsFor& barsFor)
{
    std::vector<NextStep> steps;
    const auto& region = part.region;
    const auto player = nameOf(now, region.trackId);
    const auto* here = sectionAt(now, region.startBeat);
    steps.push_back(writeStep("Write another take", { region.trackId }, region.startBeat, region.endBeat,
                              here != nullptr ? here->text : juce::String()));

    // Alone it is not a groove yet.
    if (now.regions.size() == 1)
        if (auto half = missingHalf(now))
            steps.push_back(std::move(*half));

    if (const auto* next = sectionAt(now, region.endBeat);
        next != nullptr && ! playsIn(now, region.trackId, next->beat, next->endBeat))
        steps.push_back(writeStep("Write " + next->text + " too", { region.trackId }, next->beat, next->endBeat, next->text));

    if (aurisHere)
        steps.push_back(askStep("Try it calmer", "Write another take for \"" + player + "\""
                                                     + inBars(barsFor, region.startBeat, region.endBeat)
                                                     + ", calmer and with more space. Leave the player's own style as it is."));

    return steps;
}

/** New chords that end before their section, or before the music, can go on. */
std::vector<NextStep> afterChords(const SongPicture& before, const SongPicture& now, const BarsFor& barsFor)
{
    double end = 0.0, last = 0.0, oldEnd = 0.0, until = 0.0;

    for (const auto& chord : now.chords)
        if (chord.endBeat > end) {
            end = chord.endBeat;
            last = chord.beat;
        }
    for (const auto& chord : before.chords)
        oldEnd = std::max(oldEnd, chord.endBeat);
    if (now.chords == before.chords || end <= oldEnd + 0.01)
        return {};

    for (const auto& [id, region] : now.regions)
        until = std::max(until, region.endBeat);
    for (const auto& section : now.sections)
        if (last >= section.beat - 0.001 && end < section.endBeat - 0.001)
            until = section.endBeat;

    const auto where = until > end + 0.99 ? inBars(barsFor, end, until) : juce::String();
    return where.isEmpty() ? std::vector<NextStep> {} : std::vector<NextStep> { plainStep("Repeat the chords" + where, "repeat the chords") };
}

/** The players wrote together. */
std::vector<NextStep> afterBand(const SongPicture& now, const std::vector<Added>& parts)
{
    std::vector<NextStep> steps;
    juce::StringArray players;
    double startBeat = parts.front().region.startBeat, endBeat = parts.front().region.endBeat;

    for (const auto& part : parts) {
        players.addIfNotAlreadyThere(part.region.trackId);
        startBeat = std::min(startBeat, part.region.startBeat);
        endBeat = std::max(endBeat, part.region.endBeat);
    }

    if (players.size() < 2)
        return steps;

    const auto* here = sectionAt(now, startBeat);
    steps.push_back(writeStep("Write new takes", players, startBeat, endBeat,
                              here != nullptr && std::abs(here->endBeat - endBeat) < 0.01 ? here->text : juce::String()));

    if (const auto* next = sectionAt(now, endBeat)) {
        auto silent = playersWithout(now, next->beat, next->endBeat);
        for (int i = silent.size(); --i >= 0;)
            if (! players.contains(silent[i]))
                silent.remove(i);
        if (! silent.isEmpty())
            steps.push_back(writeStep("Write " + next->text + " too", silent, next->beat, next->endBeat, next->text));
    }

    return steps;
}

} // namespace

std::vector<NextStep> nextStepsAfter(const SongPicture& before, const SongPicture& now, bool aurisHere, const BarsFor& barsFor)
{
    std::vector<NextStep> steps;
    const auto added = addedParts(before, now);
    const auto byPlayer = [&now](const Added& part) {
        const auto track = now.tracks.find(part.region.trackId);
        return track != now.tracks.end() && track->second.player;
    };

    // Of several parts the user added at once, an import or a paste, one stands for all.
    // The one with the chords says most.
    auto own = std::find_if(added.begin(), added.end(), [&](const Added& part) {
        const auto track = now.tracks.find(part.region.trackId);
        return part.region.chords && ! byPlayer(part) && track != now.tracks.end() && ! isDrums(track->second);
    });
    if (own == added.end())
        own = std::find_if(added.begin(), added.end(), [&](const Added& part) { return ! byPlayer(part); });

    juce::StringArray withNotes;
    for (const auto& part : added)
        if (part.region.notes && part.region.takes == 0 && ! byPlayer(part))
            withNotes.addIfNotAlreadyThere(part.region.trackId);

    if (own != added.end())
        steps = afterRecording(now, *own, added.size() == 1, withNotes, aurisHere, barsFor);
    else if (added.size() == 1)
        steps = afterMagenta(now, added.front(), aurisHere, barsFor);
    else if (! added.empty())
        steps = afterBand(now, added);

    if (steps.empty() && added.empty())
        steps = afterChords(before, now, barsFor);

    if (steps.empty() && added.empty()) {
        // Players that have nothing to play yet.
        juce::StringArray fresh;
        for (const auto& id : playersIn(now))
            if (before.tracks.count(id) == 0)
                fresh.add(id);

        double songEnd = 0.0;
        for (const auto& [id, region] : now.regions)
            songEnd = std::max(songEnd, region.endBeat);
        for (const auto& section : now.sections)
            songEnd = std::max(songEnd, section.endBeat);

        if (! fresh.isEmpty() && songEnd > 0.0)
            steps.push_back(writeStep(fresh.size() == 1 ? "Write a part for " + nameOf(now, fresh[0])
                                                        : juce::String("Write all their parts"),
                                      fresh, 0.0, songEnd, "Whole Song"));

        // A section nobody plays in yet.
        if (fresh.isEmpty() && now.sections.size() > before.sections.size())
            for (const auto& section : now.sections) {
                const bool isNew = std::none_of(before.sections.begin(), before.sections.end(), [&section](const auto& old) {
                    return old.text == section.text;
                });
                auto silent = playersIn(now);
                for (const auto& [id, region] : now.regions)
                    if (overlap(region.startBeat, region.endBeat, section.beat, section.endBeat) > 0.0)
                        silent.removeString(region.trackId);

                if (isNew && ! silent.isEmpty()) {
                    steps.push_back(writeStep("Write the parts for " + section.text, silent, section.beat, section.endBeat,
                                              section.text));
                    break;
                }
            }
    }

    if (steps.size() > static_cast<std::size_t>(NextSteps::maxSteps))
        steps.resize(static_cast<std::size_t>(NextSteps::maxSteps));

    return steps;
}

//==============================================================================
NextSteps::NextSteps(Studio studioToUse) : studio(std::move(studioToUse)) {}

void NextSteps::setEnabled(bool shouldSuggest)
{
    enabled = shouldSuggest;
    started = false;
    clear();
}

void NextSteps::choose(const NextStep& step)
{
    offerAgain = step.what == NextStep::Do::tempo;
    clear();
}

void NextSteps::songReplaced()
{
    started = false;
    offerAgain = false;
    update.clear();
    tempo.clear();
    loneRecording.clear();
    clear();
}

void NextSteps::clear()
{
    steps.clear();
    show(false);
}

void NextSteps::show(bool quiet)
{
    const bool wasShown = ! shown.empty();
    auto wanted = steps;

    // What no longer fits comes first, for as long as it doesn't. The tempo comes before anyone
    // else plays, because their bars depend on it.
    for (const auto& [label, what] : { std::pair { tempo, NextStep::Do::tempo }, std::pair { update, NextStep::Do::update } })
        if (label.isNotEmpty()) {
            NextStep step;
            step.label = label;
            step.what = what;
            step.regionId = what == NextStep::Do::tempo ? loneRecording : juce::String();
            wanted.insert(wanted.begin(), std::move(step));
        }
    wanted.resize(std::min(wanted.size(), static_cast<std::size_t>(maxSteps)));

    const bool replaced = quiet && ! wanted.empty()
                          && (shown.size() != wanted.size()
                              || ! std::equal(wanted.begin(), wanted.end(), shown.begin(),
                                              [](const NextStep& a, const NextStep& b) {
                                                  return a.label == b.label && a.regionId == b.regionId
                                                         && a.trackIds == b.trackIds && a.words == b.words;
                                              }));

    if (quiet)
        shown = std::move(wanted);
    else
        shown.clear();

    if (studio.changed && (replaced || wasShown != ! shown.empty()))
        studio.changed();
}

void NextSteps::tick()
{
    if (! enabled)
        return;

    if (studio.isBusy()) {
        show(false);
        return;
    }

    const bool talking = studio.isAurisTalking();
    const auto current = studio.signature();

    if (! started || current != signature) {
        auto now = studio.picture();
        aurisHere = studio.isAurisHere();

        // What Auris did has a card of its own, with its own buttons.
        if (! offerAgain)
            before = std::move(last);
        offerAgain = false;
        steps = started && ! talking ? nextStepsAfter(before, now, aurisHere, studio.barsFor) : std::vector<NextStep> {};

        const auto alone = now.regions.size() == 1 && now.regions.begin()->second.recording && now.regions.begin()->second.takes == 0
                               ? now.regions.begin()->first : juce::String();
        if (alone != loneRecording)
            loneRecording = started && before.regions.empty() ? alone : juce::String();
        last = std::move(now);
        signature = current;
        started = true;
    } else if (aurisHere && ! studio.isAurisHere()) {
        // Auris left, and only what works without Auris stays.
        aurisHere = false;
        std::erase_if(steps, [](const NextStep& step) { return step.what == NextStep::Do::ask; });
    }

    update = studio.partsToUpdate ? studio.partsToUpdate() : juce::String();
    tempo = studio.tempoLabel && loneRecording.isNotEmpty() ? studio.tempoLabel(loneRecording) : juce::String();
    show(! talking);
}

} // namespace kantus
