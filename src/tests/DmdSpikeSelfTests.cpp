#include "tests/DmdSpikeSelfTests.h"

#include "dsp/KitPadFilterPlugin.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AppPaths.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/DrumMachineKitController.h"
#include "engine/ExportController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/RecordController.h"

#include <tracktion_engine/testing/tracktion_EnginePlayer.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

std::vector<KitPad> makeTestPads()
{
    return {
        KitPad{36, "Kick", 0, DrumPiece::kick},
        KitPad{38, "Snare", 0, DrumPiece::snare},
        KitPad{42, "Closed Hat", 1, DrumPiece::hatClosed},
        KitPad{46, "Open Hat", 1, DrumPiece::hatOpen}
    };
}

const std::vector<int> kExpectedNotes { 36, 38, 42, 46 };
const std::vector<int> kExpectedChokes { 0, 0, 1, 1 };

QuickSamplerPlugin* findSampler(te::Track& track)
{
    for (auto* plugin : track.pluginList)
        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin))
            return sampler;

    return nullptr;
}

// Pad notes and choke groups in kit order, for comparing a kit before and after a save.
void collectPadData(const te::FolderTrack& kit, std::vector<int>& notes, std::vector<int>& chokes, int& samplerCount)
{
    notes.clear();
    chokes.clear();
    samplerCount = 0;

    for (auto* pad : DrumMachineKitController::findPadTracks(kit)) {
        notes.push_back(DrumMachineKitController::getPadNote(*pad));
        chokes.push_back(DrumMachineKitController::getChokeGroup(*pad));

        if (findSampler(*pad) != nullptr)
            ++samplerCount;
    }
}

// Structure, tags, Drummer retarget and the kit DrumMap, all on one fresh temporary edit.
void testStructureAndRetarget(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();

    const auto badNotes = std::vector<KitPad> { KitPad{36, "A"}, KitPad{36, "B"} };
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: duplicate pad notes are refused",
          DrumMachineKitController::createKit(*edit, "Bad Kit", badNotes) == nullptr);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: empty pad list is refused",
          DrumMachineKitController::createKit(*edit, "Empty Kit", {}) == nullptr);

    auto* kit = DrumMachineKitController::createKit(*edit, "Test Kit", makeTestPads());
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit folder is tagged as a kit",
          kit != nullptr && DrumMachineKitController::isKitFolder(kit));

    if (kit == nullptr)
        return;

    auto* conductor = DrumMachineKitController::findConductor(*kit);
    const auto pads = DrumMachineKitController::findPadTracks(*kit);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit has a conductor and four pad tracks",
          conductor != nullptr && pads.size() == kExpectedNotes.size() && conductor->getParentFolderTrack() == kit);

    std::vector<int> notes;
    std::vector<int> chokes;
    int samplerCount = 0;
    collectPadData(*kit, notes, chokes, samplerCount);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: pads keep their notes in kit order",
          notes == kExpectedNotes);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: pads keep their choke groups",
          chokes == kExpectedChokes);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: every pad has a Quick Sampler",
          samplerCount == static_cast<int>(kExpectedNotes.size()));
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: a pad finds its kit",
          !pads.empty() && DrumMachineKitController::findKitForTrack(*pads[1]) == kit);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit folder resolves to conductor",
          DrumMachineKitController::resolveDrummerTarget(*kit) == conductor);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: pad resolves to conductor",
          !pads.empty() && DrumMachineKitController::resolveDrummerTarget(*pads[0]) == conductor);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: conductor resolves to itself",
          DrumMachineKitController::resolveDrummerTarget(*conductor) == conductor);

    auto* plain = te::getAudioTracks(*edit).getFirst();
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: a track outside the kit resolves to itself",
          plain != nullptr && plain != conductor && DrumMachineKitController::resolveDrummerTarget(*plain) == plain);

    const auto map = DrumMachineKitController::buildKitDrumMap(*kit);
    bool mapHasNotes = map.getEntries().size() == kExpectedNotes.size();
    for (int note : kExpectedNotes)
        mapHasNotes = mapHasNotes && map.containsNote(note);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit map lists the pad notes",
          mapHasNotes);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit map resolves Drummer roles to pad notes",
          map.noteFor(DrumPiece::kick) == 36 && map.noteFor(DrumPiece::snare) == 38
              && map.noteFor(DrumPiece::hatOpen) == 46);
}

// createKit is one undo step, and the kit survives a bundle save and reload with its roles, notes and choke groups.
void testSaveReloadAndUndo(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    ProjectController pc(session.getEngine(), *edit);
    edit->getUndoManager().clearUndoHistory();

    const auto tracksBefore = te::getAllTracks(*edit).size();
    const auto tracksWithKit = tracksBefore + 2 + static_cast<int>(kExpectedNotes.size()); // folder, conductor, pads

    auto* kit = DrumMachineKitController::createKit(*edit, "Undo Kit", makeTestPads());
    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: kit adds its folder, conductor and pads",
          kit != nullptr && te::getAllTracks(*edit).size() == tracksWithKit);

    edit->getUndoManager().undo();
    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: one undo removes the whole kit",
          te::getAllTracks(*edit).size() == tracksBefore && DrumMachineKitController::findKitFolders(*edit).empty());

    edit->getUndoManager().redo();
    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: redo restores the whole kit",
          te::getAllTracks(*edit).size() == tracksWithKit && DrumMachineKitController::findKitFolders(*edit).size() == 1);

    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusDmdSpike_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();
    const auto bundleDir = tempDir.getChildFile("Bundle");

    const bool saved = pc.saveProjectBundle(bundleDir);
    std::unique_ptr<te::Edit> loaded;
    if (saved)
        loaded = pc.loadProjectBundle(bundleDir);

    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: kit survives a bundle save and reload",
          loaded != nullptr);

    if (loaded != nullptr) {
        const auto kits = DrumMachineKitController::findKitFolders(*loaded);
        check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: one kit folder after reload",
              kits.size() == 1);

        if (kits.size() == 1) {
            const auto& reloaded = *kits.front();
            std::vector<int> notes;
            std::vector<int> chokes;
            int samplerCount = 0;
            collectPadData(reloaded, notes, chokes, samplerCount);

            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: conductor role survives reload",
                  DrumMachineKitController::findConductor(reloaded) != nullptr);
            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: pad notes survive reload",
                  notes == kExpectedNotes);
            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: pad choke groups survive reload",
                  chokes == kExpectedChokes);
            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: pad samplers survive reload",
                  samplerCount == static_cast<int>(kExpectedNotes.size()));
        }
    }

    tempDir.deleteRecursively();
}

