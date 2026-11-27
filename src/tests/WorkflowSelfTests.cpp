#include "tests/WorkflowSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PatchLibrary.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus::tests {

namespace {

namespace te = tracktion;

using commands::makeObject;
using commands::setProp;

/** A throwaway directory under the system temp folder, removed on scope exit. */
struct ScopedTempDir {
    explicit ScopedTempDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusWorkflowSelfTest_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())))
    {
        dir.createDirectory();
    }

    ~ScopedTempDir() { dir.deleteRecursively(); }

    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    juce::File dir;
};

juce::var propertyOf(const juce::var& value, const char* name)
{
    if (auto* object = value.getDynamicObject())
        return object->getProperty(name);

    return {};
}

int countPluginsOfType(te::Edit& edit, const juce::String& xmlTypeName)
{
    int count = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        for (auto* plugin : track->pluginList)
            if (plugin != nullptr && plugin->getPluginType() == xmlTypeName)
                ++count;
    }

    return count;
}

struct TemplateCase {
    const char* id;
    const char* folderName;
    int trackCount;
    const char* pluginA;
    int countA;
    const char* pluginB;
    int countB;
};

// The acceptance shape of every built-in template: its track count and the plugins that
// must be present once the template opens.
const TemplateCase kTemplateCases[] = {
    { "songwriter", "Songwriter.kantustemplate", 4, "kantusChannelEq", 4, "kantusUtilityTuner", 1 },
    { "beat", "Beat.kantustemplate", 4, "kantusStarterInstrument", 3, "kantusTapeDelay", 1 },
    { "band", "Band.kantustemplate", 6, "kantusStarterInstrument", 2, "kantusStudioDrive", 1 },
    { "podcast-podmic", "Podcast PodMic.kantustemplate", 3, "kantusChannelDynamics", 2,
      "kantusUtilityTuner", 1 },
    { "mix", "Mix.kantustemplate", 8, "kantusChannelEq", 8, "kantusStudioReverb", 1 },
};

void runTemplateTests(const CheckFn& check)
{
    const auto root = PatchLibrary::resourcesRoot().getChildFile("templates");
    AudioSession templateSession(false);
    CommandService service(templateSession);

    bool resourcesOk = true;
    bool openedOk = true;
    juce::StringArray details;

    for (const auto& item : kTemplateCases) {
        const auto folder = root.getChildFile(item.folderName);
        const auto manifest = folder.getChildFile("template.json");

        juce::var parsed;
        const bool parsedOk = manifest.existsAsFile()
                              && juce::JSON::parse(manifest.loadFileAsString(), parsed).wasOk();

        int declaredTracks = 0;

        if (parsedOk)
            if (auto* tracks = parsed.getProperty("tracks", {}).getArray())
                declaredTracks = tracks->size();

        resourcesOk = resourcesOk && parsedOk && declaredTracks == item.trackCount;

        auto args = makeObject();
        setProp(args, "template", item.id);

        const auto result = service.execute("kantus.project.newFromTemplate", args,
                                            juce::String("i01-open-") + item.id);

        auto& edit = templateSession.getEdit();
        const int trackCount = te::getAudioTracks(edit).size();
        const int countA = countPluginsOfType(edit, item.pluginA);
        const int countB = countPluginsOfType(edit, item.pluginB);
        const bool opened = result.status == "applied_verified"
                            && trackCount == item.trackCount
                            && countA >= item.countA
                            && countB >= item.countB;

        openedOk = openedOk && opened;

        if (! opened)
            details.add(juce::String(item.id) + " tracks=" + juce::String(trackCount)
                        + " " + item.pluginA + "=" + juce::String(countA)
                        + " " + item.pluginB + "=" + juce::String(countB)
                        + " status=" + result.status);
    }

    check("Workflow I-01 every built-in template opens with its tracks and plugins"
              + (details.isEmpty() ? juce::String() : " (" + details.joinIntoString("; ") + ")"),
          resourcesOk && openedOk);

    // Save the open project as a template folder, then open that folder by path.
    ScopedTempDir temp("template-round-trip");

    auto saveArgs = makeObject();
    setProp(saveArgs, "name", "I01 Round Trip");
    setProp(saveArgs, "path", temp.dir.getFullPathName());
    const auto saved = service.execute("kantus.project.saveAsTemplate", saveArgs, "i01-save");

    const auto savedFolder = temp.dir.getChildFile("I01 Round Trip.kantustemplate");
    const auto savedManifest = savedFolder.getChildFile("template.json");

    juce::var savedJson;
    const bool savedOk = saved.status == "applied_verified"
                         && savedManifest.existsAsFile()
                         && juce::JSON::parse(savedManifest.loadFileAsString(), savedJson).wasOk();

    int savedTracks = 0;

    if (savedOk)
        if (auto* tracks = savedJson.getProperty("tracks", {}).getArray())
            savedTracks = tracks->size();

    auto reopenArgs = makeObject();
    setProp(reopenArgs, "path", savedFolder.getFullPathName());
    const auto reopened = service.execute("kantus.project.newFromTemplate", reopenArgs, "i01-reopen");

    auto& edit = templateSession.getEdit();
    const bool roundTripOk = savedOk
                             && savedTracks == 8
                             && reopened.status == "applied_verified"
                             && te::getAudioTracks(edit).size() == 8
                             && countPluginsOfType(edit, "kantusChannelEq") >= 8;

    check("Workflow I-01 newFromTemplate and saveAsTemplate round trip", roundTripOk);
}

} // namespace

void runWorkflowSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);

    runTemplateTests(check);
}

} // namespace kantus::tests
