#include "engine/RegionController.h"

#include "engine/ComposeEngine.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

te::AudioClipBase* asAudio(te::Clip& clip)
{
    return dynamic_cast<te::AudioClipBase*>(&clip);
}

te::MidiClip* asMidi(te::Clip& clip)
{
    return dynamic_cast<te::MidiClip*>(&clip);
}

const juce::Identifier kMidiTransposeProp { "kantusMidiTranspose" };
const juce::Identifier kMidiVelocityProp { "kantusMidiVelocity" };
const juce::Identifier kMidiDelayProp { "kantusMidiDelayTicks" };

struct QuantizeChoice {
    const char* logicName;
    const char* engineType;
};

// Logic's note-value names against the engine's beat fractions (a 1/4 note is one beat in 4/4).
const QuantizeChoice kQuantizeChoices[] = {
    { "1/4",   "1 beat" },
    { "1/8",   "1/2 beat" },
    { "1/16",  "1/4 beat" },
    { "1/32",  "1/8 beat" },
    { "1/8T",  "1/3 beat" },
    { "1/16T", "1/6 beat" }
};

const te::AudioClipBase* asAudio(const te::Clip& clip)
{
    return dynamic_cast<const te::AudioClipBase*>(&clip);
}

double clampFade(double seconds, double maxSeconds)
{
    if (!std::isfinite(seconds))
        return 0.0;
    return std::clamp(seconds, 0.0, std::max(0.0, maxSeconds));
}

te::Clip* firstClip(const std::vector<te::Clip*>& clips)
{
    for (auto* clip : clips)
        if (clip != nullptr)
            return clip;

    return nullptr;
}

/** Where a loop of this region ends: at the next region of its track, else with the song, but not
    before a second round. Nothing when the next region follows at once. */
std::optional<te::TimePosition> loopEnd(te::Clip& clip)
{
    const auto hair = te::TimeDuration::fromSeconds(0.001);
    const auto end = clip.getPosition().getEnd();
    std::optional<te::TimePosition> next;
    auto songEnd = end;

    for (auto* track : te::getAudioTracks(clip.edit))
        for (auto* other : track->getClips()) {
            if (other == &clip)
                continue;
            const auto position = other->getPosition();
            songEnd = std::max(songEnd, position.getEnd());
            if (track == clip.getTrack() && position.getStart() > end - hair)
                next = next.has_value() ? std::min(*next, position.getStart()) : position.getStart();
        }

    if (! next.has_value())
        return std::max(songEnd, end + clip.getPosition().getLength());
    return *next > end + hair ? next : std::nullopt;
}

void applyLoop(te::Clip& clip, bool enabled)
{
    if (!clip.canLoop())
        return;

    if (!enabled) {
        clip.disableLooping();
        return;
    }

    if (clip.isLooping())
        return;

    auto& edit = clip.edit;
    const auto position = clip.getPosition();

    if (auto* midiClip = dynamic_cast<te::MidiClip*>(&clip)) {
        const auto lengthBeats = midiClip->getLengthInBeats();

        if (lengthBeats > te::BeatDuration::fromBeats(0.0001)) {
            const auto startBeat = te::BeatPosition::fromBeats(
                position.getOffset().inSeconds()
                * edit.tempoSequence.getBeatsPerSecondAt(position.getStart()));
            midiClip->setLoopRangeBeats({ startBeat, startBeat + lengthBeats });
        }
    } else if (auto* audioClip = dynamic_cast<te::AudioClipBase*>(&clip)) {
        const auto sourceLength = audioClip->getSourceLength();
        const double speed = std::max(0.01, audioClip->getSpeedRatio());
        const auto singleLength = (sourceLength > te::TimeDuration::fromSeconds(0.0))
                                      ? std::min(sourceLength / speed, position.getLength())
                                      : position.getLength();

        if (singleLength > te::Clip::minimumLength) {
            const auto loopStart = te::TimePosition::fromSeconds(position.getOffset().inSeconds());
            audioClip->setLoopRange({ loopStart, loopStart + singleLength });
        }
    }
}

} // namespace

