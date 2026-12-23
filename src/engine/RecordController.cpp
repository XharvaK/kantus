#include "engine/RecordController.h"

#include "engine/AudioSession.h"
#include "engine/DrumMachineKitController.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/TrackStacks.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kRecordSettingsNode { "kantusRecordSettings" };
const juce::Identifier kCountInKindProp { "countInKind" };
const juce::Identifier kCountInBarsProp { "countInBars" };
const juce::Identifier kCountInBeatsProp { "countInBeats" };
const juce::Identifier kAutoInputMonitoringProp { "autoInputMonitoring" };
const juce::Identifier kReplaceEnabledProp { "replaceEnabled" };

juce::ValueTree getSettings(const te::Edit& edit)
{
    return edit.state.getChildWithName(kRecordSettingsNode);
}

juce::ValueTree ensureSettings(te::Edit& edit)
{
    auto settings = edit.state.getChildWithName(kRecordSettingsNode);
    if (!settings.isValid()) {
        settings = juce::ValueTree(kRecordSettingsNode);
        edit.state.addChild(settings, -1, nullptr);
    }
    return settings;
}

bool isRecordableTrack(const te::AudioTrack& track)
{
    return !ProjectController::isAuxBusTrack(track);
}

} // namespace

//==============================================================================
RecordController::CountInMode RecordController::CountInMode::barCount(int count)
{
    CountInMode mode;
    mode.kind = Kind::bars;
    mode.bars = juce::jlimit(RecordController::kMinBars, RecordController::kMaxBars, count);
    mode.beats = 1;
    return mode;
}

RecordController::CountInMode RecordController::CountInMode::beatCount(int count)
{
    CountInMode mode;
    mode.kind = Kind::beats;
    mode.bars = 1;
    mode.beats = juce::jlimit(RecordController::kMinBeats, RecordController::kMaxBeats, count);
    return mode;
}

juce::String RecordController::CountInMode::toString() const
{
    switch (kind) {
        case Kind::off: return "off";
        case Kind::bars: return juce::String(bars) + (bars == 1 ? " bar" : " bars");
        case Kind::beats: return juce::String(beats) + (beats == 1 ? " beat" : " beats");
    }
    return "off";
}

RecordController::CountInMode RecordController::CountInMode::fromString(const juce::String& text)
{
    const auto trimmed = text.trim().toLowerCase();
    if (trimmed.isEmpty() || trimmed == "off" || trimmed == "none")
        return off();

    if (trimmed == "1beat" || trimmed == "onebeat" || trimmed == "beat" || trimmed == "1 beat")
        return beatCount(1);
    if (trimmed == "2beats" || trimmed == "twobeat" || trimmed == "2 beat" || trimmed == "2 beats")
        return beatCount(2);

    if (trimmed.endsWith("bars") || trimmed.endsWith("bar")) {
        const auto digits = trimmed.retainCharacters("0123456789");
        if (digits.isNotEmpty())
            return barCount(digits.getIntValue());
    }

    if (trimmed.contains("bar")) {
        const auto digits = trimmed.retainCharacters("0123456789");
        if (digits.isNotEmpty())
            return barCount(digits.getIntValue());
    }

    if (trimmed.contains("beat")) {
        const auto digits = trimmed.retainCharacters("0123456789");
        if (digits.isNotEmpty())
            return beatCount(digits.getIntValue());
    }

    return off();
}

RecordController::Result RecordController::Result::success(const juce::String& id, const juce::String& text)
{
    Result r;
    r.ok = true;
    r.commandId = id;
    r.message = text;
    return r;
}

RecordController::Result RecordController::Result::failure(const juce::String& id,
                                                           const juce::String& code,
                                                           const juce::String& text)
{
    Result r;
    r.ok = false;
    r.commandId = id;
    r.errorCode = code;
    r.message = text;
    return r;
}

//==============================================================================
juce::StringArray RecordController::getCommandIds()
{
    return {
        "kantus.record.setCountIn",
        "kantus.record.toggleCountIn",
        "kantus.record.toggleReplace",
        "kantus.record.setInput",
        "kantus.record.setAutoInputMonitoring"
    };
}

