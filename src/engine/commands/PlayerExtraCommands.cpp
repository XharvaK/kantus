#include "engine/commands/CommandModules.h"

#include "engine/ExemplaLibrary.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace kantus {

namespace {

namespace te = tracktion;

te::MidiClip* findPlayerClip(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            if (clip->itemID == wanted)
                return dynamic_cast<te::MidiClip*>(clip);

    return nullptr;
}

te::AudioTrack* findAudioTrack(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    for (auto* track : te::getAudioTracks(edit))
        if (track->itemID == wanted)
            return track;

    return nullptr;
}

double clipStartBeatOf(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

/** U-01: any write handler prefixes its undo label when the caller is Auris. */
bool isAurisCall(const juce::var& args)
{
    return commands::argValue(args, "actor").toString() == "auris";
}

juce::String labelFor(const juce::var& args, const juce::String& base)
{
    return isAurisCall(args) ? "Auris: " + base : base;
}

juce::var receiptFor(te::MidiClip& clip)
{
    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip.itemID.toString());
    commands::setProp(readback, "noteCount", clip.getSequence().getNumNotes());
    commands::setProp(readback, "recipe", PlayerController::getRecipe(clip));
    commands::setProp(readback, "digest", PlayerController::inspect(clip));
    return readback;
}

CommandResult readResult(juce::var readback)
{
    CommandResult result;
    result.status = "applied";
    result.readback = std::move(readback);
    return result;
}

CommandResult writeResult(const char* op, juce::var readback)
{
    auto entry = commands::makeObject();
    commands::setProp(entry, "op", op);
    if (auto* object = readback.getDynamicObject())
        if (object->hasProperty("clipId"))
            commands::setProp(entry, "clipId", object->getProperty("clipId"));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = std::move(readback);
    return result;
}

CommandResult handlePlayerUpgradeAll(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    const bool dryRun = service.isDryRunCall();

    juce::StringArray upgradedIds;
    const int count = PlayerController::upgradeAll(edit, dryRun, &upgradedIds);

    auto readback = commands::makeObject();
    commands::setProp(readback, "count", count);
    commands::setProp(readback, "dryRun", dryRun);

    auto regions = commands::makeArray();
    for (const auto& id : upgradedIds)
        commands::addToArray(regions, id);
    commands::setProp(readback, "regions", regions);
    commands::setProp(readback, "summary",
                      dryRun ? juce::String("The upgrade would run; nothing was written.")
                             : juce::String("Komites updated (") + juce::String(count) + " regions)");

    auto entry = commands::makeObject();
    commands::setProp(entry, "op", "player.upgradeAll");
    commands::setProp(entry, "count", count);

    CommandResult result;
    result.status = dryRun ? "applied" : "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePlayerSetParams(CommandService& service, const juce::var& args)
{    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    const auto params = commands::argValue(args, "params");
    const bool dryRun = service.isDryRunCall() || static_cast<bool>(commands::argValue(args, "dryRun"));

    if (dryRun) {
        juce::String error;
        const auto preview = PlayerController::previewParams(*clip, params, &error);

        if (preview.isVoid())
            return commands::badArgsResult(error, "params");

        auto readback = commands::makeObject();
        commands::setProp(readback, "clipId", clip->itemID.toString());
        commands::setProp(readback, "dryRun", true);
        commands::setProp(readback, "preview", preview);
        return readResult(readback);
    }

    juce::String error;
    if (! PlayerController::setParams(*clip, params, &error,
                                     labelFor(args, "Adjust Komites")))
        return commands::badArgsResult(error, "params");

    return writeResult("player.setParams", receiptFor(*clip));
}

CommandResult handlePlayerNewTake(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    juce::String error;
    if (! PlayerController::newTake(*clip, &error, labelFor(args, "New Take")))
        return commands::badArgsResult(error, "clipId");

    auto readback = receiptFor(*clip);
    const auto takeList = PlayerController::listTakes(*clip);
    for (const auto* key : { "active", "activeIndex", "takeCount", "maxTakes", "takes" })
        commands::setProp(readback, key, commands::argValue(takeList, key));
    return writeResult("player.newTake", readback);
}

CommandResult handlePlayerTakesList(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip->itemID.toString());

    auto takes = PlayerController::listTakes(*clip);
    for (const auto* key : { "active", "activeIndex", "takeCount", "maxTakes", "takes" })
        commands::setProp(readback, key, commands::argValue(takes, key));

    return readResult(readback);
}

CommandResult handlePlayerTakesPin(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    std::optional<bool> pinned;
    if (commands::hasArg(args, "pinned"))
        pinned = static_cast<bool>(commands::argValue(args, "pinned"));

    juce::String error;
    if (! PlayerController::pinTake(*clip, static_cast<int>(commands::argValue(args, "seed")), &error, pinned,
                                    labelFor(args, "Pin Take")))
        return commands::badArgsResult(error, "seed");

    auto readback = receiptFor(*clip);
    const auto takeList = PlayerController::listTakes(*clip);
    for (const auto* key : { "active", "activeIndex", "takeCount", "maxTakes", "takes" })
        commands::setProp(readback, key, commands::argValue(takeList, key));
    return writeResult("player.takes.pin", readback);
}

CommandResult handlePlayerSetPattern(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    juce::String error;
    if (! PlayerController::setPattern(*clip, commands::argValue(args, "patterns"), &error,
                                       labelFor(args, "Set Drummer Pattern")))
        return commands::badArgsResult(error, "patterns");

    return writeResult("player.setPattern", receiptFor(*clip));
}

CommandResult handlePlayerPresetSave(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    juce::String error;
    if (! PlayerController::saveUserPreset(*clip, commands::argValue(args, "name").toString(),
                                           commands::argValue(args, "note").toString(), &error))
        return commands::badArgsResult(error, "name");

    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip->itemID.toString());
    commands::setProp(readback, "name", commands::argValue(args, "name").toString().trim());
    commands::setProp(readback, "type", PlayerController::playerType(*clip));
    commands::setProp(readback, "presets", PlayerController::describeUserPresets(PlayerController::playerType(*clip)));
    return writeResult("player.preset.save", readback);
}

