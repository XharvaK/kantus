#include "engine/LeadInPlayback.h"

#include "dsp/TrimProcessor.h"
#include "engine/PatchLibrary.h"
#include "engine/ProjectController.h"
#include "engine/WavFiles.h"

#include <tracktion_graph/tracktion_graph.h>
#include <tracktion_engine/playback/graph/tracktion_TracktionEngineNode.h>
#include <tracktion_engine/playback/graph/tracktion_EditNodeBuilder.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <utility>

namespace kantus {

namespace {

//==============================================================================
// The sounds. They are the user's own sampled snare drum and cymbal when the orchestral percussion is
// installed, and made here when it isn't. All of this runs on the message thread, while a graph is built.

struct Sound {
    LeadInSound audio;
    float peak = 1.0f;     ///< the loudest sample
    int loudestAt = 0;     ///< where the sound is at its loudest, by its power over 50 ms
};

constexpr float kLoudestStrokeDb = -10.0f;
constexpr float kSoftestStrokeDb = -30.0f;
constexpr float kSwellPeakDb = -9.0f;
constexpr double kSwellRingSeconds = 4.0;

Sound describeSound(juce::AudioBuffer<float> audio, double rate)
{
    Sound sound;
    const int samples = audio.getNumSamples();
    sound.peak = std::max(1.0e-4f, audio.getMagnitude(0, samples));

    const int window = std::max(1, juce::roundToInt(0.05 * rate));
    double power = 0.0, loudest = 0.0;
    const auto energyAt = [&audio](int at) {
        double sum = 0.0;
        for (int ch = 0; ch < audio.getNumChannels(); ++ch) {
            const double value = audio.getSample(ch, at);
            sum += value * value;
        }
        return sum;
    };
    for (int i = 0; i < samples; ++i) {
        power += energyAt(i) - (i >= window ? energyAt(i - window) : 0.0);
        if (power > loudest) {
            loudest = power;
            sound.loudestAt = std::max(0, i - window / 2);
        }
    }
    sound.audio = std::make_shared<const juce::AudioBuffer<float>>(std::move(audio));
    return sound;
}

/** The whole sound at another rate, by a windowed sinc. Between two of the usual rates the places it has to be
    read at repeat, so every one gets its filter once: ten seconds of cymbal take a few hundredths of a second,
    on the message thread. */
juce::AudioBuffer<float> atRate(const juce::AudioBuffer<float>& source, double sourceRate, double rate)
{
    if (std::abs(sourceRate - rate) < 0.5)
        return source;

    const auto up = static_cast<std::int64_t>(std::llround(rate)), down = static_cast<std::int64_t>(std::llround(sourceRate));
    const auto common = std::gcd(up, down);
    const int phases = static_cast<int>(std::min<std::int64_t>(up / common, 2048));
    constexpr int kTaps = 48; // even: half of them on each side of the place
    const double cutoff = 0.92 * std::min(1.0, rate / sourceRate); // of half the source's rate

    std::vector<float> filters(static_cast<std::size_t>(phases * kTaps));
    for (int phase = 0; phase < phases; ++phase) {
        double sum = 0.0;
        std::array<double, kTaps> taps {};
        for (int tap = 0; tap < kTaps; ++tap) {
            const double x = tap - (kTaps / 2 - 1) - static_cast<double>(phase) / phases;
            const double window = 0.35875 + 0.48829 * std::cos(juce::MathConstants<double>::twoPi * x / kTaps)
                                  + 0.14128 * std::cos(2.0 * juce::MathConstants<double>::twoPi * x / kTaps)
                                  + 0.01168 * std::cos(3.0 * juce::MathConstants<double>::twoPi * x / kTaps); // Blackman-Harris
            const double angle = juce::MathConstants<double>::pi * cutoff * x;
            taps[static_cast<std::size_t>(tap)] = window * (std::abs(angle) < 1.0e-9 ? 1.0 : std::sin(angle) / angle);
            sum += taps[static_cast<std::size_t>(tap)];
        }
        for (int tap = 0; tap < kTaps; ++tap)
            filters[static_cast<std::size_t>(phase * kTaps + tap)] = static_cast<float>(taps[static_cast<std::size_t>(tap)] / sum);
    }

    const int length = source.getNumSamples();
    juce::AudioBuffer<float> result(source.getNumChannels(), static_cast<int>(length * rate / sourceRate));
    std::vector<float> padded(static_cast<std::size_t>(length + 2 * kTaps));
    for (int ch = 0; ch < source.getNumChannels(); ++ch) {
        std::fill(padded.begin(), padded.end(), 0.0f);
        juce::FloatVectorOperations::copy(padded.data() + kTaps, source.getReadPointer(ch), length);
        auto* out = result.getWritePointer(ch);
        for (int i = 0; i < result.getNumSamples(); ++i) {
            const auto place = static_cast<std::int64_t>(i) * down;
            const auto whole = std::min<std::int64_t>(place / up, length - 1);
            const auto phase = std::min<std::int64_t>((place % up) * phases / up, phases - 1);
            const auto* in = padded.data() + kTaps + whole - (kTaps / 2 - 1);
            const auto* filter = filters.data() + phase * kTaps;
            std::array<float, 4> sums {};
            for (int tap = 0; tap < kTaps; tap += 4)
                for (std::size_t lane = 0; lane < 4; ++lane)
                    sums[lane] += in[static_cast<std::size_t>(tap) + lane] * filter[static_cast<std::size_t>(tap) + lane];
            out[i] = sums[0] + sums[1] + sums[2] + sums[3];
        }
    }
    return result;
}

void fadeEnd(juce::AudioBuffer<float>& audio, int length, int fade)
{
    length = std::min(length, audio.getNumSamples());
    fade = std::min(fade, length);
    audio.setSize(audio.getNumChannels(), length, true);
    audio.applyGainRamp(length - fade, fade, 1.0f, 0.0f);
}

/** A snare drum for a computer without one: a burst of noise over the two tones of the drum's head. */
juce::AudioBuffer<float> makeSnare(double rate, int hand)
{
    juce::AudioBuffer<float> audio(2, juce::roundToInt(0.4 * rate));
    juce::Random random(4711 + hand);
    std::array<double, 2> low {};
    const double keep = std::exp(-juce::MathConstants<double>::twoPi * 900.0 / rate);

    for (int i = 0; i < audio.getNumSamples(); ++i) {
        const double t = i / rate;
        const double attack = std::min(1.0, t / 0.001);
        const double head = 0.35 * std::exp(-t / 0.05) * (std::sin(juce::MathConstants<double>::twoPi * 187.0 * t)
                                                           + 0.7 * std::sin(juce::MathConstants<double>::twoPi * 331.0 * t));
        const double middle = random.nextDouble() * 2.0 - 1.0;
        for (int ch = 0; ch < 2; ++ch) {
            const double noise = 0.8 * middle + 0.4 * (random.nextDouble() * 2.0 - 1.0);
            auto& lowPart = low[static_cast<std::size_t>(ch)];
            lowPart = keep * lowPart + (1.0 - keep) * noise;
            audio.setSample(ch, i, static_cast<float>(attack * (head + 0.6 * std::exp(-t / 0.08) * (noise - lowPart))));
        }
    }
    return audio;
}

/** A cymbal swell for a computer without one: noise that gets louder and brighter, then rings out. */
juce::AudioBuffer<float> makeSwell(double rate, double seconds)
{
    juce::AudioBuffer<float> audio(2, juce::roundToInt((seconds + 2.5) * rate));
    juce::Random random(1861);
    std::array<double, 2> s1 {}, s2 {};
    constexpr double k = 1.1;

    for (int i = 0; i < audio.getNumSamples(); ++i) {
        const double t = i / rate;
        const double grown = std::min(1.0, t / seconds);
        const double level = t < seconds ? std::pow(10.0, -2.4 * (1.0 - grown)) : std::exp(-(t - seconds) / 0.55);
        const double cutoff = std::min(0.4 * rate, 1500.0 * std::pow(5.0, grown));
        const double g = std::tan(juce::MathConstants<double>::pi * cutoff / rate);
        const double a1 = 1.0 / (1.0 + g * (g + k)), a2 = g * a1, a3 = g * a2;
        for (std::size_t ch = 0; ch < 2; ++ch) {
            const double noise = random.nextDouble() * 2.0 - 1.0;
            const double v3 = noise - s2[ch];
            const double v1 = a1 * s1[ch] + a2 * v3;
            const double v2 = s2[ch] + a2 * s1[ch] + a3 * v3;
            s1[ch] = 2.0 * v1 - s1[ch];
            s2[ch] = 2.0 * v2 - s2[ch];
            audio.setSample(static_cast<int>(ch), i, static_cast<float>(0.5 * level * (noise - k * v1 - v2 + 0.8 * v1)));
        }
    }
    fadeEnd(audio, audio.getNumSamples(), juce::roundToInt(0.5 * rate));
    return audio;
}

class SoundShelf final {
public:
    /** Where the user's sounds are now. Asks the disk, so once for all the strokes of a song. */
    void lookUpFolder() { folder = PatchLibrary::contentRoot().getChildFile("SFZ/Orchestral/VSCO2/Percussion"); }

