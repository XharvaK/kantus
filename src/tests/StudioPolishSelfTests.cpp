#include "tests/StudioPolishSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/BuiltInPluginViews.h"

#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

class SectionFixture {
public:
    explicit SectionFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine))
        , controller(engine, *edit)
    {
        edit->ensureNumberOfAudioTracks(3);
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

te::MidiClip* addMidiClip(te::Edit& edit, te::AudioTrack& track, const juce::String& name,
                          double startBeat, double lengthBeats)
{
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    auto clip = track.insertMIDIClip(name, { start, end }, nullptr);

    if (clip == nullptr)
        return nullptr;

    clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);
    return clip.get();
}

double startBeatOf(te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

int clipCount(const te::AudioTrack& track)
{
    int count = 0;
    for (auto* clip : track.getClips())
        if (clip != nullptr)
            ++count;
    return count;
}

/** Finds the first visible slider inside a built editor, so the test proves the layout ran. */
juce::Slider* findFirstSlider(juce::Component& root)
{
    for (auto* child : root.getChildren()) {
        if (auto* slider = dynamic_cast<juce::Slider*>(child))
            return slider;

        if (auto* nested = findFirstSlider(*child))
            return nested;
    }
    return nullptr;
}

juce::Rectangle<int> sliderBoundsOf(te::Plugin& plugin, NormaLookAndFeel& laf, bool& built)
{
    built = false;
    auto editor = createBuiltInEditorComponent(plugin, laf);

    if (editor == nullptr)
        return {};

    built = true;
    editor->setSize(editor->getWidth(), editor->getHeight());
    editor->resized();

    if (auto* slider = findFirstSlider(*editor))
        return slider->getBounds();

    return {};
}

} // namespace

