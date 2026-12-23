#include "engine/AudioToMidiWorkflow.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SongSketch.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <memory>

namespace kantus {

namespace {

juce::var makeObj()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* obj = target.getDynamicObject())
        obj->setProperty(juce::Identifier(name), value);
}

juce::var makeStrArr(const juce::StringArray& items)
{
    juce::Array<juce::var> a;
    for (const auto& s : items)
        a.add(s);
    return juce::var(a);
}

struct TempWavGuard
{
    TempWavGuard()
    {
        file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("kantus-a2m-"
                                 + juce::String::toHexString(juce::Time::currentTimeMillis())
                                 + "-" + juce::String(juce::Random::getSystemRandom().nextInt(100000))
                                 + ".wav");
    }

    ~TempWavGuard()
    {
        file.deleteFile();
    }

    juce::File file;
};

te::AudioTrack* findAudioTrackById(te::Edit& edit, const juce::String& trackIdText)
{
    const auto id = te::EditItemID::fromString(trackIdText.trim());
    if (id.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == id)
            return track;

    return nullptr;
}

const char* transcriptionPatchId(AudioToMidiMode mode)
{
    switch (mode) {
        case AudioToMidiMode::drumsPercussion: return "drum.dry_vintage_soul_kit";
        case AudioToMidiMode::bassMonophonic: return "bass.fingered_studio_p_bass";
        default: return "ep.classic_suitcase_rhodes";
    }
}

juce::String joinNames (const juce::StringArray& names)
{
    juce::String joined;

    for (int i = 0; i < names.size(); ++i) {
        if (i > 0)
            joined += i == names.size() - 1 ? " and " : ", ";

        joined += names[i];
    }

    return joined;
}

} // namespace

juce::var AudioToMidiApplyReceipt::toVar() const
{
    auto obj = makeObj();
    setProp(obj, "ok", ok);
    if (error.isNotEmpty())
        setProp(obj, "error", error);
    setProp(obj, "midiTrackId", midiTrackId);
    setProp(obj, "midiClipId", midiClipId);
    setProp(obj, "noteCount", noteCount);
    setProp(obj, "pitchBendCount", pitchBendCount);
    setProp(obj, "tempoPointsWritten", tempoPointsWritten);
    setProp(obj, "chordsWritten", chordsWritten);
    setProp(obj, "firstDownbeatProjectBeat", firstDownbeatProjectBeat);
    setProp(obj, "bandTrackIds", makeStrArr(bandTrackIds));
    setProp(obj, "summary", summary);
    return obj;
}

AudioToMidiWorkflow::Region AudioToMidiWorkflow::describe(te::Clip& clip, bool play)
{
    Region region;
    const auto pos = clip.getPosition();
    region.range = pos.time;
    if (auto* track = clip.getTrack())
        region.track = RenderTracks { track };
    else
        region.problem = "Audio file could not be read and clip has no track.";

    auto* recording = dynamic_cast<te::WaveAudioClip*>(&clip);
    if (recording == nullptr || play)
        return region;

    if (pos.getLength().inSeconds() <= 0.005) {
        region.problem = "Audio clip duration is empty.";
        return region;
    }

    auto file = recording->getOriginalFile();
    if (! file.existsAsFile())
        file = recording->getAudioFile().getFile();
    if (! file.existsAsFile()) {
        region.problem = "The clip's audio file is missing.";
        return region;
    }

    // Looped, stretched and speed clips are rendered, so loops and timeline mapping are honoured.
    if (! recording->isLooping() && ! recording->getAutoTempo()
        && recording->getActualTimeStretchMode() == te::TimeStretcher::disabled) {
        region.file = file;
        region.offsetSeconds = pos.getOffset().inSeconds();
        region.speed = std::max(0.05, recording->getSpeedRatio());
    }
    return region;
}

