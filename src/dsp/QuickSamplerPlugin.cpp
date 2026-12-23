#include "dsp/QuickSamplerPlugin.h"
#include "dsp/FourPointRead.h"
#include "dsp/PluginParameterDetach.h"

#include <juce_events/juce_events.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <thread>
#include <vector>

namespace kantus {

namespace {

/** The choke and steal fade curve (dsp-spec 4): fadeGain falls linearly from 1 to 0, and the output follows
    smoothstep t^2 (3 - 2t), whose slope is zero at both ends, so the fade has no slope corner to click. T5
    reads a full-scale tone choked this way at -71.7 dBFS through its 2 kHz high-pass (2026-12-08). */
inline float chokeFadeCurve(float fadeGain) noexcept
{
    const float t = std::clamp(fadeGain, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

const juce::Identifier kSamplePathProp { "samplePath" };
const juce::Identifier kSlicesProp { "slices" };
const juce::Identifier kSampleMissingProp { "sampleMissing" };
const juce::Identifier kRootNoteProp { "rootNote" };
const juce::Identifier kTuneProp { "tuneCents" };
const juce::Identifier kGainProp { "gainDb" };
const juce::Identifier kLoopModeProp { "loopMode" };
const juce::Identifier kLoopStartProp { "loopStart" };
const juce::Identifier kLoopEndProp { "loopEnd" };
const juce::Identifier kReleaseProp { "releaseMs" };
const juce::Identifier kSliceCountProp { "sliceCount" };
const juce::Identifier kPlayModeProp { "playMode" };

/** Steal and choke fades (dsp-spec 4): 5 ms, on the smoothstep curve. */
constexpr double kChokeFadeSec = 0.005;

float releaseCoefficient(double releaseMs, double sampleRate) noexcept
{
    const double seconds = std::max(0.005, releaseMs * 0.001);
    const double sr = std::max(8000.0, sampleRate);
    return static_cast<float>(std::exp(-6.907755278982137 / (seconds * sr)));
}

juce::String formatCents(float value)
{
    return (value >= 0.05f ? "+" : "") + juce::String(value, 1) + " ct";
}

juce::String formatDb(float value)
{
    return (value > 0.05f ? "+" : "") + juce::String(value, 1) + " dB";
}

juce::String formatMs(float value)
{
    return juce::String(juce::roundToInt(value)) + " ms";
}

juce::String formatSampleIndex(float value)
{
    return juce::String(juce::roundToInt(value));
}

struct ScopedAudioFlight {
    std::atomic<int>& counter;

    explicit ScopedAudioFlight(std::atomic<int>& c) noexcept : counter(c)
    {
        counter.fetch_add(1, std::memory_order_seq_cst);
    }

    ~ScopedAudioFlight() noexcept
    {
        counter.fetch_sub(1, std::memory_order_seq_cst);
    }
};

} // namespace

//==============================================================================
const char* QuickSamplerPlugin::xmlTypeName = "kantusQuickSampler";

juce::ValueTree QuickSamplerPlugin::create()
{
    juce::ValueTree v(te::IDs::PLUGIN);
    v.setProperty(te::IDs::type, xmlTypeName, nullptr);
    return v;
}

juce::StringArray QuickSamplerPlugin::getPlayModeNames()
{
    return { "Classic", "One Shot", "Slice" };
}

juce::StringArray QuickSamplerPlugin::getLoopModeNames()
{
    return { "Off", "Loop", "Ping-Pong" };
}

//==============================================================================
QuickSamplerPlugin::QuickSamplerPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();

    samplePathValue.referTo(state, kSamplePathProp, um, juce::String {});
    slicesValue.referTo(state, kSlicesProp, um, juce::String {});
    rootNoteValue.referTo(state, kRootNoteProp, um, 60);
    tuneValue.referTo(state, kTuneProp, um, 0.0f);
    gainValue.referTo(state, kGainProp, um, 0.0f);
    loopModeValue.referTo(state, kLoopModeProp, um, 0);
    loopStartValue.referTo(state, kLoopStartProp, um, 0);
    loopEndValue.referTo(state, kLoopEndProp, um, 0);
    releaseValue.referTo(state, kReleaseProp, um, 40.0f);
    sliceCountValue.referTo(state, kSliceCountProp, um, 1);
    playModeValue.referTo(state, kPlayModeProp, um, 0);

    createParameters();

    playModeAtomic.store(juce::jlimit(0, 2, playModeValue.get()), std::memory_order_release);

    for (auto& voice : voices)
        voice = Voice {};

    const juce::String persistedPath = samplePathValue.get();
    heldPath = persistedPath;
    if (persistedPath.isNotEmpty()) {
        // The stored text is kept as it is, so a relative path survives the load and the next save bundles it again.
        const juce::File sampleFile = resolveSamplePath(edit, persistedPath);
        if (sampleFile.existsAsFile()) {
            // D-12: decode persisted samples asynchronously off the message thread when available.
            if (juce::MessageManager::getInstanceWithoutCreating() != nullptr
                && juce::MessageManager::existsAndIsCurrentThread())
                startAsyncSampleLoad(sampleFile, slicesValue.get(), persistedPath);
            else
                loadSampleInternal(sampleFile, slicesValue.get(), persistedPath);
        } else {
            markSampleMissing(sampleFile, persistedPath);
        }
    }
}

QuickSamplerPlugin::~QuickSamplerPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    asyncLoadState->requestId.fetch_add(1u, std::memory_order_acq_rel);
    asyncLoadState->alive.store(false, std::memory_order_release);
    asyncLoadState->done.signal();
    aliveToken->store(false, std::memory_order_release);
    activeSnapshot.store(nullptr, std::memory_order_seq_cst);
    notifyListenersOfDeletion();

    std::lock_guard<std::mutex> lock(sampleManageMutex);
    ownedSnapshot.reset();
    retiredSnapshots.clear();
}

void QuickSamplerPlugin::createParameters()
{
    auto noteToString = [](float value) {
        const int note = juce::jlimit(0, 127, juce::roundToInt(value));
        return juce::MidiMessage::getMidiNoteName(note, true, true, 3);
    };
    auto noteFromString = [](const juce::String& text) {
        return static_cast<float>(juce::jlimit(0, 127, text.getIntValue()));
    };

    rootNoteParam = addParam("rootNote", "Root Note",
                             juce::NormalisableRange<float> { 0.0f, 127.0f, 1.0f },
                             noteToString,
                             noteFromString);
    rootNoteParam->attachToCurrentValue(rootNoteValue);

    tuneParam = addParam("tune", "Tune",
                         juce::NormalisableRange<float> { -100.0f, 100.0f, 0.1f },
                         formatCents,
                         [](const juce::String& text) { return juce::jlimit(-100.0f, 100.0f, text.getFloatValue()); });
    tuneParam->attachToCurrentValue(tuneValue);

    gainParam = addParam("gain", "Gain",
                         juce::NormalisableRange<float> { -60.0f, 12.0f, 0.1f },
                         formatDb,
                         [](const juce::String& text) { return juce::jlimit(-60.0f, 12.0f, text.getFloatValue()); });
    gainParam->attachToCurrentValue(gainValue);

    auto loopModeToString = [](float value) {
        const auto names = getLoopModeNames();
        return names[juce::jlimit(0, names.size() - 1, juce::roundToInt(value))];
    };
    auto loopModeFromString = [](const juce::String& text) {
        const int index = getLoopModeNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };

    loopModeParam = addParam("loopMode", "Loop Mode",
                             juce::NormalisableRange<float> { 0.0f, 2.0f, 1.0f },
                             loopModeToString,
                             loopModeFromString);
    loopModeParam->attachToCurrentValue(loopModeValue);

    loopStartParam = addParam("loopStart", "Loop Start",
                              juce::NormalisableRange<float> { 0.0f, static_cast<float>(kMaxLoopSamples), 1.0f },
                              formatSampleIndex,
                              [](const juce::String& text) {
                                  return juce::jlimit(0.0f, static_cast<float>(kMaxLoopSamples), text.getFloatValue());
                              });
    loopStartParam->attachToCurrentValue(loopStartValue);

    loopEndParam = addParam("loopEnd", "Loop End",
                            juce::NormalisableRange<float> { 0.0f, static_cast<float>(kMaxLoopSamples), 1.0f },
                            formatSampleIndex,
                            [](const juce::String& text) {
                                return juce::jlimit(0.0f, static_cast<float>(kMaxLoopSamples), text.getFloatValue());
                            });
    loopEndParam->attachToCurrentValue(loopEndValue);

    releaseParam = addParam("release", "Release",
                            juce::NormalisableRange<float> { 5.0f, 500.0f, 1.0f },
                            formatMs,
                            [](const juce::String& text) { return juce::jlimit(5.0f, 500.0f, text.getFloatValue()); });
    releaseParam->attachToCurrentValue(releaseValue);

    sliceCountParam = addParam("sliceCount", "Slice Count",
                               juce::NormalisableRange<float> { 1.0f, static_cast<float>(kMaxSlices), 1.0f },
                               formatSampleIndex,
                               [](const juce::String& text) {
                                   return juce::jlimit(1.0f, static_cast<float>(kMaxSlices), text.getFloatValue());
                               });
    sliceCountParam->attachToCurrentValue(sliceCountValue);
}

//==============================================================================
bool QuickSamplerPlugin::decodeFileToBuffer(const juce::File& file, std::shared_ptr<SampleBuffer>& outBuffer)
{
    outBuffer.reset();

    if (!file.existsAsFile())
        return false;

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->numChannels == 0)
        return false;

