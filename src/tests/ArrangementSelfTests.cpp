#include "tests/ArrangementSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/FreezeController.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::MouseEvent makeMouseEvent(juce::Component& target,
                                juce::Point<int> pos,
                                juce::Point<int> downPos,
                                juce::ModifierKeys mods = {})
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(), mods,
                            1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now,
                            downPos.toFloat(), now, 1, false);
}

juce::var objectProperty(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

juce::var makeArgsObject(std::initializer_list<std::pair<const char*, juce::var>> properties)
{
    auto* object = new juce::DynamicObject();

    for (const auto& [name, value] : properties)
        object->setProperty(name, value);

    return juce::var(object);
}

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

juce::String canonicalText(te::Edit& edit, const ProjectController& pc)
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

    AutomationController automation(edit);
    auto appendAutomation = [&](const juce::String& owner,
                                const std::vector<AutomationController::ParameterRef>& refs) {
        for (const auto& ref : refs) {
            if (ref.parameter == nullptr || ref.parameter->getCurve().getNumPoints() == 0)
                continue;
            const auto points = automation.getPoints(*ref.parameter);
            for (const auto& point : points) {
                out << "AUTO " << owner << " " << ref.key << " " << formatBeat(point.beat) << " "
                    << juce::String::formatted("%.4f", point.value) << " "
                    << juce::String::formatted("%.4f", point.curve) << "\n";
            }
        }
    };
    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr)
            continue;
        appendAutomation(track->getName(), AutomationController::collectParameters(*track));
    }
    appendAutomation("Master", AutomationController::collectMasterParameters(edit));

    return out;
}

bool undoRedoRestores(te::Edit& edit, const ProjectController& pc,
                      const juce::String& before, const juce::String& after)
{
    edit.undo();
    const bool undone = canonicalText(edit, pc) == before;
    edit.redo();
    const bool redone = canonicalText(edit, pc) == after;
    return undone && redone;
}

te::AutomatableParameter* volumeParameter(te::AudioTrack* track)
{
    if (track == nullptr)
        return nullptr;
    for (const auto& ref : AutomationController::collectParameters(*track))
        if (ref.isVolume && ref.parameter != nullptr)
            return ref.parameter.get();
    return nullptr;
}

bool addVerseVolumePoints(te::Edit& edit, te::AutomatableParameter* parameter)
{
    if (parameter == nullptr)
        return false;
    AutomationController automation(edit);
    const bool first = automation.addPoint(*parameter, 16.0, 0.2f);
    const bool second = automation.addPoint(*parameter, 32.0, 0.5f);
    const bool third = automation.addPoint(*parameter, 48.0, 0.8f);
    return first && second && third;
}

std::vector<float> sampleValues(AutomationController& automation,
                                te::AutomatableParameter& parameter,
                                double startBeat, double lengthBeats, int count = 5)
{
    std::vector<float> values;
    values.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const double fraction = (static_cast<double>(i) + 0.5) / static_cast<double>(count);
        values.push_back(automation.valueAt(parameter, startBeat + fraction * lengthBeats));
    }
    return values;
}

bool valuesClose(const std::vector<float>& a, const std::vector<float>& b, float tolerance = 0.001f)
{
    if (a.size() != b.size())
        return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (std::abs(a[i] - b[i]) > tolerance)
            return false;
    return true;
}

bool hasCompClipForFolder(te::AudioTrack& track, const juce::String& folderId,
                          double startBeat, double endBeat)
{
    for (auto* clip : track.getClips()) {
        if (clip == nullptr)
            continue;
        if (!static_cast<bool>(clip->state.getProperty(juce::Identifier("kantusTakeCompClip"), false)))
            continue;
        if (clip->state.getProperty(juce::Identifier("kantusTakeFolderId")).toString() != folderId)
            continue;
        const double s = beatOf(track.edit, clip->getPosition().getStart());
        const double e = beatOf(track.edit, clip->getPosition().getEnd());
        if (std::abs(s - startBeat) <= 1.0e-3 && std::abs(e - endBeat) <= 1.0e-3)
            return true;
    }
    return false;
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

bool hasClipStartingAt(te::AudioTrack& track, const juce::String& name, double startBeat)
{
    if (track.getClips().isEmpty())
        return false;

    for (auto* clip : track.getClips()) {
        if (clip == nullptr || clip->getName() != name)
            continue;
        if (std::abs(beatOf(track.edit, clip->getPosition().getStart()) - startBeat) <= 1.0e-3)
            return true;
    }
    return false;
}

bool hasTempoPoints(te::Edit& edit,
                    std::initializer_list<std::pair<double, double>> expected)
{
    TempoMapController map(edit);
    const auto points = map.getTempoPoints();
    if (points.size() != expected.size())
        return false;

    std::size_t i = 0;
    for (const auto& [beat, bpm] : expected) {
        if (std::abs(points[i].startBeat - beat) > 1.0e-3)
            return false;
        if (std::abs(points[i].bpm - bpm) > 1.0e-3)
            return false;
        ++i;
    }
    return true;
}

bool hasSignatureAt(te::Edit& edit, double beat, int numerator, int denominator)
{
    TempoMapController map(edit);
    for (const auto& point : map.getSignaturePoints()) {
        if (std::abs(point.startBeat - beat) <= 1.0e-3
            && point.numerator == numerator && point.denominator == denominator)
            return true;
    }
    return false;
}

juce::String tempoMapText(te::Edit& edit)
{
    TempoMapController map(edit);
    juce::String out;
    for (const auto& point : map.getTempoPoints()) {
        out << "TEMPO " << formatBeat(point.startBeat) << " "
            << juce::String::formatted("%.4f", point.bpm) << " "
            << juce::String::formatted("%.4f", point.curve) << "\n";
    }
    for (const auto& point : map.getSignaturePoints()) {
        out << "SIG " << formatBeat(point.startBeat) << " " << point.numerator << "/"
            << point.denominator << "\n";
    }
    return out;
}

bool undoRedoRestoresWithMap(te::Edit& edit,
                             const ProjectController& pc,
                             const juce::String& beforeText,
                             const juce::String& beforeMap,
                             const juce::String& afterText,
                             const juce::String& afterMap)
{
    edit.undo();
    const bool undone = canonicalText(edit, pc) == beforeText && tempoMapText(edit) == beforeMap;
    edit.redo();
    const bool redone = canonicalText(edit, pc) == afterText && tempoMapText(edit) == afterMap;
    return undone && redone;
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
    explicit ArrangementFixture(te::Engine& engine, bool crossingFolder = false,
                                double chorusBpm = 0.0)
        : editOwner(te::Edit::createSingleTrackEdit(engine)),
          pc(engine, *editOwner)
    {
        auto& edit = *editOwner;
        TempoMapController map(edit);
        map.setTempoAtIndex(0, 120.0);
        map.setSignatureAtIndex(0, 4, 4);
        if (chorusBpm > 0.0)
            map.setTempoAtBeat(48.0, chorusBpm);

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
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 56.0) // a copy cuts nothing that stays
                         && ! hasClip(*fixture.midiTrack, "Crossing MIDI", 48.0, 56.0)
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

    check("A1-4 protected tracks refuse edits and change nothing", protectedOk);
}

juce::String foldersText(const ProjectController& pc, const te::AudioTrack& track)
{
    juce::StringArray all;
    for (const auto& folder : pc.getTakeFolders(track)) {
        juce::StringArray comp;
        for (const auto& segment : folder.compSegments)
            comp.add(juce::String(segment.takeIndex) + ":" + juce::String(segment.startBeat, 0) + "-" + juce::String(segment.endBeat, 0));
        all.add(juce::String(folder.startBeat, 0) + "-" + juce::String(folder.endBeat, 0) + " x" + juce::String(static_cast<int>(folder.takes.size()))
                + " [" + comp.joinIntoString(" ") + "]");
    }
    all.sort(false);
    return all.joinIntoString(", ");
}

/** Takes that reach across a section edge go along with both sections. */
void testTakesAcrossSectionEdges(AudioSession& session, const CheckFn& check)
{
    {
        // The takes play from 40 to 56, and the chorus starts at 48.
        ArrangementFixture fixture(session.getEngine(), true);
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        auto& takes = *fixture.takesTrack;
        const auto before = canonicalText(edit, pc);

        const auto moved = ArrangementController::moveSection(edit, pc, fixture.verseId, 0);
        const auto text = foldersText(pc, takes);
        check("Takes_AMovedSectionTakesItsHalfAlong (" + text + ")",
              moved.ok && text == "16-24 x2 [1:16-24], 72-80 x2 [1:72-80]"
                  && hasClip(takes, "Take 2 (Comp)", 16.0, 24.0) && hasClip(takes, "Take 2 (Comp)", 72.0, 80.0));
        const auto folders = pc.getTakeFolders(takes);
        int notes = 0;
        for (const auto& folder : folders)
            for (const auto& take : folder.takes)
                notes += folder.startBeat > 70.0 ? take.midiNoteCount : -10 * take.midiNoteCount;
        check("Takes_EachNoteStaysInItsHalf (" + juce::String(notes) + ")", notes == 2);
        check("Takes_UndoMakesThemOneAgain", undoRedoRestores(edit, pc, before, canonicalText(edit, pc)));
    }
    {
        ArrangementFixture fixture(session.getEngine(), true);
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        auto& takes = *fixture.takesTrack;
        const auto before = canonicalText(edit, pc);

        const auto copied = ArrangementController::copySection(edit, pc, fixture.verseId, 0);
        const auto text = foldersText(pc, takes);
        check("Takes_ACopyHasOnlyItsBarsAndTheOriginalStaysWhole (" + text + ")",
              copied.ok && text == "104-112 x2 [1:104-112], 40-56 x2 [1:40-56]" && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 56.0)
                  && hasClip(*fixture.midiTrack, "Crossing MIDI", 104.0, 112.0));
        check("Takes_UndoTakesTheCopyBack", undoRedoRestores(edit, pc, before, canonicalText(edit, pc)));

        ArrangementController::deleteSection(edit, pc, fixture.chorusId);
        const auto cleared = foldersText(pc, takes);
        check("Takes_AClearedSectionKeepsTheOtherHalf (" + cleared + ")", cleared == "104-112 x2 [1:104-112], 40-48 x2 [1:40-48]");
    }
    {
        // Audio: each half starts at its own place in the file.
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        auto& vocal = *fixture.audioTrack;
        ProjectController::TakeInfo take;
        take.name = "Long";
        take.audioFile = fixture.wavFile;
        take.startBeat = 14.0;
        take.lengthBeats = 4.0;
        take.sourceOffsetSeconds = 0.0;
        const auto id = pc.addTakeToRegionFolder(vocal, {}, take, ProjectController::TakeFolderKind::audio);
        const auto before = canonicalText(edit, pc);

        const bool split = pc.splitTakeFolder(vocal, id, 16.0);
        double offset = -1.0;
        juce::String clips;
        for (const auto& folder : pc.getTakeFolders(vocal))
            if (folder.startBeat > 15.0)
                offset = folder.takes[0].sourceOffsetSeconds;
        for (auto* clip : vocal.getClips())
            if (ProjectController::isTakeCompClip(*clip))
                clips << juce::String(beatOf(edit, clip->getPosition().getStart()), 0) << "+" << juce::String(clip->getPosition().getOffset().inSeconds(), 1) << " ";
        check("Takes_TheSecondHalfPlaysOnFromWhereTheFirstStops (" + foldersText(pc, vocal) + ", " + juce::String(offset, 3) + ", " + clips + ")",
              split && std::abs(offset - 1.0) < 0.001 && clips.contains("14+0.0") && clips.contains("16+1.0"));
        check("Takes_SplitUndo", undoRedoRestores(edit, pc, before, canonicalText(edit, pc)));
        check("Takes_NothingToSplitOutside", ! pc.splitTakeFolder(vocal, id, 14.0) && ! pc.splitTakeFolder(vocal, id, 40.0));
    }
}

