#include "engine/KomitesController.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/FreezeController.h"
#include "engine/HeardTempo.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPlayerCore.h"
#include "engine/KomitesPlugins.h"
#include "engine/PartWriter.h"
#include "engine/PlayAsQueue.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <vector>

namespace kantus::komites {

namespace {

constexpr const char* kRoleNames[] = { "bass", "drums", "other", "bass+drums",
                                       "bass+other", "drums+other", "bass+drums+other" };

bool isValidRole (const juce::String& role)
{
    if (role.isEmpty())
        return true;

    for (const auto* name : kRoleNames)
        if (role == name)
            return true;

    return false;
}

juce::String joinInts (const juce::Array<int>& values)
{
    juce::String text;

    for (int i = 0; i < values.size(); ++i)
        text << (i > 0 ? "," : "") << values[i];

    return text;
}

juce::Array<int> parseInts (const juce::String& text)
{
    juce::Array<int> values;
    juce::StringArray tokens;
    tokens.addTokens (text, ",", {});
    tokens.trim();
    tokens.removeEmptyStrings();

    for (const auto& token : tokens)
        values.add (token.getIntValue());

    return values;
}

juce::String midiModeName (AudioToMidiMode mode)
{
    switch (mode)
    {
        case AudioToMidiMode::bassMonophonic: return "bass";
        case AudioToMidiMode::polyphonic: return "polyphonic";
        case AudioToMidiMode::drumsPercussion: return "drums";
        default: return "melody";
    }
}

juce::var errorObject (const juce::String& code, const juce::String& message = {})
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("ok", false);
    object->setProperty ("error", code);

    if (message.isNotEmpty())
        object->setProperty ("message", message);

    return juce::var (object);
}

juce::var makeObject()
{
    return juce::var (new juce::DynamicObject());
}

bool varIsNumber (const juce::var& value)
{
    return value.isInt() || value.isDouble();
}

void setTokensProperty (juce::ValueTree& tree, const char* name, const juce::Array<int>& tokens)
{
    tree.setProperty (name, joinInts (tokens), nullptr);
}

void setStyleTokens (juce::ValueTree& tree, const juce::Array<int>& tokens)
{
    setTokensProperty (tree, "styleTokens", tokens);
}

const char* energyWord (int energy) noexcept
{
    switch (energy)
    {
        case 0: return "low";
        case 1: return "med";
        case 2: return "high";
        default: return "auto";
    }
}

const char* effectiveEnergyWord (int energy) noexcept
{
    return energy == 0 ? "low" : (energy == 2 ? "high" : "med");
}

std::unique_ptr<juce::AudioFormatWriter> createFloatWriter (const juce::File& file, double sampleRate)
{
    file.getParentDirectory().createDirectory();

    auto fileStream = std::make_unique<juce::FileOutputStream> (file);

    if (! fileStream->openedOk())
        return {};

    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);

    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions{}
                             .withSampleRate (sampleRate)
                             .withNumChannels (2)
                             .withBitsPerSample (32)
                             .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);

    return wav.createWriterFor (stream, options);
}

std::unique_ptr<juce::AudioFormatReader> createReader (const juce::File& file)
{
    juce::WavAudioFormat wav;
    auto* stream = new juce::FileInputStream (file);
    return std::unique_ptr<juce::AudioFormatReader> (wav.createReaderFor (stream, true));
}

} // namespace

namespace {

const juce::Identifier kSectionsNode { "SECTIONS" };
const juce::Identifier kSectionNode { "SECTION" };
const juce::Identifier kLapStylesNode { "LAP_STYLES" };
const juce::Identifier kLapStyleNode { "LAP_STYLE" };

} // namespace

const juce::Identifier KomitesController::kPlayerProp { "kantusKomitesPlayer" };
const juce::Identifier KomitesController::kStateNode { "KOMITES_PLAYER" };

//==============================================================================
juce::ValueTree KomitesController::PlayerState::toValueTree() const
{
    juce::ValueTree tree (kStateNode);
    tree.setProperty ("presetId", presetId, nullptr);
    tree.setProperty ("role", role, nullptr);
    tree.setProperty ("styleText", styleText, nullptr);
    tree.setProperty ("styleTokens", joinInts (styleTokens), nullptr);
    tree.setProperty ("energyBaseText", energyBaseText, nullptr);
    tree.setProperty ("lowTokens", joinInts (lowTokens), nullptr);
    tree.setProperty ("highTokens", joinInts (highTokens), nullptr);
    tree.setProperty ("styleClip", styleClip, nullptr);
    tree.setProperty ("clipWeight", clipWeight, nullptr);
    tree.setProperty ("styleLevels", styleLevels, nullptr);
    tree.setProperty ("follow", follow, nullptr);
    tree.setProperty ("styleAmount", styleAmount, nullptr);
    tree.setProperty ("roleStrength", roleStrength, nullptr);
    tree.setProperty ("variation", variation, nullptr);
    tree.setProperty ("range", range, nullptr);
    tree.setProperty ("seed", seed, nullptr);
    tree.setProperty ("tacet", tacet, nullptr);
    tree.setProperty ("tighterStyle", tighterStyle, nullptr);
    tree.setProperty ("listensTo", listensTo.joinIntoString (","), nullptr);
    tree.setProperty ("mirror", mirror, nullptr);
    tree.setProperty ("mirrorMode", mirrorMode, nullptr);
    tree.setProperty ("mirrorObeysRole", mirrorObeysRole, nullptr);
    tree.setProperty ("coarseStyle", coarseStyle, nullptr);
    tree.setProperty ("fineStyle", fineStyle, nullptr);
    tree.setProperty ("styleLink", styleLink, nullptr);
    tree.setProperty ("cutoff", cutoff, nullptr);
    tree.setProperty ("memory", memory, nullptr);
    tree.setProperty ("nudge", juce::String (nudge[0]) + "," + juce::String (nudge[1]) + ","
                                   + juce::String (nudge[2]), nullptr);
    tree.setProperty ("wanderSeconds", wanderSeconds, nullptr);
    tree.setProperty ("listenFirstFrames", listenFirstFrames, nullptr);
    tree.setProperty ("timingOffsetMs", timingOffsetMs, nullptr);
    tree.setProperty ("followChords", followChords, nullptr);
    tree.setProperty ("interact", interact, nullptr);

    if (! sections.isEmpty())
    {
        juce::ValueTree sectionList (kSectionsNode);

        for (const auto& section : sections)
        {
            juce::ValueTree node (kSectionNode);
            node.setProperty ("markerId", section.markerId, nullptr);
            node.setProperty ("styleText", section.styleText, nullptr);
            setStyleTokens (node, section.styleTokens);
            node.setProperty ("tacet", section.tacet, nullptr);
            node.setProperty ("energy", section.energy, nullptr);
            sectionList.addChild (node, -1, nullptr);
        }

        tree.addChild (sectionList, -1, nullptr);
    }

    if (! lapStyles.isEmpty())
    {
        juce::ValueTree lapList (kLapStylesNode);

        for (const auto& lapStyle : lapStyles)
        {
            juce::ValueTree node (kLapStyleNode);
            node.setProperty ("styleText", lapStyle.styleText, nullptr);
            setStyleTokens (node, lapStyle.styleTokens);
            lapList.addChild (node, -1, nullptr);
        }

        tree.addChild (lapList, -1, nullptr);
    }

    return tree;
}

KomitesController::PlayerState KomitesController::PlayerState::fromValueTree (const juce::ValueTree& tree)
{
    PlayerState state;

    if (! tree.isValid())
        return state;

    auto readString = [&tree] (const char* name, juce::String& target)
    {
        if (tree.hasProperty (name))
            target = tree.getProperty (name).toString();
    };

    auto readInt = [&tree] (const char* name, int& target)
    {
        if (tree.hasProperty (name))
            target = (int) tree.getProperty (name);
    };

    auto readFloat = [&tree] (const char* name, float& target)
    {
        if (tree.hasProperty (name))
            target = (float) (double) tree.getProperty (name);
    };

    auto readBool = [&tree] (const char* name, bool& target)
    {
        if (tree.hasProperty (name))
            target = (bool) tree.getProperty (name);
    };

    readString ("presetId", state.presetId);
    readString ("role", state.role);
    readString ("styleText", state.styleText);
    state.styleTokens = parseInts (tree.getProperty ("styleTokens", "").toString());
    readString ("energyBaseText", state.energyBaseText);
    state.lowTokens = parseInts (tree.getProperty ("lowTokens", "").toString());
    state.highTokens = parseInts (tree.getProperty ("highTokens", "").toString());
    readString ("styleClip", state.styleClip);
    readFloat ("clipWeight", state.clipWeight);
    readInt ("styleLevels", state.styleLevels);
    readFloat ("follow", state.follow);
    readFloat ("styleAmount", state.styleAmount);
    readFloat ("roleStrength", state.roleStrength);
    readFloat ("variation", state.variation);
    readInt ("range", state.range);
    readInt ("seed", state.seed);
    readBool ("tacet", state.tacet);
    readBool ("tighterStyle", state.tighterStyle);
    state.listensTo = juce::StringArray::fromTokens (tree.getProperty ("listensTo", "").toString(), ",", {});
    state.listensTo.trim();
    state.listensTo.removeEmptyStrings();
    readFloat ("mirror", state.mirror);
    readString ("mirrorMode", state.mirrorMode);
    readBool ("mirrorObeysRole", state.mirrorObeysRole);
    readFloat ("coarseStyle", state.coarseStyle);
    readFloat ("fineStyle", state.fineStyle);
    readBool ("styleLink", state.styleLink);
    readInt ("cutoff", state.cutoff);
    readFloat ("memory", state.memory);

    if (tree.hasProperty ("nudge"))
    {
        auto nudges = parseInts (tree.getProperty ("nudge").toString());

        for (int i = 0; i < 3 && i < nudges.size(); ++i)
            state.nudge[i] = nudges[i];
    }

    readFloat ("wanderSeconds", state.wanderSeconds);
    readInt ("listenFirstFrames", state.listenFirstFrames);
    readInt ("timingOffsetMs", state.timingOffsetMs);

    if (tree.hasProperty ("followChords"))
        state.followChords = (bool) tree.getProperty ("followChords");
    else
        state.followChords = state.role != "drums";

    readFloat ("interact", state.interact);

    if (auto sectionList = tree.getChildWithName (kSectionsNode); sectionList.isValid())
    {
        for (int i = 0; i < sectionList.getNumChildren(); ++i)
        {
            auto node = sectionList.getChild (i);

            if (! node.hasType (kSectionNode))
                continue;

            SectionStyle section;
            section.markerId = (int) node.getProperty ("markerId", 0);
            section.styleText = node.getProperty ("styleText", "").toString();
            section.styleTokens = parseInts (node.getProperty ("styleTokens", "").toString());
            section.tacet = (bool) node.getProperty ("tacet", false);
            section.energy = (int) node.getProperty ("energy", -1);
            state.sections.add (section);
        }
    }

    if (auto lapList = tree.getChildWithName (kLapStylesNode); lapList.isValid())
    {
        for (int i = 0; i < lapList.getNumChildren(); ++i)
        {
            auto node = lapList.getChild (i);

            if (! node.hasType (kLapStyleNode))
                continue;

            LapStyle lapStyle;
            lapStyle.styleText = node.getProperty ("styleText", "").toString();
            lapStyle.styleTokens = parseInts (node.getProperty ("styleTokens", "").toString());
            state.lapStyles.add (lapStyle);
        }
    }

    return state;
}

KomitesController::PlayerState KomitesController::PlayerState::fromPreset (const KomitesPreset& p)
{
    PlayerState s;
    s.useSound (p);
    s.follow = p.follow;
    s.styleAmount = p.styleAmount;
    s.variation = p.variation;
    return s;
}

void KomitesController::PlayerState::useSound (const KomitesPreset& p)
{
    presetId = p.id;
    role = p.role;
    styleText = p.prompt;
    styleLevels = p.styleLevels;
    styleClip = {};
    followChords = p.role != "drums";

    // A sound of tokens has no words to add "sparse" or "driving" to, so its energy is in the
    // variation alone (variationForEnergy).
    styleTokens = p.tokens;
    lowTokens = p.tokens;
    highTokens = p.tokens;
    energyBaseText = p.tokens.isEmpty() ? juce::String() : styleText;

    if (p.own)
    {
        follow = p.follow;
        styleAmount = p.styleAmount;
        variation = p.variation;
    }
}

void KomitesController::PlayerState::useWords (const juce::String& words)
{
    const auto* sound = KomitesPresets::find (presetId);
    const bool isTheSound = sound != nullptr && ! sound->tokens.isEmpty() && words == sound->prompt;

    if (sound != nullptr && ! sound->tokens.isEmpty())
        styleLevels = isTheSound ? sound->styleLevels : KomitesPreset().styleLevels;

    styleText = words;
    styleTokens = isTheSound ? sound->tokens : juce::Array<int>();
    lowTokens = styleTokens;
    highTokens = styleTokens;
    energyBaseText = isTheSound ? words : juce::String();
}

KomitesPreset KomitesController::PlayerState::toSound (const juce::String& name) const
{
    KomitesPreset sound;
    sound.label = name.trim();
    sound.role = role;
    sound.prompt = styleText;
    sound.styleLevels = styleLevels;
    sound.follow = follow;
    sound.styleAmount = styleAmount;
    sound.variation = variation;

    if (styleTokens.size() == 12)
        sound.tokens = styleTokens;

    return sound;
}

int KomitesController::autoEnergyForSectionName (const juce::String& name)
{
    const auto lower = name.toLowerCase();

    for (const char* word : { "intro", "outro", "break", "interlude", "ending" })
        if (lower.contains (word))
            return 0;

    const bool preChorus = lower.contains ("pre-chorus") || lower.contains ("pre chorus")
                           || lower.contains ("prechorus");

    if (! preChorus && lower.contains ("chorus"))
        return 2;

    for (const char* word : { "hook", "drop", "climax" })
        if (lower.contains (word))
            return 2;

    return 1;
}

int KomitesController::energyAt (const PlayerState& state, const MarkerController::MarkerInfo& section)
{
    for (const auto& entry : state.sections)
        if (entry.markerId == section.markerId)
            return entry.energy >= 0 ? entry.energy : autoEnergyForSectionName (section.name);

    return autoEnergyForSectionName (section.name);
}

KomitesController::EffectiveStyle KomitesController::effectiveStyleAt (
    const PlayerState& state, const std::vector<MarkerController::MarkerInfo>& sections,
    double beat, bool cycling, std::uint32_t lap)
{
    EffectiveStyle result;

    const MarkerController::MarkerInfo* activeMarker = nullptr;

    for (const auto& marker : sections)
    {
        if (beat < marker.startBeat || beat >= marker.startBeat + marker.lengthBeats)
            continue;

        activeMarker = &marker;
        break;
    }

    if (activeMarker != nullptr)
        result.energy = energyAt (state, *activeMarker);

    const auto energyTokens = [&state, &result]() -> const juce::Array<int>&
    {
        const bool validBase = state.energyBaseText == state.styleText;

        if (result.energy == 0 && validBase && state.lowTokens.size() == 12)
            return state.lowTokens;

        if (result.energy == 2 && validBase && state.highTokens.size() == 12)
            return state.highTokens;

        return state.styleTokens;
    };

    if (cycling && ! state.lapStyles.isEmpty())
    {
        const auto index = (int) (lap % (std::uint32_t) state.lapStyles.size());
        const auto& lapStyle = state.lapStyles[index];
        result.tokens = lapStyle.styleTokens;
        result.tacet = state.tacet; // the player's own Tacet holds over every lap
        result.from = EffectiveStyle::From::lap;
        result.lapIndex = index;
        return result;
    }

    if (activeMarker != nullptr)
    {
        auto found = std::find_if (state.sections.begin(), state.sections.end(),
                                   [&activeMarker] (const SectionStyle& section)
                                   {
                                       return section.markerId == activeMarker->markerId;
                                   });

        if (found != state.sections.end())
        {
            const bool hasStyle = found->styleTokens.size() == 12 || found->styleText.isNotEmpty();

            if (hasStyle || found->tacet || found->energy >= 0)
            {
                result.from = EffectiveStyle::From::section;
                result.markerId = activeMarker->markerId;
                result.tacet = found->tacet || state.tacet; // a section never undoes the player's Tacet
                result.tokens = hasStyle ? found->styleTokens : energyTokens();
                return result;
            }
        }
    }

    result.tokens = energyTokens();
    result.tacet = state.tacet;
    return result;
}

