#include "tests/UxWaveSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/SessionPlayerEditorView.h"

#include <juce_core/juce_core.h>

#include <cmath>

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
}

} // namespace kantus::tests
