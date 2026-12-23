#include "tests/LeadInSelfTests.h"

#include "dsp/LeadInStage.h"
#include "dsp/MasterLimiterProcessor.h"
#include "engine/ArrangementController.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/FreezeController.h"
#include "engine/LeadInPlayback.h"
#include "engine/LeadIns.h"
#include "engine/MarkerController.h"
#include "engine/PatchLibrary.h"
#include "engine/PlainRequest.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SongChanges.h"
#include "engine/WavFiles.h"
#include "ui/LeadInMenu.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/SectionBandView.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace kantus::tests {

namespace {

constexpr double kRate = 48000.0;
constexpr int kBeat = 24000; // samples, at 120 BPM

//==============================================================================
// The sound on its own

using Signal = std::function<double(std::int64_t)>;

/** Runs the stage over [from, to) of the song in blocks of the given sizes, over and over. */
juce::AudioBuffer<float> runStage(LeadInStage& stage, const Signal& signal, std::int64_t from, std::int64_t to,
                                  const std::vector<int>& blocks)
{
    juce::AudioBuffer<float> audio(2, static_cast<int>(to - from));
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < audio.getNumSamples(); ++i)
            audio.setSample(ch, i, static_cast<float>(signal(from + i)));

    std::size_t next = 0;
    for (int at = 0; at < audio.getNumSamples();) {
        const int count = std::min(blocks[next++ % blocks.size()], audio.getNumSamples() - at);
        float* channels[2] { audio.getWritePointer(0, at), audio.getWritePointer(1, at) };
        if (stage.touches(from + at, count))
            stage.process(channels, 2, count, from + at);
        else
            stage.skip(from + at, count);
        at += count;
    }
    return audio;
}

Signal sine(double hz, double rate = kRate, double level = 0.5)
{
    return [=](std::int64_t at) { return level * std::sin(juce::MathConstants<double>::twoPi * hz * static_cast<double>(at) / rate); };
}

Signal noise()
{
    return [](std::int64_t at) {
        auto x = static_cast<std::uint64_t>(at) * 0x9E3779B97F4A7C15ull;
        x ^= x >> 31;
        x *= 0xBF58476D1CE4E5B9ull;
        x ^= x >> 29;
        return static_cast<double>(x >> 40) / static_cast<double>(1 << 24) * 1.0 - 0.5;
    };
}

double rmsDb(const juce::AudioBuffer<float>& audio, int from, int count)
{
    return juce::Decibels::gainToDecibels(static_cast<double>(audio.getRMSLevel(0, from, count)), -150.0);
}

/** The largest step in slope: what a click is made of. */
double roughest(const juce::AudioBuffer<float>& audio, int from, int to)
{
    double worst = 0.0;
    const auto* data = audio.getReadPointer(0);
    for (int i = std::max(1, from); i < std::min(to, audio.getNumSamples() - 1); ++i)
        worst = std::max(worst, std::abs(static_cast<double>(data[i + 1]) - 2.0 * data[i] + data[i - 1]));
    return worst;
}

/** The pitch by its rising zero crossings, or 0. */
double pitchOf(const juce::AudioBuffer<float>& audio, int from, int count)
{
    const auto* data = audio.getReadPointer(0);
    double first = -1.0, last = -1.0;
    int periods = -1;
    for (int i = from; i < from + count - 1; ++i)
        if (data[i] <= 0.0f && data[i + 1] > 0.0f) {
            last = i + data[i] / (data[i] - data[i + 1]);
            first = first < 0.0 ? last : first;
            ++periods;
        }
    return periods > 0 ? periods * kRate / (last - first) : 0.0;
}

void testStage(const CheckFn& check)
{
    // Two bars of sweep and two beats of tape before a stop of one beat, then the section at beat 16.
    const std::int64_t target = 16 * kBeat;
    const LeadInTimes everything { target, target - kBeat, target - 8 * kBeat, target - 3 * kBeat };
    const std::int64_t from = target - 9 * kBeat, to = target + kBeat;
    const auto at = [from](double beat) { return static_cast<int>(beat * kBeat - static_cast<double>(from)); };

    LeadInStage stage;
    stage.prepare(kRate, 2, { everything });
    const auto whole = runStage(stage, noise(), from, to, { 4096 });
    for (const auto& blocks : std::vector<std::vector<int>> { { 1, 3, 7, 13, 37, 113, 257, 512 }, { 64 }, { 1 } }) {
        stage.prepare(kRate, 2, { everything });
        const auto cut = runStage(stage, noise(), from, to, blocks);
        double worst = 0.0;
        for (int i = 0; i < whole.getNumSamples(); ++i)
            worst = std::max(worst, std::abs(static_cast<double>(whole.getSample(0, i)) - cut.getSample(0, i)));
        check("lead-ins: the block size doesn't change the sound (" + juce::String(worst, 9) + ")", worst <= 1.0e-6);
    }

    bool untouched = true;
    for (int i = 0; i < whole.getNumSamples(); ++i)
        if (i < at(8.0) || i >= at(16.0))
            untouched = untouched && juce::exactlyEqual(whole.getSample(0, i), static_cast<float>(noise()(from + i)));
    check("lead-ins: before and after, the music is exactly as it was", untouched);
    check("lead-ins: the stop is silent", whole.getMagnitude(at(15.0), at(16.0) - at(15.0) - 1440) <= 0.0f);
    check("lead-ins: the section's first beat is there in full",
          juce::exactlyEqual(whole.getSample(0, at(16.0)), static_cast<float>(noise()(target))));

    // An early drummer: 10 ms before the beat everything is open again.
    stage.prepare(kRate, 2, { LeadInTimes { target, target - kBeat, -1, -1 } });
    const auto stopped = runStage(stage, [](std::int64_t) { return 0.5; }, from, to, { 512 });
    check("lead-ins: ten milliseconds before the section everything plays",
          stopped.getSample(0, at(16.0) - 470) > 0.499f && stopped.getSample(0, at(16.0) - 1440) <= 0.0f);
    check("lead-ins: the stop starts on its beat, not after it",
          stopped.getSample(0, at(15.0) - 470) <= 0.0f && stopped.getSample(0, at(15.0) - 1440) > 0.499f);

    // Nothing clicks: a pure tone through each part stays about as smooth as it was.
    const double tone = roughest(runStage(stage, sine(440.0), from, from + kBeat, { 512 }), 0, kBeat);
    const auto smooth = [&](const char* what, LeadInTimes times) {
        stage.prepare(kRate, 2, { times });
        const double worst = roughest(runStage(stage, sine(440.0), from, to, { 512 }), 0, static_cast<int>(to - from));
        check("lead-ins: " + juce::String(what) + " doesn't click (" + juce::String(worst / tone, 2) + " times the tone's own curve)",
              worst < 1.6 * tone);
    };
    smooth("a stop", { target, target - kBeat, -1, -1 });
    smooth("a sweep", { target, -1, target - 8 * kBeat, -1 });
    smooth("a tape stop", { target, -1, -1, target - 2 * kBeat });
    smooth("all of them together", everything);

    // The sweep takes the low end away evenly and leaves the top alone.
    const LeadInTimes sweep { target, -1, target - 8 * kBeat, -1 };
    const auto levelsOf = [&](double hz) {
        stage.prepare(kRate, 2, { sweep });
        const auto filtered = runStage(stage, sine(hz), from, to, { 512 });
        std::vector<double> levels;
        for (double beat = 8.0; beat < 16.0; beat += 1.0)
            levels.push_back(rmsDb(filtered, at(beat + 0.1), at(beat + 0.9) - at(beat + 0.1)));
        return levels;
    };
    const auto low = levelsOf(60.0), high = levelsOf(5000.0);
    const double full = juce::Decibels::gainToDecibels(0.5 / std::sqrt(2.0));
    check("lead-ins: a sweep takes the bass away more and more (" + juce::String(low.front() - full, 1) + " to "
              + juce::String(low.back() - full, 1) + " dB)",
          std::is_sorted(low.rbegin(), low.rend()) && low.front() > full - 1.0 && low.back() < full - 30.0);
    check("lead-ins: a sweep leaves the top alone",
          std::all_of(high.begin(), high.end(), [full](double level) { return std::abs(level - full) < 0.5; }));

    // The tape slows down: the pitch only ever falls, from where it was to nothing.
    const LeadInTimes tape { target, -1, -1, target - 2 * kBeat };
    stage.prepare(kRate, 2, { tape });
    const auto slowed = runStage(stage, sine(880.0), from, to, { 512 });
    std::vector<double> pitches;
    for (double beat = 14.0; beat < 15.6; beat += 0.1)
        pitches.push_back(pitchOf(slowed, at(beat), at(beat + 0.1) - at(beat)));
    check("lead-ins: a tape stop only falls in pitch (" + juce::String(pitches.front(), 0) + " to " + juce::String(pitches.back(), 0) + " Hz)",
          std::is_sorted(pitches.rbegin(), pitches.rend()) && pitches.front() < 881.0 && pitches.front() > 800.0 && pitches.back() < 330.0);
    check("lead-ins: a tape stop ends in silence, and the section is back at once",
          slowed.getMagnitude(at(16.0) - 1640, 200) < 0.005f
              && juce::exactlyEqual(slowed.getSample(0, at(16.0) + 7), static_cast<float>(sine(880.0)(target + 7))));
    check("lead-ins: a tape stop is never louder than the music", slowed.getMagnitude(0, slowed.getNumSamples()) < 0.505f);

    // Entering the song in the middle of one, broken input, one channel, other rates.
    stage.prepare(kRate, 2, { everything });
    juce::ignoreUnused(runStage(stage, sine(440.0), from, from + 4 * kBeat, { 512 }));
    const auto entered = runStage(stage, sine(440.0), target - 5 * kBeat / 2, to, { 512 });
    check("lead-ins: the play head may enter a lead-in anywhere", entered.getMagnitude(0, entered.getNumSamples()) < 0.6f);

    stage.prepare(kRate, 2, { everything });
    const auto broken = runStage(stage, [](std::int64_t place) {
        return place % 1000 == 0 ? std::numeric_limits<double>::quiet_NaN() : 0.25;
    }, target - 4 * kBeat, target, { 512 });
    bool sane = true;
    for (int i = 0; i < broken.getNumSamples(); ++i)
        sane = sane && std::isfinite(broken.getSample(0, i)) && std::abs(broken.getSample(0, i)) < 1.0f;
    check("lead-ins: a broken sample doesn't spread", sane);

    for (const double rate : { 8000.0, 44100.0, 96000.0, 192000.0 }) {
        const auto beat = static_cast<std::int64_t>(rate / 2.0);
        LeadInStage other;
        other.prepare(rate, 2, { LeadInTimes { 16 * beat, 15 * beat, 8 * beat, 13 * beat } });
        const auto audio = runStage(other, sine(100.0, rate), 7 * beat, 17 * beat, { 512 });
        // Four of the seven beats up from 20 to 500 Hz, by the book: 1 / sqrt(1 + (cutoff / tone)^4).
        const double cutoff = 20.0 * std::pow(25.0, 4.0 / 7.0);
        const double wanted = 0.5 / std::sqrt(1.0 + std::pow(cutoff / 100.0, 4.0));
        const double heard = audio.getMagnitude(static_cast<int>(5 * beat - beat / 10), static_cast<int>(beat / 5));
        check("lead-ins: at " + juce::String(rate / 1000.0, 1) + " kHz too (" + juce::String(heard, 3) + ", by the book " + juce::String(wanted, 3) + ")",
              audio.getMagnitude(static_cast<int>(8 * beat), static_cast<int>(beat - std::llround(0.031 * rate))) <= 0.0f
                  && std::abs(heard - wanted) < 0.03
                  && audio.getMagnitude(static_cast<int>(9 * beat), static_cast<int>(beat)) > 0.49f);
    }

    LeadInStage none;
    none.prepare(kRate, 0, { everything });
    float* nothing[1] { nullptr };
    none.process(nothing, 0, 512, target - kBeat);
    none.process(nullptr, 2, 512, target - kBeat);
    check("lead-ins: a stage without channels does nothing", true);
}

