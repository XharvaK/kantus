#include "engine/BandBuilder.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/MarkerController.h"
#include "engine/PartWriter.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

namespace te = tracktion;

juce::var makeObj()
{
    return juce::var (new juce::DynamicObject());
}

void setProp (juce::var& target, const char* name, const juce::var& value)
{
    if (auto* obj = target.getDynamicObject())
        obj->setProperty (juce::Identifier (name), value);
}

juce::var makeStrArr (const juce::StringArray& items)
{
    juce::Array<juce::var> a;

    for (const auto& s : items)
        a.add (s);

    return juce::var (a);
}

juce::var errorObj (const juce::String& code, const juce::String& message)
{
    auto obj = makeObj();
    setProp (obj, "ok", false);
    setProp (obj, "error", code);
    setProp (obj, "message", message);
    return obj;
}

bool varIsNumber (const juce::var& value)
{
    return value.isInt() || value.isDouble();
}

juce::String joinNames (const juce::StringArray& names)
{
    juce::String joined;

    for (int i = 0; i < names.size(); ++i)
    {
        if (i > 0)
            joined += i == names.size() - 1 ? " and " : ", ";

        joined += names[i];
    }

    return joined;
}

juce::String voiceWord (int voices)
{
    switch (voices)
    {
        case 1: return "one";
        case 2: return "two";
        case 3: return "three";
        case 4: return "four";
        default: return juce::String (voices);
    }
}

te::AudioTrack* findAudioTrack (te::Edit& edit, const juce::String& trackId)
{
    const auto trimmed = trackId.trim();

    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr && track->itemID.toString() == trimmed)
            return track;

    return nullptr;
}

} // namespace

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

std::vector<BandPick> drumsAndBassPicks (const juce::String& chosenPresetId)
{
    auto picks = bandPicksForInstruments ({ "drums", "bass" });

    if (const auto* chosen = komites::KomitesPresets::find (chosenPresetId))
        for (auto& pick : picks)
            if (pick.role == chosen->role)
                pick.preset = chosen;

    return picks;
}

int BandBuilder::voiceCount (komites::KomitesEngineService* service)
{
    if (service != nullptr)
        return juce::jmax (1, service->getSettings().voices);

    return 2;
}

int BandBuilder::livePlayerCount (te::Edit& edit, ProjectController& project)
{
    int livePlayers = 0;

    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr && komites::KomitesController::isPlayerTrack (*track)
            && (project.isTrackArmed (*track) || project.isTrackMonitoring (*track)))
            ++livePlayers;

    return livePlayers;
}

BandResult BandBuilder::createPlayers (te::Edit& edit, ProjectController& project,
                                       komites::KomitesController& controller,
                                       komites::KomitesEngineService* service,
                                       const std::vector<BandMember>& members,
                                       const juce::StringArray& listensTo,
                                       BandStart start,
                                       const juce::Array<int>& onlyIn)
{
    BandResult result;
    result.voiceCount = voiceCount (service);

    const int freeVoices = juce::jmax (0, result.voiceCount - livePlayerCount (edit, project));
    int liveCreated = 0;

    for (const auto& member : members)
    {
        if (komites::KomitesPresets::find (member.presetId) == nullptr)
            continue;

        auto* track = controller.createPlayer (member.presetId, member.trackName,
                                               [&] (komites::KomitesController::PlayerState& state)
                                               {
                                                   if (! onlyIn.isEmpty())
                                                       for (const auto& section : MarkerController::getSectionMarkers (edit))
                                                           if (! onlyIn.contains (section.markerId))
                                                           {
                                                               komites::KomitesController::SectionStyle rest;
                                                               rest.markerId = section.markerId;
                                                               rest.tacet = true;
                                                               state.sections.add (rest);
                                                           }

                                                   if (member.role.isNotEmpty())
                                                       state.role = member.role;

                                                   if (member.styleText.isNotEmpty())
                                                       state.useWords (member.styleText);

                                                   for (const auto& id : listensTo)
                                                       state.listensTo.addIfNotAlreadyThere (id);
                                               });
        if (track == nullptr)
            continue;

        const auto trackId = track->itemID.toString();

        if (start == BandStart::playsLive && liveCreated < freeVoices)
        {
            project.setTrackMonitoring (*track, true);

            if (service != nullptr)
                service->setWantsLive (trackId, true);

            ++liveCreated;
            result.liveTrackIds.add (trackId);
        }
        else
        {
            project.setTrackArmed (*track, false);
            project.setTrackMonitoring (*track, false);

            if (service != nullptr)
                service->setWantsLive (trackId, false);

            if (start == BandStart::playsLive)
            {
                result.stagedTrackIds.add (trackId);
                result.stagedNames.add (track->getName());
            }
        }

        result.createdTrackIds.add (trackId);
    }

    return result;
}