namespace {

bool nearFloat (float a, float b) noexcept
{
    return std::abs (a - b) <= 1.0e-6f;
}

bool tokensMatch (const juce::Array<int>& a, const juce::Array<int>& b)
{
    if (a.size() != b.size())
        return false;

    for (int i = 0; i < a.size(); ++i)
        if (a[i] != b[i])
            return false;

    return true;
}

bool stateMatches (const KomitesController::PlayerState& a, const KomitesController::PlayerState& b)
{
    if (! tokensMatch (a.styleTokens, b.styleTokens))
        return false;

    if (a.presetId != b.presetId
        || a.role != b.role
        || a.styleText != b.styleText
        || a.styleClip != b.styleClip
        || ! nearFloat (a.clipWeight, b.clipWeight)
        || a.styleLevels != b.styleLevels
        || ! nearFloat (a.follow, b.follow)
        || ! nearFloat (a.styleAmount, b.styleAmount)
        || ! nearFloat (a.roleStrength, b.roleStrength)
        || ! nearFloat (a.variation, b.variation)
        || a.range != b.range
        || a.seed != b.seed
        || a.tacet != b.tacet
        || a.tighterStyle != b.tighterStyle
        || a.listensTo != b.listensTo
        || ! nearFloat (a.mirror, b.mirror)
        || a.mirrorMode != b.mirrorMode
        || a.mirrorObeysRole != b.mirrorObeysRole
        || ! nearFloat (a.coarseStyle, b.coarseStyle)
        || ! nearFloat (a.fineStyle, b.fineStyle)
        || a.styleLink != b.styleLink
        || a.cutoff != b.cutoff
        || ! nearFloat (a.memory, b.memory)
        || a.nudge[0] != b.nudge[0] || a.nudge[1] != b.nudge[1] || a.nudge[2] != b.nudge[2]
        || ! nearFloat (a.wanderSeconds, b.wanderSeconds)
        || a.listenFirstFrames != b.listenFirstFrames
        || a.timingOffsetMs != b.timingOffsetMs
        || a.followChords != b.followChords
        || ! nearFloat (a.interact, b.interact)
        || a.sections.size() != b.sections.size()
        || a.lapStyles.size() != b.lapStyles.size())
        return false;

    for (int i = 0; i < a.sections.size(); ++i)
    {
        const auto& x = a.sections[i];
        const auto& y = b.sections[i];

        if (x.markerId != y.markerId || x.styleText != y.styleText || x.tacet != y.tacet
            || x.energy != y.energy
            || ! tokensMatch (x.styleTokens, y.styleTokens))
            return false;
    }

    for (int i = 0; i < a.lapStyles.size(); ++i)
    {
        const auto& x = a.lapStyles[i];
        const auto& y = b.lapStyles[i];

        if (x.styleText != y.styleText || ! tokensMatch (x.styleTokens, y.styleTokens))
            return false;
    }

    return true;
}

} // namespace

//==============================================================================
struct KomitesController::Impl final : public juce::ChangeListener
{
    Impl (AudioSession& s, KomitesEngineService& v)
        : session (s), service (v), sessionStartedMs (juce::Time::currentTimeMillis()) {}

    ~Impl() override
    {
        if (listeningToUndo && edit != nullptr)
            edit->getUndoManager().removeChangeListener (this);

        deleteAllTemporaryFiles();
    }

    struct Segment
    {
        juce::File file;
        std::unique_ptr<juce::AudioFormatWriter> writer;
        std::int64_t samples = 0;
    };

    struct Run
    {
        std::int64_t timelineSample = 0;
        std::uint32_t lap = 0;
        int numSamples = 0;
        int segment = 0;
        std::int64_t fileOffset = 0; // offset inside its segment file
    };

    struct Pass
    {
        juce::String trackId;
        std::uint32_t epoch = 0;
        double rate = 48000.0;
        std::vector<Segment> segments;
        std::vector<Run> runs;
        std::int64_t totalSamples = 0;
        float peak = 0.0f; ///< the loudest sample so far
        double lastHeardAt = 0.0;
        bool recordedArmed = false;
        PlayerState state;
    };

    /** One side of a player's jam (its input or its output): the newest 2 minutes of blocks,
        oldest first, at the device rate. */
    struct JamSeries
    {
        double rate = 48000.0;
        std::int64_t startStream = 0;
        bool hasData = false;
        std::vector<float> left;
        std::vector<float> right;

        /** Peak of both channels per kPeakChunk samples, by absolute stream chunk, from
            peakFirstChunk: the Jam tab's overview reads these, never the samples. */
        static constexpr std::int64_t kPeakChunk = 480;
        std::int64_t peakFirstChunk = 0;
        std::vector<float> peaks;

        static std::int64_t chunkOf (std::int64_t stream) noexcept
        {
            return stream >= 0 ? stream / kPeakChunk : -((-stream + kPeakChunk - 1) / kPeakChunk);
        }

        std::int64_t size() const noexcept { return (std::int64_t) left.size(); }
        std::int64_t endStream() const noexcept { return startStream + size(); }

        void reset (double newRate, std::int64_t stream)
        {
            rate = newRate;
            startStream = stream;
            hasData = true;
            left.clear();
            right.clear();
            peaks.clear();
            peakFirstChunk = chunkOf (stream);
        }

        void append (std::int64_t stream, const float* l, const float* r, int count,
                     double deviceRate)
        {
            if (count <= 0 || l == nullptr || r == nullptr)
                return;

            if (! hasData || std::abs (rate - deviceRate) > 1.0e-6)
            {
                reset (deviceRate, stream);
            }
            else if (stream > endStream() || stream + count <= startStream)
            {
                // A new jam epoch or a jump in the device stream: start over, never pad.
                reset (deviceRate, stream);
            }

            const auto keepFrom = std::max (stream, startStream);
            const auto keepTo = stream + count;

            if (keepTo <= keepFrom)
                return;

            const auto offset = (int) (keepFrom - stream);
            left.insert (left.end(), l + offset, l + count);
            right.insert (right.end(), r + offset, r + count);

            for (auto i = keepFrom; i < keepTo; ++i)
            {
                const auto index = (std::size_t) (chunkOf (i) - peakFirstChunk);

                if (index >= peaks.size())
                    peaks.resize (index + 1, 0.0f);

                const auto at = (int) (i - stream);
                peaks[index] = std::max ({ peaks[index], std::abs (l[at]), std::abs (r[at]) });
            }

            // Keep the last 2 minutes. Trim in one-second steps so the front erase stays rare
            // while the buffer runs.
            const auto maxSamples = (std::int64_t) std::ceil (120.0 * deviceRate);

            if ((std::int64_t) left.size() > maxSamples + (std::int64_t) std::llround (deviceRate))
            {
                const auto drop = (std::int64_t) left.size() - maxSamples;
                left.erase (left.begin(), left.begin() + drop);
                right.erase (right.begin(), right.begin() + drop);
                startStream += drop;

                const auto firstChunk = chunkOf (startStream);
                const auto dropChunks = (std::size_t) std::min<std::int64_t> (
                    firstChunk - peakFirstChunk, (std::int64_t) peaks.size());
                peaks.erase (peaks.begin(), peaks.begin() + (std::ptrdiff_t) dropChunks);
                peakFirstChunk = firstChunk;
            }
        }

        void clear()
        {
            left.clear();
            right.clear();
            peaks.clear();
            hasData = false;
        }

        /** The peak over stream [from, to), from the chunk peaks (a chunk counts when it starts
            in the range). */
        float peakOver (std::int64_t from, std::int64_t to) const noexcept
        {
            if (! hasData || peaks.empty())
                return 0.0f;

            const auto first = std::max (chunkOf (from + kPeakChunk - 1), peakFirstChunk);
            const auto last = std::min (chunkOf (to + kPeakChunk - 1),
                                        peakFirstChunk + (std::int64_t) peaks.size());
            float peak = 0.0f;

            for (auto c = first; c < last; ++c)
                peak = std::max (peak, peaks[(std::size_t) (c - peakFirstChunk)]);

            return peak;
        }

        /** Stream [from, from + count) into `buffer`, silent where this side has nothing. */
        void copyTo (juce::AudioBuffer<float>& buffer, std::int64_t from, int count) const
        {
            buffer.clear();

            const auto first = std::max (from, startStream);
            const auto n = (int) (std::min (from + count, endStream()) - first);

            if (n <= 0)
                return;

            buffer.copyFrom (0, (int) (first - from), left.data() + (first - startStream), n);
            buffer.copyFrom (1, (int) (first - from), right.data() + (first - startStream), n);
        }
    };

    struct JamHistory
    {
        JamSeries input;
        JamSeries output;

        bool empty() const noexcept { return ! input.hasData && ! output.hasData; }

        /** Where the player and what it heard both have audio: [first, second). */
        std::pair<std::int64_t, std::int64_t> range() const noexcept
        {
            if (! input.hasData)
                return { output.startStream, output.endStream() };

            if (! output.hasData)
                return { input.startStream, input.endStream() };

            return { std::max (input.startStream, output.startStream),
                     std::min (input.endStream(), output.endStream()) };
        }

        void clear()
        {
            input.clear();
            output.clear();
        }
    };

    /** The last two minutes of a jam with these players. */
    struct JamSpan
    {
        double rate = 48000.0;
        std::int64_t end = 0;  ///< the newest stream position
        std::int64_t held = 0; ///< samples before it, from the player that has played longest
        const JamSeries* input = nullptr;      ///< what you played
        std::vector<const JamSeries*> outputs; ///< one per player, null without any
    };

    JamSpan jamSpanOf (const juce::Array<te::AudioTrack*>& tracks) const
    {
        JamSpan jam;
        std::int64_t start = 0;
        bool any = false;

        for (auto* track : tracks)
        {
            const auto found = track != nullptr ? jamHistories.find (track->itemID.toString()) : jamHistories.end();

            if (found == jamHistories.end() || found->second.empty())
            {
                jam.outputs.push_back (nullptr);
                continue;
            }

            const auto& history = found->second;
            jam.outputs.push_back (history.output.hasData ? &history.output : nullptr);

            const auto [from, to] = history.range();
            start = any ? std::min (start, from) : from;

            if (! any || to > jam.end)
            {
                jam.end = to;
                jam.rate = history.input.hasData ? history.input.rate : history.output.rate;
            }

            any = true;
        }

        jam.held = any ? juce::jlimit<std::int64_t> (0, (std::int64_t) std::ceil (121.0 * jam.rate), jam.end - start) : 0;

        // Every player keeps what it heard. Yours alone is what a player heard that listens to
        // no other player; of those, the one that heard the most of you.
        const auto all = te::getAudioTracks (*edit);
        std::pair<bool, float> best { false, -1.0f };

        for (auto* track : tracks)
        {
            const auto found = track != nullptr ? jamHistories.find (track->itemID.toString()) : jamHistories.end();

            if (found == jamHistories.end() || ! found->second.input.hasData)
                continue;

            bool onlyYou = true;

            for (auto* heard : KomitesController::tracksHeardBy (*track, all))
                onlyYou = onlyYou && ! KomitesController::isPlayerTrack (*heard);

            const auto& input = found->second.input;
            const std::pair<bool, float> score { onlyYou, input.peakOver (jam.end - jam.held, jam.end) };

            if (score > best)
            {
                best = score;
                jam.input = &input;
            }
        }

        return jam;
    }

    /** Your own track, when what the players heard can go straight onto it: it is the only one
        you play on, it is an audio track with nothing there yet, and Kantus did not colour the
        sound on its way (the raw input, or a clean strip with its fader at 0 dB). */
    te::AudioTrack* ownTrackForJam (const juce::Array<te::AudioTrack*>& inputs, te::TimeRange range) const
    {
        if (inputs.size() != 1)
            return nullptr;

        auto* track = inputs.getFirst();

        if (track->state["kantusTrackKind"].toString() != "audio" || ProjectController::isAuxBusTrack (*track))
            return nullptr;

        for (auto* clip : track->getClips())
            if (clip != nullptr && clip->getPosition().time.overlaps (range))
                return nullptr;

        if (! project->isTrackMonitoring (*track))
            return track;

        for (auto* plugin : track->pluginList)
        {
            if (plugin == nullptr || ! plugin->isEnabled() || isListenerPlugin (plugin)
                || dynamic_cast<te::LevelMeterPlugin*> (plugin) != nullptr
                || dynamic_cast<te::AuxSendPlugin*> (plugin) != nullptr)
                continue;

            auto* fader = dynamic_cast<te::VolumeAndPanPlugin*> (plugin);

            if (fader == nullptr || std::abs (fader->getVolumeDb()) > 0.1f || std::abs (fader->getPan()) > 0.01f)
                return nullptr;
        }

        return track;
    }

    static constexpr int kDrainCapacity = 16384;

    AudioSession& session;
    KomitesEngineService& service;
    te::Edit* edit = nullptr;
    ProjectController* project = nullptr;

    std::map<juce::String, std::unique_ptr<Pass>> passes;
    std::map<juce::String, std::unique_ptr<Pass>> keptPasses;
    std::map<juce::String, JamHistory> jamHistories;

    /** Listens for the beat of the jam kept last. A newer one makes it give up. */
    std::shared_ptr<std::atomic<bool>> jamListening = std::make_shared<std::atomic<bool>> (false);
    juce::ThreadPool jamListener { juce::ThreadPoolOptions{}.withThreadName ("Jam tempo").withNumberOfThreads (1)
                                       .withDesiredThreadPriority (juce::Thread::Priority::low) };

    struct OwnPartsSent
    {
        std::weak_ptr<KomitesPlayerCore> core;
        std::vector<OwnPartsTimeline::Part> parts;
    };

    std::map<juce::String, OwnPartsSent> ownPartsSent;

    /** The last PlayerState sent to the service for each track: a state that differs (an undo,
        redo, reopen or reload) is sent again, and missing embeds are requested. */
    std::map<juce::String, PlayerState> lastSentStates;
    bool listeningToUndo = false;
    std::uint64_t passFileCounter = 0;
    juce::int64 sessionStartedMs = 0;
    KomitesEngineService::State lastEngineState = KomitesEngineService::State::stopped;

    std::vector<float> drainL;
    std::vector<float> drainR;
    juce::AudioBuffer<float> chunkBuffer;
    juce::AudioBuffer<float> silenceBuffer;

    bool hasTransportOverride = false;
    bool overridePlaying = false;
    bool overrideRecording = false;

    /** The test seam for the base segment length; 0 uses the app's 600 s. */
    double segmentSecondsForTesting = 0.0;

    std::shared_ptr<bool> alive = std::make_shared<bool> (true);
    std::weak_ptr<bool> aliveWeak = alive;

    //==========================================================================
    te::AudioTrack* findTrack (const juce::String& trackId) const
    {
        if (edit == nullptr)
            return nullptr;

        for (auto* track : te::getAudioTracks (*edit))
            if (track != nullptr && track->itemID.toString() == trackId)
                return track;

        return nullptr;
    }

    juce::Array<te::AudioTrack*> playerTracks() const
    {
        juce::Array<te::AudioTrack*> players;

        if (edit != nullptr)
            for (auto* track : te::getAudioTracks (*edit))
                if (track != nullptr && KomitesController::isPlayerTrack (*track))
                    players.add (track);

        return players;
    }

    bool transportPlaying() const
    {
        if (hasTransportOverride)
            return overridePlaying;

        return edit != nullptr && edit->getTransport().isPlaying();
    }

    bool transportRecording() const
    {
        if (hasTransportOverride)
            return overrideRecording;

        return edit != nullptr && edit->getTransport().isRecording();
    }

    double beatAt (std::int64_t timelineSample, double rate) const
    {
        if (edit == nullptr || rate <= 0.0)
            return 0.0;

        return edit->tempoSequence
            .toBeats (te::TimePosition::fromSeconds ((double) timelineSample / rate))
            .inBeats();
    }

    void closeSegment (Segment& segment)
    {
        if (segment.writer != nullptr)
        {
            segment.writer->flush();
            segment.writer.reset();
        }
    }

    void closeWriter (Pass& pass)
    {
        for (auto& segment : pass.segments)
            closeSegment (segment);
    }

    bool passHasFile (const Pass& pass) const
    {
        for (const auto& segment : pass.segments)
            if (segment.file.existsAsFile())
                return true;

        return false;
    }

    void deletePassFile (Pass& pass)
    {
        for (auto& segment : pass.segments)
        {
            closeSegment (segment);

            if (segment.file != juce::File{})
                segment.file.deleteFile();
        }

        pass.segments.clear();
        pass.runs.clear();
    }

    void deleteAllTemporaryFiles()
    {
        for (auto& entry : passes)
            deletePassFile (*entry.second);

        for (auto& entry : keptPasses)
            deletePassFile (*entry.second);

        passes.clear();
        keptPasses.clear();
        jamHistories.clear();
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        syncAllPlayerStates (false);
    }

    static bool roleHasOther (const PlayerState& state)
    {
        if (state.role.isNotEmpty())
            return state.role.contains ("other");

        if (const auto* preset = KomitesPresets::find (state.presetId))
            return juce::String (preset->role) == "other";

        return false;
    }

    void applyPlayerSettings (const juce::String& trackId, const PlayerState& state)
    {
        auto hub = service.getHub();
        const double rate = hub != nullptr ? hub->getSampleRate() : 48000.0;
        const auto samples = (std::int64_t) std::llround ((double) state.timingOffsetMs * rate / 1000.0);

        if (auto core = service.coreForTrack (trackId))
        {
            core->setTimingOffsetSamples (samples);
            core->setFollowChords (state.followChords);
            core->setInteract (state.interact);
            core->setPresenceDip (roleHasOther (state));
        }
    }

    void requestMissingEmbeds (const juce::String& trackId, const PlayerState& state)
    {
        if (state.needsWordsRead())
        {
            if (state.styleClip.isNotEmpty())
                embedStyle (trackId, state.styleText, state.styleClip, state.clipWeight);
            else
                embed (trackId, state.styleText);
        }

        if (state.needsEnergyWordsRead())
        {
            embedEnergyStyle (trackId, state.styleText, state.styleClip, state.clipWeight, 0);
            embedEnergyStyle (trackId, state.styleText, state.styleClip, state.clipWeight, 2);
        }

        for (const auto& section : state.sections)
            if (section.styleText.isNotEmpty() && section.styleTokens.size() != 12)
                embedSection (trackId, section.markerId, section.styleText);

        for (int i = 0; i < state.lapStyles.size(); ++i)
            if (state.lapStyles[i].styleText.isNotEmpty()
                && state.lapStyles[i].styleTokens.size() != 12)
                embedLap (trackId, i, state.lapStyles[i].styleText);
    }

