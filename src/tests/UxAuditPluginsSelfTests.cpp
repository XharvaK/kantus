#include "tests/UxAuditPluginsSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "engine/AudioSession.h"
#include "engine/BuiltInEffects.h"
#include "engine/PluginHostManager.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/QuickSamplerView.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kAuditSampleRate = 48000.0;

} // namespace

int runUxAuditPluginsSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    auto tracks = te::getAudioTracks(*edit);
    auto* track = tracks.isEmpty() ? nullptr : tracks.getFirst();

    if (track == nullptr) {
        report("UX audit plugins: test edit has a track", false);
        return failures;
    }

    NormaLookAndFeel look;
    auto& host = session.getPluginHostManager();

    // 1. Channel EQ Flat is one named undo step.
    {
        auto eqPtr = host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);
        auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());

        if (eq == nullptr) {
            report("UX audit plugins: Channel EQ can be inserted on a track", false);
        } else {
            auto band = eq->getBand(0);
            band.gainDb = 6.0f;
            eq->setBand(0, band);

            ChannelEqEditorView view(*eq, look);
            view.setSize(640, 360);
            view.pressResetForTests();

            const bool flattened = std::abs(eq->getBand(0).gainDb) < 0.01f;
            const bool namedStep = edit->getUndoManager().getUndoDescription() == "Flatten EQ";

            report("UX audit plugins: Channel EQ Flat resets the band gain", flattened);
            report("UX audit plugins: Channel EQ Flat undo step is named Flatten EQ", namedStep);
        }
    }

    // 2. Delay tempo sync readout says "Free time" while sync is off.
    {
        auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, te::DelayPlugin::xmlTypeName);
        auto delayPtr = edit->getPluginCache().createNewPlugin(state);
        auto* delay = dynamic_cast<te::DelayPlugin*>(delayPtr.get());

        if (delay == nullptr) {
            report("UX audit plugins: Delay plugin can be created", false);
        } else {
            GenericPluginEditorView view(*delay, look, &edit->getUndoManager());
            view.setSize(540, 560);
            view.resized();

            view.setDelaySyncEnabledForTests(false);
            const bool offReadout = view.getDelayReadoutTextForTests() == "Free time";

            view.setDelaySyncEnabledForTests(true);
            const bool onReadout = view.getDelayReadoutTextForTests().contains(" ms at ");

            view.setDelaySyncEnabledForTests(false);
            const bool offAgain = view.getDelayReadoutTextForTests() == "Free time";

            report("UX audit plugins: Delay sync readout reads Free time when Sync is off", offReadout);
            report("UX audit plugins: Delay sync readout shows milliseconds when Sync is on", onReadout);
            report("UX audit plugins: Delay sync readout returns to Free time when Sync is turned off", offAgain);

            // 3. Generic parameter rows explain themselves: name, then reset hint for the rows with a default.
            const auto feedbackTip = view.getParameterRowTooltipForTests(0);
            report("UX audit plugins: generic parameter row tooltip starts with the parameter name",
                   feedbackTip.startsWith("Feedback."));
            report("UX audit plugins: generic parameter row tooltip says how to set it back",
                   feedbackTip.endsWith("Double-click sets it back."));
        }
    }

    // 4. Channel Dynamics rows have tooltips, and the Gate toggle tooltip follows its state.
    {
        auto dynPtr = host.insertBuiltInOnTrack(*track, ChannelDynamicsPlugin::xmlTypeName);
        auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(dynPtr.get());

        if (dyn == nullptr) {
            report("UX audit plugins: Channel Dynamics can be inserted on a track", false);
        } else {
            ChannelDynamicsEditorView view(*dyn, look);
            view.setSize(576, 336);

            bool everyRowHasTip = true;
            for (int row = 0; row < 7; ++row) {
                const auto tip = view.getRowTooltipForTests(row);
                everyRowHasTip = everyRowHasTip && tip.isNotEmpty() && tip.endsWith("Double-click sets it back.");
            }
            report("UX audit plugins: every Channel Dynamics row slider has a tooltip that says how to set it back",
                   everyRowHasTip);

            const auto gateThresholdTip = view.getRowTooltipForTests(0);
            const auto compThresholdTip = view.getRowTooltipForTests(1);
            report("UX audit plugins: the two Threshold rows have different tooltips",
                   gateThresholdTip != compThresholdTip);

            dyn->setGateEnabled(true);
            view.refreshForTests();
            const auto onTip = view.getGateToggleTooltipForTests();

            dyn->setGateEnabled(false);
            view.refreshForTests();
            const auto offTip = view.getGateToggleTooltipForTests();

            report("UX audit plugins: Gate toggle tooltip says the gate is on when it is on",
                   onTip == "Gate is on. Click to turn it off.");
            report("UX audit plugins: Gate toggle tooltip changes when the gate state changes",
                   offTip == "Gate is off. Click to turn it on." && offTip != onTip);
        }
    }

    // 5. Quick Sampler reports load and detect results in the view.
    {
        auto qsPtr = host.insertBuiltInOnTrack(*track, QuickSamplerPlugin::xmlTypeName);
        auto* qs = dynamic_cast<QuickSamplerPlugin*>(qsPtr.get());

        if (qs == nullptr) {
            report("UX audit plugins: Quick Sampler can be inserted on a track", false);
        } else {
            QuickSamplerView view(*qs, look);
            view.setSize(720, 432);

            view.pressDetectSlicesForTests();
            report("UX audit plugins: Detect Slices without a sample says Load a sample first",
                   view.getStatusTextForTests() == "Load a sample first.");

            const auto missing = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                     .getChildFile("kantus-ux-audit-missing-sample.wav");
            missing.deleteFile();

            juce::StringArray dropped;
            dropped.add(missing.getFullPathName());
            view.filesDropped(dropped, 0, 0);

            report("UX audit plugins: loading a missing file shows Could not load with its file name",
                   view.getStatusTextForTests() == "Could not load " + missing.getFileName() + ".");
        }
    }

    {
        auto qsPtr = host.insertBuiltInOnTrack(*track, QuickSamplerPlugin::xmlTypeName);
        auto* qs = dynamic_cast<QuickSamplerPlugin*>(qsPtr.get());

        if (qs != nullptr) {
            juce::AudioBuffer<float> clicks(2, static_cast<int>(kAuditSampleRate));
            clicks.clear();
            clicks.setSample(0, 10000, 1.0f);
            clicks.setSample(1, 10000, 1.0f);
            clicks.setSample(0, 30000, 1.0f);
            clicks.setSample(1, 30000, 1.0f);
            qs->setSampleForTest(clicks, kAuditSampleRate, 60);

            QuickSamplerView view(*qs, look);
            view.setSize(720, 432);
            view.pressDetectSlicesForTests();

            report("UX audit plugins: Detect Slices reports how many slices it found",
                   view.getStatusTextForTests().startsWith("Found "));

            qs->setSampleForTest(clicks, kAuditSampleRate, 60);
            const bool oneSlice = qs->getDetectedSliceCount() == 1;
            view.pressPlayModeForTests(1);
            const bool stillOne = qs->getDetectedSliceCount() == 1;
            view.pressPlayModeForTests(2);
            report("UX audit plugins: choosing Slice finds the slices of a sound that has none yet",
                   oneSlice && stillOne && qs->getDetectedSliceCount() == 2);
            report("UX audit plugins: a button that is on does not look like one that is off",
                   look.findColour(juce::TextButton::buttonOnColourId) != look.findColour(juce::TextButton::buttonColourId));
        }
    }

    // Editor snapshots for before/after pixel comparisons (P4): with KANTUS_SNAPSHOT_DIR set,
    // every native effect's editor is rendered in its initial state, dark and light, to
    // <dir>/<type>-<appearance>.png. Nothing is written without the variable.
    {
        const auto dirName = juce::SystemStats::getEnvironmentVariable("KANTUS_SNAPSHOT_DIR", {});

        if (dirName.isNotEmpty()) {
            const juce::File dir(dirName);
            dir.createDirectory();
            auto& edit = session.getEdit();
            int written = 0;

            for (const auto appearance : { Appearance::dark, Appearance::light }) {
                NormaLookAndFeel laf;
                laf.setAppearance(appearance);

                for (const auto& info : allNativeEffects()) {
                    auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, info.xmlTypeName);
                    auto plugin = edit.getPluginCache().createNewPlugin(state);
                    auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, laf) : nullptr;

                    if (editor == nullptr)
                        continue;

                    if (editor->getWidth() <= 0 || editor->getHeight() <= 0)
                        editor->setSize(640, 420);

                    const auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
                    const auto file = dir.getChildFile(info.xmlTypeName + "-" + appearanceName(appearance) + ".png");
                    file.deleteFile();
                    juce::FileOutputStream out(file);
                    juce::PNGImageFormat png;

                    if (out.openedOk() && png.writeImageToStream(image, out))
                        ++written;
                }
            }

            report("UX audit plugins: editor snapshots written", written > 0);
        }
    }

    return failures;
}

} // namespace kantus::tests