void testSounds(const CheckFn& check)
{
    auto audio = juce::AudioBuffer<float>(2, 3 * kBeat);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < audio.getNumSamples(); ++i)
            audio.setSample(ch, i, static_cast<float>(sine(300.0)(i)));
    const auto sound = std::make_shared<const juce::AudioBuffer<float>>(std::move(audio));
    const LeadInHit ringing { 10 * kBeat, 1.0f, 10 * kBeat, 10 * kBeat, -1, sound };
    const LeadInHit choked { 10 * kBeat, 1.0f, 10 * kBeat, 11 * kBeat, 12 * kBeat, sound };

    const auto play = [](LeadInSounds& player, std::int64_t from, int count, const std::vector<int>& blocks) {
        juce::AudioBuffer<float> out(2, count);
        out.clear();
        std::size_t next = 0;
        for (int at = 0; at < count;) {
            const int size = std::min(blocks[next++ % blocks.size()], count - at);
            float* channels[2] { out.getWritePointer(0, at), out.getWritePointer(1, at) };
            player.add(channels, 2, size, from + at);
            at += size;
        }
        return out;
    };

    LeadInSounds player;
    player.prepare(kRate, { choked });
    const auto whole = play(player, 9 * kBeat, 5 * kBeat, { 8192 });
    player.prepare(kRate, { choked });
    const auto cut = play(player, 9 * kBeat, 5 * kBeat, { 1, 3, 7, 13, 37, 113, 257, 512 });
    double worst = 0.0;
    for (int i = 0; i < whole.getNumSamples(); ++i)
        worst = std::max(worst, std::abs(static_cast<double>(whole.getSample(0, i)) - cut.getSample(0, i)));
    check("lead-ins: the block size doesn't change the roll and the swell either", worst <= 1.0e-6);
    check("lead-ins: a stop cuts the cymbal off", whole.getMagnitude(3 * kBeat, 2 * kBeat) <= 0.0f && whole.getMagnitude(2 * kBeat, kBeat / 2) > 0.45f);

    // The play head jumps out of a sound, and the song stops in one: both fade, neither clicks.
    const double tone = roughest(*sound, 10, 2000);
    player.prepare(kRate, { ringing });
    auto before = play(player, 11 * kBeat, 4096, { 512 });
    auto after = play(player, 30 * kBeat, 4096, { 512 });
    juce::AudioBuffer<float> joined(2, 8192);
    for (int ch = 0; ch < 2; ++ch) {
        joined.copyFrom(ch, 0, before, ch, 0, 4096);
        joined.copyFrom(ch, 4096, after, ch, 0, 4096);
    }
    check("lead-ins: a jump away from a ringing cymbal fades it", roughest(joined, 1000, 8000) < 1.6 * tone && after.getMagnitude(1000, 3000) <= 0.0f);

    player.prepare(kRate, { ringing });
    before = play(player, 11 * kBeat, 4096, { 512 });
    player.stop();
    after.clear();
    for (int at = 0; at < 4096 && player.hasRest(); at += 512) {
        float* channels[2] { after.getWritePointer(0, at), after.getWritePointer(1, at) };
        player.addRest(channels, 2, 512);
    }
    for (int ch = 0; ch < 2; ++ch) {
        joined.copyFrom(ch, 0, before, ch, 0, 4096);
        joined.copyFrom(ch, 4096, after, ch, 0, 4096);
    }
    check("lead-ins: stopping the song fades it too", roughest(joined, 1000, 8000) < 1.6 * tone && ! player.hasRest());
}

//==============================================================================
// In a song

/** Verse at bar 1, Chorus at bar 5, Bridge at bar 9; a tone on every track. */
struct Song {
    AudioSession session { false };
    juce::TemporaryFile toneFile { ".wav" };
    std::vector<te::AudioTrack*> tracks;
    int verse = 0, chorus = 0, bridge = 0;

    explicit Song(int numTracks = 1, double hz = 200.0)
    {
        project().resetToEmptyProject(session.getPluginHostManager());
        juce::AudioBuffer<float> audio(2, 48 * kBeat);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < audio.getNumSamples(); ++i)
                audio.setSample(ch, i, static_cast<float>(sine(hz, kRate, 0.25)(i)));
        writeFloatWav(toneFile.getFile(), audio, kRate);