juce::var RecordController::describeCommands()
{
    juce::Array<juce::var> list;
    auto addCmd = [&list](const juce::String& id, const juce::String& desc, const juce::StringArray& argNames) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("id", id);
        obj->setProperty("description", desc);
        juce::Array<juce::var> argsArr;
        for (const auto& a : argNames)
            argsArr.add(a);
        obj->setProperty("args", argsArr);
        list.add(juce::var(obj.release()));
    };

    addCmd("kantus.record.setCountIn", "Set the count-in mode: off, 1 to 6 bars, 1 beat or 2 beats.", { "mode" });
    addCmd("kantus.record.toggleCountIn", "Toggle the count-in on (one bar) or off.", {});
    addCmd("kantus.record.toggleReplace", "Enable or disable replace recording.", { "enabled" });
    addCmd("kantus.record.setInput", "Assign an audio input device and channel pair to a track.",
           { "trackIndex", "device", "channel", "stereo" });
    addCmd("kantus.record.setAutoInputMonitoring", "Enable or disable Auto Input Monitoring.", { "enabled" });
    return juce::var(list);
}

//==============================================================================
RecordController::TargetResolution RecordController::resolveRecordTarget(const te::Edit& edit,
                                                                          const ProjectController& controller,
                                                                          int preferredTrackIndex)
{
    TargetResolution resolution;
    const auto tracks = te::getAudioTracks(edit);

    if (preferredTrackIndex >= 0 && preferredTrackIndex < tracks.size()) {
        if (auto* preferred = tracks.getUnchecked(preferredTrackIndex)) {
            // A selected pad or conductor records into the conductor, like it plays from it.
            auto* recordTarget = preferred;

            if (auto* conductor = DrumMachineKitController::resolveDrummerTarget(*preferred))
                recordTarget = conductor;
            else if (auto* stack = TrackStacks::findMidiSummingStackForTrack(*preferred))
                if (auto* stackConductor = TrackStacks::findConductor(*stack))
                    recordTarget = stackConductor;

            if (isRecordableTrack(*recordTarget)) {
                resolution.trackIndex = tracks.indexOf(recordTarget);
                resolution.fromSelection = true;
                return resolution;
            }
        }
    }

    for (int i = 0; i < tracks.size(); ++i) {
        auto* track = tracks.getUnchecked(i);
        if (track != nullptr && isRecordableTrack(*track) && controller.isTrackArmed(*track)) {
            resolution.trackIndex = i;
            resolution.fromArm = true;
            return resolution;
        }
    }

    // Deliberately no fallback to track 0. Recording into a track the user did
    // not select or arm is a silent data trap.
    return resolution;
}

//==============================================================================
float RecordController::measureFilePeak(const juce::File& file)
{
    if (! file.existsAsFile())
        return -1.0f;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return -1.0f;

    const int channels = static_cast<int>(reader->numChannels);
    std::vector<juce::Range<float>> ranges(static_cast<std::size_t>(std::max(1, channels)));
    reader->readMaxLevels(0, reader->lengthInSamples, ranges.data(), channels);

    float peak = 0.0f;
    for (const auto& r : ranges)
        peak = std::max(peak, std::max(std::abs(r.getStart()), std::abs(r.getEnd())));
    return peak;
}

juce::String RecordController::describeTakeLevel(float peakLinear)
{
    if (peakLinear < 0.0f)
        return {};

    const float peakDb = juce::Decibels::gainToDecibels(peakLinear, -120.0f);
    if (peakDb >= -0.1f)
        return "The take clipped (peak " + juce::String(peakDb, 1)
               + " dBFS). Turn the interface's input gain down a little and record again.";
    if (peakDb < -80.0f)
        return "Nothing was heard in this take. Check the cable, the track's Input and the gain on the interface.";
    if (peakDb < -24.0f)
        return "The take is quiet (peak " + juce::String(peakDb, 1)
               + " dBFS). Turn up the input gain on the interface; aim for peaks around -12 dBFS.";
    return {};
}

