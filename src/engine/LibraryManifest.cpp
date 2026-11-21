#include "engine/LibraryManifest.h"

#include <algorithm>
#include <cstddef>

namespace kantus {

namespace {

constexpr const char* kVersionKey = "version";
constexpr const char* kItemsKey = "items";
constexpr const char* kIdKey = "id";
constexpr const char* kNameKey = "name";
constexpr const char* kCategoryKey = "category";
constexpr const char* kKindKey = "kind";
constexpr const char* kPluginIdKey = "pluginId";
constexpr const char* kRelativePathKey = "relativePath";
constexpr const char* kTagsKey = "tags";
constexpr const char* kDescriptionKey = "description";

juce::var itemToVar(const LibraryItem& item)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty(kIdKey, item.id);

    if (item.name.isNotEmpty())
        obj->setProperty(kNameKey, item.name);
    if (item.category.isNotEmpty())
        obj->setProperty(kCategoryKey, item.category);
    if (item.kind != LibraryItemKind::patch)
        obj->setProperty(kKindKey, LibraryManifest::kindToString(item.kind));
    if (item.pluginId.isNotEmpty())
        obj->setProperty(kPluginIdKey, item.pluginId);
    if (item.relativePath.isNotEmpty())
        obj->setProperty(kRelativePathKey, item.relativePath);
    if (item.description.isNotEmpty())
        obj->setProperty(kDescriptionKey, item.description);

    if (!item.tags.isEmpty()) {
        juce::Array<juce::var> tagVars;
        tagVars.ensureStorageAllocated(item.tags.size());
        for (const auto& tag : item.tags)
            tagVars.add(tag);
        obj->setProperty(kTagsKey, juce::var(tagVars));
    }

    return juce::var(obj);
}

bool itemFromVar(const juce::var& value, LibraryItem& item)
{
    auto* obj = value.getDynamicObject();
    if (obj == nullptr || !obj->hasProperty(kIdKey))
        return false;

    item = LibraryItem{};
    item.id = obj->getProperty(kIdKey).toString();
    if (item.id.trim().isEmpty())
        return false;

    if (obj->hasProperty(kNameKey))
        item.name = obj->getProperty(kNameKey).toString();
    if (obj->hasProperty(kCategoryKey))
        item.category = obj->getProperty(kCategoryKey).toString();
    if (obj->hasProperty(kKindKey))
        item.kind = LibraryManifest::kindFromString(obj->getProperty(kKindKey).toString());
    if (obj->hasProperty(kPluginIdKey))
        item.pluginId = obj->getProperty(kPluginIdKey).toString();
    if (obj->hasProperty(kRelativePathKey))
        item.relativePath = obj->getProperty(kRelativePathKey).toString();
    if (obj->hasProperty(kDescriptionKey))
        item.description = obj->getProperty(kDescriptionKey).toString();

    if (obj->hasProperty(kTagsKey)) {
        auto* tagVars = obj->getProperty(kTagsKey).getArray();
        if (tagVars == nullptr)
            return false;

        for (const auto& tagVar : *tagVars)
            item.tags.add(tagVar.toString());
    }

    return true;
}

/** Relative paths are stored with forward slashes; the filesystem may want another separator. */
juce::File resolveRelativePath(const juce::File& root, const juce::String& relativePath)
{
    auto nativePath = relativePath.replaceCharacter('\\', juce::File::getSeparatorChar());
    nativePath = nativePath.replaceCharacter('/', juce::File::getSeparatorChar());
    return root.getChildFile(nativePath);
}

juce::String topLevelFolder(const juce::String& relativePath)
{
    const int slash = relativePath.indexOfChar('/');
    return slash > 0 ? relativePath.substring(0, slash) : juce::String();
}

juce::String relativePathOf(const juce::File& file, const juce::File& root)
{
    return file.getRelativePathFrom(root).replaceCharacter('\\', '/');
}

} // namespace

bool LibraryManifest::addItem(const LibraryItem& item)
{
    if (item.id.trim().isEmpty())
        return false;
    if (retiredIds.contains(item.id))
        return false;
    if (findById(item.id) != nullptr)
        return false;

    entries.push_back(item);
    return true;
}

