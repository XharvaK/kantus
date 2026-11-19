#pragma once

#include <array>
#include <juce_core/juce_core.h>

namespace kantus {

/** The one Library patch catalog used by the Library browser. */
struct LibraryPatchEntry {
    const char* name;
    bool isInstrument;
    int starterPreset;
};

const std::array<LibraryPatchEntry, 5>& getLibraryPatchCatalog();

} // namespace kantus