//==============================================================================
// Offline render checks (round 2). The pad source plugin reads the conductor from the Edit model, so a
// te::Renderer export must split the conductor's notes between the pad tracks.

constexpr double kRenderSampleRate = 48000.0;
constexpr double kAudibleDb = -30.0;
constexpr double kSilentDb = -80.0;
constexpr int kTestVelocity = 100;

struct TestNote {
    int note = 36;
    double startSeconds = 0.0;
    double lengthSeconds = 0.2;
};

// Track MIDI is delivered through a bus that is ready from the second block, so a note at
// exactly 0 s would be missed. The render tests start their notes just after the first block.
constexpr double kRenderLeadSeconds = 0.1;

// Lets the asynchronous pad snapshots and the Edit's own updates run before a render.
void pumpMessageThread()
{
    for (int i = 0; i < 6; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
}

// A steady tone for a pad sample. Each pad gets its own pitch so the stems are easy to tell apart.
juce::AudioBuffer<float> makeToneBuffer(double seconds, int padNote)
{
    const int numSamples = static_cast<int>(kRenderSampleRate * seconds);
    const double frequency = 220.0 + 3.0 * static_cast<double>(padNote);
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const double phase = juce::MathConstants<double>::twoPi * frequency * static_cast<double>(i) / kRenderSampleRate;
        const auto sample = static_cast<float>(0.5 * std::sin(phase));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    return buffer;
}

// Puts the notes on one MIDI clip at the start of the conductor, timed with the edit's tempo map.
bool addConductorNotes(te::Edit& edit, te::AudioTrack& conductor, const std::vector<TestNote>& notes, double clipEndSeconds)
{
    auto clip = conductor.insertMIDIClip("Drummer",
                                         te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                       te::TimePosition::fromSeconds(clipEndSeconds)),
                                         nullptr);
    if (clip == nullptr)
        return false;

    auto& undo = edit.getUndoManager();
    const auto& tempo = edit.tempoSequence;

    for (const auto& note : notes) {
        const double startBeat = tempo.toBeats(te::TimePosition::fromSeconds(note.startSeconds)).inBeats();
        const double endBeat = tempo.toBeats(te::TimePosition::fromSeconds(note.startSeconds + note.lengthSeconds)).inBeats();

        clip->getSequence().addNote(note.note,
                                    te::BeatPosition::fromBeats(startBeat),
                                    te::BeatDuration::fromBeats(endBeat - startBeat),
                                    kTestVelocity,
                                    0,
                                    &undo);
    }

    return true;
}

// A kit with a tone on every pad and the notes on the conductor. Returns nullptr when a step fails.
te::FolderTrack* buildRenderKit(te::Edit& edit, const std::vector<KitPad>& pads, const std::vector<TestNote>& notes,
                                double clipEndSeconds, double toneSeconds)
{
    auto* kit = DrumMachineKitController::createKit(edit, "Render Kit", pads);
    if (kit == nullptr)
        return nullptr;

    auto* conductor = DrumMachineKitController::findConductor(*kit);
    std::vector<TestNote> shifted;

    for (auto note : notes) {
        note.startSeconds += kRenderLeadSeconds;
        shifted.push_back(note);
    }

    if (conductor == nullptr
        || !addConductorNotes(edit, *conductor, shifted, clipEndSeconds + kRenderLeadSeconds))
        return nullptr;

    for (auto* pad : DrumMachineKitController::findPadTracks(*kit)) {
        const int padNote = DrumMachineKitController::getPadNote(*pad);
        if (auto* sampler = findSampler(*pad))
            sampler->setSampleForTest(makeToneBuffer(toneSeconds, padNote), kRenderSampleRate, padNote);
    }

    pumpMessageThread();
    return kit;
}

te::AudioTrack* findPadWithNote(te::FolderTrack& kit, int note)
{
    for (auto* pad : DrumMachineKitController::findPadTracks(kit))
        if (DrumMachineKitController::getPadNote(*pad) == note)
            return pad;

    return nullptr;
}

// Peak level in dBFS of a rendered file between two times, or nullopt when the file cannot be read.
std::optional<double> windowPeakDb(const juce::File& file, double startSeconds, double endSeconds)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
        return std::nullopt;

    const auto total = reader->lengthInSamples;
    const auto first = juce::jlimit<juce::int64>(0, total,
                                                 static_cast<juce::int64>(std::floor(startSeconds * reader->sampleRate)));
    const auto last = juce::jlimit<juce::int64>(0, total,
                                                static_cast<juce::int64>(std::ceil(endSeconds * reader->sampleRate)));
    const int count = static_cast<int>(last - first);
    if (count <= 0)
        return std::nullopt;

    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), count);
    buffer.clear();
    if (!reader->read(&buffer, 0, count, first, true, reader->numChannels > 1))
        return std::nullopt;

    const auto peak = static_cast<double>(buffer.getMagnitude(0, count));
    return 20.0 * std::log10(std::max(peak, 1.0e-9));
}