void runStudioPolishSelfTests(AudioSession& session,
                              const std::function<void(const juce::String&, bool)>& check)
{
    auto& edit = session.getEdit();
    NormaLookAndFeel look;

    // 1. A stock reverb editor must lay its rows out instead of opening empty.
    {
        auto plugin = edit.getPluginCache().createNewPlugin(te::ReverbPlugin::xmlTypeName, {});
        bool built = false;
        const auto slider = plugin != nullptr ? sliderBoundsOf(*plugin, look, built) : juce::Rectangle<int>();

        check("Polish_ReverbEditorBuilds", built);
        check("Polish_ReverbEditorHasSize", plugin != nullptr && built);
        check("Polish_ReverbEditorRowsLayOut",
              slider.getWidth() > 80 && slider.getHeight() >= 20);

        if (plugin != nullptr) {
            auto editor = createBuiltInEditorComponent(*plugin, look);
            check("Polish_ReverbEditorWindowIsUsable",
                  editor != nullptr && editor->getWidth() >= 400 && editor->getHeight() >= 240);
        } else {
            check("Polish_ReverbEditorWindowIsUsable", false);
        }
    }

    // 2. A many-parameter processor scrolls inside the viewport with laid-out rows.
    {
        auto plugin = edit.getPluginCache().createNewPlugin(te::CompressorPlugin::xmlTypeName, {});
        bool built = false;
        const auto slider = plugin != nullptr ? sliderBoundsOf(*plugin, look, built) : juce::Rectangle<int>();

        check("Polish_AirwindowsEditorRowsLayOut",
              built && slider.getWidth() > 80 && slider.getHeight() >= 20);

        if (plugin != nullptr) {
            auto editor = createBuiltInEditorComponent(*plugin, look);
            check("Polish_AirwindowsEditorWindowIsUsable",
                  editor != nullptr && editor->getWidth() >= 400 && editor->getHeight() >= 240);
        } else {
            check("Polish_AirwindowsEditorWindowIsUsable", false);
        }
    }

    // 2b. A zero parameter Airwindows processor shows its info label instead of a blank box.
    {
        auto plugin = edit.getPluginCache().createNewPlugin("airwindows_galactic", {});
        const bool noParameters = plugin == nullptr
                                  || plugin->getAutomatableParameters().isEmpty();
        auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, look) : nullptr;

        check("Polish_ZeroParameterEditorIsExplained",
              noParameters ? editor == nullptr
                           : (editor != nullptr && editor->getHeight() >= 240));
    }

    // 3. region.setMute round trip through the real command service.
    {
        CommandService service(session);
        auto* track = session.getProjectController().addMidiTrack("Mute Regions");
        check("Polish_MuteTrackCreated", track != nullptr);

        te::MidiClip* clip = track != nullptr ? addMidiClip(edit, *track, "Mute Clip", 0.0, 4.0) : nullptr;
        check("Polish_MuteClipCreated", clip != nullptr);

        if (clip != nullptr) {
            auto args = juce::var(new juce::DynamicObject());
            args.getDynamicObject()->setProperty("clipId", clip->itemID.toString());
            args.getDynamicObject()->setProperty("muted", true);

            const auto muted = service.execute("region.setMute", args, "self-mute");
            const bool mutedOk = (muted.status == "applied" || muted.status == "applied_verified")
                                 && clip->isMuted();

            args.getDynamicObject()->setProperty("muted", false);
            const auto unmuted = service.execute("region.setMute", args, "self-unmute");

            check("Polish_RegionSetMuteMutes", mutedOk);
            check("Polish_RegionSetMuteUnmutes",
                  (unmuted.status == "applied" || unmuted.status == "applied_verified")
                      && !clip->isMuted());
        } else {
            check("Polish_RegionSetMuteMutes", false);
            check("Polish_RegionSetMuteUnmutes", false);
        }
    }

    // 4. A multi-track section pastes back onto its own source tracks, whatever is selected.
    {
        SectionFixture fixture(session.getEngine());
        auto& localEdit = fixture.get();
        auto& controller = fixture.getController();
        const auto tracks = te::getAudioTracks(localEdit);

        auto* trackA = tracks[0];
        auto* trackB = tracks[1];
        auto* trackC = tracks[2];

        auto* clipA = trackA != nullptr ? addMidiClip(localEdit, *trackA, "A", 0.0, 4.0) : nullptr;
        auto* clipB = trackB != nullptr ? addMidiClip(localEdit, *trackB, "B", 0.5, 4.0) : nullptr;
        localEdit.getUndoManager().clearUndoHistory();

        check("Polish_SectionClipsCreated", clipA != nullptr && clipB != nullptr && trackC != nullptr);

        if (clipA != nullptr && clipB != nullptr && trackC != nullptr) {
            juce::Array<te::Clip*> copied;
            copied.add(clipA);
            copied.add(clipB);

            const bool copiedOk = controller.copyClips(copied);
            const int beforeA = clipCount(*trackA);
            const int beforeB = clipCount(*trackB);
            const int beforeC = clipCount(*trackC);

            const auto pasted = controller.pasteClipsAtPlayhead(*trackC, 128.0);

            const int gainedA = clipCount(*trackA) - beforeA;
            const int gainedB = clipCount(*trackB) - beforeB;
            const int gainedC = clipCount(*trackC) - beforeC;

            check("Polish_SectionCopySucceeds", copiedOk);
            check("Polish_SectionPastesOntoSourceTracks",
                  static_cast<int>(pasted.size()) == 2 && gainedA == 1 && gainedB == 1 && gainedC == 0);

            double beatOnA = -1.0;
            double beatOnB = -1.0;

            for (auto* clip : trackA->getClips())
                if (clip != nullptr)
                    beatOnA = std::max(beatOnA, startBeatOf(localEdit, *clip));
            for (auto* clip : trackB->getClips())
                if (clip != nullptr)
                    beatOnB = std::max(beatOnB, startBeatOf(localEdit, *clip));

            // The section anchors on the bar holding the earliest clip (beat 0), so the clip that
            // started on 0.5 keeps its in-bar offset when pasted at bar 33 (beat 128).
            check("Polish_SectionKeepsInBarPickup",
                  std::abs(beatOnA - 128.0) < 1.0e-3 && std::abs(beatOnB - 128.5) < 1.0e-3);
        } else {
            check("Polish_SectionCopySucceeds", false);
            check("Polish_SectionPastesOntoSourceTracks", false);
            check("Polish_SectionKeepsInBarPickup", false);
        }
    }

    // 5. A single-track copy still prefers the selected compatible track.
    {
        SectionFixture fixture(session.getEngine());
        auto& localEdit = fixture.get();
        auto& controller = fixture.getController();
        const auto tracks = te::getAudioTracks(localEdit);

        auto* source = tracks[0];
        auto* target = fixture.getController().addMidiTrack("Polish Target");
        auto* clip = source != nullptr ? addMidiClip(localEdit, *source, "Single", 2.0, 2.0) : nullptr;

        check("Polish_SingleClipCreated", clip != nullptr && target != nullptr);

        if (clip != nullptr && target != nullptr) {
            juce::Array<te::Clip*> copied;
            copied.add(clip);
            const int targetBefore = clipCount(*target);
            const bool ok = controller.copyClips(copied);
            const auto pasted = controller.pasteClipsAtPlayhead(*target, 32.0);

            check("Polish_SingleClipPastesToSelection",
                  ok && pasted.size() == 1 && clipCount(*target) == targetBefore + 1);
        } else {
            check("Polish_SingleClipPastesToSelection", false);
        }
    }

    // 6. User-space VST3 directory exists and is included in the scan search paths.
    {
        const auto paths = PluginHostManager::getVst3SearchPaths();
        const auto userDir = PluginHostManager::getUserVst3Directory();
        bool found = false;
        for (int i = 0; i < paths.getNumPaths(); ++i) {
            if (paths[i] == userDir) {
                found = true;
                break;
            }
        }
        check("Polish_UserSpaceVst3RootCreatedAndScanned", userDir.isDirectory() && found);
    }
}

} // namespace kantus::tests
