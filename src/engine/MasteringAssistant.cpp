#include "engine/MasteringAssistant.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "engine/AudioAnalysis.h"
#include "dsp/MasteringChain.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <thread>

namespace kantus {
namespace {

// Songs mastered before 2026-12-22 also moved the master fader and kept the amount here.
const juce::Identifier kOldGainProperty("kantusMasteringGainDb");

constexpr double kSampleRate = 48000.0;
constexpr int kBlockSize = 512;
constexpr float kLowShelfHz = 150.0f;
constexpr float kHighShelfHz = 6000.0f;

/** More than this in the limiter flattens drums, so the loudness stops there. */
constexpr double kMostLimitingDb = 6.0;

struct Song {
    juce::AudioBuffer<float> audio { 2, 0 };
    analysis::LoudnessMetrics metrics;
};

struct Chain {
    te::Plugin::Ptr eq, dynamics, limiter;

    bool isComplete() const { return eq != nullptr && dynamics != nullptr && limiter != nullptr; }
};

/** Plugins belong to the message thread, so that is where they go away. */
void release(Chain& chain)
{
    if (juce::MessageManager::existsAndIsCurrentThread()) {
        chain = {};
        return;
    }
    const auto gone = std::make_shared<juce::WaitableEvent>();
    juce::MessageManager::callAsync([kept = std::make_shared<Chain>(std::move(chain)), gone] {
        *kept = {};
        gone->signal();
    });
    gone->wait(5000);
}

analysis::LoudnessMetrics measure(const juce::AudioBuffer<float>& audio)
{
    analysis::SignalAnalyzer analyzer(kSampleRate, audio.getNumChannels());
    analyzer.processBlock(audio);
    return analyzer.finish();
}

double averageOf(const analysis::LoudnessMetrics& metrics, double lowHz, double highHz)
{
    double sum = 0.0;
    int count = 0;
    for (std::size_t i = 0; i < metrics.spectrumDb.size(); ++i)
        if (analysis::kSpectrumCentresHz[i] >= lowHz && analysis::kSpectrumCentresHz[i] <= highHz) {
            sum += metrics.spectrumDb[i];
            ++count;
        }
    return sum / juce::jmax(1, count);
}

/** How far a shelf moves: nothing while the balance is within the ordinary spread of
    finished songs, then less than half of the rest, never more than 2.5 dB. */
float shelfFor(double differenceDb, double usualDb)
{
    constexpr double kSpreadDb = 4.0;
    constexpr double kNothingThereDb = 30.0; // a solo flute has no bass to turn up
    const double off = differenceDb - usualDb;
    if (std::abs(off) <= kSpreadDb || off < -kNothingThereDb)
        return 0.0f;
    const double excess = off > 0.0 ? off - kSpreadDb : off + kSpreadDb;
    return static_cast<float>(juce::jlimit(-2.5, 2.5, -0.4 * excess));
}

void setUp(ChannelEqPlugin& eq, const MasteringPlan& plan)
{
    eq.resetBands();
    ChannelEqPlugin::Band low;
    low.enabled = std::abs(plan.lowShelfDb) > 0.01f;
    low.type = ChannelEqPlugin::LowShelf;
    low.freqHz = kLowShelfHz;
    low.gainDb = plan.lowShelfDb;
    low.q = 0.707f;
    eq.setBand(0, low);

    ChannelEqPlugin::Band high;
    high.enabled = std::abs(plan.highShelfDb) > 0.01f;
    high.type = ChannelEqPlugin::HighShelf;
    high.freqHz = kHighShelfHz;
    high.gainDb = plan.highShelfDb;
    high.q = 0.707f;
    eq.setBand(7, high);
}

void setUp(ChannelDynamicsPlugin& dynamics, const MasteringPlan& plan)
{
    ChannelDynamicsPlugin::Params params;
    params.gateEnabled = false;
    params.compEnabled = true;
    params.thresholdDb = plan.compressThresholdDb;
    params.ratio = plan.compressRatio;
    params.attackMs = 30.0f; // lets the hits through
    params.releaseMs = 150.0f;
    params.makeupDb = plan.gainDb;
    params.limiterEnabled = false;
    dynamics.setParams(params);
}

void setUp(MasterLimiterPlugin& limiter, const MasteringPlan& plan)
{
    MasterLimiterPlugin::Params params;
    params.ceilingDb = plan.ceilingDb;
    params.lookaheadMs = 3.0f;
    params.releaseMs = 120.0f;
    limiter.setParams(params);
}

void play(te::Plugin& plugin, juce::AudioBuffer<float>& audio, const std::atomic<bool>* cancelFlag)
{
    plugin.initialise({ te::TimePosition(), kSampleRate, kBlockSize });
    te::MidiMessageArray midi;
    const int total = audio.getNumSamples();
    for (int start = 0; start < total; start += kBlockSize) {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
            break;
        const int count = juce::jmin(kBlockSize, total - start);
        const te::TimeRange time(te::TimePosition::fromSamples(start, kSampleRate),
                                 te::TimePosition::fromSamples(start + count, kSampleRate));
        const te::PluginRenderContext context(&audio, start, count, &midi, 0.0, time, true, false, true, false);
        plugin.applyToBuffer(context);
    }
    plugin.deinitialise();
}

/** Tries the plan on the song and moves its gain until the loudness is right. */
void tryOut(const Song& song, const Chain& chain, MasteringPlan& plan, const std::atomic<bool>* cancelFlag)
{
    auto& eq = dynamic_cast<ChannelEqPlugin&>(*chain.eq);
    auto& dynamics = dynamic_cast<ChannelDynamicsPlugin&>(*chain.dynamics);
    auto& limiter = dynamic_cast<MasterLimiterPlugin&>(*chain.limiter);
    const auto cancelled = [cancelFlag] { return cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire); };