/** Bars are played again somewhere else: into empty bars, or between others. */
void testCopyBars(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine(), true);
    auto& edit = fixture.edit();
    auto& pc = fixture.project();
    const auto before = canonicalText(edit, pc);
    const auto sectionsText = [&] {
        juce::StringArray all;
        for (const auto& section : ArrangementController::getSections(edit))
            all.add(section.name + " " + juce::String(section.startBeat, 0) + "-" + juce::String(section.endBeat, 0));
        return all.joinIntoString(", ");
    };

    // Bars 12 to 13 hold the middle of a region and of two takes. Nothing plays at bar 21.
    auto result = ArrangementController::copyBars(edit, pc, 44.0, 52.0, 80.0);
    check("Bars_FillEmptyBarsAndMoveNothing (" + foldersText(pc, *fixture.takesTrack) + "; " + sectionsText() + ")",
          result.ok && ! result.madeRoom && foldersText(pc, *fixture.takesTrack) == "40-56 x2 [1:40-56], 80-88 x2 [1:80-88]"
              && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 56.0) && hasClip(*fixture.midiTrack, "Crossing MIDI", 80.0, 88.0)
              && hasChord(edit, "F", 48.0) && hasChord(edit, "F", 84.0) && sectionsText().startsWith("Intro 0-16, Verse 16-48, Chorus 48-80"));
    check("Bars_Undo", undoRedoRestores(edit, pc, before, canonicalText(edit, pc)));
    edit.undo();

    result = ArrangementController::copyBars(edit, pc, 52.0, 56.0, 40.0);
    check("Bars_MakeRoomWhereSomethingPlays (" + foldersText(pc, *fixture.takesTrack) + "; " + sectionsText() + ")",
          result.ok && result.madeRoom && hasClip(*fixture.audioTrack, "Chorus Audio", 40.0, 44.0) && hasClip(*fixture.audioTrack, "Chorus Audio", 56.0, 60.0)
              && foldersText(pc, *fixture.takesTrack) == "40-44 x2 [1:40-44], 44-60 x2 [1:44-60]" && sectionsText().contains("Verse 16-52, Chorus 52-84"));
    edit.undo();
    check("Bars_UndoGivesTheRoomBack", canonicalText(edit, pc) == before);

    const auto inside = ArrangementController::copyBars(edit, pc, 40.0, 56.0, 48.0);
    check("Bars_NotIntoThemselves (" + inside.message + ")", ! inside.ok && canonicalText(edit, pc) == before);
}

