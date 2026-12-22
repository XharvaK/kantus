#include "engine/KomitesEngineService.h"

#include "engine/KomitesController.h"
#include "engine/KomitesBeatGuide.h"
#include "engine/KomitesChordGuide.h"
#include "engine/KomitesPlugins.h"
#include "engine/ChordController.h"
#include "engine/FreezeController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/UserSettingsStore.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

namespace kantus::komites {

namespace {

juce::CriticalSection& registryLock()
{
    static juce::CriticalSection lock;
    return lock;
}

/** One entry per engine, a stack: a test service shadows the session's service until it dies. */
std::map<te::Engine*, std::vector<KomitesEngineService*>>& registry()
{
    static auto* map = new std::map<te::Engine*, std::vector<KomitesEngineService*>>();
    return *map;
}

juce::int64 nowMs() noexcept
{
    return (juce::int64) juce::Time::getMillisecondCounter();
}

void appendTempoFingerprint (const te::Edit& edit, juce::String& text)
{
    text << "|tempo:";

    for (auto* tempo : edit.tempoSequence.getTempos())
        if (tempo != nullptr)
            text << tempo->getStartBeat().inBeats() << '=' << tempo->getBpm() << '~' << tempo->getCurve() << ';';
}

void appendMeterFingerprint (const te::Edit& edit, juce::String& text)
{
    text << "|meter:";

    for (auto* signature : edit.tempoSequence.getTimeSigs())
        if (signature != nullptr)
            text << signature->getStartBeat().inBeats() << '='
                 << signature->numerator.get() << '/' << signature->denominator.get() << ';';
}

/** The guide goes well past the end of the song, so only a much longer one needs a new guide. */
juce::String beatGuideFingerprint (const te::Edit& edit, double deviceRate)
{
    juce::String text;
    appendTempoFingerprint (edit, text);
    appendMeterFingerprint (edit, text);
    text << "|length:" << (int) (edit.getLength().inSeconds() / 120.0) << "|rate:" << juce::String (deviceRate, 6);
    return text;
}

juce::String chordGuideFingerprint (const te::Edit& edit, const KomitesListenHub::LoopRange& loop,
                                    double deviceRate)
{
    juce::String text = "|chords:";

    for (const auto& chord : ChordController::getChords (edit))
        text << juce::String (chord.startBeat, 6) << ',' << juce::String (chord.lengthBeats, 6)
             << ',' << chord.name << ';';

    appendTempoFingerprint (edit, text);
    text << "|loop:" << (int) loop.looping << ',' << loop.start << ',' << loop.end
         << "|rate:" << juce::String (deviceRate, 6);
    return text;
}

juce::String sectionsFingerprint (const te::Edit& edit, const KomitesController::PlayerState& state,
                                  const std::vector<MarkerController::MarkerInfo>& markers)
{
    juce::String text;
    std::unordered_map<int, const MarkerController::MarkerInfo*> markerById;
    markerById.reserve (markers.size());

    for (const auto& marker : markers)
    {
        markerById.emplace (marker.markerId, &marker);
        text << "|m:" << marker.markerId << ':' << marker.name << ':'
             << juce::String (marker.startBeat, 6) << ',' << juce::String (marker.lengthBeats, 6);
    }

    for (const auto& section : state.sections)
    {
        double startBeat = -1.0;
        double lengthBeats = -1.0;

        if (const auto it = markerById.find (section.markerId); it != markerById.end())
        {
            startBeat = it->second->startBeat;
            lengthBeats = it->second->lengthBeats;
        }

        text << section.markerId << ':' << section.styleText << ':' << (int) section.tacet << ':'
             << section.energy << ':' << section.styleTokens.size() << '@'
             << juce::String (startBeat, 6) << ',' << juce::String (lengthBeats, 6) << ';';
    }

    // Already-scheduled sets name frames computed from the tempo and meter map; moving a
    // tempo, a meter change or a section marker must invalidate them.
    appendTempoFingerprint (edit, text);
    appendMeterFingerprint (edit, text);

    // The player's own style and Tacet too: sets already scheduled carry them, so a change
    // must schedule the boundaries again (a later set for the same frame wins).
    text << '|' << (int) state.tacet << ':';

    for (const auto token : state.styleTokens)
        text << token << ',';

    text << "|energy:" << state.energyBaseText << ':' << state.lowTokens.size() << ':'
         << state.highTokens.size() << '|';

    for (const auto& lapStyle : state.lapStyles)
        text << lapStyle.styleText << ':' << lapStyle.styleTokens.size() << ';';

    return text;
}

} // namespace

SectionTrimTimeline buildSectionTrimTimeline (const te::Edit& edit,
                                              const KomitesController::PlayerState& state,
                                              const std::vector<MarkerController::MarkerInfo>& markers,
                                              double deviceRate)
{
    SectionTrimTimeline trim;

    if (deviceRate <= 0.0)
        return trim;

    struct Pending
    {
        std::int64_t start = 0;
        std::int64_t end = 0;
        float gainDb = 0.0f;
    };

    std::vector<Pending> pending;
    bool anyNonMed = false;

    for (const auto& marker : markers)
    {
        if (marker.lengthBeats <= 0.0)
            continue;

        const int energy = KomitesController::energyAt (state, marker);

        if (energy != 1)
            anyNonMed = true;

        const auto startSeconds = edit.tempoSequence.toTime (
            te::BeatPosition::fromBeats (marker.startBeat)).inSeconds();
        const auto endSeconds = edit.tempoSequence.toTime (
            te::BeatPosition::fromBeats (marker.startBeat + marker.lengthBeats)).inSeconds();
        const auto start = (std::int64_t) std::llround (startSeconds * deviceRate);
        const auto end = (std::int64_t) std::llround (endSeconds * deviceRate);

        if (end <= start)
            continue;

        const float gainDb = energy == 0 ? -3.0f : (energy == 2 ? 1.5f : 0.0f);
        pending.push_back ({ start, end, gainDb });
    }

    if (! anyNonMed)
        return trim;

    std::sort (pending.begin(), pending.end(),
               [] (const Pending& a, const Pending& b) { return a.start < b.start; });

    // Overlapping markers: the later one wins, so the core can search the segments by time.
    for (std::size_t i = 0; i + 1 < pending.size(); ++i)
        pending[i].end = std::min (pending[i].end, pending[i + 1].start);

    for (const auto& item : pending)
    {
        if (trim.count >= SectionTrimTimeline::kMaxSegments)
            break;

        if (item.end <= item.start)
            continue;

        trim.segments[(std::size_t) trim.count++] = { item.start, item.end, item.gainDb };
    }

    return trim;
}

namespace {

bool sameEffectiveStyle (const KomitesController::EffectiveStyle& a,
                         const KomitesController::EffectiveStyle& b)
{
    return a.tacet == b.tacet && a.tokens == b.tokens && a.energy == b.energy;
}

constexpr const char* kMusicalTypingDeviceName = "Musical Typing";

bool isMusicalTypingDevice (const te::InputDevice& device)
{
    return device.getDeviceType() == te::InputDevice::virtualMidiDevice
           && device.getName() == kMusicalTypingDeviceName;
}

juce::File executableFolder()
{
    return juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
}

bool samePaths (const KomitesEngineClient::Paths& a, const KomitesEngineClient::Paths& b)
{
    return a.pythonExe == b.pythonExe
        && a.serverScript == b.serverScript
        && a.portDir == b.portDir
        && a.modelDir == b.modelDir
        && a.musicCocaDir == b.musicCocaDir
        && a.cacheDir == b.cacheDir
        && a.rows == b.rows
        && a.logFile == b.logFile;
}

/** Creates a Komites plugin through the edit's cache without leaving an undo step. Two values
    are written through the edit's undo manager while a plugin is created: the base Plugin
    constructor writes `enabled` when it is missing, and PluginCache::createNewPlugin sets
    `remapOnTempoChange`. Seeding both means neither write changes the state. */
te::Plugin::Ptr createPluginWithoutUndo (te::Edit& edit, const juce::String& type)
{
    auto state = te::createValueTree (te::IDs::PLUGIN, te::IDs::type, type);
    state.setProperty (te::IDs::enabled, true, nullptr);
    state.setProperty (te::IDs::remapOnTempoChange, true, nullptr);
    return edit.getPluginCache().createNewPlugin (state);
}

/** Puts a plugin before or after the track's other plugins, adding it when it is new. Only the
    plugins count: a track's state also holds its clips and its output, and Tracktion sorts those
    around the plugins through the undo manager. Asking for the very first or last place would have
    the two undo each other on every tick, and each round takes the user's Redo. */
void pinPlugin (juce::ValueTree& track, const juce::ValueTree& plugin, bool last)
{
    int first = -1, end = -1;

    for (int i = 0; i < track.getNumChildren(); ++i)
        if (const auto child = track.getChild (i); child.hasType (te::IDs::PLUGIN) && child != plugin)
        {
            first = first < 0 ? i : first;
            end = i;
        }

    const int index = track.indexOf (plugin);

    if (index < 0)
        track.addChild (plugin, end < 0 ? -1 : last ? end + 1 : first, nullptr);
    else if (end >= 0 && last && index < end)
        track.moveChild (index, end, nullptr);
    else if (end >= 0 && ! last && index > first)
        track.moveChild (index, first, nullptr);
}

} // namespace

//==============================================================================
KomitesEngineService::Settings KomitesEngineService::Settings::load (const juce::File& settingsFile)
{
    Settings s;

    if (auto xml = UserSettingsStore::readChildCopy (settingsFile, kTag))
    {
        s.pythonExe = juce::File (xml->getStringAttribute ("pythonExe"));
        s.serverScript = juce::File (xml->getStringAttribute ("serverScript"));
        s.portDir = juce::File (xml->getStringAttribute ("portDir"));
        s.modelDir = juce::File (xml->getStringAttribute ("modelDir"));
        s.musicCocaDir = juce::File (xml->getStringAttribute ("musicCocaDir"));
        s.cacheDir = juce::File (xml->getStringAttribute ("cacheDir"));
        s.logFile = juce::File (xml->getStringAttribute ("logFile"));
        s.voices = juce::jlimit (1, (int) kMaxVoices, xml->getIntAttribute ("voices", 2));
        s.rows = juce::jlimit (1, 2, xml->getIntAttribute ("rows", 1));
        s.startAtLaunch = xml->getBoolAttribute ("startAtLaunch", true);
        s.hardwareMonitoring = xml->getBoolAttribute ("hardwareMonitoring", true);
        s.evenOutLevel = xml->getBoolAttribute ("evenOutLevel", false);
    }

    if (s.serverScript.getFullPathName().isEmpty())
        s.serverScript = findDefaultServerScript (executableFolder());

    return s;
}

bool KomitesEngineService::Settings::save (const juce::File& settingsFile) const
{
    return UserSettingsStore::updateChild (settingsFile, kTag, [this] (juce::XmlElement& child)
    {
        child.setAttribute ("pythonExe", pythonExe.getFullPathName());
        child.setAttribute ("serverScript", serverScript.getFullPathName());
        child.setAttribute ("portDir", portDir.getFullPathName());
        child.setAttribute ("modelDir", modelDir.getFullPathName());
        child.setAttribute ("musicCocaDir", musicCocaDir.getFullPathName());
        child.setAttribute ("cacheDir", cacheDir.getFullPathName());
        child.setAttribute ("logFile", logFile.getFullPathName());
        child.setAttribute ("voices", juce::jlimit (1, (int) kMaxVoices, voices));
        child.setAttribute ("rows", juce::jlimit (1, 2, rows));
        child.setAttribute ("startAtLaunch", startAtLaunch ? 1 : 0);
        child.setAttribute ("hardwareMonitoring", hardwareMonitoring ? 1 : 0);
        child.setAttribute ("evenOutLevel", evenOutLevel ? 1 : 0);
    });
}

bool KomitesEngineService::Settings::isComplete (juce::String& missing) const
{
    if (! pythonExe.existsAsFile())           { missing = "the Python program"; return false; }
    if (! serverScript.existsAsFile())        { missing = "the Magenta script"; return false; }
    if (! portDir.isDirectory())              { missing = "the Magenta RealTime folder"; return false; }
    if (! modelDir.isDirectory())             { missing = "the model folder"; return false; }
    if (! musicCocaDir.isDirectory())         { missing = "the MusicCoCa folder"; return false; }
    if (cacheDir.getFullPathName().isEmpty()) { missing = "the cache folder"; return false; }

    missing.clear();
    return true;
}

juce::File KomitesEngineService::Settings::findDefaultServerScript (const juce::File& startDir)
{
    auto dir = startDir;

    for (;;)
    {
        const auto candidate = dir.getChildFile ("engine")
                                  .getChildFile ("komites_live")
                                  .getChildFile ("server.py");

        if (candidate.existsAsFile())
            return candidate;

        const auto parent = dir.getParentDirectory();

        if (parent == dir || parent.getFullPathName().isEmpty())
            return {};

        dir = parent;
    }
}

KomitesEngineClient::Paths KomitesEngineService::Settings::toPaths() const
{
    KomitesEngineClient::Paths p;
    p.pythonExe = pythonExe;
    p.serverScript = serverScript;
    p.portDir = portDir;
    p.modelDir = modelDir;
    p.musicCocaDir = musicCocaDir;
    p.cacheDir = cacheDir;
    p.rows = juce::jlimit (1, 2, rows);
    p.logFile = logFile;
    return p;
}

//==============================================================================
struct KomitesEngineService::Impl
{
    struct Player
    {
        juce::String trackId;
        std::shared_ptr<KomitesPlayerCore> core;
        bool wants = false;
        PlayerLiveState state = PlayerLiveState::off;
        int voice = -1;
        bool hasControls = false;
        juce::var lastControls;
        std::uint64_t waitSeq = 0;
        bool trimActive = false;
    };