    // Tone and compression don't depend on the gain, so they run once.
    juce::AudioBuffer<float> squeezed(song.audio);
    setUp(eq, plan);
    play(eq, squeezed, cancelFlag);
    plan.gainDb = 0.0f;
    setUp(dynamics, plan);
    play(dynamics, squeezed, cancelFlag);
    if (cancelled())
        return;
    const auto before = measure(squeezed);

    const double most = juce::jmin(static_cast<double>(ChannelDynamicsPlugin::Limits::maxMakeupDb),
                                   plan.ceilingDb + kMostLimitingDb - before.truePeakDb);
    const double least = ChannelDynamicsPlugin::Limits::minMakeupDb;
    double gain = juce::jlimit(least, juce::jmax(least, most), plan.targetLufs - before.integratedLufs);

    setUp(limiter, plan);
    juce::AudioBuffer<float> finished;
    for (int pass = 0; pass < 4 && ! cancelled(); ++pass) {
        finished.makeCopyOf(squeezed);
        finished.applyGain(juce::Decibels::decibelsToGain(static_cast<float>(gain)));
        play(limiter, finished, cancelFlag);
        const auto after = measure(finished);
        plan.gainDb = static_cast<float>(gain);
        plan.predictedLufs = after.integratedLufs;
        plan.predictedTruePeak = after.truePeakDb;

        const double missing = plan.targetLufs - after.integratedLufs;
        const double next = juce::jlimit(least, juce::jmax(least, most), gain + missing);
        if (std::abs(missing) < 0.15 || std::abs(next - gain) < 0.05)
            break;
        gain = next;
    }
    plan.heldBack = plan.targetLufs - plan.predictedLufs > 0.5;
}

} // namespace

