#include "engine/MidiSongImport.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AutomationController.h"
#include "engine/MarkerController.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/PatchLibrary.h"
#include "engine/ProjectController.h"
#include "engine/SongSketch.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <map>

namespace kantus {
namespace {

constexpr double kLastQuarter = 50000.0; // seven hours at 120: a file that says more is damaged
constexpr int kDrumChannel = 10;

/** The sounds of General MIDI, and the patch of Kantus's own that plays each. With a "~" the patch
    is only a relative, used where the General MIDI bank isn't installed. */
struct GmSound {
    const char* name;
    const char* patch;
};

const std::array<GmSound, 128>& gmSounds()
{
    static const std::array<GmSound, 128> all { {
        { "Grand Piano", "ap.studio_grand" }, { "Bright Piano", "ap.bright_pop_piano" }, { "Electric Grand", "~ap.bright_pop_piano" }, { "Honky-Tonk Piano", "ap.upright_tack_piano" },
        { "Electric Piano", "ep.classic_suitcase_rhodes" }, { "FM Electric Piano", "ep.fm_crystal_ep" }, { "Harpsichord", "~org.funky_clavinet" }, { "Clavinet", "org.funky_clavinet" },
        { "Celesta", "~syn.fm_bell_lead" }, { "Glockenspiel", "~syn.fm_bell_lead" }, { "Music Box", "~syn.fm_bell_lead" }, { "Vibraphone", "~syn.fm_bell_lead" },
        { "Marimba", "~syn.arp_glass_pluck" }, { "Xylophone", "~syn.arp_glass_pluck" }, { "Tubular Bells", "~syn.fm_bell_lead" }, { "Dulcimer", "~gtr.acoustic_steel_fingerpick" },
        { "Organ", "org.gospel_b3_tonewheel" }, { "Percussive Organ", "org.jazz_percussive_organ" }, { "Rock Organ", "org.phased_soul_organ" }, { "Church Organ", "org.warm_cathedral_organ" },
        { "Reed Organ", "~org.indie_combo_organ" }, { "Accordion", "~org.indie_combo_organ" }, { "Harmonica", "~org.indie_combo_organ" }, { "Bandoneon", "~org.indie_combo_organ" },
        { "Nylon Guitar", "gtr.intimate_nylon_guitar" }, { "Steel Guitar", "gtr.acoustic_steel_fingerpick" }, { "Jazz Guitar", "gtr.warm_jazz_archtop" }, { "Clean Guitar", "gtr.clean_chorus_twin" },
        { "Muted Guitar", "~gtr.indie_jangle_rhythm" }, { "Overdriven Guitar", "gtr.edge_of_breakup_crunch" }, { "Distorted Guitar", "gtr.lead_sustain_stack" }, { "Guitar Harmonics", "~gtr.dotted_eighth_ambient_clean" },
        { "Upright Bass", "bass.warm_upright_acoustic" }, { "Fingered Bass", "bass.fingered_studio_p_bass" }, { "Picked Bass", "bass.picked_indie_rock_bass" }, { "Fretless Bass", "bass.fretless_chorus_bass" },
        { "Slap Bass", "~bass.fingered_studio_p_bass" }, { "Slap Bass", "~bass.fingered_studio_p_bass" }, { "Synth Bass", "bass.funky_synth_boogie_bass" }, { "Round Synth Bass", "syn.sub_round_bass" },
        { "Violin", "~str.intimate_chamber_strings" }, { "Viola", "~str.intimate_chamber_strings" }, { "Cello", "str.warm_cello_section" }, { "Double Bass", "~str.warm_cello_section" },
        { "Tremolo Strings", "~str.studio_string_ensemble" }, { "Pizzicato Strings", "str.pizzicato_plucks" }, { "Harp", "~gtr.intimate_nylon_guitar" }, { "Timpani", "~str.pizzicato_plucks" },
        { "Strings", "str.studio_string_ensemble" }, { "Slow Strings", "str.cinematic_swell_strings" }, { "Synth Strings", "str.hybrid_synth_strings" }, { "Synth Strings", "str.hybrid_synth_strings" },
        { "Choir", "~syn.glass_pad" }, { "Voices", "~syn.glass_pad" }, { "Synth Voice", "~syn.glass_pad" }, { "Orchestra Hit", "~brass.eighties_synth_brass" },
        { "Trumpet", "~brass.warm_flugelhorn" }, { "Trombone", "~brass.orchestral_french_horns" }, { "Tuba", "~brass.orchestral_french_horns" }, { "Muted Trumpet", "~brass.warm_flugelhorn" },
        { "French Horns", "brass.orchestral_french_horns" }, { "Brass", "brass.soul_section_horns" }, { "Synth Brass", "brass.eighties_synth_brass" }, { "Synth Brass", "brass.eighties_synth_brass" },
        { "Soprano Sax", "~brass.tenor_saxophone" }, { "Alto Sax", "~brass.tenor_saxophone" }, { "Tenor Sax", "brass.tenor_saxophone" }, { "Baritone Sax", "~brass.tenor_saxophone" },
        { "Oboe", "~brass.mellow_concert_flute" }, { "English Horn", "~brass.mellow_concert_flute" }, { "Bassoon", "~brass.tenor_saxophone" }, { "Clarinet", "~brass.mellow_concert_flute" },
        { "Piccolo", "~brass.mellow_concert_flute" }, { "Flute", "brass.mellow_concert_flute" }, { "Recorder", "~brass.mellow_concert_flute" }, { "Pan Flute", "~brass.mellow_concert_flute" },
        { "Blown Bottle", "~brass.mellow_concert_flute" }, { "Shakuhachi", "~brass.mellow_concert_flute" }, { "Whistle", "~brass.mellow_concert_flute" }, { "Ocarina", "~brass.mellow_concert_flute" },
        { "Synth Lead", "syn.mono_lead" }, { "Synth Lead", "syn.mono_lead" }, { "Soft Lead", "syn.soft_solo_lead" }, { "Soft Lead", "syn.soft_solo_lead" },
        { "Synth Lead", "syn.retro_sync_lead" }, { "Voice Lead", "~syn.soft_solo_lead" }, { "Synth Lead", "syn.retro_sync_lead" }, { "Bass and Lead", "syn.mono_lead" },
        { "Glass Pad", "syn.glass_pad" }, { "Warm Pad", "syn.analog_warm_pad" }, { "Synth Pad", "syn.juno_chorus_pad" }, { "Choir Pad", "~syn.glass_pad" },
        { "Bowed Pad", "~syn.glass_pad" }, { "Metallic Pad", "~syn.glass_pad" }, { "Halo Pad", "~syn.cinematic_swell_pad" }, { "Sweeping Pad", "syn.cinematic_swell_pad" },
        { "Rain", "~syn.glass_pad" }, { "Soundtrack", "~syn.cinematic_swell_pad" }, { "Crystal", "~syn.fm_bell_lead" }, { "Atmosphere", "~syn.glass_pad" },
        { "Brightness", "~syn.glass_pad" }, { "Goblins", "~syn.cinematic_swell_pad" }, { "Echoes", "~syn.glass_pad" }, { "Sci-Fi", "~syn.cinematic_swell_pad" },
        { "Sitar", "~gtr.acoustic_steel_fingerpick" }, { "Banjo", "~gtr.acoustic_steel_fingerpick" }, { "Shamisen", "~gtr.intimate_nylon_guitar" }, { "Koto", "~gtr.intimate_nylon_guitar" },
        { "Kalimba", "~syn.arp_glass_pluck" }, { "Bagpipe", "~org.indie_combo_organ" }, { "Fiddle", "~str.intimate_chamber_strings" }, { "Shanai", "~brass.tenor_saxophone" },
        { "Bells", "~syn.fm_bell_lead" }, { "Agogo", "~syn.arp_glass_pluck" }, { "Steel Drums", "~syn.arp_glass_pluck" }, { "Woodblock", "~syn.arp_glass_pluck" },
        { "Taiko", "~str.pizzicato_plucks" }, { "Toms", "~str.pizzicato_plucks" }, { "Synth Drum", "~str.pizzicato_plucks" }, { "Reversed Cymbal", "~syn.cinematic_swell_pad" },
        { "Fret Noise", "~gtr.acoustic_steel_fingerpick" }, { "Breath", "~brass.mellow_concert_flute" }, { "Seashore", "~syn.cinematic_swell_pad" }, { "Birds", "~brass.mellow_concert_flute" },
        { "Telephone", "~syn.fm_bell_lead" }, { "Helicopter", "~syn.cinematic_swell_pad" }, { "Applause", "~syn.cinematic_swell_pad" }, { "Gunshot", "~str.pizzicato_plucks" },
    } };
    return all;
}

/** Quarter notes and the engine's beats, which are eighths in 6/8. */
class Meters {
public:
    explicit Meters(const te::Edit& edit)
    {
        for (int i = 0; i < edit.tempoSequence.getNumTimeSigs(); ++i)
            if (const auto* signature = edit.tempoSequence.getTimeSig(i))
                add(signature->getStartBeat().inBeats(), juce::jmax(1, signature->denominator.get()));
        if (all.empty())
            add(0.0, 4);
    }

