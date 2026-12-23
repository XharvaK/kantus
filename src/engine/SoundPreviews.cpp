#include "engine/SoundPreviews.h"

#include "engine/AppPaths.h"
#include "engine/AudioImitation.h"
#include "engine/AudioSession.h"
#include "engine/KomitesBeatGuide.h"
#include "engine/KomitesChordGuide.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesShm.h"
#include "engine/SketchPreviewPlayer.h"
#include "engine/TickSoftener.h"
#include "engine/WavFiles.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus {

using namespace komites;

namespace {

constexpr double kRate = 48000.0;
constexpr double kBeatSeconds = 0.6; // 100 BPM
constexpr int kSeed = 7;             // the same phrase again when a file was thrown away
constexpr float kLoudness = 0.12f;   // of every phrase's louder part
constexpr float kMostHeld = 4.0f;    // peaks may be held down by 12 dB for it, no more
constexpr const char* kVersion = "3"; // another one makes every phrase anew

std::int64_t samplesOf(double seconds)
{
    return std::llround(seconds * kRate);
}

/** Four chords, one a bar, and the beat: what the sound plays along with. */
juce::AudioBuffer<float> phraseToPlayAlongWith(bool withChords)
{
    const double length = SoundPreviews::kLeadInSeconds + SoundPreviews::kPhraseSeconds;
    juce::AudioBuffer<float> audio(2, static_cast<int>(samplesOf(length + 0.5)));
    audio.clear();

    if (withChords) {
        std::vector<GuideChordSpan> chords;
        const double bar = 4.0 * kBeatSeconds;
        for (int i = 0; const auto* name : { "Am", "F", "C", "G" }) {
            chords.push_back({ samplesOf(i * bar), samplesOf((i + 1) * bar), name });
            ++i;
        }
        renderChordGuide(buildChordGuideTimeline(chords, kRate), 0, audio.getNumSamples(), kOutputLeadFrames * 1920, 1.0f,
                         audio.getWritePointer(0), audio.getWritePointer(1));
    }

    BeatGuideSounds beats;
    beats.prepare(kRate);
    for (int beat = 0; beat * kBeatSeconds < length; ++beat) {
        const auto& hit = beats.get(beat % 4 == 0 ? BeatGuideTimeline::Kind::first : BeatGuideTimeline::Kind::beat);
        const int at = static_cast<int>(samplesOf(beat * kBeatSeconds));
        const int count = juce::jmin(static_cast<int>(hit.size()), audio.getNumSamples() - at);
        for (int channel = 0; channel < 2 && count > 0; ++channel)
            audio.addFrom(channel, at, hit.data(), count);
    }

    return audio;
}

/** Cuts the lead-in off, evens the loudness and keeps it. */
juce::String keepPhrase(const juce::File& rendered, const juce::File& result, bool softened)
{
    juce::AudioBuffer<float> audio;
    double rate = 0.0;
    if (! readWav(rendered, audio, rate))
        return "Magenta's answer could not be read.";

    const int from = static_cast<int>(std::llround(SoundPreviews::kLeadInSeconds * rate));
    const int count = juce::jmin(audio.getNumSamples() - from, static_cast<int>(std::llround(SoundPreviews::kPhraseSeconds * rate)));
    if (count <= 0)
        return "Magenta's answer was too short.";

    juce::AudioBuffer<float> phrase(2, count);
    for (int channel = 0; channel < 2; ++channel)
        phrase.copyFrom(channel, 0, audio, channel, from, count);

    if (softened) {
        std::vector<double> beats;
        for (double beat = 0.0; beat < SoundPreviews::kPhraseSeconds; beat += kBeatSeconds)
            beats.push_back(beat);
        softenTicks(phrase, rate, beats);
    }

    if (! SoundPreviews::evenLoudness(phrase, rate))
        return "It stayed silent. Try again.";

    phrase.applyGainRamp(0, static_cast<int>(0.01 * rate), 0.0f, 1.0f);
    const int fade = juce::jmin(count, static_cast<int>(0.4 * rate));
    phrase.applyGainRamp(count - fade, fade, 1.0f, 0.0f);

    // Next to it first, so that a half-written file never stands in for a sound.
    const auto partly = result.getSiblingFile(result.getFileNameWithoutExtension() + ".part");
    if (! writeFloatWav(partly, phrase, rate) || ! partly.moveFileTo(result)) {
        partly.deleteFile();
        return "The phrase could not be kept on the disk.";
    }
    return {};
}

} // namespace

//==============================================================================
SoundPreviews::SoundPreviews(AudioSession& sessionToUse) : session(sessionToUse) {}

SoundPreviews::~SoundPreviews()
{
    onChange = nullptr;
    stop();
}

float SoundPreviews::loudPartOf(const juce::AudioBuffer<float>& phrase, double sampleRate)
{
    const int window = juce::jmin(phrase.getNumSamples(), static_cast<int>(0.4 * sampleRate)), hop = static_cast<int>(0.1 * sampleRate);
    std::vector<float> levels;
    for (int at = 0; window > 0 && at + window <= phrase.getNumSamples(); at += hop) {
        double sum = 0.0;
        for (int channel = 0; channel < phrase.getNumChannels(); ++channel) {
            const double rms = phrase.getRMSLevel(channel, at, window);
            sum += rms * rms / phrase.getNumChannels();
        }
        levels.push_back(static_cast<float>(std::sqrt(sum)));
    }
    if (levels.empty())
        return 0.0f;
    const auto nth = levels.begin() + static_cast<std::ptrdiff_t>((levels.size() - 1) * 9 / 10);
    std::nth_element(levels.begin(), nth, levels.end());
    return *nth;
}