    /** 0 the softest of the sampled strokes, 3 the loudest; the hands take turns. */
    const Sound& stroke(int layer, int hand, double rate)
    {
        static const std::array<const char*, 4> layers { "v3", "v5", "v7", "v9" };
        const auto name = "Snare2-HitSN_" + juce::String(layers[static_cast<std::size_t>(juce::jlimit(0, 3, layer))])
                          + "_rr" + juce::String(hand % 2 + 1) + "_Sum.wav";
        return find(name, rate, [&] { return makeSnare(rate, hand % 2); });
    }

    /** The shortest recorded swell that takes at least about as long to grow, or else the longest. */
    const Sound& swell(double seconds, double rate)
    {
        juce::String best;
        for (const auto* name : { "susCymb1-cresc-Short_v1.wav", "susCymb1-cresc-Median_v1.wav", "susCymb1-cresc-Long_v1.wav" }) {
            const double grows = secondsToGrow(folder.getChildFile(name));
            if (grows > 0.0)
                best = name;
            if (grows >= 0.85 * seconds)
                break;
        }
        if (best.isNotEmpty())
            if (const auto& sound = find(best, rate, [] { return juce::AudioBuffer<float>(); }, true); sound.audio != nullptr)
                return sound;
        const double rounded = std::max(0.25, std::round(seconds * 4.0) / 4.0);
        return find("made swell " + juce::String(rounded, 2), rate, [&] { return makeSwell(rate, rounded); });
    }

private:
    /** How long a recorded swell takes to its loudest, or 0 without the file. */
    double secondsToGrow(const juce::File& file)
    {
        if (const auto known = growing.find(file.getFullPathName()); known != growing.end())
            return known->second;
        juce::AudioBuffer<float> audio;
        double rate = 0.0;
        double seconds = 0.0;
        if (file.existsAsFile() && readWav(file, audio, rate) && rate >= 8000.0)
            seconds = describeSound(std::move(audio), rate).loudestAt / rate;
        return growing[file.getFullPathName()] = seconds;
    }