    double quarterAt(double beat) const
    {
        const auto* here = &all.front();
        for (const auto& one : all)
            if (one.beat <= beat + 1.0e-9)
                here = &one;
        return here->quarter + (beat - here->beat) * 4.0 / here->denominator;
    }

    double beatAt(double quarter) const
    {
        const auto* here = &all.front();
        for (const auto& one : all)
            if (one.quarter <= quarter + 1.0e-9)
                here = &one;
        return here->beat + (quarter - here->quarter) * here->denominator / 4.0;
    }

private:
    struct One {
        double beat, quarter;
        int denominator;
    };

    void add(double beat, int denominator)
    {
        const double quarter = all.empty() ? 0.0 : all.back().quarter + (beat - all.back().beat) * 4.0 / all.back().denominator;
        all.push_back({ beat, quarter, denominator });
    }

    std::vector<One> all;
};

bool isWorthKeeping(int controller)
{
    // What the instruments read. Volume and pan go to the fader; the rest is about other machines.
    switch (controller) {
        case 1: case 2: case 6: case 11: case 38: case 64: case 65: case 66: case 67: case 74: case 100: case 101: return true;
        default: return false;
    }
}

void fail(juce::String* error, const char* text)
{
    if (error != nullptr)
        *error = text;
}

juce::File gmBank()
{
    const auto file = PatchLibrary::contentRoot().getChildFile("GM/GeneralUserGS/GeneralUser-GS.sf2");
    return file.existsAsFile() ? file : juce::File();
}

bool isReady(const PatchInfo& patch)
{
    return patch.preferredKind.isEmpty() || patch.preferredKind == "none" || PatchLibrary::resolvePreferredInstrument(patch).existsAsFile();
}

/** The kit for a drum part: the one its program asks for, if it has every drum the part plays. */
const PatchInfo* kitFor(const MidiFileSong::Part& part)
{
    const char* wanted = part.program == 24                          ? "edrum.electro_crunch_kit"
                         : part.program == 25                        ? "edrum.classic_analog_808"
                         : part.program == 40                        ? "drum.brush_ballad_kit"
                         : part.program >= 16 && part.program <= 23 ? "drum.heavy_rock_kit_red_zeppelin"
                                                                     : "drum.studio_tight_kit_black_pearl";
    auto& library = PatchLibrary::shared();
    for (const auto* id : { wanted, "drum.studio_tight_kit_black_pearl", "drum.open_room_kit_salamander" }) {
        const auto* patch = library.findPatch(id);
        if (patch == nullptr || ! isReady(*patch) || ! patch->capabilities.has_value())
            continue;
        const auto& drums = patch->capabilities->percussionMap;
        if (std::all_of(part.notes.begin(), part.notes.end(), [&drums](const auto& note) { return drums.count(note.pitch) > 0; }))
            return patch;
    }
    return nullptr;
}

bool giveGmSound(te::AudioTrack& track, int bank, int program)
{
    const auto file = gmBank();
    if (file == juce::File())
        return false;
    int preset = StarterInstrumentPlugin::findSf2Preset(file, bank, program);
    if (preset < 0 && bank == 128)
        preset = StarterInstrumentPlugin::findSf2Preset(file, bank, 0);
    if (preset < 0)
        return false;

    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, StarterInstrumentPlugin::xmlTypeName);
    auto plugin = track.pluginList.insertPlugin(state, 0);
    auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
    if (instrument == nullptr)
        return false;
    instrument->initialiseFully();
    return instrument->loadSf2FileAsync(file, preset);
}

void giveSound(te::AudioTrack& track, const MidiFileSong::Part& part)
{
    auto& library = PatchLibrary::shared();
    const auto load = [&](const PatchInfo* patch) {
        juce::String error;
        return patch != nullptr && library.loadPatchInto(track.edit, track, *patch, &error, true, false);
    };

    if (part.drums) {
        if (load(kitFor(part)) || giveGmSound(track, 128, juce::jmax(0, part.program)))
            return;
        load(library.findPatch("drum.studio_tight_kit_black_pearl"));
        return;
    }

    const juce::String id = part.program < 0 ? "ep.classic_suitcase_rhodes" : gmSounds()[static_cast<std::size_t>(part.program)].patch;
    const auto* patch = library.findPatch(id.trimCharactersAtStart("~"));
    if (! id.startsWith("~") && patch != nullptr && isReady(*patch) && load(patch))
        return;
    if (part.program < 0 || ! giveGmSound(track, 0, part.program))
        load(patch);
}

/** The file's volume on the fader, where 100 is as loud as a new track, and its rides on the curve. */
void setLevels(te::AudioTrack& track, const MidiFileSong::Part& part, const std::function<double(double)>& beatAt)
{
    auto* fader = track.getVolumePlugin();
    if (fader == nullptr || fader->volParam == nullptr)
        return;

    if (part.pan >= 0)
        fader->setPan(juce::jlimit(-1.0f, 1.0f, static_cast<float>(part.pan - 64) / 63.0f));
    if (part.volumes.empty())
        return;

    const auto dbOf = [](int volume) {
        return volume <= 0 ? -100.0f : juce::jlimit(-60.0f, 4.0f, 40.0f * std::log10(static_cast<float>(volume) / 100.0f));
    };
    fader->setVolumeDb(dbOf(part.volumes.front().second));

    const auto differs = [&part](const auto& one) { return one.second != part.volumes.front().second; };
    if (std::none_of(part.volumes.begin(), part.volumes.end(), differs))
        return;

    std::vector<AutomationController::Point> points;
    const auto add = [&](double beat, int volume) {
        const auto position = te::decibelsToVolumeFaderPosition(dbOf(volume));
        points.push_back({ beat, AutomationController::toNormalizedValue(*fader->volParam, position), 0.0f });
    };
    for (std::size_t i = 0; i < part.volumes.size(); ++i) {
        const double beat = beatAt(part.volumes[i].first);
        // One step is a step. Many small ones after each other are a ride.
        if (i > 0 && beat - points.back().beat > 0.5)
            add(beat - 0.01, part.volumes[i - 1].second);
        add(beat, part.volumes[i].second);
    }
    AutomationController(track.edit).setPoints(*fader->volParam, points);
}

/** Writes a part from the bar it starts in to the end of the bar it stops in. */
te::MidiClip* writePart(te::AudioTrack& track, const MidiFileSong::Part& part, const juce::String& name,
                        const std::function<double(double)>& beatAt, double notBefore)
{
    auto& edit = track.edit;
    const TempoMapController map(edit);

    double first = std::numeric_limits<double>::max(), last = 0.0;
    for (const auto& note : part.notes) {
        first = std::min(first, beatAt(note.start));
        last = std::max(last, beatAt(note.start + note.length));
    }
    const double start = juce::jmax(notBefore, map.getBarStartBeatForBeat(first + 1.0e-6));
    double end = map.getBarStartBeatForBeat(last + 1.0e-6);
    if (end < last - 1.0e-6)
        end = map.getBeatForBarNumber(map.getBarNumberForBeat(last) + 1);
    end = juce::jmax(end, last, start + 0.25);

    const auto timeAt = [&edit](double beat) { return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)); };
    auto clip = track.insertMIDIClip(name, te::TimeRange(timeAt(start), timeAt(end)), nullptr);
    if (clip == nullptr)
        return nullptr;

    std::vector<MidiBatchNote> notes;
    notes.reserve(part.notes.size());
    for (const auto& note : part.notes) {
        MidiBatchNote one;
        one.pitch = note.pitch;
        one.velocity = note.velocity;
        one.startBeat = juce::jmax(0.0, beatAt(note.start) - start);
        one.lengthBeats = juce::jmax(1.0 / 32.0, beatAt(note.start + note.length) - beatAt(note.start));
        notes.push_back(one);
    }

    std::vector<MidiBatchController> controllers;
    controllers.reserve(part.controllers.size());
    for (const auto& controller : part.controllers) {
        MidiBatchController one;
        one.beat = juce::jmax(0.0, beatAt(controller.at) - start);
        one.type = controller.type;
        one.value = controller.value;
        one.hasMetadata = controller.metadata >= 0;
        one.metadata = juce::jmax(0, controller.metadata);
        if (one.beat < end - start)
            controllers.push_back(one);
    }

    MidiBatchWriteOptions options;
    options.replaceControllers = true;
    // The region is new, so taking it back takes its notes along.
    writeMidiBatchToClip(*clip, notes, controllers, options, nullptr);
    return clip.get();
}

