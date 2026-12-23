#include "ui/RecordingTempo.h"

#include "engine/TempoMapController.h"

namespace kantus {

namespace {

te::WaveAudioClip* recordingFor(te::Edit& edit, const juce::String& id)
{
    auto* clip = dynamic_cast<te::WaveAudioClip*>(te::findClipForID(edit, te::EditItemID::fromString(id)));
    const bool playsAsRecorded = clip != nullptr && ! clip->isLooping() && ! clip->getAutoTempo() && std::abs(clip->getSpeedRatio() - 1.0) < 1.0e-6;
    return playsAsRecorded ? clip : nullptr;
}

juce::String keyFor(const te::WaveAudioClip& clip)
{
    const auto place = clip.getPosition();
    return clip.itemID.toString() + " " + juce::String(place.getOffset().inSeconds(), 3) + " " + juce::String(place.getLength().inSeconds(), 3);
}

} // namespace

RecordingTempo::RecordingTempo()
    : worker(juce::ThreadPoolOptions {}.withThreadName("Recording tempo").withNumberOfThreads(1)
                 .withDesiredThreadPriority(juce::Thread::Priority::low))
{
}

RecordingTempo::~RecordingTempo() { forget(); }

void RecordingTempo::forget()
{
    if (job != nullptr)
        job->stop = true;

    job.reset();
    listeningTo.clear();
}

juce::String RecordingTempo::labelFor(te::Edit& edit, const juce::String& recordingId)
{
    auto* clip = recordingFor(edit, recordingId);
    if (clip == nullptr)
        return {};

    if (const auto key = keyFor(*clip); listeningTo != key) {
        forget();
        listeningTo = key;
        job = std::make_shared<Job>();

        const auto place = clip->getPosition();
        const int beatsPerBar = TempoMapController(edit).getSignatureAtBeat(0.0).numerator;
        worker.addJob([job = job, file = clip->getOriginalFile(), offset = place.getOffset().inSeconds(),
                       length = place.getLength().inSeconds(), beatsPerBar] {
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();

            if (const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file)); reader != nullptr) {
                // All of it, as a player may wander: five minutes at most.
                const auto start = static_cast<juce::int64>(offset * reader->sampleRate);
                const auto count = std::min(static_cast<juce::int64>(juce::jmin(300.0, length) * reader->sampleRate), reader->lengthInSamples - start);

                if (count > 0) {
                    juce::AudioBuffer<float> audio(2, static_cast<int>(count));
                    reader->read(&audio, 0, audio.getNumSamples(), start, true, true);
                    job->tempo = findHeardTempo(audio, reader->sampleRate, beatsPerBar, false, [&job] { return job->stop.load(); });
                }
            }

            job->done = true;
        });
    }

    if (! job->done || ! job->tempo.has_value() || isTempoOf(TempoMapController(edit).getBpmAtBeat(0.0), *job->tempo))
        return {};

    return (job->tempo->barSeconds.empty() ? "Set the song to its tempo, " : "Follow its tempo, about ") + juce::String(juce::roundToInt(job->tempo->bpm));
}

bool RecordingTempo::apply(te::Edit& edit, const juce::String& recordingId)
{
    auto* clip = recordingFor(edit, recordingId);
    return clip != nullptr && listeningTo == keyFor(*clip) && job != nullptr && job->done && job->tempo.has_value()
           && fitSongToRecording(*clip, *job->tempo);
}

} // namespace kantus