CommandResult handlePlayerPresetList(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service);
    const auto type = commands::argValue(args, "type").toString();
    auto readback = commands::makeObject();
    commands::setProp(readback, "type", type);
    commands::setProp(readback, "presets", PlayerController::describePresets(type));
    return readResult(readback);
}

CommandResult handlePlayerPresetApply(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    juce::String error;
    if (! PlayerController::applyPreset(*clip, commands::argValue(args, "name").toString(), &error,
                                        labelFor(args, "Apply Komites Preset")))
        return commands::badArgsResult(error, "name");

    return writeResult("player.preset.apply", receiptFor(*clip));
}

CommandResult handlePlayerConvertToMidi(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    const bool confirmed = service.wasConfirmedCall()
                           || static_cast<bool>(commands::argValue(args, "confirm"));

    if (! confirmed) {
        auto readback = commands::makeObject();
        commands::setProp(readback, "clipId", clip->itemID.toString());
        commands::setProp(readback, "requiresConfirmation", true);

        CommandResult result;
        result.status = "needs_confirmation";
        result.errorCode = "needs_confirmation";
        result.errorMessage = "Confirmation required: converting removes regeneration";
        result.readback = readback;
        return result;
    }

    const auto undoLabel = labelFor(args, "Convert "
                                        + SessionPlayerPatch::displayName(PlayerController::playerType(*clip))
                                        + " to MIDI");
    if (! PlayerController::convertToMidi(*clip, undoLabel))
        return commands::badArgsResult("the region is not a Komites region", "clipId");

    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip->itemID.toString());
    commands::setProp(readback, "isPlayerRegion", PlayerController::isPlayerRegion(*clip));
    commands::setProp(readback, "noteCount", clip->getSequence().getNumNotes());
    return writeResult("player.convertToMidi", readback);
}

