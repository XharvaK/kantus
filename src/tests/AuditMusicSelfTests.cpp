#include "tests/AuditMusicSelfTests.h"

#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <memory>
#include <optional>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

constexpr double kAuditSampleRate = 48000.0;
constexpr double kBeatTolerance = 1.0e-3;
constexpr double kValueTolerance = 1.0e-2;
constexpr double kSilentDb = -80.0;
constexpr double kAudibleDb = -30.0;

bool nearValue(double a, double b, double tolerance = kValueTolerance) noexcept
{
    return std::abs(a - b) <= tolerance;
}

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

bool writeToneWav(const juce::File& file, double durationSeconds)
{
    const int numSamples = static_cast<int>(kAuditSampleRate * durationSeconds);
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / kAuditSampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || !output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(kAuditSampleRate)
                             .withNumChannels(2)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

// The volume entry of a track, the lane the gesture and region cases write to.
AutomationController::ParameterRef findVolumeRef(te::Track& track)
{
    for (const auto& ref : AutomationController::collectParameters(track)) {
        if (ref.isVolume && ref.parameter != nullptr)
            return ref;
    }

    return {};
}

// The first automatable parameter of a plugin, or null.
te::AutomatableParameter* firstParameter(te::Plugin* plugin)
{
    if (plugin == nullptr)
        return nullptr;

    for (auto* parameter : plugin->getAutomatableParameters()) {
        if (parameter != nullptr)
            return parameter;
    }

    return nullptr;
}

// Sets a parameter to a normalized UI value, the way a user moving the control does.
void setNormalized(te::AutomatableParameter& parameter, float normalized)
{
    parameter.setParameter(AutomationController::toParameterValue(parameter, normalized),
                           juce::dontSendNotification);
}

// One gesture from startBeat to endBeat at the parameter's current value.
void writeGesture(AutomationController& automation, te::AutomatableParameter& parameter,
                  double startBeat, double sampleBeat, double endBeat)
{
    automation.beginGesture(parameter, startBeat);
    automation.noteGestureValue(parameter, sampleBeat);
    automation.endGesture(parameter, endBeat);
}

// Renders the first 1.5 seconds of an edit to a WAV and returns its sample peak in dBFS.
// Peak of a render after fromSeconds. The volume plugin ramps its gain over the first block, so the
// first few ms of a render carry the previous level even when the automation is already at silence.
std::optional<double> renderTailPeakDb(ExportController& exporter, const juce::File& file, double fromSeconds)
{
    ExportSettings settings;
    settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                   te::TimePosition::fromSeconds(1.5));

    if (!exporter.exportTo(file, settings).success)
        return std::nullopt;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return std::nullopt;

    const auto first = static_cast<juce::int64>(fromSeconds * reader->sampleRate);
    const auto count = static_cast<int>(reader->lengthInSamples - first);

    if (count <= 0)
        return std::nullopt;

    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), count);
    reader->read(&buffer, 0, count, first, true, true);

    float peak = 0.0f;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        peak = std::max(peak, buffer.getMagnitude(channel, 0, count));

    return static_cast<double>(juce::Decibels::gainToDecibels(peak, -200.0f));
}

void runAutomationKeyCases(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto* track = project.addAudioTrack("Audit M6 Duplicates");

    bool commandOk = false;
    bool activeOk = false;
    bool ambiguousOk = false;

    if (track != nullptr) {
        auto& plugins = session.getPluginHostManager();
        auto first = plugins.insertBuiltInOnTrack(*track, te::CompressorPlugin::xmlTypeName);
        auto second = plugins.insertBuiltInOnTrack(*track, te::CompressorPlugin::xmlTypeName);
        auto* firstParam = firstParameter(first.get());
        auto* secondParam = firstParameter(second.get());

        if (first != nullptr && second != nullptr && firstParam != nullptr && secondParam != nullptr) {
            const auto secondKey = AutomationController::parameterKey(*secondParam);
            AutomationController automation(edit);

            // Addressed by key, the second instance takes the point and the first stays empty.
            CommandService service(session);
            auto args = makeObject();
            setProp(args, "trackId", track->itemID.toString());
            setProp(args, "parameterId", secondKey);
            setProp(args, "beat", 4.0);
            setProp(args, "normalized", 0.25);
            const auto result = service.execute("automation.addPoint", args, "audit-m6-key");

            commandOk = result.status == "applied_verified"
                        && automation.getPoints(*secondParam).size() == 1
                        && automation.getPoints(*firstParam).empty();

            // The active lane keeps the second instance by its key.
            automation.setActiveAutomationParameter(*track, secondKey);
            const auto active = automation.getActiveAutomationParameter(*track);
            activeOk = active.parameter.get() == secondParam && active.key == secondKey;

            // The plain id is shared by both instances, so the command must refuse it.
            auto plain = makeObject();
            setProp(plain, "trackId", track->itemID.toString());
            setProp(plain, "parameterId", firstParam->paramID);
            setProp(plain, "beat", 8.0);
            setProp(plain, "normalized", 0.5);
            const auto rejected = service.execute("automation.addPoint", plain, "audit-m6-plain");

            ambiguousOk = rejected.status == "rejected"
                          && rejected.errorCode == "rejected.bad_args"
                          && automation.getPoints(*firstParam).empty()
                          && automation.getPoints(*secondParam).size() == 1;
        }
    }

    check("Audit M6 automation command targets the second of two identical plugins", commandOk);
    check("Audit M6 active lane keeps the second of two identical plugins", activeOk);
    check("Audit M6 ambiguous plain parameter id is rejected", ambiguousOk);

    if (track != nullptr)
        project.deleteTrack(*track);
}