    bool syncTrackState (te::AudioTrack& track, bool forceSend)
    {
        const auto trackId = track.itemID.toString();
        const auto state = getStateOf (track);

        if (! state.has_value())
            return false;

        auto found = lastSentStates.find (trackId);

        // The saved Timing offset always applies, live or idle, and reaches a core that was
        // recreated after a device change. Writing it is one atomic store.
        applyPlayerSettings (trackId, *state);

        if (! forceSend && found != lastSentStates.end() && stateMatches (found->second, *state))
            return false;

        lastSentStates[trackId] = *state;
        service.sendControls (trackId, KomitesController::buildSetMessage (
                                           *state, service.getVoiceOf (trackId)));
        requestMissingEmbeds (trackId, *state);
        return true;
    }

    /** An embed request made before the engine was ready failed; ask again when it becomes
        ready so a reopened player's styles end up with their tokens. */
    void retryMissingEmbedsOnReady()
    {
        const auto state = service.getStatus().state;
        const bool becameReady = state == KomitesEngineService::State::ready
                                 && lastEngineState != KomitesEngineService::State::ready;
        lastEngineState = state;

        if (! becameReady || edit == nullptr)
            return;

        for (auto* track : playerTracks())
            if (track != nullptr)
                if (auto playerState = getStateOf (*track))
                    requestMissingEmbeds (track->itemID.toString(), *playerState);
    }

    void syncAllPlayerStates (bool forceSend)
    {
        if (edit == nullptr)
            return;

        std::set<juce::String> liveIds;

        for (auto* track : playerTracks())
        {
            if (track == nullptr)
                continue;

            liveIds.insert (track->itemID.toString());
            syncTrackState (*track, forceSend);
        }

        for (auto it = lastSentStates.begin(); it != lastSentStates.end();)
            it = liveIds.find (it->first) == liveIds.end() ? lastSentStates.erase (it) : std::next (it);
    }

    /** The recording folder's pass directory. */
    juce::File passFolderFor (te::Edit& currentEdit) const
    {
        const auto tracks = te::getAudioTracks (currentEdit);

        if (tracks.isEmpty() || tracks[0] == nullptr)
            return {};

        const auto recordingFolder =
            currentEdit.engine.getEngineBehaviour().getFileForNewAudioRecording (*tracks[0], ".wav")
                .getParentDirectory();
        return recordingFolder == juce::File{} ? juce::File{}
                                               : recordingFolder.getChildFile ("Komites passes");
    }

    std::set<juce::String> referencedTakeFiles() const
    {
        std::set<juce::String> files;

        if (edit == nullptr)
            return files;

        for (auto* track : te::getAudioTracks (*edit))
        {
            if (track == nullptr)
                continue;

            for (auto* clip : track->getClips())
                if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clip))
                    files.insert (wave->getOriginalFile().getFullPathName());

            if (project != nullptr)
                for (const auto& folder : project->getTakeFolders (*track))
                    for (const auto& take : folder.takes)
                        if (take.audioFile != juce::File{})
                            files.insert (take.audioFile.getFullPathName());
        }

        return files;
    }

    /** Project open: remove pass files left by an earlier session that no take references. */
    void sweepStalePassFiles()
    {
        if (edit == nullptr)
            return;

        const auto folder = passFolderFor (*edit);

        if (folder == juce::File{} || ! folder.isDirectory())
            return;

        const auto referenced = referencedTakeFiles();
        const auto files = folder.findChildFiles (juce::File::findFiles, false, "komites-pass-*");

        for (const auto& file : files)
        {
            if (! file.hasFileExtension (".wav"))
                continue;

            if (referenced.find (file.getFullPathName()) != referenced.end())
                continue;

            if (file.getLastModificationTime().toMilliseconds() < sessionStartedMs)
                file.deleteFile();
        }
    }

    /** The length of one segment of a pass, in samples at its rate: the base length (600 s, or
        the test seam) but at least twice the cycle while the transport loops. */
    std::int64_t passSegmentLength (const Pass& pass) const
    {
        if (pass.rate <= 0.0)
            return 0;

        double seconds = segmentSecondsForTesting > 0.0 ? segmentSecondsForTesting : 600.0;

        if (auto hub = service.getHub())
        {
            const auto loop = hub->getLoop();

            if (loop.looping && loop.end > loop.start)
                seconds = juce::jmax (seconds,
                                      2.0 * (double) (loop.end - loop.start) / pass.rate);
        }

        return (std::int64_t) std::llround (seconds * pass.rate);
    }

    bool shouldRollSegment (const Pass& pass) const
    {
        if (pass.recordedArmed || pass.segments.empty())
            return false;

        const auto length = passSegmentLength (pass);
        return length > 0 && pass.segments.back().samples > length;
    }

    bool startSegment (Pass& pass)
    {
        auto* track = findTrack (pass.trackId);

        if (track == nullptr || edit == nullptr)
            return false;

        // Passes live in their own folder with a recognizable prefix, so a crash leaves files
        // the next project open can sweep without mistaking them for takes.
        const auto recordingFolder =
            edit->engine.getEngineBehaviour().getFileForNewAudioRecording (*track, ".wav")
                .getParentDirectory();
        const auto passFolder = recordingFolder.getChildFile ("Komites passes");
        passFolder.createDirectory();
        auto file = passFolder.getChildFile ("komites-pass-" + juce::String (++passFileCounter)
                                             + ".wav");

        if (file.exists())
            file = file.getNonexistentSibling (false);

        Segment segment;
        segment.file = file;
        segment.writer = createFloatWriter (segment.file, pass.rate);

        if (segment.writer == nullptr)
            return false;

        pass.segments.push_back (std::move (segment));
        return true;
    }

    /** While a pass is not recorded only the previous and the current segment are kept; anything
        older is dropped, files and runs. A roll just added the current one, so three means the
        front is older than the previous. */
    void pruneSegments (Pass& pass)
    {
        while (pass.segments.size() > 2)
        {
            auto& oldest = pass.segments.front();
            closeSegment (oldest);

            if (oldest.file != juce::File{})
                oldest.file.deleteFile();

            pass.segments.erase (pass.segments.begin());

            pass.runs.erase (std::remove_if (pass.runs.begin(), pass.runs.end(),
                                             [] (const Run& run) { return run.segment <= 0; }),
                             pass.runs.end());

            for (auto& run : pass.runs)
                --run.segment;
        }
    }

    bool appendBlock (Pass& pass, const KomitesCaptureRing::BlockInfo& info)
    {
        if (pass.segments.empty() || shouldRollSegment (pass))
        {
            closeWriter (pass);

            if (! startSegment (pass))
                return false;

            if (! pass.recordedArmed)
                pruneSegments (pass);
        }

        const int numSamples = juce::jmin (info.numSamples, kDrainCapacity);

        if (numSamples <= 0)
            return false;

        auto& segment = pass.segments.back();

        if (segment.writer == nullptr)
            return false;

        float* channels[2] = { drainL.data(), drainR.data() };

        if (! segment.writer->writeFromFloatArrays (channels, 2, numSamples))
            return false;

        Run run;
        run.timelineSample = info.timelineSample;
        run.lap = info.lap;
        run.numSamples = numSamples;
        run.segment = (int) pass.segments.size() - 1;
        run.fileOffset = segment.samples;
        pass.runs.push_back (run);
        segment.samples += numSamples;
        pass.totalSamples += numSamples;
        pass.lastHeardAt = juce::Time::getMillisecondCounterHiRes() / 1000.0;

        for (int channel = 0; channel < 2; ++channel)
        {
            const auto range = juce::FloatVectorOperations::findMinAndMax (channels[channel], numSamples);
            pass.peak = juce::jmax (pass.peak, -range.getStart(), range.getEnd());
        }

        return true;
    }

    bool writeTakeAudio (Pass& pass, std::int64_t rangeStart, std::int64_t rangeLength,
                         const std::function<bool (const Run&)>& include, const juce::File& target)
    {
        if (rangeLength <= 0 || ! passHasFile (pass))
            return false;

        auto writer = createFloatWriter (target, pass.rate);

        if (writer == nullptr)
            return false;

        if (chunkBuffer.getNumSamples() < 2048)
        {
            chunkBuffer.setSize (2, 2048, false, true, true);
            silenceBuffer.setSize (2, 2048, false, true, true);
        }

        silenceBuffer.clear();

        // A pass is split over its segment files: open each one only when a run needs it.
        std::vector<std::unique_ptr<juce::AudioFormatReader>> readers (pass.segments.size());

        auto readerFor = [&pass, &readers] (int segment) -> juce::AudioFormatReader*
        {
            if (segment < 0 || segment >= (int) readers.size())
                return nullptr;

            auto& reader = readers[(std::size_t) segment];

            if (reader == nullptr)
                reader = createReader (pass.segments[(std::size_t) segment].file);

            return reader.get();
        };

        auto writeSilence = [this, &writer] (std::int64_t count)
        {
            while (count > 0)
            {
                const auto n = (int) juce::jmin<std::int64_t> (count, 2048);

                if (! writer->writeFromAudioSampleBuffer (silenceBuffer, 0, n))
                    return false;

                count -= n;
            }

            return true;
        };

        const auto rangeEnd = rangeStart + rangeLength;
        std::int64_t cursor = rangeStart;
        bool ok = true;

        for (const auto& run : pass.runs)
        {
            if (! include (run))
                continue;

            const auto runStart = run.timelineSample;
            const auto runEnd = run.timelineSample + run.numSamples;
            // Never write a timeline position twice (overlapping runs would lengthen the take
            // and shift everything after them).
            const auto from = juce::jmax (juce::jmax (runStart, rangeStart), cursor);
            const auto to = juce::jmin (runEnd, rangeEnd);

            if (to <= from)
                continue;

            if (from > cursor)
                ok = ok && writeSilence (from - cursor);

            auto* reader = readerFor (run.segment);

            if (reader == nullptr)
            {
                ok = ok && writeSilence (to - from);
                cursor = to;
                continue;
            }

            auto position = from;

            while (ok && position < to)
            {
                const auto n = (int) juce::jmin<std::int64_t> (to - position, 2048);
                chunkBuffer.clear();
                reader->read (&chunkBuffer, 0, n,
                              run.fileOffset + (position - run.timelineSample), true, true);
                ok = writer->writeFromAudioSampleBuffer (chunkBuffer, 0, n);
                position += n;
            }

            cursor = to;
        }

        if (ok && cursor < rangeEnd)
            ok = writeSilence (rangeEnd - cursor);

        writer->flush();
        return ok;
    }

    bool makeTake (Pass& pass, te::AudioTrack& track, std::int64_t rangeStart,
                   std::int64_t rangeLength, const std::function<bool (const Run&)>& include,
                   int lap, juce::String& folderId, int& indexInFolder)
    {
        if (edit == nullptr || project == nullptr)
            return false;

        const auto file = edit->engine.getEngineBehaviour().getFileForNewAudioRecording (track, ".wav");

        if (! writeTakeAudio (pass, rangeStart, rangeLength, include, file))
        {
            file.deleteFile();
            return false;
        }

        const auto startBeat = beatAt (rangeStart, pass.rate);
        const auto endBeat = beatAt (rangeStart + rangeLength, pass.rate);

        // A new pass joins the takes already over its bars, so the two never sound together.
        const auto joined = folderId.isNotEmpty()
                                ? folderId
                                : project->findOverlappingTakeFolderId (track, startBeat, endBeat,
                                                                        ProjectController::TakeFolderKind::audio);
        const auto folder = joined.isNotEmpty() ? project->getTakeFolder (track, joined) : std::nullopt;

        ProjectController::TakeInfo info;
        info.name = "Magenta Take " + juce::String (folder.has_value() ? (int) folder->takes.size() + 1 : 1);
        info.audioFile = file;
        info.startBeat = startBeat;
        info.lengthBeats = juce::jmax (endBeat - startBeat, 1.0e-6);
        const auto metadata = takeMetadata (pass.state);
        metadata->setProperty ("lap", lap);
        info.metadataJson = juce::JSON::toString (juce::var (metadata.get()), true);

        juce::String resolved = folderId;

        if (resolved.isEmpty())
            resolved = project->addTakeInPlace (track, info, ProjectController::TakeFolderKind::audio);
        else
            project->addTakeToRegionFolder (track, resolved, info,
                                            ProjectController::TakeFolderKind::audio,
                                            false, true);

        if (resolved.isEmpty())
            return false;

        folderId = resolved;
        ++indexInFolder;
        return true;
    }

    bool writeTakes (Pass& pass, te::AudioTrack& track)
    {
        if (edit == nullptr || pass.runs.empty())
            return false;

        const auto rate = pass.rate;
        auto loop = service.getHub() != nullptr ? service.getHub()->getLoop()
                                                : KomitesListenHub::LoopRange{};
        bool anyWrap = false;

        for (const auto& run : pass.runs)
            if (run.lap > 0)
                anyWrap = true;

        const bool lapMode = anyWrap && loop.looping && loop.end > loop.start;

        undo::beginTransaction (*edit, "Record Magenta Takes");

        juce::String folderId;
        int indexInFolder = 0;
        int takesWritten = 0;

        if (lapMode)
        {
            std::set<std::uint32_t> laps;

            for (const auto& run : pass.runs)
                laps.insert (run.lap);

            const auto minimumCovered = (std::int64_t) std::llround (rate);

            for (const auto lap : laps)
            {
                std::int64_t covered = 0;

                for (const auto& run : pass.runs)
                {
                    if (run.lap != lap)
                        continue;

                    const auto from = juce::jmax (run.timelineSample, loop.start);
                    const auto to = juce::jmin (run.timelineSample + run.numSamples, loop.end);

                    if (to > from)
                        covered += to - from;
                }

                if (covered < minimumCovered)
                    continue;

                const auto lapValue = (int) lap;

                if (makeTake (pass, track, loop.start, loop.end - loop.start,
                              [lap] (const Run& run) { return run.lap == lap; },
                              lapValue, folderId, indexInFolder))
                    ++takesWritten;
            }
        }
        else
        {
            std::int64_t start = pass.runs.front().timelineSample;
            std::int64_t end = start;

            for (const auto& run : pass.runs)
            {
                start = juce::jmin (start, run.timelineSample);
                end = juce::jmax (end, run.timelineSample + run.numSamples);
            }

            if (end > start
                && makeTake (pass, track, start, end - start,
                             [] (const Run&) { return true; },
                             (int) pass.runs.front().lap, folderId, indexInFolder))
                ++takesWritten;
        }

        undo::sealOpenTransaction (*edit);
        return takesWritten > 0;
    }

    void finishPass (const juce::String& trackId, Pass& pass, bool keepFileIfNoTakes)
    {
        closeWriter (pass);

        auto* track = findTrack (trackId);
        bool wroteTakes = false;

        if (track != nullptr && pass.recordedArmed && ! pass.runs.empty())
            wroteTakes = writeTakes (pass, *track);

        if (! wroteTakes && keepFileIfNoTakes && ! pass.runs.empty()
            && passHasFile (pass))
        {
            if (auto existing = keptPasses.find (trackId); existing != keptPasses.end())
                deletePassFile (*existing->second);

            keptPasses[trackId] = std::make_unique<Pass> (std::move (pass));
            return;
        }

        deletePassFile (pass);
    }

    /** Tells the player where its own track holds recorded parts, when that changed. */
    void sendOwnParts (te::AudioTrack& track, const std::shared_ptr<KomitesPlayerCore>& core, double rate)
    {
        std::vector<OwnPartsTimeline::Part> parts;

        for (auto* clip : track.getClips())
        {
            if (clip == nullptr || clip->isMuted() || dynamic_cast<te::WaveAudioClip*> (clip) == nullptr)
                continue;

            const auto range = clip->getEditTimeRange();
            parts.push_back ({ (std::int64_t) std::llround (range.getStart().inSeconds() * rate),
                               (std::int64_t) std::llround (range.getEnd().inSeconds() * rate) });
        }

        auto& sent = ownPartsSent[track.itemID.toString()];

        if (sent.core.lock() == core && sent.parts == parts)
            return;

        sent.core = core;
        sent.parts = parts;

        OwnPartsTimeline timeline;

        for (const auto& part : parts)
            if (timeline.count < OwnPartsTimeline::kMaxParts)
                timeline.parts[(std::size_t) timeline.count++] = part;

        core->setOwnParts (timeline);
    }

    void dropStalePasses()
    {
        for (auto it = ownPartsSent.begin(); it != ownPartsSent.end();)
            it = findTrack (it->first) == nullptr ? ownPartsSent.erase (it) : std::next (it);

        for (auto it = passes.begin(); it != passes.end();)
        {
            if (findTrack (it->first) == nullptr)
            {
                deletePassFile (*it->second);
                it = passes.erase (it);
            }
            else
            {
                ++it;
            }
        }

        for (auto it = keptPasses.begin(); it != keptPasses.end();)
        {
            if (findTrack (it->first) == nullptr)
            {
                deletePassFile (*it->second);
                it = keptPasses.erase (it);
            }
            else
            {
                ++it;
            }
        }

        for (auto it = jamHistories.begin(); it != jamHistories.end();)
            it = findTrack (it->first) == nullptr ? jamHistories.erase (it) : std::next (it);
    }

    void pump()
    {
        if (edit == nullptr)
            return;

        syncAllPlayerStates (false);
        retryMissingEmbedsOnReady();
        dropStalePasses();

        auto hub = service.getHub();
        const double rate = hub != nullptr ? hub->getSampleRate() : 48000.0;
        const bool playing = transportPlaying();
        const bool recording = transportRecording();

        if ((int) drainL.size() < kDrainCapacity)
        {
            drainL.assign ((std::size_t) kDrainCapacity, 0.0f);
            drainR.assign ((std::size_t) kDrainCapacity, 0.0f);
        }

        for (auto* track : playerTracks())
        {
            if (track == nullptr)
                continue;

            const auto trackId = track->itemID.toString();
            service.sourceForTrack (trackId);
            auto core = service.coreForTrack (trackId);

            if (core == nullptr)
                continue;

            const bool recordingHere = playing && recording && project != nullptr
                                       && project->isTrackArmed (*track);
            core->setPlaysOverOwnParts (recordingHere);
            sendOwnParts (*track, core, rate);

            auto& ring = core->getCaptureRing();
            KomitesCaptureRing::BlockInfo info;

            while (ring.read (info, drainL.data(), drainR.data(), kDrainCapacity))
            {
                // A recorded part was heard here, so this is nothing to keep from the last pass.
                if (info.covered && ! recordingHere)
                    continue;

                // Jam blocks carry no timeline position: they feed the jam history, not a pass.
                if (info.timelineSample == KomitesListenHub::kNoTimeline)
                {
                    jamHistories[trackId].output.append (info.stream, drainL.data(),
                                                         drainR.data(), info.numSamples, rate);
                    continue;
                }

                auto found = passes.find (trackId);

                if (found == passes.end())
                {
                    if (auto kept = keptPasses.find (trackId); kept != keptPasses.end())
                    {
                        deletePassFile (*kept->second);
                        keptPasses.erase (kept);
                    }

                    auto pass = std::make_unique<Pass>();
                    pass->trackId = trackId;
                    pass->epoch = info.epoch;
                    pass->rate = rate;

                    if (auto state = getStateOf (*track))
                        pass->state = *state;

                    found = passes.emplace (trackId, std::move (pass)).first;
                }
                else if (found->second->epoch != info.epoch)
                {
                    auto previous = std::move (found->second);
                    passes.erase (found);
                    finishPass (trackId, *previous, false);

                    auto pass = std::make_unique<Pass>();
                    pass->trackId = trackId;
                    pass->epoch = info.epoch;
                    pass->rate = rate;

                    if (auto state = getStateOf (*track))
                        pass->state = *state;

                    found = passes.emplace (trackId, std::move (pass)).first;
                }

                appendBlock (*found->second, info);
            }

            auto& inputRing = core->getInputCaptureRing();

            while (inputRing.read (info, drainL.data(), drainR.data(), kDrainCapacity))
                jamHistories[trackId].input.append (info.stream, drainL.data(), drainR.data(),
                                                    info.numSamples, rate);

            auto current = passes.find (trackId);

            if (current == passes.end())
                continue;

            if (playing && recording && project != nullptr && project->isTrackArmed (*track))
                current->second->recordedArmed = true;

            const bool live = service.getLiveState (trackId)
                              == KomitesEngineService::PlayerLiveState::live;

            if (! playing || ! live)
            {
                auto pass = std::move (current->second);
                passes.erase (current);
                finishPass (trackId, *pass, true);
            }
        }
    }

    std::optional<PlayerState> getStateOf (const te::AudioTrack& track) const
    {
        auto tree = track.state.getChildWithName (KomitesController::kStateNode);

        if (! tree.isValid())
            return std::nullopt;

        return PlayerState::fromValueTree (tree);
    }

    void storeTokens (const juce::String& trackId, const juce::String& styleText,
                      const juce::Array<int>& tokens)
    {
        auto* track = findTrack (trackId);

        if (track == nullptr)
            return;

        auto tree = track->state.getChildWithName (KomitesController::kStateNode);

        if (! tree.isValid())
            return;

        if (tree.getProperty ("styleText").toString() != styleText)
            return;

        if (tokens.size() == 12)
            setStyleTokens (tree, tokens);
        else
            tree.setProperty ("styleTokens", "", nullptr);

        syncTrackState (*track, false);
    }

    void embed (const juce::String& trackId, const juce::String& styleText)
    {
        auto weak = aliveWeak;
        auto* self = this;

        service.embedText (styleText, [weak, self, trackId, styleText] (juce::Array<int> tokens)
        {
            if (auto aliveFlag = weak.lock(); aliveFlag != nullptr && *aliveFlag)
                self->storeTokens (trackId, styleText, tokens);
        });
    }

    juce::File resolveClipFile (const juce::String& path) const
    {
        const auto file = juce::File::isAbsolutePath (path) ? juce::File (path) : juce::File();

        if (file != juce::File{})
            return file;

        const auto projectFile = session.getSessionSafety().getProjectFile();

        if (projectFile == juce::File{})
            return juce::File (path);

        return projectFile.getParentDirectory().getChildFile (path);
    }

    void storeStyleTokens (const juce::String& trackId, const juce::String& styleText,
                           const juce::String& styleClip, float clipWeight,
                           const juce::Array<int>& tokens)
    {
        auto* track = findTrack (trackId);

        if (track == nullptr)
            return;

        auto tree = track->state.getChildWithName (KomitesController::kStateNode);

        if (! tree.isValid())
            return;

        if (tree.getProperty ("styleText").toString() != styleText
            || tree.getProperty ("styleClip").toString() != styleClip)
            return;

        if (std::abs ((float) (double) tree.getProperty ("clipWeight", 0.5) - clipWeight) > 1.0e-4f)
            return;

        if (tokens.size() == 12)
            setStyleTokens (tree, tokens);
        else
            tree.setProperty ("styleTokens", "", nullptr);

        syncTrackState (*track, false);
    }

    void embedEnergyStyle (const juce::String& trackId, const juce::String& styleText,
                           const juce::String& styleClip, float clipWeight, int energy)
    {
        auto weak = aliveWeak;
        auto* self = this;
        const auto text = styleText + (energy == 0 ? KomitesController::kLowEnergySuffix
                                                   : KomitesController::kHighEnergySuffix);
        const auto clip = styleClip.isNotEmpty() ? resolveClipFile (styleClip) : juce::File();

        service.embedStyle (text, clip, clipWeight,
                            [weak, self, trackId, styleText, styleClip, clipWeight, energy]
                            (juce::Array<int> tokens)
        {
            if (auto aliveFlag = weak.lock(); aliveFlag != nullptr && *aliveFlag)
                self->storeEnergyTokens (trackId, styleText, styleClip, clipWeight, energy, tokens);
        });
    }

    void storeEnergyTokens (const juce::String& trackId, const juce::String& styleText,
                            const juce::String& styleClip, float clipWeight, int energy,
                            const juce::Array<int>& tokens)
    {
        auto* track = findTrack (trackId);

        if (track == nullptr)
            return;

        auto tree = track->state.getChildWithName (KomitesController::kStateNode);

        if (! tree.isValid())
            return;

        if (tree.getProperty ("styleText").toString() != styleText
            || tree.getProperty ("styleClip").toString() != styleClip)
            return;

        if (std::abs ((float) (double) tree.getProperty ("clipWeight", 0.5) - clipWeight) > 1.0e-4f)
            return;

        const char* property = energy == 0 ? "lowTokens" : "highTokens";

        if (tokens.size() == 12)
            setTokensProperty (tree, property, tokens);
        else
            tree.setProperty (property, "", nullptr);

        const auto low = parseInts (tree.getProperty ("lowTokens", "").toString());
        const auto high = parseInts (tree.getProperty ("highTokens", "").toString());

        if (low.size() == 12 && high.size() == 12)
            tree.setProperty ("energyBaseText", styleText, nullptr);

        syncTrackState (*track, false);
    }

    void embedStyle (const juce::String& trackId, const juce::String& styleText,
                     const juce::String& styleClip, float clipWeight)
    {
        auto weak = aliveWeak;
        auto* self = this;

        service.embedStyle (styleText, resolveClipFile (styleClip), clipWeight,
                            [weak, self, trackId, styleText, styleClip, clipWeight] (juce::Array<int> tokens)
        {
            if (auto aliveFlag = weak.lock(); aliveFlag != nullptr && *aliveFlag)
                self->storeStyleTokens (trackId, styleText, styleClip, clipWeight, tokens);
        });
    }

    void storeSectionTokens (const juce::String& trackId, int markerId,
                             const juce::String& styleText, const juce::Array<int>& tokens)
    {
        auto* track = findTrack (trackId);

        if (track == nullptr)
            return;

        auto tree = track->state.getChildWithName (KomitesController::kStateNode);

        if (! tree.isValid())
            return;

        auto list = tree.getChildWithName (kSectionsNode);

        if (! list.isValid())
            return;

        for (int i = 0; i < list.getNumChildren(); ++i)
        {
            auto node = list.getChild (i);

            if (! node.hasType (kSectionNode) || (int) node.getProperty ("markerId", 0) != markerId)
                continue;

            if (node.getProperty ("styleText", "").toString() != styleText)
                return;

            if (tokens.size() == 12)
                setStyleTokens (node, tokens);
            else
                node.setProperty ("styleTokens", "", nullptr);

            syncTrackState (*track, false);
            return;
        }
    }

    void storeLapTokens (const juce::String& trackId, int lapIndex,
                         const juce::String& styleText, const juce::Array<int>& tokens)
    {
        auto* track = findTrack (trackId);

        if (track == nullptr)
            return;

        auto tree = track->state.getChildWithName (KomitesController::kStateNode);

        if (! tree.isValid())
            return;

        auto list = tree.getChildWithName (kLapStylesNode);

        if (! list.isValid() || lapIndex < 0 || lapIndex >= list.getNumChildren())
            return;

        auto node = list.getChild (lapIndex);

        if (! node.hasType (kLapStyleNode) || node.getProperty ("styleText", "").toString() != styleText)
            return;

        if (tokens.size() == 12)
            setStyleTokens (node, tokens);
        else
            node.setProperty ("styleTokens", "", nullptr);

        syncTrackState (*track, false);
    }

    void embedSection (const juce::String& trackId, int markerId, const juce::String& styleText)
    {
        auto weak = aliveWeak;
        auto* self = this;

        service.embedText (styleText, [weak, self, trackId, markerId, styleText] (juce::Array<int> tokens)
        {
            if (auto aliveFlag = weak.lock(); aliveFlag != nullptr && *aliveFlag)
                self->storeSectionTokens (trackId, markerId, styleText, tokens);
        });
    }

    void embedLap (const juce::String& trackId, int lapIndex, const juce::String& styleText)
    {
        auto weak = aliveWeak;
        auto* self = this;

        service.embedText (styleText, [weak, self, trackId, lapIndex, styleText] (juce::Array<int> tokens)
        {
            if (auto aliveFlag = weak.lock(); aliveFlag != nullptr && *aliveFlag)
                self->storeLapTokens (trackId, lapIndex, styleText, tokens);
        });
    }
};

