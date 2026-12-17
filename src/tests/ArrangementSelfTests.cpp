#include "tests/ArrangementSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

bool writeTestSineWav(const juce::File& file, float freqHz, double durationSec = 2.0)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate * durationSec);
    juce::AudioBuffer<float> buf(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.25f * static_cast<float>(std::sin(
            twoPi * static_cast<double>(freqHz) * static_cast<double>(i) / kSampleRate));
        buf.setSample(0, i, sample);
        buf.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions()
                                   .withSampleRate(kSampleRate)
                                   .withNumChannels(2)
                                   .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, writerOptions);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buf, 0, numSamples);
}

ProjectController::TakeInfo midiTake(const juce::String& name, int pitch, double startBeat, double lengthBeats)
{
    te::MidiList list;
    list.addNote(pitch, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
    ProjectController::TakeInfo info;
    info.name = name;
    info.midiSequence = list.state.createCopy();
    info.midiNoteCount = 1;
    info.startBeat = startBeat;
    info.lengthBeats = lengthBeats;
    return info;
}

double beatOf(const te::Edit& edit, te::TimePosition time)
{
    return edit.tempoSequence.toBeats(time).inBeats();
}

juce::String formatBeat(double beat)
{
    return juce::String::formatted("%.4f", beat);
}

juce::String canonicalText(const te::Edit& edit, const ProjectController& pc)
{
    juce::String out;

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr)
            continue;

        out << "TRACK " << track->getName() << "\n";

        if (auto* clipTrack = dynamic_cast<te::ClipTrack*>(track)) {
            struct ClipLine {
                double startBeat = 0.0;
                double endBeat = 0.0;
                juce::String name;
            };
            std::vector<ClipLine> clips;
            for (auto* clip : clipTrack->getClips()) {
                if (clip == nullptr)
                    continue;
                clips.push_back({ beatOf(edit, clip->getPosition().getStart()),
                                  beatOf(edit, clip->getPosition().getEnd()),
                                  clip->getName() });
            }
            std::sort(clips.begin(), clips.end(), [](const ClipLine& a, const ClipLine& b) {
                if (std::abs(a.startBeat - b.startBeat) > 1.0e-4)
                    return a.startBeat < b.startBeat;
                if (std::abs(a.endBeat - b.endBeat) > 1.0e-4)
                    return a.endBeat < b.endBeat;
                return a.name < b.name;
            });
            for (const auto& clip : clips)
                out << "  CLIP " << formatBeat(clip.startBeat) << " " << formatBeat(clip.endBeat)
                    << " " << clip.name << "\n";
        }

        if (auto* audio = dynamic_cast<const te::AudioTrack*>(track)) {
            auto folders = pc.getTakeFolders(*audio);
            std::sort(folders.begin(), folders.end(), [](const auto& a, const auto& b) {
                return a.id < b.id;
            });
            for (const auto& folder : folders) {
                out << "  FOLDER " << folder.id << " " << formatBeat(folder.startBeat) << " "
                    << formatBeat(folder.endBeat) << "\n";
                for (std::size_t i = 0; i < folder.takes.size(); ++i) {
                    const auto& take = folder.takes[i];
                    out << "    TAKE " << static_cast<int>(i) << " " << take.name << " "
                        << formatBeat(take.startBeat) << " " << formatBeat(take.lengthBeats) << "\n";
                }
                for (const auto& segment : folder.compSegments)
                    out << "    SEG " << segment.takeIndex << " " << formatBeat(segment.startBeat)
                        << " " << formatBeat(segment.endBeat) << "\n";
            }
        }
    }

    for (const auto& section : ArrangementController::getSections(edit))
        out << "MARKER " << section.markerId << " " << section.name << " "
            << formatBeat(section.startBeat) << " " << formatBeat(section.endBeat) << "\n";

    auto chords = ChordController::getChords(edit);
    std::sort(chords.begin(), chords.end(), [](const auto& a, const auto& b) {
        if (std::abs(a.startBeat - b.startBeat) > 1.0e-4)
            return a.startBeat < b.startBeat;
        if (a.name != b.name)
            return a.name < b.name;
        return a.lengthBeats < b.lengthBeats;
    });
    for (const auto& chord : chords)
        out << "CHORD " << chord.name << " " << formatBeat(chord.startBeat) << " "
            << formatBeat(chord.lengthBeats) << "\n";

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr || !komites::KomitesController::isPlayerTrack(*track))
            continue;

        const auto tree = track->state.getChildWithName(komites::KomitesController::kStateNode);
        if (!tree.isValid())
            continue;

        const auto state = komites::KomitesController::PlayerState::fromValueTree(tree);
        struct StyleLine {
            int markerId = 0;
            juce::String text;
            juce::String tokens;
            bool tacet = false;
        };
        std::vector<StyleLine> styles;
        for (const auto& section : state.sections) {
            juce::String tokens;
            for (int token : section.styleTokens)
                tokens << token << ",";
            styles.push_back({ section.markerId, section.styleText, tokens, section.tacet });
        }
        std::sort(styles.begin(), styles.end(), [](const StyleLine& a, const StyleLine& b) {
            return a.markerId < b.markerId;
        });
        for (const auto& style : styles)
            out << "STYLE " << track->getName() << " " << style.markerId << " " << style.text
                << " " << style.tokens << " " << (style.tacet ? 1 : 0) << "\n";
    }

    return out;
}

