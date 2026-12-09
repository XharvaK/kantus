#include "tests/UxWaveSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/PatchLibrary.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/SessionPlayerEditorView.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

te::MidiClip* insertPlayer (te::AudioTrack& track, const juce::String& type, int seed, int bars = 2,
                            const juce::String& style = {})
{
    auto params = juce::var (new juce::DynamicObject());
    params.getDynamicObject()->setProperty (juce::Identifier ("seed"), seed);
    if (style.isNotEmpty())
        params.getDynamicObject()->setProperty (juce::Identifier ("style"), style);
    if (type != "drummer")
        params.getDynamicObject()->setProperty (juce::Identifier ("followTrackId"), juce::String());

    PlayerController::InsertOptions options;
    options.type = type;
    options.startBeat = 0.0;
    options.bars = bars;
    options.params = params;
    options.name = type + " ux-wave test";
    options.label = "Insert UX wave test";
    return PlayerController::insertRegion (track, options);
}

juce::var recipeOf (const te::MidiClip& clip, const char* key)
{
    const auto recipe = PlayerController::getRecipe (clip);
    if (auto* object = recipe.getDynamicObject())
        return object->getProperty (juce::Identifier (key));
    return {};
}

void pump (int milliseconds)
{
    if (auto* manager = juce::MessageManager::getInstance())
        manager->runDispatchLoopUntil (milliseconds);
}

juce::Component* findByComponentId (juce::Component& parent, const juce::String& id)
{
    for (auto* child : parent.getChildren()) {
        if (child->getComponentID() == id)
            return child;

        if (auto* nested = findByComponentId (*child, id))
            return nested;
    }

    return nullptr;
}

/** Writes a 440 Hz tone and an SFZ whose one region plays it, for the patch-name test. */
bool writeToneBank (const juce::File& folder, const juce::String& sfzName, juce::File& sfzOut)
{
    folder.createDirectory();
    const auto wav = folder.getChildFile ("tone.wav");

    if (! wav.existsAsFile()) {
        auto output = wav.createOutputStream();
        if (output == nullptr || ! output->openedOk())
            return false;

        std::unique_ptr<juce::OutputStream> stream (std::move (output));
        juce::WavAudioFormat wavFormat;
        const auto options = juce::AudioFormatWriterOptions()
                                 .withSampleRate (44100.0)
                                 .withNumChannels (1)
                                 .withBitsPerSample (16);
        auto writer = wavFormat.createWriterFor (stream, options);

        if (writer == nullptr)
            return false;

        juce::AudioBuffer<float> tone (1, 4410);
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample (0, i, static_cast<float> (0.5 * std::sin (
                juce::MathConstants<double>::twoPi * 440.0 * static_cast<double> (i) / 44100.0)));

        if (! writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples()))
            return false;
    }

    sfzOut = folder.getChildFile (sfzName);
    sfzOut.replaceWithText ("<region> sample=tone.wav pitch_keycenter=60 lokey=0 hikey=127\n");
    return sfzOut.existsAsFile();
}

} // namespace

