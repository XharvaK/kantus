#include "engine/AudioToMidiBenchmark.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace kantus {

namespace {

double hzToMidi(double hz)
{
    return 69.0 + 12.0 * std::log2(hz / 440.0);
}

juce::String noteName(int pitch)
{
    static const char* names[12] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    const int p = juce::jlimit(0, 127, pitch);
    return juce::String(names[p % 12]) + juce::String((p / 12) - 2); // C3 = MIDI 60
}

/** Greedy one-to-one matching, closest onsets first. */
template <typename Accept>
std::vector<std::pair<std::size_t, std::size_t>> matchNotes(const std::vector<ReferenceNote>& reference,
                                                            const std::vector<TranscribedNote>& estimated,
                                                            Accept accept)
{
    struct Candidate { double distance; std::size_t ref; std::size_t est; };
    std::vector<Candidate> candidates;
    for (std::size_t r = 0; r < reference.size(); ++r)
        for (std::size_t e = 0; e < estimated.size(); ++e)
            if (accept(reference[r], estimated[e]))
                candidates.push_back({ std::abs(reference[r].onsetSeconds - estimated[e].startSeconds), r, e });
    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; });

    std::vector<bool> refUsed(reference.size(), false), estUsed(estimated.size(), false);
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    for (const auto& c : candidates) {
        if (refUsed[c.ref] || estUsed[c.est])
            continue;
        refUsed[c.ref] = estUsed[c.est] = true;
        pairs.emplace_back(c.ref, c.est);
    }
    return pairs;
}

double f1Of(int matched, int reference, int estimated)
{
    if (reference == 0 && estimated == 0)
        return 1.0;
    const double p = estimated > 0 ? static_cast<double>(matched) / estimated : 0.0;
    const double r = reference > 0 ? static_cast<double>(matched) / reference : 0.0;
    return (p + r) > 0.0 ? 2.0 * p * r / (p + r) : 0.0;
}

AudioToMidiMode modeFromArg(const juce::String& text)
{
    const auto t = text.trim().toLowerCase();
    if (t == "bass") return AudioToMidiMode::bassMonophonic;
    if (t == "chords" || t == "poly" || t == "polyphonic") return AudioToMidiMode::polyphonic;
    if (t == "drums" || t == "beatbox") return AudioToMidiMode::drumsPercussion;
    if (t == "auto") return AudioToMidiMode::autoDetect;
    return AudioToMidiMode::melodyMonophonic;
}

juce::String argAfter(const juce::StringArray& args, const juce::String& flag)
{
    const int i = args.indexOf(flag);
    return (i >= 0 && i + 1 < args.size()) ? args[i + 1] : juce::String();
}

} // namespace

std::vector<ReferenceNote> AudioToMidiBenchmark::loadReferenceNotes(const juce::File& csv)
{
    std::vector<ReferenceNote> notes;
    juce::StringArray lines;
    csv.readLines(lines);
    for (const auto& line : lines) {
        juce::StringArray fields;
        fields.addTokens(line.replaceCharacter('\t', ',').replaceCharacter(' ', ','), ",", "\"");
        fields.removeEmptyStrings();
        if (fields.size() < 3 || ! fields[0].trim().containsOnly("0123456789.-+eE"))
            continue;
        const double onset = fields[0].getDoubleValue();
        const double hz = fields[1].getDoubleValue();
        const double duration = fields[2].getDoubleValue();
        if (hz <= 0.0 || duration <= 0.0 || onset < 0.0)
            continue;
        notes.push_back({ onset, duration, hzToMidi(hz) });
    }
    std::sort(notes.begin(), notes.end(),
              [](const ReferenceNote& a, const ReferenceNote& b) { return a.onsetSeconds < b.onsetSeconds; });
    return notes;
}