    Impl (KomitesEngineService& o, te::Engine& e, juce::File f)
        : owner (&o), engine (e), settingsFile (std::move (f))
    {
        settings = Settings::load (settingsFile);
    }

    KomitesEngineService* owner;

    te::Engine& engine;
    juce::File settingsFile;
    Settings settings;
    std::shared_ptr<KomitesListenHub> hub = std::make_shared<KomitesListenHub>();

    te::Edit* edit = nullptr;
    ProjectController* project = nullptr;

    State state = State::stopped;
    juce::String message;
    float progress = 0.0f;

    std::unique_ptr<KomitesEngineClient> client;
    KomitesEngineClient::Launcher* launcher = nullptr; ///< owned by `client`; watched for crashes
    std::function<std::unique_ptr<KomitesEngineClient::Launcher>()> launcherFactory;
    std::array<int, 3> restartDelays { 2000, 10000, 30000 };

    int restartsMade = 0;
    juce::int64 restartDueMs = 0;
    juce::int64 lastHeartbeatMs = 0;
    std::uint64_t lastHeartbeat = 0;
    bool everConnected = false;
    juce::int64 readySinceMs = 0; ///< when the current ready period began; 0 outside ready
    juce::int64 readyStableMs = 30000; ///< ready this long without a crash clears restartsMade

    std::array<std::uint32_t, (std::size_t) kMaxVoices> voiceGenerations {};

    double deviceRate = 48000.0;
    int blockSize = 512;

    std::map<juce::String, Player> players;
    std::map<juce::String, KomitesListenHub::SourceId> sources;
    std::uint64_t waitCounter = 0;

    ChordGuideTimeline chordGuide;
    juce::String lastChordGuideFingerprint;
    bool hasChordGuideFingerprint = false;
    BeatGuideTimeline beatGuide;
    juce::String lastBeatGuideFingerprint; // empty: build it again

    struct InputFeed
    {
        std::unique_ptr<KomitesInputConsumer> consumer;
        te::InputDeviceInstance* attachedTo = nullptr; ///< message thread only
        std::uint32_t lastAttachMs = 0;
    };

    std::map<juce::String, InputFeed> inputFeeds;
    /** Consumers retired from inputFeeds (track gone, edit swapped); freed only with the service. */
    std::vector<std::unique_ptr<KomitesInputConsumer>> retiredConsumers;

    struct SectionSendState
    {
        std::uint32_t epoch = 0;
        bool sawCurrent = false;
        bool hasFingerprint = false;
        juce::String fingerprint;
        std::set<std::int64_t> frames; ///< stream frames already given a scheduled set this epoch
    };

    std::map<int, SectionSendState> sectionSends; ///< by voice

    std::map<juce::String, std::function<void (juce::Array<int>)>> pendingEmbeds;

    struct QueuedEmbed
    {
        juce::String text;
        juce::File clip;
        bool hasClip = false;
        float clipWeight = 0.5f;
        std::function<void (juce::Array<int>)> onTokens;
    };

    std::deque<QueuedEmbed> queuedEmbeds;

    struct Render
    {
        int id = 0;
        juce::DynamicObject::Ptr request; ///< the message, "id" set
        RenderProgress onProgress;
        RenderDone onDone;
        int attempt = 1; ///< a recording or a jam can send it back to the start
        bool sent = false;

        juce::String name() const { return "render-" + juce::String (id) + "-" + juce::String (attempt); }
    };

    std::deque<Render> renders; ///< the first one is running, or next
    int renderCounter = 0;
    juce::Array<juce::var> embedRequests;

    /** Keeps the last 32 embed requests, for tests; a long session must not grow it. */
    int embedRequestCount = 0;

    void recordEmbedRequest (const juce::var& request)
    {
        ++embedRequestCount;
        embedRequests.add (request);

        if (embedRequests.size() > 32)
            embedRequests.removeRange (0, embedRequests.size() - 32);
    }
    int embedCounter = 0;

    juce::var lastSentControl;

    std::optional<Status> statusOverride;
    std::map<juce::String, PlayerLiveState> liveStateOverrides;

    bool autoStartAllowed = false;
    bool autoStartedForEdit = false; ///< once per project; a user stop also sets it
    bool jam = false;

    //==========================================================================================
    /** Cores are prepared for blocks up to kCoreBlockCapacity (or the device's, if larger), so a
        buffer-size change never reallocates a core the audio thread is using. */
    static constexpr int kCoreBlockCapacity = 4096;
    int preparedRate = 0;
    int preparedBlock = 0;

    std::shared_ptr<KomitesPlayerCore> makeCore (const juce::String& trackId = {},
                                                 bool* trimActive = nullptr)
    {
        auto core = std::make_shared<KomitesPlayerCore> (*hub);
        core->prepare (deviceRate, juce::jmax (blockSize, kCoreBlockCapacity));
        core->setAutoLevel (settings.evenOutLevel);
        core->setChordGuide (chordGuide);
        core->setBeatGuide (beatGuide);

        SectionTrimTimeline trim;

        if (edit != nullptr && trackId.isNotEmpty())
        {
            for (auto* track : te::getAudioTracks (*edit))
            {
                if (track == nullptr || track->itemID.toString() != trackId)
                    continue;

                if (KomitesController::isPlayerTrack (*track))
                {
                    const auto tree = track->state.getChildWithName (KomitesController::kStateNode);

                    if (tree.isValid())
                    {
                        const auto state = KomitesController::PlayerState::fromValueTree (tree);
                        trim = buildSectionTrimTimeline (*edit, state,
                                                         MarkerController::getSectionMarkers (*edit),
                                                         deviceRate);
                    }
                }

                break;
            }
        }

        core->setSectionTrim (trim);

        if (trimActive != nullptr)
            *trimActive = trim.count > 0;

        return core;
    }

