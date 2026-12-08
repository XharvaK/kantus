#include "dsp/SoundFontLoader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>

namespace kantus::soundfont {

namespace {

constexpr int kPresetHeaderSize = 38;
constexpr int kBagSize = 4;
constexpr int kGeneratorSize = 4;
constexpr int kInstrumentSize = 22;
constexpr int kSampleHeaderSize = 46;
constexpr juce::int64 kMaxSf2FileBytes = 512ll * 1024ll * 1024ll;

struct Chunk {
    const juce::uint8* data = nullptr;
    std::size_t size = 0;

    bool isValid() const noexcept { return data != nullptr && size > 0; }
};

struct Sf2Chunks {
    juce::MemoryBlock file;
    Chunk smpl;
    Chunk phdr;
    Chunk pbag;
    Chunk pgen;
    Chunk inst;
    Chunk ibag;
    Chunk igen;
    Chunk shdr;
};

juce::uint16 readU16(const juce::uint8* p) noexcept
{
    return static_cast<juce::uint16>(p[0] | (static_cast<juce::uint16>(p[1]) << 8));
}

juce::int16 readS16(const juce::uint8* p) noexcept
{
    return static_cast<juce::int16>(readU16(p));
}

juce::uint32 readU32(const juce::uint8* p) noexcept
{
    return static_cast<juce::uint32>(p[0])
           | (static_cast<juce::uint32>(p[1]) << 8)
           | (static_cast<juce::uint32>(p[2]) << 16)
           | (static_cast<juce::uint32>(p[3]) << 24);
}

std::size_t align2(std::size_t n) noexcept
{
    return n + (n & 1u);
}

juce::String readFixedString(const juce::uint8* p, int maxLength)
{
    int length = 0;
    while (length < maxLength && p[length] != 0)
        ++length;

    return juce::String::fromUTF8(reinterpret_cast<const char*>(p), length).trim();
}

struct SampleHeader {
    juce::String name;
    juce::uint32 start = 0;
    juce::uint32 end = 0;
    juce::uint32 startLoop = 0;
    juce::uint32 endLoop = 0;
    juce::uint32 sampleRate = 44100;
    int originalPitch = 60;
    int pitchCorrection = 0;
    int sampleLink = 0;
    int sampleType = 1;
};

struct Bag {
    int genIndex = 0;
};

struct Generator {
    int oper = 0;
    int amount = 0;
};

struct GenState {
    int keyLo = 0;
    int keyHi = 127;
    int velLo = 0;
    int velHi = 127;
    int rootKey = -1;
    int sampleID = -1;
    int instrument = -1;
    int sampleModes = 0;
    int coarseTune = 0;
    int fineTune = 0;
    int attenuation = 0;
    int pan = 0;
    int attackTc = -12000;
    int decayTc = -12000;
    int releaseTc = -12000;
    int sustainCb = 0;
    int scaleTuning = 100;
    int exclusiveClass = 0;
    int startOff = 0;
    int endOff = 0;
    int startLoopOff = 0;
    int endLoopOff = 0;
    std::array<bool, 61> specified {};