bool LibraryManifest::removeItem(const juce::String& id)
{
    for (auto it = entries.begin(); it != entries.end(); ++it) {
        if (it->id == id) {
            if (!retiredIds.contains(id))
                retiredIds.add(id);
            entries.erase(it);
            return true;
        }
    }

    return false;
}

const LibraryItem* LibraryManifest::findById(const juce::String& id) const
{
    for (const auto& entry : entries)
        if (entry.id == id)
            return &entry;

    return nullptr;
}

std::vector<LibraryItem> LibraryManifest::search(const juce::String& query) const
{
    const auto needle = query.trim();
    if (needle.isEmpty())
        return items();

    std::vector<LibraryItem> results;
    for (const auto& entry : entries) {
        if (entry.name.containsIgnoreCase(needle) || entry.category.containsIgnoreCase(needle)) {
            results.push_back(entry);
            continue;
        }

        bool tagMatched = false;
        for (const auto& tag : entry.tags) {
            if (tag.containsIgnoreCase(needle)) {
                tagMatched = true;
                break;
            }
        }

        if (tagMatched)
            results.push_back(entry);
    }

    return results;
}

std::vector<LibraryItem> LibraryManifest::items() const
{
    return entries;
}

juce::var LibraryManifest::toVar() const
{
    auto* root = new juce::DynamicObject();
    root->setProperty(kVersionKey, kCurrentVersion);

    juce::Array<juce::var> itemVars;
    itemVars.ensureStorageAllocated(static_cast<int>(entries.size()));
    for (const auto& entry : entries)
        itemVars.add(itemToVar(entry));
    root->setProperty(kItemsKey, juce::var(itemVars));

    return juce::var(root);
}

bool LibraryManifest::fromVar(const juce::var& manifest)
{
    auto* obj = manifest.getDynamicObject();
    if (obj == nullptr || !obj->hasProperty(kVersionKey))
        return false;

    const int version = static_cast<int>(obj->getProperty(kVersionKey));
    if (version < 1 || version > kCurrentVersion)
        return false;

    LibraryManifest loaded;

    if (obj->hasProperty(kItemsKey)) {
        auto* itemVars = obj->getProperty(kItemsKey).getArray();
        if (itemVars == nullptr)
            return false;

        loaded.entries.reserve(static_cast<std::size_t>(itemVars->size()));
        for (const auto& itemVar : *itemVars) {
            LibraryItem item;
            if (!itemFromVar(itemVar, item))
                return false;
            if (loaded.findById(item.id) != nullptr)
                return false;

            loaded.entries.push_back(item);
        }
    }

    *this = std::move(loaded);
    return true;
}

bool LibraryManifest::loadFromFile(const juce::File& file)
{
    if (file == juce::File{} || !file.existsAsFile())
        return false;

    const auto text = file.loadFileAsString();
    if (text.trim().isEmpty())
        return false;

    return fromVar(juce::JSON::parse(text));
}

bool LibraryManifest::saveToFile(const juce::File& file) const
{
    if (file == juce::File{})
        return false;

    const auto parent = file.getParentDirectory();
    if (parent.getFullPathName().isNotEmpty() && !parent.isDirectory()
        && !parent.createDirectory().wasOk())
        return false;

    const auto tempFile = file.getSiblingFile(file.getFileName() + ".tmp");
    if (!tempFile.replaceWithText(juce::JSON::toString(toVar(), false)))
        return false;

    if (!tempFile.moveFileTo(file)) {
        tempFile.deleteFile();
        return false;
    }

    return true;
}