NoteScore AudioToMidiBenchmark::scoreNotes(const std::vector<ReferenceNote>& reference,
                                           const std::vector<TranscribedNote>& estimated,
                                           double onsetToleranceSeconds,
                                           double pitchToleranceCents)
{
    NoteScore score;
    score.referenceCount = static_cast<int>(reference.size());
    score.estimatedCount = static_cast<int>(estimated.size());

    const double pitchTol = pitchToleranceCents / 100.0;
    const auto onsetAndPitch = [&](const ReferenceNote& r, const TranscribedNote& e) {
        return std::abs(r.onsetSeconds - e.startSeconds) <= onsetToleranceSeconds
               && std::abs(r.midi - static_cast<double>(e.pitch)) <= pitchTol + 1.0e-9;
    };
    const auto withOffset = [&](const ReferenceNote& r, const TranscribedNote& e) {
        const double offsetTol = std::max(0.05, 0.2 * r.durationSeconds);
        return onsetAndPitch(r, e)
               && std::abs((r.onsetSeconds + r.durationSeconds) - (e.startSeconds + e.durationSeconds)) <= offsetTol;
    };

    const auto pairs = matchNotes(reference, estimated, onsetAndPitch);
    score.matched = static_cast<int>(pairs.size());
    double errorSum = 0.0;
    for (const auto& [r, e] : pairs)
        errorSum += std::abs(reference[r].onsetSeconds - estimated[e].startSeconds);
    score.meanOnsetErrorMs = pairs.empty() ? 0.0 : 1000.0 * errorSum / static_cast<double>(pairs.size());

    score.matchedWithOffset = static_cast<int>(matchNotes(reference, estimated, withOffset).size());
    score.precision = score.estimatedCount > 0 ? static_cast<double>(score.matched) / score.estimatedCount : 0.0;
    score.recall = score.referenceCount > 0 ? static_cast<double>(score.matched) / score.referenceCount : 0.0;
    score.f1 = f1Of(score.matched, score.referenceCount, score.estimatedCount);
    score.f1WithOffset = f1Of(score.matchedWithOffset, score.referenceCount, score.estimatedCount);
    return score;
}

juce::File AudioToMidiBenchmark::findReferenceFor(const juce::File& wav, const juce::File& searchRoot)
{
    const auto stem = wav.getFileNameWithoutExtension().toLowerCase();
    juce::File best;
    int bestRank = 1000;
    for (const auto& entry : juce::RangedDirectoryIterator(searchRoot, true, "*.csv")) {
        const auto file = entry.getFile();
        const auto name = file.getFileNameWithoutExtension().toLowerCase();
        if (! name.startsWith(stem + "_") || ! name.contains("note"))
            continue;
        const int rank = name.endsWith("a1") ? 0 : (name.endsWith("a2") ? 1 : 2);
        if (rank < bestRank) {
            bestRank = rank;
            best = file;
        }
    }
    return best;
}

