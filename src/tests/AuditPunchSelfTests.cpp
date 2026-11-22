#include "tests/AuditPunchSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/PunchController.h"
#include "engine/ProjectController.h"
#include "engine/RecordController.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kSampleRate = 48000.0;
constexpr int kBlockSamples = 4800;
constexpr int kPreBlocks = 20;      // 2 s of pre-punch audio, inside the 10 s ring
constexpr int kPostBlocks = 4;      // 0.4 s after the punch index, past the freeze point
constexpr double kPunchBeat = 4.0;  // 2 s at the default 120 BPM

juce::String withReason(const juce::String& base, bool ok, const juce::String& reason)
{
    return ok ? base : base + ": " + reason;
}

// A ramp that is different at every sample. Ring and take use the same absolute index, so a take that
// continues the ring matches exactly, and a seam that is off by a sample or two is visible.
float rampValue(std::int64_t index)
{
    return static_cast<float>(std::fmod(static_cast<double>(index) * 1.0e-6, 0.9));
}

// Deterministic noise in [-0.5, 0.5). Two seeds give unrelated signals.
class Noise {
public:
    explicit Noise(std::uint32_t seed) : state(seed) {}

    float next()
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state >> 8) / 16777216.0f - 0.5f;
    }

private:
    std::uint32_t state;
};

// Feeds the Quick Punch ring with the ramp, one block at a time. Indices are relative to the feeder's
// start, which is all the seam logic needs.
struct RampFeeder {
    AudioSession& session;
    std::int64_t next = 0;

    void push(int blocks)
    {
        for (int block = 0; block < blocks; ++block) {
            std::vector<float> left(static_cast<std::size_t>(kBlockSamples));
            std::vector<float> right(static_cast<std::size_t>(kBlockSamples));

            for (int i = 0; i < kBlockSamples; ++i) {
                left[static_cast<std::size_t>(i)] = rampValue(next + i);
                right[static_cast<std::size_t>(i)] = left[static_cast<std::size_t>(i)];
            }

            const float* pointers[2] { left.data(), right.data() };
            session.appendQuickPunchInputBlock(pointers, 2, kBlockSamples);
            next += kBlockSamples;
        }
    }
};

// Writes a mono 24 bit WAV holding `values`.
bool writeMonoWav(const juce::File& file, const std::vector<float>& values)
{
    file.deleteFile();
    juce::WavAudioFormat wav;
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(kSampleRate)
                                .withNumChannels(1)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int count = static_cast<int>(values.size());
    juce::AudioBuffer<float> buffer(1, count);

    for (int i = 0; i < count; ++i)
        buffer.setSample(0, i, values[static_cast<std::size_t>(i)]);

    return writer->writeFromAudioSampleBuffer(buffer, 0, count);
}

// The take values for `count` samples of the ramp starting at `startIndex`.
std::vector<float> rampTake(std::int64_t startIndex, int count)
{
    std::vector<float> values(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i)
        values[static_cast<std::size_t>(i)] = rampValue(startIndex + i);

    return values;
}

std::vector<float> noiseTake(std::uint32_t seed, int count)
{
    Noise noise(seed);
    std::vector<float> values(static_cast<std::size_t>(count));

    for (auto& value : values)
        value = 0.4f * noise.next();

    return values;
}

// Reads the first channel of a file. Returns false when the file cannot be read.
bool readFirstChannel(const juce::File& file, std::vector<float>& samples)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int count = static_cast<int>(reader->lengthInSamples);
    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), count);

    if (! reader->read(&buffer, 0, count, 0, true, true))
        return false;

    samples.assign(buffer.getReadPointer(0), buffer.getReadPointer(0) + count);
    return true;
}

te::WaveAudioClip* lastWaveClip(te::AudioTrack& track)
{
    return track.getClips().isEmpty() ? nullptr : dynamic_cast<te::WaveAudioClip*>(track.getClips().getLast());
}

// Arms the tracks, turns Quick Punch on and starts playback from the start of the edit.
void startQuickPunch(AudioSession& session, const std::vector<te::AudioTrack*>& tracks)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    for (auto* track : tracks)
        controller.setTrackArmed(*track, true);

    PunchController::setAllowQuickPunchIn(edit, nullptr, true);
    session.resetQuickPunchCapture();
    edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
    edit.getTransport().play(false);
}