//==============================================================================
KomitesController::KomitesController (AudioSession& session, KomitesEngineService& service)
    : impl (std::make_unique<Impl> (session, service))
{
}

KomitesController::~KomitesController()
{
    stopTimer();

    if (impl != nullptr)
    {
        *impl->alive = false;
        impl->jamListening->store (false);
    }

    impl.reset();
}

void KomitesController::setEdit (te::Edit& edit, ProjectController& project)
{
    const bool sameEdit = impl->edit == &edit;
    impl->jamListening->store (false);
    impl->deleteAllTemporaryFiles();
    impl->lastSentStates.clear();
    impl->edit = &edit;
    impl->project = &project;

    // A reopened project replaces (and frees) its old edit before calling here, so only an
    // in-place setEdit on the same edit can detach the listener from it.
    if (impl->listeningToUndo && sameEdit)
        edit.getUndoManager().removeChangeListener (impl.get());

    edit.getUndoManager().addChangeListener (impl.get());
    impl->listeningToUndo = true;

    startTimer (100);

    // Reopened project: every player's saved controls go to the engine (or are stored for the
    // next voice grant), and styles whose tokens are missing are embedded again.
    for (auto* track : impl->playerTracks())
        if (track != nullptr)
            impl->service.sourceForTrack (track->itemID.toString());

    impl->syncAllPlayerStates (true);
    impl->sweepStalePassFiles();
}

bool KomitesController::isNamedAfterItsSound (const te::AudioTrack& track, const PlayerState& state)
{
    const auto* preset = KomitesPresets::find (state.presetId);
    return preset != nullptr && track.getName() == preset->label;
}

te::AudioTrack* KomitesController::createPlayer (const juce::String& presetId,
                                                 const juce::String& name,
                                                 const std::function<void (PlayerState&)>& prepareState)
{
    if (impl->edit == nullptr || impl->project == nullptr)
        return nullptr;

    const auto* preset = KomitesPresets::byIdOrName (presetId);

    if (preset == nullptr)
        return nullptr;

    auto& edit = *impl->edit;
    auto& undoManager = edit.getUndoManager();

    undo::beginTransaction (edit, "New Magenta Player");

    auto* track = impl->project->addAudioTrack (name.trim().isNotEmpty() ? name.trim()
                                                                        : juce::String (preset->label));

    if (track == nullptr)
    {
        undo::sealOpenTransaction (edit);
        return nullptr;
    }

    track->state.setProperty (kPlayerProp, 1, &undoManager);

    auto state = PlayerState::fromPreset (*preset);

    if (prepareState)
        prepareState (state);

    track->state.addChild (state.toValueTree(), -1, &undoManager);

    auto pluginState = te::createValueTree (te::IDs::PLUGIN, te::IDs::type,
                                            KomitesPlayerPlugin::xmlTypeName);
    pluginState.setProperty (te::IDs::enabled, true, nullptr);
    pluginState.setProperty (te::IDs::remapOnTempoChange, true, nullptr);

    if (auto plugin = edit.getPluginCache().createNewPlugin (pluginState))
        track->pluginList.insertPlugin (plugin, 0, nullptr);

    undo::nameTransaction (edit, "New Magenta Player");
    undo::sealOpenTransaction (edit);

    impl->service.syncEditPlugins();

    const auto trackId = track->itemID.toString();
    impl->service.sourceForTrack (trackId);

    if (state.needsWordsRead())
        impl->embed (trackId, state.styleText);

    if (state.needsEnergyWordsRead())
    {
        impl->embedEnergyStyle (trackId, state.styleText, state.styleClip, state.clipWeight, 0);
        impl->embedEnergyStyle (trackId, state.styleText, state.styleClip, state.clipWeight, 2);
    }

    for (const auto& section : state.sections)
        if (section.styleText.isNotEmpty())
            impl->embedSection (trackId, section.markerId, section.styleText);

    for (int i = 0; i < state.lapStyles.size(); ++i)
        if (state.lapStyles[i].styleText.isNotEmpty())
            impl->embedLap (trackId, i, state.lapStyles[i].styleText);

    impl->lastSentStates[trackId] = state;
    impl->service.sendControls (trackId, buildSetMessage (state, -1));
    impl->applyPlayerSettings (trackId, state);
    return track;
}

void KomitesController::copyPlayer (const te::Track& from, te::Track& to, juce::UndoManager* undoManager)
{
    const auto state = from.state.getChildWithName (kStateNode);

    if (! isPlayerTrack (from) || ! state.isValid())
        return;

    to.state.setProperty (kPlayerProp, 1, undoManager);

    if (const auto old = to.state.getChildWithName (kStateNode); old.isValid())
        to.state.removeChild (old, undoManager);

    to.state.addChild (state.createCopy(), -1, undoManager);
}

bool KomitesController::isPlayerTrack (const te::Track& track)
{
    return (bool) track.state.getProperty (kPlayerProp, false);
}

juce::Array<te::AudioTrack*> KomitesController::getPlayerTracks() const
{
    return impl->playerTracks();
}

std::optional<KomitesController::PlayerState>
KomitesController::getState (const te::AudioTrack& track) const
{
    return impl->getStateOf (track);
}

