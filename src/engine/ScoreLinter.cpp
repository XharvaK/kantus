#include "engine/ScoreLinter.h"

#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/MarkerController.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

namespace kantus {

namespace {

const juce::Identifier kTrackArmedProperty("kantusTrackArmed");

struct NoteEntry {
    int pitch = 60;
    double startBeat = 0.0;
    double endBeat = 0.0;
    int velocity = 100;
    juce::String trackId;
    juce::String trackName;
    juce::String clipId;
    bool drum = false;
};

bool trackSelected(const LintOptions& options, const juce::String& trackId)
{
    return options.trackIds.isEmpty() || options.trackIds.contains(trackId);
}

bool isDrumName(const juce::String& name)
{
    const auto lower = name.toLowerCase();
    return lower.contains("drum") || lower.contains("kit") || lower.contains("perc");
}

juce::String noteName(int pitch)
{
    static const std::array<const char*, 12> kNames {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int pitchClass = ((pitch % 12) + 12) % 12;
    const int octave = pitch / 12 - 1;
    return juce::String(kNames[static_cast<std::size_t>(pitchClass)]) + juce::String(octave);
}

std::vector<NoteEntry> collectNotes(const te::Edit& edit,
                                    const LintOptions& options,
                                    double startBeat,
                                    double endBeat)
{
    std::vector<NoteEntry> notes;

    for (auto* track : te::getAudioTracks(const_cast<te::Edit&>(edit))) {
        if (track == nullptr || ! trackSelected(options, track->itemID.toString()))
            continue;

        const bool drumTrack = isDrumName(track->getName());

        for (auto* clip : track->getClips()) {
            if (clip == nullptr)
                continue;

            auto* midi = dynamic_cast<te::MidiClip*>(clip);

            if (midi == nullptr)
                continue;

            const double clipStart = edit.tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();
            const double clipEnd = edit.tempoSequence.toBeats(midi->getPosition().getEnd()).inBeats();
            const double contentStart = midi->getContentStartBeat().inBeats();
            const bool looping = midi->isLooping();
            const double loopStart = looping ? midi->getLoopStartBeats().inBeats() : 0.0;
            const double loopLength = looping ? midi->getLoopLengthBeats().inBeats() : 0.0;

            const auto addNote = [&] (const te::MidiNote& note, double absStart, double absEnd) {
                const double heardStart = juce::jmax(clipStart, absStart);
                const double heardEnd = juce::jmin(clipEnd, absEnd);

                if (heardEnd <= heardStart + 1.0e-6)
                    return;

                NoteEntry entry;
                entry.pitch = note.getNoteNumber();
                entry.startBeat = heardStart;
                entry.endBeat = heardEnd;
                entry.velocity = note.getVelocity();
                entry.trackId = track->itemID.toString();
                entry.trackName = track->getName();
                entry.clipId = clip->itemID.toString();
                entry.drum = drumTrack
                             || (note.getNoteNumber() >= 35 && note.getNoteNumber() <= 59
                                 && isDrumName(midi->getName()));

                if (entry.endBeat < startBeat || entry.startBeat > endBeat)
                    return;

                notes.push_back(entry);
            };

            const auto& sequenceNotes = midi->getSequence().getNotes();

            if (looping && loopLength > 1.0e-4) {
                const double audibleEnd = juce::jmin(clipEnd, endBeat);
                const int loopCount = std::max(0, static_cast<int>(
                                                      std::ceil((audibleEnd - contentStart) / loopLength)))
                                      + 1;

                for (int rep = 0; rep < loopCount; ++rep) {
                    const double loopPos = static_cast<double>(rep) * loopLength;
                    const double nextLoopPos = loopPos + loopLength;

                    for (auto* note : sequenceNotes) {
                        if (note == nullptr || note->isMute())
                            continue;

                        double start = (note->getStartBeat().inBeats() - loopStart) + loopPos;
                        double length = note->getLengthBeats().inBeats();

                        if (start < loopPos) {
                            length -= loopPos - start;
                            start = loopPos;
                        }

                        if (start + length > nextLoopPos)
                            length -= (start + length) - nextLoopPos;

                        if (start < loopPos || start >= nextLoopPos || length <= 0.0)
                            continue;

                        const double absStart = contentStart + start;
                        addNote(*note, absStart, absStart + length);
                    }
                }
            } else {
                for (auto* note : sequenceNotes) {
                    if (note == nullptr || note->isMute())
                        continue;

                    const double absStart = contentStart + note->getStartBeat().inBeats();
                    addNote(*note, absStart, absStart + note->getLengthBeats().inBeats());
                }
            }
        }
    }

    std::sort(notes.begin(), notes.end(), [](const NoteEntry& a, const NoteEntry& b) {
        if (a.startBeat != b.startBeat)
            return a.startBeat < b.startBeat;
        return a.pitch < b.pitch;
    });

    return notes;
}

std::vector<int> scalePitchClasses(const ComposeEngine::Key& key)
{
    std::vector<int> classes;

    for (int degree = 0; degree < 7; ++degree)
        classes.push_back(((ComposeEngine::pitchForDegree(key, degree, 4) % 12) + 12) % 12);

    return classes;
}

juce::String chordSymbolAt(const std::vector<ChordController::ChordInfo>& chords, double beat)
{
    for (const auto& chord : chords)
        if (beat + 1.0e-6 >= chord.startBeat && beat < chord.startBeat + chord.lengthBeats - 1.0e-6)
            return chord.name;

    return {};
}

std::vector<int> chordToneClasses(const juce::String& symbol)
{
    std::vector<int> classes;
    const auto chord = ComposeEngine::parseChordSymbol(symbol);

    if (! chord.has_value())
        return classes;

    for (const int interval : chord->intervals)
        classes.push_back(((chord->rootPc + interval) % 12 + 12) % 12);

    return classes;
}

LintFinding makeFinding(const char* severity,
                        const char* ruleId,
                        double beat,
                        const NoteEntry& note,
                        const juce::String& message)
{
    LintFinding finding;
    finding.severity = severity;
    finding.ruleId = ruleId;
    finding.beat = beat;
    finding.trackId = note.trackId;
    finding.trackName = note.trackName;
    finding.clipId = note.clipId;
    finding.message = message;
    return finding;
}

juce::String trackRole(const juce::String& name, bool hasMidi, bool hasAudio)
{
    const auto lower = name.toLowerCase();

    if (isDrumName(lower))
        return "drums";
    if (lower.contains("bass"))
        return "bass";
    if (lower.contains("key") || lower.contains("piano") || lower.contains("organ"))
        return "keys";
    if (lower.contains("gtr") || lower.contains("guitar"))
        return "guitar";
    if (lower.contains("vox") || lower.contains("vocal") || lower.contains("voice"))
        return "vocal";
    if (lower.contains("pad") || lower.contains("string") || lower.contains("synth"))
        return "synth";

    if (hasMidi && ! hasAudio)
        return "midi";
    if (hasAudio && ! hasMidi)
        return "audio";

    return "track";
}

int barOfBeat(const te::Edit& edit, double beat)
{
    const auto bars = edit.tempoSequence.toBarsAndBeats(
        edit.tempoSequence.toTime(te::BeatPosition::fromBeats(juce::jmax(0.0, beat))));
    return bars.bars + 1;
}

} // namespace

juce::var LintFinding::toVar() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty("severity", severity);
    object->setProperty("ruleId", ruleId);
    object->setProperty("bar", bar);
    object->setProperty("beat", beat);
    object->setProperty("trackId", trackId);
    object->setProperty("trackName", trackName);
    object->setProperty("clipId", clipId);
    object->setProperty("message", message);
    return juce::var(object);
}

juce::var LintReport::toVar() const
{
    juce::Array<juce::var> array;

    for (const auto& finding : findings)
        array.add(finding.toVar());

    auto* object = new juce::DynamicObject();
    object->setProperty("pass", passes());
    object->setProperty("errors", errors);
    object->setProperty("warnings", warnings);
    object->setProperty("infos", infos);
    object->setProperty("findings", juce::var(array));
    return juce::var(object);
}

juce::String barBeatLabel(const te::Edit& edit, double beat)
{
    const auto bars = edit.tempoSequence.toBarsAndBeats(
        edit.tempoSequence.toTime(te::BeatPosition::fromBeats(juce::jmax(0.0, beat))));
    const int beatNumber = bars.getWholeBeats() + 1;
    const double fraction = bars.getFractionalBeats().inBeats();

    if (fraction <= 1.0e-6)
        return juce::String(bars.bars + 1) + "." + juce::String(beatNumber);

    return juce::String(bars.bars + 1) + "." + juce::String(beatNumber) + "+"
           + juce::String(fraction, 2);
}

double beatForBar(const te::Edit& edit, int bar)
{
    if (bar <= 1)
        return 0.0;

    double beat = 0.0;
    int currentBar = 1;

    for (int guard = 0; guard < 512; ++guard) {
        const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(beat));
        const int numerator = juce::jmax(1, static_cast<int>(signature.numerator.get()));
        const int denominator = juce::jmax(1, static_cast<int>(signature.denominator.get()));
        const double barBeats = static_cast<double>(numerator) * 4.0 / static_cast<double>(denominator);

        double nextSignatureBeat = -1.0;

        for (auto* setting : edit.tempoSequence.getTimeSigs()) {
            if (setting == nullptr)
                continue;

            const double start = setting->startBeatNumber.get().inBeats();

            if (start > beat + 1.0e-9 && (nextSignatureBeat < 0.0 || start < nextSignatureBeat))
                nextSignatureBeat = start;
        }

        const int barsNeeded = bar - currentBar;
        const double target = beat + static_cast<double>(barsNeeded) * barBeats;

        if (nextSignatureBeat < 0.0 || target < nextSignatureBeat - 1.0e-9)
            return target;

        const int barsInSection = static_cast<int>(std::floor((nextSignatureBeat - beat) / barBeats
                                                              + 1.0e-9));
        currentBar += juce::jmax(1, barsInSection);
        beat = nextSignatureBeat;
    }