bool AudioToMidiWorkflow::read(te::Edit& edit,
                               const Region& region,
                               juce::AudioBuffer<float>& outBuffer,
                               double& outSampleRate,
                               juce::String& error,
                               const std::function<bool()>& shouldAbort)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    if (region.problem.isNotEmpty() && (region.file == juce::File() || region.track.isEmpty())) {
        error = region.problem;
        return false;
    }

    if (region.file != juce::File()) {
        const double lengthSec = region.range.getLength().inSeconds(), speed = region.speed;

        if (shouldAbort && shouldAbort()) {
            error = "Cancelled";
            return false;
        }

        if (std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(region.file));
            reader != nullptr && reader->sampleRate > 0.0 && reader->numChannels > 0) {
            const double sr = reader->sampleRate;
            const juce::int64 maxSamples = static_cast<juce::int64>(sr * 600.0);
            const juce::int64 startSample = std::max<juce::int64>(
                0, static_cast<juce::int64>(std::llround(region.offsetSeconds * sr)));
            const juce::int64 desiredSamples = static_cast<juce::int64>(
                std::llround(lengthSec * speed * sr));
            const juce::int64 available = std::max<juce::int64>(0, reader->lengthInSamples - startSample);
            const int numSamples = static_cast<int>(std::min({ available, desiredSamples, maxSamples }));

            if (numSamples > 64) {
                const int channels = std::min(2, static_cast<int>(reader->numChannels));
                outBuffer.setSize(channels, numSamples);
                outBuffer.clear();
                if (reader->read(&outBuffer, 0, numSamples, startSample, true, channels > 1)) {
                    // A resampling-speed clip plays its source faster: report the rate it is
                    // heard at so duration and pitch agree with the timeline.
                    outSampleRate = sr * speed;
                    return true;
                }
            }
        }
    }

    if (shouldAbort && shouldAbort()) {
        error = "Cancelled";
        return false;
    }

    TempWavGuard temp;
    if (! analysis::renderRangeToWav(edit, region.track, false, region.range, temp.file, shouldAbort)) {
        if (shouldAbort && shouldAbort()) {
            error = "Cancelled";
            return false;
        }
        error = "Failed to extract audio from clip.";
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(temp.file));
    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->numChannels <= 0) {
        error = "Rendered clip audio could not be decoded.";
        return false;
    }

    const int numSamples = static_cast<int>(std::min<juce::int64>(
        reader->lengthInSamples, static_cast<juce::int64>(reader->sampleRate * 600.0)));
    if (numSamples <= 0) {
        error = "Clip audio contains zero samples.";
        return false;
    }

    outBuffer.setSize(static_cast<int>(reader->numChannels), numSamples);
    outBuffer.clear();
    if (! reader->read(&outBuffer, 0, numSamples, 0, true, reader->numChannels > 1)) {
        error = "Decoded clip audio failed.";
        return false;
    }

    outSampleRate = reader->sampleRate;
    return true;
}

bool AudioToMidiWorkflow::extractClipAudio(te::Edit& edit, te::WaveAudioClip& clip, juce::AudioBuffer<float>& outBuffer,
                                           double& outSampleRate, juce::String& error, const std::function<bool()>& shouldAbort)
{
    return read(edit, describe(clip), outBuffer, outSampleRate, error, shouldAbort);
}

bool AudioToMidiWorkflow::renderClipAudio(te::Edit& edit, te::Clip& clip, juce::AudioBuffer<float>& outBuffer,
                                          double& outSampleRate, juce::String& error, const std::function<bool()>& shouldAbort)
{
    return read(edit, describe(clip, true), outBuffer, outSampleRate, error, shouldAbort);
}