bool hasClip(te::AudioTrack& track, const juce::String& name, double startBeat, double endBeat)
{
    if (track.getClips().isEmpty())
        return false;

    auto& edit = track.edit;
    for (auto* clip : track.getClips()) {
        if (clip == nullptr || clip->getName() != name)
            continue;
        const double s = beatOf(edit, clip->getPosition().getStart());
        const double e = beatOf(edit, clip->getPosition().getEnd());
        if (std::abs(s - startBeat) <= 1.0e-3 && std::abs(e - endBeat) <= 1.0e-3)
            return true;
    }
    return false;
}

bool hasStyle(const te::Edit& edit, te::AudioTrack& player, int markerId,
              const juce::String& text, int tokenCount)
{
    juce::ignoreUnused(edit);
    const auto tree = player.state.getChildWithName(komites::KomitesController::kStateNode);
    if (!tree.isValid())
        return false;
    const auto state = komites::KomitesController::PlayerState::fromValueTree(tree);
    for (const auto& section : state.sections) {
        if (section.markerId == markerId)
            return section.styleText == text && section.styleTokens.size() == tokenCount;
    }
    return false;
}

bool hasChord(const te::Edit& edit, const juce::String& name, double startBeat)
{
    for (const auto& chord : ChordController::getChords(edit)) {
        if (chord.name == name && std::abs(chord.startBeat - startBeat) <= 1.0e-3)
            return true;
    }
    return false;
}