    struct SelectionKey
    {
        std::vector<KomitesListenHub::SourceId> ids;
        bool operator== (const SelectionKey&) const = default;
    };

    std::map<juce::String, SelectionKey> selections;

    /** The sources of the tracks a player hears (KomitesController::tracksHeardBy). Under "Everything
        else" that is also the players that play their takes: those are music like any other, while
        two that play live at once would answer each other round and round. */
    SelectionKey selectionFor (te::AudioTrack& playerTrack, const juce::Array<te::AudioTrack*>& tracks)
    {
        SelectionKey key;
        auto heard = KomitesController::tracksHeardBy (playerTrack, tracks);

        if (KomitesController::hearsEverythingElse (playerTrack))
            for (auto* track : tracks)
                if (track != nullptr && track != &playerTrack && KomitesController::isPlayerTrack (*track))
                    if (const auto other = players.find (track->itemID.toString()); other != players.end() && ! other->second.wants)
                        heard.addIfNotAlreadyThere (track);

        for (auto* track : heard)
        {
            auto found = sources.find (track->itemID.toString());

            if (found != sources.end() && found->second >= 0
                && (int) key.ids.size() < KomitesPlayerCore::kMaxSelectedSources)
                key.ids.push_back (found->second);
        }

        return key;
    }

    Player& playerFor (const juce::String& trackId)
    {
        auto it = players.find (trackId);

        if (it != players.end())
            return it->second;

        Player p;
        p.trackId = trackId;
        p.core = makeCore (trackId, &p.trimActive);
        return players.emplace (trackId, std::move (p)).first->second;
    }

    KomitesListenHub::SourceId sourceFor (const juce::String& trackId)
    {
        auto it = sources.find (trackId);

        if (it != sources.end())
            return it->second;

        // The hub may be full (64 sources), or its free slots may still be cooling down after
        // a burst of deleted tracks: a refused track is not remembered, so a later tick retries.
        const auto id = hub->addSource (trackId, false);

        if (id >= 0)
            sources[trackId] = id;

        return id;
    }

    bool instanceInCurrentEdit (const te::InputDeviceInstance* instance) const
    {
        if (edit == nullptr || instance == nullptr)
            return false;

        for (auto* candidate : edit->getAllInputDevices())
            if (candidate == instance)
                return true;

        return false;
    }

    void detachInputFeed (InputFeed& feed)
    {
        if (feed.attachedTo != nullptr && instanceInCurrentEdit (feed.attachedTo))
            feed.attachedTo->removeConsumer (feed.consumer.get());

        feed.attachedTo = nullptr;
    }

    void detachInputConsumersForShutdown()
    {
        for (auto& entry : inputFeeds)
        {
            auto& feed = entry.second;

            if (feed.consumer != nullptr)
                feed.consumer->setSourceId (-1);

            detachInputFeed (feed);
        }

        inputFeeds.clear();
        retiredConsumers.clear();
    }

    //==========================================================================================
    void sendVoice (int slot, bool active)
    {
        if (slot >= 0 && slot < (int) kMaxVoices)
            ++voiceGenerations[(std::size_t) slot];

        juce::DynamicObject::Ptr object = new juce::DynamicObject();
        object->setProperty ("op", "voice");
        object->setProperty ("voice", slot);
        object->setProperty ("active", active);

        if (slot >= 0 && slot < (int) kMaxVoices)
            object->setProperty ("generation", (int) voiceGenerations[(std::size_t) slot]);

        lastSentControl = juce::var (object.get());

        if (client != nullptr)
            client->sendControl (lastSentControl);
    }

    juce::var withVoice (const juce::var& setMessage, int slot) const
    {
        if (auto* object = setMessage.getDynamicObject())
        {
            juce::DynamicObject::Ptr copy = new juce::DynamicObject();

            for (const auto& property : object->getProperties())
                copy->setProperty (property.name, property.value);

            copy->setProperty ("voice", slot);
            return juce::var (copy.get());
        }

        return setMessage;
    }

    bool sendSet (const juce::var& setMessage, int slot)
    {
        lastSentControl = withVoice (setMessage, slot);

        if (client == nullptr)
            return false;

        return client->sendControl (lastSentControl);
    }

    void sendClearTimed (int slot)
    {
        juce::DynamicObject::Ptr object = new juce::DynamicObject();
        object->setProperty ("op", "clearTimed");
        object->setProperty ("voice", slot);
        lastSentControl = juce::var (object.get());

        if (client != nullptr)
            client->sendControl (lastSentControl);
    }

    //==========================================================================================
    void releaseVoice (Player& p)
    {
        const int slot = p.voice;

        if (p.core != nullptr)
            p.core->setLive (false);

        if (p.core != nullptr)
            p.core->setClient (nullptr, -1);

        if (slot >= 0)
        {
            if (client != nullptr)
                client->flushVoice (slot);

            sectionSends.erase (slot);
            sendVoice (slot, false);
        }

        p.voice = -1;
        p.state = p.wants ? PlayerLiveState::waiting : PlayerLiveState::off;
    }

    void grantVoice (Player& p, int slot)
    {
        p.voice = slot;
        p.state = PlayerLiveState::live;

        if (client != nullptr)
            client->flushVoice (slot);

        sectionSends.erase (slot);

        if (p.core != nullptr)
            p.core->setClient (client.get(), slot);

        sendVoice (slot, true);

        if (p.hasControls)
            sendSet (p.lastControls, slot);

        if (p.core != nullptr)
            p.core->setLive (true);
    }

    void detachAll()
    {
        for (auto& entry : players)
        {
            auto& p = entry.second;

            if (p.voice >= 0 || p.state == PlayerLiveState::live)
            {
                if (p.core != nullptr)
                {
                    p.core->setLive (false);
                    p.core->setClient (nullptr, -1);
                }
            }

            p.voice = -1;
            p.state = p.wants ? PlayerLiveState::waiting : PlayerLiveState::off;
        }
    }

    void updateVoices()
    {
        const bool engineFree = state == State::ready && client != nullptr && ! isRenderActive();

        for (auto& entry : players)
        {
            auto& p = entry.second;

            if (p.voice >= 0 && (! p.wants || ! engineFree))
                releaseVoice (p);

            if (p.voice >= 0)
            {
                p.state = PlayerLiveState::live;
                continue;
            }

            p.state = p.wants ? PlayerLiveState::waiting : PlayerLiveState::off;
        }

        if (! engineFree)
            return;

        std::array<bool, (std::size_t) kMaxVoices> used {};
        used.fill (false);

        for (const auto& entry : players)
            if (entry.second.voice >= 0 && entry.second.voice < (int) kMaxVoices)
                used[(std::size_t) entry.second.voice] = true;

        std::vector<Player*> waiting;

        for (auto& entry : players)
            if (entry.second.voice < 0 && entry.second.wants)
                waiting.push_back (&entry.second);

        std::stable_sort (waiting.begin(), waiting.end(),
                          [] (const Player* a, const Player* b) { return a->waitSeq < b->waitSeq; });

        const int numVoices = juce::jlimit (1, (int) kMaxVoices, client->getVoices());

        for (auto* p : waiting)
        {
            int slot = -1;

            for (int voice = 0; voice < numVoices; ++voice)
            {
                if (! used[(std::size_t) voice])
                {
                    slot = voice;
                    break;
                }
            }

            if (slot < 0)
                break;

            used[(std::size_t) slot] = true;
            grantVoice (*p, slot);
        }
    }

    void setWants (const juce::String& trackId, bool wants,
                   bool refreshVoices = true, te::AudioTrack* trackHint = nullptr)
    {
        // A frozen player cannot go live: its render is what everyone hears, and it takes no
        // voice slot. Its tap stays registered, so other players still hear it.
        if (wants && edit != nullptr)
        {
            if (trackHint != nullptr)
            {
                if (FreezeController::isFrozen (*trackHint))
                    wants = false;
            }
            else
            {
                for (auto* track : te::getAudioTracks (*edit))
                {
                    if (track != nullptr && track->itemID.toString() == trackId
                        && FreezeController::isFrozen (*track))
                    {
                        wants = false;
                        break;
                    }
                }
            }
        }

        auto& p = playerFor (trackId);

        if (wants && ! p.wants && p.waitSeq == 0)
            p.waitSeq = ++waitCounter;

        if (! wants)
            p.waitSeq = 0;

        p.wants = wants;
        if (refreshVoices)
            updateVoices();
    }

    //==========================================================================================
    void handleMessage (const juce::var& reply)
    {
        auto* object = reply.getDynamicObject();

        if (object == nullptr)
            return;

        const auto op = object->getProperty ("op").toString();
        const auto id = object->getProperty ("id").toString();

        if (! renders.empty() && id == renders.front().name())
        {
            if (op == "rendering" && renders.front().onProgress)
                renders.front().onProgress ((double) object->getProperty ("progress"));
            else if (op == "rendered")
                finishRender ({});
            else if (op == "error")
                finishRender (object->getProperty ("message").toString());

            return;
        }

        if (op != "embedded" && op != "error")
            return;

        auto it = pendingEmbeds.find (id);

        if (it == pendingEmbeds.end())
            return;

        auto callback = std::move (it->second);
        pendingEmbeds.erase (it);

        juce::Array<int> tokens;

        if (op == "embedded")
        {
            auto tokensVar = object->getProperty ("tokens");

            if (auto* array = tokensVar.getArray())
                for (const auto& token : *array)
                    tokens.add ((int) token);
        }

        if (callback)
            callback (tokens);
    }