juce::var BandBuilder::applyLiveBand (AudioSession& session, const juce::var& args)
{
    auto* controller = session.getKomitesController();

    if (controller == nullptr)
        return errorObj ("not_ready", "Magenta is not available.");

    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto* service = session.getKomitesService();

    auto* object = args.getDynamicObject();

    auto get = [object] (const char* name) -> juce::var
    {
        return object != nullptr ? object->getProperty (name) : juce::var();
    };

    auto has = [object] (const char* name)
    {
        return object != nullptr && object->hasProperty (name);
    };

    struct Entry
    {
        juce::String presetId;
        juce::String role;
        juce::String family;
        juce::String defaultTrackName;
        bool explicitPreset = false;
        bool hasName = false;
        juce::String name;
        bool hasStyle = false;
        juce::String style;
    };

    std::vector<Entry> entries;
    juce::StringArray requestedInstruments;

    auto resolveInstrument = [&] (const juce::String& instrument, Entry& entry)
    {
        if (instrument != "drums" && instrument != "bass" && instrument != "drums+bass"
            && instrument != "keys" && instrument != "guitar")
            return false;

        const auto picks = bandPicksForInstruments (juce::StringArray { instrument });

        if (picks.empty() || picks.front().preset == nullptr)
            return false;

        const auto& pick = picks.front();
        entry.presetId = pick.preset->id;
        entry.role = pick.role;
        entry.family = juce::String (pick.preset->family);
        entry.defaultTrackName = pick.trackName;
        return true;
    };

    auto parsePlayerEntry = [&] (const juce::var& element, Entry& entry) -> juce::String
    {
        auto* entryObj = element.getDynamicObject();

        if (entryObj == nullptr)
            return "Every players entry must be an object.";

        juce::String instrument;
        juce::String presetId;

        if (entryObj->hasProperty ("instrument"))
        {
            const auto value = entryObj->getProperty ("instrument");

            if (! value.isString())
                return "Each player needs one instrument or preset.";

            instrument = value.toString().trim().toLowerCase();
        }

        if (entryObj->hasProperty ("preset"))
        {
            const auto value = entryObj->getProperty ("preset");

            if (! value.isString())
                return "Each player needs one instrument or preset.";

            presetId = value.toString().trim();
        }

        if (instrument.isEmpty() == presetId.isEmpty())
            return "Each player needs one instrument or preset.";

        if (instrument.isNotEmpty())
        {
            if (! resolveInstrument (instrument, entry))
                return "Each player needs one instrument or preset.";

            requestedInstruments.add (instrument);
        }
        else
        {
            const auto* preset = komites::KomitesPresets::byIdOrName (presetId);

            if (preset == nullptr)
                return "Unknown preset '" + presetId + "'.";

            entry.explicitPreset = true;
            entry.presetId = preset->id;
            entry.role = preset->role;
            entry.family = juce::String (preset->family);
            entry.defaultTrackName = preset->label;
        }

        if (entryObj->hasProperty ("name"))
        {
            const auto value = entryObj->getProperty ("name");

            if (! value.isString())
                return "name must be a string.";

            entry.hasName = true;
            entry.name = value.toString();
        }

        if (entryObj->hasProperty ("style"))
        {
            const auto value = entryObj->getProperty ("style");

            if (! value.isString())
                return "style must be a string.";

            entry.hasStyle = true;
            entry.style = value.toString();
        }

        return {};
    };

    if (has ("players"))
    {
        auto* playersArray = get ("players").getArray();

        if (playersArray == nullptr)
            return errorObj ("bad_value", "players must be an array.");

        if (playersArray->isEmpty())
            return errorObj ("bad_value", "players must contain at least one entry.");

        if (playersArray->size() > 8)
            return errorObj ("bad_value", "players must contain at most 8 entries.");

        for (const auto& element : *playersArray)
        {
            Entry entry;
            const auto error = parsePlayerEntry (element, entry);

            if (error.isNotEmpty())
                return errorObj ("bad_value", error);

            entries.push_back (entry);
        }
    }
    else
    {
        for (const char* instrument : { "drums", "bass" })
        {
            Entry entry;
            resolveInstrument (instrument, entry);
            entries.push_back (entry);
        }
    }

    {
        juce::StringArray seen;

        for (const auto& id : requestedInstruments)
        {
            if (seen.contains (id))
                return errorObj ("bad_value",
                                 "Each instrument can be asked for once; drums+bass already plays drums and bass.");

            seen.add (id);
        }

        if (seen.contains ("drums+bass") && (seen.contains ("drums") || seen.contains ("bass")))
            return errorObj ("bad_value",
                             "Each instrument can be asked for once; drums+bass already plays drums and bass.");
    }

    bool hasListens = has ("listensTo");
    juce::StringArray listens;

    if (hasListens)
    {
        auto* array = get ("listensTo").getArray();

        if (array == nullptr)
            return errorObj ("bad_value", "listensTo must be an array of track ids.");

        for (const auto& element : *array)
        {
            if (! element.isString())
                return errorObj ("bad_value", "listensTo must be an array of track ids.");

            const auto id = element.toString().trim();
            bool found = false;

            for (auto* track : te::getAudioTracks (edit))
            {
                if (track != nullptr && track->itemID.toString() == id)
                {
                    found = true;
                    break;
                }
            }

            if (! found)
                return errorObj ("unknown_track", "No track matches '" + id + "'.");

            listens.addIfNotAlreadyThere (id);
        }
    }

    juce::String mode = "update_or_create";

    if (has ("mode"))
    {
        const auto value = get ("mode");

        if (! value.isString())
            return errorObj ("bad_value", "mode must be update_or_create or add.");

        mode = value.toString().trim();

        if (mode != "update_or_create" && mode != "add")
            return errorObj ("bad_value", "mode must be update_or_create or add.");
    }

    struct SectionRequest
    {
        juce::String name;
        int bars = 0;
    };

    const bool hasSections = has ("sections");
    std::vector<SectionRequest> sectionRequests;

    if (hasSections)
    {
        auto* array = get ("sections").getArray();

        if (array == nullptr)
            return errorObj ("bad_value", "sections must be an array.");

        if (array->isEmpty())
            return errorObj ("bad_value", "sections must contain at least one entry.");

        if (array->size() > 32)
            return errorObj ("bad_value", "sections must contain at most 32 entries.");

        for (const auto& element : *array)
        {
            auto* sectionObj = element.getDynamicObject();

            if (sectionObj == nullptr)
                return errorObj ("bad_value", "Every sections entry must be an object.");

            const auto nameVar = sectionObj->getProperty ("name");

            if (! nameVar.isString() || nameVar.toString().trim().isEmpty())
                return errorObj ("bad_value", "Every section needs a name.");

            const auto barsVar = sectionObj->getProperty ("bars");

            if (! varIsNumber (barsVar))
                return errorObj ("bad_value", "Every section needs a bars number.");

            const double barsNumber = static_cast<double> (barsVar);

            if (! std::isfinite (barsNumber) || std::floor (barsNumber) != barsNumber
                || barsNumber < 1.0 || barsNumber > 64.0)
                return errorObj ("bad_value", "A section's bars must be an integer from 1 to 64.");

            SectionRequest request;
            request.name = nameVar.toString();
            request.bars = static_cast<int> (barsNumber);
            sectionRequests.push_back (request);
        }

        const auto existing = ArrangementController::getSections (edit);

        if (! existing.empty())
        {
            for (const auto& request : sectionRequests)
            {
                bool found = false;

                for (const auto& section : existing)
                {
                    if (section.name.trim().equalsIgnoreCase (request.name.trim()))
                    {
                        found = true;
                        break;
                    }
                }

                if (! found)
                    return errorObj ("no_such_section",
                                     "No section matches '" + request.name + "'.");
            }
        }
    }

    const bool hasChords = has ("chords");
    juce::String chordsText;

    if (hasChords)
    {
        const auto value = get ("chords");

        if (! value.isString())
            return errorObj ("bad_value", "chords must be a string.");

        chordsText = value.toString();

        const auto bars = juce::StringArray::fromTokens (chordsText.trim(), "|", "");

        for (const auto& bar : bars)
        {
            auto tokens = juce::StringArray::fromTokens (bar.trim(), " ,;\t", "");

            for (auto token : tokens)
            {
                token = token.trim();

                if (token.isEmpty())
                    continue;

                if (! ComposeEngine::parseChordSymbol (token).has_value())
                    return errorObj ("bad_value", "Unknown chord '" + token + "'.");
            }
        }
    }

    const bool hasFeel = has ("feel");
    juce::String feel;

    if (hasFeel)
    {
        const auto value = get ("feel");

        if (! value.isString())
            return errorObj ("bad_value", "feel must be a string.");

        feel = value.toString().trim();
    }

    const bool hasTempo = has ("tempo");
    double tempo = 0.0;

    if (hasTempo)
    {
        const auto value = get ("tempo");

        if (! varIsNumber (value))
            return errorObj ("bad_value", "tempo must be a number from 30 to 300.");

        tempo = static_cast<double> (value);

        if (! std::isfinite (tempo) || tempo < 30.0 || tempo > 300.0)
            return errorObj ("bad_value", "tempo must be a number from 30 to 300.");
    }

    juce::Array<int> onlyIn;

    if (has ("onlyIn"))
        if (const auto* sections = get ("onlyIn").getArray())
            for (const auto& section : *sections)
            {
                const auto markers = MarkerController::getSectionMarkers (edit);
                const auto found = std::find_if (markers.begin(), markers.end(), [&section] (const auto& marker) { return marker.markerId == (int) section; });

                if (found == markers.end())
                    return errorObj ("unknown_section", "No section has markerId " + section.toString() + ".");

                onlyIn.addIfNotAlreadyThere (found->markerId);
            }

    bool playsLive = false;

    if (has ("live"))
    {
        const auto value = get ("live");

        if (! value.isBool())
            return errorObj ("bad_value", "live must be true or false.");

        playsLive = static_cast<bool> (value);
    }

    undo::beginTransaction (edit, "New Band");
    auto scope = std::make_unique<undo::BatchScope>();

    int sectionsCreated = 0;
    int chordsWritten = 0;

    if (hasTempo)
    {
        TempoMapController tempoMap (edit);
        tempoMap.setTempoAtIndex (0, tempo);
    }

    if (hasSections && ArrangementController::getSections (edit).empty())
    {
        double startBeat = 0.0;
        TempoMapController tempoMap (edit);

        for (const auto& request : sectionRequests)
        {
            const auto signature = tempoMap.getSignatureAtBeat (startBeat);
            const double barLength = static_cast<double> (signature.numerator) * 4.0
                                     / static_cast<double> (juce::jmax (1, signature.denominator));
            const double lengthBeats = static_cast<double> (request.bars) * barLength;
            const auto added = MarkerController::add (edit, request.name, startBeat, lengthBeats);

            if (added.ok)
                ++sectionsCreated;

            startBeat += lengthBeats;
        }
    }

    if (hasChords && chordsText.trim().isNotEmpty())
    {
        TempoMapController tempoMap (edit);
        const auto signature = tempoMap.getSignatureAtBeat (0.0);
        const double barLength = static_cast<double> (signature.numerator) * 4.0
                                 / static_cast<double> (juce::jmax (1, signature.denominator));
        const auto parsed = AudioToMidiWorkflow::parseChordStripOverride (chordsText, barLength, 0.0);
        std::vector<ChordController::ChordInfo> infos;
        double rangeEnd = 0.0;

        for (const auto& chord : parsed)
        {
            if (chord.endBeat <= chord.startBeat + 1.0e-6 || chord.name.trim().isEmpty())
                continue;

            ChordController::ChordInfo info;
            info.startBeat = chord.startBeat;
            info.lengthBeats = chord.endBeat - chord.startBeat;
            info.name = chord.name.trim();
            rangeEnd = std::max (rangeEnd, info.startBeat + info.lengthBeats);
            infos.push_back (info);
        }

        if (! infos.empty()
            && ChordController::replaceChordsInRange (edit, infos, 0.0, rangeEnd, "New Band"))
        {
            chordsWritten = static_cast<int> (infos.size());
            MarkerController::setGlobalTracksVisible (edit, true);
        }
    }

    struct ReplyPlayer
    {
        juce::String trackId, name, presetId, role;
        bool created = false;
        bool live = false;
    };

    std::vector<ReplyPlayer> replyPlayers (entries.size());
    juce::StringArray createdNames, updatedNames, stagedNames;
    juce::StringArray liveTrackIds, stagedTrackIds, toWrite;

    const auto existingPlayers = controller->getPlayerTracks();
    std::vector<bool> matched (static_cast<size_t> (existingPlayers.size()), false);
    std::vector<BandMember> newMembers;
    std::vector<size_t> newMemberEntryIndices;

    for (size_t i = 0; i < entries.size(); ++i)
    {
        const auto& entry = entries[i];
        te::AudioTrack* matchTrack = nullptr;
        int matchIndex = -1;

        if (mode == "update_or_create")
        {
            for (int t = 0; t < existingPlayers.size(); ++t)
            {
                if (matched[static_cast<size_t> (t)])
                    continue;

                auto* candidate = existingPlayers.getUnchecked (t);

                if (candidate == nullptr)
                    continue;

                const auto state = controller->getState (*candidate);

                if (! state.has_value())
                    continue;

                const auto* preset = komites::KomitesPresets::find (state->presetId);

                if (preset == nullptr)
                    continue;

                if (state->role == entry.role && juce::String (preset->family) == entry.family)
                {
                    matchTrack = candidate;
                    matchIndex = t;
                    break;
                }
            }
        }

        if (matchTrack != nullptr)
        {
            matched[static_cast<size_t> (matchIndex)] = true;
            const auto stateOpt = controller->getState (*matchTrack);

            if (! stateOpt.has_value())
                continue;

            auto state = *stateOpt;
            const auto original = state;
            bool presetChanged = false;

            if (entry.explicitPreset && state.presetId != entry.presetId)
            {
                if (const auto* sound = komites::KomitesPresets::find (entry.presetId))
                    state.useSound (*sound);

                state.presetId = entry.presetId;
                presetChanged = true;
            }

            bool styleSet = false;
            juce::String newStyle;

            if (entry.hasStyle)
            {
                newStyle = entry.style;
                styleSet = true;
            }
            else if (hasFeel && feel.isNotEmpty())
            {
                const auto* preset = komites::KomitesPresets::find (state.presetId);
                newStyle = juce::String (preset != nullptr ? preset->prompt : "") + ", " + feel;
                styleSet = true;
            }
            else if (presetChanged)
            {
                const auto* preset = komites::KomitesPresets::find (state.presetId);

                if (preset != nullptr)
                    newStyle = preset->prompt;

                styleSet = true;
            }

            if (styleSet && state.styleText != newStyle)
            {
                state.useWords (newStyle);
            }

            if (hasListens)
                state.listensTo = listens;

            const bool stateChanged = ! state.toValueTree().isEquivalentTo (original.toValueTree());
            bool nameChanged = false;

            if (entry.hasName)
            {
                const auto newName = entry.name.trim();

                if (newName.isNotEmpty() && matchTrack->getName() != newName)
                {
                    project.renameTrack (*matchTrack, entry.name);
                    nameChanged = true;
                }
            }

            if (stateChanged)
            {
                controller->setState (*matchTrack, state,
                                      komites::KomitesController::Undo::newStep, "New Band");
                toWrite.add (matchTrack->itemID.toString());
            }

            if (stateChanged || nameChanged)
                updatedNames.add (matchTrack->getName());

            ReplyPlayer reply;
            reply.trackId = matchTrack->itemID.toString();
            reply.name = matchTrack->getName();
            reply.presetId = state.presetId;
            reply.role = state.role;
            reply.created = false;
            reply.live = project.isTrackArmed (*matchTrack) || project.isTrackMonitoring (*matchTrack);
            replyPlayers[i] = reply;
        }
        else
        {
            BandMember member;
            member.presetId = entry.presetId;
            member.role = entry.role;
            member.trackName = entry.hasName ? entry.name : entry.defaultTrackName;

            if (entry.hasStyle)
            {
                member.styleText = entry.style;
            }
            else if (hasFeel && feel.isNotEmpty())
            {
                const auto* preset = komites::KomitesPresets::find (entry.presetId);
                member.styleText = juce::String (preset != nullptr ? preset->prompt : "") + ", " + feel;
            }

            newMembers.push_back (member);
            newMemberEntryIndices.push_back (i);
        }
    }

    if (! newMembers.empty())
    {
        const auto created = createPlayers (edit, project, *controller, service, newMembers,
                                            hasListens ? listens : juce::StringArray(),
                                            playsLive ? BandStart::playsLive : BandStart::writes, onlyIn);
        toWrite.addArray (created.createdTrackIds);
        liveTrackIds = created.liveTrackIds;
        stagedTrackIds = created.stagedTrackIds;
        stagedNames = created.stagedNames;

        for (size_t k = 0; k < newMembers.size() && static_cast<int> (k) < created.createdTrackIds.size(); ++k)
        {
            const auto trackId = created.createdTrackIds[static_cast<int> (k)];
            auto* track = findAudioTrack (edit, trackId);
            juce::String name, presetId, role;

            if (track != nullptr)
            {
                name = track->getName();

                if (const auto state = controller->getState (*track))
                {
                    presetId = state->presetId;
                    role = state->role;
                }
            }

            if (name.isEmpty())
                name = newMembers[k].trackName.isNotEmpty() ? newMembers[k].trackName : newMembers[k].presetId;

            ReplyPlayer reply;
            reply.trackId = trackId;
            reply.name = name;
            reply.presetId = presetId.isNotEmpty() ? presetId : newMembers[k].presetId;
            reply.role = role.isNotEmpty() ? role : newMembers[k].role;
            reply.created = true;
            reply.live = track != nullptr
                         && (project.isTrackArmed (*track) || project.isTrackMonitoring (*track));
            replyPlayers[newMemberEntryIndices[k]] = reply;
            createdNames.add (name);
        }
    }

    if (undo::hasOpenTransaction (edit.getUndoManager()))
        undo::nameTransaction (edit, "New Band");

    scope.reset();
    komites::PartWriter::Band writing;

    if (auto* writer = session.getPartWriter(); writer != nullptr && ! playsLive && ! toWrite.isEmpty())
    {
        // The sections it was just given are what it writes, even while a cycle is on.
        std::optional<komites::PartWriter::Place> place;

        if (sectionsCreated > 0)
            for (const auto& candidate : komites::PartWriter::placesFor (edit))
                if (candidate.markerId == 0 && candidate.name == "Whole Song")
                    place = candidate;

        if (onlyIn.isEmpty())
        {
            writing = writer->writeBand (toWrite, place);
        }
        else
        {
            std::vector<std::pair<juce::String, komites::PartWriter::Place>> parts;

            for (const auto& trackId : toWrite)
                for (const auto& candidate : komites::PartWriter::placesFor (edit))
                    if (candidate.markerId != 0 && onlyIn.contains (candidate.markerId))
                        parts.push_back ({ trackId, candidate });

            writing = writer->writeTogether (parts);
        }
    }

    const int voices = voiceCount (service);
    juce::String summary;

    if (! createdNames.isEmpty())
        summary << "Created " << joinNames (createdNames) << ".";

    if (! updatedNames.isEmpty())
        summary << " Updated " << joinNames (updatedNames) << ".";

    if (! stagedNames.isEmpty())
    {
        summary << " " << joinNames (stagedNames)
                << (stagedNames.size() == 1 ? " waits: " : " wait: ")
                << voiceWord (voices)
                << (voices == 1 ? " player can play at once." : " players can play at once.")
                << " Turn one off to hear another.";
    }

    if (! writing.trackIds.isEmpty())
        summary << " " << joinNames (writing.names) << (writing.names.size() == 1 ? " writes " : " write ")
                << komites::PartWriter::phraseFor (writing.place) << " now.";

    if (writing.error.isNotEmpty())
        summary << " " << writing.error;

    juce::Array<juce::var> playersOut;

    for (const auto& reply : replyPlayers)
    {
        auto player = makeObj();
        setProp (player, "trackId", reply.trackId);
        setProp (player, "name", reply.name);
        setProp (player, "presetId", reply.presetId);
        setProp (player, "role", reply.role);
        setProp (player, "created", reply.created);
        setProp (player, "live", reply.live);
        playersOut.add (player);
    }

    auto result = makeObj();
    setProp (result, "ok", true);
    setProp (result, "players", juce::var (playersOut));
    setProp (result, "liveTrackIds", makeStrArr (liveTrackIds));
    setProp (result, "stagedTrackIds", makeStrArr (stagedTrackIds));

    if (! writing.trackIds.isEmpty())
    {
        auto place = makeObj();
        setProp (place, "trackIds", makeStrArr (writing.trackIds));
        setProp (place, "place", writing.place.name);
        setProp (place, "startBeat", writing.place.startBeat);
        setProp (place, "endBeat", writing.place.endBeat);
        setProp (result, "writing", place);
    }

    setProp (result, "sectionsCreated", sectionsCreated);
    setProp (result, "chordsWritten", chordsWritten);
    setProp (result, "tempo", TempoMapController (edit).getBpmAtBeat (0.0));
    setProp (result, "summary", summary.trim());
    return result;
}

} // namespace kantus
