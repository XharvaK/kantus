#include "tests/BandQaSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioAnalysis.h"
#include "engine/BandContextBuilder.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/MarkerController.h"
#include "engine/MultiOutRouting.h"
#include "engine/PlayerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TrackStacks.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

using commands::makeObject;
using commands::setProp;

struct ScopedTempDir {
    explicit ScopedTempDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusBandQa_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())))
    {
        dir.createDirectory();
    }

    ~ScopedTempDir() { dir.deleteRecursively(); }

    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    juce::File dir;
};

juce::var propertyOf(const juce::var& value, const char* name)
{
    if (auto* object = value.getDynamicObject())
        return object->getProperty(name);

    return {};
}

void deleteAllUserTracks(ProjectController& controller, te::Edit& edit)
{
    const auto tracks = te::getAllTracks(edit);

    for (int i = tracks.size(); --i >= 0;)
        if (tracks[i] != nullptr && ! te::TrackList::isFixedTrack(tracks[i]->state))
            controller.deleteTrack(*tracks[i]);
}

double renderPeakDb(te::Edit& edit, const juce::File& out, double startBeat, double endBeat)
{
    const te::TimeRange range(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat)),
                              edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat)));

    if (! analysis::renderRangeToWav(edit, te::getAllTracks(edit), true, range, out))
        return -200.0;

    const auto measured = analysis::measureFile(out);
    return measured.ok ? measured.metrics.samplePeakDb : -200.0;
}

bool writeToneWav(const juce::File& file, double seconds, double frequency, double gain)
{
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(48000.0)
                                .withNumChannels(2)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int>(std::lround(seconds * 48000.0));
    juce::AudioBuffer<float> buffer(2, samples);

    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < samples; ++i)
            buffer.setSample(channel, i,
                             static_cast<float>(gain
                                                * std::sin(juce::MathConstants<double>::twoPi
                                                           * frequency * i / 48000.0)));

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
}

//------------------------------------------------------------------------------
// Meter and four player band QA.

struct MeterCase {
    const char* name;
    int numerator;
    int denominator;
    double beatsPerBar;
};

const MeterCase kMeters[] = {
    { "4/4", 4, 4, 4.0 },
    { "3/4", 3, 4, 3.0 },
    { "6/8", 6, 8, 3.0 },
    { "12/8", 12, 8, 6.0 },
    { "5/4", 5, 4, 5.0 },
    { "7/8", 7, 8, 3.5 },
    { "9/8", 9, 8, 4.5 },
};

const char* const kKeysLeftModes[] = { "auto", "sustainOnly", "followRightHand" };

te::AudioTrack* addTrack(ProjectController& controller, const juce::String& name, bool midi)
{
    return midi ? controller.addMidiTrack(name) : controller.addAudioTrack(name);
}

int countOverlaps(const te::MidiClip& clip, juce::String& example)
{
    int overlaps = 0;
    std::map<int, double> lastEnd;

    for (const auto* note : clip.getSequence().getNotes()) {
        if (note == nullptr)
            continue;

        const int pitch = note->getNoteNumber();
        const double start = note->getStartBeat().inBeats();
        const double end = start + note->getLengthBeats().inBeats();
        const auto found = lastEnd.find(pitch);

        if (found != lastEnd.end() && start < found->second - 1.0e-6) {
            ++overlaps;

            if (example.isEmpty())
                example = "pitch " + juce::String(pitch) + " at " + juce::String(start, 3)
                          + " after " + juce::String(found->second, 3);
        }

        lastEnd[pitch] = juce::jmax(found == lastEnd.end() ? end : found->second, end);
    }

    return overlaps;
}

/** A stable digest of a region's notes, bar length and start, so two whole matrix passes
    can be compared without keeping the clips alive. */
