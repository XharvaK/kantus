#include "engine/commands/CommandModules.h"

#include "engine/AudioSession.h"
#include "engine/BandBuilder.h"
#include "engine/KomitesController.h"
#include "engine/PartWriter.h"
#include "engine/PlayAsQueue.h"
#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

namespace {

juce::var runLiveCommand (CommandService& service, const char* id, const juce::var& args)
{
    auto* controller = service.getSession().getKomitesController();

    if (controller == nullptr) {
        auto object = commands::makeObject();
        commands::setProp(object, "ok", false);
        commands::setProp(object, "error", "not_ready");
        commands::setProp(object, "message", "Magenta is not available.");
        return object;
    }

    return controller->applyCommand(id, args);
}

CommandResult wrapLiveReply (const juce::var& reply)
{
    auto* object = reply.getDynamicObject();
    const bool ok = object != nullptr && (bool) object->getProperty("ok");

    CommandResult result;
    result.readback = reply;

    if (ok) {
        result.status = "applied";
    } else {
        result.status = "rejected";
        result.errorCode = object != nullptr ? object->getProperty("error").toString()
                                             : juce::String("rejected.runtime");
        result.errorMessage = object != nullptr ? object->getProperty("message").toString() : juce::String();
    }

    return result;
}

CommandResult handleLiveCommand (CommandService& service, const char* id, const juce::var& args)
{
    return wrapLiveReply(runLiveCommand(service, id, args));
}

juce::var roleSchema()
{
    return commands::enumSchema("string", { "bass", "drums", "other", "bass+drums", "bass+other",
                                            "drums+other", "bass+drums+other" });
}

/** An arrangement section, named (case-insensitive) or numbered as section.list gives it. */
juce::var sectionSchema()
{
    using namespace commands;

    juce::Array<juce::var> forms;
    forms.add (stringSchema (1));
    forms.add (integerSchema (1));

    auto schema = makeObject();
    setProp (schema, "anyOf", juce::var (forms));
    return schema;
}

} // namespace

void appendKomitesLiveSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "live.create", "Add Magenta Player", "reversible", "document",
                     withAnyOf(
                         objectSchema({ { "preset", stringSchema(1) },
                                        { "role", roleSchema() },
                                        { "style", stringSchema() },
                                        { "name", stringSchema() },
                                        { "sections",
                                          arraySchema (objectSchema ({ { "section", sectionSchema() },
                                                                       { "style", stringSchema() },
                                                                       { "tacet", booleanSchema() } },
                                                                     { "section" })) } },
                                      {}),
                         { requiredBranch({ "preset" }), requiredBranch({ "role" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.create", args);
                     } });

    list.push_back({ "live.band", "Set Up a Band", "reversible", "document",
                     objectSchema({ { "players",
                                      arraySchema (objectSchema ({ { "instrument",
                                                                     enumSchema ("string",
                                                                                 { "drums", "bass", "drums+bass",
                                                                                   "keys", "guitar" }) },
                                                                   { "preset", stringSchema() },
                                                                   { "name", stringSchema() },
                                                                   { "style", stringSchema() } }),
                                                    1, 8) },
                                    { "feel", stringSchema() },
                                    { "tempo", numberSchema (30.0, 300.0) },
                                    { "sections", arraySchema (objectSchema ({ { "name", stringSchema(1) },
                                                                               { "bars", integerSchema (1, 64) } },
                                                                             { "name", "bars" }),
                                                               1, 32) },
                                    { "chords", stringSchema() },
                                    { "listensTo", arraySchema(stringSchema(1)) },
                                    { "live", booleanSchema() },
                                    { "onlyIn", arraySchema(integerSchema(1), 1, 64) },
                                    { "mode", enumSchema("string", { "update_or_create", "add" }) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return wrapLiveReply (BandBuilder::applyLiveBand(service.getSession(), args));
                     } });

    list.push_back({ "live.set", "Change a Player", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "preset", stringSchema(1) },
                                    { "role", roleSchema() },
                                    { "style", stringSchema() },
                                    { "styleLevels", integerSchema(1, 12) },
                                    { "follow", numberSchema(0.0, 3.0) },
                                    { "followChords", booleanSchema() },
                                    { "interact", numberSchema(0.0, 1.0) },
                                    { "styleAmount", numberSchema(0.0, 4.0) },
                                    { "variation", numberSchema(0.6, 1.4) },
                                    { "roleStrength", numberSchema(0.0, 6.0) },
                                    { "range", integerSchema(5, 100) },
                                    { "seed", integerSchema() },
                                    { "tacet", booleanSchema() },
                                    { "tighterStyle", booleanSchema() },
                                    { "mirror", numberSchema(-1.0, 1.0) },
                                    { "mirrorMode", enumSchema("string", { "guided", "classic" }) },
                                    { "coarseStyle", numberSchema(-1.0, 1.0) },
                                    { "fineStyle", numberSchema(-1.0, 1.0) },
                                    { "styleLink", booleanSchema() },
                                    { "cutoff", integerSchema(0, 12) },
                                    { "memory", numberSchema(0.5, 1.0) },
                                    { "nudge", arraySchema(integerSchema(0, 1023), 3) },
                                    { "wander", numberSchema(0.0) },
                                    { "listenFirstFrames", integerSchema(0) },
                                    { "listensTo", arraySchema(stringSchema(1)) },
                                    { "lapStyles", arraySchema(stringSchema(0)) },
                                    { "live", booleanSchema() } },
                                  { "trackId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.set", args);
                     } });

    list.push_back({ "live.sectionStyle", "Style for a Section", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "section", sectionSchema() },
                                    { "style", stringSchema() },
                                    { "tacet", booleanSchema() },
                                    { "energy", enumSchema ("string", { "auto", "low", "med", "high" }) },
                                    { "clear", booleanSchema() } },
                                  { "trackId", "section" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.sectionStyle", args);
                     } });

    list.push_back({ "live.arrange", "Arrange the Players", "reversible", "document",
                     objectSchema({ { "sections",
                                      arraySchema (objectSchema ({ { "section", sectionSchema() },
                                                                   { "players",
                                                                     arraySchema (objectSchema ({ { "trackId", stringSchema(1) },
                                                                                                  { "style", stringSchema() },
                                                                                                  { "tacet", booleanSchema() },
                                                                                                  { "clear", booleanSchema() } },
                                                                                                { "trackId" }),
                                                                                  1, 16) } },
                                                                 { "section", "players" }),
                                                    1, 64) } },
                                   { "sections" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.arrange", args);
                     } });

    list.push_back({ "live.write", "Write a Part", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "section", sectionSchema() },
                                    { "startBeat", numberSchema(0.0) },
                                    { "endBeat", numberSchema(0.0) },
                                    { "style", stringSchema(1) },
                                    { "changed", booleanSchema() },
                                    { "cancel", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return wrapLiveReply (komites::PartWriter::applyCommand (service.getSession(), args));
                     } });

    list.push_back({ "live.playAs", "Play a Part as Another Instrument", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "clipId", stringSchema(1) },
                                    { "as", stringSchema(1) },
                                    { "closeness", numberSchema(0.0, 1.0) },
                                    { "keepOriginal", booleanSchema() },
                                    { "cancel", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return wrapLiveReply(PlayAsQueue::applyCommand(service.getSession(), args));
                     } });

    list.push_back({ "live.keepLast", "Keep the Last Pass", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) } }, { "trackId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.keepLast", args);
                     } });

    list.push_back({ "live.toMidi", "Turn a Take into Notes", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "clipId", stringSchema(1) } },
                                  { "trackId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.toMidi", args);
                     } });

    list.push_back({ "live.freeze", "Freeze a Player", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "on", booleanSchema() } },
                                  { "trackId", "on" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.freeze", args);
                     } });

    list.push_back({ "live.jam", "Jam", "reversible", "document",
                     objectSchema({ { "on", booleanSchema() } }, { "on" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.jam", args);
                     } });

    list.push_back({ "live.jamKeep", "Keep the Jam", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "seconds", numberSchema(0.0) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.jamKeep", args);
                     } });

    list.push_back({ "live.status", "Magenta Status", "read", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLiveCommand(service, "live.status", args);
                     },
                     false,
                     false });
}

} // namespace kantus
