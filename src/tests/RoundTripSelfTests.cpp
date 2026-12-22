#include "tests/RoundTripSelfTests.h"

#include "dsp/StudioDrivePlugin.h"
#include "engine/AudioSession.h"
#include "engine/LastTake.h"
#include "engine/ProjectController.h"
#include "engine/RecordController.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <optional>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

constexpr double kRate = 48000.0;
constexpr int kBlock = 480;
constexpr double kClickEvery = 0.5; // seconds: the beats at 120 BPM

/** A sound card in real time, on a thread of its own, whose output goes straight back in as its input.
    What it plays comes out after its delay, and is heard by the microphone one block later. */
class LoopedCard final : private juce::Thread
{
public:
    explicit LoopedCard(AudioSession& s) : juce::Thread("Looped sound card"), session(s) {}
    ~LoopedCard() override { stopThread(2000); }

    bool start(int delaySamples)
    {
        juce::String error;
        if (! session.startHostedAudio(kRate, kBlock, &error, delaySamples))
            return false;
        startThread(juce::Thread::Priority::highest);
        return true;
    }

    void stop()
    {
        stopThread(2000);
        session.stopHostedAudio();
    }

private:
    void run() override
    {
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        const auto begin = juce::Time::getMillisecondCounterHiRes();
        buffer.clear();
        for (juce::int64 block = 1; ! threadShouldExit(); ++block) {
            midi.clear();
            session.processHostedBlock(buffer, midi); // in: what the last block played
            const auto due = begin + 1000.0 * static_cast<double>(block) * kBlock / kRate;
            while (juce::Time::getMillisecondCounterHiRes() < due && ! threadShouldExit())
                wait(1);
        }
    }

    AudioSession& session;
};

void pump(int milliseconds) { juce::MessageManager::getInstance()->runDispatchLoopUntil(milliseconds); }

juce::File makeClicks(const juce::File& folder, double seconds, float level)
{
    const auto file = folder.getNonexistentChildFile("clicks", ".wav");
    juce::AudioBuffer<float> audio(1, juce::roundToInt(seconds * kRate));
    audio.clear();
    for (double at = 0.0; at < seconds - 0.1; at += kClickEvery)
        for (int i = 0; i < 24; ++i)
            audio.setSample(0, juce::roundToInt(at * kRate) + i, level * (1.0f - static_cast<float>(i) / 24.0f));
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions().withSampleRate(kRate).withNumChannels(1).withBitsPerSample(32).withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
    return writer != nullptr && writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples()) ? file : juce::File();
}

/** How far each click on the track lies from its beat, in milliseconds; positive is late. */
std::vector<double> clicksOffBeat(te::AudioTrack& track)
{
    std::vector<double> off;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    for (auto* clip : track.getClips()) {
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
        if (wave == nullptr)
            continue;
        const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(wave->getOriginalFile()));
        if (reader == nullptr)
            continue;
        const auto position = wave->getPosition();
        const auto from = static_cast<juce::int64>(position.getOffset().inSeconds() * reader->sampleRate);
        const auto length = juce::jmin(reader->lengthInSamples - from,
                                       static_cast<juce::int64>(position.getLength().inSeconds() * reader->sampleRate));
        juce::AudioBuffer<float> audio(static_cast<int>(reader->numChannels), static_cast<int>(juce::jmax<juce::int64>(1, length)));
        reader->read(&audio, 0, audio.getNumSamples(), from, true, true);
        const float loud = 0.5f * audio.getMagnitude(0, 0, audio.getNumSamples());
        for (int i = 0; loud > 0.0002f && i < audio.getNumSamples(); ++i)
            if (std::abs(audio.getSample(0, i)) > loud) {
                const double at = position.getStart().inSeconds() + i / reader->sampleRate;
                off.push_back(1000.0 * (at - kClickEvery * std::round(at / kClickEvery)));
                i += juce::roundToInt(0.1 * reader->sampleRate);
            }
    }
    return off;
}

struct Spread
{
    double low = 0.0, high = 0.0;
    std::size_t count = 0;

    void add(const std::vector<double>& values)
    {
        for (const auto value : values) {
            low = count == 0 ? value : std::min(low, value);
            high = count == 0 ? value : std::max(high, value);
            ++count;
        }
    }
    juce::String text() const { return juce::String(low, 2) + " to " + juce::String(high, 2) + " ms, " + juce::String(static_cast<int>(count)) + " clicks"; }
    bool within(double wanted, double tolerance) const { return count > 0 && std::abs(low - wanted) <= tolerance && std::abs(high - wanted) <= tolerance; }
};

struct Song
{
    explicit Song(const juce::File& clicksFile, bool onRealCard = false) : session(onRealCard)
    {
        auto& project = session.getProjectController();
        project.resetToEmptyProject(session.getPluginHostManager());
        clicks = project.addAudioTrack("Clicks");
        voice = project.addAudioTrack("Voice");
        clicks->insertWaveClip("clicks", clicksFile, { { te::TimePosition(), te::TimeDuration::fromSeconds(12.0) }, {} }, false);
        session.getEdit().clickTrackEnabled = false;
        session.setCountInMode({});
        project.setTrackInput(*voice, { 0, false });
    }

    te::Edit& edit() { return session.getEdit(); }
    ProjectController& project() { return session.getProjectController(); }

    void clearVoice()
    {
        for (auto* clip : juce::Array<te::Clip*>(voice->getClips()))
            clip->removeFromParent();
    }

    AudioSession session;
    te::AudioTrack* clicks = nullptr;
    te::AudioTrack* voice = nullptr;
};

/** Records the looped clicks and keeps them with Shift+R. All of it must lie the same way off the
    beat: by `expected` milliseconds, or without that where the recordings lie. */