// Splits one 0-based bar out of the region as plain MIDI and leaves the pieces before and after live,
// corrected to their own bars. One undo step.
CommandResult handlePlayerConvertBarToMidi(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    if (! commands::hasArg(args, "bar"))
        return commands::badArgsResult("bar is required", "bar");

    const int bar = static_cast<int>(commands::argValue(args, "bar"));
    juce::String error;

    if (! PlayerController::convertBarToMidi(*clip, bar, &error, labelFor(args, "Convert Bar to MIDI")))
        return commands::badArgsResult(error.isNotEmpty() ? error : "Could not convert that bar", "bar");

    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip->itemID.toString());
    commands::setProp(readback, "bar", bar);
    commands::setProp(readback, "isPlayerRegion", PlayerController::isPlayerRegion(*clip));
    commands::setProp(readback, "noteCount", clip->getSequence().getNumNotes());
    return writeResult("player.convertBarToMidi", readback);
}

// W0-3: copies the region's baked notes and controllers to a plain MIDI clip on a new track directly
// below the region's track. The new track keeps the instrument and effects of the source. The region
// stays live. One undo step.
CommandResult handlePlayerCopyToNewMidiTrack(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    auto* sourceTrack = dynamic_cast<te::AudioTrack*>(clip->getTrack());

    if (sourceTrack == nullptr)
        return commands::rejectedResult("rejected.no_op", "The region is not on a track that can take a copy.");

    const auto label = labelFor(args, "Copy "
                                      + SessionPlayerPatch::displayName(PlayerController::playerType(*clip))
                                      + " to New MIDI Track");
    auto* copyTrack = session.getProjectController().duplicateTrack(*sourceTrack, false, label);

    if (copyTrack == nullptr)
        return commands::rejectedResult("rejected.no_op", "Could not create the new MIDI track.");

    // Same undo step as the track: the clip is written inside the transaction duplicateTrack opened.
    auto created = copyTrack->insertMIDIClip(clip->getName(), clip->getPosition().time, nullptr);
    auto* copyClip = created.get();

    if (copyClip == nullptr)
        return commands::rejectedResult("rejected.no_op", "Could not create the MIDI clip.");

    copyClip->getSequence().copyFrom(clip->getSequence(), &edit.getUndoManager());
    session.notifySessionMutated();

    auto readback = commands::makeObject();
    commands::setProp(readback, "trackId", copyTrack->itemID.toString());
    commands::setProp(readback, "clipId", copyClip->itemID.toString());
    commands::setProp(readback, "sourceClipId", clip->itemID.toString());
    commands::setProp(readback, "noteCount", copyClip->getSequence().getNumNotes());
    return writeResult("player.copyToNewMidiTrack", readback);
}

CommandResult handlePlayerExplain(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region with that id.");

    return readResult(PlayerController::explain(*clip));
}

CommandResult handleBandInspect(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const bool ranged = commands::hasArg(args, "startBeat") || commands::hasArg(args, "bars");

    double startBeat = 0.0;
    int bars = 4;

    if (! ranged && commands::hasArg(args, "trackId")) {
        auto* track = findAudioTrack(edit, commands::argValue(args, "trackId").toString());
        te::MidiClip* region = nullptr;

        if (track != nullptr)
            for (auto* clip : track->getClips())
                if (auto* midi = dynamic_cast<te::MidiClip*>(clip); midi != nullptr
                    && PlayerController::isPlayerRegion(*midi)) {
                    region = midi;
                    break;
                }

        if (region == nullptr)
            return commands::rejectedResult("rejected.not_found",
                                            "No Komites region on that track.");

        startBeat = clipStartBeatOf(edit, *region);
        const auto recipe = PlayerController::getRecipe(*region);
        bars = static_cast<int>(std::lround(static_cast<double>(commands::argValue(recipe, "bars"))));
    } else {
        startBeat = static_cast<double>(commands::argValue(args, "startBeat"));
        if (commands::hasArg(args, "bars"))
            bars = static_cast<int>(commands::argValue(args, "bars"));
    }

    if (bars < 1 || bars > kMaxPlayerBars)
        return commands::badArgsResult("bars must be between 1 and " + juce::String(kMaxPlayerBars), "bars");

    return readResult(PlayerController::inspectBand(edit, startBeat, bars));
}