        for (auto* starter : te::getAudioTracks(edit()))
            edit().deleteTrack(starter);
        for (int i = 0; i < numTracks; ++i) {
            auto* track = project().addAudioTrack(i == 0 ? "Guitar" : i == 1 ? "Vocals" : "Bass");
            te::insertWaveClip(*track, "Tone", toneFile.getFile(),
                               te::ClipPosition { { te::TimePosition(), te::TimePosition::fromSeconds(24.0) }, {} },
                               te::DeleteExistingClips::no);
            tracks.push_back(track);
        }
        verse = MarkerController::add(edit(), "Verse", 0.0, 16.0).markerId;
        chorus = MarkerController::add(edit(), "Chorus", 16.0, 16.0).markerId;
        bridge = MarkerController::add(edit(), "Bridge", 32.0, 16.0).markerId;
    }

    te::Edit& edit() { return session.getEdit(); }
    ProjectController& project() { return session.getProjectController(); }

    LeadIns::Result lead(int section, std::initializer_list<std::pair<LeadInPart, double>> parts)
    {
        LeadIn leadIn;
        for (const auto& [part, beats] : parts)
            leadIn[part] = beats;
        return LeadIns::set(edit(), section, leadIn);
    }

    juce::AudioBuffer<float> render(const RenderTracks& what, bool withMaster, double fromBeat = 0.0, double beats = 48.0)
    {
        juce::AudioBuffer<float> audio(2, static_cast<int>(beats * kBeat));
        audio.clear();
        int at = 0;
        analysis::renderRangeToCallback(edit(), what, withMaster,
                                        { te::TimePosition::fromSeconds(fromBeat / 2.0), te::TimePosition::fromSeconds((fromBeat + beats) / 2.0) },
                                        [&](const juce::AudioBuffer<float>& block, int samples) {
                                            const int count = std::min(samples, audio.getNumSamples() - at);
                                            for (int ch = 0; ch < 2 && count > 0; ++ch)
                                                audio.copyFrom(ch, at, block, std::min(ch, block.getNumChannels() - 1), 0, count);
                                            at += std::max(0, count);
                                        },
                                        kRate);
        return audio;
    }

    /** The loudest sample between two beats of a render that starts at beat 0. */
    static float peak(const juce::AudioBuffer<float>& audio, double fromBeat, double toBeat)
    {
        return audio.getMagnitude(static_cast<int>(fromBeat * kBeat), static_cast<int>((toBeat - fromBeat) * kBeat));
    }
};

void testModel(const CheckFn& check)
{
    Song song(2);
    auto& edit = song.edit();
    using Part = LeadInPart;

    check("lead-ins: a new song has none", ! LeadIns::hasAny(edit) && LeadIns::describe(edit, song.chorus).isEmpty() && LeadIns::layOut(edit).empty());
    const auto refused = song.lead(song.verse, { { Part::stop, 1.0 } });
    check("lead-ins: nothing leads into the start of the song (" + refused.message + ")",
          ! refused.ok && refused.message == "The song starts with Verse, so nothing can lead into it." && ! LeadIns::hasAny(edit));
    check("lead-ins: a section that is gone is said so", LeadIns::set(edit, 9999, {}).errorCode == "noSuchSection");

    auto& um = edit.getUndoManager();
    const auto steps = [&um] { return um.getUndoDescriptions().size(); };
    const int before = steps();
    check("lead-ins: one is set", song.lead(song.chorus, { { Part::roll, 8.0 }, { Part::sweep, 8.0 }, { Part::stop, 1.0 } }).ok);
    check("lead-ins: that is one undo step with a name (" + um.getUndoDescription() + ")",
          steps() == before + 1 && um.getUndoDescription() == "Lead-In");
    check("lead-ins: it reads as words (" + LeadIns::describe(edit, song.chorus) + ")",
          LeadIns::describe(edit, song.chorus) == "Snare roll and filter sweep over 2 bars, then a stop for 1 beat");
    const int unchanged = steps();
    song.lead(song.chorus, { { Part::roll, 8.0 }, { Part::sweep, 8.0 }, { Part::stop, 1.0 } });
    check("lead-ins: the same again is no undo step", steps() == unchanged);

    auto leadIn = LeadIns::get(edit, song.chorus);
    leadIn.playsThrough = { song.tracks[1]->itemID };
    leadIn[Part::swell] = 4.0;
    LeadIns::set(edit, song.chorus, leadIn);
    check("lead-ins: who plays on is said (" + LeadIns::describe(edit, song.chorus) + ")",
          LeadIns::describe(edit, song.chorus)
              == "Snare roll and filter sweep over 2 bars, cymbal swell over 1 bar, then a stop for 1 beat, while Vocals play on");

    um.undo();
    um.undo();
    check("lead-ins: Undo takes it off", ! LeadIns::hasAny(edit));
    um.redo();
    um.redo();
    check("lead-ins: Redo puts it back", LeadIns::get(edit, song.chorus) == leadIn);

    // It belongs to its section.
    const auto copied = ArrangementController::copySection(edit, song.project(), song.chorus, 0);
    check("lead-ins: a copied section keeps it", copied.ok && copied.markerId != song.chorus && LeadIns::get(edit, copied.markerId) == leadIn);
    const auto moved = ArrangementController::moveSection(edit, song.project(), song.chorus, 0);
    check("lead-ins: a moved section keeps it", moved.ok && LeadIns::get(edit, song.chorus) == leadIn
                                                    && ! LeadIns::get(edit, song.bridge).has(Part::stop));
    um.undo();
    const auto split = ArrangementController::splitSection(edit, song.project(), song.chorus, 24.0);
    check("lead-ins: the second half of a split section has none", split.ok && LeadIns::get(edit, split.markerId).isEmpty()
                                                                        && LeadIns::get(edit, song.chorus) == leadIn);

    // What a damaged song may hold.
    auto* marker = MarkerController::findMarker(edit, song.bridge);
    for (const auto& bad : { juce::var("nonsense"), juce::var(-4.0), juce::var(std::numeric_limits<double>::quiet_NaN()),
                             juce::var(std::numeric_limits<double>::infinity()), juce::var(1.0e12) }) {
        marker->state.setProperty("kantusLeadRoll", bad, nullptr);
        marker->state.setProperty("kantusLeadStop", bad, nullptr);
        marker->state.setProperty("kantusLeadLevel", bad, nullptr);
        marker->state.setProperty("kantusLeadThrough", "x 0 -1 99999 " + bad.toString(), nullptr);
        const auto read = LeadIns::get(edit, song.bridge);
        const auto layouts = LeadIns::layOut(edit);
        const auto hits = LeadInPlayback::makeHits(edit, kRate);
        check("lead-ins: a damaged one does no harm (" + bad.toString() + ")",
              read[Part::roll] >= 0.0 && read[Part::roll] <= LeadIns::kLongestBeats && std::isfinite(read.levelDb) && hits.size() < 5000
                  && std::all_of(layouts.begin(), layouts.end(), [](const auto& one) { return one.stop < one.target && one.sweep < one.target; }));
    }
}