RegionController::Result RegionController::Result::success(const juce::String& text)
{
    Result result;
    result.ok = true;
    result.message = text;
    return result;
}

RegionController::Result RegionController::Result::failure(const juce::String& code,
                                                           const juce::String& text)
{
    Result result;
    result.ok = false;
    result.errorCode = code;
    result.message = text;
    return result;
}

RegionController::Info RegionController::read(const te::Clip& clip)
{
    Info info;
    info.name = clip.getName();

    if (auto* track = clip.getTrack())
        info.trackName = track->getName();

    const auto beatRange = clip.getEditBeatRange();
    info.startBeat = std::max(0.0, beatRange.getStart().inBeats());
    info.lengthBeats = std::max(0.0, beatRange.getLength().inBeats());

    info.isMidi = dynamic_cast<const te::MidiClip*>(&clip) != nullptr;
    info.canLoop = clip.canLoop();
    info.loopEnabled = clip.isLooping();

    if (const auto* audio = asAudio(clip)) {
        info.canGain = true;
        info.canFade = true;
        info.canTranspose = true;
        info.gainDb = audio->getGainDB();
        info.fadeInSeconds = audio->getFadeIn().inSeconds();
        info.fadeOutSeconds = audio->getFadeOut().inSeconds();
        info.transposeSemitones = audio->getTransposeSemiTones(false);
    }

    if (const auto* midi = dynamic_cast<const te::MidiClip*>(&clip)) {
        info.canMidiParams = true;
        info.canTranspose = true;
        info.transposeSemitones = static_cast<int>(clip.state.getProperty(kMidiTransposeProp, 0));
        info.velocityOffset = static_cast<int>(clip.state.getProperty(kMidiVelocityProp, 0));
        info.delayTicks = static_cast<int>(clip.state.getProperty(kMidiDelayProp, 0));

        const auto& quantisation = midi->getQuantisation();
        const auto typeName = quantisation.getType(false);
        info.quantize = typeName == "(none)" ? juce::String("Off")
                                             : quantizeNameForEngineType(typeName);
        info.quantizeStrength = info.quantize == "Off"
                                    ? 0
                                    : juce::roundToInt(quantisation.getProportion() * 100.0f);
    }

    return info;
}

juce::StringArray RegionController::midiQuantizeChoices()
{
    juce::StringArray choices { "Off" };

    for (const auto& choice : kQuantizeChoices)
        choices.add(choice.logicName);

    return choices;
}

juce::String RegionController::engineQuantizeTypeForName(const juce::String& name)
{
    const auto trimmed = name.trim();
    if (trimmed.isEmpty() || trimmed.equalsIgnoreCase("Off"))
        return "(none)";

    for (const auto& choice : kQuantizeChoices)
        if (trimmed.equalsIgnoreCase(choice.logicName))
            return choice.engineType;

    return "(none)";
}

juce::String RegionController::quantizeNameForEngineType(const juce::String& engineType)
{
    const auto trimmed = engineType.trim();
    if (trimmed.isEmpty() || trimmed == "(none)")
        return "Off";

    for (const auto& choice : kQuantizeChoices)
        if (trimmed.equalsIgnoreCase(choice.engineType))
            return choice.logicName;

    return "Off";
}

RegionController::Result RegionController::setGainDb(te::Clip& clip, float db)
{
    return setGainDb({ &clip }, db);
}

RegionController::Result RegionController::setGainDb(const std::vector<te::Clip*>& clips, float db, bool startTransaction)
{
    if (!std::isfinite(db))
        return Result::failure("invalid_value", "Gain must be a number.");

    auto* first = firstClip(clips);
    int audioCount = 0;

    for (auto* clip : clips)
        if (clip != nullptr && asAudio(*clip) != nullptr)
            ++audioCount;

    if (first == nullptr || audioCount == 0)
        return Result::failure("not_audio", "Gain applies to audio regions only.");

    const float clamped = std::clamp(db, minGainDb, maxGainDb);

    if (startTransaction)
        undo::beginTransaction(first->edit, "Set Region Gain");

    for (auto* clip : clips)
        if (auto* audio = clip != nullptr ? asAudio(*clip) : nullptr)
            audio->setGainDB(clamped);

    return Result::success();
}