std::optional<double> peakOf(const std::optional<juce::File>& file, double startSeconds, double endSeconds)
{
    return file.has_value() ? windowPeakDb(*file,
                                           startSeconds + kRenderLeadSeconds,
                                           endSeconds + kRenderLeadSeconds)
                            : std::nullopt;
}

bool audibleAt(const std::optional<double>& db)
{
    return db.has_value() && *db > kAudibleDb;
}

bool silentAt(const std::optional<double>& db)
{
    return db.has_value() && *db < kSilentDb;
}

juce::String dbText(const std::optional<double>& db)
{
    return db.has_value() ? juce::String(*db, 1) + " dB" : juce::String("no render");
}

// The measured level goes into the check name on failure, so a PC run shows why it failed.
void checkAudible(const CheckFn& check, const juce::String& name, const std::optional<double>& db)
{
    const bool ok = audibleAt(db);
    check(ok ? name : name + ": measured " + dbText(db) + ", need above " + juce::String(kAudibleDb, 0) + " dB", ok);
}

void checkSilent(const CheckFn& check, const juce::String& name, const std::optional<double>& db)
{
    const bool ok = silentAt(db);
    check(ok ? name : name + ": measured " + dbText(db) + ", need below " + juce::String(kSilentDb, 0) + " dB", ok);
}

// Renders the first seconds of the edit with its current mute, solo and fader state.
std::optional<juce::File> renderFirstSeconds(te::Edit& edit, double seconds, const juce::File& dir, const juce::String& name)
{
    ExportController exporter(edit);
    ExportSettings settings;
    settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(seconds));

    const auto file = dir.getChildFile(name);
    const auto outcome = exporter.exportTo(file, settings);
    if (!outcome.success || !file.existsAsFile())
        return std::nullopt;

    return file;
}

// Conductor notes 36 at 0.0 s and 38 at 1.0 s. Muting one pad silences only its own notes.
void testConductorMidiSplitsToPadTracks(AudioSession& session, const CheckFn& check, const juce::File& dir)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();

    const std::vector<KitPad> pads { KitPad{36, "Kick", 0, DrumPiece::kick}, KitPad{38, "Snare", 0, DrumPiece::snare} };
    const std::vector<TestNote> notes { TestNote{36, 0.0, 0.2}, TestNote{38, 1.0, 0.2} };
    auto* kit = buildRenderKit(*edit, pads, notes, 1.5, 0.5);
    check("DmdSpike_ConductorMidiSplitsToSeparatePadChildTracks: the kit and its conductor notes are built", kit != nullptr);
    if (kit == nullptr)
        return;

    auto* kick = findPadWithNote(*kit, 36);
    auto* snare = findPadWithNote(*kit, 38);
    check("DmdSpike_ConductorMidiSplitsToSeparatePadChildTracks: both pads 36 and 38 exist", kick != nullptr && snare != nullptr);
    if (kick == nullptr || snare == nullptr)
        return;

    snare->setMute(true);
    const auto withoutSnare = renderFirstSeconds(*edit, 1.5, dir, "Split_NoSnare.wav");
    snare->setMute(false);

    kick->setMute(true);
    const auto withoutKick = renderFirstSeconds(*edit, 1.5, dir, "Split_NoKick.wav");
    kick->setMute(false);

    checkAudible(check, "DmdSpike_ConductorMidiSplitsToSeparatePadChildTracks: pad 36 sounds at 0.0 s while pad 38 is muted",
          peakOf(withoutSnare, 0.0, 0.1));
    checkSilent(check, "DmdSpike_ConductorMidiSplitsToSeparatePadChildTracks: pad 38 is silent at 1.0 s while it is muted",
          peakOf(withoutSnare, 1.0, 1.1));
    checkAudible(check, "DmdSpike_ConductorMidiSplitsToSeparatePadChildTracks: pad 38 sounds at 1.0 s while pad 36 is muted",
          peakOf(withoutKick, 1.0, 1.1));
    checkSilent(check, "DmdSpike_ConductorMidiSplitsToSeparatePadChildTracks: pad 36 is silent at 0.0 s while it is muted",
          peakOf(withoutKick, 0.0, 0.1));
}

// Pads 42 and 46 share a choke group. 46 starts at 0.0 s and 42 at 0.3 s, with 42 muted, so pad 46 must
// be choked by the conductor note of 42 and not by audio from pad 42's own track.
void testChokeGroupFades(AudioSession& session, const CheckFn& check, const juce::File& dir)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();

    const std::vector<KitPad> pads { KitPad{42, "Closed Hat", 1, DrumPiece::hatClosed},
                                     KitPad{46, "Open Hat", 1, DrumPiece::hatOpen} };
    const std::vector<TestNote> notes { TestNote{46, 0.0, 1.0}, TestNote{42, 0.3, 0.2} };
    auto* kit = buildRenderKit(*edit, pads, notes, 1.0, 1.0);
    check("DmdSpike_ChokeGroupFadesOutPadOnSeparateChildTrack: the choke kit and its conductor notes are built", kit != nullptr);
    if (kit == nullptr)
        return;

    auto* closed = findPadWithNote(*kit, 42);
    if (closed == nullptr)
        return;

    closed->setMute(true);
    const auto file = renderFirstSeconds(*edit, 0.6, dir, "Choke_ClosedMuted.wav");
    closed->setMute(false);

    const auto before = peakOf(file, 0.195, 0.205); // pad 46 at 0.2 s, while it rings
    const auto after = peakOf(file, 0.320, 0.330);  // pad 46 from 20 ms after pad 42 starts

    checkAudible(check, "DmdSpike_ChokeGroupFadesOutPadOnSeparateChildTrack: pad 46 sounds at 0.2 s while pad 42 is muted",
          before);
    const bool choked = before.has_value() && after.has_value() && *after <= *before - 40.0;
    check("DmdSpike_ChokeGroupFadesOutPadOnSeparateChildTrack: pad 46 is at least 40 dB lower 20 ms after pad 42 starts"
              + juce::String(choked ? "" : ": before " + dbText(before) + ", after " + dbText(after)),
          choked);
}

