#pragma once

#include "engine/KomitesPresets.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

class AudioSession;
class ProjectController;

namespace komites {
class KomitesController;
class KomitesEngineService;
}

/** One band member: its pick id, role, preset and track name. */
struct BandPick
{
    juce::String id;      ///< "drums", "bass", "drums+bass", "keys" or "guitar"
    juce::String role;    ///< "drums", "bass", "bass+drums" or "other"
    const komites::KomitesPreset* preset = nullptr;
    juce::String trackName;
};

/** Maps requested instrument names to unique band picks, in play order. Empty means drums and bass. */
std::vector<BandPick> bandPicksForInstruments (const juce::StringArray& requested);

/** A drums player and a bass player, drums first. A chosen preset plays its own part. */
std::vector<BandPick> drumsAndBassPicks (const juce::String& chosenPresetId);

/** Maps a requested instrument name to its band pick id. Unknown names play keys. */
juce::String bandPickIdForInstrument (const juce::String& instrument);

/** One player to make for a band. Empty fields take the preset's role, label or prompt. */
struct BandMember
{
    juce::String presetId;
    juce::String role;       // empty: the preset's role
    juce::String trackName;  // empty: the preset's label
    juce::String styleText;  // empty: the preset's prompt
};

struct BandResult
{
    juce::StringArray createdTrackIds;
    /** Of a band that plays live: who has a voice, and who waits for one. */
    juce::StringArray liveTrackIds, stagedTrackIds, stagedNames;
    int voiceCount = 2;
};

/** What a new band does: it writes its parts into the song (PartWriter::writeBand, which the caller
    asks for once the song is set up), or it plays along live as far as there are voices. */
enum class BandStart
{
    writes,
    playsLive
};

class BandBuilder final
{
public:
    BandBuilder() = delete;

    static int voiceCount (komites::KomitesEngineService* service);
    static int livePlayerCount (tracktion::Edit& edit, ProjectController& project);

    /** onlyIn: marker ids of the sections they play in; they rest in the others. Empty is everywhere. */
    static BandResult createPlayers (tracktion::Edit& edit, ProjectController& project,
                                     komites::KomitesController& controller,
                                     komites::KomitesEngineService* service,
                                     const std::vector<BandMember>& members,
                                     const juce::StringArray& listensTo,
                                     BandStart start,
                                     const juce::Array<int>& onlyIn = {});

    /** live.band. The players it made or changed write their parts, unless "live" is true. */
    static juce::var applyLiveBand (AudioSession& session, const juce::var& args);
};

} // namespace kantus