    return 0.0;
}

//==============================================================================
LintReport lintScore(const te::Edit& edit, const LintOptions& options)
{
    LintReport report;

    const double startBeat = std::max(0.0, options.startBeat);
    double endBeat = options.endBeat;

    if (endBeat <= startBeat) {
        endBeat = 0.0;

        for (auto* track : te::getAudioTracks(const_cast<te::Edit&>(edit)))
            if (track != nullptr)
                for (auto* clip : track->getClips())
                    if (clip != nullptr)
                        endBeat = std::max(endBeat, edit.tempoSequence.toBeats(
                                                          clip->getPosition().getEnd())
                                                          .inBeats());

        if (endBeat <= startBeat)
            endBeat = startBeat + 64.0;
    }

    const auto notes = collectNotes(edit, options, startBeat, endBeat);
    const auto chords = ChordController::getChords(edit);

    std::optional<ComposeEngine::Key> key;

    if (options.key.has_value())
        key = ComposeEngine::parseKey(*options.key);

    const auto scaleClasses = key.has_value() ? scalePitchClasses(*key) : std::vector<int> {};

    int outOfKeyCount = 0;
    int deadCount = 0;
    int mudCount = 0;
    int crowdCount = 0;

    const int noteLimit = juce::jmin(static_cast<int>(notes.size()), 4000);

    // Per note: dead notes and harmony clashes.
    for (int i = 0; i < noteLimit; ++i) {
        const auto& note = notes[static_cast<std::size_t>(i)];

        if (note.drum)
            continue;

        if (note.velocity <= 0 || note.endBeat - note.startBeat <= 1.0e-4) {
            if (deadCount < 12) {
                report.findings.push_back(makeFinding("warning", "deadNote", note.startBeat, note,
                                                      "Note has no audible length or velocity."));
                ++deadCount;
            }
        }

        if (outOfKeyCount >= 12)
            continue;

        const int pitchClass = ((note.pitch % 12) + 12) % 12;
        std::vector<int> allowed = scaleClasses;

        if (allowed.empty()) {
            const auto symbol = chordSymbolAt(chords, note.startBeat);
            allowed = chordToneClasses(symbol);
        }

        if (allowed.empty())
            continue;

        if (std::find(allowed.begin(), allowed.end(), pitchClass) == allowed.end()) {
            const auto label = barBeatLabel(edit, note.startBeat);
            report.findings.push_back(makeFinding("warning", "outOfKey", note.startBeat, note,
                                                  "Note " + noteName(note.pitch) + " at bar " + label
                                                      + " is outside the scale or chord tones."));
            ++outOfKeyCount;
        }
    }

    // Close low intervals below MIDI 52 (about 165 Hz) read as mud.
    for (int i = 0; i < noteLimit && mudCount < 12; ++i) {
        const auto& lower = notes[static_cast<std::size_t>(i)];

        if (lower.drum || lower.pitch >= 52)
            continue;

        for (int j = i + 1; j < noteLimit; ++j) {
            const auto& other = notes[static_cast<std::size_t>(j)];

            if (other.drum || other.pitch >= 52)
                continue;

            if (other.startBeat >= lower.endBeat - 1.0e-6)
                break;

            const int interval = std::abs(other.pitch - lower.pitch);

            if (interval != 1 && interval != 2 && interval != 6)
                continue;

            const auto label = barBeatLabel(edit, other.startBeat);
            report.findings.push_back(makeFinding(
                "warning", "lowRegisterMud", other.startBeat, other,
                "Low interval of " + juce::String(interval) + " semitones with "
                    + noteName(lower.pitch) + " at bar " + label + " crowds the low end."));
            ++mudCount;
            break;
        }
    }

    // Two melodic tracks sharing one octave for sustained notes.
    {
        std::set<juce::String> reported;

        for (int i = 0; i < noteLimit && crowdCount < 8; ++i) {
            const auto& first = notes[static_cast<std::size_t>(i)];

            if (first.drum)
                continue;

            for (int j = i + 1; j < noteLimit; ++j) {
                const auto& second = notes[static_cast<std::size_t>(j)];

                if (second.drum || second.trackId == first.trackId)
                    continue;

                if (second.startBeat >= first.endBeat - 1.0e-6)
                    break;

                if (first.pitch / 12 != second.pitch / 12)
                    continue;

                if (std::abs(first.pitch - second.pitch) > 2)
                    continue;

                const auto pairKey = first.trackId + "|" + second.trackId + "|"
                                     + juce::String(barOfBeat(edit, second.startBeat));

                if (reported.count(pairKey) > 0)
                    continue;

                reported.insert(pairKey);
                const auto label = barBeatLabel(edit, second.startBeat);
                report.findings.push_back(makeFinding(
                    "info", "registerCrowding", second.startBeat, second,
                    first.trackName + " and " + second.trackName
                        + " overlap in one register at bar " + label + "."));
                ++crowdCount;
                break;
            }
        }
    }

    // Robotic identical velocity streaks inside one clip.
    {
        std::map<juce::String, std::vector<const NoteEntry*>> byClip;

        for (int i = 0; i < noteLimit; ++i)
            byClip[notes[static_cast<std::size_t>(i)].clipId].push_back(&notes[static_cast<std::size_t>(i)]);

        for (const auto& entry : byClip) {
            const auto& list = entry.second;
            int run = 1;

            for (std::size_t i = 1; i < list.size(); ++i) {
                if (list[i]->velocity == list[i - 1]->velocity)
                    ++run;
                else
                    run = 1;

                if (run == 16) {
                    report.findings.push_back(makeFinding(
                        "warning", "velocityStreak", list[i]->startBeat, *list[i],
                        "Sixteen or more notes share one velocity; the phrase reads as robotic."));
                    break;
                }
            }
        }
    }

    // Armed tracks with nothing to record into.
    for (auto* track : te::getAudioTracks(const_cast<te::Edit&>(edit))) {
        if (track == nullptr || ! trackSelected(options, track->itemID.toString()))
            continue;

        const bool armed = static_cast<bool>(track->state.getProperty(kTrackArmedProperty, false));

        if (! armed || ! track->getClips().isEmpty())
            continue;

        LintFinding finding;
        finding.severity = "warning";
        finding.ruleId = "emptyArmedTrack";
        finding.trackId = track->itemID.toString();
        finding.trackName = track->getName();
        finding.message = "Track is armed but has no clips.";
        report.findings.push_back(finding);
    }

    for (auto& finding : report.findings) {
        const auto bars = edit.tempoSequence.toBarsAndBeats(
            edit.tempoSequence.toTime(te::BeatPosition::fromBeats(juce::jmax(0.0, finding.beat))));
        finding.bar = static_cast<double>(bars.bars + 1);
        finding.beat = static_cast<double>(bars.getWholeBeats() + 1);

        if (finding.severity == "error")
            ++report.errors;
        else if (finding.severity == "warning")
            ++report.warnings;
        else
            ++report.infos;
    }

    std::sort(report.findings.begin(), report.findings.end(),
              [](const LintFinding& a, const LintFinding& b) {
                  if (a.bar != b.bar)
                      return a.bar < b.bar;
                  return a.beat < b.beat;
              });

    return report;
}

