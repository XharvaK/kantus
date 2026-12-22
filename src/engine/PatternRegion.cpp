#include "engine/PatternRegion.h"

#include "engine/MidiSequenceBatch.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace kantus {

namespace {

const juce::Identifier kRowIndexProp("index");
const juce::Identifier kRowLengthProp("length");
const juce::Identifier kRowRateProp("rate");
const juce::Identifier kRowNoteProp("note");
const juce::Identifier kStepIndexProp("step");
const juce::Identifier kStepVelocityProp("velocity");
const juce::Identifier kStepGateProp("gate");
const juce::Identifier kStepProbabilityProp("probability");
const juce::Identifier kStepRatchetProp("ratchet");
const juce::Identifier kStepRepeatProp("repeat");

constexpr double kMinGate = 0.05;
constexpr double kMaxGate = 2.0;
constexpr int kMinRatchet = 1;
constexpr int kMaxRatchet = 8;
constexpr int kMaxRepeat = 8;
constexpr double kMinNoteBeats = 1.0 / 64.0;
constexpr double kBeatEpsilon = 1.0e-9;

/** Deterministic per-step probability gate: each row, step, and cycle decides consistently. */
bool stepPlays(int row, int step, int cycleIndex, int probability)
{
    if (probability <= 0)
        return false;
    if (probability >= 100)
        return true;

    std::uint32_t hash = static_cast<std::uint32_t>(row) * 2654435761u
                         ^ static_cast<std::uint32_t>(step) * 2246822519u
                         ^ static_cast<std::uint32_t>(cycleIndex) * 1597334677u;
    hash ^= hash >> 13;
    hash *= 2654435761u;
    hash ^= hash >> 16;

    return (hash % 100u) < static_cast<std::uint32_t>(probability);
}

} // namespace

const juce::Identifier& PatternRegion::tagProperty()
{
    static const juce::Identifier property("kantusPattern");
    return property;
}

const juce::Identifier& PatternRegion::nodeType()
{
    static const juce::Identifier type("KANTUSPATTERN");
    return type;
}

const juce::Identifier& PatternRegion::rowType()
{
    static const juce::Identifier type("ROW");
    return type;
}

const juce::Identifier& PatternRegion::stepType()
{
    static const juce::Identifier type("STEP");
    return type;
}

bool PatternRegion::isValidRate(const juce::String& rate)
{
    return stepBeatsForRate(rate) > 0.0;
}

double PatternRegion::stepBeatsForRate(const juce::String& rate)
{
    if (rate == "1/4")
        return 1.0;
    if (rate == "1/8")
        return 0.5;
    if (rate == "1/16")
        return 0.25;
    if (rate == "1/32")
        return 0.125;

    return 0.0;
}

int PatternRegion::defaultNoteForRow(int row)
{
    return 60 + juce::jlimit(0, kRowCount - 1, row);
}

PatternRegion::Pattern PatternRegion::defaultPattern()
{
    Pattern pattern;

    for (int r = 0; r < kRowCount; ++r)
        pattern.rows[static_cast<std::size_t>(r)].note = defaultNoteForRow(r);

    return pattern;
}

PatternRegion::Pattern PatternRegion::normalised(const Pattern& pattern)
{
    Pattern result = pattern;

    for (int r = 0; r < kRowCount; ++r) {
        auto& row = result.rows[static_cast<std::size_t>(r)];
        row.length = juce::jlimit(1, kStepCount, row.length);
        row.note = row.note == kUsualNote ? defaultNoteForRow(r) : juce::jlimit(kUnusedRow, 127, row.note);

        if (! isValidRate(row.rate))
            row.rate = "1/16";

        for (auto& step : row.steps) {
            step.velocity = juce::jlimit(kMinVelocity, kMaxVelocity, step.velocity);
            step.gate = static_cast<float>(juce::jlimit(kMinGate, kMaxGate,
                                                        static_cast<double>(step.gate)));
            step.probability = juce::jlimit(0, 100, step.probability);
            step.ratchet = juce::jlimit(kMinRatchet, kMaxRatchet, step.ratchet);
            step.repeat = juce::jlimit(0, kMaxRepeat, step.repeat);
        }
    }

    return result;
}