double cardAsymmetryMetric(const ExemplaCard& card) noexcept
{
    if (! card.v2.phaseWarpLowBpm.empty()) {
        double lo = card.v2.phaseWarpLowBpm.front();
        double hi = lo;
        for (double w : card.v2.phaseWarpLowBpm) {
            lo = std::min(lo, w);
            hi = std::max(hi, w);
        }
        if (hi > 0.0)
            return std::clamp((hi - lo) / hi, 0.0, 1.0);
    }
    if (! card.meters.empty()) {
        const int num = card.meters.front().first;
        const int den = card.meters.front().second;
        if (den == 8 && (num == 5 || num == 7 || num == 9 || num == 11 || num == 13))
            return 0.72;
        if (den == 4 && (num == 5 || num == 7))
            return 0.60;
        if (num == 3)
            return 0.30;
    }
    return 0.15;
}

double cardEnergyMetric(const ExemplaCard& card) noexcept
{
    const double tempoNorm = std::clamp((static_cast<double>(card.tempoMin + card.tempoMax) * 0.5 - 60.0) / 130.0, 0.0, 1.0);
    const double lock = card.v2.present ? card.v2.kickLockWeight : 0.5;
    return std::clamp(0.6 * tempoNorm + 0.4 * lock, 0.05, 0.98);
}

CommandResult handleExemplaSearch(CommandService&, const juce::var& args)
{
    const auto instrument = commands::argValue(args, "instrument").toString().trim();
    const auto genre = commands::argValue(args, "genre").toString().trim().toLowerCase();
    const auto meter = commands::argValue(args, "meter").toString().trim();
    const auto usul = commands::argValue(args, "usul").toString().trim().toLowerCase();
    const auto query = commands::argValue(args, "query").toString().trim().toLowerCase();
    const int bpmMin = commands::hasArg(args, "bpmMin") ? static_cast<int>(commands::argValue(args, "bpmMin")) : 0;
    const int bpmMax = commands::hasArg(args, "bpmMax") ? static_cast<int>(commands::argValue(args, "bpmMax")) : 999;
    const int limit = commands::hasArg(args, "limit")
                          ? std::clamp(static_cast<int>(commands::argValue(args, "limit")), 1, 100)
                          : 25;

    const auto& lib = ExemplaLibrary::shared();
    const auto& cards = lib.allCards();
    auto matches = commands::makeArray();
    int totalMatched = 0;

    for (const auto& card : cards) {
        if (instrument.isNotEmpty() && ! card.instrument.equalsIgnoreCase(instrument))
            continue;
        if (genre.isNotEmpty() && ! card.genre.toLowerCase().contains(genre))
            continue;
        if (usul.isNotEmpty() && ! card.v2.usul.toLowerCase().contains(usul))
            continue;
        if (card.tempoMax < bpmMin || card.tempoMin > bpmMax)
            continue;
        if (meter.isNotEmpty()) {
            bool meterOk = false;
            for (const auto& [num, den] : card.meters) {
                if ((juce::String(num) + "/" + juce::String(den)) == meter) {
                    meterOk = true;
                    break;
                }
            }
            if (! meterOk)
                continue;
        }
        if (query.isNotEmpty()) {
            const bool textHit = card.id.toLowerCase().contains(query)
                                 || card.style.toLowerCase().contains(query)
                                 || card.genre.toLowerCase().contains(query)
                                 || card.skeleton.toLowerCase().contains(query)
                                 || card.v2.trackRole.toLowerCase().contains(query)
                                 || card.v2.usul.toLowerCase().contains(query);
            bool tagHit = false;
            for (const auto& t : card.v2.semanticTags)
                if (t.toLowerCase().contains(query))
                    tagHit = true;
            if (! textHit && ! tagHit)
                continue;
        }

        ++totalMatched;
        if (matches.size() < limit) {
            auto item = commands::makeObject();
            commands::setProp(item, "id", card.id);
            commands::setProp(item, "genre", card.genre);
            commands::setProp(item, "instrument", card.instrument);
            commands::setProp(item, "style", card.style);
            commands::setProp(item, "tempoMin", card.tempoMin);
            commands::setProp(item, "tempoMax", card.tempoMax);
            if (! card.meters.empty())
                commands::setProp(item, "meter", juce::String(card.meters.front().first) + "/" + juce::String(card.meters.front().second));
            if (card.v2.usul.isNotEmpty())
                commands::setProp(item, "usul", card.v2.usul);
            commands::setProp(item, "asymmetry", cardAsymmetryMetric(card));
            commands::setProp(item, "energyDensity", cardEnergyMetric(card));
            commands::addToArray(matches, item);
        }
    }

    auto readback = commands::makeObject();
    commands::setProp(readback, "totalLibraryCards", static_cast<int>(cards.size()));
    commands::setProp(readback, "totalMatched", totalMatched);
    commands::setProp(readback, "count", matches.size());
    commands::setProp(readback, "matches", matches);
    return readResult(readback);
}