/** A track rests between two beats and comes back: its takes stay, and undo gives the song back. */
void testRestTrack(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();
    auto* takes = fixture.takesTrack;
    if (takes == nullptr || fixture.midiTrack == nullptr) {
        check("Rest_TrackFixture", false);
        return;
    }

    const auto before = canonicalText(edit, pc);
    const auto beforeMap = tempoMapText(edit);
    const auto comp = [&] {
        juce::StringArray all;
        if (const auto folder = pc.getTakeFolder(*takes, fixture.takeFolderId))
            for (const auto& segment : folder->compSegments)
                all.add(juce::String(segment.takeIndex) + ":" + juce::String(segment.startBeat, 0) + "-" + juce::String(segment.endBeat, 0));
        return all.joinIntoString(" ");
    };

    const auto rested = ArrangementController::restTrack(edit, pc, *takes, 26.0, 28.0, true);
    const auto middleGone = comp();
    check("Rest_TakesAreSilentThereAndStay (" + middleGone + ")",
          rested.ok && middleGone == "1:24-26 1:28-32" && pc.getTakeFolder(*takes, fixture.takeFolderId)->takes.size() == 2);
    check("Rest_UndoGivesTheTakesBack", undoRedoRestoresWithMap(edit, pc, before, beforeMap, canonicalText(edit, pc), beforeMap));

    ArrangementController::restTrack(edit, pc, *takes, 0.0, 200.0, true);
    const auto allGone = comp();
    ArrangementController::restTrack(edit, pc, *takes, 0.0, 200.0, false);
    check("Rest_TheNewestTakeComesBack (" + allGone + " | " + comp() + ")", allGone.isEmpty() && comp() == "1:24-32");

    // The region from 40 to 56 is cut where the chorus starts, and only that part is muted.
    const auto keys = [&] {
        juce::StringArray all;
        for (auto* clip : fixture.midiTrack->getClips())
            all.add(juce::String(beatOf(edit, clip->getPosition().getStart()), 0) + (clip->isMuted() ? " silent" : ""));
        return all.joinIntoString(", ");
    };
    ArrangementController::restTrack(edit, pc, *fixture.midiTrack, 48.0, 80.0, true);
    const auto cut = keys();
    ArrangementController::restTrack(edit, pc, *fixture.midiTrack, 48.0, 80.0, false);
    check("Rest_ARegionIsCutAndMutedAndComesBack (" + cut + " | " + keys() + ")", cut == "40, 48 silent" && keys() == "40, 48");

    pc.setTrackProtected(*fixture.midiTrack, true);
    const auto refused = ArrangementController::restTrack(edit, pc, *fixture.midiTrack, 48.0, 80.0, true);
    check("Rest_AProtectedTrackIsLeftAlone (" + refused.message + ")", ! refused.ok && refused.message.contains("Unprotect") && keys() == "40, 48");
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

struct TestOutcome {
    bool ok = false;
    bool undoOk = false;
};

TestOutcome testInsertBeforeChorus(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto before = canonicalText(edit, pc);
    // A cycle around Verse stays around it, both when room opens after it and when it moves.
    bool cycleOk = false;
    {
        ArrangementFixture cycled(session.getEngine());
        auto& song = cycled.edit();
        const auto cycle = [&song](double start, double end) {
            song.getTransport().setLoopRange({ song.tempoSequence.toTime(te::BeatPosition::fromBeats(start)), song.tempoSequence.toTime(te::BeatPosition::fromBeats(end)) });
        };
        const auto cycleIs = [&song](double start, double end) {
            const auto range = song.getTransport().getLoopRange();
            return std::abs(beatOf(song, range.getStart()) - start) < 1.0e-3 && std::abs(beatOf(song, range.getEnd()) - end) < 1.0e-3;
        };
        cycle(16.0, 48.0);
        cycleOk = ArrangementController::insertSection(song, cycled.project(), cycled.chorusId, 16.0).ok && cycleIs(16.0, 48.0)
                  && ArrangementController::moveSection(song, cycled.project(), cycled.verseId, cycled.introId).ok && cycleIs(0.0, 32.0);
    }
    // One around the whole song stays around all of it.
    bool wholeOk = false;
    {
        ArrangementFixture cycled(session.getEngine());
        auto& song = cycled.edit();
        const auto endOf = [&song] {
            return std::max(ArrangementController::getSections(song).back().endBeat, beatOf(song, te::TimePosition() + song.getLength()));
        };
        const auto cycleEnd = [&song] { return beatOf(song, song.getTransport().getLoopRange().getEnd()); };
        const double end = endOf();
        song.getTransport().setLoopRange({ te::TimePosition(), song.tempoSequence.toTime(te::BeatPosition::fromBeats(end)) });
        const auto isWhole = [&] { return beatOf(song, song.getTransport().getLoopRange().getStart()) < 0.01 && std::abs(cycleEnd() - endOf()) < 0.05; };
        const bool copied = ArrangementController::copySection(song, cycled.project(), cycled.verseId, 0).ok && isWhole() && cycleEnd() > end + 16.0;
        const bool opened = ArrangementController::insertBars(song, cycled.project(), 0.0, 16.0).ok && isWhole();
        const bool shorter = ArrangementController::deleteBars(song, cycled.project(), 0.0, 16.0).ok && isWhole();
        song.undo();
        song.undo();
        song.undo();
        wholeOk = copied && opened && shorter && std::abs(cycleEnd() - end) < 0.05;
    }

    const auto unknown = ArrangementController::insertSection(edit, pc, 999999, 0.0);
    const bool unknownOk = !unknown.ok && unknown.errorCode == "noSuchSection"
                           && canonicalText(edit, pc) == before;

    const auto result = ArrangementController::insertSection(edit, pc, fixture.chorusId, 0.0);
    const auto sections = ArrangementController::getSections(edit);
    const auto after = canonicalText(edit, pc);

    bool ok = result.ok && result.markerId != 0
              && result.markerId != fixture.introId
              && result.markerId != fixture.verseId
              && result.markerId != fixture.chorusId
              && sections.size() == 4;
    if (ok) {
        ok = sections[0].markerId == fixture.introId && sections[0].name == "Intro"
             && std::abs(sections[0].startBeat - 0.0) <= 1.0e-4
             && std::abs(sections[0].endBeat - 16.0) <= 1.0e-4
             && sections[1].markerId == fixture.verseId && sections[1].name == "Verse"
             && std::abs(sections[1].startBeat - 16.0) <= 1.0e-4
             && std::abs(sections[1].endBeat - 48.0) <= 1.0e-4
             && sections[2].markerId == result.markerId && sections[2].name == "Bridge"
             && std::abs(sections[2].startBeat - 48.0) <= 1.0e-4
             && std::abs(sections[2].endBeat - 80.0) <= 1.0e-4
             && sections[3].markerId == fixture.chorusId && sections[3].name == "Chorus"
             && std::abs(sections[3].startBeat - 80.0) <= 1.0e-4
             && std::abs(sections[3].endBeat - 112.0) <= 1.0e-4;
    }

    const auto folder = fixture.takesTrack != nullptr
                            ? pc.getTakeFolder(*fixture.takesTrack, fixture.takeFolderId)
                            : std::nullopt;
    const bool contentOk = ok
                           && !ArrangementController::sectionHasRegions(edit, result.markerId)
                           && fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
                           && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 48.0)
                           && hasClip(*fixture.midiTrack, "Crossing MIDI", 80.0, 88.0)
                           && hasClip(*fixture.audioTrack, "Chorus Audio", 84.0, 88.0)
                           && hasChord(edit, "C", 0.0) && hasChord(edit, "G", 16.0)
                           && hasChord(edit, "F", 80.0) && !hasChord(edit, "F", 48.0)
                           && fixture.playerTrack != nullptr
                           && hasStyle(edit, *fixture.playerTrack, fixture.chorusId, "wide chorus", 12)
                           && folder.has_value()
                           && std::abs(folder->startBeat - 24.0) <= 1.0e-3
                           && std::abs(folder->endBeat - 32.0) <= 1.0e-3;

    check("A2-1b the cycle stays around its section when room opens after it or it moves", cycleOk);
    check("A2-1c a cycle around the whole song stays around all of it as the song grows and shrinks, and undo brings it back", wholeOk);
    const bool allOk = unknownOk && contentOk;
    check("A2-1 insert before Chorus adds eight empty bars and shifts later music 32 beats",
          allOk);

    const bool undoOk = allOk && undoRedoRestores(edit, pc, before, after) && before != after;
    return { allOk, undoOk };
}

TestOutcome testInsertAfterLast(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto result = ArrangementController::insertSection(edit, pc, 0);
    const auto sections = ArrangementController::getSections(edit);

    bool ok = result.ok && result.markerId != 0 && sections.size() == 4;
    if (ok) {
        ok = sections[0].markerId == fixture.introId
             && std::abs(sections[0].startBeat - 0.0) <= 1.0e-4
             && std::abs(sections[0].endBeat - 16.0) <= 1.0e-4
             && sections[1].markerId == fixture.verseId
             && std::abs(sections[1].startBeat - 16.0) <= 1.0e-4
             && std::abs(sections[1].endBeat - 48.0) <= 1.0e-4
             && sections[2].markerId == fixture.chorusId
             && std::abs(sections[2].startBeat - 48.0) <= 1.0e-4
             && std::abs(sections[2].endBeat - 80.0) <= 1.0e-4
             && sections[3].markerId == result.markerId
             && std::abs(sections[3].startBeat - 80.0) <= 1.0e-4
             && std::abs(sections[3].endBeat - 112.0) <= 1.0e-4;
    }

    const auto folder = fixture.takesTrack != nullptr
                            ? pc.getTakeFolder(*fixture.takesTrack, fixture.takeFolderId)
                            : std::nullopt;
    ok = ok && fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
         && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 56.0)
         && hasClip(*fixture.audioTrack, "Chorus Audio", 52.0, 56.0)
         && hasChord(edit, "C", 0.0) && hasChord(edit, "G", 16.0)
         && hasChord(edit, "F", 48.0)
         && folder.has_value()
         && std::abs(folder->startBeat - 24.0) <= 1.0e-3
         && std::abs(folder->endBeat - 32.0) <= 1.0e-3;

    check("A2-2 insert after the last section starts at Chorus's end and moves nothing", ok);
    return { ok, false };
}