void testLayout(const CheckFn& check)
{
    Song song;
    auto& edit = song.edit();
    using Part = LeadInPart;

    song.lead(song.chorus, { { Part::roll, 8.0 }, { Part::sweep, 8.0 }, { Part::stop, 1.0 }, { Part::tape, 1.0 } });
    auto layouts = LeadIns::layOut(edit);
    const auto near = [](double a, double b) { return std::abs(a - b) < 1.0e-6; };
    check("lead-ins: two bars with a stop at the end are two bars together, and a tape stop comes before the stop",
          layouts.size() == 1 && near(layouts[0].target, 8.0) && near(layouts[0].stop, 7.5) && near(layouts[0].sweep, 4.0)
              && near(layouts[0].tape, 7.0));

    const auto& roll = layouts[0].roll;
    bool faster = true, louder = true;
    for (std::size_t i = 2; i < roll.size(); ++i)
        faster = faster && roll[i].seconds - roll[i - 1].seconds <= roll[i - 1].seconds - roll[i - 2].seconds + 1.0e-6;
    for (std::size_t i = 8; i < roll.size(); ++i)
        louder = louder && roll[i].strength > roll[i - 8].strength;
    check("lead-ins: the roll starts on the bar, speeds up and grows (" + juce::String(static_cast<int>(roll.size())) + " strokes)",
          roll.size() == 12 && near(roll.front().seconds, 4.0) && faster && louder && roll.back().seconds < 7.5);

    song.lead(song.chorus, { { Part::roll, 8.0 } });
    layouts = LeadIns::layOut(edit);
    double closest = 1.0;
    for (std::size_t i = 1; i < layouts[0].roll.size(); ++i)
        closest = std::min(closest, layouts[0].roll[i].seconds - layouts[0].roll[i - 1].seconds);
    check("lead-ins: no roll is faster than two hands (" + juce::String(1000.0 * closest, 1) + " ms)", closest > 0.054 && layouts[0].roll.size() == 20);

    // It reaches back no further than the start of the song, or than the section before that has one.
    song.lead(song.chorus, { { Part::sweep, 64.0 } });
    song.lead(song.bridge, { { Part::sweep, 32.0 } });
    layouts = LeadIns::layOut(edit);
    check("lead-ins: they never overlap", layouts.size() == 2 && near(layouts[0].sweep, 0.0) && near(layouts[1].sweep, 8.0));

    // The tempo and the meter are the song's.
    edit.tempoSequence.getTempo(0)->setBpm(60.0);
    song.lead(song.chorus, { { Part::stop, 1.0 } });
    layouts = LeadIns::layOut(edit);
    check("lead-ins: they follow the tempo", near(layouts[0].target, 16.0) && near(layouts[0].stop, 15.0));

    edit.tempoSequence.getTimeSig(0)->setStringTimeSig("3/4");
    check("lead-ins: a bar of three is three beats", near(LeadIns::usualBeats(edit, song.bridge, Part::roll), 6.0)
                                                         && LeadIns::lengthsFor(edit, song.bridge, Part::stop) == std::vector<double> { 1.0, 2.0, 3.0 }
                                                         && LeadIns::lengthInWords(edit, song.bridge, 3.0) == "1 bar");
    edit.tempoSequence.getTimeSig(0)->setStringTimeSig("6/8");
    check("lead-ins: in 6/8 a stop is a dotted beat", near(LeadIns::usualBeats(edit, song.bridge, Part::stop), 3.0)
                                                          && near(LeadIns::usualBeats(edit, song.bridge, Part::swell), 12.0));
}

void testRenders(const CheckFn& check)
{
    using Part = LeadInPart;
    Song song(2);
    auto& edit = song.edit();
    const RenderTracks guitar(juce::Array<te::EditItemID> { song.tracks[0]->itemID });
    const auto plain = song.render(RenderTracks::wholeSong(), true);
    check("lead-ins: the song plays its tone (" + juce::String(Song::peak(plain, 15.0, 16.0), 3) + ")", Song::peak(plain, 15.0, 16.0) > 0.2f);

    song.lead(song.chorus, { { Part::stop, 1.0 } });
    auto mix = song.render(RenderTracks::wholeSong(), true);
    check("lead-ins: the whole band stops for the beat before the chorus",
          Song::peak(mix, 15.05, 15.9) < 1.0e-4f && Song::peak(mix, 14.0, 14.9) > 0.2f && Song::peak(mix, 16.0, 17.0) > 0.2f);
    double worst = 0.0;
    for (int i = 16 * kBeat; i < 40 * kBeat; ++i)
        worst = std::max(worst, std::abs(static_cast<double>(mix.getSample(0, i)) - plain.getSample(0, i)));
    check("lead-ins: from the chorus on the song is as it was (" + juce::String(worst, 7) + ")", worst < 1.0e-4);

    auto leadIn = LeadIns::get(edit, song.chorus);
    leadIn.playsThrough = { song.tracks[1]->itemID };
    LeadIns::set(edit, song.chorus, leadIn);
    mix = song.render(RenderTracks::wholeSong(), true);
    const float through = Song::peak(mix, 15.1, 15.9), both = Song::peak(plain, 15.1, 15.9);
    check("lead-ins: a track that plays on is heard alone (" + juce::String(through / both, 2) + " of both)",
          through > 0.4f * both && through < 0.6f * both);

    // A render that isn't the song itself has none: it would be played through the stage again.
    const auto bare = song.render(guitar, false);
    check("lead-ins: a part that is rendered for the song's own use has none", Song::peak(bare, 15.1, 15.9) > 0.1f);

    leadIn.playsThrough.clear();
    leadIn[Part::sweep] = 8.0;
    LeadIns::set(edit, song.chorus, leadIn);
    const auto live = song.render(RenderTracks::wholeSong(), true);
    FreezeController freeze(edit);
    juce::String error;
    const bool frozen = freeze.freezeTrack(*song.tracks[0], true, false, &error);
    check("lead-ins: a track with one can be frozen (" + error + ")", frozen);
    const auto afterwards = song.render(RenderTracks::wholeSong(), true);
    // A frozen file has the sound card's rate, so it is a hair off anywhere in the song. In a lead-in it's no more than that.
    const auto off = [&](double fromBeat, double toBeat) {
        double most = 0.0;
        for (int i = static_cast<int>(fromBeat * kBeat); i < static_cast<int>(toBeat * kBeat); ++i)
            most = std::max(most, std::abs(static_cast<double>(live.getSample(0, i)) - afterwards.getSample(0, i)));
        return most;
    };
    check("lead-ins: a frozen track goes through them once, not twice (" + juce::String(off(8.0, 16.0), 4) + ", elsewhere "
              + juce::String(off(0.0, 8.0), 4) + ")",
          off(0.0, 8.0) < 0.02 && off(8.0, 16.0) < off(0.0, 8.0) + 0.002);
    freeze.unfreezeTrack(*song.tracks[0]);
}

/** A reverb on a bus isn't stopped: its tail hangs over the silence, as an engineer would have it. */
void testReverbTail(const CheckFn& check)
{
    Song song(1);
    auto& edit = song.edit();
    auto* bus = song.project().addAudioTrack("Reverb");
    if (auto aux = edit.getPluginCache().createNewPlugin(te::AuxReturnPlugin::xmlTypeName, {}))
        bus->pluginList.insertPlugin(aux, 0, nullptr);
    if (auto reverb = edit.getPluginCache().createNewPlugin(te::ReverbPlugin::xmlTypeName, {}))
        bus->pluginList.insertPlugin(reverb, 1, nullptr);
    song.project().addSend(*song.tracks[0], 0, 0.0f);
    song.lead(song.chorus, { { LeadInPart::stop, 2.0 } });

    const auto mix = song.render(RenderTracks::wholeSong(), true);
    const auto dry = [&] {
        bus->setMute(true);
        return song.render(RenderTracks::wholeSong(), true);
    }();
    const float early = Song::peak(mix, 14.05, 14.5), late = Song::peak(mix, 15.4, 15.9);
    check("lead-ins: a reverb on a bus rings into the stop and dies away (" + juce::String(juce::Decibels::gainToDecibels(early), 1) + ", then "
              + juce::String(juce::Decibels::gainToDecibels(late), 1) + " dB)",
          early > 0.003f && late < 0.7f * early && Song::peak(dry, 14.05, 15.9) < 1.0e-4f);
}