//==============================================================================
TextSheet arrangementSheet(const te::Edit& edit, const SheetOptions& optionsIn)
{
    TextSheet sheet;
    SheetOptions options = optionsIn;
    auto& mutableEdit = const_cast<te::Edit&>(edit);

    double songEndBeat = 0.0;

    for (auto* track : te::getAudioTracks(mutableEdit))
        if (track != nullptr)
            for (auto* clip : track->getClips())
                if (clip != nullptr)
                    songEndBeat = std::max(songEndBeat, edit.tempoSequence.toBeats(
                                                            clip->getPosition().getEnd())
                                                            .inBeats());

    if (songEndBeat <= 0.0)
        songEndBeat = 16.0;

    const int lastBar = juce::jmax(1, barOfBeat(edit, songEndBeat - 1.0e-6));

    if (options.startBar < 1)
        options.startBar = 1;
    if (options.endBar <= 0 || options.endBar > lastBar)
        options.endBar = lastBar;
    if (options.endBar < options.startBar)
        options.endBar = options.startBar;

    const double rangeStart = beatForBar(edit, options.startBar);
    const double rangeEnd = beatForBar(edit, options.endBar + 1);

    const auto& tempo = edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(rangeStart));
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(rangeStart));
    const double bpm = tempo.getBpm();
    const int numerator = static_cast<int>(signature.numerator.get());
    const int denominator = static_cast<int>(signature.denominator.get());

    // Sections come from markers; a project without markers is one song section.
    juce::Array<juce::var> sectionArray;
    juce::StringArray sectionLabels;

    for (const auto& marker : MarkerController::getMarkers(edit)) {
        if (marker.startBeat + 1.0e-6 < rangeStart || marker.startBeat >= rangeEnd)
            continue;

        auto* object = new juce::DynamicObject();
        object->setProperty("name", marker.name.isNotEmpty() ? marker.name : juce::String("Marker"));
        object->setProperty("startBar", barOfBeat(edit, marker.startBeat));
        object->setProperty("startBeat", marker.startBeat);
        sectionArray.add(juce::var(object));
        sectionLabels.add((marker.name.isNotEmpty() ? marker.name : juce::String("Marker"))
                          + "@" + juce::String(barOfBeat(edit, marker.startBeat)));
    }

    if (sectionArray.isEmpty()) {
        auto* object = new juce::DynamicObject();
        object->setProperty("name", "Song");
        object->setProperty("startBar", options.startBar);
        object->setProperty("startBeat", rangeStart);
        sectionArray.add(juce::var(object));
        sectionLabels.add("Song@" + juce::String(options.startBar));
    }

    juce::Array<juce::var> trackArray;
    juce::StringArray trackLines;

    for (auto* track : te::getAudioTracks(mutableEdit)) {
        if (track == nullptr || track->getClips().isEmpty())
            continue;

        if (! options.trackIds.isEmpty() && ! options.trackIds.contains(track->itemID.toString()))
            continue;

        bool hasMidi = false;
        bool hasAudio = false;
        int clipCount = 0;
        double firstBeat = 0.0;
        double lastBeat = 0.0;

        for (auto* clip : track->getClips()) {
            if (clip == nullptr)
                continue;

            const double start = edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
            const double end = edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();

            if (end < rangeStart || start > rangeEnd)
                continue;

            if (dynamic_cast<te::MidiClip*>(clip) != nullptr)
                hasMidi = true;
            else
                hasAudio = true;

            if (clipCount == 0) {
                firstBeat = start;
                lastBeat = end;
            } else {
                firstBeat = std::min(firstBeat, start);
                lastBeat = std::max(lastBeat, end);
            }

            ++clipCount;
        }

        if (clipCount == 0)
            continue;

        const auto role = trackRole(track->getName(), hasMidi, hasAudio);
        const int firstBar = barOfBeat(edit, firstBeat);
        const int lastBarOfTrack = juce::jmax(firstBar, barOfBeat(edit, lastBeat - 1.0e-6));

        auto* object = new juce::DynamicObject();
        object->setProperty("id", track->itemID.toString());
        object->setProperty("name", track->getName());
        object->setProperty("role", role);
        object->setProperty("kind", hasMidi && ! hasAudio ? "midi" : "audio");
        object->setProperty("startBar", firstBar);
        object->setProperty("endBar", lastBarOfTrack);
        object->setProperty("clipCount", clipCount);
        trackArray.add(juce::var(object));

        trackLines.add("- " + track->getName() + " (" + role + (hasMidi && ! hasAudio ? ", midi" : ", audio")
                        + ") bars " + juce::String(firstBar) + "-" + juce::String(lastBarOfTrack) + ", "
                        + juce::String(clipCount) + " clips");
    }

    auto* json = new juce::DynamicObject();
    json->setProperty("startBar", options.startBar);
    json->setProperty("endBar", options.endBar);
    json->setProperty("tempo", bpm);
    json->setProperty("signature", juce::String(numerator) + "/" + juce::String(denominator));
    json->setProperty("sections", juce::var(sectionArray));
    json->setProperty("tracks", juce::var(trackArray));
    sheet.json = juce::var(json);

    juce::String markdown;
    markdown << "# Arrangement bars " << options.startBar << "-" << options.endBar << "\n";
    markdown << "Tempo " << juce::String(bpm, 2) << " BPM, " << numerator << "/" << denominator
             << ". Sections: " << sectionLabels.joinIntoString(", ") << "\n";

    if (trackLines.isEmpty())
        markdown << "No tracks with clips in this range.\n";
    else
        markdown << trackLines.joinIntoString("\n") << "\n";

    sheet.markdown = markdown;
    sheet.ok = true;
    return sheet;
}