    template <typename Make>
    const Sound& find(const juce::String& name, double rate, Make&& make, bool ringsOut = false)
    {
        JUCE_ASSERT_MESSAGE_THREAD
        const auto file = folder.getChildFile(name);
        const auto key = file.getFullPathName() + "@" + juce::String(rate, 1);
        if (const auto known = shelf.find(key); known != shelf.end())
            return known->second;

        juce::AudioBuffer<float> audio, recorded;
        if (double recordedAt = 0.0; file.existsAsFile() && readWav(file, recorded, recordedAt) && recordedAt >= 8000.0)
            audio = atRate(recorded, recordedAt, rate);
        if (audio.getNumSamples() == 0)
            audio = make();
        if (audio.getNumSamples() == 0)
            return shelf[key];

        auto sound = describeSound(std::move(audio), rate);
        if (ringsOut && sound.audio->getNumSamples() > sound.loudestAt + juce::roundToInt(kSwellRingSeconds * rate)) {
            auto shorter = *sound.audio;
            fadeEnd(shorter, sound.loudestAt + juce::roundToInt(kSwellRingSeconds * rate), juce::roundToInt(1.5 * rate));
            sound.audio = std::make_shared<const juce::AudioBuffer<float>>(std::move(shorter));
        }
        return shelf[key] = std::move(sound);
    }