void testBuildUp(const CheckFn& check)
{
    using Part = LeadInPart;
    for (const bool sampled : { true, false }) {
        juce::TemporaryFile nowhere(juce::String {});
        nowhere.getFile().createDirectory();
        if (sampled && ! PatchLibrary::contentRoot().getChildFile("SFZ/Orchestral/VSCO2/Percussion").isDirectory())
            continue;
        if (! sampled)
            PatchLibrary::setContentRootForTests(nowhere.getFile());

        // The first one reads the sounds, on the message thread; the song waits for that.
        const auto started = juce::Time::getMillisecondCounterHiRes();
        {
            Song first;
            first.lead(first.chorus, { { Part::roll, 16.0 }, { Part::swell, 16.0 } });
            const auto hits = LeadInPlayback::makeHits(first.edit(), sampled ? 96000.0 : 88200.0);
            check("lead-ins: the first one is ready soon (" + juce::String(juce::Time::getMillisecondCounterHiRes() - started, 0) + " ms with the song)",
                  hits.size() > 10);
        }

        const juce::String kind = sampled ? "with the sampled drum" : "with the drum Kantus makes";
        Song song(1, 60.0);
        for (auto* track : song.tracks)
            track->getVolumePlugin()->setVolumeDb(-60.0f);
        song.lead(song.chorus, { { Part::roll, 8.0 } });
        const auto roll = song.render(RenderTracks::wholeSong(), true);
        song.lead(song.chorus, { { Part::swell, 8.0 } });
        const auto swell = song.render(RenderTracks::wholeSong(), true);

        const float rollEarly = Song::peak(roll, 8.0, 10.0), rollLate = Song::peak(roll, 14.0, 16.0);
        check("lead-ins: a roll grows, " + kind + " (" + juce::String(juce::Decibels::gainToDecibels(rollEarly), 1) + " to "
                  + juce::String(juce::Decibels::gainToDecibels(rollLate), 1) + " dB)",
              Song::peak(roll, 7.0, 7.95) < 0.002f && rollEarly > 0.005f && rollLate > 4.0f * rollEarly && rollLate < 0.6f);
        const float swellEarly = Song::peak(swell, 8.0, 10.0), swellTop = Song::peak(swell, 15.0, 16.5);
        check("lead-ins: a cymbal swells into the chorus and rings, " + kind + " (" + juce::String(juce::Decibels::gainToDecibels(swellEarly), 1)
                  + " to " + juce::String(juce::Decibels::gainToDecibels(swellTop), 1) + " dB)",
              Song::peak(swell, 7.0, 7.95) < 0.002f && swellTop > 6.0f * swellEarly && swellTop < 0.6f && Song::peak(swell, 17.0, 18.0) > 0.01f
                  && Song::peak(swell, 28.0, 30.0) < 0.002f);

        song.lead(song.chorus, { { Part::roll, 8.0 }, { Part::swell, 8.0 }, { Part::stop, 1.0 } });
        const auto cut = song.render(RenderTracks::wholeSong(), true);
        check("lead-ins: a stop cuts both off, " + kind, Song::peak(cut, 15.05, 15.95) < 1.0e-4f && Song::peak(cut, 14.0, 14.9) > 0.05f);

        // Stems: they are on no track, so they get one of their own.
        const auto folder = nowhere.getFile().getSiblingFile("kantus-lead-in-stems-" + juce::Uuid().toString());
        ExportSettings settings;
        settings.stems = true;
        settings.format = ExportSettings::Format::wav;
        settings.sampleRate = kRate;
        const auto stems = ExportController(song.edit()).exportStems(folder, settings);
        juce::AudioBuffer<float> stem;
        double rate = 0.0;
        const bool hasStem = ! stems.files.empty() && stems.files.back().getFileName().contains("Lead-ins")
                             && readWav(stems.files.back(), stem, rate) && stem.getNumSamples() >= 16 * kBeat;
        juce::StringArray names;
        for (const auto& written : stems.files)
            names.add(written.getFileName());
        check("lead-ins: the stems have them too (" + stems.error + names.joinIntoString(", ") + ", "
                  + juce::String(hasStem ? Song::peak(stem, 14.0, 14.9) : 0.0f, 3) + ")",
              stems.success && stems.files.size() == 2 && hasStem && Song::peak(stem, 14.0, 14.9) > 0.05f
                  && Song::peak(stem, 15.05, 15.95) < 1.0e-4f);
        folder.deleteRecursively();
        nowhere.getFile().deleteRecursively();
        PatchLibrary::setContentRootForTests({});
    }
}

//==============================================================================
/** Plays the song block by block, as a sound card would. */
struct Player {
    Song& song;
    juce::AudioBuffer<float> heard { 2, 0 };
    bool ok = false;
    static constexpr int kBlock = 480;

    explicit Player(Song& s) : song(s)
    {
        juce::String error;
        song.edit().clickTrackEnabled = false;
        ok = song.session.startHostedAudio(kRate, kBlock, &error);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
    }

    ~Player() { song.session.stopHostedAudio(); }

    void start(double beat)
    {
        song.edit().getTransport().setPosition(te::TimePosition::fromSeconds(beat / 2.0));
        song.edit().getTransport().play(false);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    }

    /** Appends what comes out while this many beats go by; `at` in the middle, if given. */
    void run(double beats, double actionAt = -1.0, const std::function<void()>& action = {})
    {
        const int blocks = static_cast<int>(beats * kBeat / kBlock);
        const int from = heard.getNumSamples();
        heard.setSize(2, from + blocks * kBlock, true, true);
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        for (int i = 0; i < blocks; ++i) {
            if (action && i == static_cast<int>(actionAt * kBeat / kBlock))
                action();
            buffer.clear();
            midi.clear();
            song.session.processHostedBlock(buffer, midi);
            for (int ch = 0; ch < 2; ++ch)
                heard.copyFrom(ch, from + i * kBlock, buffer, ch, 0, kBlock);
            if (i % 4 == 0)
                juce::MessageManager::getInstance()->runDispatchLoopUntil(1);
        }
    }

    /** How much of the last `beats` was silent, in beats. */
    double silentBeats(double fromBeat, double toBeat) const
    {
        int silent = 0;
        const int first = static_cast<int>(fromBeat * kBeat) / 240, last = std::min(static_cast<int>(toBeat * kBeat), heard.getNumSamples()) / 240;
        for (int i = first; i < last; ++i)
            silent += heard.getMagnitude(i * 240, 240) < 0.002f ? 1 : 0;
        return silent * 240.0 / kBeat;
    }
};

void testLive(const CheckFn& check)
{
    using Part = LeadInPart;
    {
        Song song;
        Player player(song);
        check("lead-ins: the test's sound card runs", player.ok);
        if (! player.ok)
            return;

        // Set while the song plays: the next time round it's there, without stopping anything.
        player.start(10.0);
        player.run(8.0, 1.0, [&song] { song.lead(song.chorus, { { Part::stop, 1.0 } }); });
        const double silent = player.silentBeats(1.0, 8.0);
        check("lead-ins: one set while the song plays is heard at once (" + juce::String(silent, 2) + " beats of silence)", silent > 0.85 && silent < 1.05);

        // The section moves two beats later, still playing.
        // (The transport reads the play head again a moment after a jump, and only then knows it has moved.)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(300);
        song.edit().getTransport().setPosition(te::TimePosition::fromSeconds(5.0));
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
        player.heard.setSize(2, 0);
        juce::String places;
        player.run(9.0, 1.0, [&] {
            places << song.edit().getTransport().getPosition().inSeconds() * 2.0 << (song.edit().getTransport().isPlaying() ? " playing" : " stopped");
            const auto moved = MarkerController::move(song.edit(), song.chorus, 18.0);
            places << ", " << moved.message << " " << song.edit().tempoSequence.toBeats(MarkerController::findMarker(song.edit(), song.chorus)->getPosition().getStart()).inBeats();
        });
        places << ", " << song.edit().getTransport().getPosition().inSeconds() * 2.0;
        check("lead-ins: it goes where its section goes (" + juce::String(player.silentBeats(1.0, 6.3), 2) + ", " + juce::String(player.silentBeats(6.3, 9.0), 2) + "; " + places + ")",
              player.silentBeats(1.0, 6.3) < 0.05 && player.silentBeats(6.3, 9.0) > 0.85);
        song.session.stop();
    }

    // A limiter looks ahead, so its sound comes late. With the chorus in a cycle, the end of each lap must
    // not fall into the stop before the chorus.
    {
        Song song;
        song.lead(song.chorus, { { Part::stop, 1.0 } });
        auto& host = song.session.getPluginHostManager();
        const auto limiter = host.insertBuiltInOnTrack(*song.tracks[0], MasterLimiterPlugin::xmlTypeName);
        const double late = limiter != nullptr ? limiter->getLatencySeconds() : 0.0;
        song.session.setCycleRangeBeats(16.0, 20.0);
        song.session.setCycleEnabled(true);
        Player player(song);
        player.start(16.0);
        player.run(15.0);
        const double silent = player.silentBeats(0.5, 15.0);
        check("lead-ins: a cycle after a stop has no hole in it (" + juce::String(1000.0 * late, 1) + " ms late, " + juce::String(silent, 3) + " beats)",
              limiter != nullptr && late > 0.0 && silent < 0.001);
        song.session.stop();
    }

    // Something else in the song changes while the cymbal swells: it goes on as if nothing had happened.
    {
        std::array<juce::AudioBuffer<float>, 2> heard;
        for (const bool changes : { false, true }) {
            Song song;
            song.tracks[0]->setMute(true); // only the cymbal
            song.lead(song.chorus, { { Part::swell, 8.0 } });
            Player player(song);
            player.start(12.0);
            player.run(5.0, 2.0, [&] {
                if (changes)
                    song.edit().restartPlayback();
            });
            heard[changes ? 1 : 0] = player.heard;
            song.session.stop();
        }
        const int length = std::min(heard[0].getNumSamples(), heard[1].getNumSamples());
        float apart = 0.0f;
        for (int i = 0; i < length; ++i)
            apart = std::max(apart, std::abs(heard[0].getSample(0, i) - heard[1].getSample(0, i)));
        const float loudest = heard[0].getMagnitude(0, length);
        check("lead-ins: a swell goes on without a dip when the song is changed (" + juce::String(apart, 5) + " of " + juce::String(loudest, 3) + ")",
              length > 4 * kBeat && loudest > 0.02f && apart < 0.02f * loudest);
    }

    // Stopped, the stage lets everything through.
    {
        Song song;
        song.lead(song.chorus, { { Part::roll, 8.0 }, { Part::swell, 8.0 }, { Part::stop, 1.0 } });
        Player player(song);
        player.start(13.0);
        player.run(1.0);
        song.session.stop();
        player.run(2.0);
        check("lead-ins: a stopped song is silent, roll and swell too", player.silentBeats(1.5, 3.0) > 1.45);
    }
}