juce::String bandClipSignature(const te::MidiClip& clip)
{
    juce::uint64 hash = 1469598103934665603ull;
    auto mix = [&hash](juce::uint64 value) {
        hash ^= value;
        hash *= 1099511628211ull;
    };

    const auto& sequence = clip.getSequence();
    mix(static_cast<juce::uint64>(sequence.getNumNotes()));

    for (const auto* note : sequence.getNotes()) {
        if (note == nullptr)
            continue;

        mix(static_cast<juce::uint64>(note->getNoteNumber()));
        mix(static_cast<juce::uint64>(std::llround(note->getStartBeat().inBeats() * 1.0e6)));
        mix(static_cast<juce::uint64>(std::llround(note->getLengthBeats().inBeats() * 1.0e6)));
        mix(static_cast<juce::uint64>(note->getVelocity()));
    }

    mix(static_cast<juce::uint64>(sequence.getControllerEvents().size()));
    for (const auto* cc : sequence.getControllerEvents()) {
        if (cc == nullptr)
            continue;
        mix(static_cast<juce::uint64>(cc->getType()));
        mix(static_cast<juce::uint64>(std::llround(cc->getBeatPosition().inBeats() * 1.0e6)));
        mix(static_cast<juce::uint64>(cc->getControllerValue()));
    }

    mix(static_cast<juce::uint64>(std::llround(clip.getPosition().getStart().inSeconds() * 1.0e3)));
    mix(static_cast<juce::uint64>(std::llround(clip.getPosition().getEnd().inSeconds() * 1.0e3)));
    return juce::String::toHexString(static_cast<juce::int64>(hash)).paddedLeft('0', 16);
}