TextSheet scoreSheet(const te::Edit& edit, const SheetOptions& optionsIn)
{
    TextSheet sheet;
    SheetOptions options = optionsIn;
    auto& mutableEdit = const_cast<te::Edit&>(edit);

    double songEndBeat = 0.0;
    std::map<juce::String, juce::String> roleByTrack;

    for (auto* track : te::getAudioTracks(mutableEdit)) {
        if (track == nullptr)
            continue;

        bool hasMidi = false;
        bool hasAudio = false;

        for (auto* clip : track->getClips()) {
            if (clip == nullptr)
                continue;

            if (dynamic_cast<te::MidiClip*>(clip) != nullptr)
                hasMidi = true;
            else
                hasAudio = true;

            songEndBeat = std::max(songEndBeat,
                                   edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats());
        }

        roleByTrack[track->itemID.toString()] = trackRole(track->getName(), hasMidi, hasAudio);
    }

    if (songEndBeat <= 0.0)
        songEndBeat = 16.0;

    const int lastBar = juce::jmax(1, barOfBeat(edit, songEndBeat - 1.0e-6));

    if (options.startBar < 1)
        options.startBar = 1;
    if (options.endBar <= 0 || options.endBar > lastBar)
        options.endBar = lastBar;
    if (options.endBar < options.startBar)
        options.endBar = options.startBar;

    const double rangeStart = beatForBar(edit, options.startBar);
    const double rangeEnd = beatForBar(edit, options.endBar + 1);
    const auto& tempo = edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(rangeStart));
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(rangeStart));

    LintOptions noteOptions;
    noteOptions.startBeat = rangeStart;
    noteOptions.endBeat = rangeEnd;
    noteOptions.trackIds = options.trackIds;
    const auto notes = collectNotes(edit, noteOptions, rangeStart, rangeEnd);
    const auto chords = ChordController::getChords(edit);

    juce::Array<juce::var> barArray;
    juce::StringArray lines;
    lines.add("# Score bars " + juce::String(options.startBar) + "-" + juce::String(options.endBar)
              + " | " + juce::String(tempo.getBpm(), 2) + " BPM | "
              + juce::String(static_cast<int>(signature.numerator.get())) + "/"
              + juce::String(static_cast<int>(signature.denominator.get())));

    for (int bar = options.startBar; bar <= options.endBar; ++bar) {
        const double barStart = beatForBar(edit, bar);
        const double barEnd = beatForBar(edit, bar + 1);
        const double barLength = std::max(1.0, barEnd - barStart);
        const double step = barLength / 16.0;

        juce::StringArray chordNames;

        for (const auto& chord : chords)
            if (chord.startBeat < barEnd - 1.0e-6
                && chord.startBeat + chord.lengthBeats > barStart + 1.0e-6)
                chordNames.addIfNotAlreadyThere(chord.name);

        int bassPitch = 0;
        bool haveBass = false;

        // Prefer a track whose role is bass, then fall back to the lowest sounding note.
        for (int pass = 0; pass < 2 && ! haveBass; ++pass) {
            for (const auto& note : notes) {
                if (note.startBeat < barStart || note.startBeat >= barEnd)
                    continue;

                const auto role = roleByTrack[note.trackId];

                if (role == "drums")
                    continue;

                if (pass == 0 && role != "bass")
                    continue;

                if (! haveBass || note.pitch < bassPitch) {
                    bassPitch = note.pitch;
                    haveBass = true;
                }
            }
        }

        // Melody contour: highest note at each 8th of the bar.
        juce::StringArray melody;
        const int melodySlots = 4;

        for (int slot = 0; slot < melodySlots; ++slot) {
            const double slotStart = barStart + static_cast<double>(slot) * barLength
                                                  / static_cast<double>(melodySlots);
            const double slotEnd = slotStart + barLength / static_cast<double>(melodySlots);
            int highest = -1;

            for (const auto& note : notes) {
                if (roleByTrack[note.trackId] == "drums")
                    continue;
                if (note.startBeat < slotStart || note.startBeat >= slotEnd)
                    continue;
                highest = std::max(highest, note.pitch);
            }

            if (highest >= 0)
                melody.addIfNotAlreadyThere(noteName(highest));
        }

        // Drum summary in 16 steps per bar.
        std::map<juce::String, juce::String> drumLines;
        const std::vector<std::pair<juce::String, std::vector<int>>> kit {
            { "kick", { 35, 36 } },
            { "snare", { 38, 40 } },
            { "hat", { 42, 44, 46 } }
        };

        for (const auto& piece : kit) {
            juce::String grid;

            for (int slot = 0; slot < 16; ++slot) {
                const double slotStart = barStart + static_cast<double>(slot) * step;
                const double slotEnd = slotStart + step;
                bool hit = false;

                for (const auto& note : notes) {
                    if (roleByTrack[note.trackId] != "drums")
                        continue;
                    if (note.startBeat < slotStart || note.startBeat >= slotEnd)
                        continue;

                    if (std::find(piece.second.begin(), piece.second.end(), note.pitch)
                        != piece.second.end())
                        hit = true;
                }

                grid << (hit ? "x" : ".");
            }

            drumLines[piece.first] = grid;
        }

        auto* barObject = new juce::DynamicObject();
        barObject->setProperty("bar", bar);
        juce::Array<juce::var> chordValues;
        for (const auto& name : chordNames)
            chordValues.add(name);
        barObject->setProperty("chords", juce::var(chordValues));
        barObject->setProperty("bassRoot", haveBass ? noteName(bassPitch) : juce::String());
        juce::Array<juce::var> melodyValues;
        for (const auto& name : melody)
            melodyValues.add(name);
        barObject->setProperty("melody", juce::var(melodyValues));
        auto* drumsObject = new juce::DynamicObject();
        bool anyDrum = false;
        for (const auto& piece : drumLines) {
            drumsObject->setProperty(piece.first, piece.second);
            anyDrum = anyDrum || piece.second.contains("x");
        }
        barObject->setProperty("drums", juce::var(drumsObject));
        barArray.add(juce::var(barObject));

        juce::String line;
        line << "Bar " << bar << " | " << (chordNames.isEmpty() ? "-" : chordNames.joinIntoString(" "))
             << " | bass " << (haveBass ? noteName(bassPitch) : "-") << " | mel "
             << (melody.isEmpty() ? "-" : melody.joinIntoString(" "));

        if (anyDrum) {
            for (const auto& piece : drumLines)
                line << " | " << piece.first << " " << piece.second;
        }

        lines.add(line);
    }

    auto* json = new juce::DynamicObject();
    json->setProperty("startBar", options.startBar);
    json->setProperty("endBar", options.endBar);
    json->setProperty("tempo", tempo.getBpm());
    json->setProperty("signature", juce::String(static_cast<int>(signature.numerator.get())) + "/"
                                       + juce::String(static_cast<int>(signature.denominator.get())));
    json->setProperty("bars", juce::var(barArray));
    sheet.json = juce::var(json);
    sheet.markdown = lines.joinIntoString("\n") + "\n";
    sheet.ok = true;
    return sheet;
}

} // namespace kantus