// Undoes the arming, turns Quick Punch off, stops the transport and removes the test tracks.
void stopQuickPunch(AudioSession& session, const std::vector<te::AudioTrack*>& tracks)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    for (auto* track : tracks)
        controller.setTrackArmed(*track, false);

    PunchController::setAllowQuickPunchIn(edit, nullptr, false);
    edit.getTransport().stop(false, false);
    session.resetQuickPunchCapture();

    for (auto* track : tracks)
        controller.deleteTrack(*track);
}

// Inserts a one second take at the punch point and registers it with the Quick Punch pass.
te::WaveAudioClip::Ptr insertTake(AudioSession& session, te::AudioTrack& track, const juce::File& file)
{
    const auto punchTime = session.getEdit().tempoSequence.toTime(te::BeatPosition::fromBeats(kPunchBeat));
    auto clip = track.insertWaveClip("Audit Take", file,
                                     te::ClipPosition { { punchTime, punchTime + te::TimeDuration::fromSeconds(1.0) }, {} },
                                     false);

    if (clip != nullptr)
        session.addQuickPunchPassClipForTest(*clip);

    return clip;
}

void testSeamFinder(const CheckFn& check)
{
    // A ring window of 6000 noise samples whose first sample is absolute index 5000.
    juce::AudioBuffer<float> ring(2, 6000);
    Noise left(12345);
    Noise right(777);

    for (int i = 0; i < ring.getNumSamples(); ++i) {
        ring.setSample(0, i, 0.4f * left.next());
        ring.setSample(1, i, 0.4f * right.next());
    }

    const std::int64_t windowStart = 5000;
    constexpr int kHead = 1024;

    auto headAt = [&](int localOffset) {
        juce::AudioBuffer<float> head(2, kHead);

        for (int channel = 0; channel < 2; ++channel)
            head.copyFrom(channel, 0, ring, channel, localOffset, kHead);

        return head;
    };

    // The take starts 300 samples after the expected seam, and 200 before it in the second case.
    const std::int64_t expected = 7000;
    const auto after = AudioSession::findQuickPunchSeam(ring, windowStart, expected, headAt(2300));
    const auto before = AudioSession::findQuickPunchSeam(ring, windowStart, expected, headAt(1800));
    const bool locateOk = after.has_value() && after->seam == 7300 && before.has_value() && before->seam == 6800;

    juce::String locateReason;

    if (! after.has_value())
        locateReason = "no seam for the take 300 samples after the expected seam";
    else if (after->seam != 7300)
        locateReason = "seam " + juce::String(static_cast<juce::int64>(after->seam)) + " instead of 7300";
    else if (! before.has_value())
        locateReason = "no seam for the take 200 samples before the expected seam";
    else
        locateReason = "seam " + juce::String(static_cast<juce::int64>(before->seam)) + " instead of 6800";

    check(withReason("Audit DS-M2 seam finder locates the take start in the ring", locateOk, locateReason),
          locateOk);

    // Noise from another seed is another input, so it matches nothing.
    juce::AudioBuffer<float> otherInput(2, kHead);

    for (int channel = 0; channel < 2; ++channel) {
        Noise other(static_cast<std::uint32_t>(9001 + channel));

        for (int i = 0; i < kHead; ++i)
            otherInput.setSample(channel, i, 0.4f * other.next());
    }

    const bool rejectOk = ! AudioSession::findQuickPunchSeam(ring, windowStart, expected, otherInput).has_value();
    check(withReason("Audit DS-M2 seam finder rejects a take from another input", rejectOk,
                     "an unrelated take matched the ring"),
          rejectOk);

    juce::AudioBuffer<float> silent(2, kHead);
    silent.clear();
    const bool silentOk = ! AudioSession::findQuickPunchSeam(ring, windowStart, expected, silent).has_value();
    check(withReason("Audit DS-M2 seam finder treats a silent take as unknown", silentOk,
                     "a silent take returned a seam"),
          silentOk);
}