void runBandGenerationQa(const CheckFn& check, bool report, juce::StringArray& signature)
{
    int totalSilentHits = 0;
    int totalOverlaps = 0;
    int totalLeftStaccato = 0;
    int totalAlignedRegions = 0;
    double worstRegionError = 0.0;
    juce::String overlapExample;
    juce::StringArray meterLines;
    auto emit = [&](const juce::String& name, bool ok) {
        if (report)
            check(name, ok);
    };

    for (size_t meterIndex = 0; meterIndex < std::size(kMeters); ++meterIndex) {
        const auto& meter = kMeters[meterIndex];
        AudioSession qa(false);

        auto& edit = qa.getEdit();
        auto& controller = qa.getProjectController();
        auto& host = qa.getPluginHostManager();
        controller.resetToEmptyProject(host);
        deleteAllUserTracks(controller, edit);
        qa.setBpm(110.0);
        qa.setTimeSignature(meter.numerator, meter.denominator);

        // Pin the band seed so two whole passes compare the same band brain. A fresh
        // session draws a random seed by design, so without this the two passes would
        // differ before any generator runs.
        BandContextBuilder::setBandSeed(edit, 4242u + static_cast<juce::uint32>(meterIndex));

        // Edit beats (engine beats): a bar is numerator engine beats, an eighth in x/8. The region
        // ends, chords and markers below all sit on the edit timeline. W1-X8 made x/8 regions play at
        // the written speed; this expectation used to be quarter beats (8 * beatsPerBar).
        const double expectedBeats = 8.0 * static_cast<double>(meter.numerator);
        ChordController::addChord(edit, "C", 0.0, expectedBeats * 0.5);
        ChordController::addChord(edit, "Am", expectedBeats * 0.5, expectedBeats * 0.5);
        MarkerController::add(edit, "Verse", 0.0, expectedBeats * 0.5);
        MarkerController::add(edit, "Chorus", expectedBeats * 0.5, expectedBeats * 0.5);

        const int keysModeIndex = static_cast<int>(meterIndex % 3);
        const int styleSlot = static_cast<int>(meterIndex % 3);
        const char* const kDrummerStyles[] = { "rock", "house", "turkishpop" };
        const char* const kBassStyles[] = { "rockFinger", "synth808", "uprightJazz" };
        const char* const kKeysStyles[] = { "blockChords", "balladPiano", "turkishPop" };
        const char* const kSynthStyles[] = { "arpUp", "pump", "padPulses" };
        signature.add(juce::String(meter.name));
        const char* const types[] = { "drummer", "bass", "keys", "synth" };
        const char* const names[] = { "QA Drummer", "QA Bass", "QA Keys", "QA Synth" };

        std::array<te::MidiClip*, 4> clips {};

        bool built = true;

        for (int i = 0; i < 4; ++i) {
            auto* track = addTrack(controller, names[i], true);

            if (track == nullptr) {
                built = false;
                continue;
            }

            auto params = juce::var(new juce::DynamicObject());
            params.getDynamicObject()->setProperty("seed", 4242);

            if (i == 0)
                params.getDynamicObject()->setProperty("style", kDrummerStyles[styleSlot]);
            else if (i == 1)
                params.getDynamicObject()->setProperty("style", kBassStyles[styleSlot]);
            else if (i == 2) {
                params.getDynamicObject()->setProperty("style", kKeysStyles[styleSlot]);
                params.getDynamicObject()->setProperty("lhStyle", kKeysLeftModes[keysModeIndex]);
            } else if (i == 3) {
                params.getDynamicObject()->setProperty("style", kSynthStyles[styleSlot]);
            }

            PlayerController::InsertOptions options;
            options.type = types[i];
            options.startBeat = 0.0;
            options.bars = 8;
            options.params = params;
            options.name = juce::String(names[i]) + " " + juce::String(meter.name);
            options.label = "QA Insert " + juce::String(meter.name);

            juce::String error;
            clips[static_cast<size_t>(i)] = PlayerController::insertRegion(*track, options, &error);

            if (clips[static_cast<size_t>(i)] == nullptr)
                built = false;
        }

        if (! built) {
            emit(juce::String("BandQa ") + meter.name + " the four player band is built", false);
            continue;
        }

        double firstEnd = -1.0;
        bool aligned = true;
        bool eachNonEmpty = true;
        int silentHits = 0;
        int overlaps = 0;
        int leftStaccato = 0;
        int notes = 0;
        juce::StringArray endLines;
        juce::String leftExample;
        juce::String endExample;

        for (int i = 0; i < 4; ++i) {
            const auto* clip = clips[static_cast<size_t>(i)];

            const auto& sequence = clip->getSequence();
            notes += sequence.getNumNotes();
            if (sequence.getNumNotes() <= 0)
                eachNonEmpty = false;

            for (const auto* note : sequence.getNotes()) {
                if (note == nullptr)
                    continue;

                if (note->getVelocity() <= 1)
                    ++silentHits;

                // Left-hand bass/companion register sits below 55 (G3); right-hand ballad arpeggios
                // on Am reach A3 (57) with 16th steps and are not left-hand staccato hits.
                const bool keysLeft = juce::String(types[i]) == "keys"
                                      && note->getNoteNumber() < 55
                                      && note->getLengthBeats().inBeats() <= 0.25 + 1.0e-6;

                if (keysLeft) {
                    ++leftStaccato;

                    if (leftExample.isEmpty())
                        leftExample = "pitch " + juce::String(note->getNoteNumber()) + " at "
                                      + juce::String(note->getStartBeat().inBeats(), 3) + " length "
                                      + juce::String(note->getLengthBeats().inBeats(), 3)
                                      + " velocity " + juce::String(note->getVelocity());
                }
            }

            overlaps += countOverlaps(*clip, overlapExample);
            signature.add(juce::String(types[i]) + ":" + bandClipSignature(*clip));

            const double endBeat = edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();
            endLines.add(juce::String(types[i]) + " " + juce::String(endBeat, 3));

            if (firstEnd < 0.0)
                firstEnd = endBeat;

            worstRegionError = juce::jmax(worstRegionError, std::abs(endBeat - expectedBeats));

            if (std::abs(endBeat - expectedBeats) > 1.0e-3) {
                aligned = false;

                if (endExample.isEmpty())
                    endExample = juce::String(types[i]) + " ends at " + juce::String(endBeat, 4)
                                 + ", expected " + juce::String(expectedBeats, 4);
            }

            if (std::abs(endBeat - firstEnd) > 1.0e-3)
                aligned = false;
        }

        emit(juce::String("BandQa ") + meter.name
                  + " the four players share one region length and every bar line ("
                  + juce::String(notes) + " notes, expected "
                  + juce::String(expectedBeats, 2) + " beats; ends "
                  + endLines.joinIntoString(", ") + (endExample.isNotEmpty() ? "; " + endExample : juce::String())
                  + ")",
              aligned && eachNonEmpty && notes > 0);

        emit(juce::String("BandQa ") + meter.name
                  + " no silent velocity 1 hit and no overlapping same pitch note (silent "
                  + juce::String(silentHits) + ", overlaps " + juce::String(overlaps) + ")",
              silentHits == 0 && overlaps == 0);

        emit(juce::String("BandQa ") + meter.name
                  + " no staccato quarter beat left hand note (mode "
                  + juce::String(kKeysLeftModes[keysModeIndex]) + ", count "
                  + juce::String(leftStaccato)
                  + (leftExample.isNotEmpty() ? ", first " + leftExample : juce::String()) + ")",
              leftStaccato == 0);

        totalSilentHits += silentHits;
        totalOverlaps += overlaps;
        totalLeftStaccato += leftStaccato;
        totalAlignedRegions += (aligned && eachNonEmpty) ? 4 : 0;
        meterLines.add(juce::String(meter.name) + " " + juce::String(notes) + "n");
    }

    emit("BandQa the whole band matrix is silent hit free, overlap free and aligned (meters "
              + meterLines.joinIntoString(", ") + "; silent " + juce::String(totalSilentHits)
              + ", overlaps " + juce::String(totalOverlaps) + ", left staccato "
              + juce::String(totalLeftStaccato) + ", aligned regions "
              + juce::String(totalAlignedRegions) + ", worst bar error "
              + juce::String(worstRegionError, 5) + ")",
          totalSilentHits == 0 && totalOverlaps == 0 && totalLeftStaccato == 0
              && totalAlignedRegions == 28 && worstRegionError <= 1.0e-3);
}

