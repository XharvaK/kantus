#include "tests/UxAuditMixerSelfTests.h"

#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

bool hasMenuLabel(const std::vector<ChannelStripComponent::AuxBusMenuEntry>& entries, const juce::String& label)
{
    for (const auto& entry : entries) {
        if (!entry.isNewBus && entry.label == label)
            return true;
    }
    return false;
}

bool endsWithNewBus(const std::vector<ChannelStripComponent::AuxBusMenuEntry>& entries)
{
    return !entries.empty() && entries.back().isNewBus && entries.back().label == "New Bus";
}

} // namespace

int runUxAuditMixerSelfTests(AudioSession& session,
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

    // 1. Aux bus menus list buses beyond 4, and a New Bus row; 32 buses in use disables New Bus
    {
        for (int busIndex = 0; busIndex < 6; ++busIndex)
            pc.addAuxBusTrack("Bus " + juce::String(busIndex + 1), busIndex);

        ChannelStripComponent strip(edit, host, pc, laf, false);
        const auto entries = strip.getAuxBusMenuEntries();
        const bool listsBuses = hasMenuLabel(entries, "Bus 5") && hasMenuLabel(entries, "Bus 6");
        report("UX audit mixer: send targets list Bus 5, Bus 6 and New Bus",
               listsBuses && endsWithNewBus(entries) && entries.back().enabled);
        report("UX audit mixer: six aux buses are counted in use",
               ChannelStripComponent::countAuxBusesInUse(edit) == 6);

        for (int busIndex = 6; busIndex < ChannelStripComponent::kMaxAuxBusCount; ++busIndex)
            pc.addAuxBusTrack("Bus " + juce::String(busIndex + 1), busIndex);

        const auto fullEntries = strip.getAuxBusMenuEntries();
        report("UX audit mixer: New Bus is disabled when all 32 buses are in use",
               ChannelStripComponent::countAuxBusesInUse(edit) == ChannelStripComponent::kMaxAuxBusCount
               && endsWithNewBus(fullEntries) && !fullEntries.back().enabled);
    }

    // 2. The master safety limiter is not an insert effect; a normal insert still is
    {
        ChannelStripComponent master(edit, host, pc, laf, true);
        auto limiter = host.insertBuiltInOnMaster(edit, MasterLimiterPlugin::xmlTypeName);
        bool ok = (limiter != nullptr);
        if (ok) {
            PluginHostManager::tagSafetyLimiter(*limiter);
            host.insertBuiltInOnMaster(edit, ChannelEqPlugin::xmlTypeName);

            bool hasEq = false;
            bool hasLimiter = false;
            for (auto* plugin : master.collectInsertEffectsForTest()) {
                if (dynamic_cast<ChannelEqPlugin*>(plugin) != nullptr)
                    hasEq = true;
                if (plugin == limiter.get())
                    hasLimiter = true;
            }
            ok = hasEq && !hasLimiter;
        }
        report("UX audit mixer: safety limiter is excluded from master insert effects", ok);
    }

    // 2b. The master's lamp says when the safety limiter works hard; a track's only over 0 dB.
    {
        ChannelStripComponent master(edit, host, pc, laf, true);
        master.setBounds(0, 0, 128, 560);
        MasterLimiterPlugin* limiter = nullptr;

        for (auto* plugin : edit.getMasterPluginList())
            if (plugin != nullptr && PluginHostManager::isSafetyLimiter(*plugin))
                limiter = dynamic_cast<MasterLimiterPlugin*>(plugin);

        bool dark = false, lit = false, said = false;

        if (limiter != nullptr) {
            limiter->initialise({ te::TimePosition(), 48000.0, 512 });
            const auto play = [&](float level) {
                juce::AudioBuffer<float> audio(2, 512);
                te::MidiMessageArray midi;

                for (int block = 0; block < 40; ++block) {
                    for (int channel = 0; channel < 2; ++channel)
                        for (int i = 0; i < 512; ++i)
                            audio.setSample(channel, i, level * std::sin(0.13f * static_cast<float>(block * 512 + i)));

                    limiter->applyToBuffer(te::PluginRenderContext(&audio, 0, 512, &midi, 0.0,
                                                                   { te::TimePosition(), te::TimePosition() }, true, false, false, false));
                }

                master.setMeterLevels(0.95f, 0.95f, 0.0f);
                return master.isClipLatchedForTest();
            };

            dark = ! play(1.0f);
            lit = play(3.0f);
            said = master.getTooltipAt(master.getMeterWellBoundsForTest().getCentre()).startsWith("Too loud");
        }

        report("UX audit mixer: the master's lamp warns when the safety limiter works hard, and says so", dark && lit && said);
    }

    // 3. The send readout carries a unit
    {
        auto* track = pc.addAudioTrack("Mixer Audit Send");
        bool ok = (track != nullptr);
        if (ok) {
            auto sendPlugin = edit.getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
            auto* send = dynamic_cast<te::AuxSendPlugin*>(sendPlugin.get());
            ok = (send != nullptr);
            if (ok) {
                track->pluginList.insertPlugin(sendPlugin, -1, nullptr);
                send->busNumber = 0;
                pc.setAuxSendGainDb(*send, -6.0f);

                ChannelStripComponent strip(edit, host, pc, laf, false);
                strip.setTrack(track);
                const auto readout = strip.getAuxSendLabelForTest();
                ok = readout.contains("Bus 1") && readout.contains("dB");
            }
        }
        report("UX audit mixer: send readout includes the dB unit", ok);
    }

    // 4. A zone without a child component still answers with a tooltip
    {
        auto* track = pc.addAudioTrack("Mixer Audit Meter");
        bool ok = (track != nullptr);
        if (ok) {
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 160, 640);

            const auto well = strip.getMeterWellBoundsForTest();
            ok = !well.isEmpty() && strip.getTooltipAt(well.getCentre()).isNotEmpty();
        }
        report("UX audit mixer: meter well has a tooltip", ok);
    }

    // 5. Quick add with no match leaves the undo history alone
    {
        auto* track = pc.addAudioTrack("Mixer Audit Quick Add");
        bool ok = (track != nullptr);
        if (ok) {
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            // A headless run must not open a modal alert; the notice callback takes the message.
            juce::String notice;
            strip.onNotice = [&notice](const juce::String& message) { notice = message; };

            const auto undoBefore = edit.getUndoManager().getUndoDescription();
            const int pluginsBefore = track->pluginList.size();
            strip.insertQuickAddFxForTest("zz no such effect qq");
            const auto undoAfter = edit.getUndoManager().getUndoDescription();

            ok = (undoBefore == undoAfter) && (track->pluginList.size() == pluginsBefore)
                 && notice.contains("There is no effect named");
        }
        report("UX audit mixer: quick add with no match leaves undo description unchanged", ok);
    }

    return failures;
}

} // namespace kantus::tests
