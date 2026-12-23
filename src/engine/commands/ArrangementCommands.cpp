#include "engine/commands/CommandModules.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/LeadIns.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <algorithm>

namespace kantus {

namespace {

using namespace commands;

juce::var sectionListReadback(const te::Edit& edit)
{
    auto rows = makeArray();
    const auto sections = ArrangementController::getSections(edit);

    for (const auto& section : sections) {
        auto row = makeObject();
        setProp(row, "markerId", section.markerId);
        setProp(row, "name", section.name);
        setProp(row, "startBeat", section.startBeat);
        setProp(row, "endBeat", section.endBeat);
        if (const auto leadIn = LeadIns::describe(edit, section.markerId); leadIn.isNotEmpty())
            setProp(row, "leadIn", leadIn);
        addToArray(rows, row);
    }

    auto readback = makeObject();
    setProp(readback, "sections", rows);
    setProp(readback, "count", static_cast<int>(sections.size()));
    return readback;
}

CommandResult mutationResult(const te::Edit& edit, const ArrangementController::Result& result)
{
    if (! result.ok) {
        const auto code = result.errorCode == "noSuchSection"
                              ? juce::String("rejected.not_found")
                              : juce::String("rejected.bad_args");
        return rejectedResult(code, result.message);
    }

    auto readback = sectionListReadback(edit);
    setProp(readback, "markerId", result.markerId);
    setProp(readback, "cleared", result.cleared);
    setProp(readback, "removed", result.removed);

    CommandResult out;
    out.status = "applied_verified";
    out.readback = readback;
    return out;
}

int intArg(const juce::var& args, const char* name, int defaultValue = 0)
{
    return hasArg(args, name) ? static_cast<int>(argValue(args, name)) : defaultValue;
}

double numberArg(const juce::var& args, const char* name, double defaultValue = 0.0)
{
    return hasArg(args, name) ? static_cast<double>(argValue(args, name)) : defaultValue;
}

CommandResult handleSectionList(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(args);
    const auto& edit = service.getSession().getEdit();

    CommandResult result;
    result.status = "applied";
    result.readback = sectionListReadback(edit);
    return result;
}

CommandResult handleSectionMove(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::moveSection(edit,
                                                           session.getProjectController(),
                                                           intArg(args, "markerId"),
                                                           intArg(args, "beforeMarkerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionCopy(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::copySection(edit,
                                                           session.getProjectController(),
                                                           intArg(args, "markerId"),
                                                           intArg(args, "beforeMarkerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionDelete(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::deleteSection(edit,
                                                             session.getProjectController(),
                                                             intArg(args, "markerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionInsert(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::insertSection(edit,
                                                             session.getProjectController(),
                                                             intArg(args, "beforeMarkerId"),
                                                             numberArg(args, "lengthBeats"));
    return mutationResult(edit, result);
}

CommandResult handleSectionDouble(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::doubleSection(edit,
                                                             session.getProjectController(),
                                                             intArg(args, "markerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionSplit(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::splitSection(edit,
                                                            session.getProjectController(),
                                                            intArg(args, "markerId"),
                                                            numberArg(args, "atBeat"));
    return mutationResult(edit, result);
}

CommandResult handleBarsCopy(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto barStart = [&](const char* name, int after) {
        return tempoGrid::beatForBarNumber(edit.tempoSequence, intArg(args, name, 1) + after);
    };
    const auto result = ArrangementController::copyBars(edit, session.getProjectController(),
                                                        barStart("fromBar", 0), barStart("toBar", 1), barStart("atBar", 0));
    auto out = mutationResult(edit, result);
    if (result.ok)
        setProp(out.readback, "madeRoom", result.madeRoom);
    return out;
}

double barStart(const te::Edit& edit, int bar)
{
    return tempoGrid::beatForBarNumber(edit.tempoSequence, bar);
}

CommandResult handleBarsInsert(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const int at = intArg(args, "atBar", 1), bars = intArg(args, "bars", 1), grows = intArg(args, "markerId");
    const double atBeat = barStart(edit, at);
    // The new bars are as long as the bars there, whatever the time signature.
    const double barLength = barStart(edit, at + 1) - atBeat;
    return mutationResult(edit, ArrangementController::insertBars(edit, session.getProjectController(), atBeat, bars * barLength, grows));
}

CommandResult handleBarsDelete(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    return mutationResult(edit, ArrangementController::deleteBars(edit, session.getProjectController(),
                                                                  barStart(edit, intArg(args, "fromBar", 1)), barStart(edit, intArg(args, "toBar", 1) + 1)));
}

/** What happens in the last beats before a section. A part that isn't named stays as it is. */
CommandResult handleSectionLeadIn(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const int markerId = intArg(args, "markerId");
    auto leadIn = LeadIns::get(edit, markerId);

    const auto change = [&](const char* name, std::initializer_list<LeadInPart> parts) {
        if (! hasArg(args, name))
            return;
        const double beats = numberArg(args, name);
        for (const auto part : parts)
            leadIn[part] = beats < 0.0 ? LeadIns::usualBeats(edit, markerId, part) : beats;
    };
    change("buildUp", { LeadInPart::roll, LeadInPart::sweep, LeadInPart::swell });
    change("roll", { LeadInPart::roll });
    change("sweep", { LeadInPart::sweep });
    change("swell", { LeadInPart::swell });
    change("tape", { LeadInPart::tape });
    change("stop", { LeadInPart::stop });
    if (hasArg(args, "levelDb"))
        leadIn.levelDb = numberArg(args, "levelDb");

    if (hasArg(args, "playsThrough")) {
        leadIn.playsThrough.clear();
        if (const auto* ids = argValue(args, "playsThrough").getArray())
            for (const auto& id : *ids) {
                const auto* track = te::findAudioTrackForID(edit, te::EditItemID::fromString(id.toString()));
                if (track == nullptr)
                    return rejectedResult("rejected.not_found", "No track with that id.");
                leadIn.playsThrough.push_back(track->itemID);
            }
    }

    const auto result = LeadIns::set(edit, markerId, leadIn);
    if (! result.ok)
        return rejectedResult(result.errorCode == "noSuchSection" ? "rejected.not_found" : "rejected.bad_args", result.message);

    auto readback = makeObject();
    setProp(readback, "markerId", markerId);
    setProp(readback, "leadIn", LeadIns::describe(edit, markerId));
    const auto now = LeadIns::get(edit, markerId);
    for (const auto part : kLeadInParts)
        setProp(readback, LeadIns::idOf(part).toRawUTF8(), now[part]);

    CommandResult out;
    out.status = "applied_verified";
    out.readback = readback;
    return out;
}

/** A track rests in a section or between two beats, or plays there again. */
CommandResult handleTrackRest(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* track = te::findAudioTrackForID(edit, te::EditItemID::fromString(argValue(args, "trackId").toString()));

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    const auto sections = ArrangementController::getSections(edit);
    double startBeat = numberArg(args, "startBeat"), endBeat = numberArg(args, "endBeat");

    if (hasArg(args, "markerId")) {
        const auto found = std::find_if(sections.begin(), sections.end(),
                                        [id = intArg(args, "markerId")](const auto& section) { return section.markerId == id; });
        if (found == sections.end())
            return rejectedResult("rejected.not_found", "No section with that markerId.");
        startBeat = found->startBeat;
        endBeat = found->endBeat;
    }

    const bool rests = static_cast<bool>(argValue(args, "rests"));
    undo::beginTransaction(edit, rests ? "Rest Track" : "Play Track");
    undo::BatchScope batch;
    const auto result = ArrangementController::restTrack(edit, session.getProjectController(), *track, startBeat, endBeat, rests);

    if (! result.ok)
        return mutationResult(edit, result);

    auto changedSections = makeArray();

    if (auto* players = session.getKomitesController(); players != nullptr && komites::KomitesController::isPlayerTrack(*track)) {
        const auto state = players->getState(*track);

        for (std::size_t i = 0; i < sections.size(); ++i) {
            const auto& section = sections[i];
            if (section.startBeat < startBeat - 0.001 || section.endBeat > endBeat + 0.001)
                continue;

            const bool restsNow = state.has_value()
                                  && std::any_of(state->sections.begin(), state->sections.end(), [&section](const auto& style) {
                                         return style.markerId == section.markerId && style.tacet;
                                     });
            if (restsNow == rests)
                continue;

            auto change = makeObject();
            setProp(change, "trackId", track->itemID.toString());
            setProp(change, "section", static_cast<int>(i) + 1);
            setProp(change, "tacet", rests);
            players->applyCommand("live.sectionStyle", change);
            addToArray(changedSections, section.name);
        }
    }

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "startBeat", startBeat);
    setProp(readback, "endBeat", endBeat);
    setProp(readback, "rests", rests);
    setProp(readback, "playerSections", changedSections);

    CommandResult out;
    out.status = "applied_verified";
    out.readback = readback;
    return out;
}

} // namespace

// Arrangement section commands.
void appendArrangementSpecs(std::vector<CommandSpec>& list)
{
    list.push_back({ "section.list", "List Sections", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionList(service, args);
                     } });

    list.push_back({ "section.move", "Move Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) },
                                    { "beforeMarkerId", integerSchema(0) } },
                                  { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionMove(service, args);
                     } });

    list.push_back({ "section.copy", "Copy Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) },
                                    { "beforeMarkerId", integerSchema(0) } },
                                  { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionCopy(service, args);
                     } });

