#include "engine/LibraryCatalog.h"

namespace kantus {

const std::array<LibraryPatchEntry, 5>& getLibraryPatchCatalog()
{
    static const std::array<LibraryPatchEntry, 5> catalog {
        LibraryPatchEntry { "Bright Vocal (PodMic)", false, 0 },
        LibraryPatchEntry { "Warm Lead Vocal", false, 0 },
        LibraryPatchEntry { "Podcast Dry Chain", false, 0 },
        LibraryPatchEntry { "Warm Electric Piano", true, 0 },
        LibraryPatchEntry { "Acoustic Keys", true, 1 }
    };

    return catalog;
}

} // namespace kantus