MasteringPlan MasteringAssistant::buildPlan(te::Edit& edit,
                                            te::TimeRange range,
                                            const juce::String& character,
                                            double targetLufs,
                                            const std::atomic<bool>* cancelFlag)
{
    MasteringPlan plan;
    plan.character = character;
    plan.targetLufs = targetLufs;

    Chain chain;
    float faderDb = 0.0f;
    if (! analysis::runOnMessageThread([&] {
            // They never enter the song, so they mustn't enter its history either: that would be an Undo
            // that does nothing, and nothing left to redo. A new plugin writes only what its state lacks.
            const auto make = [&](const char* type) {
                auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, type, te::IDs::enabled, true, te::IDs::remapOnTempoChange, true);
                state.appendChild(juce::ValueTree(te::IDs::MODIFIERASSIGNMENTS), nullptr);
                return edit.getPluginCache().createNewPlugin(state);
            };
            chain.eq = make(ChannelEqPlugin::xmlTypeName);
            chain.dynamics = make(ChannelDynamicsPlugin::xmlTypeName);
            chain.limiter = make(MasterLimiterPlugin::xmlTypeName);
            if (auto fader = edit.getMasterVolumePlugin())
                faderDb = fader->getVolumeDb()
                          - static_cast<float>(static_cast<double>(edit.state.getProperty(kOldGainProperty, 0.0)));
        }, cancelFlag)
        || ! chain.isComplete())
        return plan;

    const juce::ScopeGuard giveBack { [&] { release(chain); } };

    // The song as it reaches the end of the master strip, without an earlier mastering.
    Song song;
    const auto seconds = range.getLength().inSeconds();
    if (seconds <= 0.0 || faderDb < -60.0f)
        return plan;
    song.audio.setSize(2, static_cast<int>(std::ceil((seconds + 1.0) * kSampleRate)));
    int written = 0;
    if (! analysis::renderRangeToCallback(edit, RenderTracks::wholeSong(), true, range,
                                          [&](const juce::AudioBuffer<float>& block, int numSamples) {
                                              const int count = juce::jmin(numSamples, song.audio.getNumSamples() - written);
                                              for (int channel = 0; channel < 2 && count > 0; ++channel)
                                                  song.audio.copyFrom(channel, written, block,
                                                                      juce::jmin(channel, block.getNumChannels() - 1), 0, count);
                                              written += juce::jmax(0, count);
                                          },
                                          kSampleRate, kBlockSize, cancelFlag, {}, true)
        || written == 0)
        return plan;
    song.audio.setSize(2, written, true);

    const auto heard = measure(song.audio);
    if (heard.integratedLufs <= -99.0)
        return plan;
    plan.inputLufs = heard.integratedLufs;
    plan.inputTruePeak = heard.truePeakDb;
    plan.loudnessRange = heard.loudnessRangeLu;

    // The plan's plugins come before the master fader, so take the fader out and aim past it.
    song.audio.applyGain(juce::Decibels::decibelsToGain(-faderDb));
    song.metrics = heard;
    plan.targetLufs = targetLufs - faderDb;
    plan.ceilingDb = juce::jlimit(MasteringPlan().ceilingDb - 11.0f, 0.0f, -1.0f - faderDb);

    // Finished songs fall by about 2 dB per octave in bands this wide.
    const double mid = averageOf(heard, 400.0, 2500.0);
    plan.lowShelfDb = shelfFor(averageOf(heard, 63.0, 200.0) - mid, 6.0);
    plan.highShelfDb = shelfFor(averageOf(heard, 5000.0, 12500.0) - mid, -7.0);

    // Only what stands well above the loud parts is held a little.
    plan.compressRatio = character.equalsIgnoreCase("punch") ? 2.5f : heard.loudnessRangeLu > 9.0 ? 2.0f : 1.5f;
    plan.compressThresholdDb = static_cast<float>(juce::jlimit(-45.0, -3.0, heard.maxShortTermLufs - faderDb + 5.0));

    // Off the message thread the plugins keep their settings to themselves: no undo step, no change to the song.
    if (juce::MessageManager::existsAndIsCurrentThread())
        std::thread([&] { tryOut(song, chain, plan, cancelFlag); }).join();
    else
        tryOut(song, chain, plan, cancelFlag);

    if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
        return {};

    plan.targetLufs = targetLufs;
    plan.predictedLufs += faderDb;
    plan.predictedTruePeak += faderDb;
    plan.valid = plan.predictedLufs > -99.0;
    return plan;
}

bool MasteringAssistant::isApplied(const te::Edit& edit)
{
    for (auto* plugin : edit.getMasterPluginList().getPlugins())
        if (plugin != nullptr && mastering_chain::isPartOfIt(*plugin))
            return true;
    return false;
}

bool MasteringAssistant::removePlan(te::Edit& edit)
{
    bool removed = false;
    auto& um = edit.getUndoManager();

    const double oldGain = static_cast<double>(edit.state.getProperty(kOldGainProperty, 0.0));
    if (std::abs(oldGain) > 1.0e-9) {
        if (auto master = edit.getMasterVolumePlugin()) {
            master->setVolumeDb(master->getVolumeDb() - static_cast<float>(oldGain));
            edit.state.removeProperty(kOldGainProperty, &um);
            removed = true;
        }
    }

    for (auto* plugin : edit.getMasterPluginList().getPlugins()) {
        if (plugin != nullptr && mastering_chain::isPartOfIt(*plugin)) {
            plugin->deleteFromParent();
            removed = true;
        }
    }
    return removed;
}