class ArrangementFixture {
public:
    explicit ArrangementFixture(te::Engine& engine, bool crossingFolder = false)
        : editOwner(te::Edit::createSingleTrackEdit(engine)),
          pc(engine, *editOwner)
    {
        auto& edit = *editOwner;
        TempoMapController map(edit);
        map.setTempoAtIndex(0, 120.0);
        map.setSignatureAtIndex(0, 4, 4);

        midiTrack = pc.addMidiTrack("Keys");
        audioTrack = pc.addAudioTrack("Vocal");
        playerTrack = pc.addMidiTrack("Player");
        takesTrack = pc.addMidiTrack("Takes");

        tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getChildFile("KantusArrangement_" + juce::String(juce::Time::currentTimeMillis())
                                    + "_" + juce::String(juce::Random::getSystemRandom().nextInt(1000000)));
        tempDir.createDirectory();
        wavFile = tempDir.getChildFile("tone.wav");
        writeTestSineWav(wavFile, 220.0f, 2.0);

        auto at = [&edit](double beat) {
            return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
        };

        introId = MarkerController::add(edit, "Intro", 0.0, 16.0).markerId;
        verseId = MarkerController::add(edit, "Verse", 16.0, 32.0).markerId;
        chorusId = MarkerController::add(edit, "Chorus", 48.0, 32.0).markerId;

        if (midiTrack != nullptr) {
            if (auto clip = midiTrack->insertMIDIClip("Crossing MIDI", { at(40.0), at(56.0) }, nullptr)) {
                clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                            te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
            }
        }

        if (audioTrack != nullptr) {
            audioTrack->insertWaveClip("Chorus Audio", wavFile,
                                       te::ClipPosition{ { at(52.0), at(56.0) }, {} }, false);
        }

        ChordController::addChord(edit, "C", 0.0, 4.0, false);
        ChordController::addChord(edit, "G", 16.0, 4.0, false);
        ChordController::addChord(edit, "F", 48.0, 4.0, false);

        const double folderStart = crossingFolder ? 40.0 : 24.0;
        const double folderLength = crossingFolder ? 16.0 : 8.0;
        if (takesTrack != nullptr) {
            for (int i = 0; i < 2; ++i) {
                const auto info = midiTake("Take " + juce::String(i + 1), 60 + 2 * i,
                                           folderStart, folderLength);
                takeFolderId = pc.addTakeToRegionFolder(*takesTrack, takeFolderId, info,
                                                        ProjectController::TakeFolderKind::midi);
            }
        }

        if (playerTrack != nullptr) {
            playerTrack->state.setProperty(komites::KomitesController::kPlayerProp, 1, nullptr);
            komites::KomitesController::PlayerState state;
            state.presetId = "test";
            state.role = "bass";
            komites::KomitesController::SectionStyle style;
            style.markerId = chorusId;
            style.styleText = "wide chorus";
            for (int i = 1; i <= 12; ++i)
                style.styleTokens.add(i);
            style.tacet = false;
            state.sections.add(style);
            playerTrack->state.addChild(state.toValueTree(), -1, nullptr);
        }

        edit.getUndoManager().clearUndoHistory();
    }

    ~ArrangementFixture()
    {
        tempDir.deleteRecursively();
    }

    te::Edit& edit() { return *editOwner; }
    ProjectController& project() { return pc; }

    std::unique_ptr<te::Edit> editOwner;
    ProjectController pc;
    juce::File tempDir;
    juce::File wavFile;
    int introId = 0;
    int verseId = 0;
    int chorusId = 0;
    te::AudioTrack* midiTrack = nullptr;
    te::AudioTrack* audioTrack = nullptr;
    te::AudioTrack* playerTrack = nullptr;
    te::AudioTrack* takesTrack = nullptr;
    juce::String takeFolderId;
};

void testMoveChorusBeforeVerse(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto result = ArrangementController::moveSection(edit, pc, fixture.chorusId, fixture.verseId);
    const auto sections = ArrangementController::getSections(edit);

    bool sectionsOk = sections.size() == 3;
    if (sectionsOk) {
        sectionsOk = sections[0].markerId == fixture.introId && sections[0].name == "Intro"
                     && std::abs(sections[0].startBeat - 0.0) <= 1.0e-4
                     && std::abs(sections[0].endBeat - 16.0) <= 1.0e-4
                     && sections[1].markerId == fixture.chorusId && sections[1].name == "Chorus"
                     && std::abs(sections[1].startBeat - 16.0) <= 1.0e-4
                     && std::abs(sections[1].endBeat - 48.0) <= 1.0e-4
                     && sections[2].markerId == fixture.verseId && sections[2].name == "Verse"
                     && std::abs(sections[2].startBeat - 48.0) <= 1.0e-4
                     && std::abs(sections[2].endBeat - 80.0) <= 1.0e-4;
    }

    bool clipsOk = fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
                   && hasClip(*fixture.midiTrack, "Crossing MIDI", 16.0, 24.0)
                   && hasClip(*fixture.midiTrack, "Crossing MIDI", 72.0, 80.0)
                   && hasClip(*fixture.audioTrack, "Chorus Audio", 20.0, 24.0);

    bool chordsOk = hasChord(edit, "C", 0.0) && hasChord(edit, "F", 16.0) && hasChord(edit, "G", 48.0);

    const auto folder = fixture.takesTrack != nullptr
                            ? pc.getTakeFolder(*fixture.takesTrack, fixture.takeFolderId)
                            : std::nullopt;
    bool folderOk = folder.has_value()
                    && std::abs(folder->startBeat - 56.0) <= 1.0e-3
                    && std::abs(folder->endBeat - 64.0) <= 1.0e-3
                    && folder->compSegments.size() == 1
                    && std::abs(folder->compSegments[0].startBeat - 56.0) <= 1.0e-3
                    && std::abs(folder->compSegments[0].endBeat - 64.0) <= 1.0e-3;

    bool styleOk = fixture.playerTrack != nullptr
                   && hasStyle(edit, *fixture.playerTrack, fixture.chorusId, "wide chorus", 12);

    const bool ok = result.ok && result.markerId == fixture.chorusId
                    && !result.cleared && !result.removed
                    && sectionsOk && clipsOk && chordsOk && folderOk && styleOk;
    check("A1-1 move Chorus before Verse carries its clips, chord, take folder and style", ok);
}