    int queueRender (juce::DynamicObject::Ptr request, RenderProgress onProgress, RenderDone onDone)
    {
        Render render;
        render.id = ++renderCounter;
        render.request = request;
        render.onProgress = std::move (onProgress);
        render.onDone = std::move (onDone);
        renders.push_back (std::move (render));
        return renders.back().id;
    }

    /** The first render is over: the next one, or the players, get the engine. */
    void finishRender (const juce::String& error)
    {
        if (renders.empty())
            return;

        auto done = std::move (renders.front().onDone);
        renders.pop_front();
        updateVoices();

        if (done)
            done (error);
    }

    /** A pass being recorded, or a jam, keeps the engine: a render would cut the players off. */
    bool playersNeedTheEngine() const
    {
        return jam || (edit != nullptr && edit->getTransport().isRecording());
    }

    bool isRenderActive() const
    {
        return ! renders.empty() && ! playersNeedTheEngine();
    }

    void sendCancelRender (const Render& render)
    {
        if (! render.sent || client == nullptr)
            return;

        juce::DynamicObject::Ptr msg = new juce::DynamicObject();
        msg->setProperty ("op", "cancelRender");
        msg->setProperty ("id", render.name());
        client->sendControl (juce::var (msg.get()));
    }

    /** Sends the next render once the engine is ready, after every voice is let go. */
    void pumpRenders()
    {
        if (renders.empty())
            return;

        auto& next = renders.front();

        if (next.sent)
        {
            // A recording or a jam started meanwhile: the players get the engine now, and the
            // render starts over when they are done.
            if (playersNeedTheEngine())
            {
                sendCancelRender (next);
                next.sent = false;
                ++next.attempt;

                if (next.onProgress)
                    next.onProgress (0.0);

                updateVoices();
            }

            return;
        }

        if (state == State::stopped || state == State::notSetUp)
        {
            finishRender (message.isNotEmpty() ? message : juce::String ("Magenta is off."));
            return;
        }

        if (state != State::ready || client == nullptr || ! client->isPipeConnected() || playersNeedTheEngine())
            return;

        updateVoices();
        next.request->setProperty ("id", next.name());
        next.sent = client->sendControl (juce::var (next.request.get()));
    }

    void cancelRender (int id)
    {
        const auto found = std::find_if (renders.begin(), renders.end(),
                                         [id] (const Render& render) { return render.id == id; });

        if (found == renders.end())
            return;

        sendCancelRender (*found);
        renders.erase (found);
        updateVoices();
    }

    bool embedUnavailableNow() const
    {
        // A service the user stopped (or never started) keeps the old immediate failure.
        return client == nullptr && state == State::stopped && message.isEmpty();
    }

    bool trySendEmbed (QueuedEmbed& request)
    {
        if (client == nullptr || ! client->isPipeConnected())
            return false;

        const auto id = "embed-" + juce::String (++embedCounter);
        auto callback = std::move (request.onTokens);
        pendingEmbeds[id] = std::move (callback);
        bool sent = false;

        if (request.hasClip)
        {
            juce::DynamicObject::Ptr msg = new juce::DynamicObject();
            msg->setProperty ("op", "embed");
            msg->setProperty ("id", id);
            msg->setProperty ("text", request.text);
            msg->setProperty ("wav", request.clip.getFullPathName());
            msg->setProperty ("clipWeight", (double) juce::jlimit (0.0f, 1.0f, request.clipWeight));
            sent = client->sendControl (juce::var (msg.get()));
        }
        else
        {
            sent = client->requestEmbedText (id, request.text);
        }

        if (! sent)
        {
            auto it = pendingEmbeds.find (id);

            if (it != pendingEmbeds.end())
            {
                request.onTokens = std::move (it->second);
                pendingEmbeds.erase (it);
            }
        }

        return sent;
    }

    void queueOrSendEmbed (QueuedEmbed request)
    {
        if (embedUnavailableNow())
        {
            // An explicitly stopped service still answers empty at once (kept for existing
            // callers), but keeps the request so a later start fills in the real tokens.
            if (request.onTokens)
                request.onTokens ({});
            queuedEmbeds.push_back (std::move (request));
            return;
        }

        if (! trySendEmbed (request))
            queuedEmbeds.push_back (std::move (request));
    }

    void flushQueuedEmbeds()
    {
        if (state != State::ready || client == nullptr || ! client->isPipeConnected())
            return;

        while (! queuedEmbeds.empty())
        {
            if (! trySendEmbed (queuedEmbeds.front()))
                return;

            queuedEmbeds.pop_front();
        }
    }

    void failPendingEmbeds()
    {
        auto pending = std::move (pendingEmbeds);
        pendingEmbeds.clear();

        for (auto& entry : pending)
            if (entry.second)
                entry.second (juce::Array<int>());
    }

    void requestEmbed (const juce::String& text, std::function<void (juce::Array<int>)> onTokens)
    {
        juce::DynamicObject::Ptr record = new juce::DynamicObject();
        record->setProperty ("op", "embed");
        record->setProperty ("text", text);
        recordEmbedRequest (juce::var (record.get()));

        QueuedEmbed request;
        request.text = text;
        request.onTokens = std::move (onTokens);
        queueOrSendEmbed (std::move (request));
    }

    void requestEmbedStyle (const juce::String& text, const juce::File& clip, float clipWeight,
                            std::function<void (juce::Array<int>)> onTokens)
    {
        const bool hasClip = clip != juce::File{} && clip.getFullPathName().isNotEmpty();
        const float weight = juce::jlimit (0.0f, 1.0f, clipWeight);
        juce::DynamicObject::Ptr message = new juce::DynamicObject();
        message->setProperty ("op", "embed");
        message->setProperty ("text", text);

        if (hasClip)
        {
            message->setProperty ("wav", clip.getFullPathName());
            message->setProperty ("clipWeight", (double) weight);
        }

        recordEmbedRequest (juce::var (message.get()));

        QueuedEmbed request;
        request.text = text;
        request.clip = clip;
        request.hasClip = hasClip;
        request.clipWeight = weight;
        request.onTokens = std::move (onTokens);
        queueOrSendEmbed (std::move (request));
    }

    //==========================================================================================
    void stopClient()
    {
        failPendingEmbeds();
        launcher = nullptr;

        // One the engine was already rendering died with it; one still waiting keeps waiting
        // for the next start.
        if (! renders.empty() && renders.front().sent)
            finishRender ("Magenta stopped before it finished.");

        if (client != nullptr)
        {
            client->onMessage = {};
            client->stop();
            client.reset();
        }
    }

    void startNow()
    {
        auto newClient = std::make_unique<KomitesEngineClient> (juce::jlimit (1, (int) kMaxVoices, settings.voices));
        newClient->onMessage = [this] (const juce::var& message) { handleMessage (message); };

        std::unique_ptr<KomitesEngineClient::Launcher> newLauncher;

        if (launcherFactory)
            newLauncher = launcherFactory();

        launcher = newLauncher.get();

        juce::String error;

        if (! newClient->start (settings.toPaths(), error, std::move (newLauncher)))
        {
            launcher = nullptr;
            state = State::stopped;
            readySinceMs = 0;
            message = "Magenta did not start: " + error;
            return;
        }

        client = std::move (newClient);
        state = State::starting;
        readySinceMs = 0;
        message.clear();
        progress = 0.0f;
        everConnected = false;
        lastHeartbeat = 0;
        lastHeartbeatMs = nowMs();

        if (auto* block = client->getSharedBlockForTesting())
            lastHeartbeat = block->header.heartbeat.load (std::memory_order_acquire);
    }

    void handleCrash()
    {
        juce::String reason;

        if (client != nullptr)
            reason = client->getStatus().message.trim();

        detachAll();
        stopClient();
        everConnected = false;
        readySinceMs = 0;

        if (restartsMade >= 3)
        {
            restartsMade = 3;
            restartDueMs = 0;
            state = State::stopped;

            if (reason.isNotEmpty())
                message = "Magenta stopped three times: " + reason + ". Click to start it again.";
            else
                message = "Magenta stopped three times. Click to start it again.";

            return;
        }

        ++restartsMade;
        state = State::restarting;
        restartDueMs = nowMs() + (juce::int64) restartDelays[(std::size_t) restartsMade - 1];

        if (reason.isNotEmpty())
            message = "Magenta stopped: " + reason + ". It starts again.";
        else
            message = "Magenta stopped. It starts again.";
    }

    //==========================================================================================
    void syncPlugins()
    {
        if (edit == nullptr)
            return;

        const auto tracks = te::getAudioTracks (*edit);
        bool anyPlayer = false;

        for (auto* track : tracks)
            if (track != nullptr && KomitesController::isPlayerTrack (*track))
            {
                anyPlayer = true;
                break;
            }

        syncPlugins (tracks, anyPlayer);
    }

