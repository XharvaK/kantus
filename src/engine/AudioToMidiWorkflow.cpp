#include "engine/AudioToMidiWorkflow.h"

#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/ProjectController.h"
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

/** Maps a requested instrument name to its band pick id. Unknown names play keys. */
juce::String bandPickIdForInstrument (const juce::String& instrument)
{
    const auto name = instrument.trim().toLowerCase();

    if (name == "drum" || name == "drums" || name == "drummer"
        || name == "percussion" || name == "perc")
        return "drums";

    if (name == "bass")
        return "bass";

    if (name == "drums+bass" || name == "bass+drums")
        return "drums+bass";

    if (name == "guitar")
        return "guitar";

    return "keys";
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

std::vector<BandPick> bandPicksForInstruments (const juce::StringArray& requested)
{
    juce::StringArray ids;

    for (const auto& raw : requested) {
        if (raw.trim().isNotEmpty())
            ids.addIfNotAlreadyThere (bandPickIdForInstrument(raw));
    }

    if (ids.isEmpty()) {
        ids.add ("drums");
        ids.add ("bass");
    }

    if (ids.contains ("drums+bass")) {
        ids.removeString ("drums");
        ids.removeString ("bass");
    }

    juce::StringArray order;
    order.add ("drums+bass");
    order.add ("drums");
    order.add ("bass");
    order.add ("keys");
    order.add ("guitar");

    std::vector<BandPick> picks;

    for (const auto& id : order) {
        if (! ids.contains (id))
            continue;

        BandPick pick;
        pick.id = id;

        if (id == "drums") {
            pick.role = "drums";
            pick.preset = komites::KomitesPresets::firstForRole ("drums");
            pick.trackName = pick.preset != nullptr ? juce::String (pick.preset->label) : juce::String();
        } else if (id == "bass") {
            pick.role = "bass";
            pick.preset = komites::KomitesPresets::firstForRole ("bass");
            pick.trackName = pick.preset != nullptr ? juce::String (pick.preset->label) : juce::String();
        } else if (id == "drums+bass") {
            pick.role = "bass+drums";
            pick.preset = komites::KomitesPresets::firstForRole ("bass");
            pick.trackName = "Drums and Bass";
        } else if (id == "keys") {
            pick.role = "other";
            pick.preset = komites::KomitesPresets::firstForFamily ("Keys");
            pick.trackName = pick.preset != nullptr ? juce::String (pick.preset->label) : juce::String();
        } else if (id == "guitar") {
            pick.role = "other";
            pick.preset = komites::KomitesPresets::firstForFamily ("Guitar");
            pick.trackName = pick.preset != nullptr ? juce::String (pick.preset->label) : juce::String();
        }

        picks.push_back (pick);
    }

    return picks;
}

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
    setProp(obj, "bandTrackIds", makeStrArr(bandTrackIds));
    setProp(obj, "stagedTrackIds", makeStrArr(stagedTrackIds));
    setProp(obj, "summary", summary);
    return obj;
}