bool KomitesController::setState (te::AudioTrack& track, const PlayerState& state, Undo undo,
                                   const juce::String& transactionName)
{
    if (impl->edit == nullptr || ! isPlayerTrack (track))
        return false;

    auto& edit = *impl->edit;
    auto& undoManager = edit.getUndoManager();
    const auto trackId = track.itemID.toString();
    const auto previous = impl->getStateOf (track);

    auto updated = state;

    if (previous.has_value() && previous->styleText != updated.styleText
        && updated.styleTokens == previous->styleTokens)
        updated.useWords (updated.styleText);

    if (previous.has_value()
        && (previous->styleClip != updated.styleClip
            || std::abs (previous->clipWeight - updated.clipWeight) > 1.0e-4f)
        && updated.styleTokens == previous->styleTokens)
        updated.styleTokens.clear();

    if (previous.has_value()
        && (previous->styleText != updated.styleText
            || previous->styleClip != updated.styleClip
            || std::abs (previous->clipWeight - updated.clipWeight) > 1.0e-4f))
    {
        // A new sound brings its own; anything else has to be read again.
        const bool brought = updated.energyBaseText == updated.styleText
                             && updated.lowTokens != previous->lowTokens && updated.highTokens != previous->highTokens;

        if (! brought)
        {
            if (updated.lowTokens == previous->lowTokens)
                updated.lowTokens.clear();

            if (updated.highTokens == previous->highTokens)
                updated.highTokens.clear();

            updated.energyBaseText.clear();
        }
    }

    std::vector<int> sectionsToEmbed;
    std::vector<int> lapsToEmbed;

    for (int i = 0; i < updated.sections.size(); ++i)
    {
        auto& section = updated.sections.getReference (i);

        if (previous.has_value())
        {
            auto old = std::find_if (previous->sections.begin(), previous->sections.end(),
                                     [&section] (const SectionStyle& candidate)
                                     {
                                         return candidate.markerId == section.markerId;
                                     });

            if (old != previous->sections.end())
            {
                if (old->styleText != section.styleText && section.styleTokens == old->styleTokens)
                    section.styleTokens.clear();

                if (old->styleText == section.styleText)
                    continue;
            }
        }

        if (section.styleText.isNotEmpty())
            sectionsToEmbed.push_back (i);
    }

    for (int i = 0; i < updated.lapStyles.size(); ++i)
    {
        auto& lapStyle = updated.lapStyles.getReference (i);

        if (previous.has_value() && i < previous->lapStyles.size())
        {
            const auto& old = previous->lapStyles[i];

            if (old.styleText != lapStyle.styleText && lapStyle.styleTokens == old.styleTokens)
                lapStyle.styleTokens.clear();

            if (old.styleText == lapStyle.styleText)
                continue;
        }

        if (lapStyle.styleText.isNotEmpty())
            lapsToEmbed.push_back (i);
    }

    const bool begins = undo == Undo::newStep || undo == Undo::gestureStart;
    const bool seals = undo == Undo::newStep || undo == Undo::gestureEnd;

    if (begins)
        undo::beginTransaction (edit, transactionName);

    auto tree = track.state.getChildWithName (kStateNode);

    if (tree.isValid())
        track.state.removeChild (tree, &undoManager);

    track.state.addChild (updated.toValueTree(), -1, &undoManager);
    undo::nameTransaction (edit, transactionName);

    if (seals)
        undo::sealOpenTransaction (edit);

    impl->lastSentStates[trackId] = updated;
    impl->service.sendControls (trackId, buildSetMessage (updated, impl->service.getVoiceOf (trackId)));

    if (! previous.has_value() || previous->timingOffsetMs != updated.timingOffsetMs
        || previous->followChords != updated.followChords
        || ! nearFloat (previous->interact, updated.interact)
        || previous->role != updated.role || previous->presetId != updated.presetId)
        impl->applyPlayerSettings (trackId, updated);

    const bool styleChanged = ! previous.has_value() || previous->styleText != updated.styleText;
    const bool clipChanged = ! previous.has_value() || previous->styleClip != updated.styleClip
                             || std::abs (previous->clipWeight - updated.clipWeight) > 1.0e-4f;

    if (styleChanged || clipChanged)
    {
        if (updated.styleClip.isNotEmpty())
            impl->embedStyle (trackId, updated.styleText, updated.styleClip, updated.clipWeight);
        else if (updated.styleTokens.size() != 12)
            impl->embed (trackId, updated.styleText);

        if (updated.styleClip.isNotEmpty() || updated.needsEnergyWordsRead())
        {
            impl->embedEnergyStyle (trackId, updated.styleText, updated.styleClip, updated.clipWeight, 0);
            impl->embedEnergyStyle (trackId, updated.styleText, updated.styleClip, updated.clipWeight, 2);
        }
    }

    for (const auto index : sectionsToEmbed)
        impl->embedSection (trackId, updated.sections[index].markerId,
                            updated.sections[index].styleText);

    for (const auto index : lapsToEmbed)
        impl->embedLap (trackId, index, updated.lapStyles[index].styleText);

    return true;
}

float KomitesController::variationForEnergy (float variation, int energy)
{
    const auto scale = energy == 0 ? 0.92f : (energy == 2 ? 1.08f : 1.0f);
    return juce::jlimit (0.6f, 1.4f, variation * scale);
}

bool KomitesController::hearsEverythingElse (const te::AudioTrack& player)
{
    return player.state.getChildWithName (kStateNode).getProperty ("listensTo").toString()
               .removeCharacters (", ").isEmpty();
}

juce::Array<te::AudioTrack*> KomitesController::tracksHeardBy (const te::AudioTrack& player,
                                                               const juce::Array<te::AudioTrack*>& tracks)
{
    juce::StringArray listed;
    listed.addTokens (player.state.getChildWithName (kStateNode).getProperty ("listensTo").toString(), ",", {});
    listed.trim();
    listed.removeEmptyStrings();

    juce::Array<te::AudioTrack*> heard;

    if (listed.size() == 1 && listed[0] == "none")
        return heard;

    for (auto* track : tracks)
        if (track != nullptr && track != &player
            && (listed.isEmpty() ? ! isPlayerTrack (*track) && ! ProjectController::isAuxBusTrack (*track)
                                 : listed.contains (track->itemID.toString())))
            heard.add (track);

    return heard;
}

juce::DynamicObject::Ptr KomitesController::takeMetadata (const PlayerState& state)
{
    juce::DynamicObject::Ptr object = new juce::DynamicObject();
    object->setProperty ("preset", state.presetId);
    object->setProperty ("role", state.role);
    object->setProperty ("styleText", state.styleText);
    juce::Array<juce::var> tokens;

    for (const auto token : state.styleTokens)
        tokens.add (token);

    object->setProperty ("styleTokens", juce::var (tokens));
    object->setProperty ("styleLevels", state.styleLevels);
    object->setProperty ("cfgStyle", (double) state.styleAmount);
    object->setProperty ("cfgAudio", (double) state.follow);
    object->setProperty ("cfgRole", (double) state.roleStrength);
    object->setProperty ("temperature", (double) state.variation);
    object->setProperty ("topK", state.range);
    object->setProperty ("seed", state.seed);
    object->setProperty ("tighterStyle", state.tighterStyle);
    return object;
}

juce::var KomitesController::buildSetMessage (const PlayerState& state, int voice)
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("op", "set");
    object->setProperty ("voice", voice);
    object->setProperty ("at", -1);
    object->setProperty ("role", state.role.isEmpty() ? juce::var() : juce::var (state.role));

    auto* style = new juce::DynamicObject();

    if (state.styleTokens.size() == 12)
    {
        juce::Array<juce::var> tokens;

        for (const auto token : state.styleTokens)
            tokens.add (token);

        style->setProperty ("tokens", juce::var (tokens));
    }
    else
    {
        style->setProperty ("text", state.styleText);
    }

    object->setProperty ("style", juce::var (style));
    object->setProperty ("styleLevels", state.styleLevels);
    object->setProperty ("cfgStyle", state.styleAmount);
    object->setProperty ("cfgAudio", state.follow);
    object->setProperty ("cfgRole", state.roleStrength);
    object->setProperty ("temperature", state.variation);
    object->setProperty ("topK", state.range);
    object->setProperty ("tacet", state.tacet);
    object->setProperty ("tighterStyle", state.tighterStyle);
    object->setProperty ("mirror", state.mirror);
    object->setProperty ("mirrorMode", state.mirrorMode);
    object->setProperty ("mirrorObeysRole", state.mirrorObeysRole);
    object->setProperty ("coarseStyle", state.coarseStyle);
    object->setProperty ("fineStyle", state.fineStyle);
    object->setProperty ("styleLink", state.styleLink);
    object->setProperty ("cutoff", state.cutoff);
    object->setProperty ("memory", state.memory);

    juce::Array<juce::var> nudges;

    for (const auto value : state.nudge)
        nudges.add (value);

    object->setProperty ("styleNudge", juce::var (nudges));
    object->setProperty ("listenFirstFrames", state.listenFirstFrames);

    if (state.seed != 0)
        object->setProperty ("seed", state.seed);

    if (state.wanderSeconds > 0.0f)
        object->setProperty ("wander", state.wanderSeconds);

    return juce::var (object);
}

bool KomitesController::keepLast (te::AudioTrack& track, juce::String& error,
                                  juce::String* folderIdOut, int* takeIndexOut)
{
    error.clear();

    std::unique_ptr<Impl::Pass> pass;
    const auto trackId = track.itemID.toString();

    if (auto current = impl->passes.find (trackId); current != impl->passes.end())
    {
        pass = std::move (current->second);
        impl->passes.erase (current);
    }
    else if (auto kept = impl->keptPasses.find (trackId); kept != impl->keptPasses.end())
    {
        pass = std::move (kept->second);
        impl->keptPasses.erase (kept);
    }

    if (pass == nullptr || pass->runs.empty() || ! impl->passHasFile (*pass))
    {
        error = "nothing_played";
        return false;
    }

    impl->closeWriter (*pass);

    const auto rate = pass->rate;
    std::int64_t start = pass->runs.front().timelineSample;
    std::int64_t end = start;

    for (const auto& run : pass->runs)
    {
        start = juce::jmin (start, run.timelineSample);
        end = juce::jmax (end, run.timelineSample + run.numSamples);
    }

    if (end <= start)
    {
        impl->deletePassFile (*pass);
        error = "nothing_played";
        return false;
    }

    // A pass that cycled holds every lap over the same timeline range: keep its newest lap
    // that covers at least a second, over the cycle range (as a cycle take would be).
    std::function<bool (const Impl::Run&)> include = [] (const Impl::Run&) { return true; };
    std::uint32_t keptLap = pass->runs.front().lap;
    auto loop = impl->service.getHub() != nullptr ? impl->service.getHub()->getLoop()
                                                  : KomitesListenHub::LoopRange {};
    const bool cycled = std::any_of (pass->runs.begin(), pass->runs.end(),
                                     [] (const Impl::Run& run) { return run.lap > 0; });

    if (cycled && loop.looping && loop.end > loop.start)
    {
        std::map<std::uint32_t, std::int64_t> covered;

        for (const auto& run : pass->runs)
        {
            const auto from = juce::jmax (run.timelineSample, loop.start);
            const auto to = juce::jmin (run.timelineSample + run.numSamples, loop.end);

            if (to > from)
                covered[run.lap] += to - from;
        }

        // The newest complete lap (90 % of the cycle) if there is one, else the newest lap
        // with at least a second of playing.
        const auto complete = (std::int64_t) ((double) (loop.end - loop.start) * 0.9);
        const auto minimum = (std::int64_t) std::llround (rate);
        bool found = false;

        for (const auto threshold : { complete, minimum })
        {
            for (auto it = covered.rbegin(); it != covered.rend() && ! found; ++it)
            {
                if (it->second >= threshold)
                {
                    keptLap = it->first;
                    found = true;
                }
            }

            if (found)
                break;
        }

        if (! found)
        {
            impl->deletePassFile (*pass);
            error = "nothing_played";
            return false;
        }

        start = loop.start;
        end = loop.end;
        include = [keptLap] (const Impl::Run& run) { return run.lap == keptLap; };
    }
    else
    {
        const auto twoMinutes = (std::int64_t) std::llround (120.0 * rate);
        start = juce::jmax (start, end - twoMinutes);
    }

    undo::beginTransaction (*impl->edit, "Keep Last Pass");

    juce::String folderId;
    int indexInFolder = 0;
    const bool written = impl->makeTake (*pass, track, start, end - start, include,
                                         (int) keptLap, folderId, indexInFolder);

    undo::sealOpenTransaction (*impl->edit);
    impl->deletePassFile (*pass);

    if (! written)
    {
        error = "could_not_write";
        return false;
    }

    if (folderIdOut != nullptr)
        *folderIdOut = folderId;

    if (takeIndexOut != nullptr)
        if (const auto folder = impl->project->getTakeFolder (track, folderId))
            *takeIndexOut = (int) folder->takes.size() - 1;

    return true;
}

bool KomitesController::hasPassToKeep (const te::AudioTrack& track) const
{
    const auto trackId = track.itemID.toString();

    auto check = [this, &trackId] (const std::map<juce::String, std::unique_ptr<Impl::Pass>>& list)
    {
        auto found = list.find (trackId);
        return found != list.end() && found->second != nullptr
               && ! found->second->runs.empty() && impl->passHasFile (*found->second);
    };

    return check (impl->passes) || check (impl->keptPasses);
}

double KomitesController::getPassSeconds (const te::AudioTrack& track) const
{
    if (! hasPassToKeep (track))
        return 0.0;

    const auto trackId = track.itemID.toString();
    const auto current = impl->passes.find (trackId);
    const auto& pass = current != impl->passes.end() ? *current->second : *impl->keptPasses.at (trackId);

    return pass.peak > 1.0e-3f && pass.rate > 0.0 ? (double) pass.totalSamples / pass.rate : 0.0;
}

double KomitesController::getPassEndedAt (const te::AudioTrack& track) const
{
    if (! hasPassToKeep (track))
        return 0.0;

    const auto trackId = track.itemID.toString();
    const auto current = impl->passes.find (trackId);
    return (current != impl->passes.end() ? *current->second : *impl->keptPasses.at (trackId)).lastHeardAt;
}

AudioToMidiMode KomitesController::modeForRole (const juce::String& role)
{
    const auto name = role.trim().toLowerCase();

    if (name.isEmpty())
        return AudioToMidiMode::melodyMonophonic;

    if (name.contains ("percussion") || name.contains ("drums"))
        return AudioToMidiMode::drumsPercussion;

    if (name == "bass")
        return AudioToMidiMode::bassMonophonic;

    if (name.contains ("keys") || name.contains ("guitar") || name.contains ("strings")
        || name.contains ("pads") || name.contains ("brass") || name.contains ("chord")
        || name.contains ("harmony") || name == "other")
        return AudioToMidiMode::polyphonic;

    if (name.contains ("melody") || name.contains ("lead") || name.contains ("vocal")
        || name.contains ("voice") || name.contains ("hum"))
        return AudioToMidiMode::melodyMonophonic;

    // Mixed pitched roles (bass+other) and anything unnamed: polyphonic catches the most.
    return AudioToMidiMode::polyphonic;
}

bool KomitesController::takeToMidi (te::AudioTrack& player, te::WaveAudioClip* clip,
                                    juce::String& error, juce::String* midiTrackIdOut)
{
    error.clear();

    if (impl->edit == nullptr || impl->project == nullptr)
    {
        error = "not_ready";
        return false;
    }

    const auto state = getState (player);

    if (! isPlayerTrack (player) || ! state.has_value())
    {
        error = "not_a_player";
        return false;
    }

    auto& edit = *impl->edit;
    const juce::Identifier compClipProp ("kantusTakeCompClip");

    auto clipForFile = [&player] (const juce::File& file) -> te::WaveAudioClip*
    {
        for (auto* candidate : player.getClips())
            if (auto* wave = dynamic_cast<te::WaveAudioClip*> (candidate))
                if (wave->getOriginalFile() == file)
                    return wave;

        return nullptr;
    };

    te::WaveAudioClip* takeClip = clip;

    if (takeClip == nullptr)
    {
        // The comp's playable clip at the playhead is the active take there.
        const auto playhead = edit.getTransport().getPosition();

        for (auto* candidate : player.getClips())
        {
            if (candidate == nullptr
                || ! static_cast<bool> (candidate->state.getProperty (compClipProp, false)))
                continue;

            auto* wave = dynamic_cast<te::WaveAudioClip*> (candidate);

            if (wave == nullptr)
                continue;

            const auto position = wave->getPosition();

            if (position.getStart() <= playhead && playhead < position.getEnd())
            {
                takeClip = wave;
                break;
            }
        }

        // Else the player's newest take.
        if (takeClip == nullptr)
        {
            const auto folders = impl->project->getTakeFolders (player);

            if (! folders.empty() && ! folders.back().takes.empty())
                takeClip = clipForFile (folders.back().takes.back().audioFile);
        }
    }

    if (takeClip == nullptr)
    {
        error = "no_takes";
        return false;
    }

    juce::AudioBuffer<float> buffer;
    double sampleRate = 0.0;
    juce::String extractError;

    if (! AudioToMidiWorkflow::extractClipAudio (edit, *takeClip, buffer, sampleRate, extractError))
    {
        error = extractError.isNotEmpty() ? extractError : "could_not_read";
        return false;
    }

    const auto mode = modeForRole (state->role);
    const bool monophonic = AudioToMidiEngine::isMonophonicMode (mode);

    AudioToMidiOptions options;
    options.mode = mode;
    options.quantizeStrength = 0.0;
    options.snapToBeatGrid = false;
    options.extractPitchBends = monophonic;
    options.inferChords = false;

    auto result = AudioToMidiEngine::transcribeBuffer (buffer, sampleRate, options);

    if (! result.ok)
    {
        error = result.error.isNotEmpty() ? result.error : "transcribe_failed";
        return false;
    }

    undo::beginTransaction (edit, "Take into Notes");

    AudioToMidiApplyReceipt receipt;
    juce::String applyError;

    {
        undo::BatchScope scope;

        auto inserted = edit.insertNewAudioTrack (te::TrackInsertPoint (player, false), nullptr, true);

        if (inserted == nullptr)
        {
            error = "could_not_create_track";
            return false;
        }

        inserted->setName (player.getName() + " MIDI");
        AudioToMidiWorkflow::giveTranscriptionSound (impl->session, *inserted, mode, false);

        AudioToMidiApplyOptions apply;
        apply.writeMidi = true;
        apply.writePitchBends = monophonic;
        apply.quantizeStrength = 0.0;
        apply.applyTempo = false;
        apply.applyChords = false;
        apply.targetTrackId = inserted->itemID.toString();
        apply.asyncInstrumentLoad = false;
        apply.undoLabel = "Take into Notes";

        receipt = AudioToMidiWorkflow::applyToEdit (impl->session, takeClip, result, apply);

        if (! receipt.ok)
            applyError = receipt.error.isNotEmpty() ? receipt.error : "transcribe_failed";
    }

    if (! receipt.ok)
    {
        // Take the new track back out so a failed call leaves nothing behind.
        undo::sealOpenTransaction (edit);
        edit.getUndoManager().undo();
        error = applyError;
        return false;
    }

    if (midiTrackIdOut != nullptr)
        *midiTrackIdOut = receipt.midiTrackId;

    return true;
}