void testCommand(const CheckFn& check)
{
    Song song(2);
    CommandService service(song.session);
    const auto run = [&](const juce::String& args) {
        return service.execute("section.leadIn", juce::JSON::parse(args.replace("CHORUS", juce::String(song.chorus))
                                                                     .replace("VERSE", juce::String(song.verse))
                                                                     .replace("VOCALS", song.tracks[1]->itemID.toString())));
    };
    auto result = run(R"({"markerId": CHORUS, "buildUp": -1, "stop": -1, "playsThrough": ["VOCALS"]})");
    check("lead-ins: the command sets one (" + result.readback.getProperty("leadIn", {}).toString() + ")",
          result.status == "applied_verified"
              && result.readback.getProperty("leadIn", {}).toString()
                     == "Snare roll, filter sweep and cymbal swell over 2 bars, then a stop for 1 beat, while Vocals play on");
    result = run(R"({"markerId": CHORUS, "buildUp": 0})");
    check("lead-ins: it takes parts off and leaves the others", LeadIns::describe(song.edit(), song.chorus) == "Stop for 1 beat, while Vocals play on");
    result = service.execute("section.list", juce::JSON::parse("{}"));
    check("lead-ins: the list of sections says so", juce::JSON::toString(result.readback).contains("Stop for 1 beat"));
    check("lead-ins: the start of the song is refused", run(R"({"markerId": VERSE, "stop": 1})").status.startsWith("rejected"));
    check("lead-ins: so is a track that isn't there", run(R"({"markerId": CHORUS, "playsThrough": ["7"]})").status.startsWith("rejected"));
    run(R"({"markerId": CHORUS, "stop": 0})");
    check("lead-ins: nothing left is nothing kept", ! LeadIns::hasAny(song.edit()) && LeadIns::get(song.edit(), song.chorus).playsThrough.empty());
}

//==============================================================================
/** The items of a menu and its submenus: "Snare Roll > 2 Bars", with a tick or greyed out as shown. */
juce::StringArray itemsOf(const juce::PopupMenu& menu, const juce::String& before = {})
{
    juce::StringArray items;
    juce::PopupMenu::MenuItemIterator it(menu);
    while (it.next()) {
        const auto& item = it.getItem();
        if (item.isSeparator)
            continue;
        items.add(before + item.text + (item.isTicked ? " (on)" : "") + (item.isEnabled ? "" : " (off)"));
        if (item.subMenu != nullptr)
            items.addArray(itemsOf(*item.subMenu, before + item.text + " > "));
    }
    return items;
}

int idOfItem(const juce::PopupMenu& menu, const juce::String& path)
{
    juce::PopupMenu::MenuItemIterator it(menu);
    while (it.next()) {
        const auto& item = it.getItem();
        if (item.text == path)
            return item.itemID;
        if (item.subMenu != nullptr && path.startsWith(item.text + " > "))
            return idOfItem(*item.subMenu, path.fromFirstOccurrenceOf(" > ", false, false));
    }
    return 0;
}

void testMenu(const CheckFn& check)
{
    Song song(3);
    auto& edit = song.edit();
    const auto pick = [&](const juce::String& path) {
        const int id = idOfItem(LeadInMenu::build(edit, song.chorus), path);
        LeadInMenu::choose(edit, song.chorus, id);
        return id == 0 ? "no item " + path : LeadIns::describe(edit, song.chorus);
    };
    const auto shows = [&](const juce::String& item) { return itemsOf(LeadInMenu::build(edit, song.chorus)).contains(item); };

    const auto fresh = itemsOf(LeadInMenu::build(edit, song.chorus));
    check("lead-ins: an empty menu offers everything but what needs one (" + fresh.joinIntoString(", ") + ")",
          fresh.contains("Build Up") && fresh.contains("Snare Roll > 2 Bars") && fresh.contains("Snare Roll > None (on)") && fresh.contains("Stop > 1 Beat")
              && fresh.contains("Hear It (off)") && fresh.contains("Remove Lead-In (off)") && fresh.contains("Louder Roll and Swell (off)")
              && fresh.contains("Tracks That Play On (off)"));

    struct Step {
        const char* path;
        const char* wanted;
    };
    for (const auto& [path, wanted] : std::vector<Step> {
             { "Build Up", "Snare roll, filter sweep and cymbal swell over 2 bars" },
             { "Build Up > 4 Bars", "Snare roll, filter sweep and cymbal swell over 4 bars" },
             { "Filter Sweep", "Snare roll and cymbal swell over 4 bars" },
             { "Snare Roll > 1 Bar", "Snare roll over 1 bar, cymbal swell over 4 bars" },
             { "Cymbal Swell > None", "Snare roll over 1 bar" },
             { "Stop", "Snare roll over 1 bar, then a stop for 1 beat" },
             { "Stop > 2 Beats", "Snare roll over 1 bar, then a stop for 2 beats" },
             { "Tracks That Play On > Vocals", "Snare roll over 1 bar, then a stop for 2 beats, while Vocals play on" },
             { "Tracks That Play On > Vocals", "Snare roll over 1 bar, then a stop for 2 beats" },
             { "Stop", "Snare roll over 1 bar" },
             { "Tape Stop", "Snare roll over 1 bar, tape stop over 2 beats" },
             { "Remove Lead-In", "" } }) {
        const auto got = pick(path);
        check("lead-ins: the menu's " + juce::String(path) + " (" + got + ")", got == wanted);
    }

    pick("Build Up");
    check("lead-ins: what is on is ticked", shows("Build Up (on)") && shows("Build Up > 2 Bars (on)") && shows("Filter Sweep (on)")
                                                && shows("Stop") && shows("Hear It") && shows("Remove Lead-In"));
    for (int i = 0; i < 9; ++i)
        pick("Louder Roll and Swell");
    check("lead-ins: louder has an end", LeadIns::get(edit, song.chorus).levelDb <= 12.0 && shows("Louder Roll and Swell (off)"));
    for (int i = 0; i < 12; ++i)
        pick("Softer Roll and Swell");
    check("lead-ins: softer too", LeadIns::get(edit, song.chorus).levelDb >= -24.0 && shows("Softer Roll and Swell (off)"));
    check("lead-ins: Hear It starts a bar before it", std::abs(LeadInMenu::hearFrom(edit, song.chorus) - 4.0) < 1.0e-6
                                                          && LeadInMenu::hearFrom(edit, song.bridge) < 0.0);

    auto odd = LeadIns::get(edit, song.chorus);
    odd[LeadInPart::roll] = 5.0;
    LeadIns::set(edit, song.chorus, odd);
    check("lead-ins: a length that isn't in the menu is shown all the same", shows("Snare Roll > 5 Beats (on) (off)"));
}