void testSeamHasNoDoubledAudio(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    auto* track = session.getProjectController().addAudioTrack("Audit Seam Ramp");
    bool ok = false;
    juce::String reason = "the track could not be created";

    if (track != nullptr) {
        startQuickPunch(session, { track });
        RampFeeder feeder { session };
        feeder.push(kPreBlocks);

        session.beginQuickPunchCapture(kPunchBeat);
        const auto expected = feeder.next;   // the punch index in ring samples
        const auto retained = session.getQuickPunchCaptureInfo().retainedSeconds;

        feeder.push(kPostBlocks);
        session.endQuickPunchCapture();

        // The take starts two blocks after the punch index and continues the ramp from there.
        const std::int64_t takeStart = expected + 2 * kBlockSamples;
        const auto takeFile = tempDir.getChildFile("seam_ramp_take.wav");
        const int takeSamples = 24000;
        const bool wrote = writeMonoWav(takeFile, rampTake(takeStart, takeSamples));
        auto clip = wrote ? insertTake(session, *track, takeFile) : te::WaveAudioClip::Ptr {};

        if (clip == nullptr) {
            reason = "the take could not be written or inserted";
        } else {
            const bool merged = session.applyQuickPunchPreRoll();
            auto* mergedClip = lastWaveClip(*track);
            std::vector<float> samples;

            if (! merged || mergedClip == nullptr) {
                reason = "the pre-roll was not merged";
            } else if (! readFirstChannel(mergedClip->getOriginalFile(), samples)) {
                reason = "the merged file cannot be read";
            } else {
                // Pre-roll runs from the seam minus the retained window, so the merged file is one ramp.
                const auto retainedSamples = static_cast<std::int64_t>(std::llround(retained * kSampleRate));
                const std::int64_t base = takeStart - retainedSamples;
                const auto expectedLength = static_cast<std::size_t>(retainedSamples + takeSamples);
                double worst = 0.0;
                std::size_t worstIndex = 0;

                for (std::size_t k = 0; k < juce::jmin(samples.size(), expectedLength); ++k) {
                    const double deviation = std::abs(static_cast<double>(samples[k])
                                                      - rampValue(base + static_cast<std::int64_t>(k)));

                    if (deviation > worst) {
                        worst = deviation;
                        worstIndex = k;
                    }
                }

                // One sample of the 1e-6 ramp is a deviation of 1e-6. 24 bit quantisation is about 6e-8.
                if (samples.size() != expectedLength)
                    reason = "merged length " + juce::String(static_cast<int>(samples.size())) + " instead of "
                             + juce::String(static_cast<int>(expectedLength));
                else if (worst > 3.0e-7)
                    reason = "sample " + juce::String(static_cast<int>(worstIndex)) + " is off the ramp by "
                             + juce::String(worst, 9);
                else
                    ok = true;
            }
        }

        stopQuickPunch(session, { track });
    }

    check(withReason("Audit DS-M2 merged take has no doubled audio at the seam", ok, reason), ok);
}