void KomitesController::takeOffLiveForFreeze (te::AudioTrack& player)
{
    impl->service.setWantsLive (player.itemID.toString(), false);

    if (impl->project == nullptr)
        return;

    if (impl->project->isTrackMonitoring (player))
        impl->project->setTrackMonitoring (player, false);

    if (impl->project->isTrackArmed (player))
        impl->project->setTrackArmed (player, false);
}

KomitesController::JamOverview KomitesController::getJamOverview (const te::AudioTrack& player,
                                                                  int bins) const
{
    auto band = getJamBand ({ const_cast<te::AudioTrack*> (&player) }, bins);

    JamOverview overview;
    overview.input = std::move (band.input);
    overview.output = std::move (band.players.front());
    overview.seconds = band.seconds;
    return overview;
}

juce::Array<te::AudioTrack*> KomitesController::getJamInputTracks() const
{
    juce::Array<te::AudioTrack*> tracks;

    if (impl->edit == nullptr || impl->project == nullptr)
        return tracks;

    const bool monitorsOnTheSoundCard = impl->service.getSettings().hardwareMonitoring;

    for (auto* track : te::getAudioTracks (*impl->edit))
        if (track != nullptr && ! isPlayerTrack (*track)
            && (impl->project->isTrackMonitoring (*track)
                || (monitorsOnTheSoundCard && impl->project->isTrackArmed (*track))))
            tracks.add (track);

    return tracks;
}

juce::Array<te::AudioTrack*> KomitesController::getJamPlayers() const
{
    juce::Array<te::AudioTrack*> players;

    for (auto* track : impl->playerTracks())
        if (track != nullptr
            && impl->service.getLiveState (track->itemID.toString()) != KomitesEngineService::PlayerLiveState::off)
            players.add (track);

    return players;
}

KomitesController::JamBand KomitesController::getJamBand (const juce::Array<te::AudioTrack*>& players,
                                                          int bins) const
{
    bins = std::max (1, bins);

    JamBand band;
    band.input.assign ((std::size_t) bins, 0.0f);
    band.players.assign ((std::size_t) players.size(), std::vector<float> ((std::size_t) bins, 0.0f));

    const auto jam = impl->jamSpanOf (players);

    if (jam.held <= 0)
        return band;

    const auto span = (std::int64_t) std::llround (120.0 * jam.rate);
    const auto windowStart = jam.end - span;

    auto fill = [&] (const Impl::JamSeries* series, std::vector<float>& lane)
    {
        if (series == nullptr)
            return;

        for (int b = 0; b < bins; ++b)
            lane[(std::size_t) b] = series->peakOver (windowStart + span * b / bins,
                                                      std::min (windowStart + span * (b + 1) / bins, jam.end));
    };

    fill (jam.input, band.input);

    for (int i = 0; i < players.size(); ++i)
        fill (jam.outputs[(std::size_t) i], band.players[(std::size_t) i]);

    band.seconds = (double) jam.held / jam.rate;
    return band;
}

void KomitesController::injectJamHistoryForTesting (const te::AudioTrack& player,
                                                    const juce::AudioBuffer<float>& input,
                                                    const juce::AudioBuffer<float>& output,
                                                    double sampleRate)
{
    auto& history = impl->jamHistories[player.itemID.toString()];
    history.clear();

    auto fill = [sampleRate] (Impl::JamSeries& series, const juce::AudioBuffer<float>& buffer)
    {
        if (buffer.getNumChannels() == 0 || buffer.getNumSamples() == 0)
            return;

        const auto* l = buffer.getReadPointer (0);
        const auto* r = buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0);
        series.reset (sampleRate, 0);
        series.append (0, l, r, buffer.getNumSamples(), sampleRate);
    };

    fill (history.input, input);
    fill (history.output, output);
}

bool KomitesController::keepJam (te::AudioTrack& player, double seconds, juce::String& error)
{
    return keepJam ({ &player }, seconds, error);
}

bool KomitesController::keepJam (const juce::Array<te::AudioTrack*>& players, double seconds,
                                 juce::String& error, KeptJam* kept)
{
    error.clear();

    if (impl->edit == nullptr || impl->project == nullptr)
    {
        error = "not_ready";
        return false;
    }

    // Take what the cores wrote since the last pump, so the newest blocks are in the history.
    impl->pump();

    const auto jam = impl->jamSpanOf (players);

    if (jam.held <= 0)
    {
        error = "nothing_played";
        return false;
    }

    const auto required = (std::int64_t) std::llround (seconds * jam.rate);

    if (required <= 0)
    {
        error = "bad_value";
        return false;
    }

    if (jam.held < required)
    {
        error = "too_short";
        return false;
    }

    // Everything is cut at the same stream position, so it lines up sample for sample.
    const auto from = jam.end - required;

    auto& edit = *impl->edit;
    auto files = std::make_shared<JamFiles>();
    files->seconds = (double) required / jam.rate;
    files->startBeat = edit.tempoSequence.toBeats (edit.getTransport().getPosition()).inBeats();
    files->firstPlayer = players.getFirst()->itemID;
    bool ok = true;

    // All files go to the project's recording folder (the same folder takes use).
    auto write = [&] (const Impl::JamSeries& series, te::AudioTrack& track, const juce::String& name)
    {
        const auto file = edit.engine.getEngineBehaviour().getFileForNewAudioRecording (track, ".wav")
                              .getSiblingFile (juce::File::createLegalFileName (name) + ".wav")
                              .getNonexistentSibling (false);

        auto writer = createFloatWriter (file, jam.rate);
        ok = ok && writer != nullptr;
        juce::AudioBuffer<float> chunk (2, 2048);

        for (auto at = from; ok && at < jam.end; at += chunk.getNumSamples())
        {
            const auto n = (int) std::min<std::int64_t> (chunk.getNumSamples(), jam.end - at);
            series.copyTo (chunk, at, n);
            ok = writer->writeFromAudioSampleBuffer (chunk, 0, n);
        }

        if (writer != nullptr)
            writer->flush();

        return file;
    };

    const auto isAudible = [&] (const Impl::JamSeries* series)
    {
        return series != nullptr && series->peakOver (from, jam.end) > 0.001f;
    };

    if (isAudible (jam.input))
    {
        const auto at = edit.getTransport().getPosition();
        auto* own = impl->ownTrackForJam (getJamInputTracks(), { at, at + te::TimeDuration::fromSeconds (files->seconds) });

        if (own != nullptr)
            files->ownTrack = own->itemID;

        files->input = write (*jam.input, own != nullptr ? *own : *players.getFirst(), "Jam input");
    }

    for (int i = 0; i < players.size(); ++i)
        if (const auto* output = jam.outputs[(std::size_t) i]; isAudible (output))
            files->outputs.push_back ({ players[i]->itemID,
                                        write (*output, *players[i], "Jam " + players[i]->getName()) });

    KeptJam result;
    result.files = files;

    if (! ok || ! placeJam (*files, nullptr, result))
    {
        files->input.deleteFile();

        for (const auto& [id, file] : files->outputs)
            file.deleteFile();

        error = "could_not_write";
        return false;
    }

    if (result.input == nullptr && result.takes == 0)
    {
        error = "nothing_played";
        return false;
    }

    if (kept != nullptr)
        *kept = result;

    // Keep the history: a keep copies the span, it does not consume it, so the same span can
    // be kept again.
    return true;
}

bool KomitesController::placeJam (JamFiles& files, const HeardTempo* tempo, KeptJam& result)
{
    auto& edit = *impl->edit;
    undo::beginTransaction (edit, "Keep Jam");
    bool ok = true;

    {
        const undo::BatchScope oneStep;
        auto start = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (files.startBeat));

        if (tempo != nullptr)
        {
            // The jam's first bar goes on a bar line, and nothing before it is lost.
            const auto tracks = te::getAudioTracks (edit);
            const bool startsSong = std::all_of (tracks.begin(), tracks.end(), [] (auto* track) { return track->getClips().isEmpty(); });
            const double before = tempo->firstBarSeconds < 0.03 ? 0.0 : tempo->firstBarSeconds;
            const auto bar = giveSongTempo (edit, *tempo, files.startBeat, before, startsSong);
            ok = bar.has_value();
            start = te::TimePosition::fromSeconds (bar.value_or (before) - before);
        }

        const te::TimeRange range { start, start + te::TimeDuration::fromSeconds (files.seconds) };
        const auto startBeat = edit.tempoSequence.toBeats (range.getStart()).inBeats();
        const auto lengthBeats = juce::jmax (edit.tempoSequence.toBeats (range.getEnd()).inBeats() - startBeat, 1.0e-6);

        if (ok && files.input != juce::File())
        {
            auto* track = dynamic_cast<te::AudioTrack*> (te::findTrackForID (edit, files.ownTrack));
            juce::String name = "Jam";

            if (track == nullptr)
            {
                name = "Jam input";

                if (auto* first = te::findTrackForID (edit, files.firstPlayer))
                {
                    if (auto inserted = edit.insertNewAudioTrack (te::TrackInsertPoint (*first, true), nullptr, true))
                    {
                        inserted->setName (name);
                        inserted->state.setProperty (juce::Identifier ("kantusTrackKind"), "audio", &edit.getUndoManager());
                        track = inserted.get();
                    }
                }
            }

            if (track != nullptr)
                result.input = track->insertWaveClip (name, files.input, te::ClipPosition { range, {} }, false).get();

            ok = result.input != nullptr;
        }

        for (const auto& [playerId, file] : files.outputs)
        {
            auto* player = dynamic_cast<te::AudioTrack*> (te::findTrackForID (edit, playerId));

            if (! ok || player == nullptr)
                continue;

            ProjectController::TakeInfo info;
            info.name = "Jam";
            info.audioFile = file;
            info.startBeat = startBeat;
            info.lengthBeats = lengthBeats;

            auto* metadata = new juce::DynamicObject();
            metadata->setProperty ("jam", true);
            metadata->setProperty ("seconds", files.seconds);
            info.metadataJson = juce::JSON::toString (juce::var (metadata), true);

            ok = impl->project->addTakeInPlace (*player, info, ProjectController::TakeFolderKind::audio).isNotEmpty();
            result.takes += ok ? 1 : 0;
        }
    }

    undo::sealOpenTransaction (edit);

    // Undo whatever part of the jam went in, so nothing points at files that go.
    if (! ok)
        edit.getUndoManager().undo();

    return ok;
}

bool KomitesController::isJamUntouched (const JamFiles& files) const
{
    if (impl->edit == nullptr || impl->edit->getUndoManager().getUndoDescription() != "Keep Jam")
        return false;

    // Another jam kept since has the same name, so look for this one's sound.
    for (auto* track : te::getAudioTracks (*impl->edit))
    {
        for (auto* clip : track->getClips())
            if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clip); wave != nullptr && files.input != juce::File()
                                                                       && wave->getOriginalFile() == files.input)
                return true;

        if (files.input == juce::File())
            for (const auto& folder : impl->project->getTakeFolders (*track))
                for (const auto& take : folder.takes)
                    if (! files.outputs.empty() && take.audioFile == files.outputs.front().second)
                        return true;
    }

    return false;
}

void KomitesController::giveSongTempoOf (const KeptJam& kept, std::function<void (double, int)> done)
{
    impl->jamListening->store (false);
    impl->jamListening = std::make_shared<std::atomic<bool>> (true);

    if (kept.files == nullptr || impl->edit == nullptr)
    {
        done (0.0, 0);
        return;
    }

    const int beatsPerBar = TempoMapController (*impl->edit).getSignatureAtBeat (0.0).numerator;

    impl->jamListener.addJob ([this, files = kept.files, listening = impl->jamListening, weak = impl->aliveWeak, beatsPerBar, done]
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        juce::AudioBuffer<float> mix;
        double rate = 48000.0;

        const auto add = [&] (const juce::File& file)
        {
            const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

            if (reader == nullptr)
                return;

            juce::AudioBuffer<float> part (2, (int) reader->lengthInSamples);
            reader->read (&part, 0, part.getNumSamples(), 0, true, true);
            rate = reader->sampleRate;

            if (mix.getNumSamples() == 0)
                mix.makeCopyOf (part);
            else
                for (int ch = 0; ch < 2; ++ch)
                    mix.addFrom (ch, 0, part, ch, 0, juce::jmin (part.getNumSamples(), mix.getNumSamples()));
        };

        if (files->input != juce::File())
            add (files->input);

        for (const auto& [id, file] : files->outputs)
            add (file);

        const bool several = files->outputs.size() + (files->input != juce::File() ? 1u : 0u) > 1;
        const auto tempo = findHeardTempo (mix, rate, beatsPerBar, several, [listening] { return ! listening->load(); });

        juce::MessageManager::callAsync ([this, files, listening, weak, tempo, done]
        {
            if (auto aliveFlag = weak.lock(); aliveFlag != nullptr && *aliveFlag)
                finishJamTempo (files, listening, tempo.has_value() ? std::make_shared<HeardTempo> (*tempo) : nullptr, done);
        });
    });
}

void KomitesController::finishJamTempo (std::shared_ptr<JamFiles> files, std::shared_ptr<std::atomic<bool>> listening,
                                        std::shared_ptr<HeardTempo> tempo, std::function<void (double, int)> done)
{
    if (! listening->load())
        return; // a newer jam was kept

    if (tempo == nullptr || ! isJamUntouched (*files))
    {
        listening->store (false);
        done (0.0, 0);
        return;
    }

    // Moving the jam while it plays would be heard as a jump, so it waits for the end.
    if (impl->transportPlaying())
    {
        juce::Timer::callAfterDelay (300, [this, files, listening, weak = impl->aliveWeak, tempo, done]
        {
            if (auto aliveFlag = weak.lock(); aliveFlag != nullptr && *aliveFlag)
                finishJamTempo (files, listening, tempo, done);
        });
        return;
    }

    listening->store (false);
    impl->edit->getUndoManager().undo();
    KeptJam result;

    if (placeJam (*files, tempo.get(), result))
    {
        done (tempo->bpm, tempo->beatsPerBar);
        return;
    }

    result = {};
    placeJam (*files, nullptr, result);
    done (0.0, 0);
}

bool KomitesController::isListeningForJamTempo() const { return impl->jamListening->load(); }

void KomitesController::pumpCapture() { impl->pump(); }

void KomitesController::endGesture()
{
    if (impl->edit != nullptr)
        undo::sealOpenTransaction (*impl->edit);
}

std::optional<KomitesController::CapturingPass>
KomitesController::getCapturingPass (const te::AudioTrack& track) const
{
    const auto trackId = track.itemID.toString();
    auto found = impl->passes.find (trackId);

    if (found == impl->passes.end() || found->second->runs.empty() || impl->project == nullptr)
        return std::nullopt;

    const auto& pass = *found->second;
    const bool recording = impl->transportPlaying() && impl->transportRecording()
                           && impl->project->isTrackArmed (track);

    if (! recording || pass.rate <= 0.0)
        return std::nullopt;

    const auto newestLap = pass.runs.back().lap;
    std::int64_t start = std::numeric_limits<std::int64_t>::max();
    std::int64_t end = std::numeric_limits<std::int64_t>::min();

    for (const auto& run : pass.runs)
    {
        if (run.lap != newestLap)
            continue;

        start = juce::jmin (start, run.timelineSample);
        end = juce::jmax (end, run.timelineSample + run.numSamples);
    }

    if (end <= start)
        return std::nullopt;

    CapturingPass result;
    result.startSeconds = (double) start / pass.rate;
    result.endSeconds = (double) end / pass.rate;

    const auto startBeat = impl->beatAt (start, pass.rate);
    const auto endBeat = impl->beatAt (end, pass.rate);
    const auto folderId = impl->project->findOverlappingTakeFolderId (
        track, startBeat, endBeat, ProjectController::TakeFolderKind::audio);

    if (folderId.isNotEmpty())
        if (auto folder = impl->project->getTakeFolder (track, folderId))
            result.takeNumber = (int) folder->takes.size() + 1;

    return result;
}

void KomitesController::setTransportForTesting (bool playing, bool recording)
{
    impl->hasTransportOverride = true;
    impl->overridePlaying = playing;
    impl->overrideRecording = recording;
}

void KomitesController::forgetTestOverridesForTesting() { impl->hasTransportOverride = false; }

void KomitesController::setPassSegmentSecondsForTesting (double seconds)
{
    impl->segmentSecondsForTesting = seconds > 0.0 ? seconds : 0.0;
}

juce::StringArray KomitesController::getTemporaryFilePathsForTesting() const
{
    juce::StringArray paths;

    auto addPass = [&paths] (const Impl::Pass& pass)
    {
        for (const auto& segment : pass.segments)
            if (segment.file != juce::File{})
                paths.add (segment.file.getFullPathName());
    };

    for (const auto& entry : impl->passes)
        addPass (*entry.second);

    for (const auto& entry : impl->keptPasses)
        addPass (*entry.second);

    return paths;
}