void testCopyChorusToEnd(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto result = ArrangementController::copySection(edit, pc, fixture.chorusId, 0);
    const auto sections = ArrangementController::getSections(edit);
    const int newMarkerId = result.markerId;

    bool sectionsOk = result.ok && sections.size() == 4 && newMarkerId != 0
                      && newMarkerId != fixture.introId
                      && newMarkerId != fixture.verseId
                      && newMarkerId != fixture.chorusId;
    if (sectionsOk) {
        sectionsOk = sections[0].markerId == fixture.introId
                     && std::abs(sections[0].startBeat - 0.0) <= 1.0e-4
                     && std::abs(sections[0].endBeat - 16.0) <= 1.0e-4
                     && sections[1].markerId == fixture.verseId
                     && std::abs(sections[1].startBeat - 16.0) <= 1.0e-4
                     && std::abs(sections[1].endBeat - 48.0) <= 1.0e-4
                     && sections[2].markerId == fixture.chorusId
                     && std::abs(sections[2].startBeat - 48.0) <= 1.0e-4
                     && std::abs(sections[2].endBeat - 80.0) <= 1.0e-4
                     && sections[3].markerId == newMarkerId && sections[3].name == "Chorus"
                     && std::abs(sections[3].startBeat - 80.0) <= 1.0e-4
                     && std::abs(sections[3].endBeat - 112.0) <= 1.0e-4;
    }

    const bool clipsOk = fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 48.0)
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 48.0, 56.0)
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 80.0, 88.0)
                         && hasClip(*fixture.audioTrack, "Chorus Audio", 52.0, 56.0)
                         && hasClip(*fixture.audioTrack, "Chorus Audio", 84.0, 88.0);

    const bool chordsOk = hasChord(edit, "C", 0.0) && hasChord(edit, "G", 16.0)
                          && hasChord(edit, "F", 48.0) && hasChord(edit, "F", 80.0);

    const auto folder = fixture.takesTrack != nullptr
                            ? pc.getTakeFolder(*fixture.takesTrack, fixture.takeFolderId)
                            : std::nullopt;
    const bool beforeUnchanged = folder.has_value()
                                 && std::abs(folder->startBeat - 24.0) <= 1.0e-3
                                 && std::abs(folder->endBeat - 32.0) <= 1.0e-3;

    const bool stylesOk = fixture.playerTrack != nullptr
                          && hasStyle(edit, *fixture.playerTrack, fixture.chorusId, "wide chorus", 12)
                          && hasStyle(edit, *fixture.playerTrack, newMarkerId, "wide chorus", 12);

    check("A1-2 copy Chorus to the end copies its marker, style, clips and chord",
          sectionsOk && clipsOk && chordsOk && beforeUnchanged && stylesOk);
}

