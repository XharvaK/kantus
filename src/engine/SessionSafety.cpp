#include "engine/SessionSafety.h"

#include "engine/ProjectController.h"

#include <algorithm>

namespace kantus {

namespace {

constexpr const char* kAutosaveBundleSuffix = ".autosave.kantus";
constexpr const char* kBundleEditFileName = "project.tracktionedit";

bool isPlainEditProject(const juce::File& file)
{
    return file != juce::File{}
           && !file.isDirectory()
           && file.hasFileExtension("tracktionedit");
}

} // namespace

//==============================================================================
// RED stage: this translation unit is a behaviour stub. The session safety
// self-tests are expected to fail until the real implementation lands.

SessionSafety::SessionSafety(ProjectController& controllerToUse, te::Edit& editToWatch)
    : controller(&controllerToUse)
{
    edit = &editToWatch;
}

SessionSafety::~SessionSafety() = default;

void SessionSafety::setEdit(te::Edit& newEdit)
{
    edit = &newEdit;
}

void SessionSafety::attachToEdit() {}
void SessionSafety::detachFromEdit() {}
void SessionSafety::changeListenerCallback(juce::ChangeBroadcaster*) {}

void SessionSafety::setAutosaveIntervalSeconds(double seconds)
{
    settings.autosaveIntervalSeconds = juce::jlimit(1.0, 3600.0, seconds);
}

void SessionSafety::setUndoHistoryDepth(int maxActions)
{
    settings.undoHistoryActions = juce::jlimit(1, 1000, maxActions);
}

void SessionSafety::setProjectFile(const juce::File& file)
{
    projectFile = file;
}

juce::File SessionSafety::getDefaultAutosaveRoot()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus")
        .getChildFile(kAutosaveFolderName);
}

juce::File SessionSafety::getAutosaveFileForProject(const juce::File& projectFile)
{
    if (projectFile == juce::File{})
        return getDefaultAutosaveRoot().getChildFile(juce::String(kUntitledProjectName) + kAutosaveBundleSuffix);

    const auto parent = projectFile.getParentDirectory();
    const auto base = projectFile.getFileNameWithoutExtension();

    if (isPlainEditProject(projectFile))
        return parent.getChildFile(base + ".autosave.tracktionedit");

    return parent.getChildFile(kAutosaveFolderName).getChildFile(base + kAutosaveBundleSuffix);
}

juce::File SessionSafety::getAutosaveStateFile(const juce::File& autosaveFile)
{
    if (autosaveFile == juce::File{})
        return {};

    if (autosaveFile.hasFileExtension("tracktionedit"))
        return autosaveFile;

    return autosaveFile.getChildFile(kBundleEditFileName);
}

juce::File SessionSafety::getAutosaveFile() const
{
    return getAutosaveFileForProject(projectFile);
}

juce::File SessionSafety::getAutosaveDirectory() const
{
    const auto autosave = getAutosaveFile();
    if (autosave == juce::File{})
        return {};

    return isPlainEditProject(autosave) ? autosave.getParentDirectory() : autosave;
}

juce::String SessionSafety::makeChangeSignature() const
{
    return {};
}

bool SessionSafety::isDirty() const
{
    return false;
}

juce::String SessionSafety::getDocumentTitle() const
{
    return "Kantus - " + juce::String(kUntitledProjectName);
}

void SessionSafety::markClean() {}
void SessionSafety::markSaved() {}
void SessionSafety::markEdited() {}
void SessionSafety::discardUnsavedChanges() {}
void SessionSafety::noteStateChanged() {}
void SessionSafety::deleteAutosave() {}
void SessionSafety::deleteAutosaveCopy(const juce::File&) {}
void SessionSafety::markSessionClean() {}

bool SessionSafety::autosaveDue(juce::int64) const
{
    return false;
}

bool SessionSafety::runAutosave(juce::int64)
{
    return false;
}

SessionSafety::RecoveryInfo SessionSafety::findRecovery(const juce::File& projectFile)
{
    RecoveryInfo info;
    info.projectFile = projectFile;
    return info;
}

SessionSafety::RecoveryInfo SessionSafety::findPendingStartupRecovery()
{
    return {};
}

void SessionSafety::applyUndoHistoryLimit(te::Edit&, int) {}

int SessionSafety::getUndoTransactionCount(const te::Edit& edit)
{
    return const_cast<te::Edit&>(edit).getUndoManager().getUndoDescriptions().size();
}

bool SessionSafety::writeXmlAtomically(const juce::File& targetFile, const juce::XmlElement& xml)
{
    // RED stage: writes straight to the target, so a failed write corrupts it.
    return xml.writeTo(targetFile);
}

bool SessionSafety::flushFileToDisk(const juce::File&)
{
    return false;
}

juce::Array<SessionSafety::CommandSpec> SessionSafety::getCommandCatalog()
{
    juce::Array<CommandSpec> commands;
    return commands;
}

juce::var SessionSafety::toJson() const
{
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("projectFile", projectFile.getFullPathName());
    obj->setProperty("hasProjectFile", hasProjectFile());
    obj->setProperty("documentTitle", getDocumentTitle());
    obj->setProperty("dirty", isDirty());
    obj->setProperty("autosaveEnabled", settings.autosaveEnabled);
    obj->setProperty("autosaveIntervalSeconds", settings.autosaveIntervalSeconds);
    obj->setProperty("autosaveFile", getAutosaveFile().getFullPathName());
    obj->setProperty("autosaveExists", false);
    obj->setProperty("undoHistoryDepth", settings.undoHistoryActions);
    obj->setProperty("undoHistorySize", 0);
    obj->setProperty("redoHistorySize", 0);
    obj->setProperty("pendingStartupRecovery", false);
    juce::Array<juce::var> commands;
    obj->setProperty("commands", commands);
    return juce::var(obj.release());
}

} // namespace kantus