    void syncPlugins (const juce::Array<te::AudioTrack*>& tracks, bool anyPlayer)
    {
        if (edit == nullptr)
            return;

        for (auto* track : tracks)
        {
            if (track == nullptr)
                continue;

            auto& list = track->pluginList;
            const bool isPlayer = KomitesController::isPlayerTrack (*track);

            // Exactly one tap, last, on every other audio track while a player exists.
            auto taps = list.getPluginsOfType<KomitesTapPlugin>();

            for (int i = taps.size(); --i >= 1;)
                list.state.removeChild (taps[i]->state, nullptr);

            if (! isPlayer && anyPlayer)
            {
                if (taps.isEmpty())
                {
                    if (auto created = createPluginWithoutUndo (*edit, KomitesTapPlugin::xmlTypeName))
                        if (auto* plugin = dynamic_cast<KomitesTapPlugin*> (created.get()))
                            pinPlugin (list.state, plugin->state, true);
                }
                else
                {
                    pinPlugin (list.state, taps.getFirst()->state, true);
                }
            }
            else
            {
                taps = list.getPluginsOfType<KomitesTapPlugin>();

                for (auto* tap : taps)
                    list.state.removeChild (tap->state, nullptr);
            }

            if (! isPlayer)
                continue;

            auto* playerPlugin = list.findFirstPluginOfType<KomitesPlayerPlugin>();

            if (playerPlugin == nullptr)
            {
                if (auto created = createPluginWithoutUndo (*edit, KomitesPlayerPlugin::xmlTypeName))
                    if (auto* plugin = dynamic_cast<KomitesPlayerPlugin*> (created.get()))
                        pinPlugin (list.state, plugin->state, false);
            }
            else
            {
                pinPlugin (list.state, playerPlugin->state, false);
            }
        }
    }

    void updateFromEdit (const juce::Array<te::AudioTrack*>& tracks, bool anyPlayer)
    {
        if (edit == nullptr || project == nullptr)
            return;

        syncPlugins (tracks, anyPlayer);

        const auto& transport = edit->getTransport();

        if (jam && transport.isPlaying())
            owner->setJam (false);

        if (! anyPlayer && players.empty())
        {
            if (! sources.empty())
            {
                for (auto it = sources.begin(); it != sources.end();)
                {
                    if (auto feedIt = inputFeeds.find (it->first); feedIt != inputFeeds.end())
                    {
                        auto& feed = feedIt->second;
                        if (feed.consumer != nullptr)
                            feed.consumer->setSourceId (-1);
                        hub->setInputFeed (it->second, false);
                        detachInputFeed (feed);
                        if (feed.consumer != nullptr)
                            retiredConsumers.push_back (std::move (feed.consumer));
                        inputFeeds.erase (feedIt);
                    }
                    else
                    {
                        hub->setInputFeed (it->second, false);
                    }
                    hub->removeSource (it->second);
                    it = sources.erase (it);
                }
            }
            return;
        }

        KomitesListenHub::LoopRange loop;
        loop.looping = transport.looping.get();

        const auto range = transport.getLoopRange();
        loop.start = (std::int64_t) std::llround (range.getStart().inSeconds() * deviceRate);
        loop.end = (std::int64_t) std::llround (range.getEnd().inSeconds() * deviceRate);
        hub->setLoop (loop);

        const auto guideFingerprint = chordGuideFingerprint (*edit, loop, deviceRate);

        if (! hasChordGuideFingerprint || guideFingerprint != lastChordGuideFingerprint)
        {
            lastChordGuideFingerprint = guideFingerprint;
            hasChordGuideFingerprint = true;
            chordGuide = buildChordGuideTimeline (*edit, deviceRate);

            for (auto& entry : players)
                if (entry.second.core != nullptr)
                    entry.second.core->setChordGuide (chordGuide);
        }

        if (const auto fingerprint = beatGuideFingerprint (*edit, deviceRate); fingerprint != lastBeatGuideFingerprint)
        {
            lastBeatGuideFingerprint = fingerprint;
            beatGuide = buildBeatGuideTimeline (*edit, deviceRate);

            for (auto& entry : players)
                if (entry.second.core != nullptr)
                    entry.second.core->setBeatGuide (beatGuide);
        }

        std::int64_t rtSamples = 0;

        if (auto* device = engine.getDeviceManager().deviceManager.getCurrentAudioDevice())
            rtSamples = (std::int64_t) device->getInputLatencyInSamples()
                      + (std::int64_t) device->getOutputLatencyInSamples();

        // What is heard has come through the effects, so what is played along is later by that too.
        if (auto* context = transport.getCurrentPlaybackContext())
            rtSamples += context->getLatencySamples();

        for (auto& entry : players)
            if (entry.second.core != nullptr)
                entry.second.core->setRtSamples (rtSamples);

        std::set<juce::String> trackIds;

        for (auto* track : tracks)
        {
            if (track == nullptr)
                continue;

            trackIds.insert (track->itemID.toString());
        }

        if (anyPlayer && autoStartAllowed && ! autoStartedForEdit)
        {
            autoStartedForEdit = true;

            if (client == nullptr && (state == State::stopped || state == State::notSetUp))
                owner->ensureStarted();
        }

        for (auto it = players.begin(); it != players.end();)
        {
            if (trackIds.find (it->first) == trackIds.end())
            {
                releaseVoice (it->second);
                it = players.erase (it);
            }
            else
            {
                ++it;
            }
        }

        for (auto it = sources.begin(); it != sources.end();)
        {
            if (trackIds.find (it->first) == trackIds.end())
            {
                if (auto feedIt = inputFeeds.find (it->first); feedIt != inputFeeds.end())
                {
                    auto& feed = feedIt->second;

                    if (feed.consumer != nullptr)
                        feed.consumer->setSourceId (-1);

                    hub->setInputFeed (it->second, false);
                    detachInputFeed (feed);

                    if (feed.consumer != nullptr)
                        retiredConsumers.push_back (std::move (feed.consumer));

                    inputFeeds.erase (feedIt);
                }
                else
                {
                    hub->setInputFeed (it->second, false);
                }

                hub->removeSource (it->second);
                it = sources.erase (it);
            }
            else
            {
                ++it;
            }
        }

        for (auto* track : tracks)
        {
            if (track == nullptr)
                continue;

            const auto trackId = track->itemID.toString();

            if (KomitesController::isPlayerTrack (*track))
            {
                setWants (trackId, project->isTrackArmed (*track) || project->isTrackMonitoring (*track),
                          false, track);
            }
            else if (anyPlayer)
            {
                const auto sourceId = sourceFor (trackId);

                if (ProjectController::isMidiTrack (*track))
                {
                    hub->setSourceLive (sourceId, project->isTrackMonitoring (*track));
                }
                else
                {
                    te::InputDeviceInstance* wave = nullptr;

                    for (auto* instance : edit->getAllInputDevices())
                    {
                        if (instance == nullptr || isMusicalTypingDevice (instance->getInputDevice()))
                            continue;

                        if (instance->getInputDevice().getDeviceType() != te::InputDevice::waveDevice)
                            continue;

                        if (! te::isOnTargetTrack (*instance, *track, 0))
                            continue;

                        wave = instance;
                        break;
                    }

                    const bool kantusMonitors = project->isTrackMonitoring (*track)
                                                || (wave != nullptr
                                                    && wave->getInputDevice().getMonitorMode()
                                                           != te::InputDevice::MonitorMode::off);
                    const bool feed = shouldFeedRawInput (settings.hardwareMonitoring,
                                                          project->isTrackArmed (*track),
                                                          kantusMonitors, wave != nullptr);

                    hub->setSourceLive (sourceId,
                                        project->isTrackMonitoring (*track) || feed);
                    hub->setInputFeed (sourceId, feed);

                    auto& inputFeed = inputFeeds[trackId];

                    if (inputFeed.consumer == nullptr)
                        inputFeed.consumer = std::make_unique<KomitesInputConsumer> (hub, engine);

                    inputFeed.consumer->setSourceId (sourceId);
                    te::InputDeviceInstance* wanted = feed ? wave : nullptr;

                    if (wanted != inputFeed.attachedTo)
                    {
                        detachInputFeed (inputFeed);

                        if (wanted != nullptr)
                        {
                            wanted->addConsumer (inputFeed.consumer.get());
                            inputFeed.attachedTo = wanted;
                            inputFeed.lastAttachMs = juce::Time::getMillisecondCounter();
                        }
                    }
                    else if (wanted != nullptr)
                    {
                        const auto now = juce::Time::getMillisecondCounter();

                        if (now - hub->lastInputPushMs (sourceId) > 500u
                            && now - inputFeed.lastAttachMs > 500u)
                        {
                            wanted->addConsumer (inputFeed.consumer.get());
                            inputFeed.lastAttachMs = now;
                        }
                    }
                }
            }
        }

        // Each player's selection, sent to its core only when it changed: setSources double-
        // buffers, so calling it every tick would rewrite the buffer the audio thread is reading.
        juce::Array<te::AudioTrack*> trackArray;

        for (auto* track : tracks)
            trackArray.add (track);

        for (auto* track : tracks)
        {
            if (track == nullptr || ! KomitesController::isPlayerTrack (*track))
                continue;

            const auto trackId = track->itemID.toString();
            auto& player = playerFor (trackId);
            auto key = selectionFor (*track, trackArray);
            auto known = selections.find (trackId);

            if (known != selections.end() && known->second == key)
                continue;

            KomitesPlayerCore::Selection selection;
            selection.count = (int) key.ids.size();

            for (int i = 0; i < selection.count; ++i)
            {
                selection.ids[(std::size_t) i] = key.ids[(std::size_t) i];
                selection.gains[(std::size_t) i] = 1.0f;
            }

            if (player.core != nullptr)
                player.core->setSources (selection);

            selections[trackId] = std::move (key);
        }

        for (auto it = selections.begin(); it != selections.end();)
            it = players.count (it->first) == 0 ? selections.erase (it) : std::next (it);

        updateVoices();
    }