TestOutcome testDoubleVerse(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto before = canonicalText(edit, pc);
    const auto unknown = ArrangementController::doubleSection(edit, pc, 999999);
    const bool unknownOk = !unknown.ok && unknown.errorCode == "noSuchSection"
                           && canonicalText(edit, pc) == before;

    const auto result = ArrangementController::doubleSection(edit, pc, fixture.verseId);
    const auto sections = ArrangementController::getSections(edit);
    const auto after = canonicalText(edit, pc);

    bool ok = result.ok && result.markerId == fixture.verseId && sections.size() == 3;
    if (ok) {
        ok = sections[0].markerId == fixture.introId && sections[0].name == "Intro"
             && std::abs(sections[0].startBeat - 0.0) <= 1.0e-4
             && std::abs(sections[0].endBeat - 16.0) <= 1.0e-4
             && sections[1].markerId == fixture.verseId && sections[1].name == "Verse"
             && std::abs(sections[1].startBeat - 16.0) <= 1.0e-4
             && std::abs(sections[1].endBeat - 80.0) <= 1.0e-4
             && sections[2].markerId == fixture.chorusId && sections[2].name == "Chorus"
             && std::abs(sections[2].startBeat - 80.0) <= 1.0e-4
             && std::abs(sections[2].endBeat - 112.0) <= 1.0e-4;
    }

    int verseMarkers = 0;
    for (const auto& section : sections)
        if (section.name == "Verse")
            ++verseMarkers;
    ok = ok && verseMarkers == 1;

    ok = ok && fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
         && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 48.0)
         && hasClip(*fixture.midiTrack, "Crossing MIDI", 72.0, 80.0)
         && hasClip(*fixture.midiTrack, "Crossing MIDI", 80.0, 88.0)
         && hasClip(*fixture.audioTrack, "Chorus Audio", 84.0, 88.0)
         && hasChord(edit, "C", 0.0) && hasChord(edit, "G", 16.0)
         && hasChord(edit, "G", 48.0) && hasChord(edit, "F", 80.0)
         && !hasChord(edit, "F", 48.0);

    bool folderOk = false;
    if (fixture.takesTrack != nullptr) {
        const auto folders = pc.getTakeFolders(*fixture.takesTrack);
        const ProjectController::TakeFolderInfo* original = nullptr;
        const ProjectController::TakeFolderInfo* copied = nullptr;
        for (const auto& folder : folders) {
            if (folder.id == fixture.takeFolderId)
                original = &folder;
            else
                copied = &folder;
        }
        folderOk = folders.size() == 2 && original != nullptr && copied != nullptr
                   && copied->id != fixture.takeFolderId
                   && std::abs(original->startBeat - 24.0) <= 1.0e-3
                   && std::abs(original->endBeat - 32.0) <= 1.0e-3
                   && std::abs(copied->startBeat - 56.0) <= 1.0e-3
                   && std::abs(copied->endBeat - 64.0) <= 1.0e-3
                   && copied->takes.size() == 2
                   && copied->compSegments.size() == 1
                   && std::abs(copied->compSegments[0].startBeat - 56.0) <= 1.0e-3
                   && std::abs(copied->compSegments[0].endBeat - 64.0) <= 1.0e-3
                   && hasCompClipForFolder(*fixture.takesTrack, fixture.takeFolderId, 24.0, 32.0)
                   && hasCompClipForFolder(*fixture.takesTrack, copied->id, 56.0, 64.0);
    }

    const bool allOk = unknownOk && ok && folderOk;
    check("A2-3 double Verse repeats its clips, chord and take folder and moves Chorus 32 beats",
          allOk);

    const bool undoOk = allOk && undoRedoRestores(edit, pc, before, after) && before != after;
    return { allOk, undoOk };
}

TestOutcome testSplitVerse(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto colorResult = MarkerController::setColor(edit, fixture.verseId, 0xff336699u);
    bool styleAdded = false;
    if (fixture.playerTrack != nullptr) {
        auto tree = fixture.playerTrack->state.getChildWithName(komites::KomitesController::kStateNode);
        if (tree.isValid()) {
            auto state = komites::KomitesController::PlayerState::fromValueTree(tree);
            komites::KomitesController::SectionStyle style;
            style.markerId = fixture.verseId;
            style.styleText = "verse drive";
            for (int i = 1; i <= 12; ++i)
                style.styleTokens.add(i);
            style.tacet = false;
            state.sections.add(style);
            fixture.playerTrack->state.removeChild(tree, nullptr);
            fixture.playerTrack->state.addChild(state.toValueTree(), -1, nullptr);
            styleAdded = true;
        }
    }

    const auto before = canonicalText(edit, pc);

    const auto unknown = ArrangementController::splitSection(edit, pc, 999999, 34.0);
    const bool unknownOk = !unknown.ok && unknown.errorCode == "noSuchSection";

    const auto refused = ArrangementController::splitSection(edit, pc, fixture.verseId, 17.0);
    const bool refusedOk = !refused.ok && refused.errorCode == "notInsideSection"
                           && refused.message == "Split inside the section, at least one bar from its edges."
                           && canonicalText(edit, pc) == before;

    const auto result = ArrangementController::splitSection(edit, pc, fixture.verseId, 34.0);
    const auto sections = ArrangementController::getSections(edit);
    const auto after = canonicalText(edit, pc);

    bool ok = colorResult.ok && styleAdded && result.ok && result.markerId != 0
              && result.markerId != fixture.introId && result.markerId != fixture.verseId
              && result.markerId != fixture.chorusId && sections.size() == 4;
    if (ok) {
        ok = sections[0].markerId == fixture.introId && sections[0].name == "Intro"
             && std::abs(sections[0].startBeat - 0.0) <= 1.0e-4
             && std::abs(sections[0].endBeat - 16.0) <= 1.0e-4
             && sections[1].markerId == fixture.verseId && sections[1].name == "Verse"
             && std::abs(sections[1].startBeat - 16.0) <= 1.0e-4
             && std::abs(sections[1].endBeat - 32.0) <= 1.0e-4
             && sections[2].markerId == result.markerId && sections[2].name == "Verse 2"
             && std::abs(sections[2].startBeat - 32.0) <= 1.0e-4
             && std::abs(sections[2].endBeat - 48.0) <= 1.0e-4
             && sections[3].markerId == fixture.chorusId && sections[3].name == "Chorus"
             && std::abs(sections[3].startBeat - 48.0) <= 1.0e-4
             && std::abs(sections[3].endBeat - 80.0) <= 1.0e-4;
    }

    juce::uint32 newColor = 0;
    for (const auto& info : MarkerController::getMarkers(edit))
        if (info.markerId == result.markerId)
            newColor = info.colorArgb;
    ok = ok && newColor == 0xff336699u;

    ok = ok && fixture.playerTrack != nullptr
         && hasStyle(edit, *fixture.playerTrack, fixture.verseId, "verse drive", 12)
         && hasStyle(edit, *fixture.playerTrack, result.markerId, "verse drive", 12);

    ok = ok && fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
         && hasClip(*fixture.midiTrack, "Crossing MIDI", 40.0, 56.0)
         && hasClip(*fixture.audioTrack, "Chorus Audio", 52.0, 56.0)
         && hasChord(edit, "C", 0.0) && hasChord(edit, "G", 16.0)
         && hasChord(edit, "F", 48.0);
    if (fixture.takesTrack != nullptr) {
        const auto folders = pc.getTakeFolders(*fixture.takesTrack);
        ok = ok && folders.size() == 1
             && std::abs(folders[0].startBeat - 24.0) <= 1.0e-3
             && std::abs(folders[0].endBeat - 32.0) <= 1.0e-3;
    }

    const bool allOk = unknownOk && refusedOk && ok;
    check("A2-4 split Verse at the bar line makes Verse 2 with its colour and style; edges refuse",
          allOk);

    const bool undoOk = allOk && undoRedoRestores(edit, pc, before, after) && before != after;
    return { allOk, undoOk };
}

