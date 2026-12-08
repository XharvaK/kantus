#include "engine/AudioToMidiBenchmark.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <limits>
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

/** Optimal maximum-cardinality bipartite matching (Kuhn's augmenting path), breaking ties
    towards smallest onset distance first to mirror mir_eval.transcription.match_notes. */
template <typename Accept>
std::vector<std::pair<std::size_t, std::size_t>> matchNotes(const std::vector<ReferenceNote>& reference,
                                                            const std::vector<TranscribedNote>& estimated,
                                                            Accept accept)
{
    const std::size_t nRef = reference.size();
    const std::size_t nEst = estimated.size();
    std::vector<std::vector<std::size_t>> adj(nRef);
    for (std::size_t r = 0; r < nRef; ++r) {
        std::vector<std::pair<double, std::size_t>> edges;
        for (std::size_t e = 0; e < nEst; ++e) {
            if (accept(reference[r], estimated[e]))
                edges.emplace_back(std::abs(reference[r].onsetSeconds - estimated[e].startSeconds), e);
        }
        std::sort(edges.begin(), edges.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        adj[r].reserve(edges.size());
        for (const auto& edge : edges)
            adj[r].push_back(edge.second);
    }

    constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> matchEst(nEst, kNone);
    std::vector<int> seen(nEst, 0);
    int stamp = 0;

    auto dfs = [&](auto& self, std::size_t r) -> bool {
        for (const std::size_t e : adj[r]) {
            if (seen[e] == stamp)
                continue;
            seen[e] = stamp;
            if (matchEst[e] == kNone || self(self, matchEst[e])) {
                matchEst[e] = r;
                return true;
            }
        }
        return false;
    };

    for (std::size_t r = 0; r < nRef; ++r) {
        if (adj[r].empty())
            continue;
        ++stamp;
        dfs(dfs, r);
    }

    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    for (std::size_t e = 0; e < nEst; ++e)
        if (matchEst[e] != kNone)
            pairs.emplace_back(matchEst[e], e);
    std::sort(pairs.begin(), pairs.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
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

std::vector<ReferenceNote> loadMidiReferenceNotes(const juce::File& midiFile)
{
    std::vector<ReferenceNote> notes;
    juce::FileInputStream in(midiFile);
    if (! in.openedOk())
        return notes;

    juce::MidiFile mf;
    if (! mf.readFrom(in))
        return notes;
    mf.convertTimestampTicksToSeconds();

    struct OpenNote { double onset = 0.0; };
    std::map<std::pair<int, int>, std::vector<OpenNote>> active;
    for (int t = 0; t < mf.getNumTracks(); ++t) {
        const auto* seq = mf.getTrack(t);
        if (seq == nullptr)
            continue;
        for (int i = 0; i < seq->getNumEvents(); ++i) {
            const auto& msg = seq->getEventPointer(i)->message;
            if (msg.isNoteOn()) {
                active[{ msg.getChannel(), msg.getNoteNumber() }].push_back({ msg.getTimeStamp() });
            } else if (msg.isNoteOff()) {
                auto it = active.find({ msg.getChannel(), msg.getNoteNumber() });
                if (it != active.end() && ! it->second.empty()) {
                    const double onset = std::max(0.0, it->second.front().onset);
                    const double dur = msg.getTimeStamp() - onset;
                    it->second.erase(it->second.begin());
                    if (dur > 0.005)
                        notes.push_back({ onset, dur, static_cast<double>(msg.getNoteNumber()) });
                }
            }
        }
    }
    std::sort(notes.begin(), notes.end(),
              [](const ReferenceNote& a, const ReferenceNote& b) { return a.onsetSeconds < b.onsetSeconds; });
    return notes;
}

std::vector<ReferenceNote> AudioToMidiBenchmark::loadReferenceNotes(const juce::File& csvOrMidi)
{
    const auto ext = csvOrMidi.getFileExtension().toLowerCase();
    if (ext == ".mid" || ext == ".midi")
        return loadMidiReferenceNotes(csvOrMidi);

    std::vector<ReferenceNote> notes;
    juce::StringArray lines;
    csvOrMidi.readLines(lines);

    enum class Layout { onsetHzDur, onsetOffsetMidi, onsetMidiDur };
    Layout layout = Layout::onsetHzDur;

    for (const auto& line : lines) {
        juce::StringArray fields;
        fields.addTokens(line.replaceCharacter('\t', ',').replaceCharacter(' ', ','), ",", "\"");
        fields.removeEmptyStrings();
        if (fields.size() < 3)
            continue;

        if (! fields[0].trim().containsOnly("0123456789.-+eE")) {
            const auto h0 = fields[0].trim().toLowerCase();
            const auto h1 = fields[1].trim().toLowerCase();
            const auto h2 = fields[2].trim().toLowerCase();
            if ((h1.contains("offset") || h1.contains("end")) && (h2.contains("midi") || h2.contains("pitch")))
                layout = Layout::onsetOffsetMidi;
            else if (h1.contains("midi") && h2.contains("dur"))
                layout = Layout::onsetMidiDur;
            else if (h0.contains("onset") && h1.contains("hz"))
                layout = Layout::onsetHzDur;
            continue;
        }

        const double v0 = fields[0].getDoubleValue();
        const double v1 = fields[1].getDoubleValue();
        const double v2 = fields[2].getDoubleValue();
        if (layout == Layout::onsetOffsetMidi) {
            const double dur = v1 - v0;
            if (v0 >= 0.0 && dur > 0.0 && v2 > 0.0 && v2 <= 127.0)
                notes.push_back({ v0, dur, v2 });
        } else if (layout == Layout::onsetMidiDur) {
            if (v0 >= 0.0 && v2 > 0.0 && v1 > 0.0 && v1 <= 127.0)
                notes.push_back({ v0, v2, v1 });
        } else {
            if (v1 > 0.0 && v2 > 0.0 && v0 >= 0.0)
                notes.push_back({ v0, v2, hzToMidi(v1) });
        }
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
    std::vector<bool> refMatched(reference.size(), false);
    double absErrorSum = 0.0;
    double signedErrorSum = 0.0;
    for (const auto& [r, e] : pairs) {
        refMatched[r] = true;
        const double diff = estimated[e].startSeconds - reference[r].onsetSeconds;
        absErrorSum += std::abs(diff);
        signedErrorSum += diff;
    }
    score.meanOnsetErrorMs = pairs.empty() ? 0.0 : 1000.0 * absErrorSum / static_cast<double>(pairs.size());
    score.meanSignedOnsetErrorMs = pairs.empty() ? 0.0 : 1000.0 * signedErrorSum / static_cast<double>(pairs.size());

    for (std::size_t r = 0; r < reference.size(); ++r) {
        if (reference[r].durationSeconds < 0.12) {
            ++score.shortRefCount;
            if (refMatched[r]) ++score.shortMatched;
        } else {
            ++score.longRefCount;
            if (refMatched[r]) ++score.longMatched;
        }
        if (r > 0) {
            const auto prevEnd = reference[r - 1].onsetSeconds + reference[r - 1].durationSeconds;
            if (std::llround(reference[r].midi) == std::llround(reference[r - 1].midi)
                && reference[r].onsetSeconds - prevEnd < 0.05) {
                ++score.repeatRefCount;
                if (refMatched[r]) ++score.repeatMatched;
            }
        }
    }
    score.shortRecall = score.shortRefCount > 0 ? static_cast<double>(score.shortMatched) / score.shortRefCount : 0.0;
    score.longRecall = score.longRefCount > 0 ? static_cast<double>(score.longMatched) / score.longRefCount : 0.0;
    score.repeatRecall = score.repeatRefCount > 0 ? static_cast<double>(score.repeatMatched) / score.repeatRefCount : 0.0;

    score.matchedWithOffset = static_cast<int>(matchNotes(reference, estimated, withOffset).size());
    score.precision = score.estimatedCount > 0 ? static_cast<double>(score.matched) / score.estimatedCount : 0.0;
    score.recall = score.referenceCount > 0 ? static_cast<double>(score.matched) / score.referenceCount : 0.0;
    score.f1 = f1Of(score.matched, score.referenceCount, score.estimatedCount);
    score.f1WithOffset = f1Of(score.matchedWithOffset, score.referenceCount, score.estimatedCount);
    return score;
}

std::vector<juce::File> AudioToMidiBenchmark::findReferencesFor(const juce::File& wav, const juce::File& searchRoot)
{
    const auto stem = wav.getFileNameWithoutExtension().toLowerCase();
    struct RankedFile { int rank; juce::File file; };
    std::vector<RankedFile> found;

    for (const auto& entry : juce::RangedDirectoryIterator(searchRoot, true, "*.csv;*.mid;*.midi")) {
        const auto file = entry.getFile();
        const auto name = file.getFileNameWithoutExtension().toLowerCase();
        const auto ext = file.getFileExtension().toLowerCase();
        if (ext == ".csv") {
            if (name == stem + "_notes" || name.startsWith(stem + "_notes")) {
                const int rank = name.endsWith("a1") ? 0 : (name.endsWith("a2") ? 1 : 2);
                found.push_back({ rank, file });
            } else if (name == stem) {
                found.push_back({ 3, file });
            }
        } else if (name == stem || name == stem + "_notes") {
            found.push_back({ 4, file });
        }
    }

    std::sort(found.begin(), found.end(), [](const RankedFile& a, const RankedFile& b) {
        if (a.rank != b.rank) return a.rank < b.rank;
        return a.file.getFileName().compareNatural(b.file.getFileName()) < 0;
    });

    std::vector<juce::File> result;
    result.reserve(found.size());
    for (auto& rf : found)
        result.push_back(std::move(rf.file));
    return result;
}

juce::File AudioToMidiBenchmark::findReferenceFor(const juce::File& wav, const juce::File& searchRoot)
{
    const auto refs = findReferencesFor(wav, searchRoot);
    return refs.empty() ? juce::File {} : refs.front();
}

std::vector<ReferenceNote> AudioToMidiBenchmark::applyAlignment(const std::vector<ReferenceNote>& reference, const LabelAlignment& a)
{
    auto out = reference;
    for (auto& r : out) {
        r.onsetSeconds = a.scale * r.onsetSeconds + a.shiftSeconds;
        r.durationSeconds *= a.scale;
        r.midi += a.semis;
    }
    return out;
}

LabelAlignment AudioToMidiBenchmark::fitLabelAlignment(const std::vector<ReferenceNote>& reference, const std::vector<TranscribedNote>& estimated)
{
    LabelAlignment best;
    if (reference.empty() || estimated.empty())
        return best;

    constexpr double binSeconds = 0.01, maxShift = 2.0;
    constexpr int bins = static_cast<int>(2.0 * maxShift / binSeconds) + 1, halfWindow = 3; // +-30 ms
    std::vector<double> scales { 1.0 };
    for (int i = 1; i <= 20; ++i) {
        scales.push_back(1.0 - 0.005 * i);
        scales.push_back(1.0 + 0.005 * i);
    }

    int bestVotes = 0;
    std::vector<int> hist(static_cast<std::size_t>(bins));
    for (const int semis : { 0, -12, 12 }) {
        for (const double scale : scales) {
            std::fill(hist.begin(), hist.end(), 0);
            for (const auto& r : reference)
                for (const auto& e : estimated) {
                    if (std::abs(r.midi + semis - static_cast<double>(e.pitch)) > 0.5)
                        continue;
                    const double shift = e.startSeconds - scale * r.onsetSeconds;
                    if (shift >= -maxShift && shift <= maxShift)
                        ++hist[static_cast<std::size_t>(std::lround((shift + maxShift) / binSeconds))];
                }
            int window = 0;
            for (int i = 0; i < 2 * halfWindow + 1 && i < bins; ++i)
                window += hist[static_cast<std::size_t>(i)];
            for (int c = halfWindow; c + halfWindow < bins; ++c) {
                if (c > halfWindow)
                    window += hist[static_cast<std::size_t>(c + halfWindow)] - hist[static_cast<std::size_t>(c - halfWindow - 1)];
                if (window > bestVotes) {
                    bestVotes = window;
                    best.scale = scale;
                    best.semis = semis;
                    best.shiftSeconds = c * binSeconds - maxShift;
                }
            }
        }
    }

    // The first window holding the most votes sits early: centre it on the median vote inside it.
    {
        std::vector<double> inWindow;
        for (const auto& r : reference)
            for (const auto& e : estimated) {
                if (std::abs(r.midi + best.semis - static_cast<double>(e.pitch)) > 0.5)
                    continue;
                const double shift = e.startSeconds - best.scale * r.onsetSeconds;
                if (std::abs(shift - best.shiftSeconds) <= (halfWindow + 0.5) * binSeconds)
                    inWindow.push_back(shift);
            }
        if (! inWindow.empty()) {
            std::nth_element(inWindow.begin(), inWindow.begin() + static_cast<std::ptrdiff_t>(inWindow.size() / 2), inWindow.end());
            best.shiftSeconds = inWindow[inWindow.size() / 2];
        }
    }

    // Refine the shift at the scoring window, then measure how much of the melody lines up loosely.
    const double coarse = best.shiftSeconds;
    int bestMatched = -1;
    for (int step = -8; step <= 8; ++step) {
        auto trial = best;
        trial.shiftSeconds = coarse + 0.005 * step;
        const int matched = AudioToMidiBenchmark::scoreNotes(applyAlignment(reference, trial), estimated).matched;
        if (matched > bestMatched || (matched == bestMatched && std::abs(step) < std::abs((best.shiftSeconds - coarse) / 0.005))) {
            bestMatched = matched;
            best.shiftSeconds = trial.shiftSeconds;
        }
    }
    best.looseRecall = AudioToMidiBenchmark::scoreNotes(applyAlignment(reference, best), estimated, 0.15).recall;
    return best;
}


int AudioToMidiBenchmark::runCommand(const juce::StringArray& args,
                                     const std::function<void(const juce::String&)>& log)
{
    const auto target = argAfter(args, "--audio-to-midi");
    if (target.isEmpty()) {
        log("Usage: --audio-to-midi <wav|folder> [--mode voice|bass|chords|drums|auto] [--ref notes.csv] "
            "[--sensitivity 0-100] [--split 0-100] [--sweep] [--notes] [--align-labels [--drift-floor 0.5]] [--out report.csv]");
        return 2;
    }

    const auto cwd = juce::File::getCurrentWorkingDirectory();
    const juce::File input = cwd.getChildFile(target);
    std::vector<juce::File> wavs;
    juce::File searchRoot;
    if (input.isDirectory()) {
        for (const auto& entry : juce::RangedDirectoryIterator(input, true, "*.wav;*.flac"))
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
        log("No .wav or .flac files under " + input.getFullPathName());
        return 2;
    }

    AudioToMidiOptions opts;
    opts.mode = modeFromArg(argAfter(args, "--mode"));
    opts.inferChords = false;
    if (args.contains("--legacy-s2")) {
        opts.centreHalfMs = 85.0;
        opts.centreGuardSemis = 99.0;
        opts.viterbiSigma = 0.40;
        opts.voiceMinNoteMs = 65.0;
        opts.useRawPitchMedian = false;
        opts.useVibratoBand = false;
        opts.useOnsetCues = false;
        opts.useNeuralOnsets = false;
        opts.capScoopOnset = false;
        opts.autoTuneReferencePitch = false;
    }
    if (args.contains("--only-raw-pitch")) {
        opts.centreGuardSemis = 99.0;
        opts.useRawPitchMedian = true;
        opts.useVibratoBand = false;
        opts.useOnsetCues = false;
        opts.useNeuralOnsets = false;
        opts.capScoopOnset = false;
        opts.autoTuneReferencePitch = false;
    }
    if (args.contains("--only-vibrato-band")) {
        opts.useRawPitchMedian = false;
        opts.useVibratoBand = true;
        opts.useOnsetCues = false;
        opts.useNeuralOnsets = false;
        opts.capScoopOnset = false;
        opts.autoTuneReferencePitch = false;
    }
    if (args.contains("--only-onset-cues")) {
        opts.centreGuardSemis = 99.0;
        opts.useRawPitchMedian = false;
        opts.useVibratoBand = false;
        opts.useOnsetCues = true;
        opts.useNeuralOnsets = false;
        opts.capScoopOnset = false;
        opts.autoTuneReferencePitch = false;
    }
    if (args.contains("--only-neural-onsets")) {
        opts.centreGuardSemis = 99.0;
        opts.useRawPitchMedian = false;
        opts.useVibratoBand = false;
        opts.useOnsetCues = false;
        opts.useNeuralOnsets = true;
        opts.capScoopOnset = false;
        opts.autoTuneReferencePitch = false;
    }
    if (args.contains("--only-scoop-cap")) {
        opts.centreGuardSemis = 99.0;
        opts.useRawPitchMedian = false;
        opts.useVibratoBand = false;
        opts.useOnsetCues = false;
        opts.useNeuralOnsets = false;
        opts.capScoopOnset = true;
        opts.autoTuneReferencePitch = false;
    }
    if (args.contains("--only-tuning-offset")) {
        opts.centreGuardSemis = 99.0;
        opts.useRawPitchMedian = false;
        opts.useVibratoBand = false;
        opts.useOnsetCues = false;
        opts.useNeuralOnsets = false;
        opts.capScoopOnset = false;
        opts.autoTuneReferencePitch = true;
    }
    if (args.contains("--no-raw-pitch")) opts.useRawPitchMedian = false;
    if (args.contains("--no-vibrato-band")) opts.useVibratoBand = false;
    if (args.contains("--no-onset-cues")) opts.useOnsetCues = false;
    if (args.contains("--no-neural-onsets")) opts.useNeuralOnsets = false;
    if (args.contains("--no-scoop-cap")) opts.capScoopOnset = false;
    if (args.contains("--no-tuning-offset")) opts.autoTuneReferencePitch = false;
    if (args.contains("--with-raw-pitch")) opts.useRawPitchMedian = true;
    if (args.contains("--with-vibrato-band")) opts.useVibratoBand = true;
    if (args.contains("--with-onset-cues")) opts.useOnsetCues = true;
    if (args.contains("--with-neural-onsets")) opts.useNeuralOnsets = true;
    if (args.contains("--with-scoop-cap")) opts.capScoopOnset = true;
    if (args.contains("--with-tuning-offset")) opts.autoTuneReferencePitch = true;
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
    if (const auto s = argAfter(args, "--min-note-ms"); s.isNotEmpty())
        opts.minNoteMs = opts.voiceMinNoteMs = s.getDoubleValue();
    if (const auto s = argAfter(args, "--sigma"); s.isNotEmpty())
        opts.viterbiSigma = s.getDoubleValue();
    if (const auto s = argAfter(args, "--cost-on"); s.isNotEmpty())
        opts.onsetCostOnOff = s.getDoubleValue();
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
    const bool alignLabels = args.contains("--align-labels");
    const double driftFloor = argAfter(args, "--drift-floor").isNotEmpty()
                                  ? juce::jlimit(0.0, 1.0, argAfter(args, "--drift-floor").getDoubleValue())
                                  : 0.5;
    int alignedTakes = 0, driftDropped = 0, transposedTakes = 0;
    std::vector<double> alignShiftsMs, alignScales;

    // The sweep re-segments the cached pitch frames, so each take is analysed once.
    const std::vector<double> sweepValues { 0.2, 0.35, 0.5, 0.65, 0.8 };
    std::map<std::pair<int, int>, std::pair<double, int>> sweepTotals; // (sens, split) -> (sum F1, count)

    juce::StringArray report;
    report.add("file,mode,notes,reference,f1,f1_offset,precision,recall,onset_error_ms,signed_onset_ms,f1_a2,f1_amax,short_recall,long_recall,repeat_recall,elapsed_ms,diagnosis");
    double f1Sum = 0.0, f1OffSum = 0.0;
    double a2F1Sum = 0.0, a2F1OffSum = 0.0, amaxF1Sum = 0.0, amaxF1OffSum = 0.0;
    double absOnsetSum = 0.0, signedOnsetSum = 0.0;
    int totalMatched = 0;
    int totalShortRef = 0, totalShortMatch = 0;
    int totalLongRef = 0, totalLongMatch = 0;
    int totalRepeatRef = 0, totalRepeatMatch = 0;
    int scored = 0, scoredA2 = 0;

    for (const auto& wav : wavs) {
        const auto result = AudioToMidiEngine::transcribeAudioFile(wav, opts);
        if (! result.ok) {
            log(wav.getFileName() + ": " + result.error);
            continue;
        }

        std::vector<juce::File> refs;
        if (refArg.isNotEmpty() && wavs.size() == 1)
            refs.push_back(cwd.getChildFile(refArg));
        else
            refs = findReferencesFor(wav, searchRoot);
        auto referenceNotes = (! refs.empty() && refs[0].existsAsFile()) ? loadReferenceNotes(refs[0]) : std::vector<ReferenceNote> {};
        auto referenceNotesA2 = (refs.size() >= 2 && refs[1].existsAsFile()) ? loadReferenceNotes(refs[1]) : std::vector<ReferenceNote> {};

        juce::String line = wav.getFileName() + " | " + AudioToMidiEngine::modeLabel(result.resolvedMode)
                            + " | " + juce::String(static_cast<int>(result.notes.size())) + " notes";
        if (alignLabels && ! referenceNotes.empty()) {
            const auto fit = AudioToMidiBenchmark::fitLabelAlignment(referenceNotes, result.notes);
            line << " | aligned " << juce::String(juce::roundToInt(1000.0 * fit.shiftSeconds)) << " ms x" << juce::String(fit.scale, 3)
                 << (fit.semis != 0 ? " " + juce::String(fit.semis) + " st" : juce::String())
                 << " loose " << juce::String(fit.looseRecall, 2);
            if (fit.looseRecall < driftFloor) {
                ++driftDropped;
                log(line + " | label drift, not scored");
                continue;
            }
            referenceNotes = applyAlignment(referenceNotes, fit);
            if (! referenceNotesA2.empty())
                referenceNotesA2 = applyAlignment(referenceNotesA2, fitLabelAlignment(referenceNotesA2, result.notes));
            ++alignedTakes;
            if (fit.semis != 0)
                ++transposedTakes;
            alignShiftsMs.push_back(1000.0 * fit.shiftSeconds);
            alignScales.push_back(fit.scale);
        }
        juce::String csvScore = ",,,,,,,,,,,";
        if (! referenceNotes.empty()) {
            const auto s = scoreNotes(referenceNotes, result.notes);
            f1Sum += s.f1;
            f1OffSum += s.f1WithOffset;
            absOnsetSum += s.meanOnsetErrorMs * s.matched;
            signedOnsetSum += s.meanSignedOnsetErrorMs * s.matched;
            totalMatched += s.matched;
            totalShortRef += s.shortRefCount;
            totalShortMatch += s.shortMatched;
            totalLongRef += s.longRefCount;
            totalLongMatch += s.longMatched;
            totalRepeatRef += s.repeatRefCount;
            totalRepeatMatch += s.repeatMatched;
            ++scored;

            double a2F1 = s.f1;
            double amaxF1 = s.f1;
            if (! referenceNotesA2.empty()) {
                const auto s2 = scoreNotes(referenceNotesA2, result.notes);
                a2F1 = s2.f1;
                amaxF1 = std::max(s.f1, s2.f1);
                a2F1Sum += s2.f1;
                a2F1OffSum += s2.f1WithOffset;
                amaxF1Sum += amaxF1;
                amaxF1OffSum += std::max(s.f1WithOffset, s2.f1WithOffset);
                ++scoredA2;
            }

            line << " | ref " << s.referenceCount << " | F1 " << juce::String(s.f1, 3)
                 << " | F1+off " << juce::String(s.f1WithOffset, 3)
                 << " | P " << juce::String(s.precision, 2) << " R " << juce::String(s.recall, 2)
                 << " | onset err " << juce::String(s.meanOnsetErrorMs, 1) << " ms"
                 << " (signed " << juce::String(s.meanSignedOnsetErrorMs, 1) << " ms)";
            if (! referenceNotesA2.empty())
                line << " | Amax " << juce::String(amaxF1, 3);
            csvScore = juce::String(s.referenceCount) + "," + juce::String(s.f1, 4) + "," + juce::String(s.f1WithOffset, 4)
                       + "," + juce::String(s.precision, 4) + "," + juce::String(s.recall, 4) + ","
                       + juce::String(s.meanOnsetErrorMs, 1) + "," + juce::String(s.meanSignedOnsetErrorMs, 1) + ","
                       + (! referenceNotesA2.empty() ? juce::String(a2F1, 4) : juce::String()) + ","
                       + (! referenceNotesA2.empty() ? juce::String(amaxF1, 4) : juce::String()) + ","
                       + juce::String(s.shortRecall, 4) + "," + juce::String(s.longRecall, 4) + ","
                       + juce::String(s.repeatRecall, 4);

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

    if (alignLabels) {
        const auto median = [](std::vector<double> v) {
            if (v.empty()) return 0.0;
            std::sort(v.begin(), v.end());
            return v[v.size() / 2];
        };
        log("Labels aligned per take: " + juce::String(alignedTakes) + " scored, " + juce::String(driftDropped)
            + " dropped for drift (recall under " + juce::String(driftFloor, 2) + " at 150 ms after the fit), "
            + juce::String(transposedTakes) + " an octave away | median shift "
            + juce::String(juce::roundToInt(median(alignShiftsMs))) + " ms, median scale " + juce::String(median(alignScales), 3));
    }
    if (scored > 0) {
        log("Mean note F1 (A1) over " + juce::String(scored) + " take(s): " + juce::String(f1Sum / scored, 4)
            + " (with offsets " + juce::String(f1OffSum / scored, 4) + ")");
        if (scoredA2 > 0) {
            log("Mean note F1 (A2) over " + juce::String(scoredA2) + " take(s): " + juce::String(a2F1Sum / scoredA2, 4)
                + " (with offsets " + juce::String(a2F1OffSum / scoredA2, 4) + ")"
                + " | A_max: " + juce::String(amaxF1Sum / scoredA2, 4)
                + " (with offsets " + juce::String(amaxF1OffSum / scoredA2, 4) + ")");
        }
        const double meanAbsOnset = totalMatched > 0 ? absOnsetSum / totalMatched : 0.0;
        const double meanSignedOnset = totalMatched > 0 ? signedOnsetSum / totalMatched : 0.0;
        const double shortR = totalShortRef > 0 ? static_cast<double>(totalShortMatch) / totalShortRef : 0.0;
        const double longR = totalLongRef > 0 ? static_cast<double>(totalLongMatch) / totalLongRef : 0.0;
        const double repeatR = totalRepeatRef > 0 ? static_cast<double>(totalRepeatMatch) / totalRepeatRef : 0.0;
        log("Onset err: abs " + juce::String(meanAbsOnset, 2) + " ms, signed " + juce::String(meanSignedOnset, 2)
            + " ms | Recall <120ms: " + juce::String(shortR, 4) + " (" + juce::String(totalShortMatch) + "/" + juce::String(totalShortRef) + ")"
            + ", >=120ms: " + juce::String(longR, 4) + " (" + juce::String(totalLongMatch) + "/" + juce::String(totalLongRef) + ")"
            + " | Same-pitch repeat recall: " + juce::String(repeatR, 4) + " (" + juce::String(totalRepeatMatch) + "/" + juce::String(totalRepeatRef) + ")");
    }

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