// Kick and snare notes with per-pad fader, mute and solo. Each control moves only its own pad.
void testFaderMuteSolo(AudioSession& session, const CheckFn& check, const juce::File& dir)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();

    const std::vector<KitPad> pads { KitPad{36, "Kick", 0, DrumPiece::kick}, KitPad{38, "Snare", 0, DrumPiece::snare} };
    const std::vector<TestNote> notes { TestNote{36, 0.0, 0.2}, TestNote{38, 1.0, 0.2} };
    auto* kit = buildRenderKit(*edit, pads, notes, 1.5, 0.5);
    if (kit == nullptr) {
        check("DmdSpike_PerPadFxFaderMuteSoloStayIndependentAndSumToFolder: the fader kit is built", false);
        return;
    }

    auto* kick = findPadWithNote(*kit, 36);
    auto* snare = findPadWithNote(*kit, 38);
    if (kick == nullptr || snare == nullptr || kick->getVolumePlugin() == nullptr || snare->getVolumePlugin() == nullptr) {
        check("DmdSpike_PerPadFxFaderMuteSoloStayIndependentAndSumToFolder: both pads have a fader", false);
        return;
    }

    const auto base = renderFirstSeconds(*edit, 1.5, dir, "Fader_Base.wav");
    const auto kickBase = peakOf(base, 0.0, 0.1);
    const auto snareBase = peakOf(base, 1.0, 1.1);

    snare->getVolumePlugin()->setVolumeDb(-12.0f);
    const auto lowered = renderFirstSeconds(*edit, 1.5, dir, "Fader_SnareDown12.wav");
    snare->getVolumePlugin()->setVolumeDb(0.0f);

    const auto kickLowered = peakOf(lowered, 0.0, 0.1);
    const auto snareLowered = peakOf(lowered, 1.0, 1.1);

    const bool snareDown = snareBase.has_value() && snareLowered.has_value()
                           && std::abs((*snareLowered - *snareBase) + 12.0) <= 1.5;
    const bool kickSame = kickBase.has_value() && kickLowered.has_value() && std::abs(*kickLowered - *kickBase) <= 0.5;
    check("DmdSpike_PerPadFxFaderMuteSoloStayIndependentAndSumToFolder: lowering the snare fader 12 dB lowers the snare notes by about 12 dB"
              + juce::String(snareDown ? "" : ": snare " + dbText(snareBase) + " then " + dbText(snareLowered)),
          snareDown);
    check("DmdSpike_PerPadFxFaderMuteSoloStayIndependentAndSumToFolder: lowering the snare fader leaves the kick notes unchanged"
              + juce::String(kickSame ? "" : ": kick " + dbText(kickBase) + " then " + dbText(kickLowered)),
          kickSame);

    kick->setSolo(true);
    const auto solo = renderFirstSeconds(*edit, 1.5, dir, "Fader_KickSolo.wav");
    kick->setSolo(false);

    checkAudible(check, "DmdSpike_PerPadFxFaderMuteSoloStayIndependentAndSumToFolder: soloing the kick renders the kick notes",
          peakOf(solo, 0.0, 0.1));
    checkSilent(check, "DmdSpike_PerPadFxFaderMuteSoloStayIndependentAndSumToFolder: soloing the kick silences the snare notes",
          peakOf(solo, 1.0, 1.1));
}