te::InputDevice::MonitorMode RecordController::monitorModeForArm(bool armed, bool autoInputMonitoring)
{
    if (!armed)
        return te::InputDevice::MonitorMode::off;

    return autoInputMonitoring ? te::InputDevice::MonitorMode::automatic
                               : te::InputDevice::MonitorMode::on;
}

bool RecordController::isAutoInputMonitoringEnabled(const te::Edit& edit)
{
    // Off unless turned on in the Record settings: arming a track must not start monitoring;
    // the I button does that (Doc, 2026-12-07).
    const auto settings = getSettings(edit);
    if (settings.isValid())
        return static_cast<bool>(settings.getProperty(kAutoInputMonitoringProp, false));
    return false;
}

void RecordController::setAutoInputMonitoringEnabled(te::Edit& edit, bool enabled)
{
    ensureSettings(edit).setProperty(kAutoInputMonitoringProp, enabled, nullptr);
}

//==============================================================================
std::vector<int> RecordController::channelsForInput(int firstChannel, bool stereo)
{
    const int start = std::max(0, firstChannel);
    if (stereo)
        return { start, start + 1 };
    return { start };
}

std::vector<RecordController::InputConflict> RecordController::findInputConflicts(
    const std::vector<InputRoute>& routes)
{
    std::vector<InputConflict> conflicts;

    for (std::size_t i = 0; i < routes.size(); ++i) {
        for (std::size_t j = i + 1; j < routes.size(); ++j) {
            const auto& a = routes[i];
            const auto& b = routes[j];
            if (a.trackIndex == b.trackIndex || a.deviceName.isEmpty() || b.deviceName.isEmpty())
                continue;
            if (a.deviceName != b.deviceName)
                continue;

            const auto aChannels = channelsForInput(a.firstChannel, a.numChannels > 1);
            const auto bChannels = channelsForInput(b.firstChannel, b.numChannels > 1);
            for (int channel : aChannels) {
                if (std::find(bChannels.begin(), bChannels.end(), channel) != bChannels.end()) {
                    InputConflict conflict;
                    conflict.firstTrackIndex = a.trackIndex;
                    conflict.secondTrackIndex = b.trackIndex;
                    conflict.deviceName = a.deviceName;
                    conflict.channel = channel;
                    conflict.message = "Input conflict: " + a.deviceName + " channel "
                                       + juce::String(channel + 1) + " is used by tracks "
                                       + juce::String(a.trackIndex + 1) + " and "
                                       + juce::String(b.trackIndex + 1) + ".";
                    conflicts.push_back(std::move(conflict));
                }
            }
        }
    }

    return conflicts;
}

juce::String RecordController::describeConflicts(const std::vector<InputConflict>& conflicts)
{
    if (conflicts.empty())
        return {};

    juce::StringArray lines;
    for (const auto& conflict : conflicts)
        lines.add(conflict.message);
    return lines.joinIntoString("\n");
}

bool RecordController::setTrackInputRouting(ProjectController& controller,
                                            te::AudioTrack& track,
                                            const juce::String& deviceName,
                                            int firstChannel,
                                            bool stereo)
{
    return controller.setTrackInputRouting(track, deviceName, firstChannel, stereo);
}

//==============================================================================
RecordController::CountInMode RecordController::getCountInMode(const te::Edit& edit)
{
    const auto settings = getSettings(edit);
    if (settings.isValid()) {
        const auto kind = settings.getProperty(kCountInKindProp).toString();
        if (kind == "bars")
            return CountInMode::barCount(static_cast<int>(settings.getProperty(kCountInBarsProp, 1)));
        if (kind == "beats")
            return CountInMode::beatCount(static_cast<int>(settings.getProperty(kCountInBeatsProp, 1)));
    }

    switch (edit.getCountInMode()) {
        case te::Edit::CountIn::oneBar: return CountInMode::barCount(1);
        case te::Edit::CountIn::twoBar: return CountInMode::barCount(2);
        case te::Edit::CountIn::oneBeat: return CountInMode::beatCount(1);
        case te::Edit::CountIn::twoBeat: return CountInMode::beatCount(2);
        case te::Edit::CountIn::none: break;
    }

    return CountInMode::off();
}