//------------------------------------------------------------------------------
// Pre-fader sidechain with the key muted and the destination soloed.

constexpr double kSidechainSampleRate = 48000.0;
constexpr double kSidechainRenderSeconds = 1.05;
constexpr double kSidechainBaselineStart = 0.05;
constexpr double kSidechainBaselineEnd = 0.15;
constexpr double kSidechainDuckStart = 0.23;
constexpr double kSidechainDuckEnd = 0.29;

bool writeSidechainAudio(const juce::File& file, bool kick)
{
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(kSidechainSampleRate)
                                .withNumChannels(1)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int>(std::lround(kSidechainRenderSeconds * kSidechainSampleRate));
    juce::AudioBuffer<float> buffer(1, samples);

    for (int i = 0; i < samples; ++i) {
        const double t = static_cast<double>(i) / kSidechainSampleRate;
        double value = 0.0;

        if (kick) {
            if (t >= 0.20 && t < 0.32) {
                const double local = t - 0.20;
                const double fadeIn = std::min(1.0, local / 0.004);
                const double fadeOut = std::min(1.0, (0.32 - t) / 0.020);
                value = 0.9 * std::sin(juce::MathConstants<double>::twoPi * 60.0 * local)
                        * std::min(fadeIn, fadeOut);
            }
        } else if (t >= 0.02 && t < 1.0) {
            const double fadeIn = std::min(1.0, (t - 0.02) / 0.010);
            const double fadeOut = std::min(1.0, (1.0 - t) / 0.010);
            value = 0.2 * std::sin(juce::MathConstants<double>::twoPi * 1000.0 * t)
                    * std::min(fadeIn, fadeOut);
        }

        buffer.setSample(0, i, static_cast<float>(value));
    }

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
}

bool readAudioFile(const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int count = static_cast<int>(reader->lengthInSamples);
    buffer.setSize(juce::jmax(1, static_cast<int>(reader->numChannels)), count);

    if (! reader->read(&buffer, 0, count, 0, true, true))
        return false;

    sampleRate = reader->sampleRate;
    return true;
}

double rmsDb(const juce::AudioBuffer<float>& buffer, double sampleRate,
             double startSeconds, double endSeconds)
{
    const int start = juce::jlimit(0, buffer.getNumSamples(),
                                   static_cast<int>(std::lround(startSeconds * sampleRate)));
    const int end = juce::jlimit(start, buffer.getNumSamples(),
                                 static_cast<int>(std::lround(endSeconds * sampleRate)));
    double sum = 0.0;
    long long count = 0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
        const auto* samples = buffer.getReadPointer(channel);

        for (int i = start; i < end; ++i) {
            sum += static_cast<double>(samples[i]) * static_cast<double>(samples[i]);
            ++count;
        }
    }

    if (count <= 0 || sum <= 0.0)
        return -200.0;

    return 10.0 * std::log10(sum / static_cast<double>(count));
}

