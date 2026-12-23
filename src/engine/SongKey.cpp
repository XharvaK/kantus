#include "engine/SongKey.h"

#include "engine/ChordController.h"
#include "engine/ChordDetector.h"
#include "engine/KomitesController.h"
#include "engine/PatchLibrary.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <vector>

namespace kantus {

namespace {

int wrapped(int pitchClass) { return ((pitchClass % 12) + 12) % 12; }

/** The letter with its sharps and flats at the start of a chord. */
juce::String rootText(const juce::String& chord)
{
    int length = chord.isEmpty() ? 0 : 1;
    while (length < chord.length() && (chord[length] == '#' || chord[length] == 'b'))
        ++length;
    return chord.substring(0, length);
}

} // namespace

juce::String SongKey::Heard::getName() const
{
    return pitchNameInKey(key.rootPc, key.majorKeynote()) + (isMinor() ? " minor" : " major");
}

std::optional<SongKey::Heard> SongKey::heardIn(const te::Edit& edit)
{
    auto all = ChordController::getChords(edit);
    std::stable_sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.startBeat < b.startBeat; });
    std::vector<std::pair<juce::String, double>> chords;
    for (const auto& chord : all)
        chords.emplace_back(chord.name, chord.lengthBeats);
    return heardFrom(chords);
}

std::optional<SongKey::Heard> SongKey::heardFrom(const std::vector<std::pair<juce::String, double>>& chords)
{
    struct Sounding {
        ComposeEngine::Chord chord;
        double length = 0.0;
    };
    std::vector<Sounding> sounding;
    double whole = 0.0;
    for (const auto& [name, length] : chords)
        if (const auto read = ComposeEngine::parseChordSymbol(name); read.has_value() && ! read->noChord && length > 0.0) {
            sounding.push_back({ *read, length });
            whole += length;
        }
    if (sounding.empty())
        return {};

    const auto has = [](const Sounding& one, int interval) {
        return std::any_of(one.chord.intervals.begin(), one.chord.intervals.end(), [interval](int other) { return wrapped(other) == interval; });
    };
    // How much of a chord is made of the key's own notes. Sevenths and more are colour: they count a
    // little, so E7 A7 B7 is in E all the same.
    const auto fits = [&](const Sounding& one, int root, bool minor) {
        static constexpr bool kMajor[12] { true, false, true, false, true, true, false, true, false, true, false, true };
        static constexpr bool kMinor[12] { true, false, true, true, false, true, false, true, true, false, true, false };
        const int step = wrapped(one.chord.rootPc - root);
        double in = 0.0, all = 0.0;
        for (const int interval : one.chord.intervals) {
            const bool triad = wrapped(interval) <= 8;
            // The major chord on the fifth step belongs to a minor key as well.
            const bool leading = minor && step == 7 && wrapped(interval) == 4;
            const double weight = triad ? 1.0 : 0.25;
            all += weight;
            in += (minor ? kMinor : kMajor)[wrapped(step + interval)] ? weight : leading ? 0.9 * weight : 0.0;
        }
        return all > 0.0 ? in / all : 0.0;
    };

    std::optional<Heard> best;
    double most = 0.0;
    for (const bool minor : { false, true })
        for (int root = 0; root < 12; ++root) {
            const auto isHome = [&](const Sounding& one) { return one.chord.rootPc == root && has(one, minor ? 3 : 4); };
            double score = 0.0;
            for (const auto& one : sounding)
                score += one.length / whole * (fits(one, root, minor) + (isHome(one) ? 0.3 : 0.0));
            // Songs start at home and come back to it.
            score += isHome(sounding.front()) ? 0.15 : 0.0;
            score += isHome(sounding.back()) ? 0.15 : 0.0;
            for (std::size_t i = 1; i < sounding.size(); ++i)
                if (isHome(sounding[i]) && wrapped(sounding[i - 1].chord.rootPc - root) == 7 && has(sounding[i - 1], 4)) {
                    score += has(sounding[i - 1], 10) ? 0.2 : 0.1; // with its seventh it leads nowhere else
                    break;
                }
            if (score > most + 1.0e-9) {
                most = score;
                ComposeEngine::Key key;
                key.rootPc = root;
                key.scale = minor ? ComposeEngine::Scale::naturalMinor : ComposeEngine::Scale::major;
                best = Heard { key };
            }
        }
    return best;
}

juce::String SongKey::transposed(const juce::String& chord, int semitones, int majorKeynote)
{
    const auto read = ComposeEngine::parseChordSymbol(chord);
    if (! read.has_value() || read->noChord)
        return chord;
    const auto root = rootText(chord);
    auto rest = chord.substring(root.length());
    const auto name = [&](int pitchClass) { return pitchNameInKey(wrapped(pitchClass + semitones), wrapped(majorKeynote)); };
    if (const int slash = rest.lastIndexOfChar('/'); slash >= 0 && read->bassPc >= 0)
        rest = rest.substring(0, slash) + "/" + name(read->bassPc);
    return name(read->rootPc) + rest;
}

bool SongKey::hasNoKey(te::AudioTrack& track)
{
    const auto isRhythm = [](const juce::String& text) {
        return text.containsIgnoreCase("drum") || text.containsIgnoreCase("percussion") || text.containsIgnoreCase("beatbox");
    };
    if (isRhythm(track.getName()))
        return true;
    const auto* sound = PatchLibrary::shared().findPatch(PatchLibrary::soundOnTrack(track));
    return sound != nullptr && (isRhythm(sound->category) || isRhythm(sound->subcategory));
}

SongKey::Moved SongKey::transpose(te::Edit& edit, ProjectController& project, te::AudioTrack* only, int semitones)
{
    Moved moved;
    if (semitones == 0 || std::abs(semitones) > 24)
        return { false, "It can go up or down by 1 to 24 semitones." };
    if (edit.getTransport().isRecording())
        return { false, "Stop recording first." };

    const auto heard = heardIn(edit);
    undo::beginTransaction(edit, "Transpose");
    undo::BatchScope batch;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr || (only != nullptr && track != only) || (only == nullptr && hasNoKey(*track)))
            continue;
        if (! project.getTakeFolders(*track).empty())
            moved.stays.add(track->getName());
        if (komites::KomitesController::isPlayerTrack(*track))
            continue;
        for (auto* clip : track->getClips()) {
            if (clip == nullptr || ProjectController::isTakeCompClip(*clip))
                continue;
            const auto now = RegionController::read(*clip).transposeSemitones;
            if (RegionController::setTranspose(*clip, now + semitones).ok)
                ++moved.regions;
        }
    }

    if (only == nullptr) {
        const int newKeynote = wrapped((heard.has_value() ? heard->key.majorKeynote() : 0) + semitones);
        for (const auto& chord : ChordController::getChords(edit)) {
            const auto name = transposed(chord.name, semitones, newKeynote);
            if (name != chord.name && ChordController::setChord(edit, chord.clipId, name))
                ++moved.chords;
        }
    }

    moved.ok = moved.regions + moved.chords > 0;
    if (! moved.ok)
        moved.message = moved.stays.isEmpty() ? juce::String("There is nothing to transpose yet.")
                                              : juce::String("Takes stay as they were played, so there is nothing to transpose.");
    return moved;
}

} // namespace kantus