juce::ValueTree PatternRegion::toValueTree(const Pattern& pattern)
{
    const auto clean = normalised(pattern);
    juce::ValueTree tree(nodeType());
    tree.setProperty("rowCount", kRowCount, nullptr);
    tree.setProperty("stepCount", kStepCount, nullptr);

    for (int r = 0; r < kRowCount; ++r) {
        const auto& row = clean.rows[static_cast<std::size_t>(r)];
        juce::ValueTree rowTree(rowType());
        rowTree.setProperty(kRowIndexProp, r, nullptr);
        rowTree.setProperty(kRowLengthProp, row.length, nullptr);
        rowTree.setProperty(kRowRateProp, row.rate, nullptr);
        rowTree.setProperty(kRowNoteProp, row.note, nullptr);

        for (int s = 0; s < kStepCount; ++s) {
            const auto& step = row.steps[static_cast<std::size_t>(s)];

            if (! step.enabled)
                continue;

            juce::ValueTree stepTree(stepType());
            stepTree.setProperty(kStepIndexProp, s, nullptr);
            stepTree.setProperty(kStepVelocityProp, step.velocity, nullptr);
            stepTree.setProperty(kStepGateProp, static_cast<double>(step.gate), nullptr);
            stepTree.setProperty(kStepProbabilityProp, step.probability, nullptr);
            stepTree.setProperty(kStepRatchetProp, step.ratchet, nullptr);
            stepTree.setProperty(kStepRepeatProp, step.repeat, nullptr);
            rowTree.appendChild(stepTree, nullptr);
        }

        tree.appendChild(rowTree, nullptr);
    }

    return tree;
}

PatternRegion::Pattern PatternRegion::fromValueTree(const juce::ValueTree& tree)
{
    Pattern pattern = defaultPattern();

    if (! tree.hasType(nodeType()))
        return pattern;

    for (const auto& rowTree : tree) {
        if (! rowTree.hasType(rowType()))
            continue;

        const int index = juce::jlimit(0, kRowCount - 1,
                                       static_cast<int>(rowTree.getProperty(kRowIndexProp, 0)));
        auto& row = pattern.rows[static_cast<std::size_t>(index)];
        row.length = juce::jlimit(1, kStepCount,
                                  static_cast<int>(rowTree.getProperty(kRowLengthProp, row.length)));
        const auto rate = rowTree.getProperty(kRowRateProp, row.rate).toString();
        row.rate = isValidRate(rate) ? rate : juce::String("1/16");
        // Songs from before rows had notes of their own.
        row.note = static_cast<int>(rowTree.getProperty(kRowNoteProp, defaultNoteForRow(index)));

        for (const auto& stepTree : rowTree) {
            if (! stepTree.hasType(stepType()))
                continue;

            const int stepIndex = juce::jlimit(0, kStepCount - 1,
                                               static_cast<int>(stepTree.getProperty(kStepIndexProp, 0)));
            auto& step = row.steps[static_cast<std::size_t>(stepIndex)];
            step.enabled = true;
            step.velocity = static_cast<int>(stepTree.getProperty(kStepVelocityProp, step.velocity));
            step.gate = static_cast<float>(static_cast<double>(
                stepTree.getProperty(kStepGateProp, static_cast<double>(step.gate))));
            step.probability = static_cast<int>(stepTree.getProperty(kStepProbabilityProp,
                                                                      step.probability));
            step.ratchet = static_cast<int>(stepTree.getProperty(kStepRatchetProp, step.ratchet));
            step.repeat = static_cast<int>(stepTree.getProperty(kStepRepeatProp, step.repeat));
        }
    }

    return normalised(pattern);
}

bool PatternRegion::isPatternClip(const te::Clip& clip)
{
    return static_cast<bool>(clip.state.getProperty(tagProperty(), false));
}

std::optional<PatternRegion::Pattern> PatternRegion::patternOf(const te::Clip& clip)
{
    if (! isPatternClip(clip))
        return std::nullopt;

    const auto tree = clip.state.getChildWithName(nodeType());

    if (! tree.isValid())
        return std::nullopt;

    return fromValueTree(tree);
}

bool PatternRegion::store(te::MidiClip& clip, const Pattern& pattern, juce::UndoManager* undoManager)
{
    auto& state = clip.state;

    for (int i = state.getNumChildren(); --i >= 0;)
        if (state.getChild(i).hasType(nodeType()))
            state.removeChild(i, undoManager);

    state.setProperty(tagProperty(), true, undoManager);
    state.appendChild(toValueTree(pattern), undoManager);
    return true;
}

bool PatternRegion::write(te::MidiClip& clip, const Pattern& pattern, const juce::String& undoName)
{
    undo::beginTransaction(clip.edit, undoName);
    auto& undoManager = clip.edit.getUndoManager();
    const auto clean = normalised(pattern);
    store(clip, clean, &undoManager);
    renderToMidi(clip.getSequence(), clean, clip.getLengthInBeats().inBeats(), {}, &undoManager);
    return true;
}