void runGestureCases(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    // Rewriting a passage over the same range leaves no point from the first pass inside it.
    {
        auto* track = project.addAudioTrack("Audit M10 Rewrite");
        bool ok = false;

        if (track != nullptr) {
            AutomationController automation(edit);
            automation.setTrackMode(*track, AutomationController::Mode::touch);
            const auto volume = findVolumeRef(*track);

            if (volume.parameter != nullptr) {
                automation.clear(*volume.parameter);

                setNormalized(*volume.parameter, 0.3f);
                writeGesture(automation, *volume.parameter, 4.0, 6.0, 8.0);

                setNormalized(*volume.parameter, 0.7f);
                writeGesture(automation, *volume.parameter, 4.0, 6.0, 8.0);

                bool stale = false;
                bool sawNew = false;

                for (const auto& point : automation.getPoints(*volume.parameter)) {
                    if (point.beat > 4.0 + kBeatTolerance && point.beat < 8.0 - kBeatTolerance) {
                        if (nearValue(point.value, 0.7))
                            sawNew = true;
                        else
                            stale = true;
                    }
                }

                ok = !stale && sawNew;
                automation.clear(*volume.parameter);
            }

            automation.setTrackMode(*track, AutomationController::Mode::read);
        }

        check("Audit M10 rewriting a passage replaces the old points", ok);

        if (track != nullptr)
            project.deleteTrack(*track);
    }

    // Touch lets go and the curve returns to the existing value one edge step later.
    {
        auto* track = project.addAudioTrack("Audit M10 Touch Return");
        bool ok = false;

        if (track != nullptr) {
            AutomationController automation(edit);
            automation.setTrackMode(*track, AutomationController::Mode::touch);
            const auto volume = findVolumeRef(*track);

            if (volume.parameter != nullptr) {
                automation.clear(*volume.parameter);
                automation.addPoint(*volume.parameter, 0.0, 0.5f);
                automation.addPoint(*volume.parameter, 16.0, 0.5f);

                setNormalized(*volume.parameter, 0.9f);
                writeGesture(automation, *volume.parameter, 4.0, 5.0, 6.0);

                const bool heldDuringGesture = nearValue(automation.valueAt(*volume.parameter, 5.0), 0.9);
                const bool returnedAfter = nearValue(automation.valueAt(*volume.parameter, 7.0), 0.5);
                ok = heldDuringGesture && returnedAfter;
                automation.clear(*volume.parameter);
            }

            automation.setTrackMode(*track, AutomationController::Mode::read);
        }

        check("Audit M10 touch returns to the existing curve after release", ok);

        if (track != nullptr)
            project.deleteTrack(*track);
    }
}