//==============================================================================
bool KomitesController::changeSectionStyle (PlayerState& state, int markerId, bool clear,
                                            const std::optional<juce::String>& style,
                                            std::optional<bool> tacet,
                                            std::optional<int> energy)
{
    int foundIndex = -1;

    for (int i = 0; i < state.sections.size(); ++i)
    {
        if (state.sections[i].markerId == markerId)
        {
            foundIndex = i;
            break;
        }
    }

    bool changed = false;

    if (clear)
    {
        if (foundIndex >= 0)
        {
            state.sections.remove (foundIndex);
            changed = true;
        }
    }
    else
    {
        if (foundIndex < 0)
        {
            SectionStyle section;
            section.markerId = markerId;
            state.sections.add (section);
            foundIndex = state.sections.size() - 1;
            changed = true;
        }

        if (style.has_value())
        {
            auto& section = state.sections.getReference (foundIndex);
            const auto value = *style;

            if (section.styleText != value)
            {
                section.styleText = value;
                section.styleTokens.clear();
                changed = true;
            }
        }

        if (tacet.has_value())
        {
            auto& section = state.sections.getReference (foundIndex);
            const bool value = *tacet;

            if (section.tacet != value)
            {
                section.tacet = value;
                changed = true;
            }
        }

        if (energy.has_value())
        {
            auto& section = state.sections.getReference (foundIndex);
            const int value = *energy;

            if (section.energy != value)
            {
                section.energy = value;
                changed = true;
            }
        }
    }

    return changed;
}