std::vector<DetectedChord> AudioToMidiWorkflow::parseChordStripOverride(const juce::String& text,
                                                                        double beatsPerBar,
                                                                        double totalQuarterBeats)
{
    std::vector<DetectedChord> out;
    const auto trimmed = text.trim();
    if (trimmed.isEmpty() || beatsPerBar <= 0.0)
        return out;

    juce::StringArray bars = juce::StringArray::fromTokens(trimmed, "|", "");
    while (! bars.isEmpty() && bars[bars.size() - 1].trim().isEmpty())
        bars.remove(bars.size() - 1);

    if (bars.isEmpty())
        return out;

    for (int barIdx = 0; barIdx < bars.size(); ++barIdx) {
        const auto barTokens = juce::StringArray::fromTokens(bars[barIdx].trim(), " ,;\t", "");
        juce::StringArray validChords;
        for (const auto& tok : barTokens) {
            const auto t = tok.trim();
            if (t.isNotEmpty())
                validChords.add(t);
        }
        if (validChords.isEmpty())
            continue;

        const double barStart = static_cast<double>(barIdx) * beatsPerBar;
        const double subStep = beatsPerBar / static_cast<double>(validChords.size());
        for (int cIdx = 0; cIdx < validChords.size(); ++cIdx) {
            const auto symbol = validChords[cIdx];
            const auto parsed = ComposeEngine::parseChordSymbol(symbol);
            if (! parsed.has_value())
                continue;

            DetectedChord dc;
            dc.startBeat = barStart + static_cast<double>(cIdx) * subStep;
            dc.endBeat = barStart + static_cast<double>(cIdx + 1) * subStep;
            dc.rootPc = parsed->rootPc;
            dc.bassPc = parsed->bassPc >= 0 ? parsed->bassPc : parsed->rootPc;
            dc.name = symbol;
            dc.confidence = 1.0;
            out.push_back(dc);
        }
    }

    if (! out.empty() && totalQuarterBeats > 0.0) {
        for (auto& c : out) {
            if (c.startBeat >= totalQuarterBeats)
                c.endBeat = c.startBeat;
            else
                c.endBeat = std::min(c.endBeat, std::max(totalQuarterBeats, c.startBeat + beatsPerBar));
        }
        out.erase(std::remove_if(out.begin(), out.end(), [](const DetectedChord& c) {
            return c.endBeat <= c.startBeat + 1.0e-6;
        }), out.end());
    }

    return out;
}

double AudioToMidiWorkflow::firstBarBeat(const AudioToMidiResult& result)
{
    if (! result.beatGrid.ok || ! std::isfinite(result.beatGrid.firstDownbeatSeconds))
        return 0.0;
    return AudioToMidiEngine::secondsToQuarterBeats(std::max(0.0, result.beatGrid.firstDownbeatSeconds),
                                                    result.beatGrid, result.beatGrid.bpm);
}

juce::String AudioToMidiWorkflow::formatChordStrip(const AudioToMidiResult& result)
{
    const double bpb = static_cast<double>(std::max(1, result.beatGrid.numerator))
                       * (4.0 / static_cast<double>(std::max(1, result.beatGrid.denominator)));
    const double firstBar = firstBarBeat(result);
    double end = 0.0;
    for (const auto& chord : result.inferredChords)
        end = std::max(end, chord.endBeat);

    juce::StringArray bars;
    for (double bar = firstBar; bar < end - 0.5 || (bars.isEmpty() && end > 0.0); bar += bpb) {
        juce::StringArray names;
        for (const auto& chord : result.inferredChords) {
            const double sounds = std::min(chord.endBeat, bar + bpb) - std::max(chord.startBeat, bar);
            const auto name = chord.name.trim();
            if (name.isNotEmpty() && sounds >= 0.5 && (names.isEmpty() || names[names.size() - 1] != name))
                names.add(name);
        }
        bars.add(names.joinIntoString(" "));
    }
    return bars.joinIntoString(" | ").trimCharactersAtEnd(" |");
}

void AudioToMidiWorkflow::giveTranscriptionSound(AudioSession& session,
                                                 te::AudioTrack& track,
                                                 AudioToMidiMode mode,
                                                 bool asyncInstrumentLoad)
{
    auto& edit = session.getEdit();
    track.state.setProperty(juce::Identifier("kantusTrackKind"), "midi", &edit.getUndoManager());

    auto& library = PatchLibrary::shared();
    library.refresh();

    if (const auto* patch = library.findPatch(transcriptionPatchId(mode)))
        if (library.loadPatchInto(edit, track, *patch, nullptr, asyncInstrumentLoad, false))
            return;

    // The patch files are missing: the built-in synth still makes the notes audible.
    session.getPluginHostManager().insertBuiltInOnTrack(track, StarterInstrumentPlugin::xmlTypeName, 0);
}