TestOutcome testAutomationFollowsMusic(AudioSession& session, const CheckFn& check)
{
    bool moveOk = false;
    bool moveUndo = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        auto* parameter = volumeParameter(fixture.midiTrack);
        const bool setupOk = addVerseVolumePoints(edit, parameter);
        AutomationController automation(edit);
        std::vector<float> oldChorus;
        std::vector<float> oldVerse;
        if (setupOk) {
            oldChorus = sampleValues(automation, *parameter, 48.0, 32.0);
            oldVerse = sampleValues(automation, *parameter, 16.0, 32.0);
        }

        const auto before = canonicalText(edit, pc);
        const auto result = ArrangementController::moveSection(edit, pc, fixture.chorusId, fixture.verseId);
        const auto after = canonicalText(edit, pc);

        moveOk = setupOk && result.ok && result.markerId == fixture.chorusId;
        if (moveOk) {
            const auto movedChorus = sampleValues(automation, *parameter, 16.0, 32.0);
            const auto movedVerse = sampleValues(automation, *parameter, 48.0, 32.0);
            moveOk = valuesClose(movedChorus, oldChorus) && valuesClose(movedVerse, oldVerse);
        }
        moveUndo = moveOk && undoRedoRestores(edit, pc, before, after) && before != after;
    }

    bool copyOk = false;
    bool copyUndo = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        auto* parameter = volumeParameter(fixture.midiTrack);
        const bool setupOk = addVerseVolumePoints(edit, parameter);
        AutomationController automation(edit);
        std::vector<float> oldChorus;
        if (setupOk)
            oldChorus = sampleValues(automation, *parameter, 48.0, 32.0);

        const auto before = canonicalText(edit, pc);
        const auto result = ArrangementController::copySection(edit, pc, fixture.chorusId, 0);
        const auto after = canonicalText(edit, pc);

        copyOk = setupOk && result.ok && result.markerId != 0;
        if (copyOk) {
            const auto originalChorus = sampleValues(automation, *parameter, 48.0, 32.0);
            const auto copiedChorus = sampleValues(automation, *parameter, 80.0, 32.0);
            copyOk = valuesClose(originalChorus, oldChorus) && valuesClose(copiedChorus, oldChorus);
        }
        copyUndo = copyOk && undoRedoRestores(edit, pc, before, after) && before != after;
    }

    bool deleteOk = false;
    bool deleteUndo = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        auto* parameter = volumeParameter(fixture.midiTrack);
        const bool setupOk = addVerseVolumePoints(edit, parameter);
        AutomationController automation(edit);
        std::vector<float> oldGap;
        std::vector<float> oldAfterGap;
        if (setupOk) {
            oldGap = sampleValues(automation, *parameter, 48.0, 32.0);
            oldAfterGap = sampleValues(automation, *parameter, 80.0, 32.0);
        }

        const auto beforeInsert = canonicalText(edit, pc);
        const auto insertResult = ArrangementController::insertSection(edit, pc, fixture.chorusId, 0.0);
        const auto afterInsert = canonicalText(edit, pc);
        const bool insertedEmpty = insertResult.ok
                                   && !ArrangementController::sectionHasRegions(edit, insertResult.markerId);
        const auto deleteResult = ArrangementController::deleteSection(edit, pc, insertResult.markerId);
        const auto afterDelete = canonicalText(edit, pc);

        deleteOk = setupOk && insertedEmpty && deleteResult.ok && deleteResult.removed
                   && !deleteResult.cleared
                   && ArrangementController::getSections(edit).size() == 3
                   && MarkerController::findMarker(edit, insertResult.markerId) == nullptr;
        if (deleteOk) {
            const auto closedGap = sampleValues(automation, *parameter, 48.0, 32.0);
            const auto afterGap = sampleValues(automation, *parameter, 80.0, 32.0);
            deleteOk = valuesClose(closedGap, oldGap) && valuesClose(afterGap, oldAfterGap);
        }

        if (deleteOk) {
            edit.undo();
            const bool deleteUndone = canonicalText(edit, pc) == afterInsert;
            edit.undo();
            const bool insertUndone = canonicalText(edit, pc) == beforeInsert;
            edit.redo();
            const bool insertRedone = canonicalText(edit, pc) == afterInsert;
            edit.redo();
            const bool deleteRedone = canonicalText(edit, pc) == afterDelete;
            deleteUndo = deleteUndone && insertUndone && insertRedone && deleteRedone;
        }
    }

    const bool allOk = moveOk && copyOk && deleteOk;
    check("A2-5 automation follows moved, copied and gap-closed music", allOk);
    return { allOk, moveUndo && copyUndo && deleteUndo };
}

void setupArrangementView(ArrangementFixture& fixture, ArrangeTimelineComponent& view)
{
    MarkerController::setGlobalTracksVisible(fixture.edit(), true);
    view.setSize(1024, 680);
    view.resized();
    view.refreshFromEdit();
    view.resized();
}

void testSectionClickSelection(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& controller = fixture.project();
    NormaLookAndFeel laf;
    ArrangeTimelineComponent view(edit, controller, laf);
    setupArrangementView(fixture, view);

    const auto bounds = view.getArrangementSectionBoundsForTest(fixture.chorusId);
    bool ok = bounds.getWidth() > 0 && bounds.getHeight() > 0;

    if (ok) {
        const auto undoBefore = undo::makeHistoryPositionSignature(edit.getUndoManager());
        const auto descriptionBefore = edit.getUndoManager().getUndoDescription();
        const auto centre = bounds.getCentre();

        view.mouseDown(makeMouseEvent(view, centre, centre));
        view.mouseUp(makeMouseEvent(view, centre, centre));

        ok = view.getSelectedSectionIdForTest() == fixture.chorusId
             && undo::makeHistoryPositionSignature(edit.getUndoManager()) == undoBefore
             && edit.getUndoManager().getUndoDescription() == descriptionBefore;
    }

    if (ok) {
        juce::Rectangle<int> trackLane;
        for (int i = 0; i < 8 && trackLane.isEmpty(); ++i)
            trackLane = view.getTrackLaneBounds(i);

        ok = ! trackLane.isEmpty();
        if (ok) {
            const juce::Point<int> emptyPos(juce::roundToInt(view.getBeatXInCanvas(2.0)),
                                            trackLane.getCentreY());
            view.mouseDown(makeMouseEvent(view, emptyPos, emptyPos));
            view.mouseUp(makeMouseEvent(view, emptyPos, emptyPos));
            ok = view.getSelectedSectionIdForTest() == 0;
        }
    }

    check("A3-1 a click on Chorus selects it with no undo step and an empty track click clears it", ok);
}

void testSectionDragMove(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& controller = fixture.project();
    NormaLookAndFeel laf;
    ArrangeTimelineComponent view(edit, controller, laf);
    setupArrangementView(fixture, view);

    const auto chorusBounds = view.getArrangementSectionBoundsForTest(fixture.chorusId);
    const auto verseBounds = view.getArrangementSectionBoundsForTest(fixture.verseId);
    bool ok = chorusBounds.getWidth() > 0 && verseBounds.getWidth() > 0;

    if (ok) {
        const auto undoBefore = undo::makeHistoryPositionSignature(edit.getUndoManager());
        const auto countBefore = edit.getUndoManager().getUndoDescriptions().size();
        const auto start = chorusBounds.getCentre();
        const auto end = juce::Point<int>(verseBounds.getX(), chorusBounds.getCentreY());

        view.mouseDown(makeMouseEvent(view, start, start));
        view.mouseDrag(makeMouseEvent(view, end, start));
        view.mouseUp(makeMouseEvent(view, end, start));

        const auto sections = ArrangementController::getSections(edit);
        ok = sections.size() == 3
             && sections[0].markerId == fixture.introId
             && sections[1].markerId == fixture.chorusId
             && sections[2].markerId == fixture.verseId
             && edit.getUndoManager().getUndoDescription() == "Move Section"
             && edit.getUndoManager().getUndoDescriptions().size() == countBefore + 1
             && undo::makeHistoryPositionSignature(edit.getUndoManager()) != undoBefore
             && view.getSelectedSectionIdForTest() == fixture.chorusId;
    }

    check("A3-2 dragging Chorus to Verse's start moves it before Verse as one Move Section step",
          ok);
}

void testSectionAltDragCopy(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& controller = fixture.project();
    NormaLookAndFeel laf;
    ArrangeTimelineComponent view(edit, controller, laf);
    setupArrangementView(fixture, view);

    const auto verseBounds = view.getArrangementSectionBoundsForTest(fixture.verseId);
    bool ok = verseBounds.getWidth() > 0;

    if (ok) {
        const auto countBefore = edit.getUndoManager().getUndoDescriptions().size();
        const juce::ModifierKeys alt(juce::ModifierKeys::altModifier);
        const auto start = verseBounds.getCentre();
        const auto end = juce::Point<int>(juce::roundToInt(view.getBeatXInCanvas(80.0)),
                                          verseBounds.getCentreY());

        view.mouseDown(makeMouseEvent(view, start, start, alt));
        view.mouseDrag(makeMouseEvent(view, end, start, alt));
        view.mouseUp(makeMouseEvent(view, end, start, alt));

        const auto sections = ArrangementController::getSections(edit);
        ok = sections.size() == 4
             && sections.back().name == "Verse"
             && std::abs(sections.back().startBeat - 80.0) <= 1.0e-3
             && std::abs(sections.back().endBeat - 112.0) <= 1.0e-3
             && sections.back().markerId != fixture.verseId
             && edit.getUndoManager().getUndoDescription() == "Copy Section"
             && edit.getUndoManager().getUndoDescriptions().size() == countBefore + 1
             && view.getSelectedSectionIdForTest() == sections.back().markerId;
    }

    check("A3-3 Alt-dragging Verse to the end copies it there and selects the copy", ok);
}