// Soloing one pad keeps the conductor feeding it. Soloing an unrelated track, or muting the
// conductor or the kit folder, still silences the whole kit.
void testConductorAudibility(AudioSession& session, const CheckFn& check, const juce::File& dir)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(session.getEngine(), *edit);

    const std::vector<KitPad> pads { KitPad{36, "Kick", 0, DrumPiece::kick}, KitPad{38, "Snare", 0, DrumPiece::snare} };
    const std::vector<TestNote> notes { TestNote{36, 0.0, 0.2}, TestNote{38, 1.0, 0.2} };
    auto* kit = buildRenderKit(*edit, pads, notes, 1.5, 0.5);
    check("DmdSpike_ConductorSoloIsolate: the audibility kit is built", kit != nullptr);
    if (kit == nullptr)
        return;

    auto* conductor = DrumMachineKitController::findConductor(*kit);
    auto* kick = findPadWithNote(*kit, 36);
    auto* snare = findPadWithNote(*kit, 38);
    te::AudioTrack* other = nullptr;

    for (auto* track : te::getAudioTracks(*edit))
        if (track != conductor && DrumMachineKitController::findKitForTrack(*track) == nullptr)
            other = track;

    check("DmdSpike_ConductorSoloIsolate: the kit has a conductor, two pads and an unrelated track",
          conductor != nullptr && kick != nullptr && snare != nullptr && other != nullptr);
    if (conductor == nullptr || kick == nullptr || snare == nullptr || other == nullptr)
        return;

    kick->setSolo(true);
    const auto padSolo = renderFirstSeconds(*edit, 1.5, dir, "Audibility_PadSolo.wav");
    kick->setSolo(false);

    checkAudible(check, "DmdSpike_ConductorSoloIsolate: a soloed pad still gets its conductor notes",
          peakOf(padSolo, 0.0, 0.1));
    checkSilent(check, "DmdSpike_ConductorSoloIsolate: the other pad stays silent under that solo",
          peakOf(padSolo, 1.0, 1.1));

    other->setSolo(true);
    const auto otherSolo = renderFirstSeconds(*edit, 1.5, dir, "Audibility_OtherSolo.wav");
    other->setSolo(false);

    checkSilent(check, "DmdSpike_ConductorSoloIsolate: soloing an unrelated track silences the kick",
          peakOf(otherSolo, 0.0, 0.1));
    checkSilent(check, "DmdSpike_ConductorSoloIsolate: soloing an unrelated track silences the snare",
          peakOf(otherSolo, 1.0, 1.1));

    // Soloing the conductor is soloing the kit folder: the whole kit plays.
    projects.setTrackSoloed(*conductor, true);
    const auto conductorSolo = renderFirstSeconds(*edit, 1.5, dir, "Audibility_ConductorSolo.wav");
    check("DmdSpike_ConductorSoloIsolate: the conductor's solo lands on the kit folder",
          kit->isSolo(false) && !conductor->isSolo(false) && projects.isTrackSoloed(*conductor));
    projects.setTrackSoloed(*conductor, false);
    // The app treats a soloed conductor as the folder's solo, so this render is the folder solo.
    checkAudible(check, "DmdSpike_ConductorSoloIsolate: soloing the conductor plays the kick",
          peakOf(conductorSolo, 0.0, 0.1));
    checkAudible(check, "DmdSpike_ConductorSoloIsolate: soloing the conductor plays the snare",
          peakOf(conductorSolo, 1.0, 1.1));

    projects.setTrackMuted(*conductor, true);
    const auto conductorMuted = renderFirstSeconds(*edit, 1.5, dir, "Audibility_ConductorMuted.wav");
    check("DmdSpike_ConductorSoloIsolate: the conductor's mute lands on the kit folder",
          projects.isTrackMuted(*conductor) && kit->isMuted(false) && !conductor->isMuted(false));
    projects.setTrackMuted(*conductor, false);

    checkSilent(check, "DmdSpike_ConductorSoloIsolate: muting the conductor silences the kick",
          peakOf(conductorMuted, 0.0, 0.1));
    checkSilent(check, "DmdSpike_ConductorSoloIsolate: muting the conductor silences the snare",
          peakOf(conductorMuted, 1.0, 1.1));

    projects.setTrackMuted(*kit, true);
    const auto folderMuted = renderFirstSeconds(*edit, 1.5, dir, "Audibility_FolderMuted.wav");
    projects.setTrackMuted(*kit, false);

    checkSilent(check, "DmdSpike_ConductorSoloIsolate: muting the kit folder silences the kick",
          peakOf(folderMuted, 0.0, 0.1));
    checkSilent(check, "DmdSpike_ConductorSoloIsolate: muting the kit folder silences the snare",
          peakOf(folderMuted, 1.0, 1.1));
}

// Audit32 5.5: stem export writes a file per pad even though pads have no clips, and leaves out
// the conductor, which carries only MIDI.
void testStemExport(AudioSession& session, const CheckFn& check, const juce::File& dir)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();

    const std::vector<KitPad> pads { KitPad{36, "Kick", 0, DrumPiece::kick}, KitPad{38, "Snare", 0, DrumPiece::snare} };
    const std::vector<TestNote> notes { TestNote{36, 0.0, 0.2}, TestNote{38, 1.0, 0.2} };
    auto* kit = buildRenderKit(*edit, pads, notes, 1.5, 0.5);
    check("Audit32 5.5 the stem kit is built", kit != nullptr);
    if (kit == nullptr)
        return;

    ExportController exporter(*edit);
    ExportSettings settings;
    settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(1.5));

    const auto folder = dir.getChildFile("Stems");
    const auto outcome = exporter.exportStems(folder, settings);
    check("Audit32 5.5 stem export succeeds: " + outcome.error, outcome.success);

    std::optional<juce::File> kickStem;
    std::optional<juce::File> snareStem;

    for (const auto& file : outcome.files) {
        const auto name = file.getFileName();
        if (name.containsIgnoreCase("Kick"))
            kickStem = file;
        else if (name.containsIgnoreCase("Snare"))
            snareStem = file;
    }

    check("Audit32 5.5 stem export writes one file per pad and skips the silent conductor",
          outcome.files.size() == 2 && kickStem.has_value() && snareStem.has_value());
    checkAudible(check, "Audit32 5.5 the kick stem carries the kick note", peakOf(kickStem, 0.0, 0.1));
    checkAudible(check, "Audit32 5.5 the snare stem carries the snare note", peakOf(snareStem, 1.0, 1.1));
}

