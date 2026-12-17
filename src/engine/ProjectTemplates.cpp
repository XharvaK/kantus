#include "engine/ProjectTemplates.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <vector>

namespace kantus {

namespace {

constexpr int kTemplateFormatVersion = 1;

const juce::Identifier kTrackKindProp("kantusTrackKind");
const juce::Identifier kKitRoleProp("kantusKitRole");
const juce::Identifier kDrumKitProp("kantusDrumKit");
const juce::Identifier kStackRoleProp("kantusStackRole");

bool isInternalTrack(const te::AudioTrack& track)
{
    if (PluginHostManager::isSidechainKeyBus(track))
        return true;

    if (ProjectController::isAuxBusTrack(track))
        return true;

    if (! track.state.getProperty(kKitRoleProp).isVoid())
        return true;

    if (track.state.getProperty(kStackRoleProp).toString() == "midiConductor")
        return true;

    for (auto* parent = track.getParentFolderTrack(); parent != nullptr;
         parent = parent->getParentFolderTrack())
        if (static_cast<bool>(parent->state.getProperty(kDrumKitProp, false)))
            return true;

    return false;
}

bool failWith(juce::String* error, const juce::String& message)
{
    if (error != nullptr)
        *error = message;

    return false;
}

bool parseTemplateFile(const juce::File& folder, ProjectTemplate& out, juce::String* error);

} // namespace

juce::File ProjectTemplates::templatesRoot()
{
    return PatchLibrary::resourcesRoot().getChildFile("templates");
}

juce::String ProjectTemplates::slugify(const juce::String& text)
{
    juce::String slug;
    bool lastWasDash = false;

    for (auto character : text.trim().toLowerCase())
    {
        if (juce::CharacterFunctions::isLetterOrDigit(character)) {
            slug << character;
            lastWasDash = false;
        } else if (! lastWasDash) {
            slug << '-';
            lastWasDash = true;
        }
    }

    while (slug.endsWithChar('-'))
        slug = slug.dropLastCharacters(1);

    return slug;
}

bool ProjectTemplates::isValidTemplateName(const juce::String& text)
{
    const auto name = text.trim();

    return name.isNotEmpty()
           && ! name.startsWithChar('.')
           && ! name.containsAnyOf("/\\:")
           && ! name.contains("..");
}

std::optional<ProjectTemplate> ProjectTemplates::loadFromFolder(const juce::File& folderIn)
{
    auto folder = folderIn;

    if (folder.existsAsFile() && folder.getFileName().equalsIgnoreCase("template.json"))
        folder = folder.getParentDirectory();

    if (! folder.isDirectory())
        return std::nullopt;

    ProjectTemplate result;

    if (! parseTemplateFile(folder, result, nullptr))
        return std::nullopt;

    return result;
}

std::vector<ProjectTemplate> ProjectTemplates::loadAll()
{
    std::vector<ProjectTemplate> templates;

    const auto root = templatesRoot();

    if (! root.isDirectory())
        return templates;

    for (const auto& folder : root.findChildFiles(juce::File::findDirectories, false,
                                                  "*.kantustemplate"))
    {
        ProjectTemplate projectTemplate;

        if (parseTemplateFile(folder, projectTemplate, nullptr))
            templates.push_back(projectTemplate);
    }

    std::sort(templates.begin(), templates.end(),
              [](const ProjectTemplate& a, const ProjectTemplate& b) {
                  return a.name.compareIgnoreCase(b.name) < 0;
              });

    return templates;
}

std::optional<ProjectTemplate> ProjectTemplates::load(const juce::String& idOrName)
{
    const auto wanted = idOrName.trim();

    if (wanted.isEmpty())
        return std::nullopt;

    if (wanted.endsWithIgnoreCase(".kantustemplate") || juce::File(wanted).isDirectory())
        return loadFromFolder(juce::File(wanted));

    for (const auto& projectTemplate : loadAll()) {
        if (projectTemplate.id.equalsIgnoreCase(wanted)
            || projectTemplate.name.equalsIgnoreCase(wanted)
            || projectTemplate.folder.getFileNameWithoutExtension().equalsIgnoreCase(wanted))
            return projectTemplate;
    }

    return std::nullopt;
}

bool ProjectTemplates::applyToEdit(te::Edit& edit,
                                   ProjectController& controller,
                                   PluginHostManager& host,
                                   const ProjectTemplate& projectTemplate,
                                   juce::String* error)
{
    if (projectTemplate.tracks.empty())
        return failWith(error, "The template has no tracks.");

    for (const auto& track : projectTemplate.tracks) {
        if (track.name.trim().isEmpty())
            return failWith(error, "A template track has no name.");

        if (track.kind != "audio" && track.kind != "midi")
            return failWith(error, "Template track '" + track.name + "' is neither audio nor midi.");
    }

    // Reset the same way a new project does, so every template starts with the master
    // Channel EQ and safety limiter, then replace the two starter tracks.
    controller.resetToEmptyProject(host);

    juce::Array<te::Track*> staleTracks;

    for (auto* track : te::getAllTracks(edit))
        if (track != nullptr && ! te::TrackList::isFixedTrack(track->state))
            staleTracks.add(track);

    for (int i = staleTracks.size(); --i >= 0;)
        edit.deleteTrack(staleTracks.getUnchecked(i));

    if (auto* tempo = edit.tempoSequence.getTempo(0))
        tempo->setBpm(projectTemplate.bpm);
    if (auto* sig = edit.tempoSequence.getTimeSig(0)) {
        sig->numerator = juce::jlimit(1, 32, projectTemplate.numerator);
        sig->denominator = juce::jlimit(1, 32, projectTemplate.denominator);
    }

    for (const auto& spec : projectTemplate.tracks) {
        auto* track = spec.kind == "midi" ? controller.addMidiTrack(spec.name)
                                          : controller.addAudioTrack(spec.name);

        if (track == nullptr)
            return failWith(error, "The engine could not create template track '" + spec.name + "'.");

        if (auto* vol = track->getVolumePlugin()) {
            vol->setVolumeDb(juce::jlimit(-100.0f, 12.0f, spec.volumeDb));
            vol->setPan(juce::jlimit(-1.0f, 1.0f, spec.pan));
        }

        for (const auto& pluginType : spec.plugins) {
            auto inserted = host.insertBuiltInOnTrack(*track, pluginType, -1);

            if (inserted == nullptr)
                return failWith(error, "The engine could not insert " + pluginType
                                           + " on template track '" + spec.name + "'.");

            if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(inserted.get()))
                starter->setPreset(spec.instrumentPreset);
        }
    }

    edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
    undo::clearHistory(edit);
    return true;
}

bool ProjectTemplates::saveFromEdit(te::Edit& edit,
                                    const juce::String& displayName,
                                    const juce::File& parentFolder,
                                    juce::String* error)
{
    const auto name = displayName.trim();

    if (name.isEmpty())
        return failWith(error, "A template name is required.");

    if (! isValidTemplateName(name) || slugify(name).isEmpty())
        return failWith(error, "The template name must be a plain name without folders, colons or dots.");

    auto parent = parentFolder;

    if (parent == juce::File())
        parent = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                     .getChildFile("Kantus")
                     .getChildFile("Templates");

    if (! parent.exists() && ! parent.createDirectory().wasOk())
        return failWith(error, "The template folder could not be created: "
                                   + parent.getFullPathName());

    ProjectTemplate projectTemplate;
    projectTemplate.id = slugify(name);
    projectTemplate.name = name;
    projectTemplate.folder = parent.getChildFile(name + ".kantustemplate");

    if (auto* tempo = edit.tempoSequence.getTempo(0))
        projectTemplate.bpm = tempo->getBpm();
    if (auto* sig = edit.tempoSequence.getTimeSig(0)) {
        projectTemplate.numerator = juce::jlimit(1, 32, sig->numerator.get());
        projectTemplate.denominator = juce::jlimit(1, 32, sig->denominator.get());
    }

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr || isInternalTrack(*track))
            continue;

        TemplateTrack spec;
        spec.name = track->getName();
        spec.kind = ProjectController::isMidiTrack(*track) ? "midi" : "audio";
        if (auto* vol = track->getVolumePlugin()) {
            spec.volumeDb = vol->getVolumeDb();
            spec.pan = vol->getPan();
        }

        for (auto* plugin : track->pluginList) {
            if (plugin == nullptr)
                continue;

            const auto type = plugin->getPluginType();

            if (! type.startsWith("kantus") || type == "kantusTrim")
                continue;

            spec.plugins.push_back(type);

            if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin))
                spec.instrumentPreset = starter->getPreset();
        }

        projectTemplate.tracks.push_back(std::move(spec));
    }

    if (projectTemplate.tracks.empty())
        return failWith(error, "The project has no tracks to save in a template.");

    if (! projectTemplate.folder.exists() && ! projectTemplate.folder.createDirectory().wasOk())
        return failWith(error, "The template folder could not be created: "
                                   + projectTemplate.folder.getFullPathName());

    juce::var root(new juce::DynamicObject());
    auto* object = root.getDynamicObject();
    object->setProperty("formatVersion", kTemplateFormatVersion);
    object->setProperty("id", projectTemplate.id);
    object->setProperty("name", projectTemplate.name);
    object->setProperty("description", "Saved from " + name);
    object->setProperty("bpm", projectTemplate.bpm);
    object->setProperty("numerator", projectTemplate.numerator);
    object->setProperty("denominator", projectTemplate.denominator);

    juce::Array<juce::var> tracks;

    for (const auto& spec : projectTemplate.tracks) {
        juce::var trackVar(new juce::DynamicObject());
        auto* trackObject = trackVar.getDynamicObject();
        trackObject->setProperty("name", spec.name);
        trackObject->setProperty("kind", spec.kind);
        trackObject->setProperty("volumeDb", static_cast<double>(spec.volumeDb));
        trackObject->setProperty("pan", static_cast<double>(spec.pan));

        if (spec.kind == "midi")
            trackObject->setProperty("preset", spec.instrumentPreset);

        juce::Array<juce::var> plugins;

        for (const auto& pluginType : spec.plugins)
            plugins.add(pluginType);

        trackObject->setProperty("plugins", juce::var(plugins));
        tracks.add(trackVar);
    }

    object->setProperty("tracks", juce::var(tracks));

    const auto manifest = projectTemplate.folder.getChildFile("template.json");

    if (! manifest.replaceWithText(juce::JSON::toString(root, true)))
        return failWith(error, "The template manifest could not be written: "
                                   + manifest.getFullPathName());

    return true;
}