    const int numFrames = static_cast<int>(
        std::min<juce::int64>(reader->lengthInSamples, static_cast<juce::int64>(kMaxSampleFrames)));
    if (numFrames <= 1)
        return false;

    auto decoded = std::make_shared<SampleBuffer>();
    decoded->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    decoded->audio.setSize(2, numFrames, false, true, false);
    decoded->audio.clear();

    const bool useRight = reader->numChannels > 1;
    if (!reader->read(&decoded->audio, 0, numFrames, 0, true, useRight))
        return false;

    if (!useRight)
        decoded->audio.copyFrom(1, 0, decoded->audio, 0, 0, numFrames);

    for (int channel = 0; channel < decoded->audio.getNumChannels(); ++channel) {
        float* samples = decoded->audio.getWritePointer(channel);
        for (int i = 0; i < numFrames; ++i)
            if (!std::isfinite(samples[i]))
                samples[i] = 0.0f;
    }

    outBuffer = std::move(decoded);
    return true;
}

std::shared_ptr<QuickSamplerPlugin::SampleSnapshot>
QuickSamplerPlugin::makeSingleSliceSnapshot(std::shared_ptr<SampleBuffer> buffer) const
{
    auto snapshot = std::make_shared<SampleSnapshot>();
    snapshot->buffer = std::move(buffer);
    snapshot->sliceCount = 1;
    snapshot->sliceStarts[0] = 0;
    return snapshot;
}

int QuickSamplerPlugin::parseSliceStarts(const juce::String& text,
                                         const SampleBuffer& buffer,
                                         std::array<int, kMaxSlices>& starts) const
{
    starts.fill(0);

    if (text.isEmpty())
        return 0;

    const int numFrames = buffer.audio.getNumSamples();
    if (numFrames <= 0)
        return 0;

    const auto tokens = juce::StringArray::fromTokens(text, ",", "");
    int count = 0;

    for (const auto& token : tokens) {
        if (count >= kMaxSlices)
            break;

        const int value = token.trim().getIntValue();
        if (value < 0 || value >= numFrames)
            continue;
        if (count > 0 && value <= starts[static_cast<std::size_t>(count - 1)])
            continue;

        starts[static_cast<std::size_t>(count++)] = value;
    }

    return count;
}

juce::String QuickSamplerPlugin::encodeSliceStarts(const SampleSnapshot& snapshot) const
{
    juce::String text;

    for (int i = 0; i < snapshot.sliceCount; ++i) {
        if (i > 0)
            text << ",";
        text << juce::String(snapshot.sliceStarts[static_cast<std::size_t>(i)]);
    }

    return text;
}

void QuickSamplerPlugin::publishSnapshot(std::shared_ptr<SampleSnapshot> snapshot, bool keepSlicesInState)
{
    std::lock_guard<std::mutex> lock(sampleManageMutex);

    // The revision is monotonic, including across a null (missing) snapshot, so
    // the audio thread can never confuse a new sample with the one voices hold.
    const std::uint32_t nextRevision = sampleRevision.load(std::memory_order_acquire) + 1u;
    if (snapshot != nullptr)
        snapshot->revision = nextRevision;
    if (keepSlicesInState)
        slicesValue = snapshot != nullptr ? encodeSliceStarts(*snapshot) : juce::String {};

    if (ownedSnapshot != nullptr)
        retiredSnapshots.push_back(std::move(ownedSnapshot));

    ownedSnapshot = std::move(snapshot);
    activeSnapshot.store(ownedSnapshot.get(), std::memory_order_seq_cst);
    sampleRevision.store(nextRevision, std::memory_order_seq_cst);

    reclaimRetiredSnapshotsLocked();
    if (! retiredSnapshots.empty())
        scheduleRetiredSnapshotReclaim();
}

void QuickSamplerPlugin::reclaimRetiredSnapshotsLocked()
{
    // Safe once no audio callback can be inside applyToBuffer with the old pointer.
    if (audioInFlight.load(std::memory_order_seq_cst) == 0)
        retiredSnapshots.clear();
}

void QuickSamplerPlugin::scheduleRetiredSnapshotReclaim()
{
    // Retry off-thread reclaim when the audio thread was in flight on publish (P1 D-11).
    auto alive = aliveToken;
    juce::Timer::callAfterDelay(50, [this, alive] {
        if (! alive->load(std::memory_order_acquire))
            return;

        std::lock_guard<std::mutex> lock(sampleManageMutex);
        reclaimRetiredSnapshotsLocked();
        if (! retiredSnapshots.empty())
            scheduleRetiredSnapshotReclaim();
    });
}

bool QuickSamplerPlugin::markSampleMissing(const juce::File& file, const juce::String& storedText)
{
    publishSnapshot(nullptr);

    sampleMissingFlag.store(true, std::memory_order_release);
    if (storedText.isNotEmpty())
        setStoredSamplePath(storedText);
    else
        samplePathValue = file.getFullPathName();
    heldPath = samplePathValue.get();
    state.setProperty(kSampleMissingProp, true, nullptr);
    changed();
    return false;
}

bool QuickSamplerPlugin::loadSampleInternal(const juce::File& file, const juce::String& savedSlices,
                                            const juce::String& storedText)
{
    asyncLoadState->requestId.fetch_add(1u, std::memory_order_acq_rel);
    asyncLoadState->loading.store(false, std::memory_order_release);
    asyncLoadState->done.signal();

    if (file == juce::File {})
        return false;

    // Restores pass the stored text so a relative path is not replaced by the absolute one.
    if (storedText.isNotEmpty())
        setStoredSamplePath(storedText);
    else
        samplePathValue = file.getFullPathName();
    heldPath = samplePathValue.get();

    std::shared_ptr<SampleBuffer> buffer;
    if (!decodeFileToBuffer(file, buffer))
        return markSampleMissing(file, storedText);

    auto snapshot = makeSingleSliceSnapshot(std::move(buffer));

    const bool restoring = savedSlices.isNotEmpty();
    if (restoring) {
        std::array<int, kMaxSlices> starts {};
        const int count = parseSliceStarts(savedSlices, *snapshot->buffer, starts);
        if (count > 0) {
            snapshot->sliceStarts = starts;
            snapshot->sliceCount = count;
        }
    }

    publishSnapshot(std::move(snapshot));

    sampleMissingFlag.store(false, std::memory_order_release);
    state.setProperty(kSampleMissingProp, false, nullptr);

    if (!restoring) {
        if (loopStartParam != nullptr)
            loopStartParam->setParameter(0.0f, juce::dontSendNotification);
        if (loopEndParam != nullptr) {
            const int length = ownedSnapshot != nullptr && ownedSnapshot->buffer != nullptr
                                   ? ownedSnapshot->buffer->audio.getNumSamples()
                                   : 0;
            loopEndParam->setParameter(static_cast<float>(juce::jlimit(0, kMaxLoopSamples, length)),
                                       juce::dontSendNotification);
        }
        if (sliceCountParam != nullptr)
            sliceCountParam->setParameter(1.0f, juce::dontSendNotification);
    }

    changed();
    return true;
}