    void apply(const Generator& gen) noexcept
    {
        switch (gen.oper) {
            case 0:  startOff += static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 1:  endOff += static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 2:  startLoopOff += static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 3:  endLoopOff += static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 4:  startOff += static_cast<juce::int16>(gen.amount & 0xFFFF) * 32768; break;
            case 12: endOff += static_cast<juce::int16>(gen.amount & 0xFFFF) * 32768; break;
            case 45: startLoopOff += static_cast<juce::int16>(gen.amount & 0xFFFF) * 32768; break;
            case 50: endLoopOff += static_cast<juce::int16>(gen.amount & 0xFFFF) * 32768; break;
            case 17: pan = static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 34: attackTc = static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 36: decayTc = static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 37: sustainCb = gen.amount; break;
            case 38: releaseTc = static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 41: instrument = gen.amount; break;
            case 43:
                keyLo = gen.amount & 0xFF;
                keyHi = (gen.amount >> 8) & 0xFF;
                break;
            case 44:
                velLo = gen.amount & 0xFF;
                velHi = (gen.amount >> 8) & 0xFF;
                break;
            case 48: attenuation = gen.amount; break;
            case 51: coarseTune = static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 52: fineTune = static_cast<juce::int16>(gen.amount & 0xFFFF); break;
            case 53: sampleID = gen.amount; break;
            case 54: sampleModes = gen.amount; break;
            case 56: scaleTuning = gen.amount; break;
            case 57: exclusiveClass = gen.amount; break;
            case 58: rootKey = gen.amount & 0x7F; break;
            default: return;
        }

        if (gen.oper >= 0 && gen.oper < static_cast<int>(specified.size()))
            specified[static_cast<std::size_t>(gen.oper)] = true;
    }
};

bool parseRiff(const juce::MemoryBlock& block, Sf2Chunks& chunks, juce::String& error)
{
    const auto totalSize = block.getSize();
    const auto* bytes = static_cast<const juce::uint8*>(block.getData());

    if (totalSize < 12
        || std::memcmp(bytes, "RIFF", 4) != 0
        || std::memcmp(bytes + 8, "sfbk", 4) != 0) {
        error = "Not a SoundFont 2 file (missing RIFF/sfbk header)";
        return false;
    }

    const auto declaredSize = static_cast<std::size_t>(readU32(bytes + 4));
    const auto end = std::min<std::size_t>(totalSize, 8u + declaredSize);
    std::size_t pos = 12;

    auto readSubChunks = [&](std::size_t body, std::size_t listSize,
                             const char* listType) -> bool {
        std::size_t sub = body;
        const std::size_t listEnd = body + listSize;
        while (sub + 8 <= listEnd) {
            char id[5] = {};
            std::memcpy(id, bytes + sub, 4);
            const auto chunkSize = static_cast<std::size_t>(readU32(bytes + sub + 4));
            const std::size_t chunkBody = sub + 8;

            if (chunkSize > listEnd - chunkBody) {
                error = juce::String("Truncated ") + juce::String(id) + " chunk";
                return false;
            }

            Chunk* target = nullptr;
            if (std::strcmp(listType, "sdta") == 0) {
                if (std::strcmp(id, "smpl") == 0)
                    target = &chunks.smpl;
            } else if (std::strcmp(listType, "pdta") == 0) {
                if (std::strcmp(id, "phdr") == 0)       target = &chunks.phdr;
                else if (std::strcmp(id, "pbag") == 0)  target = &chunks.pbag;
                else if (std::strcmp(id, "pgen") == 0)  target = &chunks.pgen;
                else if (std::strcmp(id, "inst") == 0)  target = &chunks.inst;
                else if (std::strcmp(id, "ibag") == 0)  target = &chunks.ibag;
                else if (std::strcmp(id, "igen") == 0)  target = &chunks.igen;
                else if (std::strcmp(id, "shdr") == 0)  target = &chunks.shdr;
            }

            if (target != nullptr) {
                target->data = bytes + chunkBody;
                target->size = chunkSize;
            }

            sub = chunkBody + align2(chunkSize);
        }
        return true;
    };

    while (pos + 8 <= end) {
        char id[5] = {};
        std::memcpy(id, bytes + pos, 4);
        const auto chunkSize = static_cast<std::size_t>(readU32(bytes + pos + 4));
        const std::size_t body = pos + 8;

        if (chunkSize > end - body) {
            error = juce::String("Truncated ") + juce::String(id) + " chunk";
            return false;
        }

        if (std::strcmp(id, "LIST") == 0) {
            if (chunkSize < 4) {
                error = "Malformed LIST chunk";
                return false;
            }

            char listType[5] = {};
            std::memcpy(listType, bytes + body, 4);

            if (std::strcmp(listType, "sdta") == 0 || std::strcmp(listType, "pdta") == 0) {
                if (! readSubChunks(body + 4, chunkSize - 4, listType))
                    return false;
            }
        }

        pos = body + align2(chunkSize);
    }

    if (! chunks.smpl.isValid() || ! chunks.phdr.isValid() || ! chunks.pbag.isValid()
        || ! chunks.pgen.isValid() || ! chunks.inst.isValid() || ! chunks.ibag.isValid()
        || ! chunks.igen.isValid() || ! chunks.shdr.isValid()) {
        error = "SoundFont is missing one or more required pdta/sdta chunks";
        return false;
    }

    return true;
}

bool parsePhdrFromRiffStream(const juce::File& sf2File,
                             juce::MemoryBlock& phdrOut,
                             juce::String& error)
{
    if (! sf2File.existsAsFile()) {
        error = "Missing SoundFont: " + sf2File.getFullPathName();
        return false;
    }

    const auto fileSize = sf2File.getSize();
    if (fileSize <= 0 || fileSize > kMaxSf2FileBytes) {
        error = "SoundFont is empty or larger than the 512 MB limit";
        return false;
    }

    std::unique_ptr<juce::FileInputStream> stream(sf2File.createInputStream());
    if (stream == nullptr || ! stream->openedOk()) {
        error = "Could not read SoundFont: " + sf2File.getFullPathName();
        return false;
    }

    juce::uint8 riffHeader[12] = {};
    if (stream->read(riffHeader, 12) != 12
        || std::memcmp(riffHeader, "RIFF", 4) != 0
        || std::memcmp(riffHeader + 8, "sfbk", 4) != 0) {
        error = "Not a SoundFont 2 file (missing RIFF/sfbk header)";
        return false;
    }

    const auto declaredSize = static_cast<juce::int64>(readU32(riffHeader + 4));
    const auto end = std::min<juce::int64>(fileSize, 8 + declaredSize);

    while (stream->getPosition() + 8 <= end) {
        juce::uint8 hdr[8] = {};
        if (stream->read(hdr, 8) != 8) {
            error = "Truncated RIFF chunk";
            return false;
        }

        char id[5] = {};
        std::memcpy(id, hdr, 4);
        const auto chunkSize = static_cast<juce::int64>(readU32(hdr + 4));
        const auto bodyStart = stream->getPosition();
        const auto paddedEnd = bodyStart + static_cast<juce::int64>(align2(static_cast<std::size_t>(chunkSize)));

        if (chunkSize < 0 || bodyStart + chunkSize > end) {
            error = juce::String("Truncated ") + juce::String(id) + " chunk";
            return false;
        }

        if (std::strcmp(id, "LIST") == 0 && chunkSize >= 4) {
            char listType[5] = {};
            if (stream->read(listType, 4) != 4) {
                error = "Malformed LIST chunk";
                return false;
            }

            if (std::strcmp(listType, "pdta") == 0) {
                const auto listEnd = bodyStart + chunkSize;
                while (stream->getPosition() + 8 <= listEnd) {
                    juce::uint8 subHdr[8] = {};
                    if (stream->read(subHdr, 8) != 8) {
                        error = "Truncated pdta sub-chunk";
                        return false;
                    }

                    char subId[5] = {};
                    std::memcpy(subId, subHdr, 4);
                    const auto subSize = static_cast<juce::int64>(readU32(subHdr + 4));
                    const auto subBody = stream->getPosition();

                    if (subSize < 0 || subBody + subSize > listEnd) {
                        error = juce::String("Truncated ") + juce::String(subId) + " chunk";
                        return false;
                    }

                    if (std::strcmp(subId, "phdr") == 0) {
                        if (subSize == 0)
                            return true;
                        phdrOut.setSize(static_cast<std::size_t>(subSize), false);
                        if (stream->read(phdrOut.getData(), static_cast<int>(subSize)) != static_cast<int>(subSize)) {
                            error = "Could not read SoundFont phdr chunk";
                            return false;
                        }
                        return true;
                    }

                    const auto nextSub = subBody + static_cast<juce::int64>(align2(static_cast<std::size_t>(subSize)));
                    if (! stream->setPosition(nextSub)) {
                        error = "Failed seeking SoundFont pdta chunk";
                        return false;
                    }
                }
            }
        }

        if (! stream->setPosition(paddedEnd)) {
            error = "Failed seeking SoundFont RIFF chunk";
            return false;
        }
    }

    error = "SoundFont is missing pdta/phdr preset header chunk";
    return false;
}

std::vector<PresetInfo> readPresets(const Chunk& phdr)
{
    std::vector<PresetInfo> presets;
    const auto count = phdr.size / kPresetHeaderSize;

    for (std::size_t i = 0; i < count; ++i) {
        const auto* record = phdr.data + i * kPresetHeaderSize;
        const auto name = readFixedString(record, 20);

        if (name == "EOP")
            break;

        // SF2 sfPresetHeader: wPreset (the program) is at byte 20, wBank at byte 22.
        PresetInfo info;
        info.name = name;
        info.program = readU16(record + 20);
        info.bank = readU16(record + 22);
        info.index = static_cast<int>(i);
        presets.push_back(std::move(info));
    }

    return presets;
}

std::vector<Bag> readBags(const Chunk& chunk)
{
    std::vector<Bag> bags;
    const auto count = chunk.size / kBagSize;
    bags.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        Bag bag;
        bag.genIndex = readU16(chunk.data + i * kBagSize);
        bags.push_back(bag);
    }

