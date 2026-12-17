#include "engine/LibraryManifest.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <unordered_set>

namespace kantus {

namespace {

constexpr const char* kVersionKey = "version";
constexpr const char* kItemsKey = "items";
constexpr const char* kScanStampKey = "scanStamp";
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

/** The path with the content root's SFZ folder removed, so a scan of either the content
    root or the SFZ folder classifies the category the same way. */
juce::String pathWithoutSfzPrefix(const juce::String& path)
{
    auto normalised = path.replaceCharacter('\\', '/');

    if (normalised.startsWithIgnoreCase("SFZ/"))
        return normalised.substring(4);

    return normalised;
}

juce::String topLevelFolder(const juce::String& relativePath)
{
    const auto path = pathWithoutSfzPrefix(relativePath);
    const int slash = path.indexOfChar('/');
    return slash > 0 ? path.substring(0, slash) : juce::String();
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

const std::vector<LibraryItem>& LibraryManifest::items() const noexcept
{
    return entries;
}

juce::var LibraryManifest::toVar() const
{
    auto* root = new juce::DynamicObject();
    root->setProperty(kVersionKey, kCurrentVersion);

    // Hex text keeps a 64 bit stamp exact through every JSON parser.
    if (scannedStamp != 0)
        root->setProperty(kScanStampKey, juce::String::toHexString(scannedStamp));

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

    if (obj->hasProperty(kScanStampKey))
        loaded.scannedStamp = obj->getProperty(kScanStampKey).toString().getHexValue64();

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

    if (!tempFile.replaceFileIn(file)) {
        tempFile.deleteFile();
        return false;
    }

    return true;
}

juce::int64 LibraryManifest::directoryStamp(const juce::File& root)
{
    if (root == juce::File{} || !root.isDirectory())
        return 0;

    juce::Array<juce::File> folders;
    root.findChildFiles(folders, juce::File::findDirectories, true, "*");

    juce::StringArray paths;
    paths.ensureStorageAllocated(folders.size() + 1);
    paths.add(root.getFullPathName());

    for (const auto& folder : folders)
        paths.add(folder.getFullPathName());

    paths.sort(true);

    // FNV-1a over each directory's path and mtime. A file added to a folder updates that
    // folder's mtime, so any content change moves the stamp.
    std::uint64_t hash = 14695981039346656037ull;

    auto mix = [&hash](std::uint64_t value) {
        hash ^= value;
        hash *= 1099511628211ull;
    };

    for (const auto& path : paths) {
        for (int i = 0; i < path.length(); ++i)
            mix(static_cast<std::uint64_t>(path[i]));

        mix(static_cast<std::uint64_t>(juce::File(path).getLastModificationTime().toMilliseconds()));
    }

    return static_cast<juce::int64>(hash & 0x7fffffffffffffffull);
}

std::vector<juce::File> LibraryManifest::contentFiles(const juce::File& root,
                                                      std::optional<juce::int64> precomputedStamp)
{
    struct Cache {
        juce::CriticalSection lock;
        juce::String rootPath;
        juce::int64 stamp = -1;
        std::vector<juce::File> files;
    };

    static Cache cache;

    const auto stamp = precomputedStamp.has_value() ? *precomputedStamp : directoryStamp(root);
    const auto rootPath = root.getFullPathName();

    {
        const juce::ScopedLock lock(cache.lock);

        if (cache.stamp == stamp && cache.rootPath == rootPath)
            return cache.files;
    }

    std::vector<juce::File> files;

    if (root != juce::File{} && root.isDirectory()) {
        // Wildcard matching is case insensitive on every platform the app ships on, so
        // the mixed case sample extensions are found without collecting every file.
        juce::Array<juce::File> found;
        root.findChildFiles(found, juce::File::findFiles, true,
                            "*.sfz;*.sf2;*.vst3preset;*.mid");

        files.reserve(static_cast<std::size_t>(found.size()));

        for (const auto& file : found)
            files.push_back(file);

        std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) {
            return a.getFullPathName().compareIgnoreCase(b.getFullPathName()) < 0;
        });
    }

    {
        const juce::ScopedLock lock(cache.lock);
        cache.rootPath = rootPath;
        cache.stamp = stamp;
        cache.files = files;
    }

