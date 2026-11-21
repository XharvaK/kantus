#include "engine/RegionController.h"

#include "engine/ComposeEngine.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

te::AudioClipBase* asAudio(te::Clip& clip)
{
    return dynamic_cast<te::AudioClipBase*>(&clip);
}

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

    return info;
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
        first->edit.getUndoManager().beginNewTransaction("Set Region Gain");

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
        first->edit.getUndoManager().beginNewTransaction("Set Region Fades");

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

    for (auto* clip : clips)
        if (clip != nullptr && asAudio(*clip) != nullptr)
            ++audioCount;

    if (first == nullptr || audioCount == 0)
        return Result::failure("not_audio", "Transpose applies to audio regions only.");

    const int clamped = std::clamp(semitones, -maxTransposeSemitones, maxTransposeSemitones);
    first->edit.getUndoManager().beginNewTransaction("Transpose Region");

    for (auto* clip : clips)
        if (auto* audio = clip != nullptr ? asAudio(*clip) : nullptr)
            audio->setTranspose(clamped);

    return Result::success();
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

    first->edit.getUndoManager().beginNewTransaction(enabled ? "Enable Region Looping"
                                                            : "Disable Region Looping");

    for (auto* clip : clips)
        if (clip != nullptr)
            applyLoop(*clip, enabled);

    return Result::success();
}

RegionController::Result RegionController::rename(te::Clip& clip, const juce::String& name)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty())
        return Result::failure("empty_name", "A region name cannot be empty.");

    clip.edit.getUndoManager().beginNewTransaction("Rename Region");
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
        const auto recipe = ComposeEngine::getRecipe(*midiClip);
        object->setProperty("hasRecipe", recipe.hasRecipe);

        if (recipe.hasRecipe)
            object->setProperty("recipeKind", recipe.kind);
    }

    return juce::var(object.get());
}

} // namespace kantus

