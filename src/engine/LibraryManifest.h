#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/** What a Library entry is. Persisted as a lower case string in the manifest. */
enum class LibraryItemKind {
    instrument,
    patch,
    samplePack,
    drumKit,
    loop,
    midiFile
};

/** One Library entry. Everything except id and name may stay empty for a built-in entry. */
struct LibraryItem {
    juce::String id;           // stable, caller chosen, e.g. "piano.salamander"
    juce::String name;
    juce::String category;     // Pianos, Synths, Drums, Mallets, Pads, GM
    LibraryItemKind kind = LibraryItemKind::patch;
    juce::String pluginId;     // optional VST3 id or built-in xmlTypeName
    juce::String relativePath; // relative to the content root
    juce::StringArray tags;
    juce::String description;
};

/**
    The versioned instrument and patch catalog shared by the Library browser and the engine.

    The JSON layout is { "version": 2, "items": [ ... ] }. Default valued fields are not
    written, so a neutral item serialises to its id and name only. Ids are unique for the
    lifetime of the object: removing an item retires its id and addItem refuses to reuse it.
    Retired ids are not persisted, because the file layout above is fixed, so a reloaded
    manifest trusts the file as the source of truth.

    Not thread safe; use from one thread (normally the message thread).
*/
class LibraryManifest final {
public:
    static constexpr int kCurrentVersion = 2;

    /** Adds an item. Returns false for an empty id, a duplicate id or a retired id. */
    bool addItem(const LibraryItem& item);

    /** Removes an item and retires its id. Returns false when the id is unknown. */
    bool removeItem(const juce::String& id);

    /** Returns the item, or nullptr. The pointer stays valid until the next mutation. */
    const LibraryItem* findById(const juce::String& id) const;

    /** Case insensitive match over name, category and tags. An empty query returns every item. */
    std::vector<LibraryItem> search(const juce::String& query) const;

    const std::vector<LibraryItem>& items() const noexcept;

    //==============================================================================
    juce::var toVar() const;
    bool fromVar(const juce::var& manifest);

    /** Reads a manifest written by toVar/saveToFile. A missing or unreadable file returns false. */
    bool loadFromFile(const juce::File& file);

    /** Writes through a sibling temp file and a rename, so an interrupted save never
        leaves a half written manifest at the target path. */
    bool saveToFile(const juce::File& file) const;

    //==============================================================================
    /** Adds an item for every .sfz, .sf2, .vst3preset and .mid under root.
        Ids come from the lower cased relative path, so a rescan is stable. When category
        is empty the top level folder name is used. Returns the number of items added;
        ids that are already present are skipped. */
    int scanContentRoot(const juce::File& root, const juce::String& category = {});

    struct MissingReport {
        juce::StringArray missingIds;
        juce::StringArray missingPaths;
    };

    /** Lists entries whose relativePath does not resolve under root.
        Entries without a relativePath (built-ins, plugin presets) are never reported. */
    MissingReport findMissing(const juce::File& root) const;

    /** Points an existing item at a new relative path. Returns false for an unknown id
        or an empty path. */
    bool relink(const juce::String& id, const juce::String& newRelativePath);

    //==============================================================================
    static juce::String kindToString(LibraryItemKind kind);
    static LibraryItemKind kindFromString(const juce::String& text);

    /** Cleans messy raw file or manifest names for display without touching the id. */
    static juce::String cleanDisplayName(const juce::String& rawName);

    //==============================================================================
    // Library browser rules. Pure and testable; the UI only paints what these return.

    /** True when an item must never appear in the Library: the Drummer's Groove corpus and the
        drum piece files inside a kit folder that has an ALL.sfz. */
    static bool isLibraryItemHidden(const LibraryItem& item,
                                    const std::vector<LibraryItem>& allItems);

    /** Builds the visible rows: Groove hidden, one drumKit row per ALL.sfz kit folder named
        after the folder, other Drums/ kits as drumKit rows, remaining .mid files as loops. */
    static std::vector<LibraryItem> visibleLibraryItems(const std::vector<LibraryItem>& items);

    /** The Library browser views, Logic style. */
    enum class LibraryView { instruments, effects, loops, all };

    /** The fields the browser filters and draws; the UI maps its own row to this. */
    struct LibraryRowView {
        juce::String name;
        juce::String category;
        juce::String subtitle;
        LibraryItemKind kind = LibraryItemKind::patch;
        bool isInstrument = false;
        bool missing = false;
    };

    static bool libraryRowIsInView(const LibraryRowView& row, LibraryView view);

    /** Indices of the rows in the view whose category matches (empty or "All" = every
        category) and whose text contains the case-insensitive query. */
    static std::vector<int> filterLibraryRows(const std::vector<LibraryRowView>& rows,
                                              LibraryView view,
                                              const juce::String& category,
                                              const juce::String& query);

    /** Unique row categories in the view, first seen order. "All" is the UI's own entry. */
    static juce::StringArray libraryCategories(const std::vector<LibraryRowView>& rows,
                                               LibraryView view);

    struct LibraryLinkTarget {
        LibraryView view = LibraryView::all;
        juce::String category;
    };

    /** Link to Selection: a MIDI track shows Instruments, an audio track Effects, and a
        Drummer or DMD kit opens Instruments at the Drums category. */
    static LibraryLinkTarget libraryViewForTrack(bool isMidiTrack, bool isDrummerOrKit);

private:
    std::vector<LibraryItem> entries;
    juce::StringArray retiredIds;
};

} // namespace kantus