// The full kit renders, and each pad renders alone (soloed) only where its own note plays.
void testFullKitAndPadStems(AudioSession& session, const CheckFn& check, const juce::File& dir)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();

    const std::vector<KitPad> pads { KitPad{36, "Kick", 0, DrumPiece::kick}, KitPad{38, "Snare", 0, DrumPiece::snare} };
    const std::vector<TestNote> notes { TestNote{36, 0.0, 0.2}, TestNote{38, 1.0, 0.2} };
    auto* kit = buildRenderKit(*edit, pads, notes, 1.5, 0.5);
    check("DmdSpike_OfflineExportRendersFullKitAndIndividualPadStems: the kit and its conductor notes are built", kit != nullptr);
    if (kit == nullptr)
        return;

    auto* kick = findPadWithNote(*kit, 36);
    auto* snare = findPadWithNote(*kit, 38);
    if (kick == nullptr || snare == nullptr)
        return;

    const auto full = renderFirstSeconds(*edit, 1.5, dir, "Full_Kit.wav");
    checkAudible(check, "DmdSpike_OfflineExportRendersFullKitAndIndividualPadStems: full kit render is audible at the kick note",
          peakOf(full, 0.0, 0.1));
    checkAudible(check, "DmdSpike_OfflineExportRendersFullKitAndIndividualPadStems: full kit render is audible at the snare note",
          peakOf(full, 1.0, 1.1));

    // ExportController::exportStems skips tracks without clips, and pads have none, so a pad stem is the
    // edit rendered with only that pad soloed.
    kick->setSolo(true);
    const auto kickStem = renderFirstSeconds(*edit, 1.5, dir, "Stem_36.wav");
    kick->setSolo(false);

    snare->setSolo(true);
    const auto snareStem = renderFirstSeconds(*edit, 1.5, dir, "Stem_38.wav");
    snare->setSolo(false);

    checkAudible(check, "DmdSpike_OfflineExportRendersFullKitAndIndividualPadStems: kick stem is audible at 0.0 s",
          peakOf(kickStem, 0.0, 0.1));
    checkSilent(check, "DmdSpike_OfflineExportRendersFullKitAndIndividualPadStems: kick stem is silent at 1.0 s",
          peakOf(kickStem, 1.0, 1.1));
    checkSilent(check, "DmdSpike_OfflineExportRendersFullKitAndIndividualPadStems: snare stem is silent at 0.0 s",
          peakOf(snareStem, 0.0, 0.1));
    checkAudible(check, "DmdSpike_OfflineExportRendersFullKitAndIndividualPadStems: snare stem is audible at 1.0 s",
          peakOf(snareStem, 1.0, 1.1));
}

void runPadRenderTests(AudioSession& session, const CheckFn& check)
{
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("KantusDmdSpikeRender_" + juce::String(juce::Time::currentTimeMillis()));
    dir.createDirectory();

    testConductorMidiSplitsToPadTracks(session, check, dir);
    testChokeGroupFades(session, check, dir);
    testFaderMuteSolo(session, check, dir);
    testConductorAudibility(session, check, dir);
    testFullKitAndPadStems(session, check, dir);
    testStemExport(session, check, dir);

    dir.deleteRecursively();
}

// Audit32 5.1: a track's saved MIDI input renders offline, and again after a save and reload.
void testTrackMidiInOfflineRender(AudioSession& session, const CheckFn& check)
{
    const auto temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusAudit51_"
                                        + juce::String(juce::Time::currentTimeMillis()));
    temp.createDirectory();

    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(session.getEngine(), *edit);

    auto* conductor = projects.addAudioTrack("Audit32 5.1 Conductor");
    auto* pad = projects.addAudioTrack("Audit32 5.1 Pad");
    bool built = conductor != nullptr && pad != nullptr;

    if (built) {
        const auto clipStart = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(32.0));
        const auto clipEnd = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(36.0));

        if (auto clip = conductor->insertMIDIClip("Audit32 5.1 Notes", { clipStart, clipEnd }, nullptr)) {
            clip->getSequence().addNote(36, te::BeatPosition::fromBeats(0.0),
                                        te::BeatDuration::fromBeats(1.0), 110, 1, nullptr);
        } else {
            built = false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

        if (starter != nullptr) {
            starter->setPreset(3);
            pad->pluginList.insertPlugin(plugin, -1, nullptr);
        } else {
            built = false;
        }

        auto deviceState = edit->getEditInputDevices().getInstanceStateForInputDevice(
            conductor->getMidiInputDevice());
        juce::ValueTree destination(te::IDs::INPUTDEVICEDESTINATION);
        destination.setProperty(te::IDs::targetID, pad->itemID.toVar(), nullptr);
        deviceState.appendChild(destination, nullptr);
        conductor->getMidiInputDevice().setEnabled(true);
    }

    auto silenceThenHit = [](const juce::File& file, double rangeStartSeconds,
                             double hitSeconds, double hitEndSeconds) {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

        if (reader == nullptr || reader->lengthInSamples <= 0)
            return false;

        const int count = static_cast<int>(reader->lengthInSamples);
        juce::AudioBuffer<float> buffer(juce::jmax(1, static_cast<int>(reader->numChannels)), count);

        if (! reader->read(&buffer, 0, count, 0, true, true))
            return false;

        const double rate = reader->sampleRate > 8000.0 ? reader->sampleRate : 48000.0;
        const int hitSample = juce::jlimit(0, count, static_cast<int>((hitSeconds - rangeStartSeconds) * rate));
        const int hitEndSample = juce::jlimit(0, count, static_cast<int>((hitEndSeconds - rangeStartSeconds) * rate));

        float before = 0.0f;
        float after = 0.0f;

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
            const auto* samples = buffer.getReadPointer(channel);
            before = juce::jmax(before, juce::FloatVectorOperations::findMaximum(
                                            samples, juce::jmax(0, hitSample)));
            after = juce::jmax(after, juce::FloatVectorOperations::findMaximum(
                                          samples + hitSample, juce::jmax(0, hitEndSample - hitSample)));
        }

        return before < 1.0e-4f && after > 1.0e-3f;
    };

    const te::TimeRange range(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(31.0)),
                              edit->tempoSequence.toTime(te::BeatPosition::fromBeats(33.0)));
    const auto firstFile = temp.getChildFile("first.wav");
    const bool firstRendered = built && analysis::renderRangeToWav(*edit, { pad }, false, range, firstFile);
    const bool firstOk = firstRendered && silenceThenHit(firstFile, 15.5, 16.0, 16.01);

    const auto bundle = temp.getChildFile("bundle");
    const bool saved = built && projects.saveProjectBundle(bundle);
    std::unique_ptr<te::Edit> reloaded = saved ? projects.loadProjectBundle(bundle) : nullptr;
    bool reloadOk = false;

    if (reloaded != nullptr) {
        te::AudioTrack* reloadedPad = nullptr;

        for (auto* track : te::getAudioTracks(*reloaded))
            if (track->getName() == "Audit32 5.1 Pad")
                reloadedPad = track;

        const auto secondFile = temp.getChildFile("second.wav");
        reloadOk = reloadedPad != nullptr
                   && analysis::renderRangeToWav(*reloaded, { reloadedPad }, false, range, secondFile)
                   && silenceThenHit(secondFile, 15.5, 16.0, 16.01);
    }

    check("Audit32 5.1 track MIDI routes through offline renders, including after reload",
          firstOk && reloadOk);
    temp.deleteRecursively();
}

} // namespace