    juce::File folder;
    std::map<juce::String, Sound> shelf;
    std::map<juce::String, double> growing;
};

SoundShelf& sounds()
{
    static SoundShelf shelf;
    return shelf;
}

//==============================================================================
/** Turns the blocks a stage gets into places in the song.

    An effect in front of the stage may be late by its latency. After a jump, or when the cycle comes round,
    what arrives for that long still belongs to where the song was before. */
class SongPlace final {
public:
    struct Piece {
        int offset = 0, count = 0;
        std::int64_t position = 0;
    };

    void forget() noexcept { known = false; }

    std::array<Piece, 2> split(std::int64_t blockStart, int numSamples, int latency) noexcept
    {
        if (known && blockStart != expected) {
            lateLeft = latency;
            latePosition = expected - latency;
        } else if (! known) {
            lateLeft = 0;
        }
        known = true;
        expected = blockStart + numSamples;

        const int late = static_cast<int>(std::min<std::int64_t>(lateLeft, numSamples));
        std::array<Piece, 2> pieces { Piece { 0, late, latePosition },
                                      Piece { late, numSamples - late, blockStart - latency + late } };
        lateLeft -= late;
        latePosition += late;
        return pieces;
    }

private:
    bool known = false;
    std::int64_t expected = 0, latePosition = 0;
    std::int64_t lateLeft = 0;
};

using Node = te::graph::Node;

/** What the stage of a track and that of the song have in common. */
class LeadInNode : public Node, public te::TracktionEngineNode {
public:
    LeadInNode(std::unique_ptr<Node> inputNode, te::ProcessState& processState, std::size_t idToUse)
        : te::TracktionEngineNode(processState), input(std::move(inputNode)), id(idToUse)
    {
        setOptimisations({ te::graph::ClearBuffers::no, te::graph::AllocateAudioBuffer::yes });
    }

    te::graph::NodeProperties getNodeProperties() override
    {
        auto properties = input->getNodeProperties();
        properties.nodeID = id;
        return properties;
    }

    std::vector<Node*> getDirectInputNodes() override { return { input.get() }; }
    bool isReadyToProcess() override { return input->hasProcessed(); }

    void prepareToPlay(const te::graph::PlaybackInitialisationInfo&) override
    {
        latency = std::max(0, input->getNodeProperties().latencyNumSamples);
        if (input->numOutputNodes > 1 || ! input->canShareOutputBuffer())
            setOptimisations({ te::graph::ClearBuffers::no, te::graph::AllocateAudioBuffer::yes,
                               te::graph::ShareOutputBuffer::no });
    }

protected:
    static constexpr int kMaxChannels = 32;

    /** The block's channels, copied from the input and ready to be changed. */
    int openOutput(ProcessContext& context, std::array<float*, kMaxChannels>& channels)
    {
        te::graph::copyIfNotAliased(context.buffers.audio, input->getProcessedOutput().audio);
        const int count = std::min(kMaxChannels, static_cast<int>(context.buffers.audio.getNumChannels()));
        for (int ch = 0; ch < count; ++ch)
            channels[static_cast<std::size_t>(ch)] = context.buffers.audio.getIterator(static_cast<choc::buffer::ChannelCount>(ch)).sample;
        return count;
    }