int AudioToMidiBenchmark::runCommand(const juce::StringArray& args,
                                     const std::function<void(const juce::String&)>& log)
{
    const auto target = argAfter(args, "--audio-to-midi");
    if (target.isEmpty()) {
        log("Usage: --audio-to-midi <wav|folder> [--mode voice|bass|chords|drums|auto] [--ref notes.csv] "
            "[--sensitivity 0-100] [--split 0-100] [--sweep] [--notes] [--out report.csv]");
        return 2;
    }

    const auto cwd = juce::File::getCurrentWorkingDirectory();
    const juce::File input = cwd.getChildFile(target);
    std::vector<juce::File> wavs;
    juce::File searchRoot;
    if (input.isDirectory()) {
        for (const auto& entry : juce::RangedDirectoryIterator(input, true, "*.wav"))
            wavs.push_back(entry.getFile());
        std::sort(wavs.begin(), wavs.end(), [](const juce::File& a, const juce::File& b) {
            return a.getFileName().compareNatural(b.getFileName()) < 0;
        });
        searchRoot = input;
    } else if (input.existsAsFile()) {
        wavs.push_back(input);
        searchRoot = input.getParentDirectory().getParentDirectory();
    } else {
        log("No such file or folder: " + input.getFullPathName());
        return 2;
    }
    if (wavs.empty()) {
        log("No .wav files under " + input.getFullPathName());
        return 2;
    }

    AudioToMidiOptions opts;
    opts.mode = modeFromArg(argAfter(args, "--mode"));
    opts.inferChords = false;
    if (const auto s = argAfter(args, "--sensitivity"); s.isNotEmpty())
        opts.sensitivity = juce::jlimit(0.0, 1.0, s.getDoubleValue() / 100.0);
    if (const auto s = argAfter(args, "--split"); s.isNotEmpty())
        opts.noteSplit = juce::jlimit(0.0, 1.0, s.getDoubleValue() / 100.0);
    if (const auto s = argAfter(args, "--centre-ms"); s.isNotEmpty())
        opts.centreHalfMs = s.getDoubleValue();
    if (const auto s = argAfter(args, "--centre-guard"); s.isNotEmpty())
        opts.centreGuardSemis = s.getDoubleValue();
    if (const auto s = argAfter(args, "--change-cost"); s.isNotEmpty())
        opts.changeCostBase = s.getDoubleValue();
    const auto refArg = argAfter(args, "--ref");
    const bool sweep = args.contains("--sweep");
    const bool tuneGrid = args.contains("--tune-grid");
    // The tuning grid re-segments cached frames over the hidden segmenter values.
    struct TuneCell { double centreMs, guard, cost; double sum = 0.0; int count = 0; };
    std::vector<TuneCell> tuneCells;
    if (tuneGrid)
        for (const double c : { 50.0, 70.0, 85.0 })
            for (const double g : { 0.5, 0.7, 0.9, 1.2, 99.0 })
                for (const double k : { 5.0, 6.5, 8.0, 9.0 })
                    tuneCells.push_back({ c, g, k });
    const bool printNotes = args.contains("--notes");

    // The sweep re-segments the cached pitch frames, so each take is analysed once.
    const std::vector<double> sweepValues { 0.2, 0.35, 0.5, 0.65, 0.8 };
    std::map<std::pair<int, int>, std::pair<double, int>> sweepTotals; // (sens, split) -> (sum F1, count)

    juce::StringArray report;
    report.add("file,mode,notes,reference,f1,f1_offset,precision,recall,onset_error_ms,elapsed_ms,diagnosis");
    double f1Sum = 0.0, f1OffSum = 0.0;
    int scored = 0;

    for (const auto& wav : wavs) {
        const auto result = AudioToMidiEngine::transcribeAudioFile(wav, opts);
        if (! result.ok) {
            log(wav.getFileName() + ": " + result.error);
            continue;
        }

        const juce::File ref = refArg.isNotEmpty() && wavs.size() == 1 ? cwd.getChildFile(refArg)
                                                                      : findReferenceFor(wav, searchRoot);
        const auto referenceNotes = ref.existsAsFile() ? loadReferenceNotes(ref) : std::vector<ReferenceNote> {};

        juce::String line = wav.getFileName() + " | " + AudioToMidiEngine::modeLabel(result.resolvedMode)
                            + " | " + juce::String(static_cast<int>(result.notes.size())) + " notes";
        juce::String csvScore = ",,,,,";
        if (! referenceNotes.empty()) {
            const auto s = scoreNotes(referenceNotes, result.notes);
            f1Sum += s.f1;
            f1OffSum += s.f1WithOffset;
            ++scored;
            line << " | ref " << s.referenceCount << " | F1 " << juce::String(s.f1, 3)
                 << " | F1+off " << juce::String(s.f1WithOffset, 3)
                 << " | P " << juce::String(s.precision, 2) << " R " << juce::String(s.recall, 2)
                 << " | onset err " << juce::String(s.meanOnsetErrorMs, 1) << " ms";
            csvScore = juce::String(s.referenceCount) + "," + juce::String(s.f1, 4) + "," + juce::String(s.f1WithOffset, 4)
                       + "," + juce::String(s.precision, 4) + "," + juce::String(s.recall, 4) + ","
                       + juce::String(s.meanOnsetErrorMs, 1);

            if (tuneGrid && AudioToMidiEngine::isMonophonicMode(result.resolvedMode)) {
                for (auto& cell : tuneCells) {
                    auto o = opts;
                    o.centreHalfMs = cell.centreMs;
                    o.centreGuardSemis = cell.guard;
                    o.changeCostBase = cell.cost;
                    cell.sum += scoreNotes(referenceNotes, AudioToMidiEngine::resegment(result, o).notes).f1;
                    ++cell.count;
                }
            }

            if (sweep && AudioToMidiEngine::isMonophonicMode(result.resolvedMode)) {
                for (std::size_t a = 0; a < sweepValues.size(); ++a) {
                    for (std::size_t b = 0; b < sweepValues.size(); ++b) {
                        auto o = opts;
                        o.sensitivity = sweepValues[a];
                        o.noteSplit = sweepValues[b];
                        const auto again = AudioToMidiEngine::resegment(result, o);
                        auto& total = sweepTotals[{ static_cast<int>(a), static_cast<int>(b) }];
                        total.first += scoreNotes(referenceNotes, again.notes).f1;
                        ++total.second;
                    }
                }
            }
        }
        line << " | " << juce::String(juce::roundToInt(result.elapsedMs)) << " ms";
        if (result.diagnosis.isNotEmpty())
            line << " | " << result.diagnosis;
        log(line);

        if (printNotes)
            for (const auto& n : result.notes)
                log("    " + juce::String(n.startSeconds, 3) + " s  " + juce::String(n.durationSeconds, 3) + " s  "
                    + noteName(n.pitch) + " (" + juce::String(n.pitch) + ")  vel " + juce::String(n.velocity));

        report.add("\"" + wav.getFileName() + "\"," + AudioToMidiEngine::modeLabel(result.resolvedMode) + ","
                   + juce::String(static_cast<int>(result.notes.size())) + "," + csvScore + ","
                   + juce::String(juce::roundToInt(result.elapsedMs)) + ",\""
                   + result.diagnosis.replace("\"", "'") + "\"");
    }

    if (scored > 0)
        log("Mean note F1 over " + juce::String(scored) + " take(s): " + juce::String(f1Sum / scored, 3)
            + " (with offsets " + juce::String(f1OffSum / scored, 3) + ")");

    if (! tuneCells.empty() && tuneCells.front().count > 0) {
        std::sort(tuneCells.begin(), tuneCells.end(), [](const TuneCell& a, const TuneCell& b) {
            return a.sum / std::max(1, a.count) > b.sum / std::max(1, b.count);
        });
        log("Tuning grid, best first (centre half ms, guard semitones, change cost: mean F1):");
        for (std::size_t i = 0; i < tuneCells.size() && i < 12; ++i)
            log("  " + juce::String(juce::roundToInt(tuneCells[i].centreMs)) + " ms, " + juce::String(tuneCells[i].guard, 1) + ", "
                + juce::String(tuneCells[i].cost, 1) + ": " + juce::String(tuneCells[i].sum / tuneCells[i].count, 3));
    }

    if (! sweepTotals.empty()) {
        log("Sweep, mean F1 (rows Sensitivity, columns Note Split):");
        juce::String header = "        ";
        for (const double v : sweepValues)
            header << juce::String(juce::roundToInt(v * 100.0)).paddedLeft(' ', 7);
        log(header);
        for (std::size_t a = 0; a < sweepValues.size(); ++a) {
            juce::String row = juce::String(juce::roundToInt(sweepValues[a] * 100.0)).paddedLeft(' ', 6) + "  ";
            for (std::size_t b = 0; b < sweepValues.size(); ++b) {
                const auto& total = sweepTotals[{ static_cast<int>(a), static_cast<int>(b) }];
                row << juce::String(total.second > 0 ? total.first / total.second : 0.0, 3).paddedLeft(' ', 7);
            }
            log(row);
        }
    }

    if (const auto out = argAfter(args, "--out"); out.isNotEmpty()) {
        const auto file = cwd.getChildFile(out);
        if (! file.replaceWithText(report.joinIntoString("\n") + "\n")) {
            log("Could not write " + file.getFullPathName());
            return 1;
        }
        log("Wrote report: " + file.getFullPathName());
    }
    return 0;
}

} // namespace kantus