    list.push_back({ "section.delete", "Delete Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) } }, { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionDelete(service, args);
                     } });

    list.push_back({ "section.insert", "Insert Section", "reversible", "document",
                     objectSchema({ { "beforeMarkerId", integerSchema(0) },
                                    { "lengthBeats", numberSchema(0.0) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionInsert(service, args);
                     } });

    list.push_back({ "section.double", "Double Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) } }, { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionDouble(service, args);
                     } });

    list.push_back({ "section.split", "Split Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) },
                                    { "atBeat", numberSchema(0.0) } },
                                  { "markerId", "atBeat" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionSplit(service, args);
                     } });

    list.push_back({ "section.leadIn", "Lead-In", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) },
                                    { "buildUp", numberSchema(-1.0, LeadIns::kLongestBeats) },
                                    { "roll", numberSchema(-1.0, LeadIns::kLongestBeats) },
                                    { "sweep", numberSchema(-1.0, LeadIns::kLongestBeats) },
                                    { "swell", numberSchema(-1.0, LeadIns::kLongestBeats) },
                                    { "tape", numberSchema(-1.0, LeadIns::kLongestBeats) },
                                    { "stop", numberSchema(-1.0, LeadIns::kLongestBeats) },
                                    { "levelDb", numberSchema(-24.0, 12.0) },
                                    { "playsThrough", arraySchema(stringSchema(1)) } },
                                  { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionLeadIn(service, args);
                     } });

    list.push_back({ "bars.copy", "Copy Bars", "reversible", "document",
                     objectSchema({ { "fromBar", integerSchema(1) },
                                    { "toBar", integerSchema(1) },
                                    { "atBar", integerSchema(1) } },
                                  { "fromBar", "toBar", "atBar" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleBarsCopy(service, args);
                     } });

    list.push_back({ "bars.insert", "Insert Bars", "reversible", "document",
                     objectSchema({ { "atBar", integerSchema(1) }, { "bars", integerSchema(1, 256) }, { "markerId", integerSchema(1) } },
                                  { "atBar", "bars" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleBarsInsert(service, args);
                     } });

    list.push_back({ "bars.delete", "Delete Bars", "reversible", "document",
                     objectSchema({ { "fromBar", integerSchema(1) }, { "toBar", integerSchema(1) } }, { "fromBar", "toBar" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleBarsDelete(service, args);
                     } });

    list.push_back({ "track.rest", "Rest a Track", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "markerId", integerSchema(1) },
                                    { "startBeat", numberSchema(0.0) },
                                    { "endBeat", numberSchema(0.0) },
                                    { "rests", booleanSchema() } },
                                  { "trackId", "rests" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTrackRest(service, args);
                     } });
}

} // namespace kantus