void PatternRegion::lengthChanged(te::Clip& clip, double lengthBeatsBefore)
{
    auto* midi = dynamic_cast<te::MidiClip*>(&clip);
    // A region that starts inside its pattern keeps its notes: they no longer start at the first step.
    if (midi == nullptr || midi->isLooping() || std::abs(midi->getOffsetInBeats().inBeats()) > kBeatEpsilon)
        return;
    const auto pattern = patternOf(clip);
    if (! pattern.has_value())
        return;

    te::MidiList before;
    renderToMidi(before, *pattern, lengthBeatsBefore, {}, nullptr);
    const auto& written = before.getNotes();
    const auto& now = midi->getSequence().getNotes();
    const bool untouched = written.size() == now.size()
        && std::equal(written.begin(), written.end(), now.begin(), [](const te::MidiNote* a, const te::MidiNote* b) {
               return a->getNoteNumber() == b->getNoteNumber() && a->getVelocity() == b->getVelocity()
                   && std::abs(a->getStartBeat().inBeats() - b->getStartBeat().inBeats()) < 1.0e-4;
           });
    if (untouched)
        renderToMidi(midi->getSequence(), *pattern, midi->getLengthInBeats().inBeats(), {}, &clip.edit.getUndoManager());
}

te::MidiClip* PatternRegion::createClip(te::Edit& edit, te::AudioTrack& track,
                                        double startBeat, double lengthBeats,
                                        const juce::String& name, const Pattern& pattern,
                                        juce::String* error)
{
    if (! std::isfinite(startBeat) || startBeat < 0.0 || ! std::isfinite(lengthBeats)
        || lengthBeats <= 0.05) {
        if (error != nullptr)
            *error = "The pattern needs a start beat of zero or more and a positive length.";

        return nullptr;
    }

    undo::beginTransaction(edit, "Create Pattern Region");
    auto& undoManager = edit.getUndoManager();
    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(startBeat + lengthBeats));

    auto clip = track.insertMIDIClip(name.isNotEmpty() ? name : juce::String("Pattern"),
                                     { startTime, endTime }, nullptr);

    if (clip == nullptr) {
        if (error != nullptr)
            *error = "The pattern region could not be made.";

        return nullptr;
    }

    const auto clean = normalised(pattern);
    store(*clip, clean, &undoManager);
    renderToMidi(clip->getSequence(), clean, lengthBeats, {}, &undoManager);
    return clip.get();
}

int PatternRegion::renderToMidi(te::MidiList& list, const Pattern& pattern,
                                double clipLengthBeats, const RenderOptions& options,
                                juce::UndoManager* undoManager)
{
    if (! std::isfinite(clipLengthBeats) || clipLengthBeats <= 0.0) {
        if (options.clearExisting)
            list.removeAllNotes(undoManager);
        return 0;
    }

    const auto clean = normalised(pattern);
    std::vector<MidiBatchNote> batchNotes;

    for (int r = 0; r < kRowCount; ++r) {
        const auto& row = clean.rows[static_cast<std::size_t>(r)];
        const double stepBeats = stepBeatsForRate(row.rate);
        const double cycleBeats = stepBeats * static_cast<double>(row.length);

        if (stepBeats <= 0.0 || cycleBeats <= 0.0 || row.note < 0)
            continue;

        const int note = juce::jlimit(0, 127, row.note + options.transpose);

        int cycleIndex = 0;
        for (double cycleStart = 0.0; cycleStart < clipLengthBeats - kBeatEpsilon;
             cycleStart += cycleBeats, ++cycleIndex) {
            for (int s = 0; s < row.length; ++s) {
                const auto& step = row.steps[static_cast<std::size_t>(s)];

                if (! step.enabled || ! stepPlays(r, s, cycleIndex, step.probability))
                    continue;

                const double stepStart = cycleStart + static_cast<double>(s) * stepBeats;
                const int hits = juce::jlimit(kMinRatchet, kMaxRatchet, step.ratchet);
                const double subBeats = stepBeats / static_cast<double>(hits);
                const double subLength = juce::jmax(kMinNoteBeats,
                                                    subBeats * static_cast<double>(step.gate));

                for (int repeat = 0; repeat <= juce::jlimit(0, kMaxRepeat, step.repeat); ++repeat) {
                    const double repeatStart = stepStart + static_cast<double>(repeat) * stepBeats;

                    for (int hit = 0; hit < hits; ++hit) {
                        const double start = repeatStart + static_cast<double>(hit) * subBeats;

                        if (start >= clipLengthBeats - kBeatEpsilon)
                            break;

                        const double length = juce::jmin(subLength,
                                                         clipLengthBeats - start);

                        if (length < kMinNoteBeats * 0.5)
                            continue;

                        MidiBatchNote bn;
                        bn.pitch = note;
                        bn.startBeat = start;
                        bn.lengthBeats = length;
                        bn.velocity = juce::jlimit(kMinVelocity, kMaxVelocity, step.velocity);
                        bn.colour = 0;
                        batchNotes.push_back(bn);
                    }
                }
            }
        }
    }

    MidiBatchWriteOptions opts;
    opts.replaceNotes = options.clearExisting;
    opts.replaceControllers = false;
    opts.keepSysex = true;
    writeMidiBatchToList(list, batchNotes, {}, opts, undoManager);
    return static_cast<int>(batchNotes.size());
}

} // namespace kantus