bool QuickSamplerPlugin::loadSampleFile(const juce::File& file)
{
    return loadSampleInternal(file, juce::String {});
}

void QuickSamplerPlugin::startAsyncSampleLoad(const juce::File& file,
                                              const juce::String& savedSlices,
                                              const juce::String& storedText)
{
    if (file == juce::File {})
        return;

    const std::uint32_t requestId = asyncLoadState->requestId.fetch_add(1u, std::memory_order_acq_rel) + 1u;
    asyncLoadState->loading.store(true, std::memory_order_release);
    asyncLoadState->done.reset();

    auto loadState = asyncLoadState;
    auto parseSlicesFn = [savedSlices](const SampleBuffer& buffer, std::array<int, kMaxSlices>& starts) -> int {
        if (savedSlices.isEmpty())
            return 0;
        juce::StringArray tokens;
        tokens.addTokens(savedSlices, ",", "");
        tokens.removeEmptyStrings(true);
        starts.fill(0);
        const int numSamples = buffer.audio.getNumSamples();
        int count = 0;
        for (const auto& token : tokens) {
            if (count >= kMaxSlices)
                break;
            const int frame = token.trim().getIntValue();
            if (frame < 0 || frame >= numSamples)
                continue;
            if (count > 0 && frame <= starts[static_cast<std::size_t>(count - 1)])
                continue;
            starts[static_cast<std::size_t>(count++)] = frame;
        }
        return count;
    };

    std::thread([this, file, savedSlices, storedText, loadState, requestId, parseSlicesFn]() {
        if (! loadState->alive.load(std::memory_order_acquire)
            || loadState->requestId.load(std::memory_order_acquire) != requestId) {
            loadState->loading.store(false, std::memory_order_release);
            loadState->done.signal();
            return;
        }

        std::shared_ptr<SampleBuffer> buffer;
        const bool decoded = decodeFileToBuffer(file, buffer);
        std::shared_ptr<SampleSnapshot> snapshot;
        bool restoring = savedSlices.isNotEmpty();

        if (decoded && buffer != nullptr) {
            snapshot = std::make_shared<SampleSnapshot>();
            snapshot->buffer = buffer;
            snapshot->sliceCount = 1;
            snapshot->sliceStarts[0] = 0;
            if (restoring) {
                std::array<int, kMaxSlices> starts {};
                const int count = parseSlicesFn(*buffer, starts);
                if (count > 0) {
                    snapshot->sliceStarts = starts;
                    snapshot->sliceCount = count;
                }
            }
        }

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync([this, file, storedText, decoded, restoring,
                                             snapshot = std::move(snapshot), loadState, requestId]() mutable {
                if (! loadState->alive.load(std::memory_order_acquire)
                    || loadState->requestId.load(std::memory_order_acquire) != requestId) {
                    loadState->loading.store(false, std::memory_order_release);
                    loadState->done.signal();
                    return;
                }

                if (decoded && snapshot != nullptr) {
                    publishSnapshot(std::move(snapshot));
                    sampleMissingFlag.store(false, std::memory_order_release);
                    state.setProperty(kSampleMissingProp, false, nullptr);
                    if (! restoring) {
                        if (loopStartParam != nullptr)
                            loopStartParam->setParameter(0.0f, juce::dontSendNotification);
                        if (loopEndParam != nullptr) {
                            const int length = ownedSnapshot != nullptr && ownedSnapshot->buffer != nullptr
                                                   ? ownedSnapshot->buffer->audio.getNumSamples()
                                                   : 0;
                            loopEndParam->setParameter(static_cast<float>(juce::jlimit(0, kMaxLoopSamples, length)),
                                                       juce::dontSendNotification);
                        }
                        if (sliceCountParam != nullptr)
                            sliceCountParam->setParameter(1.0f, juce::dontSendNotification);
                    }
                    changed();
                } else {
                    markSampleMissing(file, storedText);
                }

                loadState->loading.store(false, std::memory_order_release);
                loadState->done.signal();
            });
        } else {
            loadState->loading.store(false, std::memory_order_release);
            loadState->done.signal();
        }
    }).detach();
}

void QuickSamplerPlugin::waitForPendingLoadForTest(int timeoutMs)
{
    if (! asyncLoadState->loading.load(std::memory_order_acquire))
        return;

    const auto deadline = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(std::max(1, timeoutMs));
    while (asyncLoadState->loading.load(std::memory_order_acquire)
           && juce::Time::getMillisecondCounter() < deadline) {
        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating(); mm != nullptr && mm->isThisTheMessageThread())
            mm->runDispatchLoopUntil(10);
        else
            asyncLoadState->done.wait(10);
    }
}

juce::File QuickSamplerPlugin::resolveSamplePath(const te::Edit& edit, const juce::String& stored)
{
    if (stored.isEmpty())
        return {};

    if (juce::File::isAbsolutePath(stored))
        return juce::File(stored);

    if (edit.editFileRetriever) {
        const juce::File editFile = edit.editFileRetriever();
        if (editFile != juce::File {})
            return editFile.getParentDirectory().getChildFile(stored);
    }

    return {};
}

void QuickSamplerPlugin::setStoredSamplePath(const juce::String& storedPath)
{
    // No undo step: this follows a load, a restore or a bundle save, not a user edit.
    const bool isTheHeldSound = state[kSamplePathProp].toString() == heldPath;
    if (isTheHeldSound)
        heldPath = storedPath;
    state.setProperty(kSamplePathProp, storedPath, nullptr);
}

void QuickSamplerPlugin::followState()
{
    const juce::String path = state[kSamplePathProp].toString();
    const juce::String slices = state[kSlicesProp].toString();

    const auto withSlices = [&](std::shared_ptr<SampleSnapshot> snapshot) {
        std::array<int, kMaxSlices> starts {};
        if (const int count = parseSliceStarts(slices, *snapshot->buffer, starts); count > 0) {
            snapshot->sliceStarts = starts;
            snapshot->sliceCount = count;
        }
        return snapshot;
    };

    if (path == heldPath) {
        std::shared_ptr<SampleSnapshot> current;
        {
            std::lock_guard<std::mutex> lock(sampleManageMutex);
            current = ownedSnapshot;
        }
        if (current != nullptr && current->buffer != nullptr && slices.isNotEmpty() && slices != encodeSliceStarts(*current))
            publishSnapshot(withSlices(std::make_shared<SampleSnapshot>(*current)), false);
        return;
    }

    // A sound that is still being read for the path before this one is not wanted any more.
    asyncLoadState->requestId.fetch_add(1u, std::memory_order_acq_rel);
    asyncLoadState->loading.store(false, std::memory_order_release);
    asyncLoadState->done.signal();

    heldPath = path;
    std::shared_ptr<SampleBuffer> buffer;
    const auto file = resolveSamplePath(edit, path);
    const bool found = file.existsAsFile() && decodeFileToBuffer(file, buffer);
    publishSnapshot(found ? withSlices(makeSingleSliceSnapshot(std::move(buffer))) : nullptr, false);

    const bool missing = path.isNotEmpty() && ! found;
    sampleMissingFlag.store(missing, std::memory_order_release);
    state.setProperty(kSampleMissingProp, missing, nullptr);
    changed();
}

void QuickSamplerPlugin::clearSample()
{
    publishSnapshot(nullptr);

    samplePathValue = juce::String {};
    heldPath = {};
    sampleMissingFlag.store(false, std::memory_order_release);
    state.setProperty(kSampleMissingProp, false, nullptr);
    changed();
}