bool SoundPreviews::evenLoudness(juce::AudioBuffer<float>& phrase, double sampleRate)
{
    const float loud = loudPartOf(phrase, sampleRate), all = rmsOf(phrase), peak = phrase.getMagnitude(0, phrase.getNumSamples());
    if (loud < 1.0e-5f || all < 1.0e-6f)
        return false;
    // Peaks that are held down no longer count, so the rest can come up a little more.
    const float most = kMostHeld / peak;
    const juce::AudioBuffer<float> original(phrase);
    float gain = juce::jmin(kLoudness / loud, most);
    for (int pass = 0; pass < 4; ++pass) {
        phrase.makeCopyOf(original);
        AudioImitation::matchLevel(phrase, all * gain, sampleRate);
        const float missing = kLoudness / juce::jmax(1.0e-5f, loudPartOf(phrase, sampleRate));
        if (missing < 1.05f || gain >= most)
            break;
        gain = juce::jmin(gain * missing, most);
    }
    return true;
}

juce::File SoundPreviews::fileFor(const KomitesPreset& sound)
{
    juce::String key;
    key << kVersion << '|' << sound.role << '|' << sound.prompt << '|' << sound.styleLevels << '|' << juce::String(sound.follow, 3) << '|'
        << juce::String(sound.styleAmount, 3) << '|' << juce::String(sound.variation, 3);
    for (const auto token : sound.tokens)
        key << '|' << token;

    return AppPaths::localDir().getChildFile("Magenta sounds")
        .getChildFile(juce::File::createLegalFileName(sound.id) + "-" + juce::String::toHexString(key.hashCode64()) + ".wav");
}

void SoundPreviews::set(State newState, const juce::String& id, const juce::String& newError)
{
    state = newState;
    soundId = newState == State::idle ? juce::String() : id;
    error = newError;
    if (state == State::playing)
        startTimerHz(10);
    else
        stopTimer();
    if (onChange)
        onChange();
}

void SoundPreviews::listen(const KomitesPreset& sound)
{
    if (state != State::idle && soundId == sound.id) {
        stop();
        return;
    }

    stop();
    if (isMade(sound)) {
        play(sound);
        return;
    }

    set(State::making, sound.id);
    make(sound, [this, sound](juce::String problem) {
        if (state != State::making || soundId != sound.id)
            return;
        if (problem.isNotEmpty())
            set(State::idle, {}, problem);
        else
            play(sound);
    });
}

void SoundPreviews::stop()
{
    if (renderId != 0)
        if (auto* service = session.getKomitesService())
            service->cancelRender(renderId);
    renderId = 0;
    for (const auto& file : temporary)
        file.deleteFile();
    temporary.clear();

    if (state == State::playing)
        session.getSketchPreviewPlayer().stop();
    if (state != State::idle || error.isNotEmpty())
        set(State::idle, {});
}

void SoundPreviews::make(const KomitesPreset& sound, std::function<void(juce::String)> done)
{
    auto* service = session.getKomitesService();
    if (service == nullptr || service->getStatus().state == KomitesEngineService::State::notSetUp) {
        done("Set up Magenta first, then you can hear it.");
        return;
    }

    auto player = KomitesController::PlayerState::fromPreset(sound);
    player.seed = kSeed;

    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory);
    const auto name = "kantus-sound-" + juce::Uuid().toString();
    KomitesEngineService::Writing writing;
    writing.heard = folder.getChildFile(name + "-in.wav");
    writing.result = folder.getChildFile(name + "-out.wav");
    writing.controls = KomitesController::buildSetMessage(player, 0);

    if (! writeFloatWav(writing.heard, phraseToPlayAlongWith(player.followChords), kRate)) {
        done("Could not write a temporary file.");
        return;
    }

    // stop(), which also runs when this goes away, takes the job back, so `this` is there when it is done.
    temporary = { writing.heard, writing.result };
    renderId = service->startWriting(writing, {}, [this, writing, sound, done](juce::String problem) {
        if (problem.isEmpty())
            problem = keepPhrase(writing.result, fileFor(sound), sound.role != "drums");
        renderId = 0;
        for (const auto& file : temporary)
            file.deleteFile();
        temporary.clear();
        done(problem);
    });
}

void SoundPreviews::play(const KomitesPreset& sound)
{
    auto audio = std::make_shared<juce::AudioBuffer<float>>();
    double rate = 0.0;
    if (! readWav(fileFor(sound), *audio, rate)) {
        fileFor(sound).deleteFile();
        set(State::idle, {}, "It could not be read. Listen again to have it made again.");
        return;
    }

    auto& player = session.getSketchPreviewPlayer();
    if (const double wanted = player.getOutputSampleRate(); wanted > 0.0 && std::abs(wanted - rate) > 1.0) {
        const int length = static_cast<int>(audio->getNumSamples() * wanted / rate);
        auto other = std::make_shared<juce::AudioBuffer<float>>(2, length);
        for (int channel = 0; channel < 2; ++channel) {
            juce::LagrangeInterpolator interpolator;
            interpolator.process(rate / wanted, audio->getReadPointer(channel), other->getWritePointer(channel), length,
                                 audio->getNumSamples(), 0);
        }
        audio = other;
        rate = wanted;
    }

    juce::String problem;
    if (player.play(audio, rate, &problem))
        set(State::playing, sound.id);
    else
        set(State::idle, {}, problem);
}

void SoundPreviews::timerCallback()
{
    if (! session.getSketchPreviewPlayer().isPlaying())
        set(State::idle, {});
}

} // namespace kantus