AudioToMidiApplyReceipt AudioToMidiWorkflow::applyToEdit(AudioSession& session,
                                                         te::WaveAudioClip* sourceClip,
                                                         const AudioToMidiResult& result,
                                                         const AudioToMidiApplyOptions& options)
{
    AudioToMidiApplyReceipt receipt;

    if (! result.ok) {
        receipt.error = result.error.isNotEmpty() ? result.error : "Audio transcription failed.";
        return receipt;
    }

    auto& edit = session.getEdit();

    juce::String label = options.undoLabel.trim();
    if (label.isEmpty()) {
        if (options.buildBackingBand)
            label = "Hum to Band";
        else if (options.applyTempo && options.applyChords && ! options.writeMidi)
            label = "Extract Tempo and Chords";
        else
            label = "Turn into Notes";
    }

    undo::beginTransaction(edit, label);
    undo::BatchScope scope;

    // Where the take begins in the song: its first downbeat when the song adapts to it.
    auto originTime = sourceClip != nullptr
                          ? sourceClip->getPosition().getStart()
                          : te::TimePosition::fromSeconds(0.0);
    double originBeat = edit.tempoSequence.toBeats(originTime).inBeats();

    const double bpb = static_cast<double>(std::max(1, result.beatGrid.numerator))
                       * (4.0 / static_cast<double>(std::max(1, result.beatGrid.denominator)));

    const bool adaptsTempo = options.applyTempo && result.beatGrid.ok;
    const double firstDownbeatSeconds = adaptsTempo && std::isfinite(result.beatGrid.firstDownbeatSeconds)
                                            ? std::max(0.0, result.beatGrid.firstDownbeatSeconds)
                                            : 0.0;
    double pickupSeconds = 0.0; // what the take plays before its first downbeat

    // 1. Apply Tempo & Meter Map if requested. The first downbeat goes on a bar line, so that the
    // grid, the metronome and the players count as the take does.
    if (adaptsTempo) {
        TempoMapController tempoCtrl(edit);
        const auto& grid = result.beatGrid;
        const double fixedBpm = std::clamp(grid.bpm, 40.0, 240.0);
        const auto recorded = sourceClip != nullptr ? sourceClip->getPosition() : te::ClipPosition {};
        const bool startsSong = tempoCtrl.getNumTempoPoints() == 1 && tempoCtrl.getNumSignaturePoints() == 1
                                && SongSketch::isBlankForSketch(edit, sourceClip != nullptr ? sourceClip->itemID : te::EditItemID());

        for (const auto& note : result.notes)
            pickupSeconds = std::max(pickupSeconds, firstDownbeatSeconds - note.startSeconds);
        if (pickupSeconds < 0.25 * 60.0 / fixedBpm)
            pickupSeconds = 0.0; // a first note a touch early is the downbeat itself

        const auto setMeter = [&](double beat) {
            if (grid.numerator > 0 && grid.denominator > 0 && (grid.numerator != 4 || grid.denominator != 4))
                tempoCtrl.setSignatureAtBeat(beat, grid.numerator, grid.denominator);
        };

        // An empty song starts at the bar where the recording began: the silence before the first
        // sound is no music. Otherwise the take moves as little as it can.
        const double heardAt = startsSong ? originTime.inSeconds() - (sourceClip != nullptr ? SongSketch::getSilenceCut(*sourceClip) : 0.0)
                                          : originTime.inSeconds() + firstDownbeatSeconds;
        const double heardBeat = edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(std::max(0.0, heardAt))).inBeats();
        int bar = tempoCtrl.getBarNumberForBeat(heardBeat);
        if (tempoCtrl.getBeatForBarNumber(bar + 1) - heardBeat < heardBeat - tempoCtrl.getBeatForBarNumber(bar))
            ++bar;

        if (startsSong) {
            setMeter(0.0);
            tempoCtrl.setTempoAtBeat(0.0, fixedBpm, TempoMapController::kStepCurve);
        }

        const auto timeOfBar = [&](int number) {
            return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(tempoCtrl.getBeatForBarNumber(number)));
        };
        while (timeOfBar(bar).inSeconds() < pickupSeconds - 1.0e-6)
            ++bar; // room for the pickup

        originTime = timeOfBar(bar);
        originBeat = tempoCtrl.getBeatForBarNumber(bar);
        if (! startsSong)
            setMeter(originBeat);

        if (options.rubatoTempoMap && grid.beatSeconds.size() >= 3) {
            const auto downbeat = std::min_element(grid.beatSeconds.begin(), grid.beatSeconds.end(), [&](double a, double b) {
                return std::abs(a - firstDownbeatSeconds) < std::abs(b - firstDownbeatSeconds);
            });
            const auto first = static_cast<std::size_t>(std::distance(grid.beatSeconds.begin(), downbeat));
            double lastWrittenBpm = -1.0;
            for (std::size_t i = first; i + 1 < result.beatGrid.beatSeconds.size(); ++i) {
                const double dt = result.beatGrid.beatSeconds[i + 1] - result.beatGrid.beatSeconds[i];
                if (dt <= 0.15 || dt >= 2.0)
                    continue;

                const double localBpm = std::clamp(60.0 / dt, 40.0, 240.0);
                if (lastWrittenBpm > 0.0 && std::abs(localBpm - lastWrittenBpm) < 0.25)
                    continue;

                const double beatPos = originBeat + static_cast<double>(i - first);
                const auto res = tempoCtrl.setTempoAtBeat(beatPos, localBpm, TempoMapController::kStepCurve);
                if (res.ok) {
                    lastWrittenBpm = localBpm;
                    ++receipt.tempoPointsWritten;
                }
            }
        }

        if (receipt.tempoPointsWritten == 0
            && (startsSong || tempoCtrl.setTempoAtBeat(originBeat, fixedBpm, TempoMapController::kStepCurve).ok))
            receipt.tempoPointsWritten = 1;

        // The recording goes along. What lies before the song's start is cut off its front.
        if (sourceClip != nullptr) {
            const double start = originTime.inSeconds() - firstDownbeatSeconds;
            const double cut = std::max(0.0, -start);
            if (cut < recorded.getLength().inSeconds())
                sourceClip->setPosition({ te::TimeRange(te::TimePosition::fromSeconds(start + cut),
                                                        recorded.getLength() - te::TimeDuration::fromSeconds(cut)),
                                          recorded.getOffset() + te::TimeDuration::fromSeconds(cut) });
        }
    }

    const double fallbackBpm = result.beatGrid.bpm > 20.0
                                   ? result.beatGrid.bpm
                                   : edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(originBeat)).getBpm();

    // Everything lands by time: a moment in the take becomes a beat on the project's own tempo map
    // (adapted above or not), so notes, bends and chords sit under the audio whatever the tempo.
    // Beats count from the origin; those of a pickup are negative.
    const auto toProjectBeat = [&edit, originTime, originBeat, firstDownbeatSeconds, pickupSeconds](double secondsInTake) {
        const double shifted = std::max(-pickupSeconds, secondsInTake - firstDownbeatSeconds);
        return edit.tempoSequence.toBeats(originTime + te::TimeDuration::fromSeconds(shifted))
                   .inBeats()
               - originBeat;
    };
    const double pickupBeats = pickupSeconds > 0.0
                                   ? std::min(originBeat, std::ceil(-toProjectBeat(firstDownbeatSeconds - pickupSeconds) - 1.0e-6))
                                   : 0.0;
    const double approxDurationBeats = std::max(1.0, toProjectBeat(result.audioDurationSeconds));
    const double detectedDurationBeats = std::max(
        bpb,
        AudioToMidiEngine::secondsToQuarterBeats(result.audioDurationSeconds, result.beatGrid, fallbackBpm));
    const double quantize = std::clamp(options.quantizeStrength, 0.0, 1.0);
    receipt.firstDownbeatProjectBeat = result.beatGrid.ok
                                           ? originBeat + toProjectBeat(std::max(0.0, result.beatGrid.firstDownbeatSeconds))
                                           : originBeat;

    // 2. Write transcribed MIDI clip & pitch bends if requested.
    if (options.writeMidi && ! result.notes.empty()) {
        te::AudioTrack* targetTrack = options.targetTrackId.isNotEmpty()
                                          ? findAudioTrackById(edit, options.targetTrackId)
                                          : nullptr;
        bool createdTrack = false;
        auto* recordingTrack = sourceClip != nullptr ? sourceClip->getTrack() : nullptr;
        const bool replaces = options.notesReplaceRecording && recordingTrack != nullptr;
        if (targetTrack == nullptr) {
            const auto place = replaces ? te::TrackInsertPoint(recordingTrack->getParentFolderTrack(), recordingTrack)
                                        : te::TrackInsertPoint::getEndOfTracks(edit);
            targetTrack = edit.insertNewAudioTrack(place, nullptr, true).get();
            createdTrack = (targetTrack != nullptr);
        }

        if (targetTrack == nullptr) {
            receipt.error = "Could not create or find target MIDI track.";
            return receipt;
        }

        // By the track the recording is on: a take's own name is long and says less.
        const auto from = recordingTrack != nullptr && recordingTrack->getName().isNotEmpty() ? recordingTrack->getName()
                          : sourceClip != nullptr                                            ? sourceClip->getName()
                                                                                             : juce::String();
        const auto notesName = from.isNotEmpty() ? from + " MIDI" : juce::String("Transcribed MIDI");

        if (createdTrack) {
            targetTrack->setName(replaces && result.resolvedMode == AudioToMidiMode::drumsPercussion
                                     ? juce::String("Drum Kit") : notesName);
            giveTranscriptionSound(session, *targetTrack, result.resolvedMode,
                                   options.asyncInstrumentLoad);
        }

        double maxEndRelBeat = approxDurationBeats;
        for (const auto& note : result.notes)
            maxEndRelBeat = std::max(maxEndRelBeat, toProjectBeat(note.startSeconds + note.durationSeconds));

        const auto clipStart = te::BeatPosition::fromBeats(originBeat - pickupBeats);
        const auto clipEnd = te::BeatPosition::fromBeats(originBeat + std::max(1.0, maxEndRelBeat));
        const auto clipTimeStart = edit.tempoSequence.toTime(clipStart);
        const auto clipTimeEnd = edit.tempoSequence.toTime(clipEnd);

        const auto regionName = result.resolvedMode == AudioToMidiMode::drumsPercussion ? juce::String("Drums") : notesName;
        auto midiClip = targetTrack->insertMIDIClip(regionName, te::TimeRange(clipTimeStart, clipTimeEnd), nullptr);
        if (midiClip == nullptr) {
            receipt.error = "Failed to insert MIDI clip.";
            return receipt;
        }

        auto* um = &edit.getUndoManager();

        std::vector<MidiBatchNote> batchNotes;
        std::vector<MidiBatchController> batchControllers;
        batchNotes.reserve(result.notes.size());

        for (const auto& note : result.notes) {
            const int pitch = juce::jlimit(0, 127, note.pitch);
            const int velocity = juce::jlimit(1, 127, note.velocity);
            const double sungStart = toProjectBeat(note.startSeconds);
            const double lenBeats = std::max(0.0625, toProjectBeat(note.startSeconds + note.durationSeconds) - sungStart);

            // Quantize on the project's absolute 1/16 grid; the note keeps its length, its bends move with it.
            double shift = 0.0;
            if (quantize > 0.0) {
                const double absStart = originBeat + sungStart;
                shift = quantize * (std::round(absStart / 0.25) * 0.25 - absStart);
            }
            const double startRel = std::max(0.0, sungStart + shift + pickupBeats);

            MidiBatchNote bn;
            bn.pitch = pitch;
            bn.startBeat = startRel;
            bn.lengthBeats = lenBeats;
            bn.velocity = velocity;
            bn.colour = 0;
            batchNotes.push_back(bn);

            if (options.writePitchBends && ! note.pitchBendCents.empty()) {
                for (const auto& [offsetSec, cents] : note.pitchBendCents) {
                    const double relBeat = toProjectBeat(note.startSeconds + offsetSec) + shift + pickupBeats;
                    const int wheel = static_cast<int>(std::clamp(
                        8192L + std::lround((cents / 200.0) * 8191.0), 0L, 16383L));
                    MidiBatchController bc;
                    bc.beat = std::max(0.0, relBeat);
                    bc.type = te::MidiControllerEvent::pitchWheelType;
                    bc.value = wheel;
                    batchControllers.push_back(bc);
                }
                // Reset pitch wheel cleanly at note end.
                MidiBatchController reset;
                reset.beat = startRel + lenBeats;
                reset.type = te::MidiControllerEvent::pitchWheelType;
                reset.value = 8192;
                batchControllers.push_back(reset);
            }
        }

        MidiBatchWriteOptions writeOpts;
        writeOpts.replaceNotes = true;
        writeOpts.replaceControllers = true;
        writeOpts.keepSysex = true;
        writeMidiBatchToClip(*midiClip, batchNotes, batchControllers, writeOpts, um);
        receipt.noteCount = static_cast<int>(batchNotes.size());
        receipt.pitchBendCount = static_cast<int>(batchControllers.size());
        // Preserve previous count of bend points (excluding reset events) in receipt if any resets were added.
        if (options.writePitchBends && ! batchControllers.empty()) {
            int bendPoints = 0;
            for (const auto& note : result.notes)
                bendPoints += static_cast<int>(note.pitchBendCents.size());
            receipt.pitchBendCount = bendPoints;
        }

        if (replaces)
            sourceClip->setMuted(true);

        receipt.midiTrackId = targetTrack->itemID.toString();
        receipt.midiClipId = midiClip->itemID.toString();
    }

    // 3. Apply Global Chord Track if requested.
    std::vector<DetectedChord> chordsToWrite;
    // Chord beats (inferred or typed per bar) count on the take's detected grid; they go through
    // seconds to the project's tempo like the notes.
    if (options.overrideChordProgression.trim().isNotEmpty()) {
        const double firstBar = firstBarBeat(result);
        chordsToWrite = parseChordStripOverride(options.overrideChordProgression, bpb,
                                                std::max(bpb, detectedDurationBeats - firstBar));
        for (auto& chord : chordsToWrite) {
            chord.startBeat = chord.startBeat < 1.0e-6 ? 0.0 : chord.startBeat + firstBar; // the first covers a pickup
            chord.endBeat += firstBar;
        }
    } else
        chordsToWrite = result.inferredChords;

    if (options.applyChords && ! chordsToWrite.empty()) {
        std::vector<ChordController::ChordInfo> infos;
        infos.reserve(chordsToWrite.size());
        double rangeEndBeat = originBeat + approxDurationBeats;
        // The first chord starts on the bar line, not with a pickup.
        const auto detectedToProject = [&](double detectedBeat) {
            return std::max(0.0, toProjectBeat(AudioToMidiEngine::quarterBeatsToSeconds(detectedBeat, result.beatGrid, fallbackBpm)));
        };

        for (const auto& c : chordsToWrite) {
            if (c.endBeat <= c.startBeat + 1.0e-6 || c.name.trim().isEmpty())
                continue;
            ChordController::ChordInfo info;
            info.startBeat = originBeat + detectedToProject(c.startBeat);
            info.lengthBeats = detectedToProject(c.endBeat) - detectedToProject(c.startBeat);
            if (info.lengthBeats <= 1.0e-6)
                continue;
            info.name = c.name.trim();
            rangeEndBeat = std::max(rangeEndBeat, info.startBeat + info.lengthBeats);
            infos.push_back(info);
        }

        if (! infos.empty()
            && ChordController::replaceChordsInRange(edit, infos, originBeat, rangeEndBeat, label)) {
            receipt.chordsWritten = static_cast<int>(infos.size());
        }
    }

    // 4. Hum to Band: one player per checked band pick. They hear the whole song, so the bass hears
    // the drums as well as the hum. Whoever sets up the rest of the song has them write.
    if (options.buildBackingBand) {
        if (auto* controller = session.getKomitesController()) {
            const auto picks = bandPicksForInstruments(options.bandInstruments);
            std::vector<BandMember> members;
            members.reserve(picks.size());

            for (const auto& pick : picks) {
                if (pick.preset == nullptr)
                    continue;

                BandMember member;
                member.presetId = pick.preset->id;
                member.role = pick.role;
                member.trackName = pick.trackName;
                if (options.bandFeel.isNotEmpty())
                    member.styleText = juce::String(pick.preset->prompt) + ", " + options.bandFeel;
                members.push_back(member);
            }

            const auto band = BandBuilder::createPlayers(edit, session.getProjectController(),
                                                         *controller, session.getKomitesService(),
                                                         members, {}, BandStart::writes);
            receipt.bandTrackIds = band.createdTrackIds;

            undo::nameTransaction(edit, "Hum to Band");
        }
    }

    receipt.ok = true;
    juce::StringArray parts;
    const auto count = [&parts](int number, const juce::String& what) {
        if (number > 0)
            parts.add(juce::String(number) + " " + what + (number == 1 ? "" : "s"));
    };
    count(receipt.noteCount, "note");
    count(receipt.tempoPointsWritten, "tempo change");
    count(receipt.chordsWritten, "chord");
    count(receipt.bandTrackIds.size(), "Magenta player");
    receipt.summary = parts.isEmpty() ? juce::String("Nothing was added.")
                                      : juce::String("Added ") + parts.joinIntoString(", ") + ".";

    return receipt;
}

} // namespace kantus