RegionController::Result RegionController::setFades(te::Clip& clip,
                                                    double fadeInSeconds,
                                                    double fadeOutSeconds)
{
    return setFades({ &clip }, fadeInSeconds, fadeOutSeconds);
}

RegionController::Result RegionController::setFades(const std::vector<te::Clip*>& clips,
                                                    double fadeInSeconds,
                                                    double fadeOutSeconds,
                                                    bool startTransaction)
{
    auto* first = firstClip(clips);
    int audioCount = 0;

    for (auto* clip : clips)
        if (clip != nullptr && asAudio(*clip) != nullptr)
            ++audioCount;

    if (first == nullptr || audioCount == 0)
        return Result::failure("not_audio", "Fades apply to audio regions only.");

    if (startTransaction)
        undo::beginTransaction(first->edit, "Set Region Fades");

    for (auto* clip : clips) {
        auto* audio = clip != nullptr ? asAudio(*clip) : nullptr;

        if (audio == nullptr)
            continue;

        const double maxLength = std::max(0.0, clip->getPosition().getLength().inSeconds());
        double fadeIn = clampFade(fadeInSeconds, maxLength);
        double fadeOut = clampFade(fadeOutSeconds, maxLength);

        if (fadeIn + fadeOut > maxLength && fadeIn + fadeOut > 0.0) {
            const double scale = maxLength / (fadeIn + fadeOut);
            fadeIn *= scale;
            fadeOut *= scale;
        }

        audio->setFadeIn(te::TimeDuration::fromSeconds(fadeIn));
        audio->setFadeOut(te::TimeDuration::fromSeconds(fadeOut));
    }

    return Result::success();
}

RegionController::Result RegionController::setTranspose(te::Clip& clip, int semitones)
{
    return setTranspose({ &clip }, semitones);
}

RegionController::Result RegionController::setTranspose(const std::vector<te::Clip*>& clips,
                                                        int semitones)
{
    auto* first = firstClip(clips);
    int audioCount = 0;
    int midiCount = 0;

    for (auto* clip : clips) {
        if (clip == nullptr)
            continue;
        if (asAudio(*clip) != nullptr)
            ++audioCount;
        else if (asMidi(*clip) != nullptr)
            ++midiCount;
    }

    if (first == nullptr || (audioCount == 0 && midiCount == 0))
        return Result::failure("not_transposable", "Transpose applies to audio and MIDI regions.");

    undo::beginTransaction(first->edit, "Transpose Region");

    for (auto* clip : clips) {
        if (clip == nullptr)
            continue;

        if (auto* audio = asAudio(*clip)) {
            audio->setTranspose(std::clamp(semitones, -maxTransposeSemitones, maxTransposeSemitones));
        } else if (asMidi(*clip) != nullptr) {
            clip->state.setProperty(kMidiTransposeProp,
                                    std::clamp(semitones, -maxMidiTransposeSemitones,
                                               maxMidiTransposeSemitones),
                                    &first->edit.getUndoManager());
        }
    }

    return Result::success();
}

RegionController::Result RegionController::setMidiParams(te::Clip& clip,
                                                         std::optional<juce::String> quantize,
                                                         std::optional<int> quantizeStrength,
                                                         std::optional<int> velocity,
                                                         std::optional<int> delayTicks,
                                                         bool startTransaction)
{
    return setMidiParams({ &clip }, std::move(quantize), quantizeStrength, velocity, delayTicks,
                         startTransaction);
}