int LibraryManifest::scanContentRoot(const juce::File& root, const juce::String& category)
{
    if (root == juce::File{} || !root.isDirectory())
        return 0;

    // One wildcard pass, filtered in code, so mixed case extensions are found on every
    // platform the same way (Windows wildcards are case insensitive, POSIX ones are not).
    juce::Array<juce::File> files;
    root.findChildFiles(files, juce::File::findFiles, true, "*");

    std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) {
        return a.getFullPathName().compareIgnoreCase(b.getFullPathName()) < 0;
    });

    const auto explicitCategory = category.trim();
    int added = 0;

    for (const auto& file : files) {
        const auto extension = file.getFileExtension().toLowerCase();

        LibraryItemKind kind = LibraryItemKind::patch;
        if (extension == ".sfz" || extension == ".sf2")
            kind = LibraryItemKind::instrument;
        else if (extension == ".vst3preset")
            kind = LibraryItemKind::patch;
        else if (extension == ".mid")
            kind = LibraryItemKind::midiFile;
        else
            continue;

        const auto relativePath = relativePathOf(file, root);
        if (relativePath.isEmpty())
            continue;

        LibraryItem item;
        item.id = "scan:" + relativePath.toLowerCase();
        item.name = file.getFileNameWithoutExtension();
        if (item.name.isEmpty())
            item.name = file.getFileName();
        item.category = explicitCategory.isNotEmpty() ? explicitCategory
                                                      : topLevelFolder(relativePath);
        item.kind = kind;
        item.relativePath = relativePath;
        item.tags.add(extension.substring(1));
        item.tags.add(kindToString(kind));

        if (addItem(item))
            ++added;
    }

    return added;
}

LibraryManifest::MissingReport LibraryManifest::findMissing(const juce::File& root) const
{
    MissingReport report;

    const bool haveRoot = root != juce::File{} && root.isDirectory();
    for (const auto& entry : entries) {
        if (entry.relativePath.trim().isEmpty())
            continue;
        if (haveRoot && resolveRelativePath(root, entry.relativePath).exists())
            continue;

        report.missingIds.add(entry.id);
        report.missingPaths.add(entry.relativePath);
    }

    return report;
}

bool LibraryManifest::relink(const juce::String& id, const juce::String& newRelativePath)
{
    const auto trimmedPath = newRelativePath.trim();
    if (trimmedPath.isEmpty())
        return false;

    for (auto& entry : entries) {
        if (entry.id == id) {
            entry.relativePath = trimmedPath.replaceCharacter('\\', '/');
            return true;
        }
    }

    return false;
}

juce::String LibraryManifest::kindToString(LibraryItemKind kind)
{
    switch (kind) {
        case LibraryItemKind::instrument: return "instrument";
        case LibraryItemKind::patch:      return "patch";
        case LibraryItemKind::samplePack: return "samplePack";
        case LibraryItemKind::drumKit:    return "drumKit";
        case LibraryItemKind::loop:       return "loop";
        case LibraryItemKind::midiFile:   return "midiFile";
    }

    return "patch";
}

LibraryItemKind LibraryManifest::kindFromString(const juce::String& text)
{
    const auto key = text.trim().toLowerCase();

    if (key == "instrument")
        return LibraryItemKind::instrument;
    if (key == "samplepack" || key == "sample pack" || key == "sample_pack")
        return LibraryItemKind::samplePack;
    if (key == "drumkit" || key == "drum kit" || key == "drum_kit")
        return LibraryItemKind::drumKit;
    if (key == "loop")
        return LibraryItemKind::loop;
    if (key == "midifile" || key == "midi")
        return LibraryItemKind::midiFile;

    return LibraryItemKind::patch;
}

juce::String LibraryManifest::cleanDisplayName(const juce::String& rawName)
{
    auto text = rawName.replaceCharacter('_', ' ').trim();

    if (text.isEmpty())
        return text;

    juce::StringArray tokens = juce::StringArray::fromTokens(text, " ", "");
    juce::StringArray kept;

    for (const auto& token : tokens) {
        const auto lower = token.trim().toLowerCase();

        if (lower.isEmpty() || lower == "repack" || lower == "sfz" || lower == "sf2")
            continue;

        if (lower.containsOnly("0123456789"))
            continue;

        if (lower.length() > 1 && lower.endsWithChar('x')
            && lower.dropLastCharacters(1).containsOnly("0123456789"))
            continue;

        kept.add(token.trim());
    }

    const auto cleaned = kept.joinIntoString(" ").trim();
    return cleaned.isNotEmpty() ? cleaned : text;
}

} // namespace kantus