    return files;
}

int LibraryManifest::scanContentRoot(const juce::File& root, const juce::String& category)
{
    if (root == juce::File{} || !root.isDirectory())
        return 0;

    const auto stamp = directoryStamp(root);

    // Equality covers every directory under the root, so no file can have been added,
    // removed or renamed since the stored scan. The stamp is persisted in the manifest,
    // so this also skips the walk on a launch with unchanged content.
    if (stamp != 0 && stamp == scannedStamp)
        return 0;

    const auto files = contentFiles(root, stamp);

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

    scannedStamp = stamp;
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

    // Folder names arrive as "SalamanderDrumkit"; read them as words. All caps runs
    // such as "TR808" stay whole, so acronyms and model numbers survive.
    juce::StringArray words;

    for (const auto& token : kept) {
        juce::String word;

        for (int i = 0; i < token.length(); ++i) {
            const auto ch = token[i];

            if (i > 0) {
                const auto previous = token[i - 1];
                const auto next = i + 1 < token.length() ? token[i + 1] : juce::juce_wchar(0);
                const bool lowerToUpper = juce::CharacterFunctions::isLowerCase(previous)
                                          && juce::CharacterFunctions::isUpperCase(ch);
                const bool endOfCapsRun = juce::CharacterFunctions::isUpperCase(previous)
                                          && juce::CharacterFunctions::isUpperCase(ch)
                                          && next != 0
                                          && juce::CharacterFunctions::isLowerCase(next);

                if (lowerToUpper || endOfCapsRun)
                    word << ' ';
            }

            word << ch;
        }

        words.add(word.trim());
    }

    const auto cleaned = words.joinIntoString(" ").trim();
    return cleaned.isNotEmpty() ? cleaned : text;
}

//==============================================================================
namespace {

juce::String normalisedRelativePath(const juce::String& path)
{
    return path.replaceCharacter('\\', '/');
}

juce::String parentFolderOf(const juce::String& path)
{
    const int slash = path.lastIndexOfChar('/');
    return slash > 0 ? path.substring(0, slash) : juce::String();
}

juce::String fileNameOf(const juce::String& path)
{
    const int slash = path.lastIndexOfChar('/');
    return slash >= 0 ? path.substring(slash + 1) : path;
}

bool isUnderFolder(const juce::String& path, const juce::String& folder)
{
    return path.startsWithIgnoreCase(folder + "/");
}

bool isDrumPieceStem(const juce::String& stem)
{
    static const juce::StringArray pieces {
        "kick", "snare", "hihat", "hat", "ride", "crash", "crashes", "crashesfx",
        "tom", "hitom", "midtom", "lotom", "perc", "clap", "cowbell"
    };

    return pieces.contains(stem.trim().toLowerCase(), true);
}

/** True when the file names a whole kit: an ALL.sfz, or a file named after its folder. */
bool isKitMasterFile(const juce::String& relativePath)
{
    const auto path = pathWithoutSfzPrefix(normalisedRelativePath(relativePath));
    const auto fileName = fileNameOf(path);
    const auto folder = parentFolderOf(path);

    if (fileName.equalsIgnoreCase("ALL.sfz"))
        return true;

    if (folder.isEmpty() || ! fileName.toLowerCase().endsWith(".sfz"))
        return false;

    const auto stem = fileName.upToLastOccurrenceOf(".", false, true);
    const auto folderName = folder.fromLastOccurrenceOf("/", false, false);
    return stem.equalsIgnoreCase(folderName);
}

bool isKitFolderItem(const juce::String& relativePath, const std::vector<LibraryItem>& allItems)
{
    const auto folder = parentFolderOf(pathWithoutSfzPrefix(normalisedRelativePath(relativePath)));
    if (folder.isEmpty())
        return false;

    for (const auto& other : allItems) {
        const auto otherPath = pathWithoutSfzPrefix(normalisedRelativePath(other.relativePath));
        if (! parentFolderOf(otherPath).equalsIgnoreCase(folder))
            continue;

        if (isKitMasterFile(otherPath))
            return true;
    }

    return false;
}

} // namespace

bool LibraryManifest::isLibraryItemHidden(const LibraryItem& item,
                                          const std::vector<LibraryItem>& allItems)
{
    const auto path = normalisedRelativePath(item.relativePath);
    if (path.isEmpty())
        return false;

    const auto contentPath = pathWithoutSfzPrefix(path);

    if (isUnderFolder(contentPath, "Groove"))
        return true;

    const auto extension = juce::File(contentPath).getFileExtension().toLowerCase();
    if (extension == ".sfz") {
        const auto fileName = fileNameOf(contentPath);
        const auto stem = fileName.upToLastOccurrenceOf(".", false, true);

        if (! fileName.equalsIgnoreCase("ALL.sfz")
            && ! isKitMasterFile(contentPath)
            && isDrumPieceStem(stem)
            && isKitFolderItem(contentPath, allItems))
            return true;
    }

    return false;
}

bool isLibraryItemHiddenFast(const LibraryItem& item,
                               const std::unordered_set<juce::String>& kitFoldersLower)
{
    const auto path = normalisedRelativePath(item.relativePath);
    if (path.isEmpty())
        return false;

    const auto contentPath = pathWithoutSfzPrefix(path);

    if (isUnderFolder(contentPath, "Groove"))
        return true;

    const auto extension = juce::File(contentPath).getFileExtension().toLowerCase();
    if (extension == ".sfz") {
        const auto fileName = fileNameOf(contentPath);
        const auto stem = fileName.upToLastOccurrenceOf(".", false, true);

        if (! fileName.equalsIgnoreCase("ALL.sfz")
            && ! isKitMasterFile(contentPath)
            && isDrumPieceStem(stem))
        {
            const auto folder = parentFolderOf(contentPath).toLowerCase();
            if (folder.isNotEmpty() && kitFoldersLower.count(folder) > 0)
                return true;
        }
    }

    return false;
}

std::vector<LibraryItem> LibraryManifest::visibleLibraryItems(const std::vector<LibraryItem>& items)
{
    // E3-08: precompute the set of lower-case folders that hold a kit master file once in O(N).
    std::unordered_set<juce::String> kitFoldersLower;
    for (const auto& item : items) {
        const auto contentPath = pathWithoutSfzPrefix(normalisedRelativePath(item.relativePath));
        if (contentPath.isEmpty() || ! isKitMasterFile(contentPath))
            continue;
        const auto folder = parentFolderOf(contentPath).toLowerCase();
        if (folder.isNotEmpty())
            kitFoldersLower.insert(folder);
    }

    std::vector<LibraryItem> visible;
    visible.reserve(items.size());

    for (const auto& item : items) {
        const auto path = normalisedRelativePath(item.relativePath);
        if (isLibraryItemHiddenFast(item, kitFoldersLower))
            continue;

        LibraryItem row = item;
        row.name = cleanDisplayName(item.name);
        const auto contentPath = pathWithoutSfzPrefix(path);
        const auto extension = juce::File(contentPath).getFileExtension().toLowerCase();
        const auto fileName = fileNameOf(contentPath);
        const bool underDrums = isUnderFolder(contentPath, "Drums");

        if (extension == ".sfz" && isKitMasterFile(contentPath)) {
            const auto folderName = parentFolderOf(contentPath).fromLastOccurrenceOf("/", false, false);
            row.kind = LibraryItemKind::drumKit;
            // A manifest entry may carry the kit's own display name ("Salamander Drumkit").
            // The scan names an ALL.sfz "ALL", so only a different name wins over the folder.
            const auto ownName = cleanDisplayName(item.name);
            const bool ownNameIsUseful = ownName.isNotEmpty() && ! ownName.equalsIgnoreCase("ALL");
            const auto folderDisplay = cleanDisplayName(folderName);
            row.name = ownNameIsUseful ? ownName
                                       : (folderDisplay.isNotEmpty() ? folderDisplay
                                                                     : cleanDisplayName(item.name));
        } else if (extension == ".sfz" || extension == ".sf2") {
            row.kind = underDrums ? LibraryItemKind::drumKit : LibraryItemKind::instrument;
        } else if (extension == ".mid" || extension == ".midi") {
            row.kind = LibraryItemKind::loop;
        }

        visible.push_back(std::move(row));
    }

    return visible;
}

bool LibraryManifest::libraryRowIsInView(const LibraryRowView& row, LibraryView view)
{
    switch (view) {
        case LibraryView::instruments:
            return row.kind == LibraryItemKind::instrument
                   || row.kind == LibraryItemKind::drumKit;
        case LibraryView::effects:
            return row.kind == LibraryItemKind::patch && ! row.isInstrument;
        case LibraryView::loops:
            return row.kind == LibraryItemKind::loop;
        case LibraryView::all:
            return true;
    }

    return false;
}

std::vector<int> LibraryManifest::filterLibraryRows(const std::vector<LibraryRowView>& rows,
                                                    LibraryView view,
                                                    const juce::String& category,
                                                    const juce::String& query)
{
    const auto wantedCategory = category.trim();
    const bool anyCategory = wantedCategory.isEmpty() || wantedCategory.equalsIgnoreCase("All");
    const auto wantedQuery = query.trim().toLowerCase();
    std::vector<int> visible;

    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const auto& row = rows[static_cast<std::size_t>(i)];

        if (! libraryRowIsInView(row, view))
            continue;

        if (! anyCategory && ! row.category.equalsIgnoreCase(wantedCategory))
            continue;

        if (wantedQuery.isNotEmpty()) {
            const auto haystack = (row.name + " " + row.subtitle + " " + row.category).toLowerCase();
            if (! haystack.contains(wantedQuery))
                continue;
        }

        visible.push_back(i);
    }

    return visible;
}

juce::StringArray LibraryManifest::libraryCategories(const std::vector<LibraryRowView>& rows,
                                                     LibraryView view)
{
    juce::StringArray categories;

    for (const auto& row : rows) {
        if (! libraryRowIsInView(row, view) || row.category.isEmpty())
            continue;

        if (! categories.contains(row.category, true))
            categories.add(row.category);
    }

    return categories;
}

LibraryManifest::LibraryLinkTarget LibraryManifest::libraryViewForTrack(bool isMidiTrack,
                                                                        bool isDrummerOrKit)
{
    if (isMidiTrack)
        return { LibraryView::instruments, isDrummerOrKit ? juce::String("Drums")
                                                          : juce::String("All") };

    return { LibraryView::effects, "All" };
}

} // namespace kantus