CommandResult handleArrangementAuditInterplay(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();

    struct TimedNote {
        double startBeat = 0.0;
        double endBeat = 0.0;
        int pitch = 60;
    };

    std::vector<double> kickBeats;
    std::vector<double> snareBeats;
    std::vector<TimedNote> bassNotes;
    std::vector<TimedNote> keysNotes;
    std::vector<double> harmonyOnsets;
    int regionsAudited = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        for (auto* clip : track->getClips()) {
            auto* midi = dynamic_cast<te::MidiClip*>(clip);
            if (midi == nullptr || ! PlayerController::isPlayerRegion(*midi))
                continue;
            ++regionsAudited;

            const auto pType = PlayerController::playerType(*midi);
            const double clipStart = edit.tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();

            for (const auto* n : midi->getSequence().getNotes()) {
                if (n == nullptr) continue;
                const double s = clipStart + n->getStartBeat().inBeats();
                const double e = s + n->getLengthBeats().inBeats();
                const int p = n->getNoteNumber();

                if (pType == "drummer") {
                    if (p == 35 || p == 36) kickBeats.push_back(s);
                    else if (p == 37 || p == 38 || p == 40) snareBeats.push_back(s);
                } else if (pType == "bass") {
                    bassNotes.push_back({ s, e, p });
                } else if (pType == "keys") {
                    keysNotes.push_back({ s, e, p });
                    harmonyOnsets.push_back(s);
                } else if (pType == "guitar" || pType == "horns" || pType == "synth") {
                    harmonyOnsets.push_back(s);
                }
            }
        }
    }

    // A-34: sort once and sweep/binary-search instead of quadratic scans, and use strict weak ordering.
    std::vector<double> bassStarts;
    bassStarts.reserve(bassNotes.size());
    for (const auto& bn : bassNotes)
        bassStarts.push_back(bn.startBeat);
    std::sort(bassStarts.begin(), bassStarts.end());

    int kickHitsLocked = 0;
    if (! bassStarts.empty()) {
        for (double kb : kickBeats) {
            auto it = std::lower_bound(bassStarts.begin(), bassStarts.end(), kb - 0.15);
            if (it != bassStarts.end() && std::abs(*it - kb) <= 0.15)
                ++kickHitsLocked;
        }
    }
    const double kickBassLockRatio = (! kickBeats.empty() && ! bassNotes.empty())
                                         ? static_cast<double>(kickHitsLocked) / static_cast<double>(kickBeats.size())
                                         : 1.0;

    std::sort(harmonyOnsets.begin(), harmonyOnsets.end());
    int snareMasked = 0;
    if (! harmonyOnsets.empty()) {
        for (double sb : snareBeats) {
            auto it = std::lower_bound(harmonyOnsets.begin(), harmonyOnsets.end(), sb - 0.08);
            if (it != harmonyOnsets.end() && std::abs(*it - sb) <= 0.08)
                ++snareMasked;
        }
    }
    const double snareSpaceMaskingPct = ! snareBeats.empty()
                                            ? (static_cast<double>(snareMasked) / static_cast<double>(snareBeats.size())) * 100.0
                                            : 0.0;

    std::vector<TimedNote> lowKeys;
    for (const auto& kn : keysNotes)
        if (kn.pitch < 48)
            lowKeys.push_back(kn);
    std::sort(bassNotes.begin(), bassNotes.end(),
              [](const TimedNote& a, const TimedNote& b) { return a.startBeat < b.startBeat; });
    std::sort(lowKeys.begin(), lowKeys.end(),
              [](const TimedNote& a, const TimedNote& b) { return a.startBeat < b.startBeat; });

    int lowMidCollisions = 0;
    std::size_t kHead = 0;
    for (const auto& bn : bassNotes) {
        while (kHead < lowKeys.size() && lowKeys[kHead].endBeat <= bn.startBeat)
            ++kHead;
        for (std::size_t ki = kHead; ki < lowKeys.size() && lowKeys[ki].startBeat < bn.endBeat; ++ki) {
            const auto& kn = lowKeys[ki];
            if (kn.startBeat < bn.endBeat && bn.startBeat < kn.endBeat && std::abs(kn.pitch - bn.pitch) < 4)
                ++lowMidCollisions;
        }
    }

    std::vector<TimedNote> rhNotes;
    for (const auto& kn : keysNotes)
        if (kn.pitch >= 55)
            rhNotes.push_back(kn);
    std::sort(rhNotes.begin(), rhNotes.end(), [](const TimedNote& a, const TimedNote& b) {
        if (a.startBeat != b.startBeat)
            return a.startBeat < b.startBeat;
        return a.pitch > b.pitch;
    });
    double totalLeap = 0.0;
    int leapCount = 0;
    double clusterStart = -10.0;
    int clusterTopPitch = -1;
    bool haveCluster = false;
    int lastTopPitch = -1;
    for (const auto& rn : rhNotes) {
        if (! haveCluster || std::abs(rn.startBeat - clusterStart) > 0.04) {
            if (haveCluster && lastTopPitch >= 0) {
                totalLeap += std::abs(clusterTopPitch - lastTopPitch);
                ++leapCount;
            }
            if (haveCluster)
                lastTopPitch = clusterTopPitch;
            haveCluster = true;
            clusterStart = rn.startBeat;
            clusterTopPitch = rn.pitch;
        } else {
            clusterTopPitch = std::max(clusterTopPitch, rn.pitch);
        }
    }
    if (haveCluster && lastTopPitch >= 0) {
        totalLeap += std::abs(clusterTopPitch - lastTopPitch);
        ++leapCount;
    }
    const double avgRhLeap = leapCount > 0 ? totalLeap / static_cast<double>(leapCount) : 0.0;

    auto warnings = commands::makeArray();
    if (lowMidCollisions > 0)
        commands::addToArray(warnings, "Low-mid mud: " + juce::String(lowMidCollisions) + " simultaneous Bass/Keys overlaps below C2 (MIDI 48).");
    if (snareSpaceMaskingPct > 45.0)
        commands::addToArray(warnings, "High snare-space masking (" + juce::String(snareSpaceMaskingPct, 1) + "%).");
    if (avgRhLeap > 8.0)
        commands::addToArray(warnings, "Wide Keys RH average leap (" + juce::String(avgRhLeap, 1) + " semitones).");
    if (! kickBeats.empty() && ! bassNotes.empty() && kickBassLockRatio < 0.35)
        commands::addToArray(warnings, "Weak kick-bass rhythmic lock (" + juce::String(kickBassLockRatio * 100.0, 0) + "%).");

    auto readback = commands::makeObject();
    commands::setProp(readback, "regionsAudited", regionsAudited);
    commands::setProp(readback, "kickBassLockRatio", kickBassLockRatio);
    commands::setProp(readback, "snareSpaceMaskingPct", snareSpaceMaskingPct);
    commands::setProp(readback, "bassKeysLowMidCollisions", lowMidCollisions);
    commands::setProp(readback, "keysAvgRhLeapSemitones", avgRhLeap);
    commands::setProp(readback, "warnings", warnings);
    return readResult(readback);
}