RegionController::Result RegionController::setMidiParams(const std::vector<te::Clip*>& clips,
                                                         std::optional<juce::String> quantize,
                                                         std::optional<int> quantizeStrength,
                                                         std::optional<int> velocity,
                                                         std::optional<int> delayTicks,
                                                         bool startTransaction)
{
    auto* first = firstClip(clips);

    if (first == nullptr)
        return Result::failure("no_region", "Select a MIDI region first.");

    if (! quantize.has_value() && ! quantizeStrength.has_value() && ! velocity.has_value()
        && ! delayTicks.has_value())
        return Result::failure("no_values", "Pass at least one MIDI region parameter.");

    if (quantize.has_value() && quantize->trim().isNotEmpty()
        && ! quantize->equalsIgnoreCase("Off")
        && engineQuantizeTypeForName(*quantize) == "(none)")
        return Result::failure("unsupported_quantize",
                               "Quantize must be Off, 1/4, 1/8, 1/16, 1/32, 1/8T or 1/16T.");

    if (quantizeStrength.has_value() && (*quantizeStrength < 0 || *quantizeStrength > 100))
        return Result::failure("invalid_strength", "Q-Strength runs from 0 to 100 percent.");

    if (velocity.has_value()
        && (*velocity < -maxMidiVelocityOffset || *velocity > maxMidiVelocityOffset))
        return Result::failure("invalid_velocity",
                               "Velocity runs from -99 to +99.");

    if (delayTicks.has_value()
        && (*delayTicks < -maxMidiDelayTicks || *delayTicks > maxMidiDelayTicks))
        return Result::failure("invalid_delay", "Delay runs from -1920 to +1920 ticks.");

    bool anyMidi = false;
    for (auto* clip : clips)
        if (clip != nullptr && asMidi(*clip) != nullptr)
            anyMidi = true;

    if (! anyMidi)
        return Result::failure("not_midi", "MIDI region parameters apply to MIDI regions only.");

    if (startTransaction)
        undo::beginTransaction(first->edit, "Set MIDI Region Parameters");
    auto& undoManager = first->edit.getUndoManager();

    for (auto* clip : clips) {
        auto* midi = clip != nullptr ? asMidi(*clip) : nullptr;
        if (midi == nullptr)
            continue;

        auto& quantisation = midi->getQuantisation();

        if (quantize.has_value()) {
            const auto engineType = engineQuantizeTypeForName(*quantize);
            quantisation.setType(engineType);

            if (engineType == "(none)")
                quantisation.setProportion(0.0f);
            else if (! quantizeStrength.has_value())
                quantisation.setProportion(1.0f);
        }

        if (quantizeStrength.has_value())
            quantisation.setProportion(static_cast<float>(*quantizeStrength) / 100.0f);

        if (velocity.has_value())
            clip->state.setProperty(kMidiVelocityProp, *velocity, &undoManager);

        if (delayTicks.has_value())
            clip->state.setProperty(kMidiDelayProp, *delayTicks, &undoManager);
    }

    return Result::success();
}

bool RegionController::followsBeats(const te::Clip& clip)
{
    if (clip.getSyncType() == te::Clip::syncAbsolute)
        return false;
    // MIDI, markers and the like stay on the beat; a recording only when it is told to.
    const auto* audio = dynamic_cast<const te::AudioClipBase*>(&clip);
    return audio == nullptr || audio->getAutoTempo();
}

void RegionController::moveTo(te::Clip& clip, double startBeat)
{
    const auto& tempo = clip.edit.tempoSequence;
    const auto timeOf = [&tempo](double beat) { return tempo.toTime(te::BeatPosition::fromBeats(beat)); };
    const double start = std::max(0.0, startBeat);
    const auto position = clip.getPosition();

    if (! followsBeats(clip)) {
        clip.setPosition({ { timeOf(start), position.getLength() }, position.getOffset() });
        return;
    }

    const auto newStart = timeOf(start);
    clip.setPosition({ { newStart, timeOf(start + clip.getLengthInBeats().inBeats()) },
                       newStart - timeOf(start - clip.getOffsetInBeats().inBeats()) });
}