    bool isSongMoving() { return getPlayHead().isPlaying() && ! getPlayHead().isUserDragging(); }

    std::unique_ptr<Node> input;
    const std::size_t id;
    int latency = 0;
    std::shared_ptr<SongPlace> place = std::make_shared<SongPlace>();
};

class TrackStageNode final : public LeadInNode {
public:
    TrackStageNode(std::unique_ptr<Node> inputNode, te::ProcessState& state, std::size_t idToUse, std::vector<LeadInTimes> toPlay)
        : LeadInNode(std::move(inputNode), state, idToUse), times(std::move(toPlay))
    {
    }

    void prepareToPlay(const te::graph::PlaybackInitialisationInfo& info) override
    {
        LeadInNode::prepareToPlay(info);
        const int channels = std::min(kMaxChannels, getNodeProperties().numberOfChannels);

        // An edit while the song plays builds a new graph; the sound goes on where the old one was.
        if (auto* old = te::graph::findNodeWithIDIfNonZero<TrackStageNode>(info.nodeGraphToReplace, id);
            old != nullptr && old->stage != nullptr && old->stage->isSameAs(info.sampleRate, channels, times)) {
            stage = old->stage;
            place = old->place;
            return;
        }
        stage = std::make_shared<LeadInStage>();
        stage->prepare(info.sampleRate, channels, times);
    }

    void process(ProcessContext& context) override
    {
        auto source = input->getProcessedOutput();
        context.buffers.midi.copyFrom(source.midi);

        const int samples = static_cast<int>(context.numSamples);
        if (! isSongMoving() || samples <= 0) {
            place->forget();
            setAudioOutput(input.get(), source.audio);
            return;
        }

        const auto pieces = place->split(getTimelineSampleRange().getStart(), samples, latency);
        const bool changes = std::any_of(pieces.begin(), pieces.end(), [this](const auto& piece) {
            return piece.count > 0 && stage->touches(piece.position, piece.count);
        });

        std::array<float*, kMaxChannels> channels {};
        const int numChannels = changes ? openOutput(context, channels) : 0;
        if (! changes)
            setAudioOutput(input.get(), source.audio);

        for (const auto& piece : pieces) {
            if (piece.count <= 0)
                continue;
            if (! changes || ! stage->touches(piece.position, piece.count)) {
                stage->skip(piece.position, piece.count);
                continue;
            }
            auto from = channels;
            for (int ch = 0; ch < numChannels; ++ch)
                from[static_cast<std::size_t>(ch)] += piece.offset;
            stage->process(from.data(), numChannels, piece.count, piece.position);
        }
    }

private:
    std::vector<LeadInTimes> times;
    std::shared_ptr<LeadInStage> stage;
};

class SongSoundsNode final : public LeadInNode {
public:
    SongSoundsNode(std::unique_ptr<Node> inputNode, te::ProcessState& state, std::size_t idToUse, std::vector<LeadInHit> toPlay)
        : LeadInNode(std::move(inputNode), state, idToUse), hits(std::move(toPlay))
    {
    }

    void prepareToPlay(const te::graph::PlaybackInitialisationInfo& info) override
    {
        LeadInNode::prepareToPlay(info);
        auto* old = te::graph::findNodeWithIDIfNonZero<SongSoundsNode>(info.nodeGraphToReplace, id);
        if (old != nullptr)
            place = old->place;
        // A cymbal that is swelling goes on without a dip when something else in the song changed.
        if (old != nullptr && old->player != nullptr && old->player->isSameAs(info.sampleRate, hits)) {
            player = old->player;
            return;
        }
        player = std::make_shared<LeadInSounds>();
        player->prepare(info.sampleRate, hits);
    }