/** The song takes the tempo and the meters of the file. False where the file has neither. */
bool takeMap(te::Edit& edit, const MidiFileSong& song)
{
    if (song.tempos.empty() && song.meters.empty())
        return false;

    std::vector<TempoMapController::SignaturePoint> signatures;
    double quarter = 0.0, beat = 0.0;
    int denominator = 4;
    if (song.meters.empty() || song.meters.front().at > 1.0e-6)
        signatures.push_back({ 0, 0.0, 4, 4 });
    for (const auto& meter : song.meters) {
        beat += (meter.at - quarter) * denominator / 4.0;
        quarter = meter.at;
        denominator = meter.denominator;
        signatures.push_back({ static_cast<int>(signatures.size()), beat, meter.numerator, meter.denominator });
    }

    const auto beatAt = [&signatures](double at) {
        double q = 0.0;
        std::size_t i = 0;
        for (; i + 1 < signatures.size(); ++i) {
            const double next = q + (signatures[i + 1].startBeat - signatures[i].startBeat) * 4.0 / signatures[i].denominator;
            if (next > at + 1.0e-9)
                break;
            q = next;
        }
        return signatures[i].startBeat + (at - q) * signatures[i].denominator / 4.0;
    };

    std::vector<TempoMapController::TempoPoint> tempos;
    if (song.tempos.empty())
        tempos.push_back({ 0, 0.0, edit.tempoSequence.getTempo(0)->getBpm(), TempoMapController::kStepCurve });
    else if (song.tempos.front().first > 1.0e-6)
        tempos.push_back({ 0, 0.0, 120.0, TempoMapController::kStepCurve });
    for (const auto& [at, bpm] : song.tempos)
        tempos.push_back({ static_cast<int>(tempos.size()), beatAt(at), TempoMapController::clampBpm(bpm), TempoMapController::kStepCurve });

    return TempoMapController(edit).replaceMap(tempos, signatures).ok;
}