// Audit32 5.2: the own-note filter, and a sibling pad's choke note turned into All Sound Off.
void testKitPadFilter(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    auto plugin = edit->getPluginCache().createNewPlugin(KitPadFilterPlugin::xmlTypeName, {});
    auto* filter = dynamic_cast<KitPadFilterPlugin*>(plugin.get());
    bool ok = filter != nullptr;

    if (filter != nullptr) {
        filter->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 512 });
        filter->setPadNote(36);

        te::MidiMessageArray midi;

        for (int note : { 36, 38, 42, 46 })
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(100)), 0.0, {});

        juce::AudioBuffer<float> buffer(2, 512);
        buffer.clear();
        const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                                  te::TimePosition::fromSeconds(512.0 / 48000.0));
        te::PluginRenderContext context(&buffer, 0, 512, &midi, 0.0, range, true, false, false, false);
        filter->applyToBuffer(context);

        const bool only36 = midi.size() == 1 && midi[0].isNoteOn() && midi[0].getNoteNumber() == 36;

        filter->setPadNote(46);
        filter->setChokeNotes({ 42 });
        te::MidiMessageArray chokeMidi;
        chokeMidi.addMidiMessage(juce::MidiMessage::noteOn(1, 42, static_cast<juce::uint8>(100)), 0.25, {});
        chokeMidi.addMidiMessage(juce::MidiMessage::noteOn(1, 46, static_cast<juce::uint8>(100)), 0.25, {});
        te::PluginRenderContext chokeContext(&buffer, 0, 512, &chokeMidi, 0.0, range, true, false, false, false);
        filter->applyToBuffer(chokeContext);

        bool choked = false;
        bool kept = false;

        for (int i = 0; i < chokeMidi.size(); ++i) {
            // A sibling's choke is CC 119 = 127, which the sampler fades over 5 ms (dsp-spec 4).
            if (chokeMidi[i].isControllerOfType(119) && chokeMidi[i].getControllerValue() == 127
                && std::abs(chokeMidi[i].getTimeStamp() - 0.25) < 1.0e-9)
                choked = true;
            if (chokeMidi[i].isNoteOn() && chokeMidi[i].getNoteNumber() == 46)
                kept = true;
            if (chokeMidi[i].isNoteOn() && chokeMidi[i].getNoteNumber() == 42)
                ok = false;
        }

        ok = ok && only36 && choked && kept;
        filter->baseClassDeinitialise();
    }

    check("Audit32 5.2 the pad filter keeps only its note and chokes on a sibling", ok);

    if (plugin != nullptr)
        plugin->deleteFromParent();
}

// Audit32 5.4: a kit plays from its conductor. Selecting, arming or monitoring a pad aims the
// live MIDI keyboard and the recording at the conductor, and the conductor's MIDI input stays on.
void testLiveMidiRouting(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(session.getEngine(), *edit);

    // Create the kit while a playback context exists, so the saved routing is picked up live.
    edit->getTransport().ensureContextAllocated();
    auto* playbackContext = edit->getCurrentPlaybackContext();
    check("Audit32 5.4 a playback context exists before the kit is made", playbackContext != nullptr);

    const std::vector<KitPad> pads { KitPad{36, "Kick", 0, DrumPiece::kick}, KitPad{38, "Snare", 0, DrumPiece::snare} };
    auto* kit = DrumMachineKitController::createKit(*edit, "Live Kit", pads);
    check("Audit32 5.4 the live kit is built", kit != nullptr);
    if (kit == nullptr)
        return;

    auto* conductor = DrumMachineKitController::findConductor(*kit);
    auto* kick = findPadWithNote(*kit, 36);
    auto* snare = findPadWithNote(*kit, 38);
    check("Audit32 5.4 the kit has a conductor and two pads",
          conductor != nullptr && kick != nullptr && snare != nullptr);
    if (conductor == nullptr || kick == nullptr || snare == nullptr)
        return;

    check("Audit32 5.4 the conductor's track MIDI device is enabled",
          conductor->getMidiInputDevice().isEnabled());

    // The saved destinations are read by the live playback context without setTarget.
    if (playbackContext != nullptr) {
        auto* instance = playbackContext->getInputFor(&conductor->getMidiInputDevice());
        const auto targets = instance != nullptr ? instance->getTargets() : juce::Array<te::EditItemID>{};
        check("Audit32 5.4 the live context routes the conductor to both pads",
              instance != nullptr && targets.contains(kick->itemID) && targets.contains(snare->itemID));
    }

    projects.prepareLiveMidiForTrack(*snare);
    check("Audit32 5.4 selecting a pad keeps the conductor's MIDI device enabled",
          conductor->getMidiInputDevice().isEnabled());

    projects.setTrackArmed(*snare, true);
    check("Audit32 5.4 arming a pad arms the conductor",
          projects.isTrackArmed(*conductor) && projects.isTrackArmed(*snare));
    projects.setTrackArmed(*snare, false);
    check("Audit32 5.4 disarming a pad disarms the conductor", !projects.isTrackArmed(*conductor));

    projects.setTrackMonitoring(*kick, true);
    check("Audit32 5.4 monitoring a pad monitors the conductor",
          projects.isTrackMonitoring(*conductor) && projects.isTrackMonitoring(*kick));
    projects.setTrackMonitoring(*kick, false);
    check("Audit32 5.4 ending pad monitoring clears the conductor", !projects.isTrackMonitoring(*conductor));

    projects.setTrackArmed(*snare, true);
    check("Audit32 5.4 arming a pad arms the conductor",
          projects.isTrackArmed(*conductor) && projects.isTrackArmed(*snare));
    projects.setTrackArmed(*snare, false);
    check("Audit32 5.4 disarming a pad disarms the conductor", !projects.isTrackArmed(*conductor));

    projects.setTrackMonitoring(*kick, true);
    check("Audit32 5.4 monitoring a pad monitors the conductor",
          projects.isTrackMonitoring(*conductor) && projects.isTrackMonitoring(*kick));
    projects.setTrackMonitoring(*kick, false);
    check("Audit32 5.4 ending pad monitoring clears the conductor", !projects.isTrackMonitoring(*conductor));

    const auto tracks = te::getAudioTracks(*edit);
    const int conductorIndex = tracks.indexOf(conductor);
    const int snareIndex = tracks.indexOf(snare);

    const auto padTarget = RecordController::resolveRecordTarget(*edit, projects, snareIndex);
    check("Audit32 5.4 recording on a selected pad records into the conductor",
          padTarget.ok() && padTarget.trackIndex == conductorIndex && padTarget.fromSelection);

    const auto otherTarget = RecordController::resolveRecordTarget(*edit, projects, 0);
    check("Audit32 5.4 recording on an ordinary track stays on that track",
          otherTarget.ok() && otherTarget.trackIndex == 0);
}