bool RecordController::setCountInMode(te::Edit& edit, const CountInMode& mode)
{
    auto settings = ensureSettings(edit);
    switch (mode.kind) {
        case CountInMode::Kind::off:
            settings.setProperty(kCountInKindProp, "off", nullptr);
            break;
        case CountInMode::Kind::bars:
            settings.setProperty(kCountInKindProp, "bars", nullptr);
            settings.setProperty(kCountInBarsProp, juce::jlimit(kMinBars, kMaxBars, mode.bars), nullptr);
            break;
        case CountInMode::Kind::beats:
            settings.setProperty(kCountInKindProp, "beats", nullptr);
            settings.setProperty(kCountInBeatsProp, juce::jlimit(kMinBeats, kMaxBeats, mode.beats), nullptr);
            break;
    }

    edit.setCountInMode(engineCountInMode(mode));
    return true;
}

te::Edit::CountIn RecordController::engineCountInMode(const CountInMode& mode)
{
    switch (mode.kind) {
        case CountInMode::Kind::off:
            return te::Edit::CountIn::none;
        case CountInMode::Kind::beats:
            return mode.beats >= 2 ? te::Edit::CountIn::twoBeat : te::Edit::CountIn::oneBeat;
        case CountInMode::Kind::bars:
            break;
    }

    // Tracktion 3.5.0 only offers one and two bar pre-rolls. Longer Kantus
    // count-ins run as a manual pre-roll by AudioSession, so the engine count-in
    // stays off to avoid a second, shorter pre-roll at the record point.
    if (mode.bars > 2)
        return te::Edit::CountIn::none;
    return mode.bars >= 2 ? te::Edit::CountIn::twoBar : te::Edit::CountIn::oneBar;
}

bool RecordController::needsManualPreroll(const CountInMode& mode)
{
    return mode.kind == CountInMode::Kind::bars && mode.bars > 2;
}

int RecordController::countInBeats(const te::Edit& edit, const CountInMode& mode, double atBeat)
{
    if (mode.kind == CountInMode::Kind::off)
        return 0;
    if (mode.kind == CountInMode::Kind::beats)
        return mode.beats;

    const auto time = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, atBeat)));
    const auto& sig = edit.tempoSequence.getTimeSigAt(time);
    const int numerator = sig.numerator.get();
    return std::max(1, mode.bars) * std::max(1, numerator);
}

RecordController::CountInMode RecordController::toggleCountIn(const te::Edit& edit)
{
    const auto current = getCountInMode(edit);
    if (current.isOff())
        return CountInMode::barCount(1);
    return CountInMode::off();
}

//==============================================================================
bool RecordController::isReplaceEnabled(const te::Edit& edit)
{
    const auto settings = getSettings(edit);
    return settings.isValid() && static_cast<bool>(settings.getProperty(kReplaceEnabledProp, false));
}

void RecordController::setReplaceEnabled(te::Edit& edit, bool enabled)
{
    ensureSettings(edit).setProperty(kReplaceEnabledProp, enabled, nullptr);
}

//==============================================================================
void RecordController::beginRecordPass(te::Edit& edit)
{
    undo::beginTransaction(edit, "Record");
}

bool RecordController::isInsideRecordPass(const te::Edit& edit)
{
    // Kept name based on purpose. JUCE's UndoManager has no transaction identity: the ActionSet that
    // holds a transaction is private, getTimeOfUndoTransaction has millisecond resolution and is set at
    // the first action, and beginNewTransaction only records a name for the next action. A pass token
    // would need a no-op marker action, which would leave an empty Undo step for every pass that
    // captures nothing. AudioSession::applyQuickPunchPreRoll keeps a time based fallback for the renamed case.
    // Tracktion only offers a non-const undo manager accessor. This reads the transaction name only.
    auto& um = const_cast<te::Edit&>(edit).getUndoManager();
    return um.getCurrentTransactionName().startsWithIgnoreCase("Record");
}