void testSectionDeleteKey(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& controller = fixture.project();
    juce::String notice;
    NormaLookAndFeel laf;
    ArrangeTimelineComponent view(edit, controller, laf);
    view.onNotice = [&notice](const juce::String& message) { notice = message; };
    setupArrangementView(fixture, view);

    const auto verseBounds = view.getArrangementSectionBoundsForTest(fixture.verseId);
    bool ok = verseBounds.getWidth() > 0;

    if (ok) {
        const auto centre = verseBounds.getCentre();
        view.mouseDown(makeMouseEvent(view, centre, centre));
        view.mouseUp(makeMouseEvent(view, centre, centre));
        ok = view.getSelectedSectionIdForTest() == fixture.verseId;
    }

    if (ok) {
        view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
        ok = notice == "Cleared Verse. Press Delete again to delete the section too."
             && MarkerController::findMarker(edit, fixture.verseId) != nullptr
             && view.getSelectedSectionIdForTest() == fixture.verseId;
    }

    if (ok) {
        view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
        ok = MarkerController::findMarker(edit, fixture.verseId) == nullptr
             && view.getSelectedSectionIdForTest() == 0
             && ArrangementController::getSections(edit).size() == 2;
    }

    check("A3-4 Delete clears Verse on the first press and removes it on the second", ok);
}

void testSectionContextMenu(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& controller = fixture.project();
    NormaLookAndFeel laf;
    ArrangeTimelineComponent view(edit, controller, laf);
    setupArrangementView(fixture, view);

    auto collectMenu = [](const juce::PopupMenu& menu,
                          juce::StringArray& names,
                          bool& sawSeparator,
                          bool& splitEnabled) {
        juce::PopupMenu::MenuItemIterator it(menu);

        while (it.next()) {
            auto& item = it.getItem();

            if (item.isSeparator) {
                sawSeparator = true;
                continue;
            }

            names.add(item.text);

            if (item.text == "Split at Playhead")
                splitEnabled = item.isEnabled;
        }
    };

    edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)));
    juce::StringArray namesAtZero;
    bool sawSeparator = false;
    bool splitEnabledAtZero = false;
    collectMenu(view.buildArrangementSectionMenuForTest(fixture.chorusId),
                namesAtZero, sawSeparator, splitEnabledAtZero);

    bool ok = namesAtZero == juce::StringArray { "New Section Before", "Repeat Section", "Split at Playhead",
                                                 "Lead-In", "Go to Section", "Cycle Section", "Add Marker Here",
                                                 "Clear Section" }
              && sawSeparator
              && ! splitEnabledAtZero;

    if (ok) {
        edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(56.0)));
        juce::StringArray namesAtPlayhead;
        bool sawSeparatorAgain = false;
        bool splitEnabledAtPlayhead = false;
        collectMenu(view.buildArrangementSectionMenuForTest(fixture.chorusId),
                    namesAtPlayhead, sawSeparatorAgain, splitEnabledAtPlayhead);

        ok = splitEnabledAtPlayhead
             && namesAtPlayhead == namesAtZero;
    }

    if (ok) {
        view.handleArrangementSectionMenuResultForTest(fixture.chorusId, 2);
        const auto sections = ArrangementController::getSections(edit);
        ok = sections.size() == 3
             && sections.back().markerId == fixture.chorusId
             && std::abs(sections.back().startBeat - 48.0) <= 1.0e-3
             && std::abs(sections.back().endBeat - 112.0) <= 1.0e-3;
    }

    check("A3-5 Chorus menu items, Split at Playhead state and Repeat Section action", ok);
}

void testSectionProtectedDrag(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& controller = fixture.project();
    bool protectedSet = fixture.midiTrack != nullptr;
    if (protectedSet)
        controller.setTrackProtected(*fixture.midiTrack, true);

    juce::String notice;
    bool editChanged = false;
    NormaLookAndFeel laf;
    ArrangeTimelineComponent view(edit, controller, laf);
    view.onNotice = [&notice](const juce::String& message) { notice = message; };
    view.onEditChanged = [&editChanged] { editChanged = true; };
    setupArrangementView(fixture, view);

    const auto verseBounds = view.getArrangementSectionBoundsForTest(fixture.verseId);
    bool ok = protectedSet && verseBounds.getWidth() > 0;

    if (ok) {
        const auto before = canonicalText(edit, controller);
        const auto signatureBefore = undo::makeHistoryPositionSignature(edit.getUndoManager());
        const auto start = verseBounds.getCentre();
        const auto end = juce::Point<int>(juce::roundToInt(view.getBeatXInCanvas(80.0)),
                                          verseBounds.getCentreY());

        view.mouseDown(makeMouseEvent(view, start, start));
        view.mouseDrag(makeMouseEvent(view, end, start));
        view.mouseUp(makeMouseEvent(view, end, start));

        const auto after = canonicalText(edit, controller);
        ok = notice.contains("protected tracks keep their regions")
             && after == before
             && undo::makeHistoryPositionSignature(edit.getUndoManager()) == signatureBefore
             && ! editChanged;
    }

    check("A3-6 a protected track blocks moving Verse and shows the trackProtected notice", ok);
}

void testSectionCommands(AudioSession& session, const CheckFn& check)
{
    auto& controller = session.getProjectController();
    controller.resetToEmptyProject(session.getPluginHostManager());
    auto& edit = session.getEdit();

    const auto first = MarkerController::appendSection(edit);
    const auto second = MarkerController::appendSection(edit);
    const auto third = MarkerController::appendSection(edit);
    const auto expected = ArrangementController::getSections(edit);

    bool ok = first.ok && second.ok && third.ok && expected.size() == 3;

    CommandService service(session);

    if (ok) {
        const auto listResult = service.execute("section.list", makeArgsObject({}));
        auto* rows = objectProperty(listResult.readback, "sections").getArray();
        ok = listResult.status == "applied"
             && static_cast<int>(objectProperty(listResult.readback, "count")) == 3
             && rows != nullptr && rows->size() == 3;

        if (ok) {
            const char* expectedNames[3] { "Intro", "Verse", "Chorus" };
            for (int i = 0; i < 3 && ok; ++i) {
                const auto& row = (*rows)[i];
                ok = static_cast<int>(objectProperty(row, "markerId"))
                         == expected[static_cast<std::size_t>(i)].markerId
                     && objectProperty(row, "name").toString() == expectedNames[i]
                     && std::abs(static_cast<double>(objectProperty(row, "startBeat"))
                                 - expected[static_cast<std::size_t>(i)].startBeat) <= 1.0e-3
                     && std::abs(static_cast<double>(objectProperty(row, "endBeat"))
                                 - expected[static_cast<std::size_t>(i)].endBeat) <= 1.0e-3;
            }
        }
    }

    if (ok) {
        const auto moveResult = service.execute("section.move",
                                                makeArgsObject({ { "markerId", third.markerId },
                                                                 { "beforeMarkerId", first.markerId } }));
        const auto sections = ArrangementController::getSections(edit);
        auto* rows = objectProperty(moveResult.readback, "sections").getArray();
        ok = moveResult.status == "applied_verified"
             && sections.size() == 3
             && sections.front().markerId == third.markerId
             && static_cast<int>(objectProperty(moveResult.readback, "markerId")) == third.markerId
             && rows != nullptr && rows->size() == 3
             && static_cast<int>(objectProperty((*rows)[0], "markerId")) == third.markerId
             && ! static_cast<bool>(objectProperty(moveResult.readback, "cleared"))
             && ! static_cast<bool>(objectProperty(moveResult.readback, "removed"));
    }

    if (ok) {
        const auto deleteResult = service.execute("section.delete",
                                                  makeArgsObject({ { "markerId", second.markerId } }));
        const auto sections = ArrangementController::getSections(edit);
        ok = deleteResult.status == "applied_verified"
             && static_cast<bool>(objectProperty(deleteResult.readback, "removed"))
             && ! static_cast<bool>(objectProperty(deleteResult.readback, "cleared"))
             && sections.size() == 2
             && MarkerController::findMarker(edit, second.markerId) == nullptr;
    }

    if (ok) {
        const auto missingResult = service.execute("section.move",
                                                   makeArgsObject({ { "markerId", 999999 } }));
        ok = missingResult.status == "rejected"
             && missingResult.errorCode == "rejected.not_found";
    }

    check("A3-7 section commands list, move, delete and reject an unknown marker id", ok);
}