void QuickSamplerPlugin::setSampleForTest(const juce::AudioBuffer<float>& buffer,
                                          double bufferSampleRate,
                                          int rootNote)
{
    if (buffer.getNumSamples() <= 0 || buffer.getNumChannels() <= 0) {
        clearSample();
        return;
    }

    auto sample = std::make_shared<SampleBuffer>();
    sample->sampleRate = bufferSampleRate > 0.0 ? bufferSampleRate : 44100.0;
    sample->audio.setSize(2, buffer.getNumSamples(), false, true, false);
    sample->audio.clear();

    const int sourceChannels = juce::jmin(2, buffer.getNumChannels());
    for (int channel = 0; channel < sourceChannels; ++channel)
        sample->audio.copyFrom(channel, 0, buffer, channel, 0, buffer.getNumSamples());

    if (sourceChannels == 1)
        sample->audio.copyFrom(1, 0, buffer, 0, 0, buffer.getNumSamples());

    publishSnapshot(makeSingleSliceSnapshot(std::move(sample)));

    samplePathValue = juce::String {};
    heldPath = {};
    sampleMissingFlag.store(false, std::memory_order_release);
    state.setProperty(kSampleMissingProp, false, nullptr);

    if (rootNoteParam != nullptr)
        rootNoteParam->setParameter(static_cast<float>(juce::jlimit(0, 127, rootNote)),
                                    juce::dontSendNotification);
    if (loopStartParam != nullptr)
        loopStartParam->setParameter(0.0f, juce::dontSendNotification);
    if (loopEndParam != nullptr)
        loopEndParam->setParameter(static_cast<float>(juce::jmin(kMaxLoopSamples, buffer.getNumSamples())),
                                   juce::dontSendNotification);
    if (sliceCountParam != nullptr)
        sliceCountParam->setParameter(1.0f, juce::dontSendNotification);

    changed();
}

int QuickSamplerPlugin::detectTransients(float thresholdDb, double minGapMs)
{
    std::shared_ptr<SampleSnapshot> current;
    {
        std::lock_guard<std::mutex> lock(sampleManageMutex);
        current = ownedSnapshot;
    }

    if (current == nullptr || current->buffer == nullptr)
        return 0;

    const auto& audio = current->buffer->audio;
    const int numFrames = audio.getNumSamples();
    const double bufferSampleRate = current->buffer->sampleRate;
    if (numFrames <= 1)
        return 0;

    const float riseThresholdDb = juce::jlimit(1.0f, 60.0f, thresholdDb);
    const double minGapSeconds = juce::jlimit(0.001, 5.0, minGapMs * 0.001);
    const int minGapSamples = juce::jmax(1, juce::roundToInt(minGapSeconds * bufferSampleRate));

    // 5 ms non-overlapping energy blocks. All of this runs on the message thread.
    const int blockFrames = juce::jlimit(32, 4096, juce::roundToInt(0.005 * bufferSampleRate));
    const int numBlocks = (numFrames + blockFrames - 1) / blockFrames;

    std::vector<double> blockPower(static_cast<std::size_t>(numBlocks), 0.0);
    const float* left = audio.getReadPointer(0);
    const float* right = audio.getNumChannels() > 1 ? audio.getReadPointer(1) : left;

    double peakPower = 0.0;
    for (int block = 0; block < numBlocks; ++block) {
        const int start = block * blockFrames;
        const int end = juce::jmin(numFrames, start + blockFrames);
        double sum = 0.0;
        for (int i = start; i < end; ++i) {
            const double mono = 0.5 * (static_cast<double>(left[i]) + static_cast<double>(right[i]));
            sum += mono * mono;
        }
        const double power = end > start ? sum / static_cast<double>(end - start) : 0.0;
        blockPower[static_cast<std::size_t>(block)] = power;
        peakPower = juce::jmax(peakPower, power);
    }

    const double peakDb = 10.0 * std::log10(peakPower + 1.0e-12);
    const double floorDb = juce::jmax(-70.0, peakDb - 45.0);

    auto detected = std::make_shared<SampleSnapshot>(*current);
    detected->sliceStarts.fill(0);
    detected->sliceCount = 0;

    double previousDb = -120.0;
    int lastStart = -minGapSamples;

    for (int block = 0; block < numBlocks; ++block) {
        const double db = 10.0 * std::log10(blockPower[static_cast<std::size_t>(block)] + 1.0e-12);
        const int blockStart = block * blockFrames;
        const bool loudEnough = db > floorDb;
        const bool rises = block > 0 && (db - previousDb) >= static_cast<double>(riseThresholdDb);

        if (loudEnough && rises && blockStart - lastStart >= minGapSamples
            && detected->sliceCount < kMaxSlices) {
            const int blockEnd = juce::jmin(numFrames, blockStart + blockFrames);

            float blockPeak = 0.0f;
            for (int i = blockStart; i < blockEnd; ++i)
                blockPeak = juce::jmax(blockPeak,
                                       std::abs(0.5f * (left[i] + right[i])));

            int onset = blockStart;
            const float threshold = juce::jmax(1.0e-4f, blockPeak * 0.1f);
            for (int i = blockStart; i < blockEnd; ++i) {
                if (std::abs(0.5f * (left[i] + right[i])) >= threshold) {
                    onset = i;
                    break;
                }
            }

            if (onset < numFrames && onset - lastStart >= minGapSamples) {
                detected->sliceStarts[static_cast<std::size_t>(detected->sliceCount++)] = onset;
                lastStart = onset;
            }
        }

        previousDb = db;
    }

    if (detected->sliceCount == 0) {
        detected->sliceStarts[0] = 0;
        detected->sliceCount = 1;
    }

    const int sliceCount = detected->sliceCount;
    publishSnapshot(std::move(detected));

    if (sliceCountParam != nullptr)
        sliceCountParam->setParameter(static_cast<float>(juce::jlimit(1, kMaxSlices, sliceCount)),
                                      juce::dontSendNotification);

    changed();
    return sliceCount;
}

//==============================================================================
bool QuickSamplerPlugin::hasSample() const noexcept
{
    return activeSnapshot.load(std::memory_order_acquire) != nullptr;
}

bool QuickSamplerPlugin::isSampleMissing() const noexcept
{
    return sampleMissingFlag.load(std::memory_order_acquire);
}

juce::String QuickSamplerPlugin::getSamplePath() const
{
    return samplePathValue.get();
}

juce::String QuickSamplerPlugin::getSampleName() const
{
    const juce::String path = samplePathValue.get();
    if (path.isEmpty())
        return "No sample";

    // The stored path can be relative to the project bundle, so take the name from the text.
    return path.replaceCharacter('\\', '/').fromLastOccurrenceOf("/", false, false);
}

std::uint32_t QuickSamplerPlugin::getSampleRevision() const noexcept
{
    return sampleRevision.load(std::memory_order_acquire);
}

double QuickSamplerPlugin::getLoadedSampleRate() const
{
    std::lock_guard<std::mutex> lock(sampleManageMutex);
    if (ownedSnapshot != nullptr && ownedSnapshot->buffer != nullptr)
        return ownedSnapshot->buffer->sampleRate;

    return 44100.0;
}

int QuickSamplerPlugin::getDetectedSliceCount() const
{
    std::lock_guard<std::mutex> lock(sampleManageMutex);
    return ownedSnapshot != nullptr ? ownedSnapshot->sliceCount : 0;
}

int QuickSamplerPlugin::getSliceStartSample(int sliceIndex) const
{
    std::lock_guard<std::mutex> lock(sampleManageMutex);
    if (ownedSnapshot == nullptr || sliceIndex < 0 || sliceIndex >= ownedSnapshot->sliceCount)
        return 0;

    return ownedSnapshot->sliceStarts[static_cast<std::size_t>(sliceIndex)];
}

int QuickSamplerPlugin::getActiveSliceCount() const
{
    const int detected = getDetectedSliceCount();
    if (detected <= 0)
        return 0;

    const int requested = sliceCountParam != nullptr
                              ? juce::roundToInt(sliceCountParam->getCurrentValue())
                              : detected;

    return juce::jlimit(1, detected, requested);
}