// Audit32 1.4: a mono take gets its matched ring channel at full level, never a mix of both.
void testMonoPreRollUsesMatchedChannel(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    struct Case {
        const char* name;
        const char* fileName;
        bool monoDevice;
    };

    for (const auto& testCase : { Case { "mono device", "mono_device_take.wav", true },
                                  Case { "stereo input two", "stereo_input_take.wav", false } })
    {
        auto* track = session.getProjectController().addAudioTrack(juce::String("Audit Mono PreRoll ")
                                                                   + testCase.name);
        bool ok = false;
        juce::String reason = "the track could not be created";

        if (track != nullptr) {
            startQuickPunch(session, { track });

            std::int64_t next = 0;
            auto pushBlock = [&](int blocks) {
                for (int block = 0; block < blocks; ++block) {
                    std::vector<float> left(static_cast<std::size_t>(kBlockSamples));
                    std::vector<float> right(static_cast<std::size_t>(kBlockSamples));

                    for (int i = 0; i < kBlockSamples; ++i) {
                        left[static_cast<std::size_t>(i)] = rampValue(next + i);
                        right[static_cast<std::size_t>(i)] = -left[static_cast<std::size_t>(i)];
                    }

                    const float* pointers[2] { left.data(), right.data() };
                    session.appendQuickPunchInputBlock(pointers, testCase.monoDevice ? 1 : 2,
                                                       kBlockSamples);
                    next += kBlockSamples;
                }
            };

            pushBlock(kPreBlocks);
            session.beginQuickPunchCapture(kPunchBeat);
            const auto expected = next;
            pushBlock(kPostBlocks);
            session.endQuickPunchCapture();

            const auto takeFile = tempDir.getChildFile(testCase.fileName);
            const int takeSamples = 24000;
            const bool wrote = writeMonoWav(takeFile, rampTake(expected, takeSamples));
            auto clip = wrote ? insertTake(session, *track, takeFile) : te::WaveAudioClip::Ptr {};

            if (clip == nullptr) {
                reason = "the take could not be written or inserted";
            } else {
                const bool merged = session.applyQuickPunchPreRoll();
                auto* mergedClip = lastWaveClip(*track);
                std::vector<float> samples;

                if (! merged || mergedClip == nullptr) {
                    reason = "the pre-roll was not merged";
                } else if (! readFirstChannel(mergedClip->getOriginalFile(), samples)) {
                    reason = "the merged file cannot be read";
                } else if (samples.size() <= static_cast<std::size_t>(takeSamples)) {
                    reason = "the merged file holds no pre-roll";
                } else {
                    const auto preRollOut = static_cast<std::int64_t>(samples.size()) - takeSamples;
                    const std::int64_t base = expected - preRollOut;
                    double worst = 0.0;

                    for (std::int64_t k = 0; k < preRollOut; ++k)
                        worst = juce::jmax(worst, std::abs(static_cast<double>(samples[static_cast<std::size_t>(k)])
                                                          - rampValue(base + k)));

                    if (worst > 3.0e-7)
                        reason = "pre-roll is off the matched channel by " + juce::String(worst, 9);
                    else
                        ok = true;
                }
            }

            stopQuickPunch(session, { track });
        }

        check(withReason(juce::String("Audit32 1.4 mono pre-roll keeps the matched channel (")
                             + testCase.name + ")",
                         ok, reason),
              ok);
    }
}

void testUndoIsOneStep(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();
    auto* track = session.getProjectController().addAudioTrack("Audit Undo Pass");
    bool ok = false;
    juce::String reason = "the track could not be created";

    if (track != nullptr) {
        startQuickPunch(session, { track });
        RampFeeder feeder { session };
        feeder.push(kPreBlocks);
        session.beginQuickPunchCapture(kPunchBeat);
        const auto expected = feeder.next;
        feeder.push(kPostBlocks);
        session.endQuickPunchCapture();

        const auto takeFile = tempDir.getChildFile("undo_take.wav");
        const bool wrote = writeMonoWav(takeFile, rampTake(expected, 24000));
        const auto historyBefore = undo::makeHistoryPositionSignature(undoManager);

        // One record pass: its take and the pre-roll swap share a single transaction.
        RecordController::beginRecordPass(edit);
        auto clip = wrote ? insertTake(session, *track, takeFile) : te::WaveAudioClip::Ptr {};

        if (clip == nullptr) {
            reason = "the take could not be written or inserted";
        } else {
            const bool merged = session.applyQuickPunchPreRoll();
            auto* mergedClip = lastWaveClip(*track);
            const bool mergedOk = merged && mergedClip != nullptr
                                  && mergedClip->getPosition().getOffset().inSeconds() > 1.9;

            undoManager.undo();

            const bool trackEmpty = track->getClips().isEmpty();
            const bool depthOk = undo::makeHistoryPositionSignature(undoManager) == historyBefore;

            if (! mergedOk)
                reason = "the pre-roll was not merged into the take";
            else if (! trackEmpty)
                reason = "a clip is left on the track after one undo";
            else if (! depthOk)
                reason = "one undo did not return the history to where it started";
            else
                ok = true;
        }

        // The undo left the record pass transaction behind as the current one. Start a fresh one.
        undo::beginTransaction(edit, "Audit Quick Punch cleanup");
        stopQuickPunch(session, { track });
    }

    check(withReason("Audit DS-M6 pre-roll and take undo in one step", ok, reason), ok);
}

