#include "tests/UxAuditMixerSelfTests.h"

#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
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

    // 1b. A reverb is a reverb, whatever bus 1 is already used for
    {
        auto songPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& song = *songPtr;
        ProjectController controller(session.getEngine(), song);
        auto* voice = controller.addAudioTrack("Voice");
        auto* drums = controller.addAuxBusTrack("Drums", 0);
        ChannelStripComponent strip(song, host, controller, laf, false);
        strip.setTrack(voice);
        undo::clearHistory(song);

        const auto audible = [&strip] {
            juce::StringArray names;
            for (const auto& entry : strip.getAuxBusMenuEntries())
                if (entry.hasStrip)
                    names.add(entry.label);
            return names.joinIntoString(", ");
        };
        const auto before = audible();
        strip.sendToNewBus(0);
        auto* room = ChannelStripComponent::findEffectBus(song, 0);
        auto* send = voice->pluginList.findFirstPluginOfType<te::AuxSendPlugin>();
        const auto dot = juce::String::fromUTF8(" \xc2\xb7 ");
        report("UX audit mixer: a song with a drum bus sends to a reverb of its own (" + before + " -> " + audible() + ")",
               room != nullptr && room != drums && room->getName() == "Room" && send != nullptr
                   && send->getBusNumber() == ChannelStripComponent::busNumberOf(*room) && send->getBusNumber() != 0
                   && before == "Bus 1" + dot + "Drums" && audible() == before + ", Bus 2" + dot + "Room");
        song.getUndoManager().undo();
        report("UX audit mixer: and one Undo takes the bus and the send back",
               audible() == before && voice->pluginList.findFirstPluginOfType<te::AuxSendPlugin>() == nullptr);
    }

    // 1c. Stereo Out has room for its effects instead of rows that do nothing, and its fader stays level with the others
    {
        ChannelStripComponent master(edit, host, pc, laf, true), track(edit, host, pc, laf, false);
        track.setTrack(te::getAudioTracks(edit)[0]);
        juce::String wrong;
        for (const int height : { 260, 330, 380, 480, 700, 900 }) {
            const juce::Rectangle<int> area(0, 0, 128, height);
            const auto m = master.computeLayoutForTest(area), t = track.computeLayoutForTest(area);
            if (m.faderRect.getY() != t.faderRect.getY() || m.panRowRect != t.panRowRect || ! m.inputRect.isEmpty()
                || ! m.sends[0].rect.isEmpty() || ! m.outputRect.isEmpty() || m.fxRects[0].isEmpty()
                || m.fxRects[static_cast<std::size_t>(m.visibleFxSlots - 1)].getBottom() > m.rimsRect.getY())
                wrong << height << " ";
        }
        report("UX audit mixer: Stereo Out has only what does something (" + wrong + ")", wrong.isEmpty());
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
                ok = strip.getAuxSendLabelForTest() == "Bus 1";
                if (auto* bus = te::getAudioTracks(edit)[1]) {
                    const auto was = bus->getName();
                    bus->setName("Warm Hall");
                    ok = ok && strip.getAuxSendLabelForTest() == "Warm Hall";
                    bus->setName(was);
                }
            }
        }
        report("UX audit mixer: a send reads as the bus it goes to", ok);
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