// Audit32 5.4: the real live graph plays the kit from the hosted keyboard input. Two pads on one
// conductor also exercise the single injector per device.
void testLivePlaybackInjection(const CheckFn& check)
{
    te::Engine liveEngine(AppPaths::createPropertyStorage("Kantus DMD Live Test"), nullptr, nullptr);
    PluginHostManager::registerBuiltInPluginTypes(liveEngine);

    te::test_utilities::EnginePlayer player(
        liveEngine,
        { .sampleRate = kRenderSampleRate, .blockSize = 512, .inputChannels = 1,
          .outputChannels = 2, .inputNames = {}, .outputNames = {} });

    auto edit = te::Edit::createSingleTrackEdit(liveEngine);
    edit->getUndoManager().clearUndoHistory();

    const std::vector<KitPad> pads { KitPad{36, "Kick", 0, DrumPiece::kick},
                                     KitPad{38, "Snare", 0, DrumPiece::snare} };
    auto* kit = DrumMachineKitController::createKit(*edit, "Live Play Kit", pads);
    check("Audit32 5.4 live: the kit is built", kit != nullptr);
    if (kit == nullptr)
        return;

    auto* conductor = DrumMachineKitController::findConductor(*kit);
    auto* snare = findPadWithNote(*kit, 38);
    check("Audit32 5.4 live: the kit has a conductor and the snare pad",
          conductor != nullptr && snare != nullptr);
    if (conductor == nullptr || snare == nullptr)
        return;

    for (auto* pad : DrumMachineKitController::findPadTracks(*kit)) {
        const int note = DrumMachineKitController::getPadNote(*pad);
        if (auto* sampler = findSampler(*pad))
            sampler->setSampleForTest(makeToneBuffer(0.5, note), kRenderSampleRate, note);
    }

    pumpMessageThread();

    edit->getTransport().ensureContextAllocated();
    edit->getTransport().play(false);

    te::InputDeviceInstance* hosted = nullptr;

    for (auto* instance : edit->getAllInputDevices())
        if (instance != nullptr)
            if (auto* midi = dynamic_cast<te::MidiInputDevice*>(&instance->getInputDevice()))
                if (te::HostedAudioDeviceInterface::isHostedMidiInputDevice(*midi))
                    hosted = instance;

    check("Audit32 5.4 live: the hosted MIDI input exists", hosted != nullptr);
    if (hosted == nullptr)
        return;

    const auto routed = hosted->setTarget(conductor->itemID, true, nullptr, 0);
    hosted->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::on);
    check("Audit32 5.4 live: the hosted keyboard targets the conductor", routed.has_value());

    edit->getTransport().play(false);
    pumpMessageThread();

    juce::AudioBuffer<float> input(1, 512);
    input.clear();
    juce::MidiBuffer note;
    note.addEvent(juce::MidiMessage::noteOn(1, 38, static_cast<juce::uint8>(100)), 0);

    float peak = 0.0f;

    for (int block = 0; block < 24; ++block) {
        juce::MidiBuffer midi;

        if (block == 0)
            midi = note;

        const auto output = player.process(input, midi);

        for (int channel = 0; channel < output.getNumChannels(); ++channel)
            peak = juce::jmax(peak, output.getMagnitude(channel, 0, output.getNumSamples()));
    }

    check("Audit32 5.4 live: a keyboard note reaches the snare pad through the conductor",
          peak > 0.01f);
}

void runDmdSpikeSelfTests(AudioSession& session, const CheckFn& check)
{
    testStructureAndRetarget(session, check);
    testSaveReloadAndUndo(session, check);
    runPadRenderTests(session, check);
    testTrackMidiInOfflineRender(session, check);
    testKitPadFilter(session, check);
    testLiveMidiRouting(session, check);
    testLivePlaybackInjection(check);
}

} // namespace kantus::tests