    return bags;
}

std::vector<SampleHeader> readSamples(const Chunk& shdr)
{
    std::vector<SampleHeader> samples;
    const auto count = shdr.size / kSampleHeaderSize;

    for (std::size_t i = 0; i < count; ++i) {
        const auto* record = shdr.data + i * kSampleHeaderSize;
        const auto name = readFixedString(record, 20);

        if (name == "EOS")
            break;

        SampleHeader header;
        header.name = name;
        header.start = readU32(record + 20);
        header.end = readU32(record + 24);
        header.startLoop = readU32(record + 28);
        header.endLoop = readU32(record + 32);
        header.sampleRate = readU32(record + 36);
        header.originalPitch = record[40];
        header.pitchCorrection = static_cast<juce::int8>(record[41]);
        header.sampleLink = readU16(record + 42);
        header.sampleType = readU16(record + 44);
        samples.push_back(std::move(header));
    }

    return samples;
}

int readInstrumentBagIndex(const Chunk& inst, int index)
{
    const auto count = inst.size / kInstrumentSize;
    if (index < 0 || static_cast<std::size_t>(index) >= count)
        return -1;

    return readU16(inst.data + static_cast<std::size_t>(index) * kInstrumentSize + 20);
}

bool hasInstrumentEnd(const Chunk& inst, int index)
{
    const auto count = inst.size / kInstrumentSize;
    if (index < 0 || static_cast<std::size_t>(index) >= count)
        return true;

    return readFixedString(inst.data + static_cast<std::size_t>(index) * kInstrumentSize, 20) == "EOI";
}

std::vector<Generator> readGenerators(const Chunk& pgen, int first, int last)
{
    std::vector<Generator> generators;
    const auto count = static_cast<int>(pgen.size / kGeneratorSize);

    first = std::clamp(first, 0, count);
    last = std::clamp(last, first, count);
    generators.reserve(static_cast<std::size_t>(last - first));

    for (int i = first; i < last; ++i) {
        const auto* record = pgen.data + static_cast<std::size_t>(i) * kGeneratorSize;
        Generator generator;
        generator.oper = readU16(record);
        generator.amount = readU16(record + 2);
        generators.push_back(generator);
    }

    return generators;
}

bool containsGenerator(const std::vector<Generator>& generators, int oper)
{
    return std::any_of(generators.begin(), generators.end(),
                       [oper](const Generator& g) { return g.oper == oper; });
}

float timecentsToSeconds(int timecents, float fallback, float minimum, float maximum)
{
    if (timecents <= -32768)
        return fallback;

    const double seconds = std::pow(2.0, static_cast<double>(timecents) / 1200.0);
    return static_cast<float>(std::clamp(seconds, static_cast<double>(minimum),
                                         static_cast<double>(maximum)));
}

using SampleBuffer = std::shared_ptr<const juce::AudioBuffer<float>>;
using SampleCache = std::map<std::tuple<int, int, int, int>, SampleBuffer>;

bool applyPresetOverrides(GenState& zone, const GenState& preset)
{
    if (preset.specified[43]) {
        zone.keyLo = std::max(zone.keyLo, preset.keyLo);
        zone.keyHi = std::min(zone.keyHi, preset.keyHi);
    }

    if (preset.specified[44]) {
        zone.velLo = std::max(zone.velLo, preset.velLo);
        zone.velHi = std::min(zone.velHi, preset.velHi);
    }

    // A preset zone commonly narrows the instrument to a key or velocity band.
    // When the two ranges do not overlap there is no zone at all.
    if (zone.keyLo > zone.keyHi || zone.velLo > zone.velHi)
        return false;

    if (preset.specified[17]) zone.pan += preset.pan;
    if (preset.specified[34]) zone.attackTc = preset.attackTc;
    if (preset.specified[36]) zone.decayTc = preset.decayTc;
    if (preset.specified[37]) zone.sustainCb = preset.sustainCb;
    if (preset.specified[38]) zone.releaseTc = preset.releaseTc;
    if (preset.specified[57] && preset.exclusiveClass > 0) zone.exclusiveClass = preset.exclusiveClass;
    if (preset.specified[48]) zone.attenuation += preset.attenuation;
    if (preset.specified[51]) zone.coarseTune += preset.coarseTune;
    if (preset.specified[52]) zone.fineTune += preset.fineTune;
    if (preset.specified[56]) zone.scaleTuning = preset.scaleTuning;
    if (preset.specified[58]) zone.rootKey = preset.rootKey;
    return true;
}

bool decodeZone(const GenState& state,
                const std::vector<SampleHeader>& samples,
                const Chunk& smpl,
                SampleCache& sampleCache,
                Zone& zone,
                juce::String& error)
{
    if (state.sampleID < 0 || static_cast<std::size_t>(state.sampleID) >= samples.size()) {
        error = "SoundFont zone references an invalid sample";
        return false;
    }

    const auto& header = samples[static_cast<std::size_t>(state.sampleID)];

    // A right-channel sample is decoded together with its left partner.
    if ((header.sampleType & 0x0002) != 0)
        return false;

    const SampleHeader* rightHeader = nullptr;
    if ((header.sampleType & 0x0004) != 0 && header.sampleLink >= 0
        && static_cast<std::size_t>(header.sampleLink) < samples.size()) {
        const auto& linked = samples[static_cast<std::size_t>(header.sampleLink)];
        if ((linked.sampleType & 0x0002) != 0)
            rightHeader = &linked;
    }

    if (rightHeader == nullptr && (header.sampleType & 0x0004) != 0
        && static_cast<std::size_t>(state.sampleID) + 1 < samples.size()) {
        const auto& next = samples[static_cast<std::size_t>(state.sampleID) + 1];
        if ((next.sampleType & 0x0002) != 0)
            rightHeader = &next;
    }

    const auto totalFrames = static_cast<juce::int64>(smpl.size / 2);
    auto start = static_cast<juce::int64>(header.start) + state.startOff;
    auto end = static_cast<juce::int64>(header.end) + state.endOff;

    start = std::clamp<juce::int64>(start, 0, std::max<juce::int64>(0, totalFrames));
    end = std::clamp<juce::int64>(end, start, totalFrames);

    const auto frames = end - start;
    if (frames < 2)
        return false;

    auto rightStart = start;
    if (rightHeader != nullptr) {
        rightStart = static_cast<juce::int64>(rightHeader->start) + state.startOff;
        rightStart = std::clamp<juce::int64>(rightStart, 0, std::max<juce::int64>(0, totalFrames));
    }

    const bool stereo = rightHeader != nullptr && rightStart + frames <= totalFrames;

    const auto cacheKey = std::make_tuple(state.sampleID,
                                          static_cast<int>(start),
                                          static_cast<int>(end),
                                          static_cast<int>(rightStart));
    auto cacheIt = sampleCache.find(cacheKey);

    if (cacheIt == sampleCache.end()) {
        auto buffer = std::make_shared<juce::AudioBuffer<float>>(
            stereo ? 2 : 1, static_cast<int>(frames));

        const auto* pcm = smpl.data + static_cast<std::size_t>(start) * 2;
        for (juce::int64 i = 0; i < frames; ++i) {
            const auto left = readS16(pcm + static_cast<std::size_t>(i) * 2);
            buffer->setSample(0, static_cast<int>(i), static_cast<float>(left) / 32768.0f);

            if (stereo) {
                const auto right = readS16(smpl.data
                                           + static_cast<std::size_t>(rightStart + i) * 2);
                buffer->setSample(1, static_cast<int>(i), static_cast<float>(right) / 32768.0f);
            }
        }

        cacheIt = sampleCache.emplace(cacheKey, std::move(buffer)).first;
    }

    zone.audio = cacheIt->second;

    int loopStart = static_cast<int>(static_cast<juce::int64>(header.startLoop)
                                     + state.startLoopOff - start);
    int loopEnd = static_cast<int>(static_cast<juce::int64>(header.endLoop)
                                   + state.endLoopOff - start);

    zone.loop = false;
    zone.sampleModes = state.sampleModes;
    if (state.sampleModes == 1 || state.sampleModes == 3) {
        if (loopStart >= 0 && loopEnd > loopStart + 1
            && loopEnd <= static_cast<int>(frames)) {
            zone.loop = true;
            zone.loopStart = loopStart;
            zone.loopEnd = loopEnd - 1;
        }
    }

    const auto rootKey = state.rootKey >= 0
                             ? state.rootKey
                             : (header.originalPitch == 255 ? 60 : header.originalPitch);
    const auto tuningCents = state.coarseTune * 100 + state.fineTune + header.pitchCorrection;

    if (state.keyLo > state.keyHi || state.velLo > state.velHi)
        return false;

    zone.loKey = std::clamp(state.keyLo, 0, 127);
    zone.hiKey = std::clamp(state.keyHi, 0, 127);
    zone.loVel = std::clamp(state.velLo, 0, 127);
    zone.hiVel = std::clamp(state.velHi, 0, 127);
    zone.rootKey = std::clamp(rootKey, 0, 127);
    zone.tuneCents = static_cast<float>(std::clamp(tuningCents, -2400, 2400));
    zone.gainLinear = juce::Decibels::decibelsToGain(
        -static_cast<float>(std::clamp(state.attenuation, 0, 1440)) * 0.1f);
    zone.pan = static_cast<float>(std::clamp(state.pan, -500, 500)) / 500.0f;
    zone.attackSec = timecentsToSeconds(state.attackTc, 0.001f, 0.001f, 10.0f);
    zone.decaySec = state.specified[36] ? timecentsToSeconds(state.decayTc, 0.0f, 0.002f, 20.0f) : 0.0f;
    zone.sustainGain = juce::Decibels::decibelsToGain(
        -static_cast<float>(std::clamp(state.sustainCb, 0, 1440)) * 0.1f);
    zone.releaseSec = timecentsToSeconds(state.releaseTc, 0.005f, 0.005f, 20.0f);
    zone.exclusiveClass = std::max(0, state.exclusiveClass);
    zone.sampleRate = header.sampleRate > 0 ? static_cast<double>(header.sampleRate) : 44100.0;
    return true;
}

} // namespace