void runPreFaderSidechainQa(const CheckFn& check, const juce::File& directory)
{
    AudioSession qa(false);
    auto edit = te::Edit::createSingleTrackEdit(qa.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(qa.getEngine(), *edit);

    auto* keyTrack = projects.addAudioTrack("QA Sidechain Key");
    auto* toneTrack = projects.addAudioTrack("QA Sidechain Tone");
    const auto kickFile = directory.getChildFile("qa-kick.wav");
    const auto toneFile = directory.getChildFile("qa-tone.wav");

    bool built = keyTrack != nullptr && toneTrack != nullptr
                 && writeSidechainAudio(kickFile, true)
                 && writeSidechainAudio(toneFile, false);

    te::Plugin::Ptr plugin;
    ChannelDynamicsPlugin* dynamics = nullptr;
    bool wired = false;
    juce::String wireError;

    if (built) {
        const te::TimeRange clipRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(kSidechainRenderSeconds));
        const auto kickClip = keyTrack->insertWaveClip("QA Kick", kickFile,
                                                       te::ClipPosition { clipRange, {} }, false);
        const auto toneClip = toneTrack->insertWaveClip("QA Tone", toneFile,
                                                        te::ClipPosition { clipRange, {} }, false);

        built = kickClip != nullptr && toneClip != nullptr;

        plugin = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});
        dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

        if (dynamics != nullptr) {
            dynamics->setGateEnabled(false);
            dynamics->setCompEnabled(true);
            dynamics->setThresholdDb(-24.0f);
            dynamics->setRatio(20.0f);
            dynamics->setAttackMs(5.0f);
            dynamics->setReleaseMs(120.0f);
            dynamics->setMakeupDb(0.0f);
            dynamics->setLimiterEnabled(false);
            toneTrack->pluginList.insertPlugin(plugin, 0, nullptr);

            wired = PluginHostManager::setPluginSidechainSource(*edit, *plugin,
                                                               keyTrack->itemID.toString(), true,
                                                               &wireError);
        }
    }

    // The key source is muted and the destination is soloed, so the render holds only the
    // ducked tone. A pre-fader tap still feeds the detector while the source is silent.
    if (built && keyTrack != nullptr)
        keyTrack->setMute(true);

    if (built && toneTrack != nullptr)
        toneTrack->setSolo(true);

    const te::TimeRange renderRange(te::TimePosition::fromSeconds(0.0),
                                    te::TimePosition::fromSeconds(kSidechainRenderSeconds));
    const auto renderFile = directory.getChildFile("qa-sidechain.wav");
    const bool rendered = built && wired && dynamics != nullptr
                          && analysis::renderRangeToWav(*edit, { keyTrack, toneTrack }, false,
                                                        renderRange, renderFile);

    juce::AudioBuffer<float> audio;
    double rate = kSidechainSampleRate;
    const bool read = rendered && readAudioFile(renderFile, audio, rate);

    const double baselineDb = read ? rmsDb(audio, rate, kSidechainBaselineStart, kSidechainBaselineEnd) : -200.0;
    const double duckedDb = read ? rmsDb(audio, rate, kSidechainDuckStart, kSidechainDuckEnd) : -200.0;
    const double duckDb = baselineDb - duckedDb;

    check("BandQa a muted pre-fader sidechain source with the destination soloed still ducks the tone (wired "
              + juce::String(wired ? "yes" : "no") + (wireError.isNotEmpty() ? ", " + wireError : juce::String())
              + "; measured " + juce::String(duckDb, 2) + " dB, baseline "
              + juce::String(baselineDb, 2) + " dBFS, ducked " + juce::String(duckedDb, 2) + " dBFS)",
          read && duckDb >= 6.0);
}

//------------------------------------------------------------------------------
// G-02 multi-out with the main muted and the return soloed.

class BandQaMultiOutInstrument final : public te::Plugin
{
public:
    static const char* xmlTypeName;

    explicit BandQaMultiOutInstrument(te::PluginCreationInfo info)
        : te::Plugin(info)
    {
    }

    ~BandQaMultiOutInstrument() override
    {
        notifyListenersOfDeletion();
    }

    juce::String getName() const override { return "Band QA Multi Out"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "BandQaMultiOut"; }
    juce::String getVendor() override { return "Kantus Tests"; }
    juce::String getSelectableDescription() override { return "Kantus band QA multi-out instrument"; }

    bool isSynth() override { return true; }
    bool takesMidiInput() override { return true; }
    bool takesAudioInput() override { return false; }
    bool producesAudioWhenNoAudioInput() override { return true; }
    int getNumOutputChannelsGivenInputs(int) override { return 2; }

    BusLayout getBusses() const override
    {
        BusLayout layout;
        layout.outputs.push_back(te::ChannelConfiguration::stereo());
        layout.outputs.push_back(te::ChannelConfiguration::stereo());
        return layout;
    }

