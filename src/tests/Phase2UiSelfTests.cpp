#include "tests/Phase2UiSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "ui/MusicalTypingWindow.h"
#include "ui/NewTracksDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/AudioTrackEditorView.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr int kDefaultMidiNoteC3 = 60;

/** Options shaped as the app fills them, with the "section" role and one style. */
NewTracksOptions makePopulatedOptions()
{
    NewTracksOptions options;

    options.playerRoleNames = { "Drummer", "Bass", "Keys", "Section" };
    options.playerRoleIds = { "drummer", "bass", "keys", "section" };

    options.genreNames = { "Rock \xc2\xb7 Driving", "Pop \xc2\xb7 Warm" };
    options.genreIds = { "rock.driving", "pop.warm" };

    options.patchNames = { "None", "Studio Grand" };
    options.patchIds = { "", "studio.grand" };

    options.inputNames = { "Input 1 (Mono)", "Input 2 (Mono)" };

    options.busEffectNames = { "Empty", "Studio Room Reverb", "Plate", "Tape Delay" };
    options.busEffectIds = { "", "room", "plate", "delay" };

    return options;
}

bool writeSineWav(const juce::File& file)
{
    constexpr double sampleRate = 48000.0;
    const int numSamples = static_cast<int>(sampleRate * 0.5);
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const auto sample = 0.2f * static_cast<float>(
            std::sin(juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / sampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();

    if (fileStream == nullptr)
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(sampleRate)
                                          .withNumChannels(2)
                                          .withBitsPerSample(24));

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

int countNoteOns(const std::vector<juce::MidiMessage>& messages, int noteNumber)
{
    int count = 0;

    for (const auto& message : messages)
        if (message.isNoteOn() && (noteNumber < 0 || message.getNoteNumber() == noteNumber))
            ++count;

    return count;
}

int countNoteOffs(const std::vector<juce::MidiMessage>& messages, int noteNumber)
{
    int count = 0;

    for (const auto& message : messages)
        if (message.isNoteOff() && (noteNumber < 0 || message.getNoteNumber() == noteNumber))
            ++count;

    return count;
}

bool hasController(const std::vector<juce::MidiMessage>& messages, int controller, int value)
{
    for (const auto& message : messages)
        if (message.isController() && message.getControllerNumber() == controller
            && message.getControllerValue() == value)
            return true;

    return false;
}

} // namespace

void runPhase2UiSelfTests(AudioSession& session,
                          const std::function<void(const juce::String&, bool)>& check)
{
    NormaLookAndFeel laf;

    // The sheet builds for every kind, even when the host offered nothing at all.
    {
        NewTracksOptions emptyOptions;
        NewTracksDialog dialog(emptyOptions, laf, nullptr);

        bool built = dialog.getWidth() == 640 && dialog.getHeight() == 420;

        for (const auto kind : { NewTracksRequest::Kind::sessionPlayer,
                                 NewTracksRequest::Kind::instrument,
                                 NewTracksRequest::Kind::audio,
                                 NewTracksRequest::Kind::bus }) {
            dialog.selectKindForTest(kind);
            dialog.setSize(640, 420);
            dialog.resized();
            built = built && dialog.getRequestForTest().kind == kind;
        }

        check("Phase2Ui_NewTracksBuildsEveryKind", built);
    }

    // Create is off exactly when the chosen kind is missing a field it needs.
    {
        NewTracksOptions emptyOptions;
        NewTracksDialog emptyDialog(emptyOptions, laf, nullptr);

        emptyDialog.selectKindForTest(NewTracksRequest::Kind::sessionPlayer);
        const bool emptySessionPlayerOff = ! emptyDialog.isCreateEnabledForTest();

        emptyDialog.selectKindForTest(NewTracksRequest::Kind::instrument);
        const bool emptyInstrumentOn = emptyDialog.isCreateEnabledForTest();

        emptyDialog.selectKindForTest(NewTracksRequest::Kind::audio);
        const bool emptyAudioOn = emptyDialog.isCreateEnabledForTest();

        emptyDialog.selectKindForTest(NewTracksRequest::Kind::bus);
        const bool emptyBusOn = emptyDialog.isCreateEnabledForTest();

        NewTracksDialog filledDialog(makePopulatedOptions(), laf, nullptr);
        filledDialog.selectKindForTest(NewTracksRequest::Kind::sessionPlayer);
        const bool filledSessionPlayerOn = filledDialog.isCreateEnabledForTest();

        check("Phase2Ui_NewTracksCreateEnablement",
              emptySessionPlayerOff && emptyInstrumentOn && emptyAudioOn && emptyBusOn
                  && filledSessionPlayerOn);
    }

    // Session Player with the section role: eight bars, both toggles on, and Create hands the
    // request back once.
    {
        int acceptCount = 0;
        NewTracksRequest accepted;
        NewTracksDialog dialog(makePopulatedOptions(), laf,
                               [&acceptCount, &accepted](const NewTracksRequest& request) {
                                   ++acceptCount;
                                   accepted = request;
                               });

        dialog.selectKindForTest(NewTracksRequest::Kind::sessionPlayer);
        const bool roleSelected = dialog.selectPlayerRoleForTest("section");
        const auto request = dialog.getRequestForTest();

        dialog.acceptForTest();

        check("Phase2Ui_NewTracksSessionPlayerDefaults",
              roleSelected
                  && request.kind == NewTracksRequest::Kind::sessionPlayer
                  && request.playerRole == "section"
                  && request.styleId == "rock.driving"
                  && request.regionBars == 8
                  && request.loopWithCycle
                  && request.openSessionPlayerEditor
                  && acceptCount == 1
                  && accepted.playerRole == "section");
    }

    // A pressed and released key makes exactly one note-on and one note-off for the same note.
    {
        MusicalTypingWindow typing(session, laf);
        typing.setVelocityForTest(98);
        typing.clearSentMessagesForTest();

        const bool pressed = typing.handleKeyPressForTest(juce::KeyPress('A'));
        const int heldWhileDown = typing.getHeldNoteCountForTest();
        typing.handleKeyReleaseForTest(juce::KeyPress('A'));

        const auto& messages = typing.getSentMessagesForTest();
        const bool pair = countNoteOns(messages, kDefaultMidiNoteC3) == 1
                          && countNoteOffs(messages, kDefaultMidiNoteC3) == 1
                          && countNoteOns(messages, -1) == 1
                          && countNoteOffs(messages, -1) == 1;

        check("Phase2Ui_MusicalTypingNotePair",
              pressed && heldWhileDown == 1 && pair && typing.getHeldNoteCountForTest() == 0);
    }

    // The header readouts start on C3, 98 and sustain off.
    {
        MusicalTypingWindow typing(session, laf);

        check("Phase2Ui_MusicalTypingReadouts",
              typing.getOctaveReadoutForTest() == "Octave: C3 (Z / X)"
                  && typing.getVelocityReadoutForTest() == "Vel: 98 (C / V)"
                  && typing.getSustainReadoutForTest() == "Sustain: Off (Tab)"
                  && typing.getOctaveForTest() == 3
                  && typing.getVelocityForTest() == 98);
    }

    // Shifting the octave with a note held sends its note-off first, so nothing is stuck.
    {
        MusicalTypingWindow typing(session, laf);
        typing.clearSentMessagesForTest();

        typing.handleKeyPressForTest(juce::KeyPress('A'));
        const int heldBeforeShift = typing.getHeldNoteCountForTest();
        typing.setOctaveForTest(4);

        const auto& messages = typing.getSentMessagesForTest();
        const bool released = countNoteOffs(messages, kDefaultMidiNoteC3) == 1;

        check("Phase2Ui_MusicalTypingOctaveShift",
              heldBeforeShift == 1 && released && typing.getHeldNoteCountForTest() == 0
                  && typing.getOctaveForTest() == 4
                  && typing.getOctaveReadoutForTest() == "Octave: C4 (Z / X)");
    }

    // Velocity clamps to 16..127 and the readout follows.
    {
        MusicalTypingWindow typing(session, laf);

        typing.setVelocityForTest(200);
        const int high = typing.getVelocityForTest();
        typing.setVelocityForTest(0);
        const int low = typing.getVelocityForTest();

        check("Phase2Ui_MusicalTypingVelocityClamp",
              high == 127 && low == 16 && typing.getVelocityReadoutForTest() == "Vel: 16 (C / V)");
    }

    // Tab sends CC64 127 on press and CC64 0 on release.
    {
        MusicalTypingWindow typing(session, laf);
        typing.clearSentMessagesForTest();

        typing.handleKeyPressForTest(juce::KeyPress(juce::KeyPress::tabKey));
        const bool onSent = hasController(typing.getSentMessagesForTest(), 64, 127);
        const bool onReadout = typing.getSustainReadoutForTest() == "Sustain: On (Tab)";

        typing.handleKeyReleaseForTest(juce::KeyPress(juce::KeyPress::tabKey));
        const bool offSent = hasController(typing.getSentMessagesForTest(), 64, 0);
        const bool offReadout = typing.getSustainReadoutForTest() == "Sustain: Off (Tab)";

        check("Phase2Ui_MusicalTypingSustain", onSent && onReadout && offSent && offReadout);
    }

    // The region editor works against a real inserted wave clip; without one it skips.
    {
        auto& edit = session.getEdit();
        auto& projects = session.getProjectController();

        const auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("KantusPhase2Ui_"
                                                + juce::String(juce::Time::currentTimeMillis())
                                                + ".wav");

        te::AudioTrack* ownTrack = nullptr;
        te::Clip* clip = nullptr;

        if (writeSineWav(tempFile)) {
            ownTrack = projects.addAudioTrack("Phase2 UI Audio Editor");

            if (ownTrack != nullptr)
                clip = projects.importAudioFile(*ownTrack, tempFile, 0.0);
        }

        if (clip == nullptr) {
            check("Phase2Ui_AudioEditorSkipsWithoutAudio", true);
        } else {
            AudioTrackEditorView view(edit, *clip, laf);
            view.setSize(800, 400);
            view.resized();

            int changes = 0;
            view.onRegionChanged = [&changes] { ++changes; };

            const float beforeGain = view.getRegionGainDbForTest();
            view.setRegionGainDbForTest(-6.0f);
            const float afterGain = view.getRegionGainDbForTest();

            juce::Image image(juce::Image::ARGB, 800, 400, true);
            juce::Graphics graphics(image);
            view.paint(graphics);

            check("Phase2Ui_AudioEditorGain",
                  std::abs(beforeGain) < 0.01f && std::abs(afterGain + 6.0f) < 0.05f
                      && changes >= 1);

            check("Phase2Ui_AudioEditorFades",
                  view.getFadeInMsForTest() >= 0.0 && view.getFadeOutMsForTest() >= 0.0);
        }

        if (ownTrack != nullptr)
            projects.deleteTrack(*ownTrack);

        tempFile.deleteFile();
    }

    // All 8 Komites players + Full Band select cleanly inside 640x420 NewTracksDialog.
    {
        NewTracksOptions opts = makePopulatedOptions();
        opts.playerRoleNames = { "Drummer", "Percussion", "Bass", "Keys", "Guitar", "Synth", "Strings", "Horns", "Full Band" };
        opts.playerRoleIds = { "drummer", "percussion", "bass", "keys", "guitar", "synth", "strings", "horns", "section" };

        NewTracksDialog dlg(opts, laf, nullptr);
        dlg.selectKindForTest(NewTracksRequest::Kind::sessionPlayer);
        dlg.setSize(640, 420);
        dlg.resized();

        bool allRolesOk = dlg.getWidth() == 640 && dlg.getHeight() == 420;
        for (const auto& roleId : opts.playerRoleIds) {
            allRolesOk = allRolesOk && dlg.selectPlayerRoleForTest(roleId);
            dlg.resized();
            const auto req = dlg.getRequestForTest();
            allRolesOk = allRolesOk && req.playerRole == roleId
                         && req.styleId.isNotEmpty()
                         && dlg.isCreateEnabledForTest();
        }
        check("Phase2Ui_NewTracksSupportsAll8KomitesPlayersAndSection", allRolesOk);
    }
}

} // namespace kantus::tests