    void process(ProcessContext& context) override
    {
        auto source = input->getProcessedOutput();
        context.buffers.midi.copyFrom(source.midi);

        const int samples = static_cast<int>(context.numSamples);
        const bool moving = isSongMoving() && samples > 0;
        std::array<float*, kMaxChannels> channels {};

        if (! moving) {
            place->forget();
            player->stop();
            if (player->hasRest() && samples > 0)
                player->addRest(channels.data(), openOutput(context, channels), samples);
            else
                setAudioOutput(input.get(), source.audio);
            return;
        }

        const auto pieces = place->split(getTimelineSampleRange().getStart(), samples, latency);
        const bool changes = std::any_of(pieces.begin(), pieces.end(), [this](const auto& piece) {
            return piece.count > 0 && player->touches(piece.position, piece.count);
        });
        const int numChannels = changes ? openOutput(context, channels) : 0;
        if (! changes)
            setAudioOutput(input.get(), source.audio);

        for (const auto& piece : pieces) {
            auto from = channels;
            for (int ch = 0; ch < numChannels; ++ch)
                from[static_cast<std::size_t>(ch)] += piece.offset;
            if (piece.count > 0)
                player->add(from.data(), numChannels, piece.count, piece.position);
        }
    }

private:
    std::vector<LeadInHit> hits;
    std::shared_ptr<LeadInSounds> player;
};

//==============================================================================
int& rendersThatPlayThem()
{
    static int count = 0; // message thread only, as graphs are built there
    return count;
}

bool playsThem(const te::CreateNodeParams& params)
{
    return params.includePlugins && (! params.forRendering || rendersThatPlayThem() > 0);
}

/** The stage comes behind a track's effects: in front of its first send, or else its trim and fader. */
bool isWhereTheStageGoes(te::AudioTrack& track, const te::Plugin& plugin)
{
    for (const auto* candidate : track.pluginList)
        if (dynamic_cast<const te::AuxSendPlugin*>(candidate) != nullptr || dynamic_cast<const TrimPlugin*>(candidate) != nullptr
            || dynamic_cast<const te::VolumeAndPanPlugin*>(candidate) != nullptr)
            return candidate == &plugin;
    return false;
}

std::unique_ptr<Node> stageBefore(te::Plugin& plugin, std::unique_ptr<Node> node, const te::CreateNodeParams& params)
{
    if (! playsThem(params))
        return node;
    auto* track = dynamic_cast<te::AudioTrack*>(plugin.getOwnerTrack());
    if (track == nullptr || ! isWhereTheStageGoes(*track, plugin) || ProjectController::isAuxBusTrack(*track))
        return node;

    auto times = LeadInPlayback::timesFor(track->edit, track->itemID, params.sampleRate);
    if (times.empty())
        return node;

    auto id = static_cast<std::size_t>(track->itemID.getRawID());
    te::hash_combine(id, std::size_t { 7301846650471ull });
    return std::make_unique<TrackStageNode>(std::move(node), params.processState, id, std::move(times));
}

std::unique_ptr<Node> soundsBeforeMaster(te::Edit& edit, std::unique_ptr<Node> node, const te::CreateNodeParams& params)
{
    if (! playsThem(params))
        return node;
    auto hits = LeadInPlayback::makeHits(edit, params.sampleRate);
    return hits.empty() ? std::move(node)
                        : std::make_unique<SongSoundsNode>(std::move(node), params.processState,
                                                           std::size_t { 5590217744193ull }, std::move(hits));
}

std::int64_t samplesAt(double seconds, double rate) noexcept
{
    return std::llround(seconds * rate);
}

} // namespace

//==============================================================================
void LeadInPlayback::install()
{
    te::EditNodeBuilder::insertStageBeforePlugin = stageBefore;
    te::EditNodeBuilder::insertStageBeforeMaster = soundsBeforeMaster;
}

LeadInPlayback::ScopedInRender::ScopedInRender(bool shouldPlay) : active(shouldPlay)
{
    JUCE_ASSERT_MESSAGE_THREAD
    rendersThatPlayThem() += active ? 1 : 0;
}

LeadInPlayback::ScopedInRender::~ScopedInRender()
{
    rendersThatPlayThem() -= active ? 1 : 0;
}

std::vector<LeadInTimes> LeadInPlayback::timesFor(const te::Edit& edit, te::EditItemID track, double sampleRate)
{
    std::vector<LeadInTimes> times;
    for (const auto& layout : LeadIns::layOut(edit, false)) {
        if (std::find(layout.playsThrough.begin(), layout.playsThrough.end(), track) != layout.playsThrough.end())
            continue;
        const auto place = [sampleRate](double seconds) { return seconds >= 0.0 ? samplesAt(seconds, sampleRate) : -1; };
        LeadInTimes one { samplesAt(layout.target, sampleRate), place(layout.stop), place(layout.sweep), place(layout.tape) };
        if (one.stop >= 0 || one.sweep >= 0 || one.tape >= 0)
            times.push_back(one);
    }
    return times;
}

std::vector<LeadInHit> LeadInPlayback::makeHits(const te::Edit& edit, double sampleRate)
{
    std::vector<LeadInHit> hits;
    if (! (sampleRate >= 8000.0) || ! LeadIns::hasAny(edit))
        return hits;
    sounds().lookUpFolder();

    for (const auto& layout : LeadIns::layOut(edit)) {
        const float level = juce::Decibels::decibelsToGain(static_cast<float>(layout.levelDb));
        const auto choke = layout.stop >= 0.0 ? samplesAt(layout.stop, sampleRate) : -1;

        int hand = 0;
        for (const auto& stroke : layout.roll) {
            const int layer = stroke.strength < 0.35 ? 0 : stroke.strength < 0.65 ? 1 : stroke.strength < 0.9 ? 2 : 3;
            const auto& sound = sounds().stroke(layer, hand, sampleRate);
            const double peakDb = juce::jmap(stroke.strength, static_cast<double>(kSoftestStrokeDb), static_cast<double>(kLoudestStrokeDb))
                                  - (hand % 2 == 1 ? 1.0 : 0.0);
            const auto start = samplesAt(stroke.seconds, sampleRate);
            hits.push_back({ start, level * juce::Decibels::decibelsToGain(static_cast<float>(peakDb)) / sound.peak, start, start,
                             choke, sound.audio });
            ++hand;
        }

        if (layout.swell >= 0.0) {
            const double length = layout.end() - layout.swell;
            const auto& sound = sounds().swell(length, sampleRate);
            const auto from = samplesAt(layout.swell, sampleRate);
            const auto start = samplesAt(layout.end(), sampleRate) - sound.loudestAt;
            const auto fadeTo = from + samplesAt(0.3 * length, sampleRate);
            hits.push_back({ start, level * juce::Decibels::decibelsToGain(kSwellPeakDb) / sound.peak,
                             start < from ? from : start, start < from ? fadeTo : start, choke, sound.audio });
        }
    }
    return hits;
}

bool LeadInPlayback::hasSounds(const te::Edit& edit)
{
    const auto layouts = LeadIns::layOut(edit);
    return std::any_of(layouts.begin(), layouts.end(),
                       [](const auto& layout) { return ! layout.roll.empty() || layout.swell >= 0.0; });
}

bool LeadInPlayback::writeSounds(const te::Edit& edit, te::TimeRange range, double sampleRate, const juce::File& file)
{
    const auto from = samplesAt(range.getStart().inSeconds(), sampleRate);
    const auto length = samplesAt(range.getEnd().inSeconds(), sampleRate) - from;
    if (length <= 0 || length > std::numeric_limits<int>::max() / 2)
        return false;

    juce::AudioBuffer<float> audio(2, static_cast<int>(length));
    audio.clear();
    LeadInSounds player;
    player.prepare(sampleRate, makeHits(edit, sampleRate));
    player.add(audio.getArrayOfWritePointers(), 2, audio.getNumSamples(), from);
    return writeFloatWav(file, audio, sampleRate);
}

} // namespace kantus