    //==========================================================================================
    /** An untimed set carries the player's own style and Tacet. While the playhead is in a
        section or lap with its own style or Tacet, send that instead, so turning a knob there
        doesn't undo the section until its next boundary. */
    juce::var withEffectiveStyle (const juce::String& trackId, const juce::var& message)
    {
        auto* source = message.getDynamicObject();
        auto it = players.find (trackId);

        if (edit == nullptr || source == nullptr || it == players.end() || it->second.core == nullptr)
            return message;

        te::AudioTrack* track = nullptr;

        for (auto* candidate : te::getAudioTracks (*edit))
            if (candidate->itemID.toString() == trackId)
                track = candidate;

        if (track == nullptr)
            return message;

        const auto tree = track->state.getChildWithName (KomitesController::kStateNode);

        if (! tree.isValid())
            return message;

        const auto state = KomitesController::PlayerState::fromValueTree (tree);

        if (state.sections.isEmpty() && state.lapStyles.isEmpty())
            return message;

        const auto clock = it->second.core->getFrameClock();

        if (! clock.playing || clock.blockTimeline == KomitesListenHub::kNoTimeline)
            return message;

        const auto rate = clock.deviceRate > 0.0 ? clock.deviceRate : deviceRate;
        const auto beat = te::toBeats (te::TimePosition::fromSeconds ((double) clock.blockTimeline / rate),
                                       edit->tempoSequence).inBeats();
        const auto effective = KomitesController::effectiveStyleAt (
            state, MarkerController::getSectionMarkers (*edit), beat, hub->getLoop().looping, clock.lap);

        if (effective.from == KomitesController::EffectiveStyle::From::player)
            return message;

        juce::DynamicObject::Ptr copy = source->clone().release();

        if (effective.tokens.size() == 12)
        {
            juce::Array<juce::var> tokens;

            for (const auto token : effective.tokens)
                tokens.add (token);

            juce::DynamicObject::Ptr style = new juce::DynamicObject();
            style->setProperty ("tokens", juce::var (tokens));
            copy->setProperty ("style", juce::var (style.get()));
        }

        copy->setProperty ("tacet", effective.tacet);
        return juce::var (copy.get());
    }

    void sendSectionSet (Player& p, const KomitesPlayerCore::FrameClock& clock,
                         std::int64_t frame, const KomitesController::EffectiveStyle& style,
                         SectionSendState& sent, float baseVariation)
    {
        if (style.tokens.size() != 12)
            return; // not embedded yet; the next tick sees the tokens

        if (frame < 0)
            frame = 0;

        if (! sent.frames.insert (frame).second)
            return;

        const auto at = frame - (std::int64_t) kControlLeadFrames;
        const bool late = at <= clock.newestFrame;

        juce::DynamicObject::Ptr object = new juce::DynamicObject();
        object->setProperty ("op", "set");
        object->setProperty ("at", late ? -1 : (int) at);
        object->setProperty ("epoch", (int) clock.epoch);

        juce::Array<juce::var> tokens;

        for (const auto token : style.tokens)
            tokens.add (token);

        object->setProperty ("tokens", juce::var (tokens));
        object->setProperty ("tacet", style.tacet);
        object->setProperty ("temperature",
                             (double) KomitesController::variationForEnergy (baseVariation, style.energy));

        if (! sendSet (juce::var (object.get()), p.voice))
        {
            sent.frames.erase (frame);
            return;
        }

        if (late && p.core != nullptr)
            p.core->noteLateSectionChange();
    }

    /** Walks the next 3 s of playback from every live player's newest block and sends the style
        (or silence) of each section start and end, of every cycle start, and of the current
        position when it is already inside a section. */
    void scheduleSections (const juce::Array<te::AudioTrack*>& tracks)
    {
        if (edit == nullptr)
            return;

        const auto loop = hub->getLoop();
        const bool anyLive = std::any_of (players.begin(), players.end(), [] (const auto& entry) {
            return entry.second.voice >= 0 && entry.second.state == PlayerLiveState::live
                   && entry.second.core != nullptr;
        });

        if (! anyLive)
            return;

        const auto markers = MarkerController::getSectionMarkers (*edit);

        for (auto& entry : players)
        {
            auto& p = entry.second;

            if (p.voice < 0 || p.state != PlayerLiveState::live || p.core == nullptr)
                continue;

            te::AudioTrack* track = nullptr;

            for (auto* candidate : tracks)
            {
                if (candidate != nullptr && candidate->itemID.toString() == entry.first)
                {
                    track = candidate;
                    break;
                }
            }

            if (track == nullptr)
                continue;

            const auto tree = track->state.getChildWithName (KomitesController::kStateNode);

            if (! tree.isValid())
                continue;

            const auto state = KomitesController::PlayerState::fromValueTree (tree);
            bool hasNonMedEnergy = false;

            for (const auto& marker : markers)
            {
                if (KomitesController::energyAt (state, marker) != 1)
                {
                    hasNonMedEnergy = true;
                    break;
                }
            }

            if (state.sections.isEmpty() && state.lapStyles.isEmpty() && ! hasNonMedEnergy)
            {
                if (p.trimActive)
                {
                    p.core->setSectionTrim (SectionTrimTimeline {});
                    p.trimActive = false;
                }

                if (sectionSends.erase (p.voice) > 0)
                    sendClearTimed (p.voice);

                continue;
            }

            const auto clock = p.core->getFrameClock();
            auto& sent = sectionSends[p.voice];
            const auto fingerprint = sectionsFingerprint (*edit, state, markers);
            const bool hadFingerprint = sent.hasFingerprint;
            const bool fingerprintChanged = hadFingerprint && sent.fingerprint != fingerprint;
            const bool sendTrim = ! hadFingerprint || fingerprintChanged;

            if (sent.epoch != clock.epoch || fingerprintChanged)
            {
                if (fingerprintChanged)
                    sendClearTimed (p.voice);

                sent.epoch = clock.epoch;
                sent.hasFingerprint = true;
                sent.fingerprint = fingerprint;
                sent.sawCurrent = false;
                sent.frames.clear();
            }
            else if (! sent.hasFingerprint)
            {
                sent.hasFingerprint = true;
                sent.fingerprint = fingerprint;
            }

            if (sendTrim)
            {
                const auto trimRate = clock.deviceRate > 0.0 ? clock.deviceRate : deviceRate;
                const auto trim = buildSectionTrimTimeline (*edit, state, markers, trimRate);
                p.core->setSectionTrim (trim);
                p.trimActive = trim.count > 0;
            }

            if (! clock.playing || clock.blockTimeline == KomitesListenHub::kNoTimeline)
                continue;

            const auto rate = clock.deviceRate > 0.0 ? clock.deviceRate : deviceRate;
            const auto frameSamples = std::max (1, (int) std::llround (rate / 25.0));
            const auto cycling = loop.looping;

            auto beatAtSample = [this, rate] (std::int64_t sample)
            {
                return te::toBeats (te::TimePosition::fromSeconds ((double) sample / rate),
                                     edit->tempoSequence).inBeats();
            };

            auto sampleAtBeat = [this, rate] (double beat)
            {
                return (std::int64_t) std::llround (
                    edit->tempoSequence.toTime (te::BeatPosition::fromBeats (beat)).inSeconds() * rate);
            };

            auto frameOf = [&clock, frameSamples] (std::int64_t sample)
            {
                return (sample - clock.origin) / frameSamples;
            };

            const auto currentBeat = beatAtSample (clock.blockTimeline);
            auto previous = KomitesController::effectiveStyleAt (state, markers, currentBeat,
                                                                 cycling, clock.lap);

            if (! sent.sawCurrent)
            {
                sent.sawCurrent = true;

                if (previous.from != KomitesController::EffectiveStyle::From::player
                    || previous.energy != 1)
                    sendSectionSet (p, clock, frameOf (clock.blockStream), previous, sent,
                                    state.variation);
            }

            const auto windowEnd = clock.blockStream + (std::int64_t) std::llround (rate * 3.0);
            auto stream = clock.blockStream;
            auto timeline = clock.blockTimeline;
            auto lap = clock.lap;

            while (stream < windowEnd)
            {
                const bool reachesLoopEnd = loop.looping && loop.end > loop.start
                                            && timeline < loop.end;
                const auto segmentEnd = reachesLoopEnd ? loop.end
                                                      : std::numeric_limits<std::int64_t>::max();

                std::vector<std::int64_t> boundaries;

                for (const auto& marker : markers)
                {
                    const auto start = sampleAtBeat (marker.startBeat);
                    const auto end = sampleAtBeat (marker.startBeat + marker.lengthBeats);

                    for (const auto boundary : { start, end })
                        if (boundary > timeline && boundary <= segmentEnd
                            && stream + (boundary - timeline) < windowEnd)
                            boundaries.push_back (boundary);
                }

                std::sort (boundaries.begin(), boundaries.end());
                boundaries.erase (std::unique (boundaries.begin(), boundaries.end()),
                                  boundaries.end());

                for (const auto boundary : boundaries)
                {
                    const auto boundaryStream = stream + (boundary - timeline);
                    auto style = KomitesController::effectiveStyleAt (state, markers,
                                                                     beatAtSample (boundary),
                                                                     cycling, lap);

                    if (! sameEffectiveStyle (previous, style))
                        sendSectionSet (p, clock, frameOf (boundaryStream), style, sent,
                                        state.variation);

                    previous = style;
                }

                if (! reachesLoopEnd)
                    break;

                stream += loop.end - timeline;

                if (stream >= windowEnd)
                    break;

                timeline = loop.start;
                ++lap;

                auto style = KomitesController::effectiveStyleAt (state, markers,
                                                                 beatAtSample (loop.start),
                                                                 cycling, lap);

                if (! sameEffectiveStyle (previous, style))
                    sendSectionSet (p, clock, frameOf (stream), style, sent, state.variation);

                previous = style;
            }
        }
    }