RegionController::Result RegionController::setLoop(te::Clip& clip, bool enabled)
{
    return setLoop({ &clip }, enabled);
}

RegionController::Result RegionController::setLoop(const std::vector<te::Clip*>& clips, bool enabled)
{
    auto* first = firstClip(clips);
    int loopableCount = 0;

    for (auto* clip : clips)
        if (clip != nullptr && clip->canLoop())
            ++loopableCount;

    if (first == nullptr || loopableCount == 0)
        return Result::failure("no_loop", "This region cannot loop.");

    struct Loop {
        te::Clip* clip;
        std::optional<te::TimePosition> end;
    };
    std::vector<Loop> loops; // measured before the first one changes the song's length
    te::Clip* noRoom = nullptr;

    if (enabled) {
        for (auto* clip : clips) {
            if (clip == nullptr || ! clip->canLoop() || clip->isLooping())
                continue;
            if (const auto end = loopEnd(*clip); end.has_value())
                loops.push_back({ clip, end });
            else
                noRoom = clip;
        }

        if (loops.empty())
            return noRoom == nullptr ? Result::success()
                                     : Result::failure("no_room", noRoom->getName() + " has no room to loop: another region follows at once.");
    }

    undo::beginTransaction(first->edit, enabled ? "Loop Regions" : "Stop Looping");

    if (! enabled) {
        for (auto* clip : clips)
            if (clip != nullptr)
                applyLoop(*clip, false);
        return Result::success();
    }

    for (const auto& loop : loops) {
        applyLoop(*loop.clip, true);
        if (loop.clip->isLooping())
            loop.clip->setLength(*loop.end - loop.clip->getPosition().getStart(), true);
    }

    return Result::success(noRoom != nullptr && clips.size() > 1
                               ? "A region that another one follows at once has no room to loop. Join them first to loop them together."
                               : juce::String());
}

RegionController::Result RegionController::rename(te::Clip& clip, const juce::String& name)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty())
        return Result::failure("empty_name", "A region name cannot be empty.");

    undo::beginTransaction(clip.edit, "Rename Region");
    clip.setName(trimmed);
    return Result::success();
}

juce::var RegionController::toJson(const te::Clip& clip)
{
    const auto info = read(clip);

    juce::DynamicObject::Ptr object = new juce::DynamicObject();
    object->setProperty("name", info.name);
    object->setProperty("track", info.trackName);
    object->setProperty("type", info.isMidi ? "midi" : "audio");
    object->setProperty("startBeat", info.startBeat);
    object->setProperty("lengthBeats", info.lengthBeats);
    object->setProperty("loopEnabled", info.loopEnabled);
    object->setProperty("gainDb", static_cast<double>(info.gainDb));
    object->setProperty("fadeInSeconds", info.fadeInSeconds);
    object->setProperty("fadeOutSeconds", info.fadeOutSeconds);
    object->setProperty("transposeSemitones", info.transposeSemitones);
    object->setProperty("canGain", info.canGain);
    object->setProperty("canFade", info.canFade);
    object->setProperty("canTranspose", info.canTranspose);
    object->setProperty("canLoop", info.canLoop);

    if (auto* midiClip = dynamic_cast<const te::MidiClip*>(&clip)) {
        object->setProperty("canMidiParams", true);
        object->setProperty("quantize", info.quantize);
        object->setProperty("quantizeStrength", info.quantizeStrength);
        object->setProperty("velocityOffset", info.velocityOffset);
        object->setProperty("delayTicks", info.delayTicks);

        const auto recipe = ComposeEngine::getRecipe(*midiClip);
        object->setProperty("hasRecipe", recipe.hasRecipe);

        if (recipe.hasRecipe)
            object->setProperty("recipeKind", recipe.kind);
    }

    return juce::var(object.get());
}

} // namespace kantus