void measure(Song& song, const juce::String& name, std::optional<double> expected, const CheckFn& check)
{
    auto& session = song.session;
    auto& transport = song.edit().getTransport();
    double middle = 0.0;

    // A recording from the start, and one in a cycle.
    for (const bool cycle : { false, true }) {
        transport.setLoopRange({ te::TimePosition(), te::TimeDuration::fromSeconds(2.0) });
        session.setCycleEnabled(cycle);
        transport.setPosition(te::TimePosition());
        session.toggleRecord(te::getAudioTracks(song.edit()).indexOf(song.voice));
        pump(cycle ? 5000 : 2700);
        session.toggleRecord(te::getAudioTracks(song.edit()).indexOf(song.voice));
        session.stop();
        pump(100);
        Spread recorded;
        recorded.add(clicksOffBeat(*song.voice));
        check(name + (cycle ? "a cycle recording" : "a recording") + " is on the beat (" + recorded.text() + session.getLastRecordStartError() + ")", recorded.within(expected.value_or(0.5 * (recorded.low + recorded.high)), 1.0));
        middle = 0.5 * (recorded.low + recorded.high);
        for (const auto& takes : song.project().getTakeFolders(*song.voice))
            song.project().deleteTakeFolder(*song.voice, takes.id);
        song.clearVoice();
    }

    // The same playing, kept with Shift+R: after Stop, while it plays and in a cycle.
    for (const int how : { 0, 1, 2 }) {
        Spread kept;
        juce::String problem;
        for (int i = 0; i < 4; ++i) {
            session.setCycleEnabled(how == 2);
            transport.setPosition(te::TimePosition());
            session.togglePlay();
            pump((how == 2 ? 3300 : 1300) + 137 * i);
            session.getLastRoll();
            if (how == 0) {
                session.stop();
                pump(60 + 7 * i);
            }
            const auto result = LastTake::keepAudio(session, *song.voice);
            problem << result.message;
            session.stop();
            kept.add(clicksOffBeat(*song.voice));
            song.clearVoice();
            pump(50);
        }
        const char* names[] = { "kept after Stop", "kept while it plays", "kept in a cycle" };
        check(name + names[how] + " is on the beat (" + kept.text() + problem + ")", kept.within(expected.value_or(middle), 1.0));
    }
}

/** The same with a real sound card that hands its output back as inputs 3 and 4, such as a MOTU M2.
    Only when asked for, with KANTUS_REAL_CARD=1. The clicks are at -60 dB, and the card keeps its
    sample rate and buffer size. */
void testRealCard(const juce::File& folder, const CheckFn& check)
{
    Song song(makeClicks(folder, 12.0, 0.001f), true);
    auto& session = song.session;
    // Saved, it records beside its file and not into the owner's folder of unsaved recordings.
    const auto saved = song.project().saveProjectBundle(folder.getChildFile("Song"))
                       && session.getImportedAudioFolder().isAChildOf(folder);
    auto& devices = session.getEngine().getDeviceManager().deviceManager;
    devices.setCurrentAudioDeviceType("ASIO", true);
    auto setup = devices.getAudioDeviceSetup();
    setup.useDefaultInputChannels = false;
    setup.inputChannels.clear();
    setup.inputChannels.setRange(2, 2, true);
    const auto error = devices.setAudioDeviceSetup(setup, true);
    pump(1500);
    auto* device = devices.getCurrentAudioDevice();
    const juce::String name = "round-trip: real card: ";
    check(name + "it opens (" + (device != nullptr ? device->getName() + ", " + juce::String(device->getCurrentBufferSizeSamples())
                                                         + " samples at " + juce::String(device->getCurrentSampleRate(), 0) + ", in " + device->getInputChannelNames().joinIntoString("/")
                                                         + ", delay " + juce::String(1000.0 * session.getRoundTripSeconds(), 2) + " ms"
                                                   : error) + ")",
          saved && device != nullptr && error.isEmpty());
    if (! saved || device == nullptr)
        return;

    song.project().setTrackInput(*song.voice, { 0, false });
    song.project().setTrackArmed(*song.voice, true);
    pump(500);
    measure(song, name, {}, check);
}

} // namespace

void runRoundTripSelfTests(const CheckFn& check)
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("KantusRoundTrip", {});
    folder.createDirectory();
    const auto clicksFile = makeClicks(folder, 12.0, 0.8f);
    const double air = 1000.0 * kBlock / kRate; // the loop itself takes a block

    for (const auto& [delay, drive] : { std::pair { 0, false }, { 720, false }, { 720, true } }) {
        Song song(clicksFile);
        auto& session = song.session;
        auto& transport = song.edit().getTransport();
        const auto name = "round-trip: " + juce::String(1000.0 * delay / kRate, 0) + " ms card" + (drive ? ", an effect that delays" : "") + ": ";
        if (drive)
            if (auto plugin = song.edit().getPluginCache().createNewPlugin(StudioDrivePlugin::xmlTypeName, {}))
                song.clicks->pluginList.insertPlugin(plugin, 0, nullptr);

        LoopedCard card(session);
        if (! card.start(delay)) {
            check(name + "the card opens", false);
            continue;
        }
        song.project().setTrackArmed(*song.voice, true);
        pump(200);
        if (auto* context = transport.getCurrentPlaybackContext(); context != nullptr && drive)
            check(name + "it delays the song (" + juce::String(1000.0 * context->getLatencySamples() / kRate, 2) + " ms)", context->getLatencySamples() > 0);

        measure(song, name, air, check);
        card.stop();
    }

    if (juce::SystemStats::getEnvironmentVariable("KANTUS_REAL_CARD", {}).getIntValue() > 0)
        testRealCard(folder, check);

    folder.deleteRecursively();
}

} // namespace kantus::tests