void nameSections(te::Edit& edit, const MidiFileSong& song, const std::function<double(double)>& beatAt)
{
    double end = 0.0;
    for (const auto& part : song.parts)
        for (const auto& note : part.notes)
            end = juce::jmax(end, beatAt(note.start + note.length));

    for (std::size_t i = 0; i < song.sections.size(); ++i) {
        const double from = beatAt(song.sections[i].first);
        const double to = i + 1 < song.sections.size() ? beatAt(song.sections[i + 1].first) : end;
        if (to > from + 0.5)
            MarkerController::add(edit, song.sections[i].second, from, to - from);
    }
    if (! song.sections.empty())
        MarkerController::setGlobalTracksVisible(edit, true);
}

juce::String spoken(double bpm)
{
    return juce::String(juce::roundToInt(bpm * 10.0) / 10.0);
}

} // namespace

juce::String MidiSongImport::instrumentName(int program)
{
    return juce::isPositiveAndBelow(program, 128) ? juce::String(gmSounds()[static_cast<std::size_t>(program)].name) : juce::String("Instrument");
}

std::optional<MidiFileSong> MidiFileSong::read(const juce::File& file, juce::String* error)
{
    juce::FileInputStream input(file);
    if (! input.openedOk()) {
        fail(error, "The file could not be opened.");
        return {};
    }

    juce::MidiFile midi;
    if (! midi.readFrom(input)) {
        fail(error, "This is no MIDI file that Kantus can read.");
        return {};
    }

    // A file counted in film frames says seconds, not beats. It gets the beats of 120.
    const int format = midi.getTimeFormat();
    if (format <= 0)
        midi.convertTimestampTicksToSeconds();
    const double perQuarter = format > 0 ? static_cast<double>(format) : 0.5;
    const auto quarterOf = [perQuarter](const juce::MidiMessage& message) { return message.getTimeStamp() / perQuarter; };

    MidiFileSong song;
    std::map<int, int> programs;                 // of a channel, wherever the file says it
    std::map<int, int> pans;
    std::map<int, std::vector<std::pair<double, int>>> volumes;

    for (int t = 0; t < midi.getNumTracks(); ++t) {
        auto track = *midi.getTrack(t);
        track.updateMatchedPairs();

        juce::String trackName;
        std::map<int, Part> channels;
        std::map<int, int> trackPrograms;

        for (const auto* event : track) {
            const auto& message = event->message;
            const double at = quarterOf(message);
            if (! std::isfinite(at) || at < 0.0 || at > kLastQuarter)
                continue;

            if (message.isMetaEvent()) {
                const auto text = message.isTextMetaEvent() ? message.getTextFromTextMetaEvent().replaceCharacters("\r\n\t", "   ").trim() : juce::String();
                if (message.isTrackNameEvent() && trackName.isEmpty())
                    trackName = text.substring(0, 60);
                else if (message.getMetaEventType() == 6 && text.isNotEmpty())
                    song.sections.emplace_back(at, text.substring(0, 40));
                else if (message.isTempoMetaEvent() && message.getTempoSecondsPerQuarterNote() > 0.0)
                    song.tempos.emplace_back(at, 60.0 / message.getTempoSecondsPerQuarterNote());
                else if (message.isTimeSignatureMetaEvent()) {
                    Meter meter { at };
                    message.getTimeSignatureInfo(meter.numerator, meter.denominator);
                    if (TempoMapController::isValidNumerator(meter.numerator) && TempoMapController::isValidDenominator(meter.denominator))
                        song.meters.push_back(meter);
                }
                continue;
            }

            const int channel = message.getChannel();
            if (channel <= 0)
                continue;
            auto& part = channels[channel];

            if (message.isNoteOn()) {
                if (event->noteOffObject == nullptr)
                    continue;
                const double end = juce::jmin(kLastQuarter, quarterOf(event->noteOffObject->message));
                part.notes.push_back({ message.getNoteNumber(), juce::jlimit(1, 127, static_cast<int>(message.getVelocity())), at, juce::jmax(1.0 / 32.0, end - at) });
            } else if (message.isProgramChange()) {
                trackPrograms.emplace(channel, message.getProgramChangeNumber());
                programs.emplace(channel, message.getProgramChangeNumber());
            } else if (message.isController()) {
                const int number = message.getControllerNumber(), value = message.getControllerValue();
                if (number == 7)
                    volumes[channel].emplace_back(at, value);
                else if (number == 10)
                    pans.emplace(channel, value);
                else if (isWorthKeeping(number))
                    part.controllers.push_back({ at, number, value << 7 });
            } else if (message.isPitchWheel()) {
                part.controllers.push_back({ at, te::MidiControllerEvent::pitchWheelType, message.getPitchWheelValue() });
            } else if (message.isChannelPressure()) {
                part.controllers.push_back({ at, te::MidiControllerEvent::channelPressureType, message.getChannelPressureValue() << 7 });
            } else if (message.isAftertouch()) {
                part.controllers.push_back({ at, te::MidiControllerEvent::aftertouchType, message.getAfterTouchValue() << 7, message.getNoteNumber() });
            }
        }

        const auto playing = std::count_if(channels.begin(), channels.end(), [](const auto& one) { return ! one.second.notes.empty(); });
        for (auto& [channel, part] : channels) {
            if (part.notes.empty())
                continue;
            part.drums = channel == kDrumChannel;
            part.program = trackPrograms.count(channel) > 0 ? trackPrograms[channel] : -1;
            // The track's name belongs to one instrument. Where several share it, it is the song's.
            part.name = playing == 1 ? trackName : juce::String();
            part.pan = channel; // until every track is read
            song.parts.push_back(std::move(part));
        }
    }

    if (song.parts.empty()) {
        fail(error, "The MIDI file has no notes.");
        return {};
    }

    for (auto& part : song.parts) {
        const int channel = part.pan;
        part.pan = pans.count(channel) > 0 ? pans[channel] : -1;
        part.volumes = volumes[channel];
        if (part.program < 0 && programs.count(channel) > 0)
            part.program = programs[channel];
        if (part.name.isEmpty())
            part.name = part.drums ? "Drums" : part.program >= 0 ? MidiSongImport::instrumentName(part.program) : juce::String();
        std::stable_sort(part.volumes.begin(), part.volumes.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    }

    // In order, one at a time, and a performance that was followed beat by beat without its noise.
    std::stable_sort(song.tempos.begin(), song.tempos.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::stable_sort(song.meters.begin(), song.meters.end(), [](const auto& a, const auto& b) { return a.at < b.at; });
    std::stable_sort(song.sections.begin(), song.sections.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<std::pair<double, double>> tempos;
    for (const auto& one : song.tempos) {
        if (! tempos.empty() && one.first - tempos.back().first < 1.0e-6)
            tempos.back().second = one.second;
        else if (tempos.empty() || std::abs(one.second - tempos.back().second) > (song.tempos.size() > 400 ? 1.0 : 0.01))
            tempos.push_back(one);
    }
    song.tempos = std::move(tempos);

    std::vector<Meter> meters;
    for (const auto& one : song.meters) {
        if (! meters.empty() && one.at - meters.back().at < 1.0e-6)
            meters.back() = one;
        else if (meters.empty() || one.numerator != meters.back().numerator || one.denominator != meters.back().denominator)
            meters.push_back(one);
    }
    song.meters = std::move(meters);
    return song;
}

MidiSongImport::Result MidiSongImport::import(ProjectController& project, const juce::File& file, te::AudioTrack* onto, double startBeat)
{
    Result result;
    const auto song = MidiFileSong::read(file, &result.error);
    if (! song.has_value())
        return result;

    auto& edit = project.getEdit();
    const bool blank = SongSketch::isBlankForSketch(edit);
    const double before = edit.tempoSequence.getBpmAt(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat)));
    bool tookMap = false;

    undo::beginTransaction(edit, "Import MIDI");
    {
        const undo::BatchScope oneStep;
        if (blank && (tookMap = takeMap(edit, *song)))
            startBeat = 0.0;

        const Meters meters(edit);
        const double from = meters.quarterAt(juce::jmax(0.0, startBeat));
        const std::function<double(double)> beatAt = [&meters, from](double quarter) { return meters.beatAt(from + quarter); };

        for (const auto& part : song->parts) {
            const bool alone = song->parts.size() == 1;
            const auto name = part.name.isNotEmpty() ? part.name : file.getFileNameWithoutExtension();
            auto* track = alone && onto != nullptr && ProjectController::isMidiTrack(*onto) ? onto : nullptr;
            const bool own = track == nullptr;
            if (own)
                track = project.addMidiTrack(project.freeTrackName(name));
            if (track == nullptr)
                continue;

            if (std::none_of(track->pluginList.begin(), track->pluginList.end(), [](auto* plugin) { return plugin != nullptr && plugin->isSynth(); }))
                giveSound(*track, part);
            if (own)
                setLevels(*track, part, beatAt);
            if (auto* clip = writePart(*track, part, alone ? file.getFileNameWithoutExtension() : name, beatAt, startBeat))
                result.clips.push_back(clip->itemID);
        }

        if (tookMap)
            nameSections(edit, *song, beatAt);
    }

    result.ok = ! result.clips.empty();
    if (! result.ok) {
        result.error = "The notes could not be written.";
        return result;
    }

    const double now = edit.tempoSequence.getBpmAt(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat)));
    const double files = song->tempos.empty() ? now : song->tempos.front().second;
    const auto parts = result.clips.size() > 1 ? juce::String(result.clips.size()) + " parts, each on its own track" : juce::String();
    if (tookMap && std::abs(now - before) > 0.05)
        result.message = (parts.isNotEmpty() ? parts + ". The" : juce::String("The")) + " song has the file's tempo now, " + spoken(now) + ".";
    else if (std::abs(files - now) > 0.05)
        result.message = (parts.isNotEmpty() ? parts + ". They play" : juce::String("It plays")) + " at this song's tempo, " + spoken(now) + ". The file says "
                         + spoken(files) + ".";
    else if (parts.isNotEmpty())
        result.message = parts + ".";
    return result;
}

bool MidiSongImport::mergeOnto(te::AudioTrack& track, const juce::File& file, double startBeat, juce::String* error)
{
    const auto song = MidiFileSong::read(file, error);
    if (! song.has_value())
        return false;

    MidiFileSong::Part all;
    for (const auto& part : song->parts) {
        all.notes.insert(all.notes.end(), part.notes.begin(), part.notes.end());
        all.controllers.insert(all.controllers.end(), part.controllers.begin(), part.controllers.end());
    }
    std::stable_sort(all.notes.begin(), all.notes.end(), [](const auto& a, const auto& b) { return a.start < b.start; });

    undo::beginTransaction(track.edit, "Import MIDI");
    const Meters meters(track.edit);
    const double from = meters.quarterAt(juce::jmax(0.0, startBeat));
    if (writePart(track, all, file.getFileNameWithoutExtension(), [&](double quarter) { return meters.beatAt(from + quarter); }, startBeat) != nullptr)
        return true;
    fail(error, "The notes could not be written.");
    return false;
}

} // namespace kantus