//==============================================================================
juce::var KomitesController::applyCommand (const juce::String& commandId, const juce::var& args)
{
    auto* object = args.getDynamicObject();

    auto get = [object] (const char* name) -> juce::var
    {
        return object != nullptr ? object->getProperty (name) : juce::var();
    };

    auto has = [object] (const char* name)
    {
        return object != nullptr && object->hasProperty (name);
    };

    auto resolveSection = [] (const te::Edit& edit, const juce::String& key,
                              int& markerId, juce::String& name)
    {
        const auto trimmed = key.trim();

        if (trimmed.isEmpty())
            return false;

        const auto markers = MarkerController::getSectionMarkers (edit);

        if (trimmed.containsOnly ("0123456789"))
        {
            const auto index = trimmed.getIntValue();

            if (index < 1 || index > (int) markers.size())
                return false;

            const auto& marker = markers[(std::size_t) (index - 1)];
            markerId = marker.markerId;
            name = marker.name;
            return true;
        }

        for (const auto& marker : markers)
        {
            if (marker.name.equalsIgnoreCase (trimmed))
            {
                markerId = marker.markerId;
                name = marker.name;
                return true;
            }
        }

        return false;
    };

    auto upsertSection = [] (PlayerState& state, const SectionStyle& value)
    {
        for (auto& section : state.sections)
        {
            if (section.markerId == value.markerId)
            {
                section = value;
                return;
            }
        }

        state.sections.add (value);
    };

    if (commandId == "live.create")
    {
        if (impl->edit == nullptr)
            return errorObject ("not_ready", "No edit is open.");

        const auto presetId = get ("preset").toString().trim();
        const auto role = get ("role").toString().trim();
        const auto style = get ("style").toString();
        const auto name = get ("name").toString();

        if (! isValidRole (role))
            return errorObject ("bad_value", "Unknown role '" + role + "'.");

        if (has ("sections") && get ("sections").getArray() == nullptr)
            return errorObject ("bad_value", "sections must be an array.");

        std::vector<SectionStyle> sectionStyles;

        if (has ("sections"))
        {
            for (const auto& element : *get ("sections").getArray())
            {
                auto* entry = element.getDynamicObject();

                if (entry == nullptr)
                    return errorObject ("bad_value", "Every sections entry must be an object.");

                const auto key = entry->getProperty ("section");

                if (! key.isString() && ! key.isInt())
                    return errorObject ("bad_value", "Every sections entry needs a section name or number.");

                SectionStyle sectionStyle;
                juce::String sectionName;

                if (! resolveSection (*impl->edit, key.toString(), sectionStyle.markerId, sectionName))
                    return errorObject ("no_such_section",
                                        "No section matches '" + key.toString() + "'.");

                if (entry->hasProperty ("style"))
                {
                    const auto value = entry->getProperty ("style");

                    if (! value.isString())
                        return errorObject ("bad_value", "A section style must be a string.");

                    sectionStyle.styleText = value.toString();
                }

                if (entry->hasProperty ("tacet"))
                {
                    const auto value = entry->getProperty ("tacet");

                    if (! value.isBool())
                        return errorObject ("bad_value", "A section tacet must be true or false.");

                    sectionStyle.tacet = (bool) value;
                }

                const auto duplicate = std::find_if (sectionStyles.begin(), sectionStyles.end(),
                                                     [&sectionStyle] (const SectionStyle& candidate)
                                                     {
                                                         return candidate.markerId
                                                                == sectionStyle.markerId;
                                                     });

                if (duplicate != sectionStyles.end())
                    *duplicate = sectionStyle;
                else
                    sectionStyles.push_back (sectionStyle);
            }
        }

        juce::String resolvedPreset = presetId;
        bool styleSet = ! style.isEmpty();

        if (resolvedPreset.isEmpty())
        {
            if (role.isEmpty())
                return errorObject ("bad_value", "preset or role is required.");

            const auto* preset = KomitesPresets::firstForRole (role);

            if (preset == nullptr)
            {
                // A combined role (bass+drums, ...) takes its preset from the first part; the
                // state keeps the full combined role below.
                const auto firstPart = role.upToFirstOccurrenceOf ("+", false, false);
                preset = KomitesPresets::firstForRole (firstPart);
            }

            if (preset == nullptr)
                return errorObject ("bad_value", "No preset for role '" + role + "'.");

            resolvedPreset = preset->id;
        }

        auto* track = createPlayer (resolvedPreset, name, [&] (PlayerState& state)
        {
            if (role.isNotEmpty())
                state.role = role;

            if (styleSet)
                state.useWords (style);

            for (const auto& sectionStyle : sectionStyles)
                upsertSection (state, sectionStyle);
        });

        if (track == nullptr)
            return errorObject ("bad_value", "Unknown preset '" + resolvedPreset + "'.");

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("trackId", track->itemID.toString());
        return result;
    }

    if (commandId == "live.set")
    {
        if (impl->edit == nullptr)
            return errorObject ("not_ready", "No edit is open.");

        const auto trackId = get ("trackId").toString().trim();

        if (trackId.isEmpty())
            return errorObject ("bad_value", "trackId is required.");

        auto* track = impl->findTrack (trackId);

        if (track == nullptr)
            return errorObject ("unknown_track", "No track matches trackId '" + trackId + "'.");

        auto state = getState (*track);

        if (! state.has_value())
            return errorObject ("unknown_track", "The track is not a Magenta player.");

        bool bad = false;
        juce::String newName;

        // The sound first: the other values change what it brings.
        if (has ("preset"))
        {
            const auto wanted = get ("preset").toString().trim();
            const auto* preset = KomitesPresets::byIdOrName (wanted);

            if (preset == nullptr)
                return errorObject ("bad_value", "Unknown preset '" + wanted + "'.");

            if (isNamedAfterItsSound (*track, *state))
                newName = preset->label;

            state->useSound (*preset);
        }

        auto readFloat = [&] (const char* name, float& target, float minimum, float maximum)
        {
            if (! has (name))
                return;

            const auto value = get (name);

            if (! varIsNumber (value))
            {
                bad = true;
                return;
            }

            target = juce::jlimit (minimum, maximum, (float) (double) value);
        };

        auto readInt = [&] (const char* name, int& target, int minimum, int maximum)
        {
            if (! has (name))
                return;

            const auto value = get (name);

            if (! varIsNumber (value))
            {
                bad = true;
                return;
            }

            target = juce::jlimit (minimum, maximum, (int) value);
        };

        auto readBool = [&] (const char* name, bool& target)
        {
            if (! has (name))
                return;

            const auto value = get (name);

            if (! value.isBool())
            {
                bad = true;
                return;
            }

            target = (bool) value;
        };

        readFloat ("follow", state->follow, 0.0f, 3.0f);
        readFloat ("styleAmount", state->styleAmount, 0.0f, 4.0f);
        readFloat ("variation", state->variation, 0.6f, 1.4f);
        readFloat ("roleStrength", state->roleStrength, 0.0f, 6.0f);
        readInt ("range", state->range, 5, 100);
        readInt ("styleLevels", state->styleLevels, 1, 12);
        readInt ("seed", state->seed, -2147483647 - 1, 2147483647);
        readBool ("tacet", state->tacet);
        readBool ("tighterStyle", state->tighterStyle);
        readFloat ("mirror", state->mirror, -1.0f, 1.0f);
        readBool ("mirrorObeysRole", state->mirrorObeysRole);
        readFloat ("coarseStyle", state->coarseStyle, -1.0f, 1.0f);
        readFloat ("fineStyle", state->fineStyle, -1.0f, 1.0f);
        readBool ("styleLink", state->styleLink);
        readInt ("cutoff", state->cutoff, 0, 12);
        readFloat ("memory", state->memory, 0.5f, 1.0f);
        readFloat ("wander", state->wanderSeconds, 0.0f, 1.0e9f);
        readInt ("listenFirstFrames", state->listenFirstFrames, 0, 2147483647);
        readBool ("followChords", state->followChords);
        readFloat ("interact", state->interact, 0.0f, 1.0f);

        if (has ("role"))
        {
            const auto value = get ("role");

            if (value.isVoid() || value.isUndefined() || (value.isString() && value.toString().isEmpty()))
            {
                state->role = {};
            }
            else if (! value.isString() || ! isValidRole (value.toString()))
            {
                bad = true;
            }
            else
            {
                state->role = value.toString();
            }
        }

        if (has ("mirrorMode"))
        {
            const auto value = get ("mirrorMode");

            if (! value.isString()
                || (value.toString() != "guided" && value.toString() != "classic"))
                bad = true;
            else
                state->mirrorMode = value.toString();
        }

        if (has ("style"))
        {
            const auto value = get ("style");

            if (! value.isString())
                bad = true;
            else
                state->styleText = value.toString();
        }

        if (has ("nudge"))
        {
            const auto value = get ("nudge");
            auto* array = value.getArray();

            if (array == nullptr || array->size() < 3)
            {
                bad = true;
            }
            else
            {
                for (int i = 0; i < 3; ++i)
                {
                    const auto element = array->getUnchecked (i);

                    if (! varIsNumber (element))
                        bad = true;
                    else
                        state->nudge[i] = juce::jlimit (0, 1023, (int) element);
                }
            }
        }

        if (has ("listensTo"))
        {
            const auto value = get ("listensTo");

            if (auto* array = value.getArray())
            {
                juce::StringArray listened;

                for (const auto& element : *array)
                    if (element.isString())
                        listened.addIfNotAlreadyThere (element.toString());

                state->listensTo = listened;
            }
            else if (! (value.isString() && value.toString().isEmpty()))
            {
                bad = true;
            }
            else
            {
                state->listensTo.clear();
            }
        }

        if (has ("lapStyles"))
        {
            const auto value = get ("lapStyles");

            if (auto* array = value.getArray())
            {
                if (array->size() > 4)
                {
                    bad = true;
                }
                else
                {
                    juce::Array<LapStyle> lapStyles;

                    for (const auto& element : *array)
                    {
                        if (! element.isString())
                        {
                            bad = true;
                            break;
                        }

                        LapStyle lapStyle;
                        lapStyle.styleText = element.toString();
                        lapStyles.add (lapStyle);
                    }

                    if (! bad)
                        state->lapStyles = lapStyles;
                }
            }
            else
            {
                bad = true;
            }
        }

        if (bad)
            return errorObject ("bad_value", "A live.set value is outside its range or wrong-typed.");

        if (has ("live") && ! get ("live").isBool())
            return errorObject ("bad_value", "live must be true or false.");

        if (has ("live") && (bool) get ("live") && FreezeController::isFrozen (*track))
            return errorObject ("frozen", "This player is frozen; unfreeze it to play live.");

        // The switch, the sound and the name that goes with it are one step to undo.
        undo::beginTransaction (*impl->edit, "Change Magenta Player");
        const undo::BatchScope batch;

        if (has ("live"))
        {
            if ((bool) get ("live"))
            {
                if (impl->project != nullptr)
                    impl->project->setTrackMonitoring (*track, true);

                impl->service.setWantsLive (trackId, true);
            }
            else
            {
                if (impl->project != nullptr)
                    impl->project->setTrackMonitoring (*track, false);

                impl->service.setWantsLive (trackId, false);
            }
        }

        setState (*track, *state);

        if (newName.isNotEmpty() && impl->project != nullptr)
            impl->project->renameTrack (*track, newName);

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("trackId", trackId);
        return result;
    }

    if (commandId == "live.sectionStyle")
    {
        if (impl->edit == nullptr)
            return errorObject ("not_ready", "No edit is open.");

        const auto trackId = get ("trackId").toString().trim();
        auto* track = impl->findTrack (trackId);
        auto state = track != nullptr ? getState (*track) : std::nullopt;

        if (! state.has_value())
            return errorObject ("not_a_player", "No Magenta player matches trackId '" + trackId + "'.");

        const auto sectionKey = get ("section");

        if (! sectionKey.isString() && ! sectionKey.isInt())
            return errorObject ("bad_value", "section is required: a marker's name or number.");

        int markerId = 0;
        juce::String sectionName;

        if (! resolveSection (*impl->edit, sectionKey.toString(), markerId, sectionName))
            return errorObject ("no_such_section",
                                "No section matches '" + sectionKey.toString() + "'.");

        const bool clear = has ("clear") && get ("clear").isBool() && (bool) get ("clear");

        if (has ("clear") && ! get ("clear").isBool())
            return errorObject ("bad_value", "clear must be true or false.");

        if (has ("style") && ! get ("style").isString())
            return errorObject ("bad_value", "style must be a string.");

        if (has ("tacet") && ! get ("tacet").isBool())
            return errorObject ("bad_value", "tacet must be true or false.");

        std::optional<juce::String> style;

        if (has ("style"))
            style = get ("style").toString();

        std::optional<bool> tacet;

        if (has ("tacet"))
            tacet = (bool) get ("tacet");

        std::optional<int> energy;

        if (has ("energy"))
        {
            const auto value = get ("energy");

            if (! value.isString())
                return errorObject ("bad_value", "energy must be auto, low, med or high.");

            const auto word = value.toString();

            if (word == "auto")
                energy = -1;
            else if (word == "low")
                energy = 0;
            else if (word == "med")
                energy = 1;
            else if (word == "high")
                energy = 2;
            else
                return errorObject ("bad_value", "energy must be auto, low, med or high.");
        }

        const bool changed = changeSectionStyle (*state, markerId, clear, style, tacet, energy);

        if (changed)
            setState (*track, *state, Undo::newStep, "Section Style");

        int appliedIndex = -1;

        for (int i = 0; i < state->sections.size(); ++i)
        {
            if (state->sections[i].markerId == markerId)
            {
                appliedIndex = i;
                break;
            }
        }

        const int storedEnergy = appliedIndex >= 0 ? state->sections[appliedIndex].energy : -1;
        const int effectiveEnergy = storedEnergy >= 0 ? storedEnergy
                                                      : autoEnergyForSectionName (sectionName);

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("trackId", trackId);
        result.getDynamicObject()->setProperty ("section", sectionName);
        result.getDynamicObject()->setProperty ("markerId", markerId);
        result.getDynamicObject()->setProperty ("style",
                                                appliedIndex >= 0
                                                    ? state->sections[appliedIndex].styleText
                                                    : juce::String());
        result.getDynamicObject()->setProperty ("tacet",
                                                appliedIndex >= 0 && state->sections[appliedIndex].tacet);
        result.getDynamicObject()->setProperty ("energy", energyWord (storedEnergy));
        result.getDynamicObject()->setProperty ("effectiveEnergy",
                                                effectiveEnergyWord (effectiveEnergy));
        return result;
    }

    if (commandId == "live.arrange")
    {
        if (impl->edit == nullptr)
            return errorObject ("not_ready", "No edit is open.");

        const auto sectionsVar = get ("sections");
        auto* sectionsArray = sectionsVar.getArray();

        if (sectionsArray == nullptr)
            return errorObject ("bad_value", "sections must be an array.");

        if (sectionsArray->isEmpty())
            return errorObject ("bad_value", "sections must contain at least one entry.");

        if (sectionsArray->size() > 64)
            return errorObject ("bad_value", "sections must contain at most 64 entries.");

        struct ArrangePlayer
        {
            juce::String trackId;
            te::AudioTrack* track = nullptr;
            bool clear = false;
            bool hasStyle = false;
            juce::String style;
            bool hasTacet = false;
            bool tacet = false;
        };

        struct ArrangeSection
        {
            int markerId = 0;
            juce::String name;
            std::vector<ArrangePlayer> players;
        };

        std::vector<ArrangeSection> sections;

        for (const auto& element : *sectionsArray)
        {
            auto* entry = element.getDynamicObject();

            if (entry == nullptr)
                return errorObject ("bad_value", "Every sections entry must be an object.");

            const auto key = entry->getProperty ("section");

            if (! key.isString() && ! key.isInt())
                return errorObject ("bad_value", "section is required: a marker's name or number.");

            ArrangeSection section;

            if (! resolveSection (*impl->edit, key.toString(), section.markerId, section.name))
                return errorObject ("no_such_section",
                                    "No section matches '" + key.toString() + "'.");

            const auto playersVar = entry->getProperty ("players");
            auto* playersArray = playersVar.getArray();

            if (playersArray == nullptr)
                return errorObject ("bad_value", "players must be an array.");

            if (playersArray->isEmpty())
                return errorObject ("bad_value", "players must contain at least one entry.");

            if (playersArray->size() > 16)
                return errorObject ("bad_value", "players must contain at most 16 entries.");

            for (const auto& playerElement : *playersArray)
            {
                auto* playerEntry = playerElement.getDynamicObject();

                if (playerEntry == nullptr)
                    return errorObject ("bad_value", "Every players entry must be an object.");

                const auto trackId = playerEntry->hasProperty ("trackId")
                                         ? playerEntry->getProperty ("trackId").toString().trim()
                                         : juce::String();
                auto* track = impl->findTrack (trackId);
                auto state = track != nullptr ? getState (*track) : std::nullopt;

                if (! state.has_value())
                    return errorObject ("not_a_player",
                                        "No Magenta player matches trackId '" + trackId + "'.");

                ArrangePlayer player;
                player.trackId = trackId;
                player.track = track;

                if (playerEntry->hasProperty ("clear"))
                {
                    const auto value = playerEntry->getProperty ("clear");

                    if (! value.isBool())
                        return errorObject ("bad_value", "clear must be true or false.");

                    player.clear = (bool) value;
                }

                if (playerEntry->hasProperty ("style"))
                {
                    const auto value = playerEntry->getProperty ("style");

                    if (! value.isString())
                        return errorObject ("bad_value", "style must be a string.");

                    player.hasStyle = true;
                    player.style = value.toString();
                }

                if (playerEntry->hasProperty ("tacet"))
                {
                    const auto value = playerEntry->getProperty ("tacet");

                    if (! value.isBool())
                        return errorObject ("bad_value", "tacet must be true or false.");

                    player.hasTacet = true;
                    player.tacet = (bool) value;
                }

                section.players.push_back (player);
            }

            sections.push_back (section);
        }

        std::map<juce::String, PlayerState> originals;
        std::map<juce::String, PlayerState> working;
        std::map<juce::String, te::AudioTrack*> tracksById;

        for (const auto& section : sections)
        {
            for (const auto& player : section.players)
            {
                auto found = working.find (player.trackId);

                if (found == working.end())
                {
                    auto state = getState (*player.track);

                    if (! state.has_value())
                        continue;

                    originals[player.trackId] = *state;
                    tracksById[player.trackId] = player.track;
                    found = working.emplace (player.trackId, *state).first;
                }

                std::optional<juce::String> style;

                if (player.hasStyle)
                    style = player.style;

                std::optional<bool> tacet;

                if (player.hasTacet)
                    tacet = player.tacet;

                changeSectionStyle (found->second, section.markerId, player.clear, style, tacet);
            }
        }

        std::vector<juce::String> changedIds;

        for (const auto& entry : working)
        {
            const auto original = originals.find (entry.first);

            if (original == originals.end())
                continue;

            if (! entry.second.toValueTree().isEquivalentTo (original->second.toValueTree()))
                changedIds.push_back (entry.first);
        }

        if (! changedIds.empty())
        {
            undo::beginTransaction (*impl->edit, "Players in Sections");
            undo::BatchScope scope;

            for (const auto& trackId : changedIds)
            {
                auto* track = impl->findTrack (trackId);

                if (track == nullptr)
                    continue;

                setState (*track, working[trackId], Undo::newStep, "Players in Sections");
            }

            undo::nameTransaction (*impl->edit, "Players in Sections");
        }

        juce::Array<juce::var> sectionResults;

        for (const auto& section : sections)
        {
            juce::Array<juce::var> playerResults;

            for (const auto& player : section.players)
            {
                juce::String style;
                bool tacet = false;
                auto state = working.find (player.trackId);

                if (state != working.end())
                {
                    for (const auto& sectionStyle : state->second.sections)
                    {
                        if (sectionStyle.markerId == section.markerId)
                        {
                            style = sectionStyle.styleText;
                            tacet = sectionStyle.tacet;
                            break;
                        }
                    }
                }

                auto playerResult = makeObject();
                playerResult.getDynamicObject()->setProperty ("trackId", player.trackId);
                playerResult.getDynamicObject()->setProperty ("style", style);
                playerResult.getDynamicObject()->setProperty ("tacet", tacet);
                playerResults.add (playerResult);
            }

            auto sectionResult = makeObject();
            sectionResult.getDynamicObject()->setProperty ("section", section.name);
            sectionResult.getDynamicObject()->setProperty ("markerId", section.markerId);
            sectionResult.getDynamicObject()->setProperty ("players", juce::var (playerResults));
            sectionResults.add (sectionResult);
        }

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("changed", (int) changedIds.size());
        result.getDynamicObject()->setProperty ("sections", juce::var (sectionResults));
        return result;
    }

    if (commandId == "live.keepLast")
    {
        const auto trackId = get ("trackId").toString().trim();
        auto* track = impl->findTrack (trackId);

        if (track == nullptr)
            return errorObject ("unknown_track", "No track matches trackId '" + trackId + "'.");

        juce::String error;
        juce::String folderId;
        int takeIndex = 0;

        if (! keepLast (*track, error, &folderId, &takeIndex))
            return errorObject (error.isNotEmpty() ? error : "nothing_played");

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("folderId", folderId);
        result.getDynamicObject()->setProperty ("takeIndex", takeIndex);
        return result;
    }

    if (commandId == "live.toMidi")
    {
        if (impl->edit == nullptr)
            return errorObject ("not_ready", "No edit is open.");

        const auto trackId = get ("trackId").toString().trim();
        auto* track = impl->findTrack (trackId);

        if (track == nullptr)
            return errorObject ("unknown_track", "No track matches trackId '" + trackId + "'.");

        if (! isPlayerTrack (*track))
            return errorObject ("not_a_player", "The track is not a Magenta player.");

        te::WaveAudioClip* clip = nullptr;
        const auto clipId = get ("clipId").toString().trim();

        if (clipId.isNotEmpty())
        {
            const auto id = te::EditItemID::fromString (clipId);
            auto* found = id.isInvalid() ? nullptr : te::findClipForID (*impl->edit, id);
            clip = dynamic_cast<te::WaveAudioClip*> (found);

            if (clip == nullptr)
                return errorObject ("not_found",
                                    "No audio clip matches clipId '" + clipId + "'.");
        }

        juce::String error;
        juce::String midiTrackId;

        if (! takeToMidi (*track, clip, error, &midiTrackId))
            return errorObject (error.isNotEmpty() ? error : "no_takes");

        int noteCount = 0;

        if (auto* midiTrack = impl->findTrack (midiTrackId))
        {
            for (auto* midiClip : midiTrack->getClips())
                if (auto* midi = dynamic_cast<te::MidiClip*> (midiClip))
                    noteCount += midi->getSequence().getNotes().size();
        }

        const auto state = getState (*track);
        const auto mode = modeForRole (state.has_value() ? state->role : juce::String());

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("trackId", trackId);
        result.getDynamicObject()->setProperty ("midiTrackId", midiTrackId);
        result.getDynamicObject()->setProperty ("noteCount", noteCount);
        result.getDynamicObject()->setProperty ("mode", midiModeName (mode));
        return result;
    }

    if (commandId == "live.freeze")
    {
        if (impl->edit == nullptr)
            return errorObject ("not_ready", "No edit is open.");

        const auto trackId = get ("trackId").toString().trim();
        auto* track = impl->findTrack (trackId);

        if (track == nullptr)
            return errorObject ("unknown_track", "No track matches trackId '" + trackId + "'.");

        if (! isPlayerTrack (*track))
            return errorObject ("not_a_player", "The track is not a Magenta player.");

        const auto value = get ("on");

        if (! value.isBool())
            return errorObject ("bad_value", "live.freeze needs true or false for 'on'.");

        const bool on = (bool) value;
        FreezeController freeze (*impl->edit);

        if (on)
        {
            if (! FreezeController::isFrozen (*track))
            {
                bool frozen = false;
                juce::String freezeError;

                {
                    undo::beginTransaction (*impl->edit, "Freeze Player");
                    undo::BatchScope scope;

                    // A frozen player cannot be live: take it off live first.
                    takeOffLiveForFreeze (*track);

                    frozen = freeze.freezeTrack (*track, true, false, &freezeError);
                }

                if (frozen)
                    undo::sealOpenTransaction (*impl->edit);

                if (! frozen)
                {
                    impl->edit->getUndoManager().undo();
                    return errorObject ("freeze_failed",
                                        freezeError.isNotEmpty() ? freezeError : "The player could not be frozen.");
                }
            }
        }
        else if (FreezeController::isFrozen (*track))
        {
            if (! freeze.unfreezeTrack (*track))
                return errorObject ("freeze_failed", "The player could not be unfrozen.");
        }

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("trackId", trackId);
        result.getDynamicObject()->setProperty ("frozen", FreezeController::isFrozen (*track));
        return result;
    }

    if (commandId == "live.jam")
    {
        const auto value = get ("on");

        if (! value.isBool())
            return errorObject ("bad_value", "live.jam needs true or false for 'on'.");

        impl->service.setJam ((bool) value);

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("jam", impl->service.isJam());
        return result;
    }

    if (commandId == "live.jamKeep")
    {
        // Without a trackId, everyone who jams; without seconds, all there is.
        const auto trackId = get ("trackId").toString().trim();
        juce::Array<te::AudioTrack*> players;

        if (trackId.isEmpty())
            players = getJamPlayers();
        else if (auto* track = impl->findTrack (trackId))
            players.add (track);
        else
            return errorObject ("unknown_track", "No track matches trackId '" + trackId + "'.");

        const auto secondsValue = get ("seconds");
        const double held = getJamBand (players, 1).seconds;
        const double seconds = varIsNumber (secondsValue) ? (double) secondsValue : std::min (120.0, held);

        if (held <= 0.0)
            return errorObject ("nothing_played");

        juce::String error;

        if (! keepJam (players, seconds, error))
            return errorObject (error.isNotEmpty() ? error : "nothing_played");

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("seconds", seconds);
        return result;
    }

    if (commandId == "live.status")
    {
        const auto status = impl->service.getStatus();

        auto engine = makeObject();
        const char* stateName = "stopped";

        switch (status.state)
        {
            case KomitesEngineService::State::notSetUp: stateName = "notSetUp"; break;
            case KomitesEngineService::State::stopped: stateName = "stopped"; break;
            case KomitesEngineService::State::starting: stateName = "starting"; break;
            case KomitesEngineService::State::ready: stateName = "ready"; break;
            case KomitesEngineService::State::restarting: stateName = "restarting"; break;
        }

        engine.getDynamicObject()->setProperty ("state", stateName);
        engine.getDynamicObject()->setProperty ("progress", status.progress);
        engine.getDynamicObject()->setProperty ("frameMs", status.frameMs);
        engine.getDynamicObject()->setProperty ("p95FrameMs", status.p95FrameMs);
        engine.getDynamicObject()->setProperty ("lateFrames", (double) status.lateFrames);
        engine.getDynamicObject()->setProperty ("message", status.message);

        juce::Array<juce::var> savedSounds;

        for (const auto* sound : KomitesPresets::own())
        {
            auto saved = makeObject();
            saved.getDynamicObject()->setProperty ("presetId", sound->id);
            saved.getDynamicObject()->setProperty ("name", sound->label);
            saved.getDynamicObject()->setProperty ("style", sound->prompt);
            savedSounds.add (saved);
        }

        juce::Array<juce::var> players;

        for (auto* track : impl->playerTracks())
        {
            if (track == nullptr)
                continue;

            const auto trackId = track->itemID.toString();
            auto player = makeObject();
            auto* playerObject = player.getDynamicObject();
            playerObject->setProperty ("trackId", trackId);
            playerObject->setProperty ("name", track->getName());

            const auto state = getState (*track);
            playerObject->setProperty ("presetId", state.has_value() ? state->presetId : juce::String());
            playerObject->setProperty ("role", state.has_value() ? state->role : juce::String());
            playerObject->setProperty ("followChords", state.has_value() ? state->followChords : true);
            playerObject->setProperty ("interact", state.has_value() ? state->interact : 0.6f);

            if (state.has_value())
            {
                juce::Array<juce::var> hears;

                for (const auto& heardId : state->listensTo)
                    hears.add (heardId);

                playerObject->setProperty ("style", state->styleText);
                playerObject->setProperty ("listensTo", juce::var (hears));
                playerObject->setProperty ("tacet", state->tacet);
                playerObject->setProperty ("follow", state->follow);
                playerObject->setProperty ("styleAmount", state->styleAmount);
                playerObject->setProperty ("variation", state->variation);
            }

            const char* liveName = "off";

            switch (impl->service.getLiveState (trackId))
            {
                case KomitesEngineService::PlayerLiveState::off: liveName = "off"; break;
                case KomitesEngineService::PlayerLiveState::waiting: liveName = "waiting"; break;
                case KomitesEngineService::PlayerLiveState::live: liveName = "live"; break;
            }

            playerObject->setProperty ("liveState", liveName);
            playerObject->setProperty ("voice", impl->service.getVoiceOf (trackId));
            playerObject->setProperty ("frozen", FreezeController::isFrozen (*track));

            juce::String sectionName;
            std::uint64_t lateSectionChanges = 0;
            std::vector<MarkerController::MarkerInfo> markers;

            if (state.has_value() && impl->edit != nullptr)
                markers = MarkerController::getSectionMarkers (*impl->edit);

            if (state.has_value() && impl->edit != nullptr)
            {
                if (auto core = impl->service.coreForTrack (trackId))
                {
                    const auto clock = core->getFrameClock();
                    lateSectionChanges = core->getCounters().lateSectionChanges.load();

                    if (clock.playing && clock.blockTimeline != KomitesListenHub::kNoTimeline)
                    {
                        const auto beat = te::toBeats (
                            te::TimePosition::fromSeconds ((double) clock.blockTimeline
                                                           / clock.deviceRate),
                            impl->edit->tempoSequence).inBeats();
                        const auto effective = effectiveStyleAt (
                            *state, markers, beat, impl->edit->getTransport().looping.get(),
                            clock.lap);

                        for (const auto& marker : markers)
                        {
                            if (marker.markerId == effective.markerId)
                            {
                                sectionName = marker.name;
                                break;
                            }
                        }
                    }
                }
            }

            juce::Array<juce::var> sections;

            if (state.has_value())
            {
                for (const auto& marker : markers)
                {
                    if (marker.lengthBeats <= 0.0)
                        continue;

                    const SectionStyle* entry = nullptr;

                    for (const auto& candidate : state->sections)
                        if (candidate.markerId == marker.markerId)
                        {
                            entry = &candidate;
                            break;
                        }

                    const int storedEnergy = entry != nullptr ? entry->energy : -1;
                    const int effectiveEnergy = entry != nullptr && entry->energy >= 0
                                                    ? entry->energy
                                                    : autoEnergyForSectionName (marker.name);
                    auto section = makeObject();
                    section.getDynamicObject()->setProperty ("markerId", marker.markerId);
                    section.getDynamicObject()->setProperty ("name", marker.name);
                    section.getDynamicObject()->setProperty ("energy", energyWord (storedEnergy));
                    section.getDynamicObject()->setProperty ("effectiveEnergy",
                                                             effectiveEnergyWord (effectiveEnergy));

                    if (entry != nullptr)
                    {
                        section.getDynamicObject()->setProperty ("style", entry->styleText);
                        section.getDynamicObject()->setProperty ("tacet", entry->tacet);
                    }

                    sections.add (section);
                }
            }

            playerObject->setProperty ("section", sectionName);
            playerObject->setProperty ("lateSectionChanges", (double) lateSectionChanges);
            playerObject->setProperty ("sections", juce::var (sections));

            if (auto* writer = impl->session.getPartWriter())
            {
                if (const auto writing = writer->getStatus (trackId))
                {
                    auto part = makeObject();
                    part.getDynamicObject()->setProperty ("place", writing->place.name);
                    part.getDynamicObject()->setProperty ("progress", writing->progress);
                    part.getDynamicObject()->setProperty ("waiting", writing->waiting);
                    part.getDynamicObject()->setProperty ("held", writing->held);
                    playerObject->setProperty ("writing", part);
                }

                if (const auto failed = writer->getLastError (trackId); failed.isNotEmpty())
                    playerObject->setProperty ("writeError", failed);
            }

            players.add (player);
        }

        auto result = makeObject();
        result.getDynamicObject()->setProperty ("ok", true);
        result.getDynamicObject()->setProperty ("jam", impl->service.isJam());
        result.getDynamicObject()->setProperty ("engine", engine);

        if (auto* writer = impl->session.getPartWriter())
            result.getDynamicObject()->setProperty ("partsBeingWritten", writer->getNumParts());

        if (const auto playingAs = impl->session.getPlayAsQueue().getStatus(); playingAs.size() > 0)
            result.getDynamicObject()->setProperty ("playingAs", playingAs);

        result.getDynamicObject()->setProperty ("players", juce::var (players));

        if (! savedSounds.isEmpty())
            result.getDynamicObject()->setProperty ("savedSounds", juce::var (savedSounds));
        return result;
    }

    return errorObject ("unknown_command", "Unknown live command '" + commandId + "'.");
}

void KomitesController::timerCallback() { impl->pump(); }

} // namespace kantus::komites