    void getChannelNames(juce::StringArray* ins, juce::StringArray* outs) override
    {
        if (ins != nullptr)
            ins->clear();

        if (outs != nullptr) {
            outs->clear();
            outs->add("Main Left");
            outs->add("Main Right");
            outs->add("Bus 2 Left");
            outs->add("Bus 2 Right");
        }
    }

    void initialise(const te::PluginInitialisationInfo& info) override
    {
        sampleRate = info.sampleRate >= 8000.0 ? info.sampleRate : 48000.0;
        reset();
    }

    void deinitialise() override { reset(); }
    void reset() override { phaseMain = 0.0; phaseBus2 = 0.0; }

    void applyToBuffer(const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0)
            return;

        auto& buffer = *fc.destBuffer;

        if (buffer.getNumChannels() < 4)
            return;

        const int start = fc.bufferStartSample;
        const int numSamples = fc.bufferNumSamples;
        const double twoPi = juce::MathConstants<double>::twoPi;
        const double incMain = twoPi * 440.0 / sampleRate;
        const double incBus2 = twoPi * 880.0 / sampleRate;

        for (int i = 0; i < numSamples; ++i) {
            const auto main = static_cast<float>(0.2 * std::sin(phaseMain));
            const auto bus2 = static_cast<float>(0.6 * std::sin(phaseBus2));
            buffer.setSample(0, start + i, main);
            buffer.setSample(1, start + i, main);
            buffer.setSample(2, start + i, bus2);
            buffer.setSample(3, start + i, bus2);
            phaseMain += incMain;
            phaseBus2 += incBus2;

            if (phaseMain >= twoPi)
                phaseMain -= twoPi;
            if (phaseBus2 >= twoPi)
                phaseBus2 -= twoPi;
        }
    }

private:
    double sampleRate = 48000.0;
    double phaseMain = 0.0;
    double phaseBus2 = 0.0;
};

const char* BandQaMultiOutInstrument::xmlTypeName = "kantusBandQaMultiOut";

void pumpMessages()
{
    for (int i = 0; i < 3; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
}

std::optional<juce::File> renderEdit(te::Edit& edit, double seconds,
                                     const juce::File& directory, const juce::String& name)
{
    ExportController exporter(edit);
    ExportSettings settings;
    settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                   te::TimePosition::fromSeconds(seconds));

    const auto file = directory.getChildFile(name);
    file.deleteFile();
    const auto outcome = exporter.exportTo(file, settings);

    if (! outcome.success || ! file.existsAsFile())
        return std::nullopt;

    return file;
}