bool AudioToMidiWorkflow::extractClipAudio(te::Edit& edit,
                                           te::WaveAudioClip& clip,
                                           juce::AudioBuffer<float>& outBuffer,
                                           double& outSampleRate,
                                           juce::String& error,
                                           const std::function<bool()>& shouldAbort)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    const auto pos = clip.getPosition();
    const double lengthSec = pos.getLength().inSeconds();
    if (lengthSec <= 0.005) {
        error = "Audio clip duration is empty.";
        return false;
    }

    auto sourceFile = clip.getOriginalFile();
    if (! sourceFile.existsAsFile()) {
        const auto audioFile = clip.getAudioFile().getFile();
        if (audioFile.existsAsFile())
            sourceFile = audioFile;
    }

    if (! sourceFile.existsAsFile()) {
        error = "The clip's audio file is missing.";
        return false;
    }

    const double speed = std::max(0.05, clip.getSpeedRatio());
    const bool needsTimelineRender = clip.isLooping()
                                     || clip.getAutoTempo()
                                     || clip.getActualTimeStretchMode() != te::TimeStretcher::disabled;

    if (! needsTimelineRender) {
        if (shouldAbort && shouldAbort()) {
            error = "Cancelled";
            return false;
        }

        if (std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(sourceFile));
            reader != nullptr && reader->sampleRate > 0.0 && reader->numChannels > 0) {
            const double sr = reader->sampleRate;
            const juce::int64 maxSamples = static_cast<juce::int64>(sr * 600.0);
            const juce::int64 startSample = std::max<juce::int64>(
                0, static_cast<juce::int64>(std::llround(pos.getOffset().inSeconds() * sr)));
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

    // Fallback: offline render of the clip's track range. Looped, stretched and speed clips
    // take this path too so loops and timeline mapping are honoured.
    if (shouldAbort && shouldAbort()) {
        error = "Cancelled";
        return false;
    }

    auto* track = clip.getTrack();
    if (track == nullptr) {
        error = "Audio file could not be read and clip has no track.";
        return false;
    }

    TempWavGuard temp;
    juce::Array<te::Track*> tracks;
    tracks.add(track);

    if (! analysis::renderRangeToWav(edit, tracks, false,
                                     te::TimeRange(pos.getStart(), pos.getEnd()), temp.file,
                                     shouldAbort)) {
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

AudioToMidiApplyReceipt AudioToMidiWorkflow::applyToEdit(AudioSession& session,
                                                         te::WaveAudioClip* sourceClip,
                                                         const AudioToMidiResult& result,
                                                         const AudioToMidiApplyOptions& options)
{
    AudioToMidiApplyReceipt receipt;
    juce::StringArray stagedNames;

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
            label = "Audio to MIDI";
    }

    undo::beginTransaction(edit, label);
    undo::BatchScope scope;

    const auto clipStartTime = sourceClip != nullptr
                                   ? sourceClip->getPosition().getStart()
                                   : te::TimePosition::fromSeconds(0.0);
    double clipStartBeat = edit.tempoSequence.toBeats(clipStartTime).inBeats();

    const double bpb = static_cast<double>(std::max(1, result.beatGrid.numerator))
                       * (4.0 / static_cast<double>(std::max(1, result.beatGrid.denominator)));

    // A detected pickup or delayed first downbeat shifts the take against bar 1.
    // Move the clip back by the pickup, as SmartTempo::conformClip does (trimming the
    // source offset when the clip starts at zero), so the first downbeat lands on the
    // existing clip start and the tempo/meter anchor below sits on that downbeat.
    const double firstDownbeatSeconds = (options.applyTempo && result.beatGrid.ok
                                         && std::isfinite(result.beatGrid.firstDownbeatSeconds))
                                            ? std::max(0.0, result.beatGrid.firstDownbeatSeconds)
                                            : 0.0;

    if (sourceClip != nullptr && firstDownbeatSeconds > 1.0e-4) {
        const auto pos = sourceClip->getPosition();
        const double currentStart = pos.getStart().inSeconds();
        const double newStart = currentStart - firstDownbeatSeconds;

        if (newStart >= 0.0) {
            sourceClip->setStart(te::TimePosition::fromSeconds(newStart), true, true);
        } else {
            const double advanceOffset = -newStart;

            if (currentStart > 1.0e-4)
                sourceClip->setStart(te::TimePosition::fromSeconds(0.0), true, true);

            sourceClip->setOffset(pos.getOffset() + te::TimeDuration::fromSeconds(advanceOffset));
        }
    }

    // 1. Apply Tempo & Meter Map if requested.
    if (options.applyTempo && result.beatGrid.ok) {
        TempoMapController tempoCtrl(edit);

        if (result.beatGrid.numerator > 0 && result.beatGrid.denominator > 0
            && (result.beatGrid.numerator != 4 || result.beatGrid.denominator != 4)) {
            tempoCtrl.setSignatureAtBeat(std::floor(std::max(0.0, clipStartBeat)),
                                         result.beatGrid.numerator,
                                         result.beatGrid.denominator);
        }

        if (options.rubatoTempoMap && result.beatGrid.beatSeconds.size() >= 3) {
            double lastWrittenBpm = -1.0;
            for (std::size_t i = 0; i + 1 < result.beatGrid.beatSeconds.size(); ++i) {
                const double dt = result.beatGrid.beatSeconds[i + 1] - result.beatGrid.beatSeconds[i];
                if (dt <= 0.15 || dt >= 2.0)
                    continue;

                const double localBpm = std::clamp(60.0 / dt, 40.0, 240.0);
                if (lastWrittenBpm > 0.0 && std::abs(localBpm - lastWrittenBpm) < 0.25)
                    continue;

                const double beatPos = std::max(0.0, clipStartBeat + static_cast<double>(i));
                const auto res = tempoCtrl.setTempoAtBeat(beatPos, localBpm, TempoMapController::kStepCurve);
                if (res.ok) {
                    lastWrittenBpm = localBpm;
                    ++receipt.tempoPointsWritten;
                }
            }
        }

        if (receipt.tempoPointsWritten == 0) {
            const double fixedBpm = std::clamp(result.beatGrid.bpm, 40.0, 240.0);
            const auto res = tempoCtrl.setTempoAtBeat(std::max(0.0, clipStartBeat),
                                                      fixedBpm,
                                                      TempoMapController::kStepCurve);
            if (res.ok)
                receipt.tempoPointsWritten = 1;
        }

        clipStartBeat = edit.tempoSequence.toBeats(clipStartTime).inBeats();
    }

    const double fallbackBpm = result.beatGrid.bpm > 20.0
                                   ? result.beatGrid.bpm
                                   : edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(clipStartBeat)).getBpm();

    // Everything lands by time: a moment in the take becomes a beat on the project's own tempo map
    // (adapted above or not), so notes, bends and chords sit under the audio whatever the tempo.
    const auto toProjectBeat = [&edit, clipStartTime, clipStartBeat, firstDownbeatSeconds](double secondsInTake) {
        const double shifted = std::max(0.0, secondsInTake - firstDownbeatSeconds);
        return edit.tempoSequence.toBeats(clipStartTime + te::TimeDuration::fromSeconds(shifted))
                   .inBeats()
               - clipStartBeat;
    };
    const double approxDurationBeats = std::max(1.0, toProjectBeat(result.audioDurationSeconds));
    const double detectedDurationBeats = std::max(
        bpb,
        AudioToMidiEngine::secondsToQuarterBeats(result.audioDurationSeconds, result.beatGrid, fallbackBpm));
    const double quantize = std::clamp(options.quantizeStrength, 0.0, 1.0);

    // 2. Write transcribed MIDI clip & pitch bends if requested.
    if (options.writeMidi && ! result.notes.empty()) {
        te::AudioTrack* targetTrack = options.targetTrackId.isNotEmpty()
                                          ? findAudioTrackById(edit, options.targetTrackId)
                                          : nullptr;
        bool createdTrack = false;
        if (targetTrack == nullptr) {
            targetTrack = edit.insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(edit), nullptr, true).get();
            createdTrack = (targetTrack != nullptr);
        }

        if (targetTrack == nullptr) {
            receipt.error = "Could not create or find target MIDI track.";
            return receipt;
        }

        if (createdTrack) {
            const juce::String baseName = sourceClip != nullptr && sourceClip->getName().isNotEmpty()
                                              ? sourceClip->getName() + " MIDI"
                                              : juce::String("Transcribed MIDI");
            targetTrack->setName(baseName);
        }

        double maxEndRelBeat = approxDurationBeats;
        for (const auto& note : result.notes)
            maxEndRelBeat = std::max(maxEndRelBeat, toProjectBeat(note.startSeconds + note.durationSeconds));

        const auto clipStart = te::BeatPosition::fromBeats(clipStartBeat);
        const auto clipEnd = te::BeatPosition::fromBeats(clipStartBeat + std::max(1.0, maxEndRelBeat));
        const auto clipTimeStart = edit.tempoSequence.toTime(clipStart);
        const auto clipTimeEnd = edit.tempoSequence.toTime(clipEnd);

        const juce::String clipName = sourceClip != nullptr && sourceClip->getName().isNotEmpty()
                                          ? sourceClip->getName() + " (MIDI)"
                                          : juce::String("Transcribed MIDI");
        auto midiClip = targetTrack->insertMIDIClip(clipName, te::TimeRange(clipTimeStart, clipTimeEnd), nullptr);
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
                const double absStart = clipStartBeat + sungStart;
                shift = quantize * (std::round(absStart / 0.25) * 0.25 - absStart);
            }
            const double startRel = std::max(0.0, sungStart + shift);

            MidiBatchNote bn;
            bn.pitch = pitch;
            bn.startBeat = startRel;
            bn.lengthBeats = lenBeats;
            bn.velocity = velocity;
            bn.colour = 0;
            batchNotes.push_back(bn);

            if (options.writePitchBends && ! note.pitchBendCents.empty()) {
                for (const auto& [offsetSec, cents] : note.pitchBendCents) {
                    const double relBeat = toProjectBeat(note.startSeconds + offsetSec) + shift;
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

        receipt.midiTrackId = targetTrack->itemID.toString();
        receipt.midiClipId = midiClip->itemID.toString();
    }

    // 3. Apply Global Chord Track if requested.
    std::vector<DetectedChord> chordsToWrite;
    // Chord beats (inferred or typed per bar) count on the take's detected grid; they go through
    // seconds to the project's tempo like the notes.
    if (options.overrideChordProgression.trim().isNotEmpty())
        chordsToWrite = parseChordStripOverride(options.overrideChordProgression, bpb, detectedDurationBeats);
    else
        chordsToWrite = result.inferredChords;

    if (options.applyChords && ! chordsToWrite.empty()) {
        std::vector<ChordController::ChordInfo> infos;
        infos.reserve(chordsToWrite.size());
        double rangeEndBeat = clipStartBeat + approxDurationBeats;
        const auto detectedToProject = [&](double detectedBeat) {
            return toProjectBeat(AudioToMidiEngine::quarterBeatsToSeconds(detectedBeat, result.beatGrid, fallbackBpm));
        };

        for (const auto& c : chordsToWrite) {
            if (c.endBeat <= c.startBeat + 1.0e-6 || c.name.trim().isEmpty())
                continue;
            ChordController::ChordInfo info;
            info.startBeat = clipStartBeat + detectedToProject(c.startBeat);
            info.lengthBeats = detectedToProject(c.endBeat) - detectedToProject(c.startBeat);
            if (info.lengthBeats <= 1.0e-6)
                continue;
            info.name = c.name.trim();
            rangeEndBeat = std::max(rangeEndBeat, info.startBeat + info.lengthBeats);
            infos.push_back(info);
        }

        if (! infos.empty()
            && ChordController::replaceChordsInRange(edit, infos, clipStartBeat, rangeEndBeat, label)) {
            receipt.chordsWritten = static_cast<int>(infos.size());
        }
    }

    // 4. Hum to Band: one Komites player per checked band pick, listening to the hum's own track.
    if (options.buildBackingBand) {
        auto* controller = session.getKomitesController();
        // The players listen to the hum's own track. A hum from a file has none, so they listen
        // to the MIDI track that now plays the melody back.
        te::Track* humTrack = sourceClip != nullptr ? sourceClip->getTrack() : nullptr;

        if (humTrack == nullptr && receipt.midiTrackId.isNotEmpty())
            humTrack = findAudioTrackById(edit, receipt.midiTrackId);

        if (controller != nullptr && humTrack != nullptr) {
            const auto humTrackId = humTrack->itemID.toString();
            auto& project = session.getProjectController();

            int livePlayers = 0;

            for (auto* track : te::getAudioTracks(edit)) {
                if (track != nullptr && komites::KomitesController::isPlayerTrack(*track)
                    && (project.isTrackArmed(*track) || project.isTrackMonitoring(*track)))
                    ++livePlayers;
            }

            int voiceCount = 2;
            auto* service = session.getKomitesService();

            if (service != nullptr)
                voiceCount = juce::jmax(1, service->getSettings().voices);

            const int freeVoices = juce::jmax(0, voiceCount - livePlayers);
            const auto picks = bandPicksForInstruments(options.bandInstruments);
            int liveCreated = 0;

            for (const auto& pick : picks) {
                if (pick.preset == nullptr)
                    continue;

                auto* track = controller->createPlayer(pick.preset->id, pick.trackName,
                                                       [&pick] (komites::KomitesController::PlayerState& state) {
                                                           if (pick.role.isNotEmpty())
                                                               state.role = pick.role;
                                                       });
                if (track == nullptr)
                    continue;

                const auto trackId = track->itemID.toString();

                if (liveCreated < freeVoices) {
                    project.setTrackMonitoring(*track, true);

                    if (service != nullptr)
                        service->setWantsLive(trackId, true);

                    ++liveCreated;
                } else {
                    project.setTrackArmed(*track, false);
                    project.setTrackMonitoring(*track, false);

                    if (service != nullptr)
                        service->setWantsLive(trackId, false);

                    receipt.stagedTrackIds.add(trackId);
                    stagedNames.add(pick.trackName);
                }

                auto state = controller->getState(*track);
                if (! state.has_value())
                    continue;

                state->listensTo.add(humTrackId);
                controller->setState(*track, *state);
                receipt.bandTrackIds.add(trackId);
            }

            edit.getUndoManager().setCurrentTransactionName("Hum to Band");
        }
    }

    receipt.ok = true;
    juce::StringArray parts;
    if (receipt.noteCount > 0)
        parts.add(juce::String(receipt.noteCount) + " MIDI notes");
    if (receipt.tempoPointsWritten > 0)
        parts.add(juce::String(receipt.tempoPointsWritten) + " tempo point(s)");
    if (receipt.chordsWritten > 0)
        parts.add(juce::String(receipt.chordsWritten) + " chord(s)");
    if (! receipt.bandTrackIds.isEmpty())
        parts.add(juce::String(receipt.bandTrackIds.size()) + " Komites player(s)");
    receipt.summary = parts.isEmpty() ? juce::String("Nothing written.")
                                      : juce::String("Applied ") + parts.joinIntoString(", ") + ".";

    if (! stagedNames.isEmpty())
        receipt.summary += juce::String(" ") + joinNames(stagedNames)
                           + " wait: two players can play at once. Arm one to swap it in.";

    return receipt;
}

} // namespace kantus