const juce::AudioBuffer<float>* QuickSamplerPlugin::getLoadedSampleBuffer() const
{
    std::lock_guard<std::mutex> lock(sampleManageMutex);
    if (ownedSnapshot != nullptr && ownedSnapshot->buffer != nullptr)
        return &ownedSnapshot->buffer->audio;

    return nullptr;
}

int QuickSamplerPlugin::getPlayMode() const noexcept
{
    return juce::jlimit(0, 2, playModeAtomic.load(std::memory_order_acquire));
}

void QuickSamplerPlugin::setPlayMode(int mode)
{
    const int clamped = juce::jlimit(0, 2, mode);
    playModeAtomic.store(clamped, std::memory_order_release);

    if (playModeValue.get() != clamped)
        playModeValue = clamped;

    changed();
}

int QuickSamplerPlugin::getLoopMode() const noexcept
{
    if (loopModeParam != nullptr)
        return juce::jlimit(0, 2, juce::roundToInt(loopModeParam->getCurrentValue()));

    return juce::jlimit(0, 2, loopModeValue.get());
}

void QuickSamplerPlugin::setLoopMode(int mode)
{
    const int clamped = juce::jlimit(0, 2, mode);
    if (loopModeParam != nullptr)
        loopModeParam->setParameter(static_cast<float>(clamped), juce::sendNotificationSync);
}

int QuickSamplerPlugin::getLoopStartSample() const
{
    if (loopStartParam != nullptr)
        return juce::jlimit(0, kMaxLoopSamples, juce::roundToInt(loopStartParam->getCurrentValue()));

    return juce::jlimit(0, kMaxLoopSamples, loopStartValue.get());
}

int QuickSamplerPlugin::getLoopEndSample() const
{
    if (loopEndParam != nullptr)
        return juce::jlimit(0, kMaxLoopSamples, juce::roundToInt(loopEndParam->getCurrentValue()));

    return juce::jlimit(0, kMaxLoopSamples, loopEndValue.get());
}

//==============================================================================
juce::String QuickSamplerPlugin::getName() const
{
    return getPluginName();
}

juce::String QuickSamplerPlugin::getShortName(int suggestedLength)
{
    if (suggestedLength <= 6)
        return "QSampl";

    return "Quick Sampler";
}

int QuickSamplerPlugin::getNumOutputChannelsGivenInputs(int)
{
    return 2;
}

te::Plugin::BusLayout QuickSamplerPlugin::getBusses() const
{
    return BusLayout::singleStereoInOut();
}

double QuickSamplerPlugin::getTailLength() const
{
    std::lock_guard<std::mutex> lock(sampleManageMutex);
    if (ownedSnapshot != nullptr && ownedSnapshot->buffer != nullptr
        && ownedSnapshot->buffer->sampleRate > 0.0) {
        return static_cast<double>(ownedSnapshot->buffer->audio.getNumSamples())
               / ownedSnapshot->buffer->sampleRate;
    }

    return 0.5;
}

void QuickSamplerPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    currentSampleRate = info.sampleRate > 0.0 ? info.sampleRate : 48000.0;
    sampleRate = currentSampleRate;
    blockSizeSamples = info.blockSizeSamples > 0 ? info.blockSizeSamples : 512;
    currentFadeSamples = juce::jlimit(8, 512, juce::roundToInt(0.0015 * currentSampleRate));

    resetVoicesAudioThread();
    lastAudioRevision = 0;
}

void QuickSamplerPlugin::deinitialise()
{
    resetVoicesAudioThread();

    std::lock_guard<std::mutex> lock(sampleManageMutex);
    reclaimRetiredSnapshotsLocked();
}

void QuickSamplerPlugin::reset()
{
    panicRequested.store(true, std::memory_order_release);
}

void QuickSamplerPlugin::midiPanic()
{
    panicRequested.store(true, std::memory_order_release);
}

void QuickSamplerPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void QuickSamplerPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v,
                                     samplePathValue,
                                     slicesValue,
                                     rootNoteValue,
                                     tuneValue,
                                     gainValue,
                                     loopModeValue,
                                     loopStartValue,
                                     loopEndValue,
                                     releaseValue,
                                     sliceCountValue,
                                     playModeValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();

    playModeAtomic.store(juce::jlimit(0, 2, playModeValue.get()), std::memory_order_release);

    const juce::String path = samplePathValue.get();
    if (path.isEmpty()) {
        heldPath = {};
        publishSnapshot(nullptr);
        sampleMissingFlag.store(false, std::memory_order_release);
        state.setProperty(kSampleMissingProp, false, nullptr);
        return;
    }

    const juce::File sampleFile = resolveSamplePath(edit, path);
    if (!sampleFile.existsAsFile()) {
        markSampleMissing(sampleFile, path);
        return;
    }

    const bool sameSampleLoaded = hasSample() && heldPath == path;
    if (!sameSampleLoaded || slicesValue.get().isEmpty())
        loadSampleInternal(sampleFile, slicesValue.get(), path);
    else
        sampleMissingFlag.store(false, std::memory_order_release);
}

void QuickSamplerPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree == state && property == kPlayModeProp) {
        const int mode = static_cast<int>(state.getProperty(kPlayModeProp, 0));
        playModeAtomic.store(juce::jlimit(0, 2, mode), std::memory_order_release);
    }

    // One Undo step changes several of these, so the sound follows once they are all there.
    if (tree == state && (property == kSamplePathProp || property == kSlicesProp) && ! followPending
        && juce::MessageManager::existsAndIsCurrentThread()) {
        followPending = true;
        juce::MessageManager::callAsync([this, alive = aliveToken] {
            if (! alive->load(std::memory_order_acquire))
                return;
            followPending = false;
            followState();
        });
    }

    te::Plugin::valueTreePropertyChanged(tree, property);
}

bool QuickSamplerPlugin::hasNameForMidiNoteNumber(int note, int /*midiChannel*/, juce::String& name)
{
    if (getPlayMode() != static_cast<int>(PlayMode::slice))
        return false;

    const int root = rootNoteParam != nullptr
                         ? juce::jlimit(0, 127, juce::roundToInt(rootNoteParam->getCurrentValue()))
                         : juce::jlimit(0, 127, rootNoteValue.get());
    const int count = getActiveSliceCount();
    const int index = note - root;

    if (index < 0 || index >= count)
        return false;

    name = "Slice " + juce::String(index + 1);
    return true;
}

//==============================================================================
void QuickSamplerPlugin::resetVoicesAudioThread() noexcept
{
    for (auto& voice : voices)
        voice = Voice {};

    liveVoiceCount.store(0, std::memory_order_relaxed);
    sustainPedalDown = false;
}

void QuickSamplerPlugin::releaseAllVoicesAudioThread(bool fastRelease, float releaseCoeff) noexcept
{
    const float fastCoeff = releaseCoefficient(0.01, currentSampleRate);

    for (auto& voice : voices) {
        if (!voice.active)
            continue;

        voice.sustainedByPedal = false;
        voice.releasing = true;
        voice.releaseCoeff = fastRelease ? fastCoeff : releaseCoeff;
    }
}

void QuickSamplerPlugin::chokeAllVoicesAudioThread() noexcept
{
    // All Sound Off (CC 120) fades every voice out within about 1.5 ms of the 60 dB floor,
    // so a pad choke is silent well inside the 2 ms budget without a hard cut.
    const double rate = std::max(8000.0, currentSampleRate);
    const float chokeCoeff = static_cast<float>(std::exp(-6.907755278982137 / (0.0015 * rate)));

    for (auto& voice : voices) {
        if (!voice.active)
            continue;

        voice.sustainedByPedal = false;
        voice.releasing = true;
        voice.releaseCoeff = chokeCoeff;
    }
}