/** The lane above the tracks, and the Sections tab. */
void testViews(const CheckFn& check)
{
    Song song(2);
    auto& edit = song.edit();
    NormaLookAndFeel laf;
    ArrangeTimelineComponent lane(edit, song.project(), laf);
    MarkerController::setGlobalTracksVisible(edit, true);
    lane.setSize(1200, 700);
    lane.refreshFromEdit();
    lane.resized();

    check("lead-ins: a section without one shows nothing in the lane", lane.getLeadInBounds(song.chorus).isEmpty());
    const auto items = itemsOf(lane.buildArrangementSectionMenuForTest(song.chorus));
    check("lead-ins: a section's menu has them", items.contains("Lead-In") && items.contains("Lead-In > Build Up > 4 Bars"));
    const auto first = itemsOf(lane.buildArrangementSectionMenuForTest(song.verse));
    check("lead-ins: the first section's menu says there is nothing before it", first.contains("Lead-In (off)"));

    lane.handleArrangementSectionMenuResultForTest(song.chorus, idOfItem(lane.buildArrangementSectionMenuForTest(song.chorus), "Lead-In > Build Up"));
    lane.handleArrangementSectionMenuResultForTest(song.chorus, idOfItem(lane.buildArrangementSectionMenuForTest(song.chorus), "Lead-In > Stop"));
    const auto drawn = lane.getLeadInBounds(song.chorus), chorus = lane.getArrangementSectionBoundsForTest(song.chorus);
    check("lead-ins: it is drawn right before its section (" + drawn.toString() + " | " + chorus.toString() + ")",
          drawn.getWidth() > 20 && std::abs(drawn.getRight() - chorus.getX()) <= 2);
    check("lead-ins: the mouse over it is told what it is (" + lane.getTooltipAt(drawn.getCentre()) + ")",
          lane.getTooltipAt(drawn.getCentre()) == "Into Chorus: Snare roll, filter sweep and cymbal swell over 2 bars, then a stop for 1 beat"
              && lane.getTooltipAt(chorus.getCentre()).isEmpty());
    double heardFrom = -1.0;
    lane.onPlayFrom = [&](double beat) { heardFrom = beat; };
    lane.handleArrangementSectionMenuResultForTest(song.chorus, LeadInMenu::kHearId);
    check("lead-ins: Hear It plays from before it (" + juce::String(heardFrom) + ")", heardFrom >= 0.0 && heardFrom <= 4.0);
    lane.createComponentSnapshot(lane.getLocalBounds());
    edit.getUndoManager().undo();
    edit.getUndoManager().undo();
    check("lead-ins: Undo takes it out of the lane", lane.getLeadInBounds(song.chorus).isEmpty());

    komites::SectionBandView tab(song.session, laf);
    tab.setSize(900, 600);
    const auto standAt = [&](double beat) {
        edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)));
        juce::MessageManager::getInstance()->runDispatchLoopUntil(320);
        tab.refreshForTesting();
    };
    standAt(18.0);
    check("lead-ins: the Sections tab offers one", tab.getLeadInObstacleForTesting().isEmpty() && ! tab.getLeadInLineForTesting().contains("Snare"));
    tab.chooseLeadInForTesting(idOfItem(LeadInMenu::build(edit, song.chorus), "Snare Roll"));
    tab.refreshForTesting();
    check("lead-ins: and then says what leads in (" + tab.getLeadInLineForTesting() + ")",
          tab.getLeadInLineForTesting() == "Lead-in: snare roll over 2 bars" && LeadIns::get(edit, song.chorus).has(LeadInPart::roll));
    standAt(2.0);
    check("lead-ins: the tab says why the first section has none (" + tab.getLeadInObstacleForTesting() + ")", tab.getLeadInObstacleForTesting().isNotEmpty());
}

/** Saved with the song, and told in the list of what a request changed. */
void testSaving(const CheckFn& check)
{
    Song song(2);
    auto& edit = song.edit();
    SongChangeLog log;
    const auto before = SongPicture::take(edit, song.project());
    LeadIn leadIn;
    leadIn[LeadInPart::roll] = 8.0;
    leadIn[LeadInPart::stop] = 1.0;
    leadIn.levelDb = -6.0;
    leadIn.playsThrough = { song.tracks[1]->itemID };
    LeadIns::set(edit, song.chorus, leadIn);
    const auto after = SongPicture::take(edit, song.project());
    log.add(before, after);
    const auto told = log.describe(after);
    check("lead-ins: the list of changes names it (" + (told.empty() ? juce::String() : told[0].text) + ")",
          told.size() == 1 && told[0].text == "Before Chorus: snare roll over 2 bars, then a stop for 1 beat, while Vocals play on"
              && std::abs(told[0].endBeat - 16.0) < 0.01 && std::abs(told[0].startBeat - 8.0) < 0.01);
    LeadIns::set(edit, song.chorus, {});
    const auto off = SongPicture::take(edit, song.project());
    check("lead-ins: one that was taken back isn't told", [&] {
        log.add(after, off);
        return log.describe(off).empty();
    }());
    SongChangeLog removal;
    removal.add(after, off);
    const auto gone = removal.describe(off);
    check("lead-ins: a removed one is", gone.size() == 1 && gone[0].text == "Nothing leads into Chorus any more");

    LeadIns::set(edit, song.chorus, leadIn);
    const auto folder = juce::File::createTempFile("leadin");
    check("lead-ins: the song is saved", song.project().saveProjectBundle(folder));
    AudioSession other { false };
    const auto loaded = other.getProjectController().loadProjectBundle(folder);
    int found = 0;
    if (loaded != nullptr)
        for (const auto& marker : MarkerController::getSectionMarkers(*loaded))
            if (marker.name == "Chorus" && LeadIns::get(*loaded, marker.markerId) == leadIn)
                ++found;
    check("lead-ins: opened again it is the same, down to who plays on", found == 1);
    folder.deleteRecursively();
}