namespace {

bool parseTemplateFile(const juce::File& folder, ProjectTemplate& out, juce::String* error)
{
    const auto manifest = folder.getChildFile("template.json");

    if (! manifest.existsAsFile())
        return failWith(error, "No template.json in " + folder.getFullPathName());

    juce::var parsed;
    const auto parsedResult = juce::JSON::parse(manifest.loadFileAsString(), parsed);

    if (parsedResult.failed() || ! parsed.isObject())
        return failWith(error, "The template manifest is not a JSON object: "
                                   + manifest.getFullPathName());

    const int formatVersion = static_cast<int>(parsed.getProperty("formatVersion", 0));

    if (formatVersion != kTemplateFormatVersion)
        return failWith(error, "The template format version is not supported: "
                                   + juce::String(formatVersion));

    ProjectTemplate projectTemplate;
    projectTemplate.id = parsed.getProperty("id", {}).toString().trim().toLowerCase();
    projectTemplate.name = parsed.getProperty("name", {}).toString().trim();
    projectTemplate.description = parsed.getProperty("description", {}).toString();
    projectTemplate.bpm = static_cast<double>(parsed.getProperty("bpm", 120.0));
    projectTemplate.numerator = juce::jlimit(1, 32, static_cast<int>(parsed.getProperty("numerator", 4)));
    projectTemplate.denominator = juce::jlimit(1, 32, static_cast<int>(parsed.getProperty("denominator", 4)));
    projectTemplate.folder = folder;

    if (projectTemplate.id.isEmpty())
        projectTemplate.id = ProjectTemplates::slugify(projectTemplate.name);

    if (projectTemplate.name.isEmpty())
        projectTemplate.name = folder.getFileNameWithoutExtension();

    if (projectTemplate.id.isEmpty() || projectTemplate.name.isEmpty())
        return failWith(error, "The template needs an id and a name.");

    if (projectTemplate.bpm <= 0.0)
        projectTemplate.bpm = 120.0;

    auto* tracks = parsed.getProperty("tracks", {}).getArray();

    if (tracks == nullptr || tracks->isEmpty())
        return failWith(error, "The template has no tracks.");

    for (const auto& trackVar : *tracks) {
        TemplateTrack spec;
        spec.name = trackVar.getProperty("name", {}).toString().trim();
        spec.kind = trackVar.getProperty("kind", "audio").toString().trim().toLowerCase();

        if (spec.name.isEmpty())
            return failWith(error, "A template track has no name.");

        if (spec.kind != "audio" && spec.kind != "midi")
            return failWith(error, "Template track '" + spec.name + "' is neither audio nor midi.");

        spec.instrumentPreset = juce::jlimit(0, 32,
                                             static_cast<int>(trackVar.getProperty("preset", 0)));
        spec.volumeDb = juce::jlimit(-100.0f, 12.0f,
                                     static_cast<float>(trackVar.getProperty("volumeDb", 0.0)));
        spec.pan = juce::jlimit(-1.0f, 1.0f,
                                static_cast<float>(trackVar.getProperty("pan", 0.0)));

        if (auto* plugins = trackVar.getProperty("plugins", {}).getArray())
            for (const auto& pluginType : *plugins)
                if (pluginType.toString().trim().isNotEmpty())
                    spec.plugins.push_back(pluginType.toString().trim());

        projectTemplate.tracks.push_back(std::move(spec));
    }

    out = std::move(projectTemplate);
    return true;
}

} // namespace

} // namespace kantus