void testMovedSectionCarriesTempoMap(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine(), false, 140.0);
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto result = ArrangementController::moveSection(edit, pc, fixture.chorusId,
                                                           fixture.verseId);

    const bool pointsOk = hasTempoPoints(edit, { { 0.0, 120.0 }, { 16.0, 140.0 },
                                                 { 48.0, 120.0 }, { 80.0, 140.0 } });
    const bool clipsOk = fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 16.0, 24.0)
                         && hasClipStartingAt(*fixture.audioTrack, "Chorus Audio", 20.0);

    check("A4-1 moving Chorus before Verse carries the tempo change and keeps clips on their beats",
          result.ok && pointsOk && clipsOk);
}

void testDeletedSectionCarriesSignature(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    TempoMapController map(edit);
    const auto signatureSet = map.setSignatureAtBeat(48.0, 3, 4);
    const auto cleared = ArrangementController::deleteSection(edit, pc, fixture.verseId);
    const auto removed = ArrangementController::deleteSection(edit, pc, fixture.verseId);

    TempoMapController mapAfter(edit);
    const bool signatureOk = mapAfter.getSignaturePoints().size() == 2
                             && hasSignatureAt(edit, 0.0, 4, 4)
                             && hasSignatureAt(edit, 16.0, 3, 4);
    bool chorusAt16 = false;
    for (const auto& section : ArrangementController::getSections(edit)) {
        if (section.markerId == fixture.chorusId)
            chorusAt16 = std::abs(section.startBeat - 16.0) <= 1.0e-3;
    }

    check("A4-2 deleting Verse twice moves the 3/4 signature and Chorus to beat 16",
          signatureSet.ok && cleared.ok && removed.ok && removed.removed
              && signatureOk && chorusAt16);
}

void testCopiedSectionKeepsSameTempo(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine(), false, 140.0);
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    const auto result = ArrangementController::copySection(edit, pc, fixture.chorusId, 0);

    const bool pointsOk = hasTempoPoints(edit, { { 0.0, 120.0 }, { 48.0, 140.0 } });
    const bool clipsOk = fixture.midiTrack != nullptr && fixture.audioTrack != nullptr
                         && hasClip(*fixture.midiTrack, "Crossing MIDI", 80.0, 88.0)
                         && hasClip(*fixture.audioTrack, "Chorus Audio", 84.0, 88.0);

    check("A4-3 copying Chorus to the end keeps the tempo map and places the copy at beat 80",
          result.ok && pointsOk && clipsOk);
}

void testPlainMapStaysUntouched(AudioSession& session, const CheckFn& check)
{
    auto unchanged = [&session](auto&& operation) {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        const auto before = edit.tempoSequence.getState().toXmlString();
        const bool ok = operation(fixture, edit, pc);
        return ok && edit.tempoSequence.getState().toXmlString() == before;
    };

    const bool moveOk = unchanged([](ArrangementFixture& fixture, te::Edit& edit, ProjectController& pc) {
        return ArrangementController::moveSection(edit, pc, fixture.chorusId, fixture.verseId).ok;
    });
    const bool copyOk = unchanged([](ArrangementFixture& fixture, te::Edit& edit, ProjectController& pc) {
        return ArrangementController::copySection(edit, pc, fixture.chorusId, 0).ok;
    });
    const bool deleteOk = unchanged([](ArrangementFixture& fixture, te::Edit& edit, ProjectController& pc) {
        const auto cleared = ArrangementController::deleteSection(edit, pc, fixture.verseId);
        const auto removed = ArrangementController::deleteSection(edit, pc, fixture.verseId);
        return cleared.ok && removed.ok && removed.removed;
    });
    const bool insertOk = unchanged([](ArrangementFixture& fixture, te::Edit& edit, ProjectController& pc) {
        return ArrangementController::insertSection(edit, pc, fixture.chorusId, 0.0).ok;
    });
    const bool doubleOk = unchanged([](ArrangementFixture& fixture, te::Edit& edit, ProjectController& pc) {
        return ArrangementController::doubleSection(edit, pc, fixture.chorusId).ok;
    });

    check("A4-4 move, copy, delete, insert and double leave a plain tempo map untouched",
          moveOk && copyOk && deleteOk && insertOk && doubleOk);
}

void testUndoRedoRestoreTempoMapAndProject(AudioSession& session, const CheckFn& check)
{
    bool moveOk = false;
    {
        ArrangementFixture fixture(session.getEngine(), false, 140.0);
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        const auto before = canonicalText(edit, pc);
        const auto beforeMap = tempoMapText(edit);
        const auto result = ArrangementController::moveSection(edit, pc, fixture.chorusId,
                                                               fixture.verseId);
        const auto after = canonicalText(edit, pc);
        const auto afterMap = tempoMapText(edit);
        moveOk = result.ok && undoRedoRestoresWithMap(edit, pc, before, beforeMap, after, afterMap);
    }

    bool deleteOk = false;
    {
        ArrangementFixture fixture(session.getEngine());
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        TempoMapController map(edit);
        map.setSignatureAtBeat(48.0, 3, 4);
        ArrangementController::deleteSection(edit, pc, fixture.verseId);
        const auto before = canonicalText(edit, pc);
        const auto beforeMap = tempoMapText(edit);
        const auto result = ArrangementController::deleteSection(edit, pc, fixture.verseId);
        const auto after = canonicalText(edit, pc);
        const auto afterMap = tempoMapText(edit);
        deleteOk = result.ok && undoRedoRestoresWithMap(edit, pc, before, beforeMap, after, afterMap);
    }

    bool copyOk = false;
    {
        ArrangementFixture fixture(session.getEngine(), false, 140.0);
        auto& edit = fixture.edit();
        auto& pc = fixture.project();
        const auto before = canonicalText(edit, pc);
        const auto beforeMap = tempoMapText(edit);
        const auto result = ArrangementController::copySection(edit, pc, fixture.chorusId, 0);
        const auto after = canonicalText(edit, pc);
        const auto afterMap = tempoMapText(edit);
        copyOk = result.ok && undoRedoRestoresWithMap(edit, pc, before, beforeMap, after, afterMap);
    }

    check("A4-5 one undo and redo restore the exact project and tempo map after move, delete and copy",
          moveOk && deleteOk && copyOk);
}

void testFrozenTrackRefusesSectionEdits(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    FreezeController freeze(edit);
    juce::String freezeError;
    const bool frozen = fixture.audioTrack != nullptr
                        && freeze.freezeTrack(*fixture.audioTrack, true, false, &freezeError);
    const juce::File frozenFile = frozen
                                      ? FreezeController::getState(*fixture.audioTrack).file
                                      : juce::File();

    const auto before = canonicalText(edit, pc);
    const auto moveResult = ArrangementController::moveSection(edit, pc, fixture.chorusId,
                                                               fixture.verseId);
    const bool moveRefused = !moveResult.ok && moveResult.errorCode == "trackFrozen"
                             && canonicalText(edit, pc) == before;
    const auto copyResult = ArrangementController::copySection(edit, pc, fixture.chorusId, 0);
    const bool copyRefused = !copyResult.ok && copyResult.errorCode == "trackFrozen"
                             && canonicalText(edit, pc) == before;
    const auto deleteResult = ArrangementController::deleteSection(edit, pc, fixture.chorusId);
    const bool deleteRefused = !deleteResult.ok && deleteResult.errorCode == "trackFrozen"
                               && canonicalText(edit, pc) == before;

    const bool unfrozen = frozen && freeze.unfreezeTrack(*fixture.audioTrack);
    const bool movedAfter = unfrozen
                            && ArrangementController::moveSection(edit, pc, fixture.chorusId,
                                                                  fixture.verseId).ok;
    if (frozenFile.existsAsFile())
        frozenFile.deleteFile();

    check("F101-1 a frozen track refuses section edits and stays whole",
          frozen && moveRefused && copyRefused && deleteRefused && unfrozen && movedAfter);
}