bool RecordController::finishRecordPass(te::Edit& edit,
                                        ProjectController& controller,
                                        te::AudioTrack& track,
                                        const juce::Array<te::Clip*>& recordedClips,
                                        bool wasCycleRecording)
{
    const bool insideRecordTransaction = isInsideRecordPass(edit);
    return controller.ingestRecordedClips(track, recordedClips, wasCycleRecording, !insideRecordTransaction);
}

//==============================================================================
RecordController::Result RecordController::applyCommand(AudioSession& session,
                                                        const juce::String& commandId,
                                                        const juce::var& args)
{
    auto result = applyCommand(session.getEdit(), commandId, args);
    if (result.ok) {
        if (commandId == "kantus.record.setCountIn" || commandId == "kantus.record.toggleCountIn"
            || commandId == "kantus.record.toggleReplace"
            || commandId == "kantus.record.setAutoInputMonitoring"
            || commandId == "kantus.record.setInput") {
            session.getSessionSafety().markEdited();
        }
        session.notifySessionMutated();
    }
    return result;
}

RecordController::Result RecordController::applyCommand(te::Edit& edit,
                                                        const juce::String& commandId,
                                                        const juce::var& args)
{
    if (commandId == "kantus.record.setCountIn") {
        if (!args.isObject() || !args.hasProperty("mode"))
            return Result::failure(commandId, "missingMode", "setCountIn requires a mode.");

        const auto mode = CountInMode::fromString(args.getProperty("mode", "").toString());
        setCountInMode(edit, mode);
        return Result::success(commandId, "Count-in set to " + mode.toString());
    }

    if (commandId == "kantus.record.toggleCountIn") {
        const auto mode = toggleCountIn(edit);
        setCountInMode(edit, mode);
        return Result::success(commandId, mode.isOff() ? "Count-in off" : "Count-in " + mode.toString());
    }

    if (commandId == "kantus.record.toggleReplace") {
        const bool enabled = (args.isObject() && args.hasProperty("enabled"))
                                 ? static_cast<bool>(args.getProperty("enabled", false))
                                 : !isReplaceEnabled(edit);
        setReplaceEnabled(edit, enabled);
        return Result::success(commandId, enabled ? "Replace recording on" : "Replace recording off");
    }

    if (commandId == "kantus.record.setAutoInputMonitoring") {
        if (!args.isObject() || !args.hasProperty("enabled"))
            return Result::failure(commandId, "missingEnabled", "setAutoInputMonitoring requires enabled.");
        const bool enabled = static_cast<bool>(args.getProperty("enabled", true));
        setAutoInputMonitoringEnabled(edit, enabled);
        return Result::success(commandId, enabled ? "Auto Input Monitoring on" : "Auto Input Monitoring off");
    }

    if (commandId == "kantus.record.setInput") {
        if (!args.isObject())
            return Result::failure(commandId, "missingArgs", "setInput requires an arguments object.");

        const int trackIndex = static_cast<int>(args.getProperty("trackIndex", -1));
        const auto tracks = te::getAudioTracks(edit);
        if (trackIndex < 0 || trackIndex >= tracks.size())
            return Result::failure(commandId, "badTrackIndex", "No track at index " + juce::String(trackIndex));

        auto* track = tracks.getUnchecked(trackIndex);
        if (track == nullptr)
            return Result::failure(commandId, "badTrackIndex", "No track at index " + juce::String(trackIndex));

        ProjectController controller(edit.engine, edit);
        const auto device = args.getProperty("device", "").toString();
        const int channel = static_cast<int>(args.getProperty("channel", 0));
        const bool stereo = static_cast<bool>(args.getProperty("stereo", false));
        if (!setTrackInputRouting(controller, *track, device, channel, stereo))
            return Result::failure(commandId, "routingFailed", "Could not assign that input to the track.");

        return Result::success(commandId,
                               "Track " + juce::String(trackIndex + 1) + " input set to " + device
                                   + (stereo ? " channels " : " channel ")
                                   + juce::String(channel + 1)
                                   + (stereo ? juce::String("-") + juce::String(channel + 2) : juce::String()));
    }

    return Result::failure(commandId, "unknownCommand", "Unknown record command: " + commandId);
}

} // namespace kantus