void testEveryArmedTrack(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    auto& controller = session.getProjectController();
    auto* first = controller.addAudioTrack("Audit Armed One");
    auto* second = controller.addAudioTrack("Audit Armed Two");
    bool ok = false;
    juce::String reason = "the tracks could not be created";

    if (first != nullptr && second != nullptr) {
        startQuickPunch(session, { first, second });
        RampFeeder feeder { session };
        feeder.push(kPreBlocks);
        session.beginQuickPunchCapture(kPunchBeat);
        const auto expected = feeder.next;
        const auto retained = session.getQuickPunchCaptureInfo().retainedSeconds;
        feeder.push(kPostBlocks);
        session.endQuickPunchCapture();

        const auto takeA = tempDir.getChildFile("armed_take_a.wav");
        const auto takeB = tempDir.getChildFile("armed_take_b.wav");
        const bool wrote = writeMonoWav(takeA, rampTake(expected, 24000))
                           && writeMonoWav(takeB, rampTake(expected, 24000));
        auto clipA = wrote ? insertTake(session, *first, takeA) : te::WaveAudioClip::Ptr {};
        auto clipB = wrote ? insertTake(session, *second, takeB) : te::WaveAudioClip::Ptr {};

        if (clipA == nullptr || clipB == nullptr) {
            reason = "the takes could not be written or inserted";
        } else {
            const bool merged = session.applyQuickPunchPreRoll();
            const auto* mergedA = lastWaveClip(*first);
            const auto* mergedB = lastWaveClip(*second);
            const bool offsetsOk = mergedA != nullptr && mergedB != nullptr
                                   && std::abs(mergedA->getPosition().getOffset().inSeconds() - retained) < 0.01
                                   && std::abs(mergedB->getPosition().getOffset().inSeconds() - retained) < 0.01;
            const bool countsOk = first->getClips().size() == 1 && second->getClips().size() == 1;

            if (! merged)
                reason = "no take got its pre-roll";
            else if (! offsetsOk)
                reason = "a take does not start its pre-roll at the retained length";
            else if (! countsOk)
                reason = "a track gained or lost clips";
            else
                ok = true;
        }

        stopQuickPunch(session, { first, second });
    }

    check(withReason("Audit DS-M6 every armed track with a matching take gets its pre-roll", ok, reason), ok);
}

void testOtherInputKeepsNoPreRoll(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    auto* track = session.getProjectController().addAudioTrack("Audit Other Input");
    bool ok = false;
    juce::String reason = "the track could not be created";

    if (track != nullptr) {
        startQuickPunch(session, { track });
        RampFeeder feeder { session };
        feeder.push(kPreBlocks);
        session.beginQuickPunchCapture(kPunchBeat);
        feeder.push(kPostBlocks);
        session.endQuickPunchCapture();

        // Another input records noise, which the ring never held.
        const auto takeFile = tempDir.getChildFile("other_input_take.wav");
        const bool wrote = writeMonoWav(takeFile, noiseTake(4242, 48000));
        auto clip = wrote ? insertTake(session, *track, takeFile) : te::WaveAudioClip::Ptr {};

        if (clip == nullptr) {
            reason = "the take could not be written or inserted";
        } else {
            const bool merged = session.applyQuickPunchPreRoll();
            const auto* current = lastWaveClip(*track);
            const bool untouched = current == clip.get()
                                   && current->getPosition().getOffset().inSeconds() < 1.0e-6
                                   && current->getOriginalFile() == takeFile;
            // Earlier checks in this suite leave their own merged files in tempDir, so only this take's name counts.
            const bool noMergedFile = tempDir.findChildFiles(juce::File::findFiles, false,
                                                             "other_input_take_qp*").isEmpty();

            if (merged)
                reason = "the apply reported a pre-roll for the other input";
            else if (! untouched)
                reason = "the take's clip offset or source file changed";
            else if (! noMergedFile)
                reason = "a merged file was written for the other input";
            else
                ok = true;
        }

        stopQuickPunch(session, { track });
    }

    check(withReason("Audit DS-M6 a take from another input keeps no pre-roll", ok, reason), ok);
}

} // namespace

void runAuditPunchSelfTests(AudioSession& session, const CheckFn& check)
{
    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusAuditPunch_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    testSeamFinder(check);
    testSeamHasNoDoubledAudio(session, tempDir, check);
    testMonoPreRollUsesMatchedChannel(session, tempDir, check);
    testEveryArmedTrack(session, tempDir, check);
    testOtherInputKeepsNoPreRoll(session, tempDir, check);
    testUndoIsOneStep(session, tempDir, check);

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