bool looksLikeSoundFont(const juce::File& sf2File)
{
    if (! sf2File.existsAsFile())
        return false;

    std::unique_ptr<juce::FileInputStream> stream(sf2File.createInputStream());
    if (stream == nullptr)
        return false;

    char header[12] = {};
    if (stream->read(header, 12) != 12)
        return false;

    return std::memcmp(header, "RIFF", 4) == 0 && std::memcmp(header + 8, "sfbk", 4) == 0;
}

juce::StringArray readPresetNames(const juce::File& sf2File, juce::String* error)
{
    juce::String localError;
    juce::StringArray names;
    juce::MemoryBlock phdrBlock;

    if (parsePhdrFromRiffStream(sf2File, phdrBlock, localError)) {
        const Chunk phdrChunk { static_cast<const juce::uint8*>(phdrBlock.getData()), phdrBlock.getSize() };
        const auto presets = readPresets(phdrChunk);
        names.ensureStorageAllocated(static_cast<int>(presets.size()));

        for (const auto& preset : presets) {
            auto label = juce::String(preset.bank).paddedLeft('0', 3)
                         + ":" + juce::String(preset.program).paddedLeft('0', 3)
                         + " " + preset.name;
            names.add(label);
        }

        if (names.isEmpty())
            localError = "SoundFont has no presets";
    }

    if (error != nullptr)
        *error = localError;

    return names;
}