void testDeleteVerseInTwoPresses(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto cleared = ArrangementController::deleteSection(edit, pc, fixture.verseId);
    const auto sectionsAfterClear = ArrangementController::getSections(edit);
    const bool clearOk = cleared.ok && cleared.cleared && !cleared.removed
                         && cleared.markerId == fixture.verseId
                         && sectionsAfterClear.size() == 3
                         && MarkerController::findMarker(edit, fixture.verseId) != nullptr
                         && fixture.takesTrack != nullptr
                         && pc.getTakeFolders(*fixture.takesTrack).empty()
                         && fixture.midiTrack != nullptr
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 48.0, 56.0)
                         && fixture.audioTrack != nullptr
                         && hasClip(*fixture.audioTrack, "Chorus Audio", 52.0, 56.0)
                         && hasChord(edit, "G", 16.0);

    const auto removed = ArrangementController::deleteSection(edit, pc, fixture.verseId);
    const auto sections = ArrangementController::getSections(edit);
    const bool removeOk = removed.ok && removed.removed && !removed.cleared
                          && removed.markerId == fixture.verseId
                          && MarkerController::findMarker(edit, fixture.verseId) == nullptr
                          && sections.size() == 2;
    bool sectionsOk = removeOk;
    if (sectionsOk) {
        sectionsOk = sections[0].markerId == fixture.introId && sections[0].name == "Intro"
                     && std::abs(sections[0].startBeat - 0.0) <= 1.0e-4
                     && std::abs(sections[0].endBeat - 16.0) <= 1.0e-4
                     && sections[1].markerId == fixture.chorusId && sections[1].name == "Chorus"
                     && std::abs(sections[1].startBeat - 16.0) <= 1.0e-4
                     && std::abs(sections[1].endBeat - 48.0) <= 1.0e-4;
    }

    bool oldIdEmpty = true;
    if (fixture.playerTrack != nullptr)
        oldIdEmpty = !hasStyle(edit, *fixture.playerTrack, fixture.verseId, "", 0);
    for (const auto& chord : ChordController::getChords(edit))
        if (chord.name == "G")
            oldIdEmpty = false;

    const bool clipsOk = fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 16.0, 24.0)
                         && hasClip(*fixture.audioTrack, "Chorus Audio", 20.0, 24.0)
                         && hasChord(edit, "F", 16.0) && !hasChord(edit, "C", 48.0);

    const bool styleOk = fixture.playerTrack != nullptr
                         && hasStyle(edit, *fixture.playerTrack, fixture.chorusId, "wide chorus", 12);

    check("A1-3 delete clears Verse's regions then removes it and closes the gap",
          clearOk && removeOk && sectionsOk && oldIdEmpty && clipsOk && styleOk);
}

void testRefusalsLeaveProjectUnchanged(AudioSession& session, const CheckFn& check)
{
    bool crossingOk = false;
    {
        ArrangementFixture fixture(session.getEngine(), true);
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        const auto before = canonicalText(edit, pc);

        const auto result = ArrangementController::moveSection(edit, pc, fixture.verseId, 0);
        const auto after = canonicalText(edit, pc);

        crossingOk = !result.ok
                     && result.errorCode == "takeFolderCrossesSection"
                     && result.message
                            == "The take folder on Takes crosses a section edge. Flatten it or trim it first."
                     && before == after;
    }

    bool protectedOk = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();

        bool protectedSet = false;
        if (fixture.midiTrack != nullptr) {
            pc.setTrackProtected(*fixture.midiTrack, true);
            protectedSet = pc.isTrackProtected(*fixture.midiTrack);
        }
        const auto before = canonicalText(edit, pc);

        const auto result = ArrangementController::moveSection(edit, pc, fixture.verseId, 0);
        const auto after = canonicalText(edit, pc);

        protectedOk = protectedSet && !result.ok
                      && result.errorCode == "trackProtected"
                      && result.message
                             == "Unprotect Keys first: protected tracks keep their regions."
                      && before == after;
    }

    check("A1-4 crossing take folders and protected tracks refuse edits and change nothing",
          crossingOk && protectedOk);
}