double peakOf(const std::optional<juce::File>& file)
{
    if (! file.has_value())
        return -1.0;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(*file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return -1.0;

    const int numChannels = juce::jmax(1, static_cast<int>(reader->numChannels));
    constexpr int blockSize = 4096;
    juce::AudioBuffer<float> buffer(numChannels, blockSize);
    double peak = 0.0;
    juce::int64 position = 0;

    while (position < reader->lengthInSamples) {
        const auto remaining = reader->lengthInSamples - position;
        const int count = static_cast<int>(std::min<juce::int64>(blockSize, remaining));
        reader->read(&buffer, 0, count, position, true, true);

        for (int channel = 0; channel < numChannels; ++channel)
            peak = juce::jmax(peak, static_cast<double>(buffer.getMagnitude(channel, 0, count)));

        position += count;
    }

    return peak;
}

void runMultiOutQa(const CheckFn& check, const juce::File& directory)
{
    AudioSession qa(false);
    qa.getEngine().getPluginManager().createBuiltInType<BandQaMultiOutInstrument>();

    auto& edit = qa.getEdit();
    auto& controller = qa.getProjectController();
    controller.resetToEmptyProject(qa.getPluginHostManager());
    deleteAllUserTracks(controller, edit);

    auto* track = controller.addMidiTrack("QA Multi Out");
    check("BandQa the multi-out instrument track is built", track != nullptr);

    if (track == nullptr)
        return;

    auto plugin = qa.getPluginHostManager().insertBuiltInOnTrack(*track,
                                                                BandQaMultiOutInstrument::xmlTypeName);
    check("BandQa the two bus instrument is inserted", plugin != nullptr);

    if (plugin == nullptr)
        return;

    plugin->initialiseFully();
    pumpMessages();

    CommandService service(qa);
    auto addArgs = makeObject();
    setProp(addArgs, "pluginId", plugin->itemID.toString());
    const auto added = service.execute("plugin.outputs.add", addArgs);
    const auto returnTracks = MultiOutRouting::findReturnTracks(edit, plugin->itemID.toString());

    check("BandQa the multi-out add wraps the instrument and creates one return bus (status "
              + added.status + ", returns " + juce::String(static_cast<int>(returnTracks.size()))
              + ")",
          (added.status == "applied" || added.status == "applied_verified")
              && returnTracks.size() == 1);

    if (returnTracks.size() != 1)
        return;

    // Main muted, return soloed: the render must carry bus 2 only.
    track->setMute(true);
    returnTracks.front()->setSolo(true);
    pumpMessages();

    const auto rendered = renderEdit(edit, 0.4, directory, "qa-multiout-return.wav");
    const double peak = peakOf(rendered);

    check("BandQa a muted main with the return soloed renders bus 2 only (peak "
              + juce::String(peak, 3) + ", want 0.35 to 0.95)",
          peak > 0.35 && peak < 0.95);

    track->setMute(false);
    returnTracks.front()->setSolo(false);
    pumpMessages();
}

//------------------------------------------------------------------------------
// Audio and MIDI summing stacks with offline renders and save and reload.

te::FolderTrack* findStackByName(te::Edit& edit, const juce::String& name)
{
    for (auto* track : te::getAllTracks(edit))
        if (auto* folder = dynamic_cast<te::FolderTrack*>(track))
            if (folder->getName() == name && TrackStacks::isStackFolder(folder))
                return folder;

    return nullptr;
}

te::AudioTrack* findConductorFor(te::FolderTrack& stack)
{
    return TrackStacks::findConductor(stack);
}

void runStackQa(const CheckFn& check, const juce::File& directory)
{
    // Audio summing stack.
    {
        AudioSession qa(false);
        auto& edit = qa.getEdit();
        auto& controller = qa.getProjectController();
        controller.resetToEmptyProject(qa.getPluginHostManager());
        deleteAllUserTracks(controller, edit);

        auto* a = controller.addAudioTrack("QA Stack A");
        auto* b = controller.addAudioTrack("QA Stack B");
        const auto toneFile = directory.getChildFile("qa-stack-tone.wav");
        const bool toneOk = writeToneWav(toneFile, 2.0, 220.0, 0.5);

        bool clipsOk = false;

        if (a != nullptr && b != nullptr && toneOk) {
            const te::TimeRange clipRange(te::TimePosition::fromSeconds(0.0),
                                          te::TimePosition::fromSeconds(2.0));
            clipsOk = a->insertWaveClip("QA A", toneFile, te::ClipPosition { clipRange, {} }, false) != nullptr
                      && b->insertWaveClip("QA B", toneFile, te::ClipPosition { clipRange, {} }, false) != nullptr;
        }

        juce::Array<te::Track*> children;
        children.add(a);
        children.add(b);
        juce::String stackError;
        auto* stack = clipsOk ? TrackStacks::createStack(edit, children, TrackStacks::Kind::audioSumming,
                                                         "QA Audio Stack", &stackError)
                              : nullptr;

        const double beforePeak = stack != nullptr
                                      ? renderPeakDb(edit, directory.getChildFile("qa-audio-stack-before.wav"),
                                                     0.0, 2.0)
                                      : -200.0;

        const auto bundle = directory.getChildFile("qa-audio-stack-bundle");
        const bool saved = stack != nullptr && controller.saveProjectBundle(bundle);
        auto reloaded = saved ? controller.loadProjectBundle(bundle) : nullptr;
        auto* reloadedStack = reloaded != nullptr ? findStackByName(*reloaded, "QA Audio Stack") : nullptr;
        const double afterPeak = reloadedStack != nullptr
                                     ? renderPeakDb(*reloaded,
                                                    directory.getChildFile("qa-audio-stack-after.wav"),
                                                    0.0, 2.0)
                                     : -200.0;

        check("BandQa the audio summing stack renders and survives save and reload (before "
                  + juce::String(beforePeak, 1) + " dB, after " + juce::String(afterPeak, 1)
                  + " dB" + (stackError.isNotEmpty() ? ", " + stackError : juce::String()) + ")",
              stack != nullptr && saved && reloadedStack != nullptr
                  && beforePeak > -20.0 && afterPeak > -20.0
                  && std::abs(beforePeak - afterPeak) < 1.0);
    }

    // MIDI summing stack with two synths.
    {
        AudioSession qa(false);
        auto& edit = qa.getEdit();
        auto& controller = qa.getProjectController();
        controller.resetToEmptyProject(qa.getPluginHostManager());
        deleteAllUserTracks(controller, edit);

        auto* synthA = controller.addMidiTrack("QA Synth A");
        auto* synthB = controller.addMidiTrack("QA Synth B");

        auto addStarter = [&edit](te::AudioTrack* track, int preset) {
            if (track == nullptr)
                return false;

            auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});

            if (plugin == nullptr)
                return false;

            if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get()))
                starter->setPreset(preset);
            else
                return false;

            track->pluginList.insertPlugin(plugin, 0, nullptr);
            return track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() != nullptr;
        };

        const bool synthsOk = addStarter(synthA, 0) && addStarter(synthB, 2);

        juce::Array<te::Track*> children;
        children.add(synthA);
        children.add(synthB);
        juce::String stackError;
        auto* stack = synthsOk ? TrackStacks::createStack(edit, children, TrackStacks::Kind::midiSumming,
                                                          "QA MIDI Stack", &stackError)
                               : nullptr;
        auto* conductor = stack != nullptr ? findConductorFor(*stack) : nullptr;

        bool clipOk = false;

        if (conductor != nullptr) {
            const auto clipStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto clipEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));

            if (auto clip = conductor->insertMIDIClip("QA Stack Notes", { clipStart, clipEnd }, nullptr)) {
                clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                            te::BeatDuration::fromBeats(2.0), 110, 1, nullptr);
                clipOk = true;
            }
        }

        double beforePeak = -200.0;

        if (stack != nullptr && clipOk) {
            juce::ignoreUnused(renderPeakDb(edit, directory.getChildFile("qa-midi-warm.wav"), 0.0, 1.0));
            beforePeak = renderPeakDb(edit, directory.getChildFile("qa-midi-stack-before.wav"), 0.0, 4.0);
        }

        const auto bundle = directory.getChildFile("qa-midi-stack-bundle");
        const bool saved = stack != nullptr && controller.saveProjectBundle(bundle);
        auto reloaded = saved ? controller.loadProjectBundle(bundle) : nullptr;
        auto* reloadedStack = reloaded != nullptr ? findStackByName(*reloaded, "QA MIDI Stack") : nullptr;
        auto* reloadedConductor = reloadedStack != nullptr ? findConductorFor(*reloadedStack) : nullptr;
        const double afterPeak = reloadedConductor != nullptr
                                     ? renderPeakDb(*reloaded,
                                                    directory.getChildFile("qa-midi-stack-after.wav"),
                                                    0.0, 4.0)
                                     : -200.0;

        check("BandQa the MIDI summing stack plays two synths from its conductor and survives save and reload (before "
                  + juce::String(beforePeak, 1) + " dB, after " + juce::String(afterPeak, 1)
                  + " dB" + (stackError.isNotEmpty() ? ", " + stackError : juce::String()) + ")",
              stack != nullptr && clipOk && saved && reloadedStack != nullptr
                  && reloadedConductor != nullptr && beforePeak > -20.0 && afterPeak > -20.0
                  && std::abs(beforePeak - afterPeak) < 3.0);
    }
}

} // namespace

void runBandQaSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);

    ScopedTempDir temp("main");

    juce::StringArray firstPass;
    juce::StringArray secondPass;
    runBandGenerationQa(check, true, firstPass);
    runBandGenerationQa(check, false, secondPass);

    const auto digest = firstPass.joinIntoString("|");
    juce::String firstDiff;

    for (int i = 0; i < firstPass.size() && firstDiff.isEmpty(); ++i)
        if (i >= secondPass.size() || firstPass[i] != secondPass[i])
            firstDiff = firstPass[i] + " vs " + (i < secondPass.size() ? secondPass[i] : juce::String("missing"));

    check("BandQa the whole band matrix is deterministic across two runs ("
              + juce::String::toHexString(digest.hashCode64())
              + (firstDiff.isNotEmpty() ? "; first difference " + firstDiff : juce::String()) + ")",
          firstPass == secondPass && !firstPass.isEmpty());
    runPreFaderSidechainQa(check, temp.dir);
    runMultiOutQa(check, temp.dir);
    runStackQa(check, temp.dir);
}

} // namespace kantus::tests
