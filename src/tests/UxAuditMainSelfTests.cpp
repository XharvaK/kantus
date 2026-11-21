#include "tests/UxAuditMainSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/FreezeController.h"
#include "engine/ProjectController.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

juce::String firstShortcutText(const commands::CommandRegistry& registry, const juce::String& id)
{
    const auto* spec = registry.find(id);
    if (spec == nullptr || spec->shortcuts.empty())
        return {};
    return commands::CommandRegistry::keyPressToText(spec->shortcuts.front());
}

bool hasDuplicateShortcut(const commands::CommandRegistry& registry)
{
    const auto& all = registry.all();

    for (std::size_t i = 0; i < all.size(); ++i) {
        for (std::size_t j = i + 1; j < all.size(); ++j) {
            for (const auto& first : all[i].shortcuts) {
                for (const auto& second : all[j].shortcuts) {
                    if (first == second)
                        return true;
                }
            }
        }
    }
    return false;
}

/** Writes one second of a quiet sine so the freeze check has audio to render. */
bool writeSineWav(const juce::File& file)
{
    constexpr double sampleRate = 48000.0;
    constexpr int numSamples = 48000;

    juce::AudioBuffer<float> buffer(1, numSamples);
    auto* dst = buffer.getWritePointer(0);
    for (int i = 0; i < numSamples; ++i) {
        const double phase = 2.0 * juce::MathConstants<double>::pi * 220.0 * static_cast<double>(i) / sampleRate;
        dst[i] = static_cast<float>(0.2 * std::sin(phase));
    }

    file.deleteFile();
    std::unique_ptr<juce::OutputStream> out = file.createOutputStream();
    if (out == nullptr)
        return false;

    juce::WavAudioFormat wav;
    const auto opts = juce::AudioFormatWriterOptions()
                          .withSampleRate(sampleRate)
                          .withNumChannels(1)
                          .withBitsPerSample(16);

    bool written = false;
    if (auto writer = wav.createWriterFor(out, opts))
        written = writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);

    return written;
}

} // namespace

int runUxAuditMainSelfTests(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    MainComponent view(session);
    view.setSize(1440, 900);
    view.setHeadlessDialogMode(true);

    const auto& registry = view.getCommandRegistry();

    // 1. Logic key map: T opens the Tool Menu, M mutes the selected track, and
    //    neither Set Tempo nor Time Signature keeps a shortcut.
    {
        report("UX audit main: T is bound to the Tool Menu command",
               firstShortcutText(registry, "kantus.tool.menu") == "T");
        report("UX audit main: M is bound to Mute Selected Track",
               firstShortcutText(registry, "kantus.track.toggleMute") == "M");

        const auto* tempo = registry.find("kantus.transport.setTempo");
        report("UX audit main: Set Tempo has no keyboard shortcut",
               tempo != nullptr && tempo->shortcuts.empty());

        const auto* signature = registry.find("kantus.transport.setTimeSignature");
        report("UX audit main: Time Signature has no keyboard shortcut",
               signature != nullptr && signature->shortcuts.empty());
    }

    // 2. A clash in the catalog would otherwise drop a command silently.
    report("UX audit main: no two commands share a keyboard shortcut",
           !hasDuplicateShortcut(registry));

    // 3. A failed command posts its notice text, readable in headless mode.
    {
        auto& controller = session.getProjectController();
        for (auto* track : te::getAudioTracks(session.getEdit())) {
            if (controller.isTrackArmed(*track))
                controller.setTrackArmed(*track, false);
        }

        registry.invoke("kantus.record.captureLastTake");
        report("UX audit main: a failed Capture Last Take posts its notice text",
               view.getLastNoticeForTest() == "There is no take to capture.");
    }

    // 4. The keyboard shortcut sheet lists every registry command.
    report("UX audit main: the shortcut sheet lists every registry command",
           view.getShortcutSheetRowCountForTest() == registry.size());

    // 5. The master slider drives the engine master volume and shows its level.
    {
        const auto masterVol = session.getEdit().getMasterVolumePlugin();
        const float before = masterVol != nullptr ? masterVol->getSliderPos() : 0.0f;
        auto& slider = view.getMasterVolumeSliderForTest();

        slider.setValue(0.5, juce::sendNotificationSync);
        report("UX audit main: setting the master slider changes the engine master volume",
               masterVol != nullptr && std::abs(masterVol->getSliderPos() - 0.5f) < 0.001f);

        const auto tip = slider.getTooltip();
        report("UX audit main: the master slider tooltip shows the level in dB",
               tip.startsWith("Master volume: ") && tip.endsWith(" dB"));

        session.getProjectController().setMasterVolumeNormalized(before);
    }

    // 6. Freeze Track is enabled for an unfrozen track and disabled once it is frozen.
    {
        auto& controller = session.getProjectController();
        auto& edit = session.getEdit();
        const auto wavFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusUxAuditMainFreeze.wav");

        auto* track = controller.addAudioTrack("UX Audit Freeze");
        const bool imported = track != nullptr && writeSineWav(wavFile)
                              && controller.importAudioFile(*track, wavFile, 0.0) != nullptr;

        if (track != nullptr) {
            view.selectTrackForTest(te::getAudioTracks(edit).indexOf(track));

            const bool unfrozenEnabled = registry.isEnabled("kantus.track.freeze");

            FreezeController freeze(edit);
            juce::String error;
            const bool frozen = imported && freeze.freezeTrack(*track, true, false, &error);

            report("UX audit main: Freeze Track is enabled for an unfrozen track",
                   imported && unfrozenEnabled);
            report("UX audit main: Freeze Track is disabled for a frozen track",
                   frozen && FreezeController::isFrozen(*track)
                       && !registry.isEnabled("kantus.track.freeze"));
            report("UX audit main: Unfreeze Track is enabled for a frozen track",
                   frozen && registry.isEnabled("kantus.track.unfreeze"));

            if (frozen)
                freeze.unfreezeTrack(*track);
            controller.deleteTrack(*track);
        }

        wavFile.deleteFile();
    }

    // 7. Drummer commands need a player region on the selected track.
    {
        auto& controller = session.getProjectController();
        auto* plain = controller.addAudioTrack("UX Audit Plain");
        if (plain != nullptr) {
            view.selectTrackForTest(te::getAudioTracks(session.getEdit()).indexOf(plain));
            report("UX audit main: Drummer commands are disabled on a track with no player region",
                   !registry.isEnabled("kantus.player.regenerate")
                       && !registry.isEnabled("kantus.player.convertToMidi")
                       && !registry.isEnabled("kantus.player.editDrummer"));
            controller.deleteTrack(*plain);
        }
    }

    return failures;
}

} // namespace kantus::tests
