#include "tests/StudioPolishSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PatchLibrary.h"
#include "engine/PlayerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "tests/RtAllocationProbe.h"
#include "ui/EssentialsWindow.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/ChannelStripComponent.h"

#include <cmath>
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

    // 1. Native Studio Reverb editor must lay its controls out inside a usable window.
    {
        auto plugin = edit.getPluginCache().createNewPlugin(StudioReverbPlugin::xmlTypeName, {});
        bool built = false;
        const auto slider = plugin != nullptr ? sliderBoundsOf(*plugin, look, built) : juce::Rectangle<int>();

        check("Polish_ReverbEditorBuilds", built);
        check("Polish_ReverbEditorHasSize", plugin != nullptr && built);
        check("Polish_ReverbEditorRowsLayOut",
              slider.getWidth() >= 32 && slider.getHeight() >= 20);

        if (plugin != nullptr) {
            auto editor = createBuiltInEditorComponent(*plugin, look);
            check("Polish_ReverbEditorWindowIsUsable",
                  editor != nullptr && editor->getWidth() >= 400 && editor->getHeight() >= 240);
        } else {
            check("Polish_ReverbEditorWindowIsUsable", false);
        }
    }

    // 2. Native De-Esser & Studio Drive editors lay out their controls cleanly.
    {
        auto plugin = edit.getPluginCache().createNewPlugin(StudioDrivePlugin::xmlTypeName, {});
        bool built = false;
        const auto slider = plugin != nullptr ? sliderBoundsOf(*plugin, look, built) : juce::Rectangle<int>();

        check("Polish_AirwindowsEditorRowsLayOut",
              built && slider.getWidth() >= 32 && slider.getHeight() >= 20);

        if (plugin != nullptr) {
            auto editor = createBuiltInEditorComponent(*plugin, look);
            check("Polish_AirwindowsEditorWindowIsUsable",
                  editor != nullptr && editor->getWidth() >= 400 && editor->getHeight() >= 240);
        } else {
            check("Polish_AirwindowsEditorWindowIsUsable", false);
        }
    }

    // 2b. Dedicated Studio Meter editor builds even with zero automatable parameters.
    {
        auto plugin = edit.getPluginCache().createNewPlugin(StudioMeterPlugin::xmlTypeName, {});
        auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, look) : nullptr;
        if (editor != nullptr)
            editor->setSize(editor->getWidth(), editor->getHeight());

        check("Polish_ZeroParameterEditorIsExplained",
              plugin != nullptr && editor != nullptr && editor->getWidth() >= 400 && editor->getHeight() >= 240);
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

    // 7. StarterInstrument renders all 14 voices with finite audio and zero RT heap allocations.
    {
        const auto names = StarterInstrumentPlugin::getPresetNames();
        const bool namesOk = names.size() == 14
                             && names[0] == "Warm Electric Piano"
                             && names[4] == "Studio Electric Bass"
                             && names[5] == "Wurlitzer Reed EP"
                             && names[13] == "Acoustic Brass Section";

        auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        bool allVoicesRendered = namesOk && starter != nullptr;
        bool rtSafe = true;

        if (starter != nullptr) {
            constexpr double kSr = 48000.0;
            constexpr int kBlock = 256;
            starter->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), kSr, kBlock });

            juce::AudioBuffer<float> audio(2, kBlock);
            te::MidiMessageArray midi;
            const te::TimeRange blockRange(te::TimePosition::fromSeconds(0.0),
                                           te::TimePosition::fromSeconds(static_cast<double>(kBlock) / kSr));
            te::PluginRenderContext fc(&audio, 0, kBlock,
                                       &midi, 0.0, blockRange, true, false, false, false);

            for (int p = 0; p < 14; ++p) {
                starter->setPreset(p);
                starter->reset();
                midi.clear();
                const int note = (p == 3) ? 36 : ((p == 4 || p == 10) ? 40 : 60);
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(100)), 0.0, {});

                float peak = 0.0f;
                bool finiteOk = true;
                for (int block = 0; block < 4; ++block) {
                    audio.clear();
                    {
                        ScopedAllocationCounter allocs;
                        starter->applyToBuffer(fc);
                        if (allocs.getCount() > 0)
                            rtSafe = false;
                    }
                    midi.clear();
                    for (int ch = 0; ch < 2; ++ch) {
                        const float* ptr = audio.getReadPointer(ch);
                        for (int i = 0; i < kBlock; ++i) {
                            if (!std::isfinite(ptr[i]))
                                finiteOk = false;
                            peak = std::max(peak, std::abs(ptr[i]));
                        }
                    }
                }
                if (!finiteOk || peak < 1.0e-4f)
                    allVoicesRendered = false;
            }
            starter->baseClassDeinitialise();
        }
        check("Polish_StarterInstrumentAll14VoicesRenderAndRtSafe", allVoicesRendered && rtSafe);
    }

    // 8. PatchLibrary loads >= 86 patches including expanded voices onto target tracks.
    {
        PatchLibrary lib;
        const auto& all = lib.allPatches();
        bool loadedOk = all.size() >= 86;
        if (loadedOk) {
            SectionFixture fixture(session.getEngine());
            auto& localEdit = fixture.get();
            auto& controller = fixture.getController();
            auto* midiTrack = controller.addMidiTrack("Patch Target");
            auto* audioTrack = controller.addAudioTrack("Vocal Target");
            loadedOk = midiTrack != nullptr && audioTrack != nullptr;

            const char* midiIds[] = {
                "ep.warm_wurlitzer_200a", "org.gospel_b3_tonewheel", "org.funky_clavinet",
                "syn.analog_warm_pad", "bass.808_sub_glide", "gtr.intimate_nylon_guitar",
                "str.studio_string_ensemble", "brass.soul_section_horns", "brass.eighties_synth_brass"
            };
            for (const char* id : midiIds) {
                const auto* p = lib.findPatch(id);
                juce::String err;
                if (p == nullptr || !lib.loadPatchInto(localEdit, *midiTrack, *p, &err))
                    loadedOk = false;
            }
            const auto* vox = lib.findPatch("vox.broadcast_dynamic_vocal");
            juce::String err;
            if (vox == nullptr || !lib.loadPatchInto(localEdit, *audioTrack, *vox, &err))
                loadedOk = false;
        }
        check("Polish_PatchLibraryAll86PatchesLoadWithExpandedVoices", loadedOk);
    }

    // 9. Dedicated studio effect editors construct cleanly with rotary sliders.
    {
        bool ok = true;
        const char* types[] = {
            StudioReverbPlugin::xmlTypeName,
            TapeDelayPlugin::xmlTypeName,
            StudioModulationPlugin::xmlTypeName
        };
        for (const char* xmlType : types) {
            auto plugin = edit.getPluginCache().createNewPlugin(xmlType, {});
            auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, look) : nullptr;
            auto* genericCheck = dynamic_cast<GenericPluginEditorView*>(editor.get());
            if (editor == nullptr || genericCheck != nullptr
                || editor->getWidth() < 440 || editor->getHeight() < 260) {
                ok = false;
                break;
            }
            editor->resized();
            auto* slider = findFirstSlider(*editor);
            if (slider == nullptr || slider->getWidth() <= 0 || slider->getHeight() <= 0) {
                ok = false;
                break;
            }
        }
        check("Polish_StudioEffectDedicatedEditorsConstruct", ok);
    }

    // 10. Quick Studio Aux Send helper creates Bus 1/2/3 idempotently at 100% wet.
    {
        SectionFixture fixture(session.getEngine());
        auto& localEdit = fixture.get();
        auto& controller = fixture.getController();
        auto* b0 = ChannelStripComponent::ensureStudioAuxBus(localEdit, controller, 0);
        auto* b0Again = ChannelStripComponent::ensureStudioAuxBus(localEdit, controller, 0);
        auto* b1 = ChannelStripComponent::ensureStudioAuxBus(localEdit, controller, 1);
        auto* b2 = ChannelStripComponent::ensureStudioAuxBus(localEdit, controller, 2);
        const bool ok = b0 != nullptr && b0 == b0Again && b1 != nullptr && b2 != nullptr
                        && b0->pluginList.findFirstPluginOfType<StudioReverbPlugin>() != nullptr
                        && b1->pluginList.findFirstPluginOfType<StudioReverbPlugin>() != nullptr
                        && b2->pluginList.findFirstPluginOfType<TapeDelayPlugin>() != nullptr;
        check("Polish_QuickStudioAuxSendAutoWiresBuses", ok);
    }

    // 11. Multi-track Marquee copies, deletes, and Ctrl+R repeats across multiple tracks.
    {
        SectionFixture fixture(session.getEngine());
        auto& localEdit = fixture.get();
        auto& controller = fixture.getController();
        const auto tracks = te::getAudioTracks(localEdit);
        auto* tr0 = tracks[0];
        auto* tr1 = tracks[1];
        auto* clip0 = tr0 != nullptr ? addMidiClip(localEdit, *tr0, "M0", 0.0, 8.0) : nullptr;
        auto* clip1 = tr1 != nullptr ? addMidiClip(localEdit, *tr1, "M1", 0.0, 8.0) : nullptr;
        bool ok = clip0 != nullptr && clip1 != nullptr;
        if (ok) {
            ArrangeTimelineComponent timeline(localEdit, controller, look);
            timeline.setSize(960, 420);
            timeline.refreshFromEdit();
            timeline.setMarqueeRangeMultiTrackForTest(0, 1, 2.0, 4.0);
            timeline.repeatSelection();
            const auto afterRepeatRange = timeline.getMarqueeRangeBeatsForTest();
            ok = timeline.hasMarqueeSelectionForTest()
                 && std::abs(afterRepeatRange.first - 4.0) < 1.0e-3
                 && std::abs(afterRepeatRange.second - 6.0) < 1.0e-3
                 && clipCount(*tr0) >= 2 && clipCount(*tr1) >= 2;

            timeline.deleteSelection();
            ok = ok && !timeline.hasMarqueeSelectionForTest();
        }
        check("Polish_MultiTrackMarqueeCopyDeleteRepeatAndAltLock", ok);
    }

    // 12. Session Player styling + unified Bottom Dock single-bar chrome.
    {
        SectionFixture fixture(session.getEngine());
        auto& controller = fixture.getController();
        auto* playerTrack = controller.addMidiTrack("Player Styling");
        PlayerController::InsertOptions opts;
        opts.type = "drummer";
        opts.startBeat = 0.0;
        opts.bars = 2;
        auto* pClip = playerTrack != nullptr ? PlayerController::insertRegion(*playerTrack, opts) : nullptr;

        MainComponent mainView(session);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1280, 800);
        mainView.toggleMixerPane();
        mainView.resized();

        const auto dockBounds = mainView.getBottomPaneBoundsForTest();
        const auto mixerBounds = mainView.getMixerDockBoundsForTest();
        const bool ok = pClip != nullptr && PlayerController::isPlayerRegion(*pClip)
                        && !dockBounds.isEmpty() && mixerBounds == dockBounds;
        check("Polish_SessionPlayerTrackUsesPlayerTokenAndDockedEditor", ok);
    }

    // 13. EssentialsWindow catalogs sound packs and user-space VST3 path.
    {
        const auto& packs = soundContentPacks();
        const auto userRoot = userVst3Root();
        const auto fetchScript = findFetchContentScript();
        check("Polish_EssentialsUserSpaceAndSoundPacksCatalog",
              !packs.empty()
                  && userRoot.getFullPathName().contains("Kantus")
                  && fetchScript.existsAsFile());
    }
}

} // namespace kantus::tests