void runUxWaveSelfTests (AudioSession& session, const CheckFn& check)
{
    auto& projects = session.getProjectController();
    NormaLookAndFeel laf;

    // 1. Keys get the Complexity and Intensity sliders; a Pump synth bass keeps the XY pad.
    {
        auto* keysTrack = projects.addMidiTrack ("UX wave keys");
        auto* bassTrack = projects.addMidiTrack ("UX wave pump");
        auto* keys = keysTrack != nullptr ? insertPlayer (*keysTrack, "keys", 11, 2) : nullptr;
        auto* pump = bassTrack != nullptr ? insertPlayer (*bassTrack, "bass", 12, 2, "pump") : nullptr;
        bool ok = keys != nullptr && pump != nullptr;

        if (ok) {
            SessionPlayerEditorView keysView (session, *keys, laf);
            keysView.setSize (1000, 560);
            SessionPlayerEditorView pumpView (session, *pump, laf);
            pumpView.setSize (1000, 560);

            ok = keysView.usesSlidersForTest() && ! keysView.usesPadForTest()
                 && keysView.getComplexitySliderForTest() != nullptr
                 && keysView.getComplexitySliderForTest()->isVisible()
                 && pumpView.usesPadForTest() && ! pumpView.usesSlidersForTest()
                 && ! pumpView.getComplexitySliderForTest()->isVisible();
        }

        check ("UX1 keys show the two sliders and no pad; a Pump bass keeps the pad", ok);
    }

    // 2. The Complexity slider writes the recipe value the pad writes for the same position.
    {
        auto* trackA = projects.addMidiTrack ("UX wave slider");
        auto* trackB = projects.addMidiTrack ("UX wave pad");
        auto* bySlider = trackA != nullptr ? insertPlayer (*trackA, "keys", 21, 2) : nullptr;
        auto* byPad = trackB != nullptr ? insertPlayer (*trackB, "keys", 21, 2) : nullptr;
        bool ok = false;
        juce::String detail = "no clip";

        if (bySlider != nullptr && byPad != nullptr) {
            SessionPlayerEditorView sliderView (session, *bySlider, laf);
            SessionPlayerEditorView padView (session, *byPad, laf);
            const double intensity = static_cast<double> (recipeOf (*bySlider, "intensity"));

            sliderView.getComplexitySliderForTest()->setValue (0.8, juce::sendNotificationSync);
            padView.setXYForTest (0.8, intensity);
            pump (400);

            const double viaSlider = static_cast<double> (recipeOf (*bySlider, "complexity"));
            const double viaPad = static_cast<double> (recipeOf (*byPad, "complexity"));
            ok = std::abs (viaSlider - 0.8) < 0.011 && std::abs (viaSlider - viaPad) < 1.0e-9;
            detail = "slider " + juce::String (viaSlider, 3) + " pad " + juce::String (viaPad, 3);
        }

        check ("UX2 the Complexity slider writes what the pad writes (" + detail + ")", ok);
    }

    // 3. The pattern strip: notes on sixteenths 0, 4 and 8 at 120, 60 and 120 read bright, dim, bright.
    {
        auto* track = projects.addMidiTrack ("UX wave strip");
        auto* clip = track != nullptr ? insertPlayer (*track, "keys", 31, 1) : nullptr;
        bool ok = false;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            auto& sequence = clip->getSequence();
            sequence.clear (nullptr);
            sequence.addNote (60, te::BeatPosition::fromBeats (0.0), te::BeatDuration::fromBeats (0.5), 120, 0, nullptr);
            sequence.addNote (64, te::BeatPosition::fromBeats (1.0), te::BeatDuration::fromBeats (0.5), 60, 0, nullptr);
            sequence.addNote (67, te::BeatPosition::fromBeats (2.0), te::BeatDuration::fromBeats (0.5), 120, 0, nullptr);
            session.getEdit().getTransport().setPosition (te::TimePosition());

            SessionPlayerEditorView view (session, *clip, laf);
            using Dot = SessionPlayerEditorView::PatternDotState;
            const auto dots = view.getPatternStripForTest();
            ok = view.getPatternStripBarForTest() == 0;

            for (int s = 0; s < 16; ++s) {
                const auto want = s == 0 || s == 8 ? Dot::bright : s == 4 ? Dot::dim : Dot::empty;
                if (dots[static_cast<std::size_t> (s)] != want)
                    ok = false;
            }

            juce::String row;
            for (const auto dot : dots)
                row << (dot == Dot::bright ? "B" : dot == Dot::dim ? "d" : ".");
            detail = row;
        }

        check ("UX3 the pattern strip reads bright, dim, bright on 0, 4 and 8 (" + detail + ")", ok);
    }

    // 4. One Regenerate menu: New Seed and New Take everywhere, New Fill on drummers only.
    {
        auto* keysTrack = projects.addMidiTrack ("UX wave regenerate keys");
        auto* drumTrack = projects.addMidiTrack ("UX wave regenerate drums");
        auto* keys = keysTrack != nullptr ? insertPlayer (*keysTrack, "keys", 41, 2) : nullptr;
        auto* drums = drumTrack != nullptr ? insertPlayer (*drumTrack, "drummer", 42, 2) : nullptr;
        bool ok = keys != nullptr && drums != nullptr;
        juce::String detail = "no clip";

        if (ok) {
            SessionPlayerEditorView keysView (session, *keys, laf);
            SessionPlayerEditorView drumView (session, *drums, laf);

            const auto keysItems = keysView.regenerateMenuItemsForTest();
            const auto drumItems = drumView.regenerateMenuItemsForTest();
            const bool keysMenu = keysItems.contains ("New Seed") && keysItems.contains ("New Take")
                                  && ! keysItems.contains ("New Fill");
            const bool drumMenu = drumItems.contains ("New Seed") && drumItems.contains ("New Take")
                                  && drumItems.contains ("New Fill");

            const int before = static_cast<int> (recipeOf (*keys, "seed"));
            const bool ran = keysView.runRegenerateItemForTest ("New Seed");
            const int after = static_cast<int> (recipeOf (*keys, "seed"));

            ok = keysMenu && drumMenu && ran && after != before && after != 0;
            detail = "keys '" + keysItems.joinIntoString ("/") + "' drums '" + drumItems.joinIntoString ("/")
                     + "' seed " + juce::String (before) + "->" + juce::String (after);
        }

        check ("UX4 Regenerate holds New Seed and New Take, New Fill only for drummers, and New Seed rerolls ("
                   + detail + ")", ok);
    }

    // 5. Extract Chords belongs to pitched players: hidden, with no layout space, on a drummer.
    {
        auto* drumTrack = projects.addMidiTrack ("UX wave extract drums");
        auto* keysTrack = projects.addMidiTrack ("UX wave extract keys");
        auto* drums = drumTrack != nullptr ? insertPlayer (*drumTrack, "drummer", 51, 2) : nullptr;
        auto* keys = keysTrack != nullptr ? insertPlayer (*keysTrack, "keys", 52, 2) : nullptr;
        bool ok = drums != nullptr && keys != nullptr;
        juce::String detail = "no clip";

        if (ok) {
            SessionPlayerEditorView drumView (session, *drums, laf);
            SessionPlayerEditorView keysView (session, *keys, laf);
            drumView.setSize (1000, 560);
            keysView.setSize (1000, 560);

            auto* drumExtract = findByComponentId (drumView, "extractChords");
            auto* keysExtract = findByComponentId (keysView, "extractChords");
            const bool hiddenOnDrummer = drumExtract != nullptr && ! drumExtract->isVisible()
                                         && drumExtract->getBounds().isEmpty();
            const bool shownOnKeys = keysExtract != nullptr && keysExtract->isVisible()
                                     && ! keysExtract->getBounds().isEmpty();

            ok = hiddenOnDrummer && shownOnKeys;
            detail = juce::String ("drummer ") + (hiddenOnDrummer ? "hidden" : "shown")
                     + ", keys " + (shownOnKeys ? "shown" : "hidden");
        }

        check ("UX5 Extract Chords is hidden without layout space on a drummer and shown on keys ("
                   + detail + ")", ok);
    }

    // 6. The channel strip names a loaded preferred SFZ by its patch, else by the file stem.
    {
        auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                        .getChildFile ("kantus-ux-wave-"
                                       + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
        temp.createDirectory();

        const auto contentRoot = temp.getChildFile ("Content");
        const auto bankFolder = contentRoot.getChildFile ("UXWave");
        juce::File sfz;
        const bool haveSfz = writeToneBank (bankFolder, "tone.sfz", sfz);

        const auto patchesRoot = temp.getChildFile ("Patches");
        const auto patchFile = patchesRoot.getChildFile ("UXWave").getChildFile ("ux_wave_patch.kpatch");
        patchFile.getParentDirectory().createDirectory();
        patchFile.replaceWithText (
            "{ \"id\": \"test.ux_wave_patch\", \"name\": \"UX Wave Patch Name\", \"category\": \"UX Wave\","
            " \"trackType\": \"instrument\", \"instrument\": {"
            " \"preferred\": { \"kind\": \"sfz\", \"relPath\": \"UXWave/tone.sfz\" },"
            " \"fallback\": { \"kind\": \"builtInPatch\", \"synthPreset\": \"warm_tines_ep\" } } }");

        struct RootsGuard {
            ~RootsGuard() {
                PatchLibrary::setContentRootForTests (juce::File());
                PatchLibrary::setUserPatchesRootForTests (juce::File());
                PatchLibrary::shared().reload();
            }
        } rootsGuard;

        PatchLibrary::setContentRootForTests (contentRoot);
        PatchLibrary::setUserPatchesRootForTests (patchesRoot);
        PatchLibrary::shared().reload();

        auto* track = projects.addMidiTrack ("UX wave patch label");
        bool loaded = false;
        juce::String named;
        juce::String stem;
        juce::String detail = haveSfz ? "not loaded" : "no sfz";

        if (haveSfz && track != nullptr) {
            auto plugin = session.getEdit().getPluginCache().createNewPlugin (StarterInstrumentPlugin::create());

            if (plugin != nullptr) {
                plugin->initialiseFully();
                auto inserted = track->pluginList.insertPlugin (plugin->state, 0);
                auto* starter = dynamic_cast<StarterInstrumentPlugin*> (inserted.get());
                loaded = starter != nullptr && starter->loadSfzFile (sfz);

                if (loaded) {
                    ChannelStripComponent strip (session.getEdit(), session.getPluginHostManager(),
                                                 projects, laf, false);
                    strip.setTrack (track);
                    named = strip.getInputOrInstrumentLabelForTest();

                    juce::File plain;
                    const bool havePlain = writeToneBank (bankFolder, "plain.sfz", plain);

                    if (havePlain && starter->loadSfzFile (plain))
                        stem = strip.getInputOrInstrumentLabelForTest();

                    detail = "named '" + named + "' stem '" + stem + "'";
                }
            }
        }

        const bool ok = haveSfz && loaded && named == "UX Wave Patch Name" && stem == "plain";
        check ("UX6 a loaded preferred SFZ shows its patch name and an unnamed SFZ shows its file stem ("
                   + detail + ")", ok);

        temp.deleteRecursively();
    }
}

} // namespace kantus::tests