void testCopySectionWithTakeFolder(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();
    const auto before = canonicalText(edit, pc);

    const auto result = ArrangementController::copySection(edit, pc, fixture.verseId, 0);
    const auto sections = ArrangementController::getSections(edit);
    const auto folders = fixture.takesTrack != nullptr
                             ? pc.getTakeFolders(*fixture.takesTrack)
                             : std::vector<ProjectController::TakeFolderInfo>{};

    bool ok = result.ok && result.markerId != 0
              && result.markerId != fixture.introId
              && result.markerId != fixture.verseId
              && result.markerId != fixture.chorusId
              && sections.size() == 4
              && sections[3].markerId == result.markerId && sections[3].name == "Verse"
              && std::abs(sections[3].startBeat - 80.0) <= 1.0e-4
              && std::abs(sections[3].endBeat - 112.0) <= 1.0e-4
              && folders.size() == 2;

    if (ok) {
        const auto* original = &folders[0];
        const auto* copied = &folders[1];
        if (copied->id == fixture.takeFolderId) {
            original = &folders[1];
            copied = &folders[0];
        }
        ok = original->id == fixture.takeFolderId
             && std::abs(original->startBeat - 24.0) <= 1.0e-3
             && std::abs(original->endBeat - 32.0) <= 1.0e-3
             && copied->id != fixture.takeFolderId
             && copied->takes.size() == 2
             && copied->compSegments.size() == 1
             && std::abs(copied->startBeat - 88.0) <= 1.0e-3
             && std::abs(copied->endBeat - 96.0) <= 1.0e-3
             && std::abs(copied->takes[0].startBeat - 88.0) <= 1.0e-3
             && std::abs(copied->compSegments[0].startBeat - 88.0) <= 1.0e-3
             && std::abs(copied->compSegments[0].endBeat - 96.0) <= 1.0e-3
             && fixture.takesTrack != nullptr
             && hasClip(*fixture.takesTrack, "Take 2 (Comp)", 24.0, 32.0)
             && hasClip(*fixture.takesTrack, "Take 2 (Comp)", 88.0, 96.0);
    }

    if (ok) {
        const auto after = canonicalText(edit, pc);
        edit.undo();
        const bool undone = canonicalText(edit, pc) == before;
        edit.redo();
        const bool redone = canonicalText(edit, pc) == after;
        ok = undone && redone;
    }

    check("A1-6 copying a section that holds a take folder clones and shifts the folder", ok);
}

void testUndoAndRedoRestoreCanonicalText(AudioSession& session, const CheckFn& check)
{
    bool moveOk = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        const auto before = canonicalText(edit, pc);

        const auto result = ArrangementController::moveSection(edit, pc, fixture.chorusId, fixture.verseId);
        const auto after = canonicalText(edit, pc);

        edit.undo();
        const bool undone = canonicalText(edit, pc) == before;
        edit.redo();
        const bool redone = canonicalText(edit, pc) == after;
        moveOk = result.ok && undone && redone && before != after;
    }

    bool copyOk = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        const auto before = canonicalText(edit, pc);

        const auto result = ArrangementController::copySection(edit, pc, fixture.chorusId, 0);
        const auto after = canonicalText(edit, pc);

        edit.undo();
        const bool undone = canonicalText(edit, pc) == before;
        edit.redo();
        const bool redone = canonicalText(edit, pc) == after;
        copyOk = result.ok && undone && redone && before != after;
    }

    bool deleteOk = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        const auto before = canonicalText(edit, pc);

        const auto clearResult = ArrangementController::deleteSection(edit, pc, fixture.verseId);
        const auto afterClear = canonicalText(edit, pc);

        edit.undo();
        const bool clearUndone = canonicalText(edit, pc) == before;
        edit.redo();
        const bool clearRedone = canonicalText(edit, pc) == afterClear;

        const auto removeResult = ArrangementController::deleteSection(edit, pc, fixture.verseId);
        const auto afterRemove = canonicalText(edit, pc);

        edit.undo();
        const bool removeUndone = canonicalText(edit, pc) == afterClear;
        edit.redo();
        const bool removeRedone = canonicalText(edit, pc) == afterRemove;

        deleteOk = clearResult.ok && clearResult.cleared
                   && removeResult.ok && removeResult.removed
                   && clearUndone && clearRedone && removeUndone && removeRedone
                   && before != afterClear && afterClear != afterRemove;
    }

    check("A1-5 one undo and redo restore the exact project after move, copy and delete",
          moveOk && copyOk && deleteOk);
}

} // namespace

void runArrangementSelfTests(AudioSession& session, const CheckFn& check)
{
    testMoveChorusBeforeVerse(session, check);
    testCopyChorusToEnd(session, check);
    testDeleteVerseInTwoPresses(session, check);
    testRefusalsLeaveProjectUnchanged(session, check);
    testCopySectionWithTakeFolder(session, check);
    testUndoAndRedoRestoreCanonicalText(session, check);
}

} // namespace kantus::tests