std::vector<PresetInfo> readPresetInfo(const juce::File& sf2File, juce::String* error)
{
    juce::String localError;
    std::vector<PresetInfo> presets;
    juce::MemoryBlock phdrBlock;

    if (parsePhdrFromRiffStream(sf2File, phdrBlock, localError)) {
        const Chunk phdrChunk { static_cast<const juce::uint8*>(phdrBlock.getData()), phdrBlock.getSize() };
        presets = readPresets(phdrChunk);

        if (presets.empty())
            localError = "SoundFont has no presets";
    }

    if (error != nullptr)
        *error = localError;

    return presets;
}

bool loadPreset(const juce::File& sf2File,
                int presetIndex,
                Preset& preset,
                juce::String& error,
                std::atomic<float>* progress,
                const std::function<bool()>& shouldCancel)
{
    preset = Preset {};
    error.clear();

    if (shouldCancel && shouldCancel()) {
        error = "Cancelled";
        return false;
    }

    if (! sf2File.existsAsFile()) {
        error = "Missing SoundFont: " + sf2File.getFullPathName();
        return false;
    }

    if (sf2File.getSize() <= 0 || sf2File.getSize() > kMaxSf2FileBytes) {
        error = "SoundFont is empty or larger than the 512 MB limit";
        return false;
    }

    if (progress != nullptr)
        progress->store(0.05f, std::memory_order_release);

    juce::MemoryBlock block;
    if (! sf2File.loadFileAsData(block)) {
        error = "Could not read SoundFont: " + sf2File.getFullPathName();
        return false;
    }

    Sf2Chunks chunks;
    chunks.file = std::move(block);

    if (! parseRiff(chunks.file, chunks, error))
        return false;

    const auto presets = readPresets(chunks.phdr);
    if (presets.empty()) {
        error = "SoundFont has no presets";
        return false;
    }

    if (presetIndex < 0 || presetIndex >= static_cast<int>(presets.size()))
        presetIndex = 0;

    const auto& selected = presets[static_cast<std::size_t>(presetIndex)];
    const auto presetBags = readBags(chunks.pbag);
    const auto instBags = readBags(chunks.ibag);
    const auto samples = readSamples(chunks.shdr);

    if (presetBags.empty() || instBags.empty() || samples.empty()) {
        error = "SoundFont has no playable presets";
        return false;
    }

    const auto bagCount = static_cast<int>(presetBags.size());
    const auto instBagCount = static_cast<int>(instBags.size());
    const int presetBagStart = readU16(chunks.phdr.data
                                       + static_cast<std::size_t>(selected.index) * kPresetHeaderSize
                                       + 24);
    const int presetBagEnd = (selected.index + 1 < static_cast<int>(presets.size()))
                                 ? readU16(chunks.phdr.data
                                           + static_cast<std::size_t>(selected.index + 1)
                                                 * kPresetHeaderSize + 24)
                                 : bagCount - 1;

    // The terminal bag sits one past the last zone, so a bag's generator range
    // ends at the next bag; the final bag ends at the end of its generator chunk.
    const auto bagGenEnd = [](const std::vector<Bag>& bags, int bagIndex,
                              const Chunk& generators) {
        return (bagIndex + 1 < static_cast<int>(bags.size()))
                   ? bags[static_cast<std::size_t>(bagIndex + 1)].genIndex
                   : static_cast<int>(generators.size / kGeneratorSize);
    };

    GenState presetGlobal;
    struct PresetZone {
        int instrument = -1;
        GenState state;
    };
    std::vector<PresetZone> presetZones;

    for (int bagIndex = std::max(0, presetBagStart);
         bagIndex < std::clamp(presetBagEnd, 0, bagCount);
         ++bagIndex) {
        const int genStart = presetBags[static_cast<std::size_t>(bagIndex)].genIndex;
        const int genEnd = bagGenEnd(presetBags, bagIndex, chunks.pgen);
        const auto generators = readGenerators(chunks.pgen, genStart, genEnd);

        if (! containsGenerator(generators, 41)) {
            for (const auto& generator : generators)
                presetGlobal.apply(generator);
            continue;
        }

        PresetZone presetZone;
        presetZone.state = presetGlobal;
        for (const auto& generator : generators) {
            if (generator.oper == 41) {
                presetZone.instrument = generator.amount;
                presetZone.state.specified[41] = true;
            } else {
                presetZone.state.apply(generator);
            }
        }

        if (presetZone.instrument >= 0)
            presetZones.push_back(std::move(presetZone));
    }

    if (presetZones.empty()) {
        error = "SoundFont preset has no instrument zones";
        return false;
    }

    if (progress != nullptr)
        progress->store(0.15f, std::memory_order_release);

    const auto instrumentCount = static_cast<int>(chunks.inst.size / kInstrumentSize);
    int decodedZones = 0;
    SampleCache sampleCache;

    for (const auto& presetZone : presetZones) {
        if (presetZone.instrument < 0 || presetZone.instrument >= instrumentCount)
            continue;

        // A superseded load stops here instead of decoding the rest of a large bank while
        // the message thread waits in join() (plan 22 item 2H-B02).
        if (shouldCancel && shouldCancel()) {
            error = "Cancelled";
            return false;
        }

        const int instBagStart = readInstrumentBagIndex(chunks.inst, presetZone.instrument);
        const int nextInst = presetZone.instrument + 1;
        const int instBagEnd = hasInstrumentEnd(chunks.inst, nextInst)
                                   ? instBagCount - 1
                                   : readInstrumentBagIndex(chunks.inst, nextInst);

        if (instBagStart < 0)
            continue;

        GenState instrumentGlobal;
        for (int bagIndex = std::max(0, instBagStart);
             bagIndex < std::clamp(instBagEnd, 0, instBagCount);
             ++bagIndex) {
            const int genStart = instBags[static_cast<std::size_t>(bagIndex)].genIndex;
            const int genEnd = bagGenEnd(instBags, bagIndex, chunks.igen);
            const auto generators = readGenerators(chunks.igen, genStart, genEnd);

            if (! containsGenerator(generators, 53)) {
                for (const auto& generator : generators)
                    instrumentGlobal.apply(generator);
                continue;
            }

            GenState state = instrumentGlobal;
            for (const auto& generator : generators)
                state.apply(generator);

            if (! applyPresetOverrides(state, presetZone.state))
                continue;

            if (shouldCancel && shouldCancel()) {
                error = "Cancelled";
                return false;
            }

            Zone zone;
            if (decodeZone(state, samples, chunks.smpl, sampleCache, zone, error)) {
                zone.loKey = std::clamp(zone.loKey, 0, 127);
                zone.hiKey = std::clamp(zone.hiKey, 0, 127);
                preset.zones.push_back(std::move(zone));
            }

            ++decodedZones;
        }
    }

    if (preset.zones.empty()) {
        if (error.isEmpty())
            error = "SoundFont preset has no decodable sample zones";
        return false;
    }

    preset.name = selected.name;
    preset.bank = selected.bank;
    preset.program = selected.program;
    preset.index = selected.index;
    preset.listIndex = presetIndex;

    if (progress != nullptr)
        progress->store(0.95f, std::memory_order_release);

    return true;
}

} // namespace kantus::soundfont
