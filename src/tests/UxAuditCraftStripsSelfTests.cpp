#include "tests/UxAuditCraftStripsSelfTests.h"

#include "dsp/QuickSamplerPlugin.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/NotesPaneComponent.h"
#include "ui/RegionInspectorComponent.h"
#include "ui/RightPaneHost.h"
#include "ui/TextFit.h"
#include "ui/tokens/norma_core.hpp"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/QuickSamplerView.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

/** Norma minimum hit target. */
constexpr int kMinHitTarget = 24;

/** Side padding JUCE's Label adds inside a text box, on each side. */
constexpr int kLabelBorderPx = 5;

bool isAtLeastHitTarget(const juce::Rectangle<int>& hit)
{
    return hit.getWidth() >= kMinHitTarget && hit.getHeight() >= kMinHitTarget;
}

} // namespace

int runUxAuditCraftStripsSelfTests(AudioSession& session,
                                   const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    NormaLookAndFeel laf;
    auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
    auto& edit = *editPtr;
    edit.getUndoManager().clearUndoHistory();

    PluginHostManager host(session.getEngine());
    ProjectController pc(session.getEngine(), edit);

    // 1. Strip hit zones: FX power, FX chevron and the send ring are at least 24 px each way
    {
        ChannelStripComponent strip(edit, host, pc, laf, false);
        strip.setSize(160, 600);
        report("UX audit craft strips: FX power hit zone is at least 24 px",
               isAtLeastHitTarget(strip.getFxPowerHitBoundsForTest(0)));
        report("UX audit craft strips: FX chevron hit zone is at least 24 px",
               isAtLeastHitTarget(strip.getFxChevronHitBoundsForTest(0)));
        report("UX audit craft strips: send ring hit zone is at least 24 px",
               isAtLeastHitTarget(strip.getSendRingHitBoundsForTest()));
    }

    // 2. A long strip name is middle-cut and its tooltip gives the full name; a short name has none
    {
        auto* track = pc.addAudioTrack("Kick");
        ChannelStripComponent strip(edit, host, pc, laf, false);
        strip.setTrack(track);
        strip.setSize(120, 600);

        const juce::String longName = "Lead Vocal Parallel Compression Bus Send Take 3";
        track->setName(longName);

        const auto font = laf.makeFont(norma::core::text::label);
        const auto nameArea = strip.getNameBoundsForTest();
        const auto drawn = strip.getStripTitleDrawnForTest();

        report("UX audit craft strips: a long strip name is cut in the middle with an ellipsis",
               drawn != longName && drawn.contains(kantus::text_fit::ellipsis()));
        report("UX audit craft strips: the middle-cut strip name fits the name area",
               kantus::text_fit::widthOf(font, drawn) <= static_cast<float>(nameArea.getWidth()));
        report("UX audit craft strips: a cut strip name shows the full name as its tooltip",
               strip.getTooltipAt(nameArea.getCentre()) == longName);

        track->setName("Kick");
        report("UX audit craft strips: a strip name that fits has no tooltip",
               strip.getTooltipAt(nameArea.getCentre()).isEmpty());
    }

    // 3. Strip name and FX slots take keyboard focus; the meter bands keep their colour levels
    {
        auto* track = pc.addAudioTrack("Focus");
        ChannelStripComponent strip(edit, host, pc, laf, false);
        strip.setTrack(track);
        strip.setSize(160, 600);

        report("UX audit craft strips: the strip name takes keyboard focus",
               strip.isNameKeyboardStopForTest());
        report("UX audit craft strips: the first FX slot takes keyboard focus",
               strip.isFxSlotKeyboardStopForTest(0));

        report("UX audit craft strips: a quiet level is in the safe green band",
               ChannelStripComponent::meterBandForTest(-20.0f) == 0);
        report("UX audit craft strips: a level between -12 and -3 dB is in the amber band",
               ChannelStripComponent::meterBandForTest(-6.0f) == 1);
        report("UX audit craft strips: a level above -3 dB is in the clip red band",
               ChannelStripComponent::meterBandForTest(0.0f) == 2);
    }

    // 4. Region inspector: the Loop hit zone and the value boxes are at least 24 px; Transpose fits
    {
        RegionInspectorComponent inspector(session, laf, [] {});
        inspector.setBounds(0, 0, 300, 200);

        report("UX audit craft strips: the Loop toggle hit zone is at least 24 px",
               isAtLeastHitTarget(inspector.getLoopToggleHitBoundsForTest()));

        bool valueBoxesTall = true;
        for (int i = 0; i < 4; ++i)
            valueBoxesTall = valueBoxesTall && inspector.getValueBoxSizeForTest(i).getHeight() >= kMinHitTarget;
        report("UX audit craft strips: every inspector value box is at least 24 px tall", valueBoxesTall);

        const auto transposeText = inspector.getTransposeValueTextForTest();
        const auto transposeBox = inspector.getValueBoxSizeForTest(1);
        const float textWidth = kantus::text_fit::widthOf(laf.makeFont(norma::core::text::body), transposeText);
        report("UX audit craft strips: the Transpose value fits its box at the default inspector width",
               textWidth + 2.0f * kLabelBorderPx <= static_cast<float>(transposeBox.getWidth()));
    }

    // 9.2. MIDI Region Inspector: rows in Logic's order, mixed values, edits through the model.
    {
        auto& edit = session.getEdit();
        auto* track = session.getProjectController().addMidiTrack("Audit 9.2 MIDI");

        te::MidiClip* first = nullptr;
        te::MidiClip* second = nullptr;

        if (track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            first = track->insertMIDIClip("First", { start, end }, nullptr).get();
            second = track->insertMIDIClip("Second", { start, end }, nullptr).get();

            if (first != nullptr)
                RegionController::setTranspose(*first, 2);
            if (second != nullptr)
                RegionController::setTranspose(*second, 5);
        }

        if (first != nullptr && second != nullptr) {
            RegionInspectorComponent inspector(session, laf, [] {});
            inspector.setBounds(0, 0, 320, 330);
            juce::Array<te::Clip*> clips;
            clips.add(first);
            clips.add(second);
            inspector.setClips(clips);

            const bool captionsOk =
                inspector.isMidiCardForTest()
                && inspector.getRowCaptionsForTest().joinIntoString(",")
                       == "Quantize,Q-Strength,Transpose,Velocity,Delay,Loop";
            const bool mixedOk = inspector.isMidiRowMixedForTest(2)
                                 && inspector.getMidiRowTextForTest(2) == "*";

            inspector.setTransposeSemitonesForTest(7);
            const bool modelOk = RegionController::read(*first).transposeSemitones == 7
                                 && RegionController::read(*second).transposeSemitones == 7;

            edit.undo();
            const bool undoOk = RegionController::read(*first).transposeSemitones == 2
                                && RegionController::read(*second).transposeSemitones == 5;

            report("Audit32 9.2 the MIDI Region Inspector edits Transpose through the model in one step",
                   captionsOk && mixedOk && modelOk && undoOk);
        } else {
            report("Audit32 9.2 the MIDI Region Inspector needs two MIDI clips", false);
        }
    }

    // 5. Notes action buttons: each zone is at least 24 px each way
    {
        NotesPaneComponent notes(edit, laf);
        notes.setSize(300, 480);
        bool zonesOk = true;
        for (int i = 0; i < 3; ++i)
            zonesOk = zonesOk && isAtLeastHitTarget(notes.getActionHitBoundsForTest(i));
        report("UX audit craft strips: Reply, Resolve and Delete hit zones are at least 24 px", zonesOk);
    }

    // 6. Quick Sampler sliders: each hit zone is at least 24 px
    {
        auto* track = pc.addAudioTrack("Craft Sampler");
        auto samplerPtr = (track != nullptr) ? host.insertBuiltInOnTrack(*track, QuickSamplerPlugin::xmlTypeName)
                                             : nullptr;
        auto* sampler = dynamic_cast<QuickSamplerPlugin*>(samplerPtr.get());
        bool ok = (sampler != nullptr);
        if (ok) {
            QuickSamplerView view(*sampler, laf);
            view.setSize(720, 432);
            for (int i = 0; i < 7; ++i)
                ok = ok && isAtLeastHitTarget(view.getParamSliderHitBoundsForTest(i));
        }
        report("UX audit craft strips: every Quick Sampler slider hit zone is at least 24 px", ok);
    }

    // 7. Right pane: the splitter zone is at least 24 px, takes keyboard focus and steps by a space token;
    //    the list Add and Delete buttons take keyboard focus
    {
        auto listEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *listEdit);
        RightPaneHost pane(*listEdit, controller, laf);
        pane.setSize(360, 720);
        pane.openPane(RightPaneHost::Pane::lists);

        report("UX audit craft strips: the list splitter hit zone is at least 24 px",
               isAtLeastHitTarget(pane.getSplitterHitBoundsForTest()));
        report("UX audit craft strips: the list splitter takes keyboard focus",
               pane.isSplitterKeyboardStopForTest());
        report("UX audit craft strips: the list Add and Delete buttons take keyboard focus",
               pane.buttonsWantKeyboardFocusForTest());

        const int startWidth = pane.getPaneWidth();
        pane.pressSplitterKeyForTest(true);
        const int widened = pane.getPaneWidth();
        pane.pressSplitterKeyForTest(false);
        report("UX audit craft strips: Up on the list splitter widens the pane by one space token",
               widened > startWidth && pane.getPaneWidth() == startWidth);
    }

    return failures;
}

} // namespace kantus::tests
