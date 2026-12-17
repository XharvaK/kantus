#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

class PluginHostManager;
class ProjectController;

/** One track a project template creates. */
struct TemplateTrack {
    juce::String name;
    juce::String kind; // "audio" or "midi"
    std::vector<juce::String> plugins; // Built-in plugin type names, in insert order.
    int instrumentPreset = 0;
    float volumeDb = 0.0f;
    float pan = 0.0f;
};

/** One built-in or saved .kantustemplate folder. */
struct ProjectTemplate {
    juce::String id;
    juce::String name;
    juce::String description;
    double bpm = 120.0;
    int numerator = 4;
    int denominator = 4;
    std::vector<TemplateTrack> tracks;
    juce::File folder;
};

/**
    Built-in project templates and the New Project from Template path.

    A .kantustemplate folder holds a template.json manifest: format version, display name,
    tempo and the ordered track list with the built-in plugins each track starts with.
    Applying a template resets the Edit the same way a new project does (master EQ and
    safety limiter included) and starts a clean undo history.
*/
class ProjectTemplates final {
public:
    /** resources/templates, using the same resource discovery as the patch library. */
    static juce::File templatesRoot();

    /** Every template folder under templatesRoot, sorted by display name. */
    static std::vector<ProjectTemplate> loadAll();

    /** Finds a template by id, display name or folder name. A folder path also loads. */
    static std::optional<ProjectTemplate> load(const juce::String& idOrName);

    /** Loads one .kantustemplate folder (a template.json path is accepted as well). */
    static std::optional<ProjectTemplate> loadFromFolder(const juce::File& folder);

    /** Resets the Edit and builds the template tracks and plugins. One new project. */
    static bool applyToEdit(te::Edit& edit,
                            ProjectController& controller,
                            PluginHostManager& host,
                            const ProjectTemplate& projectTemplate,
                            juce::String* error = nullptr);

    /** Writes the open Edit as <parentFolder>/<displayName>.kantustemplate. */
    static bool saveFromEdit(te::Edit& edit,
                             const juce::String& displayName,
                             const juce::File& parentFolder,
                             juce::String* error = nullptr);

    /** Lowercase id from a display name: letters and digits kept, runs of others become one dash. */
    static juce::String slugify(const juce::String& text);

    /** True for a plain template name: no folder separators, no ".." and no drive colon. */
    static bool isValidTemplateName(const juce::String& text);
};

} // namespace kantus