CommandResult handleKomitesTransferStyle(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto clipId = commands::argValue(args, "clipId").toString();
    auto* clip = findPlayerClip(edit, clipId);

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Komites region matches clipId '" + clipId + "'.");

    const auto style = commands::argValue(args, "style").toString().trim();
    if (style.isEmpty())
        return commands::badArgsResult("style must be non-empty", "style");

    const auto oldRecipe = PlayerController::getRecipe(*clip);
    auto params = commands::makeObject();
    commands::setProp(params, "style", style);
    for (const char* keepKey : { "complexity", "intensity", "dynamics", "seed", "humanize" }) {
        if (auto* obj = oldRecipe.getDynamicObject())
            if (obj->hasProperty(juce::Identifier(keepKey)))
                commands::setProp(params, keepKey, obj->getProperty(juce::Identifier(keepKey)));
    }
    if (commands::hasArg(args, "changePatch"))
        commands::setProp(params, "changePatch", static_cast<bool>(commands::argValue(args, "changePatch")));

    juce::String error;
    if (! PlayerController::setParams(*clip, params, &error, labelFor(args, "Transfer Komites Style")))
        return commands::badArgsResult(error.isNotEmpty() ? error : "Failed to transfer style", "style");

    return writeResult("komites.transfer_style", receiptFor(*clip));
}