int QuickSamplerPlugin::allocateVoiceIndex() noexcept
{
    // 1. An inactive voice.
    for (int i = 0; i < kMaxVoices; ++i)
        if (!voices[static_cast<std::size_t>(i)].active)
            return i;

    // 2. The quietest voice already in release.
    int quietestRelease = -1;
    float lowestEnv = 2.0f;
    for (int i = 0; i < kMaxVoices; ++i) {
        const auto& voice = voices[static_cast<std::size_t>(i)];
        if (voice.releasing && voice.envLevel < lowestEnv) {
            lowestEnv = voice.envLevel;
            quietestRelease = i;
        }
    }
    if (quietestRelease >= 0)
        return quietestRelease;

    // 3. The oldest voice still playing.
    int oldestIndex = 0;
    std::uint64_t oldestAge = voices[0].age;
    for (int i = 1; i < kMaxVoices; ++i) {
        if (voices[static_cast<std::size_t>(i)].age < oldestAge) {
            oldestAge = voices[static_cast<std::size_t>(i)].age;
            oldestIndex = i;
        }
    }
    return oldestIndex;
}

void QuickSamplerPlugin::fadeOutVoiceAudioThread(Voice& voice) noexcept
{
    if (voice.fading)
        return;

    voice.fading = true;
    voice.fadeGain = 1.0f;
    voice.fadeStep = static_cast<float>(1.0 / std::max(1.0, kChokeFadeSec * currentSampleRate));
    voice.sustainedByPedal = false;
}

void QuickSamplerPlugin::fadeOutAllVoicesAudioThread() noexcept
{
    for (auto& voice : voices)
        if (voice.active)
            fadeOutVoiceAudioThread(voice);
}

int QuickSamplerPlugin::claimFadeSlotAudioThread() noexcept
{
    // An inactive spare first. When every spare is still fading, the one nearest silence is cut.
    int quietest = kMaxVoices;
    float lowestGain = 2.0f;
    for (int i = kMaxVoices; i < kMaxVoices + kFadeVoices; ++i) {
        const auto& spare = voices[static_cast<std::size_t>(i)];
        if (!spare.active)
            return i;
        if (spare.fadeGain < lowestGain) {
            lowestGain = spare.fadeGain;
            quietest = i;
        }
    }
    return quietest;
}

int QuickSamplerPlugin::claimVoiceSlotAudioThread() noexcept
{
    const int index = allocateVoiceIndex();
    auto& victim = voices[static_cast<std::size_t>(index)];
    if (victim.active) {
        // The stolen voice is not cut: its copy fades out in a spare slot over 5 ms while the new note
        // takes its slot (dsp-spec 4). Spares are not counted, so only the victim leaves the count here.
        auto& spare = voices[static_cast<std::size_t>(claimFadeSlotAudioThread())];
        spare = victim;
        spare.spare = true;
        fadeOutVoiceAudioThread(spare);
        liveVoiceCount.fetch_sub(1, std::memory_order_relaxed);
    }
    victim = Voice {};
    return index;
}

void QuickSamplerPlugin::deactivateVoice(Voice& voice) noexcept
{
    if (voice.active) {
        voice.active = false;
        if (!voice.spare)
            liveVoiceCount.fetch_sub(1, std::memory_order_relaxed);
    }
}

void QuickSamplerPlugin::startVoiceAudioThread(int midiNote,
                                               float velocity,
                                               const SampleSnapshot* snapshot,
                                               int playMode,
                                               int loopMode,
                                               int rootNote,
                                               int loopStartParameter,
                                               int loopEndParameter,
                                               int sliceLimit,
                                               float releaseCoeff) noexcept
{
    if (snapshot == nullptr || snapshot->buffer == nullptr)
        return;

    const auto& audio = snapshot->buffer->audio;
    const int numFrames = audio.getNumSamples();
    if (numFrames < 2)
        return;

    const int tableSliceCount = juce::jlimit(1, kMaxSlices, snapshot->sliceCount);
    const int sliceCount = juce::jlimit(1, tableSliceCount, sliceLimit);
    const bool sliceMode = playMode == static_cast<int>(PlayMode::slice);

    int playStart = 0;
    int playEnd = numFrames;

    if (sliceMode) {
        const int sliceIndex = juce::jlimit(0, sliceCount - 1, midiNote - rootNote);
        playStart = juce::jlimit(0, numFrames - 1,
                                 snapshot->sliceStarts[static_cast<std::size_t>(sliceIndex)]);
        const int nextStart = sliceIndex + 1 < sliceCount
                                  ? snapshot->sliceStarts[static_cast<std::size_t>(sliceIndex + 1)]
                                  : numFrames;
        playEnd = juce::jlimit(playStart + 1, numFrames, nextStart);
    }

    if (playEnd - playStart < 2)
        return;

    const int index = claimVoiceSlotAudioThread();
    auto& voice = voices[static_cast<std::size_t>(index)];

    voice = Voice {};
    voice.active = true;
    voice.midiNote = juce::jlimit(0, 127, midiNote);
    voice.velocity = juce::jlimit(0.01f, 1.0f, velocity);
    voice.age = ++voiceAgeCounter;
    voice.playStart = playStart;
    voice.playEnd = playEnd;
    voice.samplePos = static_cast<double>(playStart);
    voice.envLevel = 1.0f;
    voice.releaseCoeff = releaseCoeff;
    voice.ignoresNoteOff = playMode != static_cast<int>(PlayMode::classic);

    if (sliceMode) {
        voice.pitchRatio = 1.0; // the key selects a slice, it does not transpose it
    } else {
        const double semitones = static_cast<double>(voice.midiNote - juce::jlimit(0, 127, rootNote));
        voice.pitchRatio = juce::jlimit(1.0 / 64.0, 64.0, std::pow(2.0, semitones / 12.0));
    }

    liveVoiceCount.fetch_add(1, std::memory_order_relaxed);

    if (playMode == static_cast<int>(PlayMode::classic) && loopMode != static_cast<int>(LoopMode::off)) {
        const int loopStart = juce::jlimit(playStart, playEnd - 2, loopStartParameter);
        const int loopEnd = juce::jlimit(loopStart + 2, playEnd, loopEndParameter);

        if (loopEnd - loopStart >= 4) {
            voice.looping = true;
            voice.loopStart = loopStart;
            voice.loopEnd = loopEnd;
            voice.pingPong = loopMode == static_cast<int>(LoopMode::pingPong);
        }
    }
}

void QuickSamplerPlugin::stopNoteAudioThread(int midiNote) noexcept
{
    for (auto& voice : voices) {
        // A voice already fading out has no note to release.
        if (!voice.active || voice.fading || voice.midiNote != midiNote || voice.ignoresNoteOff)
            continue;

        if (sustainPedalDown)
            voice.sustainedByPedal = true;
        else
            voice.releasing = true;
    }
}

void QuickSamplerPlugin::handleMidiMessageAudioThread(const juce::MidiMessage& msg,
                                                      const SampleSnapshot* snapshot,
                                                      int playMode,
                                                      int loopMode,
                                                      int rootNote,
                                                      int loopStartParameter,
                                                      int loopEndParameter,
                                                      int sliceLimit,
                                                      float releaseCoeff) noexcept
{
    if (msg.isNoteOn()) {
        startVoiceAudioThread(msg.getNoteNumber(),
                              msg.getFloatVelocity(),
                              snapshot,
                              playMode,
                              loopMode,
                              rootNote,
                              loopStartParameter,
                              loopEndParameter,
                              sliceLimit,
                              releaseCoeff);
    } else if (msg.isNoteOff()) {
        stopNoteAudioThread(msg.getNoteNumber());
    } else if (msg.isPitchWheel() || msg.isAftertouch() || msg.isChannelPressure()) {
        // The Quick Sampler is intentionally free of modulation; pitch is the
        // note and tune only, so these messages are ignored.
    } else if (msg.isController()) {
        const int controller = msg.getControllerNumber();
        const int value = msg.getControllerValue();

        if (controller == 64) {
            const bool down = value >= 64;

            if (sustainPedalDown && !down) {
                for (auto& voice : voices) {
                    if (voice.active && voice.sustainedByPedal) {
                        voice.sustainedByPedal = false;
                        voice.releasing = true;
                        voice.releaseCoeff = releaseCoeff;
                    }
                }
            }

            sustainPedalDown = down;
        } else if (controller == kChokeController && value == 127) {
            // Kantus choke (dsp-spec 4): the sibling pad's choke fades this pad's sounding voices out over 5 ms.
            fadeOutAllVoicesAudioThread();
        } else if (controller == 120) {
            chokeAllVoicesAudioThread();
        } else if (controller == 123) {
            releaseAllVoicesAudioThread(false, releaseCoeff);
        }
    } else if (msg.isAllNotesOff()) {
        releaseAllVoicesAudioThread(false, releaseCoeff);
    } else if (msg.isAllSoundOff()) {
        chokeAllVoicesAudioThread();
    }
}