/** Every phrase is done to the song, compared by what then leads into the chorus and the bridge, and undone. */
void testWords(const CheckFn& check)
{
    Song song(3);
    auto& edit = song.edit();
    edit.getUndoManager().clearUndoHistory(); // so that undoing a phrase leaves the song
    const auto after = [&](const juce::String& words, juce::String* said = nullptr) {
        const auto facts = SongFacts::of(song.session, {});
        const auto request = PlainRequest::understand(words, facts);
        if (said != nullptr)
            *said = request.has_value() ? request->says : juce::String();
        if (! request.has_value())
            return juce::String("(not plain)");
        if (request->nothingToDo)
            return request->says;
        if (request->steps.front().isMenuCommand)
            return "(" + request->says + ")";
        const auto problem = request->run(song.session, {});
        if (problem.isNotEmpty())
            return "(problem) " + problem;
        juce::StringArray parts;
        for (const int section : { song.verse, song.chorus, song.bridge })
            if (const auto text = LeadIns::describe(edit, section); text.isNotEmpty())
                parts.add((section == song.chorus ? "C: " : section == song.bridge ? "B: " : "V: ") + text);
        return parts.isEmpty() ? "(" + request->says + ")" : parts.joinIntoString("; ");
    };

    const juce::String build = "Snare roll, filter sweep and cymbal swell over 2 bars", stop = "Stop for 1 beat";
    struct Case {
        const char* words;
        juce::String wanted;
    };
    const std::vector<Case> cases {
        { "build up to the chorus", "C: " + build },
        { "Build up into the chorus.", "C: " + build },
        { "add a build up before the chorus", "C: " + build },
        { "add a buildup before the chorus", "C: " + build },
        { "build-up into the bridge please", "B: " + build },
        { "add a transition into the chorus", "C: " + build },
        { "build tension before the chorus", "C: " + build },
        { "lead into the chorus", "C: " + build },
        { "the chorus needs a build up", "C: " + build },
        { "a 4 bar build up into the chorus", "C: Snare roll, filter sweep and cymbal swell over 4 bars" },
        { "add a build up of one bar before the bridge", "B: Snare roll, filter sweep and cymbal swell over 1 bar" },
        { "build up to every section", "C: " + build + "; B: " + build },
        { "build up to the chorus with a snare roll", "C: Snare roll over 2 bars" },
        { "build up to the chorus with a snare roll and a riser", "C: Snare roll and cymbal swell over 2 bars" },
        { "add tension before the bridge", "B: " + build },
        { "undo the build up", "There is no build up before any section." },
        { "add a riser before the chorus", "C: Cymbal swell over 2 bars" },
        { "add a riser", "C: Cymbal swell over 2 bars" },
        { "add a noise riser into the bridge", "B: Cymbal swell over 2 bars" },
        { "a reverse cymbal into the chorus", "C: Cymbal swell over 2 bars" },
        { "add a snare roll before the chorus", "C: Snare roll over 2 bars" },
        { "one bar drum roll into the chorus", "C: Snare roll over 1 bar" },
        { "lead into the chorus with a snare roll", "C: Snare roll over 2 bars" },
        { "sweep the filter up into the chorus", "C: Filter sweep over 2 bars" },
        { "filter everything out before the chorus", "C: Filter sweep over 2 bars" },
        { "cut the lows before the chorus", "C: Filter sweep over 2 bars" },
        { "stop before the chorus", "C: " + stop },
        { "stop everything for a beat before the chorus", "C: " + stop },
        { "stop everything before the chorus for two beats", "C: Stop for 2 beats" },
        { "drop everything out before the chorus", "C: " + stop },
        { "drop everything for one beat before the chorus", "C: " + stop },
        { "one beat of silence before the chorus", "C: " + stop },
        { "half a beat of silence before the chorus", "C: Stop for half a beat" },
        { "a full stop before the bridge", "B: " + stop },
        { "add a pause before the chorus", "C: " + stop },
        { "right before the chorus stop for a beat", "C: " + stop },
        { "the band stops before the chorus", "C: " + stop },
        { "make everything stop before the chorus", "C: " + stop },
        { "stop on the last beat of the verse", "C: " + stop },
        { "stop everything on the last two beats of the verse", "C: Stop for 2 beats" },
        { "stop everything except the vocals before the chorus", "C: " + stop + ", while Vocals play on" },
        { "stop everything before the chorus except the vocals", "C: " + stop + ", while Vocals play on" },
        { "stop everything but the vocals for two beats before the chorus", "C: Stop for 2 beats, while Vocals play on" },
        { "stop before the chorus while the vocals and the bass keep going", "C: " + stop + ", while Vocals and Bass play on" },
        { "tape stop before the chorus", "C: Tape stop over 2 beats" },
        { "a one bar tape stop into the bridge", "B: Tape stop over 1 bar" },
        { "let the chorus drop", "C: " + build + ", then a stop for 1 beat" },
        { "a snare roll and a stop before the chorus", "C: Snare roll over 2 bars, then a stop for 1 beat" },
        { "a 4 bar riser and a 2 beat stop before the chorus", "C: Cymbal swell over 4 bars, then a stop for 2 beats" },
        { "stop before bar 5", "C: " + stop },
        { "stop before the verse", "The song starts with Verse, so nothing can lead into it." },
        { "tape stop at the end", "Nothing comes after the end of the song, so nothing can lead there. Try \"fade out at the end\"." },
        { "stop before bar 7", "No section starts at bar 7, and it is always a section that something leads into. Try \"start the chorus at bar 7\" first." },
        { "stop before the outro", "There is no Outro in the song yet. Try \"add an outro\"." },
        { "build up to the drop", "There is no Drop in the song yet. Try \"add a drop\"." },
        { "stop everything but the piano before the chorus", "There is no piano in the song yet. Try \"add a piano\"." },
        { "remove the snare roll before the chorus", "There is no snare roll before the Chorus." },
        { "lead up to the bridge", "B: " + build },
        { "take a breath before the chorus", "C: " + stop },
        // Not about lead-ins.
        { "add a lead to the chorus", "(not plain)" },
        { "add noise to the chorus", "(not plain)" },
        { "remove the noise before the chorus", "(not plain)" },
        { "add tension to the chorus", "(not plain)" },
        { "stop for the chorus", "(not plain)" },
        { "filter the lows in the chorus", "(not plain)" },
        { "take the last bar before the chorus out", "(not plain)" },
        { "slow down before the chorus", "(not plain)" },
        { "add a 4 bar break before the chorus", "(Make room for Break, 4 bars, before Chorus)" },
        { "make room for a build up before the chorus", "(Make room for Build up, 8 bars, before Chorus)" },
        { "add a 4 bar build up section before the chorus", "(Make room for Build up, 4 bars, before Chorus)" },
        { "make the chorus hit harder", "(not plain)" }, // nobody there plays by an energy
        { "no bass before the chorus", "(Bring Bass in at Chorus)" },
        { "stop", "(Stop)" },
        { "stop the music", "(Stop)" },
    };
    for (const auto& one : cases) {
        const auto got = after(one.words);
        const bool ok = got == one.wanted;
        check("lead-ins: \"" + juce::String(one.words) + "\"" + (ok ? juce::String() : " gave " + got + ", wanted " + one.wanted), ok);
        while (edit.getUndoManager().canUndo())
            edit.getUndoManager().undo();
    }

    after("a snare roll and a stop before the chorus");
    check("lead-ins: what is there already is said", after("stop before the chorus") == "Everything stops before the Chorus already."
                                                       && after("snare roll into the chorus") == "A snare roll leads into the Chorus already.");
    after("no stop before the chorus");
    check("lead-ins: words take a part off", LeadIns::describe(edit, song.chorus) == "Snare roll over 2 bars");
    after("add a build up before the bridge");
    after("take the lead-ins off");
    check("lead-ins: or all of them (" + LeadIns::describe(edit, song.chorus) + ")", ! LeadIns::hasAny(edit));
    juce::String said;
    after("stop everything but the vocals for two beats before the chorus", &said);
    check("lead-ins: the row says what will happen (" + said + ")", said == "Stop everything for 2 beats before Chorus, except Vocals");

    // Rests by bars, on the same song: the tone is silent there and nowhere else.
    LeadIns::set(edit, song.chorus, {});
    const RenderTracks guitar(juce::Array<te::EditItemID> { song.tracks[0]->itemID });
    const auto silentBars = [&](const juce::String& words) {
        after(words, &said);
        const auto audio = song.render(guitar, false);
        juce::StringArray bars;
        for (int bar = 0; bar < 12; ++bar)
            if (Song::peak(audio, bar * 4.0 + 0.2, bar * 4.0 + 3.8) < 0.001f)
                bars.add(juce::String(bar + 1));
        while (edit.getUndoManager().canUndo())
            edit.getUndoManager().undo();
        return bars.joinIntoString(",");
    };
    for (const auto& [words, wanted] : std::vector<std::pair<const char*, const char*>> {
             { "mute the guitar in bar 8", "8" },
             { "no guitar in bars 5 to 6", "5,6" },
             { "make the guitar come in at bar 4", "1,2,3" },
             { "no guitar until bar 3", "1,2" },
             { "drop the guitar for the last bar of the verse", "4" },
             { "cut the guitar for 2 bars", "1,2" },
             { "leave the guitar out of the last 2 bars of the chorus", "7,8" },
             { "the guitar stops for the first bar of the bridge", "9" },
             { "mute the guitar before the chorus", "4" },
             { "stop the guitar before the bridge", "8" },
             { "the guitar stops for two bars before the bridge", "7,8" } }) {
        const auto got = silentBars(words);
        check("lead-ins: \"" + juce::String(words) + "\" (" + said + (got == wanted ? juce::String() : ", silent in " + got) + ")", got == wanted);
    }
}

} // namespace

void runLeadInSelfTests(const CheckFn& check)
{
    testStage(check);
    testSounds(check);
    testModel(check);
    testLayout(check);
    testRenders(check);
    testReverbTail(check);
    testBuildUp(check);
    testCommand(check);
    testMenu(check);
    testViews(check);
    testSaving(check);
    testWords(check);
    testLive(check);
}

} // namespace kantus::tests