void replaceSpec(std::vector<CommandSpec>& list, CommandSpec spec)
{
    for (auto& existing : list)
        if (existing.id == spec.id) {
            existing = std::move(spec);
            return;
        }

    list.push_back(std::move(spec));
}

} // namespace

// Player commands beyond the core insert/regenerate set: upgrades, inspection and
// the player-owned extras added by the Komites streams.
void appendPlayerExtraSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "player.upgradeAll", "Upgrade Komites Regions", "reversible", "document",
                     objectSchema({ { "dryRun", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerUpgradeAll(service, args);
                     },
                     true });

    // U-01 (R20 12.1): player.setParams gains an in memory preview, an args dryRun and an
    // actor label. It stays one spec with the core id.
    replaceSpec(list, { "player.setParams", "Set Komites Parameters", "reversible", "document",
                        objectSchema({ { "clipId", stringSchema(1) },
                                       { "params", typeSchema("object") },
                                       { "dryRun", booleanSchema() },
                                       { "actor", stringSchema() } },
                                     { "clipId", "params" }),
                        [](CommandService& service, const juce::var& args)
                        {
                            return handlePlayerSetParams(service, args);
                        },
                        true });

    replaceSpec(list, { "player.convertToMidi", "Convert Komites to MIDI", "reversible", "document",
                        objectSchema({ { "clipId", stringSchema(1) },
                                       { "confirm", booleanSchema() },
                                       { "actor", stringSchema() } },
                                     { "clipId" }),
                        [](CommandService& service, const juce::var& args)
                        {
                            return handlePlayerConvertToMidi(service, args);
                        } });

    list.push_back({ "player.convertBarToMidi", "Convert One Bar to MIDI", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "bar", integerSchema(0) },
                                    { "actor", stringSchema() } },
                                  { "clipId", "bar" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerConvertBarToMidi(service, args);
                     } });

    list.push_back({ "player.copyToNewMidiTrack", "Copy Komites to New MIDI Track", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) }, { "actor", stringSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerCopyToNewMidiTrack(service, args);
                     } });

    list.push_back({ "player.newTake", "New Komites Take", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) }, { "actor", stringSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerNewTake(service, args);
                     } });

    list.push_back({ "player.takes.list", "List Komites Takes", "read", "document",
                     objectSchema({ { "clipId", stringSchema(1) } }, { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerTakesList(service, args);
                     } });

    list.push_back({ "player.takes.pin", "Pin Komites Take", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "seed", integerSchema(0) },
                                    { "pinned", booleanSchema() },
                                    { "actor", stringSchema() } },
                                  { "clipId", "seed" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerTakesPin(service, args);
                     } });

    list.push_back({ "player.setPattern", "Set Drummer Pattern", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "patterns", objectSchema({ { "kickSnare", stringSchema() },
                                                                 { "hats", stringSchema() },
                                                                 { "cymbals", stringSchema() },
                                                                 { "toms", stringSchema() },
                                                                 { "percussion", stringSchema() } }) },
                                    { "actor", stringSchema() } },
                                  { "clipId", "patterns" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerSetPattern(service, args);
                     } });

    list.push_back({ "player.preset.save", "Save Komites Preset", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "name", stringSchema(1) },
                                    { "note", stringSchema() } },
                                  { "clipId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerPresetSave(service, args);
                     } });

    list.push_back({ "player.preset.list", "List Komites Presets", "read", "document",
                     objectSchema({ { "type", enumSchema("string", { "drummer", "percussion", "bass", "keys", "guitar", "synth", "strings", "horns" }) } },
                                  { "type" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerPresetList(service, args);
                     } });

    list.push_back({ "player.preset.apply", "Apply Komites Preset", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "name", stringSchema(1) },
                                    { "actor", stringSchema() } },
                                  { "clipId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerPresetApply(service, args);
                     } });

    list.push_back({ "band.inspect", "Inspect Band Context", "read", "document",
                     objectSchema({ { "startBeat", numberSchema(0.0) },
                                    { "bars", integerSchema(1, kMaxPlayerBars) },
                                    { "trackId", stringSchema(1) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleBandInspect(service, args);
                     } });

    list.push_back({ "player.explain", "Explain Komites", "read", "document",
                     objectSchema({ { "clipId", stringSchema(1) } }, { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerExplain(service, args);
                     } });

    list.push_back({ "exempla.search", "Search Exempla Style Library", "read", "document",
                     objectSchema({ { "instrument", stringSchema() },
                                    { "genre", stringSchema() },
                                    { "meter", stringSchema() },
                                    { "usul", stringSchema() },
                                    { "query", stringSchema() },
                                    { "bpmMin", integerSchema(20, 320) },
                                    { "bpmMax", integerSchema(20, 320) },
                                    { "limit", integerSchema(1, 100) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleExemplaSearch(service, args);
                     } });

    list.push_back({ "arrangement.audit_interplay", "Audit Band Interplay", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleArrangementAuditInterplay(service, args);
                     } });

    list.push_back({ "komites.transfer_style", "Transfer Komites Style", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "style", stringSchema(1) },
                                    { "changePatch", booleanSchema() },
                                    { "actor", stringSchema() } },
                                  { "clipId", "style" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleKomitesTransferStyle(service, args);
                     } });
}

} // namespace kantus