    //==========================================================================================
    void tick()
    {
        const auto now = nowMs();

        if (client != nullptr)
        {
            const auto status = client->getStatus();
            progress = status.progress;

            if (state == State::starting && status.state == kStateReady)
            {
                state = State::ready;
                message.clear();
                readySinceMs = now;
                updateVoices();
                flushQueuedEmbeds();
            }
            else if (state == State::ready)
            {
                if (readySinceMs != 0 && now - readySinceMs >= readyStableMs)
                {
                    restartsMade = 0;
                    readySinceMs = 0;
                }

                if (! queuedEmbeds.empty())
                    flushQueuedEmbeds();
            }

            std::uint64_t heartbeat = lastHeartbeat;
            std::uint32_t engineState = kStateStarting;

            if (auto* block = client->getSharedBlockForTesting())
            {
                heartbeat = block->header.heartbeat.load (std::memory_order_acquire);
                engineState = block->header.engineState.load (std::memory_order_acquire);
            }

            if (heartbeat != lastHeartbeat)
            {
                lastHeartbeat = heartbeat;
                lastHeartbeatMs = now;
            }

            const bool connected = client->isPipeConnected();

            if (connected)
                everConnected = true;

            bool crashed = false;

            if (launcher != nullptr && ! launcher->isRunning())
                crashed = true;

            if (status.state == kStateFailed || engineState == kStateFailed)
                crashed = true;

            if (everConnected && ! connected)
                crashed = true;

            // A render's first compile can hold the engine's threads up for over a second, more
            // on a busy PC. No player is live then, and a dead process is still seen at once.
            // A start is worse: Python says nothing until it has read itself from the disk, and
            // loading PyTorch and the model holds its threads up again. A restart would only
            // begin that anew, so a start gets a minute of silence.
            const bool rendering = ! renders.empty() && renders.front().sent;
            const int patienceMs = state == State::starting ? 60000 : rendering ? 15000 : 2000;

            if (! crashed && (state == State::starting || state == State::ready)
                && now - lastHeartbeatMs > patienceMs)
                crashed = true;

            if (crashed)
                handleCrash();
        }

        if (state == State::restarting && restartDueMs != 0 && now >= restartDueMs)
        {
            restartDueMs = 0;
            startNow();
        }

        pumpRenders();

        if (edit != nullptr)
        {
            const auto tracks = te::getAudioTracks (*edit);
            bool anyPlayer = false;

            for (auto* track : tracks)
                if (track != nullptr && KomitesController::isPlayerTrack (*track))
                {
                    anyPlayer = true;
                    break;
                }

            updateFromEdit (tracks, anyPlayer);

            if (state == State::ready && ! players.empty())
                scheduleSections (tracks);
        }
    }
};

//==============================================================================
KomitesEngineService::KomitesEngineService (te::Engine& engine, juce::File settingsFile)
    : impl (std::make_unique<Impl> (*this, engine, std::move (settingsFile)))
{
    {
        const juce::ScopedLock lock (registryLock());
        registry()[&engine].push_back (this);
    }

    startTimer (50);
}

KomitesEngineService::~KomitesEngineService()
{
    stopTimer();
    impl->detachInputConsumersForShutdown();

    {
        const juce::ScopedLock lock (registryLock());
        auto& map = registry();
        auto it = map.find (&impl->engine);

        if (it != map.end())
        {
            auto& services = it->second;
            services.erase (std::remove (services.begin(), services.end(), this), services.end());

            if (services.empty())
                map.erase (it);
        }
    }

    impl->detachAll();
    impl->stopClient();
}

KomitesEngineService* KomitesEngineService::forEngine (te::Engine& engine)
{
    const juce::ScopedLock lock (registryLock());
    auto& map = registry();
    auto it = map.find (&engine);

    if (it == map.end() || it->second.empty())
        return nullptr;

    return it->second.back();
}

void KomitesEngineService::setEdit (te::Edit& newEdit, ProjectController& project)
{
    if (impl->edit != &newEdit)
    {
        for (auto& entry : impl->players)
            if (entry.second.voice >= 0)
                impl->releaseVoice (entry.second);

        // The old edit (and its input instances) is already destroyed here: forget attachedTo
        // without calling it, and retire the consumers rather than freeing them.
        for (auto& entry : impl->inputFeeds)
        {
            auto& feed = entry.second;
            feed.attachedTo = nullptr;

            if (feed.consumer != nullptr)
            {
                feed.consumer->setSourceId (-1);
                impl->retiredConsumers.push_back (std::move (feed.consumer));
            }
        }

        impl->inputFeeds.clear();

        for (auto& entry : impl->sources)
        {
            impl->hub->setInputFeed (entry.second, false);
            impl->hub->removeSource (entry.second);
        }

        impl->sources.clear();
        impl->players.clear();
        impl->selections.clear();
        impl->chordGuide = ChordGuideTimeline {};
        impl->lastChordGuideFingerprint.clear();
        impl->hasChordGuideFingerprint = false;
        impl->beatGuide.count = 0;
        impl->lastBeatGuideFingerprint.clear();
    }

    if (impl->edit != &newEdit)
        impl->autoStartedForEdit = false;

    impl->edit = &newEdit;
    impl->project = &project;
}

void KomitesEngineService::allowAutoStart()
{
    impl->autoStartAllowed = true;

    if (impl->settings.startAtLaunch)
        ensureStarted();
}

void KomitesEngineService::setJam (bool on)
{
    impl->jam = on;
    impl->hub->setJam (on);
}

bool KomitesEngineService::isJam() const
{
    return impl->jam;
}

void KomitesEngineService::setDeviceFormat (double sampleRate, int maxBlockSize)
{
    // The device manager reports every change (buffer size too) while audio may be running, so
    // nothing the audio thread uses is reallocated in place: block sizes within the cores'
    // capacity need nothing, and a new rate builds fresh cores that the plugins pick up when
    // Tracktion re-initialises them (they keep the old core alive until then).
    const double rate = sampleRate > 0.0 ? sampleRate : 48000.0;
    const int block = maxBlockSize > 0 ? maxBlockSize : 512;
    const bool rateChanged = (int) std::llround (rate) != impl->preparedRate;
    const bool blockTooBig = block > juce::jmax (impl->preparedBlock, Impl::kCoreBlockCapacity);

    impl->deviceRate = rate;
    impl->blockSize = block;

    if (! rateChanged && ! blockTooBig && impl->preparedRate != 0)
        return;

    impl->preparedRate = (int) std::llround (rate);
    impl->preparedBlock = juce::jmax (block, Impl::kCoreBlockCapacity);

    if (rateChanged)
        impl->hub->setSampleRate (rate);

    if (impl->edit != nullptr)
    {
        impl->chordGuide = buildChordGuideTimeline (*impl->edit, rate);
        impl->lastChordGuideFingerprint.clear();
        impl->hasChordGuideFingerprint = false;
        impl->beatGuide = buildBeatGuideTimeline (*impl->edit, rate);
        impl->lastBeatGuideFingerprint.clear();
    }

    for (auto& entry : impl->players)
    {
        auto& player = entry.second;

        if (player.voice >= 0)
            impl->releaseVoice (player);

        player.core = impl->makeCore (entry.first, &player.trimActive);
    }

    impl->selections.clear(); // the fresh cores need their selections again

    if (impl->edit != nullptr)
    {
        const te::PluginInitialisationInfo info { te::TimePosition(), rate, block };

        for (auto* track : te::getAudioTracks (*impl->edit))
        {
            if (track == nullptr)
                continue;

            if (KomitesController::isPlayerTrack (*track))
            {
                if (auto* plugin = track->pluginList.findFirstPluginOfType<KomitesPlayerPlugin>())
                    plugin->initialise (info); // picks up the service's fresh core now
            }

            for (auto* tap : track->pluginList.getPluginsOfType<KomitesTapPlugin>())
                tap->initialise (info);
        }
    }

    impl->updateVoices();
}

const KomitesEngineService::Settings& KomitesEngineService::getSettings() const noexcept
{
    return impl->settings;
}

void KomitesEngineService::setSettings (const Settings& newSettings)
{
    const auto oldPaths = impl->settings.toPaths();
    const int oldVoices = juce::jlimit (1, (int) kMaxVoices, impl->settings.voices);

    impl->settings = newSettings;
    impl->settings.voices = juce::jlimit (1, (int) kMaxVoices, impl->settings.voices);
    impl->settings.rows = juce::jlimit (1, 2, impl->settings.rows);
    impl->settings.save (impl->settingsFile);

    for (auto& entry : impl->players)
        if (entry.second.core != nullptr)
            entry.second.core->setAutoLevel (impl->settings.evenOutLevel);

    const bool changed = oldVoices != impl->settings.voices
                      || ! samePaths (oldPaths, impl->settings.toPaths());

    if (changed && impl->client != nullptr
        && impl->state != State::stopped && impl->state != State::notSetUp)
    {
        impl->detachAll();
        impl->stopClient();
        impl->state = State::stopped;
        impl->restartDueMs = 0;
        ensureStarted();
        return;
    }

    if (impl->state == State::notSetUp)
    {
        juce::String missing;

        if (impl->settings.isComplete (missing))
            ensureStarted();
        else
            impl->message = "Not set up: " + missing + " is missing.";
    }
}

bool KomitesEngineService::shouldFeedRawInput (bool hardwareMonitoring, bool armed,
                                               bool kantusMonitors, bool hasWaveInput) noexcept
{
    return hardwareMonitoring && armed && ! kantusMonitors && hasWaveInput;
}

void KomitesEngineService::ensureStarted()
{
    if (impl->client != nullptr
        && (impl->state == State::starting
            || impl->state == State::ready
            || impl->state == State::restarting))
        return;

    juce::String missing;

    if (! impl->settings.isComplete (missing))
    {
        impl->state = State::notSetUp;
        impl->message = "Not set up: " + missing + " is missing.";
        return;
    }

    impl->startNow();
}

bool KomitesEngineService::canStart() const
{
    juce::String missing;
    return impl->client != nullptr || (impl->autoStartAllowed && impl->settings.isComplete (missing));
}

void KomitesEngineService::retry()
{
    impl->restartsMade = 0;
    impl->restartDueMs = 0;
    impl->detachAll();
    impl->stopClient();
    impl->state = State::stopped;
    impl->message.clear();
    ensureStarted();
}

void KomitesEngineService::stopEngine()
{
    impl->autoStartedForEdit = true; // a user stop holds auto start off until another project
    impl->restartDueMs = 0;
    impl->restartsMade = 0;
    impl->detachAll();
    impl->stopClient();
    impl->state = State::stopped;
    impl->message.clear();
}

KomitesEngineService::Status KomitesEngineService::getStatus() const
{
    if (impl->statusOverride.has_value())
        return *impl->statusOverride;

    Status status;
    status.state = impl->state;
    status.restartsUsed = impl->restartsMade;
    status.message = impl->message;

    if (impl->client != nullptr)
    {
        const auto clientStatus = impl->client->getStatus();
        status.progress = clientStatus.progress;
        status.frameMs = clientStatus.frameMs;
        status.p95FrameMs = clientStatus.p95FrameMs;
        status.vramBytes = clientStatus.vramBytes;

        if (status.message.isEmpty())
            status.message = clientStatus.message;
    }

    for (const auto& entry : impl->players)
        if (entry.second.core != nullptr)
            status.lateFrames += entry.second.core->getCounters().lateFrames.load();

    if (impl->state == State::restarting && impl->restartDueMs != 0)
        status.retryInSeconds = juce::jmax (0.0, (double) (impl->restartDueMs - nowMs()) / 1000.0);

    return status;
}

KomitesEngineClient* KomitesEngineService::getClient() noexcept { return impl->client.get(); }
std::shared_ptr<KomitesListenHub> KomitesEngineService::getHub() const { return impl->hub; }

std::shared_ptr<KomitesPlayerCore> KomitesEngineService::coreForTrack (const juce::String& trackId)
{
    return impl->playerFor (trackId).core;
}

KomitesListenHub::SourceId KomitesEngineService::sourceForTrack (const juce::String& trackId)
{
    return impl->sourceFor (trackId);
}

void KomitesEngineService::setWantsLive (const juce::String& trackId, bool wants)
{
    impl->setWants (trackId, wants);
}

KomitesEngineService::PlayerLiveState KomitesEngineService::getLiveState (const juce::String& trackId) const
{
    if (auto forced = impl->liveStateOverrides.find (trackId); forced != impl->liveStateOverrides.end())
        return forced->second;

    auto it = impl->players.find (trackId);
    return it != impl->players.end() ? it->second.state : PlayerLiveState::off;
}

int KomitesEngineService::getVoiceOf (const juce::String& trackId) const
{
    auto it = impl->players.find (trackId);
    return it != impl->players.end() ? it->second.voice : -1;
}

bool KomitesEngineService::sendControls (const juce::String& trackId, const juce::var& setMessage)
{
    auto& player = impl->playerFor (trackId);
    player.lastControls = setMessage;
    player.hasControls = true;

    if (player.voice < 0 || impl->client == nullptr)
        return false;

    return impl->sendSet (impl->withEffectiveStyle (trackId, setMessage), player.voice);
}

bool KomitesEngineService::freshStart (const juce::String& trackId)
{
    auto it = impl->players.find (trackId);

    if (it == impl->players.end() || it->second.core == nullptr || it->second.state != PlayerLiveState::live)
        return false;

    it->second.core->requestFreshStart();
    return true;
}

void KomitesEngineService::setStatusOverrideForScreenshot (std::optional<Status> status)
{
    impl->statusOverride = std::move (status);
}

void KomitesEngineService::setLiveStateOverrideForScreenshot (const juce::String& trackId, PlayerLiveState state)
{
    impl->liveStateOverrides[trackId] = state;
}

void KomitesEngineService::embedText (const juce::String& text,
                                      std::function<void (juce::Array<int>)> onTokens)
{
    impl->requestEmbed (text, std::move (onTokens));
}

void KomitesEngineService::embedStyle (const juce::String& text, const juce::File& clip,
                                       float clipWeight,
                                       std::function<void (juce::Array<int>)> onTokens)
{
    impl->requestEmbedStyle (text, clip, clipWeight, std::move (onTokens));
}

int KomitesEngineService::startImitation (const Imitation& job, RenderProgress onProgress, RenderDone onDone)
{
    ensureStarted();

    juce::DynamicObject::Ptr msg = new juce::DynamicObject();
    msg->setProperty ("op", "imitate");
    msg->setProperty ("in", job.recording.getFullPathName());
    msg->setProperty ("out", job.result.getFullPathName());

    if (! job.hits.empty())
    {
        juce::Array<juce::var> hits;

        for (const auto& hit : job.hits)
            hits.add (juce::Array<juce::var> { hit.seconds, hit.note, hit.velocity });

        msg->setProperty ("hits", juce::var (hits));
    }

    msg->setProperty ("text", job.prompt);
    msg->setProperty ("role", job.role);
    msg->setProperty ("cfgStyle", (double) job.styleAmount);
    msg->setProperty ("seed", job.seed);
    juce::Array<juce::var> pull;

    for (const auto level : job.pull)
        pull.add ((double) level);

    msg->setProperty ("pull", juce::var (pull));

    const auto id = impl->queueRender (msg, std::move (onProgress), std::move (onDone));
    impl->updateVoices();
    return id;
}

int KomitesEngineService::startWriting (const Writing& job, RenderProgress onProgress, RenderDone onDone)
{
    ensureStarted();

    juce::DynamicObject::Ptr msg = new juce::DynamicObject();
    msg->setProperty ("op", "write");
    msg->setProperty ("in", job.heard.getFullPathName());
    msg->setProperty ("out", job.result.getFullPathName());
    msg->setProperty ("set", job.controls);
    msg->setProperty ("changes", juce::var (job.changes));

    const auto id = impl->queueRender (msg, std::move (onProgress), std::move (onDone));
    impl->updateVoices();
    return id;
}

void KomitesEngineService::cancelRender (int id) { impl->cancelRender (id); }

bool KomitesEngineService::isRendering() const { return ! impl->renders.empty(); }

bool KomitesEngineService::isRenderWaitingForPlayers() const
{
    return ! impl->renders.empty() && ! impl->isRenderActive();
}

juce::Array<juce::var> KomitesEngineService::getEmbedRequestsForTesting() const
{
    return impl->embedRequests;
}

int KomitesEngineService::getEmbedRequestCountForTesting() const
{
    return impl->embedRequestCount;
}

void KomitesEngineService::syncEditPlugins() { impl->syncPlugins(); }

bool KomitesEngineService::startWithChannelsOnlyForTesting (juce::String& error)
{
    impl->detachAll();
    impl->stopClient();

    auto newClient = std::make_unique<KomitesEngineClient> (juce::jlimit (1, (int) kMaxVoices, impl->settings.voices));
    newClient->onMessage = [this] (const juce::var& message) { impl->handleMessage (message); };

    if (! newClient->openChannelsOnly (error))
    {
        impl->state = State::stopped;
        impl->message = "Magenta could not connect: " + error;
        return false;
    }

    impl->client = std::move (newClient);
    impl->launcher = nullptr;
    impl->state = State::starting;
    impl->message.clear();
    impl->progress = 0.0f;
    impl->everConnected = false;
    impl->lastHeartbeat = 0;
    impl->lastHeartbeatMs = nowMs();

    if (auto* block = impl->client->getSharedBlockForTesting())
        impl->lastHeartbeat = block->header.heartbeat.load (std::memory_order_acquire);

    return true;
}

void KomitesEngineService::tickForTesting() { impl->tick(); }

void KomitesEngineService::setLauncherFactoryForTesting (
    std::function<std::unique_ptr<KomitesEngineClient::Launcher>()> factory)
{
    impl->launcherFactory = std::move (factory);
}

void KomitesEngineService::setRestartDelaysForTesting (int firstMs, int secondMs, int thirdMs)
{
    impl->restartDelays = { juce::jmax (0, firstMs), juce::jmax (0, secondMs), juce::jmax (0, thirdMs) };
}

void KomitesEngineService::setReadyStableDelayForTesting (int ms)
{
    impl->readyStableMs = juce::jmax (0, ms);
}

juce::String KomitesEngineService::sectionsFingerprintForTesting (
    const te::Edit& edit, const KomitesController::PlayerState& state)
{
    return sectionsFingerprint (edit, state, MarkerController::getSectionMarkers (edit));
}

int KomitesEngineService::chordGuideSegmentCountForTesting() const
{
    return impl->chordGuide.count;
}

juce::var KomitesEngineService::lastSentControlForTesting() const { return impl->lastSentControl; }

std::vector<KomitesListenHub::SourceId> KomitesEngineService::selectedSourcesForTesting (const juce::String& trackId) const
{
    auto it = impl->selections.find (trackId);
    return it != impl->selections.end() ? it->second.ids : std::vector<KomitesListenHub::SourceId> {};
}

void KomitesEngineService::timerCallback() { impl->tick(); }

} // namespace kantus::komites