void runPunchCases(AudioSession& session, const CheckFn& check)
{
    // The lead is 0.15 s. At 120 BPM that is 0.3 beats, which the cases below use.
    PunchController::Settings punch;
    punch.enabled = true;
    punch.startBeat = 8.0;
    punch.endBeat = 12.0;
    constexpr double kLeadBeats = 0.3;

    const bool startsEarly = PunchController::gate(7.8, punch, false, 1.0e-4, kLeadBeats)
                                 == PunchController::GateAction::beginRecording
                             && PunchController::gate(7.8, punch, false)
                                 == PunchController::GateAction::none;
    // Without the lead the take stops at beat 12. With it, the take runs on to beat 12.3.
    const bool stopsLate = PunchController::gate(12.1, punch, true, 1.0e-4, kLeadBeats)
                               == PunchController::GateAction::none
                           && PunchController::gate(12.35, punch, true, 1.0e-4, kLeadBeats)
                               == PunchController::GateAction::stopRecording;

    check("Audit M7 punch gate starts before the punch-in point", startsEarly && stopsLate);

    // The trim is driven directly on a clip, so the check does not depend on a live take.
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit M7 Trim");

    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusAuditMusic_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();
    const auto toneWav = tempDir.getChildFile("AuditM7Tone.wav");
    const bool toneOk = writeToneWav(toneWav, 2.0);

    bool trimOk = false;

    if (track != nullptr && toneOk) {
        auto* clip = controller.importAudioFile(*track, toneWav, 0.0);

        if (clip != nullptr) {
            // Trim the clip to beats 1 to 3. The expected times come from the edit's own tempo map.
            const auto& tempo = edit->tempoSequence;
            const auto punchStart = tempo.toTime(te::BeatPosition::fromBeats(1.0)).inSeconds();
            const auto punchEnd = tempo.toTime(te::BeatPosition::fromBeats(3.0)).inSeconds();

            juce::Array<te::Clip*> clips;
            clips.add(clip);
            PunchController::trimPassClips(*edit, clips, 1.0, 3.0);

            const auto position = clip->getPosition();
            const bool startOk = nearValue(position.getStart().inSeconds(), punchStart, 1.0e-3);
            const bool endOk = nearValue(position.getEnd().inSeconds(), punchEnd, 1.0e-3);
            // The audio stays on the timeline: the offset moves with the start.
            const bool syncOk = nearValue(position.getOffset().inSeconds(), punchStart, 1.0e-3);

            bool fadeOk = false;
            if (auto* audio = dynamic_cast<te::AudioClipBase*>(clip))
                fadeOk = nearValue(audio->getFadeIn().inSeconds(), 0.005, 1.0e-4)
                         && nearValue(audio->getFadeOut().inSeconds(), 0.005, 1.0e-4);

            trimOk = startOk && endOk && syncOk && fadeOk;
        }
    }

    check("Audit M7 autopunch take is trimmed to the punch range", trimOk);
    tempDir.deleteRecursively();
}

void runOffRegionCases(AudioSession& session, const CheckFn& check)
{
    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusAuditOff_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();
    const auto toneWav = tempDir.getChildFile("AuditOffTone.wav");
    const bool toneOk = writeToneWav(toneWav, 2.0);

    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit Off Region");

    bool ok = false;
    double readPeakForName = 0.0;
    double offPeakForName = 0.0;

    if (track != nullptr && toneOk) {
        auto* clip = controller.importAudioFile(*track, toneWav, 0.0);
        const auto volume = findVolumeRef(*track);

        if (clip != nullptr && volume.parameter != nullptr) {
            // Region volume at the bottom of its range for the whole clip.
            AutomationController::RegionPoint start;
            start.beat = 0.0;
            start.value = 0.0f;
            AutomationController::RegionPoint end;
            end.beat = 4.0;
            end.value = 0.0f;
            std::vector<AutomationController::RegionPoint> points { start, end };

            const bool regionOk = AutomationController::setRegionPoints(*clip, volume.key, points,
                                                                       "Audit Off Region Silence");

            AutomationController automation(*edit);
            ExportController exporter(*edit);

            automation.setTrackMode(*track, AutomationController::Mode::read);
            const auto readPeak = renderTailPeakDb(exporter, tempDir.getChildFile("AuditOffRead.wav"), 0.25);

            automation.setTrackMode(*track, AutomationController::Mode::off);
            const auto offPeak = renderTailPeakDb(exporter, tempDir.getChildFile("AuditOffOff.wav"), 0.25);

            readPeakForName = readPeak.value_or(0.0);
            offPeakForName = offPeak.value_or(0.0);
            ok = regionOk && readPeak.has_value() && offPeak.has_value()
                 && *readPeak < kSilentDb && *offPeak > kAudibleDb;
        }
    }

    check("Audit Off mode silences region automation"
              + juce::String(ok ? "" : ": read peak " + juce::String(readPeakForName, 1) + " dB, off peak "
                                         + juce::String(offPeakForName, 1) + " dB"),
          ok);
    tempDir.deleteRecursively();
}

} // namespace

void runAuditMusicSelfTests(AudioSession& session, const CheckFn& check)
{
    runAutomationKeyCases(session, check);
    runGestureCases(session, check);
    runPunchCases(session, check);
    runOffRegionCases(session, check);
}

} // namespace kantus::tests