void testRampInsideMovedSectionKeepsEnd(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    TempoMapController map(edit);
    map.setTempoAtBeat(16.0, 100.0, 0.0f);
    map.setTempoAtBeat(48.0, 140.0, TempoMapController::kStepCurve);

    const auto beforeText = canonicalText(edit, pc);
    const auto beforeMap = tempoMapText(edit);
    const auto result = ArrangementController::moveSection(edit, pc, fixture.chorusId,
                                                           fixture.verseId);
    const auto afterText = canonicalText(edit, pc);
    const auto afterMap = tempoMapText(edit);

    TempoMapController after(edit);
    const bool tempoOk = std::abs(after.getBpmAtBeat(48.0) - 100.0) <= 0.5
                         && std::abs(after.getBpmAtBeat(64.0) - 120.0) <= 1.5
                         && std::abs(after.getBpmAtBeat(79.9) - 140.0) <= 1.5
                         && std::abs(after.getBpmAtBeat(88.0) - 140.0) <= 0.5;

    check("F101-2 a ramp inside a moved section keeps its end tempo",
          result.ok && tempoOk
              && undoRedoRestoresWithMap(edit, pc, beforeText, beforeMap, afterText, afterMap));
}

void testRampEndingInAnotherTempoStopsAtItsOwn(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    TempoMapController map(edit);
    map.setTempoAtBeat(16.0, 100.0, 0.0f);
    map.setTempoAtBeat(48.0, 140.0, TempoMapController::kStepCurve);

    const auto beforeText = canonicalText(edit, pc);
    const auto beforeMap = tempoMapText(edit);
    const auto result = ArrangementController::moveSection(edit, pc, fixture.verseId,
                                                           fixture.introId);
    const auto afterText = canonicalText(edit, pc);
    const auto afterMap = tempoMapText(edit);

    TempoMapController after(edit);
    const bool tempoOk = std::abs(after.getBpmAtBeat(0.0) - 100.0) <= 0.5
                         && std::abs(after.getBpmAtBeat(16.0) - 120.0) <= 2.0
                         && std::abs(after.getBpmAtBeat(31.9) - 140.0) <= 2.0
                         && std::abs(after.getBpmAtBeat(32.05) - 120.0) <= 0.5
                         && after.getBpmAtBeat(31.9) >= after.getBpmAtBeat(31.5);

    check("F101-3 a ramp that ends in another tempo stops at its own",
          result.ok && tempoOk
              && undoRedoRestoresWithMap(edit, pc, beforeText, beforeMap, afterText, afterMap));
}

void testSectionCutOutOfLongRampKeepsRising(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    TempoMapController map(edit);
    map.setTempoAtBeat(0.0, 100.0, 0.0f);
    map.setTempoAtBeat(80.0, 180.0, TempoMapController::kStepCurve);

    struct Probe {
        int markerId = 0;
        double offset = 0.0;
        double oldBpm = 0.0;
    };
    std::vector<Probe> probes;
    const auto oldSections = ArrangementController::getSections(edit);
    for (const auto& section : oldSections) {
        for (double offset = 0.0; offset < section.endBeat - section.startBeat - 1.0e-6;
             offset += 2.0) {
            Probe probe;
            probe.markerId = section.markerId;
            probe.offset = offset;
            probe.oldBpm = map.getBpmAtBeat(section.startBeat + offset);
            probes.push_back(probe);
        }
    }

    const auto beforeText = canonicalText(edit, pc);
    const auto beforeMap = tempoMapText(edit);
    const auto result = ArrangementController::moveSection(edit, pc, fixture.chorusId,
                                                           fixture.verseId);
    const auto afterText = canonicalText(edit, pc);
    const auto afterMap = tempoMapText(edit);

    TempoMapController after(edit);
    const auto newSections = ArrangementController::getSections(edit);
    bool tempoOk = !probes.empty();
    for (const auto& probe : probes) {
        double newStart = 0.0;
        bool found = false;
        for (const auto& section : newSections) {
            if (section.markerId == probe.markerId) {
                newStart = section.startBeat;
                found = true;
            }
        }
        if (!found || std::abs(after.getBpmAtBeat(newStart + probe.offset) - probe.oldBpm) > 2.0)
            tempoOk = false;
    }

    check("F101-4 a section cut out of a long ramp keeps rising",
          result.ok && tempoOk
              && undoRedoRestoresWithMap(edit, pc, beforeText, beforeMap, afterText, afterMap));
}

void testRampAcrossUntouchedEdgesGainsNoPoints(AudioSession& session, const CheckFn& check)
{
    ArrangementFixture fixture(session.getEngine());
    auto& edit = fixture.edit();
    auto& pc = fixture.project();

    TempoMapController map(edit);
    map.setTempoAtBeat(0.0, 100.0, 0.0f);
    map.setTempoAtBeat(80.0, 180.0, TempoMapController::kStepCurve);

    const auto beforePoints = map.getTempoPoints();
    const auto beforeText = canonicalText(edit, pc);
    const auto beforeMap = tempoMapText(edit);
    const auto result = ArrangementController::insertSection(edit, pc, 0, 16.0);
    const auto afterText = canonicalText(edit, pc);
    const auto afterMap = tempoMapText(edit);

    TempoMapController after(edit);
    std::vector<TempoMapController::TempoPoint> beforeUpToChorusEnd;
    for (const auto& point : beforePoints)
        if (point.startBeat <= 80.0 + 1.0e-6)
            beforeUpToChorusEnd.push_back(point);
    std::vector<TempoMapController::TempoPoint> afterUpToChorusEnd;
    for (const auto& point : after.getTempoPoints())
        if (point.startBeat <= 80.0 + 1.0e-6)
            afterUpToChorusEnd.push_back(point);

    bool pointsOk = beforeUpToChorusEnd.size() == afterUpToChorusEnd.size()
                    && !beforeUpToChorusEnd.empty();
    if (pointsOk) {
        for (std::size_t i = 0; i < beforeUpToChorusEnd.size(); ++i) {
            const auto& a = beforeUpToChorusEnd[i];
            const auto& b = afterUpToChorusEnd[i];
            if (std::abs(a.startBeat - b.startBeat) > 1.0e-4
                || std::abs(a.bpm - b.bpm) > 1.0e-4
                || std::abs(a.curve - b.curve) > 1.0e-6f) {
                pointsOk = false;
            }
        }
    }

    check("F101-5 a ramp across untouched edges gains no points",
          result.ok && pointsOk
              && undoRedoRestoresWithMap(edit, pc, beforeText, beforeMap, afterText, afterMap));
}

} // namespace

void runArrangementSelfTests(AudioSession& session, const CheckFn& check)
{
    testMoveChorusBeforeVerse(session, check);
    testCopyChorusToEnd(session, check);
    testDeleteVerseInTwoPresses(session, check);
    testRefusalsLeaveProjectUnchanged(session, check);
    testCopySectionWithTakeFolder(session, check);
    testRestTrack(session, check);
    testTakesAcrossSectionEdges(session, check);
    testCopyBars(session, check);
    testUndoAndRedoRestoreCanonicalText(session, check);

    const auto insertBefore = testInsertBeforeChorus(session, check);
    const auto insertAfter = testInsertAfterLast(session, check);
    const auto doubleVerse = testDoubleVerse(session, check);
    const auto splitVerse = testSplitVerse(session, check);
    const auto automation = testAutomationFollowsMusic(session, check);
    juce::ignoreUnused(insertAfter);

    check("A2-6 undo and redo restore the exact project after insert, double, split and automation edits",
          insertBefore.undoOk && doubleVerse.undoOk && splitVerse.undoOk && automation.undoOk);

    testSectionClickSelection(session, check);
    testSectionDragMove(session, check);
    testSectionAltDragCopy(session, check);
    testSectionDeleteKey(session, check);
    testSectionContextMenu(session, check);
    testSectionProtectedDrag(session, check);
    testSectionCommands(session, check);

    testMovedSectionCarriesTempoMap(session, check);
    testDeletedSectionCarriesSignature(session, check);
    testCopiedSectionKeepsSameTempo(session, check);
    testPlainMapStaysUntouched(session, check);
    testUndoRedoRestoreTempoMapAndProject(session, check);
    testFrozenTrackRefusesSectionEdits(session, check);
    testRampInsideMovedSectionKeepsEnd(session, check);
    testRampEndingInAnotherTempoStopsAtItsOwn(session, check);
    testSectionCutOutOfLongRampKeepsRising(session, check);
    testRampAcrossUntouchedEdgesGainsNoPoints(session, check);
}

} // namespace kantus::tests
