#include "tests/AuditAgentSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"

#include <juce_core/juce_core.h>

#include <cstdint>
#include <optional>

namespace kantus::tests {

namespace {

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* obj = target.getDynamicObject())
        obj->setProperty(name, value);
}

juce::var property(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(name);

    return {};
}

// Adds a MIDI track with one clip and returns both ids. Empty strings on failure.
void addTrackWithClip(CommandService& service, juce::String& trackId, juce::String& clipId)
{
    auto trackArgs = makeObject();
    setProp(trackArgs, "name", "Audit Agent Track");
    setProp(trackArgs, "kind", "midi");
    const auto track = service.execute("track.create", trackArgs, "audit-agent-track");
    trackId = property(track.readback, "trackId").toString();

    if (trackId.isEmpty())
        return;

    auto clipArgs = makeObject();
    setProp(clipArgs, "trackId", trackId);
    setProp(clipArgs, "name", "Audit Agent Clip");
    auto start = makeObject();
    setProp(start, "bar", 1);
    setProp(clipArgs, "start", start);
    setProp(clipArgs, "lengthBars", 1);
    const auto clip = service.execute("clip.createMidi", clipArgs, "audit-agent-clip");
    clipId = property(clip.readback, "clipId").toString();
}

juce::var renameArgs(const juce::String& trackId, const juce::String& name)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "name", name);
    return args;
}

} // namespace

void runAuditAgentSelfTests(AudioSession& session, const CheckFn& check)
{
    CommandService service(session);

    juce::String trackId;
    juce::String clipId;
    addTrackWithClip(service, trackId, clipId);

    // M3. An undoable command that also calls notifySessionMutated moves the document
    // revision by exactly one, and the next expectedRevision taken from its result is accepted.
    {
        const auto revisionBefore = service.getRevision();

        auto aliasArgs = makeObject();
        setProp(aliasArgs, "clipId", clipId);
        setProp(aliasArgs, "startBeat", 16.0);
        const auto alias = service.execute("clip.createAlias", aliasArgs, "audit-m3-alias");
        const auto revisionAfterAlias = alias.revision;

        const auto rename = service.execute("track.rename", renameArgs(trackId, "Audit M3 Renamed"),
                                            "audit-m3-rename");

        const bool ok = alias.status == "applied_verified"
                        && revisionAfterAlias == revisionBefore + 1
                        && rename.status == "applied_verified"
                        && rename.revision == revisionAfterAlias + 1;

        check("Audit M3 undoable command bumps the document revision exactly once", ok);

        const auto next = service.execute("track.rename", renameArgs(trackId, "Audit M3 Again"),
                                          "audit-m3-next", rename.revision);
        check("Audit M3 next expectedRevision taken from a result is accepted",
              next.status == "applied_verified" && next.errorCode.isEmpty());
    }

    // M3. Runtime commands do not move the document revision.
    {
        const auto revisionBefore = service.getRevision();
        const auto stop = service.execute("transport.stop", juce::var(), "audit-m3-stop");

        check("Audit M3 transport commands do not change the document revision",
              stop.status == "runtime" && service.getRevision() == revisionBefore);
    }

    // M4. A screenshot path outside the allowed roots is rejected before any capture runs.
    {
        auto args = makeObject();
        setProp(args, "path", "C:\\Windows\\audit-m4-denied.png");
        const auto result = service.execute("ui.screenshot", args, "audit-m4-deny");

        check("Audit M4 screenshot path outside the allowed roots is rejected",
              result.status == "rejected" && result.errorCode == "rejected.bad_args");
    }

    // M4. A relative path resolves under the agent output root, and a path that climbs
    //     out of it does not.
    {
        const auto root = getAgentOutputRoot();
        juce::File inside;
        juce::File escaped;
        const bool insideOk = resolveAgentOutputPath("audit-m4/shot.png", inside);
        const bool escapedOk = resolveAgentOutputPath("..\\..\\..\\..\\..\\..\\audit-m4.png", escaped);

        check("Audit M4 relative path lands in the agent output root",
              insideOk && inside.isAChildOf(root) && ! escapedOk);
    }

    // M5. session.commit without an expectedRevision from session.checkout is rejected.
    {
        auto args = makeObject();
        setProp(args, "xml", "<EDIT></EDIT>");
        const auto result = service.execute("session.commit", args, "audit-m5-missing");

        check("Audit M5 session.commit without expectedRevision is rejected",
              result.status == "rejected" && result.errorCode == "rejected.bad_args");
    }

    // M5. The checkout revision is accepted, so an agent that checked out can commit.
    {
        const auto checkout = service.execute("session.checkout", juce::var(), "audit-m5-checkout");
        auto args = makeObject();
        setProp(args, "xml", property(checkout.readback, "xml"));
        const auto commit = service.execute("session.commit", args, "audit-m5-commit",
                                            checkout.revision);

        check("Audit M5 session.commit with the checkout revision is accepted",
              commit.status == "applied_verified");
    }

    // L3. A requestId reused for a different op returns a rejection, not the old result.
    {
        const auto first = service.execute("track.rename", renameArgs(trackId, "Audit L3 Name"),
                                           "audit-l3-reuse");
        const auto reused = service.execute("state.get", juce::var(), "audit-l3-reuse");

        check("Audit L3 requestId reuse with another op is rejected",
              first.status == "applied_verified"
                  && reused.status == "rejected"
                  && reused.errorCode == "rejected.bad_args"
                  && reused.errorMessage.contains("requestId was already used for track.rename"));
    }

    // L3. A stale revision rejection is not cached, so a retry with the right revision runs.
    {
        const auto stale = service.execute("track.rename", renameArgs(trackId, "Audit L3 Stale"),
                                           "audit-l3-stale", service.getRevision() + 100);
        const auto retry = service.execute("track.rename", renameArgs(trackId, "Audit L3 Retry"),
                                           "audit-l3-stale", service.getRevision());

        check("Audit L3 stale revision rejection is not cached",
              stale.errorCode == "rejected.stale_revision"
                  && retry.status == "applied_verified"
                  && retry.errorCode.isEmpty());
    }

    if (trackId.isNotEmpty()) {
        auto deleteArgs = makeObject();
        setProp(deleteArgs, "trackId", trackId);
        service.execute("track.delete", deleteArgs, "audit-agent-cleanup", std::nullopt, false, true);
    }
}

} // namespace kantus::tests