bool MasteringAssistant::applyPlan(te::Edit& edit,
                                   PluginHostManager& host,
                                   const MasteringPlan& plan,
                                   juce::String* error)
{
    const auto fail = [error](const char* reason) {
        if (error != nullptr)
            *error = reason;
        return false;
    };
    if (! plan.valid)
        return fail("Kantus has to listen to the song first.");

    auto& um = edit.getUndoManager();
    undo::beginTransaction(edit, "Master the Song");
    removePlan(edit);

    // At the end of the strip, in this order: tone, compression with the loudness, limiter.
    const auto insert = [&](const char* type) {
        auto plugin = host.insertBuiltInOnMaster(edit, type, -1, false);
        if (plugin != nullptr)
            plugin->state.setProperty(mastering_chain::tag(), true, &um);
        return plugin;
    };
    const auto eq = insert(ChannelEqPlugin::xmlTypeName);
    const auto dynamics = insert(ChannelDynamicsPlugin::xmlTypeName);
    const auto limiter = insert(MasterLimiterPlugin::xmlTypeName);
    auto* toneStage = dynamic_cast<ChannelEqPlugin*>(eq.get());
    auto* levelStage = dynamic_cast<ChannelDynamicsPlugin*>(dynamics.get());
    auto* peakStage = dynamic_cast<MasterLimiterPlugin*>(limiter.get());
    if (toneStage == nullptr || levelStage == nullptr || peakStage == nullptr) {
        removePlan(edit);
        return fail("The mastering could not be put on the master strip.");
    }

    setUp(*toneStage, plan);
    setUp(*levelStage, plan);
    setUp(*peakStage, plan);
    return true;
}

juce::String MasteringAssistant::describe(const MasteringPlan& plan)
{
    if (! plan.valid)
        return {};

    const auto amount = [](float db) { return juce::String(std::abs(db), 1) + " dB "; };
    juce::StringArray parts;
    if (std::abs(plan.lowShelfDb) >= 0.1f)
        parts.add(amount(plan.lowShelfDb) + (plan.lowShelfDb > 0.0f ? "more bass" : "less bass"));
    if (std::abs(plan.highShelfDb) >= 0.1f)
        parts.add(amount(plan.highShelfDb) + (plan.highShelfDb > 0.0f ? "more treble" : "less treble"));
    if (parts.isEmpty())
        parts.add("The tone stays as it is");
    parts.add("gentle compression");
    parts.add(amount(plan.gainDb) + (plan.gainDb >= 0.0f ? "louder" : "quieter"));

    auto text = parts.joinIntoString(", ") + ". No peak goes above "
                + juce::String(juce::jmin(-1.0, std::round(plan.predictedTruePeak)), 0) + " dB.";
    if (plan.heldBack)
        text << " Louder than this would flatten the hits, so it stops here.";
    return text;
}

juce::var MasteringAssistant::toVar(const MasteringPlan& plan)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("valid", plan.valid);
    object->setProperty("character", plan.character);
    object->setProperty("targetLufs", plan.targetLufs);
    object->setProperty("inputLufs", plan.inputLufs);
    object->setProperty("inputTruePeak", plan.inputTruePeak);
    object->setProperty("loudnessRange", plan.loudnessRange);
    object->setProperty("lowShelfDb", plan.lowShelfDb);
    object->setProperty("highShelfDb", plan.highShelfDb);
    object->setProperty("compressThresholdDb", plan.compressThresholdDb);
    object->setProperty("compressRatio", plan.compressRatio);
    object->setProperty("gainDb", plan.gainDb);
    object->setProperty("ceilingDb", plan.ceilingDb);
    object->setProperty("predictedLufs", plan.predictedLufs);
    object->setProperty("predictedTruePeak", plan.predictedTruePeak);
    object->setProperty("heldBack", plan.heldBack);
    return juce::var(object);
}

} // namespace kantus
