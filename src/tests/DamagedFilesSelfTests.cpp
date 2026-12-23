#include "tests/DamagedFilesSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ExportController.h"
#include "engine/ProjectController.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <cmath>
#include <iostream>
#include <vector>

namespace te = tracktion::engine;

namespace kantus::tests {
namespace {

constexpr double kRate = 44100.0;
constexpr int kBlock = 512;

juce::MemoryBlock wavBytes(int samples)
{
    juce::AudioBuffer<float> tone(1, samples);
    for (int i = 0; i < samples; ++i)
        tone.setSample(0, i, 0.4f * static_cast<float>(std::sin(0.05 * i)));

    juce::MemoryBlock bytes;
    {
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream>(bytes, false);
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions().withSampleRate(kRate).withNumChannels(1).withBitsPerSample(16));
        if (writer != nullptr)
            writer->writeFromAudioSampleBuffer(tone, 0, samples);
    }
    return bytes;
}

juce::MemoryBlock midiBytes()
{
    juce::MidiMessageSequence notes;
    for (int i = 0; i < 32; ++i) {
        notes.addEvent(juce::MidiMessage::noteOn(1, 48 + i % 24, static_cast<juce::uint8>(90)), i * 240.0);
        notes.addEvent(juce::MidiMessage::noteOff(1, 48 + i % 24), i * 240.0 + 200.0);
    }
    notes.addEvent(juce::MidiMessage::tempoMetaEvent(500000), 0.0);
    notes.addEvent(juce::MidiMessage::timeSignatureMetaEvent(3, 4), 0.0);

    juce::MidiFile file;
    file.setTicksPerQuarterNote(480);
    file.addTrack(notes);
    file.addTrack(notes);
    juce::MemoryBlock bytes;
    juce::MemoryOutputStream stream(bytes, false);
    file.writeTo(stream);
    stream.flush();
    return bytes;
}

/** The smallest SoundFont with everything in it: two presets, one instrument, two looped samples. */
juce::MemoryBlock soundFontBytes()
{
    const auto chunk = [](const char* id, const juce::MemoryBlock& body) {
        juce::MemoryBlock all;
        juce::MemoryOutputStream out(all, false);
        out.write(id, 4);
        out.writeInt(static_cast<int>(body.getSize()));
        out << body;
        if (body.getSize() % 2 != 0)
            out.writeByte(0);
        out.flush();
        return all;
    };
    const auto list = [&chunk](const char* type, const std::vector<juce::MemoryBlock>& parts) {
        juce::MemoryBlock body(type, 4);
        for (const auto& part : parts)
            body.append(part.getData(), part.getSize());
        return chunk("LIST", body);
    };
    const auto build = [](const std::function<void(juce::MemoryOutputStream&)>& write) {
        juce::MemoryBlock body;
        juce::MemoryOutputStream out(body, false);
        write(out);
        out.flush();
        return body;
    };
    const auto name = [](juce::MemoryOutputStream& out, const char* text) {
        char fixed[20] = {};
        juce::String(text).copyToUTF8(fixed, sizeof(fixed));
        out.write(fixed, sizeof(fixed));
    };

    const auto version = build([](auto& out) { out.writeShort(2); out.writeShort(4); });
    const auto samples = build([](auto& out) {
        for (int i = 0; i < 4000 + 92; ++i)
            out.writeShort(static_cast<short>(i < 4000 ? 9000.0 * std::sin(0.06 * i) : 0.0));
    });
    const auto presets = build([&name](auto& out) {
        for (int i = 0; i < 3; ++i) {
            name(out, i == 2 ? "EOP" : i == 1 ? "Second" : "First");
            out.writeShort(static_cast<short>(i));
            out.writeShort(static_cast<short>(i == 1 ? 128 : 0));
            out.writeShort(static_cast<short>(i));
            out.writeInt(0);
            out.writeInt(0);
            out.writeInt(0);
        }
    });
    const auto bags = [&build](int count, const std::vector<int>& starts) {
        return build([&](auto& out) {
            for (int i = 0; i < count; ++i) {
                out.writeShort(static_cast<short>(starts[static_cast<std::size_t>(i)]));
                out.writeShort(0);
            }
        });
    };
    const auto modulators = build([](auto& out) { for (int i = 0; i < 5; ++i) out.writeShort(0); });
    const auto generators = [&build](const std::vector<std::pair<int, int>>& all) {
        return build([&](auto& out) {
            for (const auto& [what, amount] : all) {
                out.writeShort(static_cast<short>(what));
                out.writeShort(static_cast<short>(amount));
            }
        });
    };
    const auto instruments = build([&name](auto& out) {
        name(out, "Only");
        out.writeShort(0);
        name(out, "EOI");
        out.writeShort(2);
    });
    const auto headers = build([&name](auto& out) {
        for (int i = 0; i < 3; ++i) {
            name(out, i == 2 ? "EOS" : i == 1 ? "High" : "Low");
            const int from = i == 1 ? 2000 : 0, to = i == 2 ? 0 : from + 1900;
            out.writeInt(from);
            out.writeInt(to);
            out.writeInt(i == 2 ? 0 : from + 100);
            out.writeInt(i == 2 ? 0 : to - 100);
            out.writeInt(i == 2 ? 0 : 44100);
            out.writeByte(60);
            out.writeByte(0);
            out.writeShort(0);
            out.writeShort(static_cast<short>(i == 2 ? 0 : 1));
        }
    });

    // Generators: 43 keys, 44 velocities, 41 instrument, 53 sample, 54 loop, 34 to 38 the envelope, 48 level, 17 pan.
    const auto body = [&] {
        juce::MemoryBlock all("sfbk", 4);
        for (const auto& part : { list("INFO", { chunk("ifil", version) }), list("sdta", { chunk("smpl", samples) }),
                                  list("pdta", { chunk("phdr", presets), chunk("pbag", bags(3, { 0, 1, 2 })), chunk("pmod", modulators),
                                                 chunk("pgen", generators({ { 41, 0 }, { 41, 0 }, { 0, 0 } })), chunk("inst", instruments),
                                                 chunk("ibag", bags(3, { 0, 6, 11 })), chunk("imod", modulators),
                                                 chunk("igen", generators({ { 43, 0x3b00 }, { 34, -3000 }, { 37, 200 }, { 38, -2000 }, { 54, 1 }, { 53, 0 },
                                                                            { 43, 0x7f3c }, { 48, 60 }, { 17, -300 }, { 54, 3 }, { 53, 1 }, { 0, 0 } })),
                                                 chunk("shdr", headers) }) })
            all.append(part.getData(), part.getSize());
        return all;
    }();
    return chunk("RIFF", body);
}

const char* const kKit = "<control> default_path=\n"
                         "<global> ampeg_release=0.2 loop_mode=loop_continuous\n"
                         "<group> lovel=0 hivel=90 group=1 off_by=2\n"
                         "<region> sample=tone.wav lokey=0 hikey=59 pitch_keycenter=48 loop_start=100 loop_end=1900 volume=-3 pan=-20 tune=5\n"
                         "<region> sample=tone.wav lokey=60 hikey=127 pitch_keycenter=72 offset=50 end=1800 amp_veltrack=80 ampeg_attack=0.01\n"
                         "<group> lovel=91 hivel=127 seq_length=2 trigger=attack\n"
                         "<region> sample=tone.wav key=c4 seq_position=1 transpose=2 cutoff=2000 fil_type=lpf_2p\n"
                         "<region> sample=tone.wav key=c4 seq_position=2 lorand=0 hirand=0.5 ampeg_decay=0.3 ampeg_sustain=40\n";

juce::MemoryBlock damaged(const juce::MemoryBlock& whole, juce::Random& random)
{
    auto bytes = whole;
    static const std::array<juce::uint32, 8> extremes { 0u, 1u, 0xffffffffu, 0x7fffffffu, 0x80000000u, 0x00010000u, 0xfffffff0u, 0x7f800000u };
    // What describes a file is at its beginning or its end more often than in its middle.
    const auto somewhere = [&] {
        const int size = static_cast<int>(bytes.getSize());
        const int kind = random.nextInt(3), edge = juce::jmin(size, 700);
        return kind == 0 ? random.nextInt(edge) : kind == 1 ? size - 1 - random.nextInt(edge) : random.nextInt(size);
    };

    for (int i = 1 + random.nextInt(6); --i >= 0 && bytes.getSize() > 8;) {
        const int at = somewhere();
        switch (random.nextInt(6)) {
            case 0: bytes[at] = static_cast<char>(random.nextInt(256)); break;
            case 1:
            case 2:
                if (static_cast<std::size_t>(at) + 4 <= bytes.getSize())
                    bytes.copyFrom(&extremes[static_cast<std::size_t>(random.nextInt(static_cast<int>(extremes.size())))], at, 4);
                break;
            case 3: bytes.removeSection(static_cast<std::size_t>(at), static_cast<std::size_t>(1 + random.nextInt(40))); break;
            case 4: {
                const juce::MemoryBlock piece(bytes.begin() + at, juce::jmin<std::size_t>(40, bytes.getSize() - static_cast<std::size_t>(at)));
                bytes.insert(piece.getData(), piece.getSize(), static_cast<std::size_t>(somewhere()));
                break;
            }
            default:
                if (random.nextInt(4) == 0)
                    bytes.setSize(static_cast<std::size_t>(at));
                break;
        }
    }
    return bytes;
}

juce::String damagedKit(juce::Random& random)
{
    auto words = juce::StringArray::fromTokens(juce::String(kKit).replace("\n", " \n "), " ", "");
    static const juce::StringArray values { "", "-1", "0", "nan", "inf", "-1e30", "1e30", "99999999999", "-7.5", "c-9", "h4", "<region>", "tone.wav", "..\\nothing.wav" };
    for (int i = 1 + random.nextInt(6); --i >= 0;) {
        const int at = random.nextInt(words.size());
        const auto value = values[random.nextInt(values.size())];
        if (random.nextInt(5) == 0)
            words.remove(at);
        else if (words[at].contains("="))
            words.set(at, words[at].upToFirstOccurrenceOf("=", true, false) + value);
        else
            words.insert(at, value);
    }
    return words.joinIntoString(" ");
}

/** Plays a few keys. Empty when what comes out is sound, whatever sound it is. */
juce::String playIt(te::Plugin& plugin)
{
    juce::AudioBuffer<float> buffer(2, kBlock);
    float loudest = 0.0f;
    for (int block = 0; block < 24; ++block) {
        buffer.clear();
        te::MidiMessageArray midi;
        if (block % 4 == 0)
            for (const int key : { 0, 36, 60, 61, 90, 127 })
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, key, static_cast<juce::uint8>(block % 8 == 0 ? 127 : 40)), 0.0, {});
        if (block % 4 == 2)
            for (const int key : { 0, 36, 60, 61, 90, 127 })
                midi.addMidiMessage(juce::MidiMessage::noteOff(1, key), 0.0, {});
        const te::TimeRange range(te::TimePosition::fromSeconds(block * kBlock / kRate), te::TimeDuration::fromSeconds(kBlock / kRate));
        te::PluginRenderContext context(&buffer, 0, kBlock, &midi, 0.0, range, true, false, false, false);
        plugin.applyToBuffer(context);
        for (int channel = 0; channel < 2; ++channel)
            for (int i = 0; i < kBlock; ++i) {
                const float sample = buffer.getSample(channel, i);
                if (! std::isfinite(sample))
                    return "a sample that is no number";
                loudest = juce::jmax(loudest, std::abs(sample));
            }
    }
    return loudest > 40.0f ? "far too loud, " + juce::String(loudest) : juce::String();
}

} // namespace

void runDamagedFilesSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check)
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("KantusDamaged_" + juce::Uuid().toString());
    folder.createDirectory();
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    ProjectController project(session.getEngine(), *edit);
    auto* track = te::getAudioTracks(*edit).getFirst();

    // Runs one kind of file many times. The first turn is the whole file, which has to work.
    const auto many = [&](const juce::String& kind, int turns, const std::function<bool(int, juce::Random&, juce::String&)>& turn) {
        juce::Random random(20261223);
        juce::StringArray problems;
        int worked = 0;
        double longest = 0.0;
        for (int i = 0; i < turns; ++i) {
            const auto started = juce::Time::getMillisecondCounterHiRes();
            juce::String wrong;
            const bool ok = turn(i, random, wrong);
            longest = juce::jmax(longest, juce::Time::getMillisecondCounterHiRes() - started);
            worked += ok ? 1 : 0;
            if (i == 0 && ! ok)
                problems.add("the whole one did not load");
            if (wrong.isNotEmpty())
                problems.add(juce::String(i) + ": " + wrong);
        }
        for (int i = 0; i < juce::jmin(5, problems.size()); ++i)
            std::cout << "      " << problems[i] << std::endl;
        check("Damaged_" + kind + " (" + juce::String(worked) + " of " + juce::String(turns) + " still opened, the longest took "
                  + juce::String(juce::roundToInt(longest)) + " ms)",
              problems.isEmpty() && longest < 5000.0);
    };

    const auto instrument = [&](const std::function<bool(StarterInstrumentPlugin&)>& load, juce::String& wrong) {
        te::Plugin::Ptr plugin = edit->getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        if (starter == nullptr)
            return false;
        starter->baseClassInitialise({ te::TimePosition(), kRate, kBlock });
        const bool loaded = load(*starter);
        wrong = playIt(*starter);
        starter->baseClassDeinitialise();
        plugin->deleteFromParent();
        return loaded;
    };

    const auto tone = wavBytes(2000);
    const auto font = soundFontBytes();
    many("SoundFont", 300, [&](int i, juce::Random& random, juce::String& wrong) {
        const auto file = folder.getChildFile("font" + juce::String(i) + ".sf2");
        const auto bytes = i == 0 ? font : damaged(font, random);
        file.replaceWithData(bytes.getData(), bytes.getSize());
        const bool ok = instrument([&](auto& starter) { return starter.loadSf2File(file, random.nextInt(2)); }, wrong);
        file.deleteFile();
        return ok;
    });

    folder.getChildFile("tone.wav").replaceWithData(tone.getData(), tone.getSize());
    many("SfzKit", 300, [&](int i, juce::Random& random, juce::String& wrong) {
        const auto file = folder.getChildFile("kit" + juce::String(i) + ".sfz");
        file.replaceWithText(i == 0 ? juce::String(kKit) : damagedKit(random));
        const bool ok = instrument([&](auto& starter) { return starter.loadSfzFile(file); }, wrong);
        file.deleteFile();
        return ok;
    });

    many("SampleOfAKit", 200, [&](int i, juce::Random& random, juce::String& wrong) {
        const auto kit = folder.getChildFile("other" + juce::String(i));
        kit.createDirectory();
        const auto bytes = i == 0 ? tone : damaged(tone, random);
        kit.getChildFile("tone.wav").replaceWithData(bytes.getData(), bytes.getSize());
        kit.getChildFile("kit.sfz").replaceWithText(kKit);
        const bool ok = instrument([&](auto& starter) { return starter.loadSfzFile(kit.getChildFile("kit.sfz")); }, wrong);
        kit.deleteRecursively();
        return ok;
    });

    many("Recording", 150, [&](int i, juce::Random& random, juce::String&) {
        const auto file = folder.getChildFile("song" + juce::String(i) + ".wav");
        const auto bytes = i == 0 ? tone : damaged(tone, random);
        file.replaceWithData(bytes.getData(), bytes.getSize());
        auto* clip = track != nullptr ? project.importAudioFile(*track, file, 4.0 * i) : nullptr;
        return clip != nullptr;
    });

    const auto notes = midiBytes();
    many("MidiFile", 400, [&](int i, juce::Random& random, juce::String& wrong) {
        const auto file = folder.getChildFile("notes" + juce::String(i) + ".mid");
        const auto bytes = i == 0 ? notes : damaged(notes, random);
        file.replaceWithData(bytes.getData(), bytes.getSize());
        const bool ok = track != nullptr && ExportController::importMidi(*edit, *track, file, 4.0 * i);
        for (auto* clip : track != nullptr ? track->getClips() : juce::Array<te::Clip*>())
            if (const auto length = clip->getPosition().getLength().inSeconds(); ! std::isfinite(length) || length > te::Edit::getMaximumLength().inSeconds())
                wrong = "a region that is " + juce::String(length) + " s long";
        file.deleteFile();
        return ok;
    });

    edit.reset();
    folder.deleteRecursively();
}

} // namespace kantus::tests