void QuickSamplerPlugin::renderVoiceSample(Voice& voice,
                                           const SampleBuffer& buffer,
                                           double sampleRateRatio,
                                           float tuneRatio,
                                           float gainLinear,
                                           float* outL,
                                           float* outR) noexcept
{
    if (voice.releasing) {
        voice.envLevel *= voice.releaseCoeff;
        if (voice.envLevel <= 1.0e-5f) {
            voice.envLevel = 0.0f;
            deactivateVoice(voice);
            return;
        }
    }

    const double position = voice.samplePos;
    if (position < 0.0 || position >= static_cast<double>(voice.playEnd)) {
        deactivateVoice(voice);
        return;
    }

    const int i0 = static_cast<int>(position);
    int i1 = juce::jmin(i0 + 1, voice.playEnd - 1);
    const float fraction = static_cast<float>(position - static_cast<double>(i0));

    // A forward loop's tail sample interpolates into the loop start, not past the loop end.
    if (voice.looping && ! voice.pingPong && i0 + 1 >= voice.loopEnd)
        i1 = voice.loopStart;

    const int numChannels = buffer.audio.getNumChannels();
    const float* left = buffer.audio.getReadPointer(0);
    const float* right = numChannels > 1 ? buffer.audio.getReadPointer(1) : left;

    const int before = juce::jmax(i0 - 1, 0);
    const int after = juce::jmin(i1 + 1, voice.playEnd - 1);
    const float leftSample = dsp::readBetween(left[before], left[i0], left[i1], left[after], fraction);
    const float rightSample = dsp::readBetween(right[before], right[i0], right[i1], right[after], fraction);

    float fade = 1.0f;
    const double fadeLength = static_cast<double>(currentFadeSamples);

    if (fadeLength > 0.0) {
        if (voice.fadeProgress < fadeLength)
            fade = static_cast<float>(voice.fadeProgress / fadeLength);

        if (!voice.looping) {
            const double remaining = static_cast<double>(voice.playEnd) - position;
            if (remaining < fadeLength)
                fade = juce::jmin(fade, static_cast<float>(remaining / fadeLength));
        }
    }

    fade = juce::jlimit(0.0f, 1.0f, fade);

    const float amplitude = voice.envLevel * voice.velocity * gainLinear * fade * chokeFadeCurve(voice.fadeGain);
    if (std::isfinite(amplitude)) {
        *outL += leftSample * amplitude;
        *outR += rightSample * amplitude;
    }

    const double increment = juce::jlimit(0.0005,
                                          64.0,
                                          voice.pitchRatio
                                              * sampleRateRatio
                                              * static_cast<double>(tuneRatio));
    double next = position + increment;

    if (voice.looping) {
        const double span = static_cast<double>(voice.loopEnd - voice.loopStart);

        if (span > 1.0) {
            if (voice.pingPong) {
                if (voice.loopBackward)
                    next = position - increment;

                const double low = static_cast<double>(voice.loopStart);
                const double high = static_cast<double>(voice.loopEnd);

                for (int guard = 0; guard < 32; ++guard) {
                    if (! voice.loopBackward && next >= high) {
                        next = 2.0 * high - next;
                        voice.loopBackward = true;
                    } else if (voice.loopBackward && next <= low) {
                        next = 2.0 * low - next;
                        voice.loopBackward = false;
                    } else {
                        break;
                    }
                }

                next = juce::jmin(next, high - 0.001);
                if (voice.loopBackward)
                    next = juce::jmax(low, next);
            } else if (next >= static_cast<double>(voice.loopEnd)) {
                next = static_cast<double>(voice.loopStart)
                       + std::fmod(next - static_cast<double>(voice.loopStart), span);
            }
        }
    }

    voice.samplePos = next;
    voice.fadeProgress += increment;

    if (voice.fading) {
        voice.fadeGain -= voice.fadeStep;
        if (voice.fadeGain <= 0.0f)
            deactivateVoice(voice);
    }
}

void QuickSamplerPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    juce::ScopedNoDenormals noDenormals;

    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0)
        return;

    const int bufferTotal = fc.destBuffer->getNumSamples();
    const int startSample = juce::jlimit(0, bufferTotal, fc.bufferStartSample);
    const int numSamples = juce::jlimit(0, bufferTotal - startSample, fc.bufferNumSamples);
    if (numSamples <= 0)
        return;

    const int numChannels = fc.destBuffer->getNumChannels();
    for (int channel = 0; channel < numChannels; ++channel)
        fc.destBuffer->clear(channel, startSample, numSamples);

    if (!isEnabled() || numChannels <= 0)
        return;

    ScopedAudioFlight flightGuard(audioInFlight);

    if (panicRequested.exchange(false, std::memory_order_acq_rel))
        resetVoicesAudioThread();

    const SampleSnapshot* snapshot = activeSnapshot.load(std::memory_order_seq_cst);
    if (snapshot == nullptr || snapshot->buffer == nullptr)
        return;

    if (snapshot->revision != lastAudioRevision) {
        resetVoicesAudioThread();
        lastAudioRevision = snapshot->revision;
    }

    const int numFrames = snapshot->buffer->audio.getNumSamples();
    if (numFrames < 2)
        return;

    const int totalMessages = fc.bufferForMidiMessages != nullptr ? fc.bufferForMidiMessages->size() : 0;
    const bool allNotesOff = fc.bufferForMidiMessages != nullptr && fc.bufferForMidiMessages->isAllNotesOff;
    if (totalMessages == 0 && ! allNotesOff
        && liveVoiceCount.load(std::memory_order_acquire) == 0)
        return;

    const int playMode = juce::jlimit(0, 2, playModeAtomic.load(std::memory_order_acquire));
    const int loopMode = juce::jlimit(0, 2, juce::roundToInt(loopModeParam->getCurrentValue()));
    const int rootNote = juce::jlimit(0, 127, juce::roundToInt(rootNoteParam->getCurrentValue()));
    const int loopStartParameter = juce::jlimit(0,
                                                juce::jmax(0, numFrames - 2),
                                                juce::roundToInt(loopStartParam->getCurrentValue()));
    const int loopEndParameter = juce::jlimit(0,
                                              numFrames,
                                              juce::roundToInt(loopEndParam->getCurrentValue()));
    const int sliceLimit = juce::jlimit(1,
                                        juce::jlimit(1, kMaxSlices, snapshot->sliceCount),
                                        juce::roundToInt(sliceCountParam->getCurrentValue()));
    const double tuneCents = static_cast<double>(juce::jlimit(-100.0f, 100.0f, tuneParam->getCurrentValue()));
    const double tuneRatio = std::pow(2.0, tuneCents / 1200.0);
    const double sampleRateRatio = snapshot->buffer->sampleRate / juce::jmax(8000.0, currentSampleRate);
    const float gainLinear = juce::Decibels::decibelsToGain(
        juce::jlimit(-60.0f, 12.0f, gainParam->getCurrentValue()));
    const float releaseCoeff = releaseCoefficient(
        static_cast<double>(juce::jlimit(5.0f, 500.0f, releaseParam->getCurrentValue())),
        currentSampleRate);

    // Loop points are block parameters, so dragging them updates ringing voices.
    for (auto& voice : voices) {
        if (!voice.active || !voice.looping)
            continue;

        const int loopStart = juce::jlimit(voice.playStart, voice.playEnd - 2, loopStartParameter);
        const int loopEnd = juce::jlimit(loopStart + 2, voice.playEnd, loopEndParameter);

        if (loopEnd - loopStart >= 4) {
            voice.loopStart = loopStart;
            voice.loopEnd = loopEnd;
        }
    }

    if (fc.bufferForMidiMessages != nullptr) {
        if (fc.bufferForMidiMessages->isAllNotesOff)
            releaseAllVoicesAudioThread(false, releaseCoeff);
    }

    float* outL = fc.destBuffer->getWritePointer(0, startSample);
    float* outR = numChannels > 1 ? fc.destBuffer->getWritePointer(1, startSample) : nullptr;

    const int bufNumChannels = snapshot->buffer->audio.getNumChannels();
    const float* const bufLeft = snapshot->buffer->audio.getReadPointer(0);
    const float* const bufRight = bufNumChannels > 1 ? snapshot->buffer->audio.getReadPointer(1) : bufLeft;
    const double fadeLength = static_cast<double>(currentFadeSamples);
    const double invFadeLength = fadeLength > 0.0 ? (1.0 / fadeLength) : 0.0;
    const double tuneRatioD = static_cast<double>(static_cast<float>(tuneRatio));
    int nextMessageIndex = 0;
    int cursor = 0;

    const auto renderRange = [&](int rangeStart, int rangeEnd) {
        if (rangeEnd <= rangeStart)
            return;

        std::array<int, kMaxVoices + kFadeVoices> activeIndices {};
        int activeCount = 0;
        for (int vi = 0; vi < static_cast<int>(voices.size()); ++vi) {
            if (voices[static_cast<std::size_t>(vi)].active)
                activeIndices[static_cast<std::size_t>(activeCount++)] = vi;
        }

        if (activeCount == 0)
            return;

        for (int idx = 0; idx < activeCount; ++idx) {
            auto& voice = voices[static_cast<std::size_t>(activeIndices[static_cast<std::size_t>(idx)])];
            const float voiceGain = voice.velocity * gainLinear;
            const double increment = juce::jlimit(0.0005, 64.0, voice.pitchRatio * sampleRateRatio * tuneRatioD);
            const double loopStartD = static_cast<double>(voice.loopStart);
            const double loopEndD = static_cast<double>(voice.loopEnd);
            const double loopSpan = loopEndD - loopStartD;
            const double playEndD = static_cast<double>(voice.playEnd);
            const int playEndLast = voice.playEnd - 1;

            for (int sample = rangeStart; sample < rangeEnd; ++sample) {
                if (voice.releasing) {
                    voice.envLevel *= voice.releaseCoeff;
                    if (voice.envLevel <= 1.0e-5f) {
                        voice.envLevel = 0.0f;
                        deactivateVoice(voice);
                        break;
                    }
                }

                const double position = voice.samplePos;
                if (position < 0.0 || position >= playEndD) {
                    deactivateVoice(voice);
                    break;
                }

                const int i0 = static_cast<int>(position);
                int i1 = juce::jmin(i0 + 1, playEndLast);
                const float fraction = static_cast<float>(position - static_cast<double>(i0));

                if (voice.looping && ! voice.pingPong && i0 + 1 >= voice.loopEnd)
                    i1 = voice.loopStart;

                const int before = juce::jmax(i0 - 1, 0);
                const int after = juce::jmin(i1 + 1, playEndLast);
                const float leftSample = dsp::readBetween(bufLeft[before], bufLeft[i0], bufLeft[i1], bufLeft[after], fraction);
                const float rightSample = dsp::readBetween(bufRight[before], bufRight[i0], bufRight[i1], bufRight[after], fraction);

                float fade = 1.0f;
                if (fadeLength > 0.0) {
                    if (voice.fadeProgress < fadeLength)
                        fade = static_cast<float>(voice.fadeProgress * invFadeLength);

                    if (! voice.looping) {
                        const double remaining = playEndD - position;
                        if (remaining < fadeLength)
                            fade = juce::jmin(fade, static_cast<float>(remaining * invFadeLength));
                    }
                    fade = juce::jlimit(0.0f, 1.0f, fade);
                }

                const float chokeGain = voice.fading ? chokeFadeCurve(voice.fadeGain) : 1.0f;
                const float amplitude = voice.envLevel * voiceGain * fade * chokeGain;
                if (std::isfinite(amplitude)) {
                    if (outR != nullptr) {
                        outL[sample] += leftSample * amplitude;
                        outR[sample] += rightSample * amplitude;
                    } else {
                        outL[sample] += 0.5f * (leftSample + rightSample) * amplitude;
                    }
                }

                double next = position + increment;
                if (voice.looping && loopSpan > 1.0) {
                    if (voice.pingPong) {
                        if (voice.loopBackward)
                            next = position - increment;

                        for (int guard = 0; guard < 32; ++guard) {
                            if (! voice.loopBackward && next >= loopEndD) {
                                next = 2.0 * loopEndD - next;
                                voice.loopBackward = true;
                            } else if (voice.loopBackward && next <= loopStartD) {
                                next = 2.0 * loopStartD - next;
                                voice.loopBackward = false;
                            } else {
                                break;
                            }
                        }

                        next = juce::jmin(next, loopEndD - 0.001);
                        if (voice.loopBackward)
                            next = juce::jmax(loopStartD, next);
                    } else if (next >= loopEndD) {
                        next = loopStartD + std::fmod(next - loopStartD, loopSpan);
                    }
                }

                voice.samplePos = next;
                voice.fadeProgress += increment;

                if (voice.fading) {
                    voice.fadeGain -= voice.fadeStep;
                    if (voice.fadeGain <= 0.0f) {
                        deactivateVoice(voice);
                        break;
                    }
                }
            }
        }

        for (int sample = rangeStart; sample < rangeEnd; ++sample) {
            if (! std::isfinite(outL[sample]))
                outL[sample] = 0.0f;
            if (outR != nullptr && ! std::isfinite(outR[sample]))
                outR[sample] = 0.0f;
        }
    };

    while (cursor < numSamples) {
        if (nextMessageIndex >= totalMessages) {
            renderRange(cursor, numSamples);
            cursor = numSamples;
            break;
        }

        int eventCount = 0;
        while (nextMessageIndex < totalMessages && eventCount < kMaxEventsPerBlock) {
            const auto& message = (*fc.bufferForMidiMessages)[nextMessageIndex];
            const int offset = juce::jlimit(0,
                                            numSamples - 1,
                                            juce::roundToInt(message.getTimeStamp() * currentSampleRate));

            timedEventQueue[static_cast<std::size_t>(eventCount++)] = { offset, nextMessageIndex };
            ++nextMessageIndex;
        }

        // Stable insertion sort on the preallocated queue (zero heap allocation).
        for (int i = 1; i < eventCount; ++i) {
            const auto key = timedEventQueue[static_cast<std::size_t>(i)];
            int j = i - 1;
            while (j >= 0 && timedEventQueue[static_cast<std::size_t>(j)].sampleOffset > key.sampleOffset) {
                timedEventQueue[static_cast<std::size_t>(j + 1)] = timedEventQueue[static_cast<std::size_t>(j)];
                --j;
            }
            timedEventQueue[static_cast<std::size_t>(j + 1)] = key;
        }

        int nextEvent = 0;
        while (nextEvent < eventCount) {
            while (nextEvent < eventCount
                   && timedEventQueue[static_cast<std::size_t>(nextEvent)].sampleOffset <= cursor) {
                const int messageIndex = timedEventQueue[static_cast<std::size_t>(nextEvent)].messageIndex;
                handleMidiMessageAudioThread((*fc.bufferForMidiMessages)[messageIndex],
                                             snapshot,
                                             playMode,
                                             loopMode,
                                             rootNote,
                                             loopStartParameter,
                                             loopEndParameter,
                                             sliceLimit,
                                             releaseCoeff);
                ++nextEvent;
            }

            if (nextEvent >= eventCount)
                break;

            const int segmentEnd = juce::jlimit(cursor,
                                                numSamples,
                                                timedEventQueue[static_cast<std::size_t>(nextEvent)].sampleOffset);
            renderRange(cursor, segmentEnd);
            cursor = segmentEnd;
        }
    }
}

} // namespace kantus
