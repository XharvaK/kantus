#pragma once

#include "engine/CommandService.h"

#include <vector>

namespace kantus {

/**
    Command modules keep stream-owned commands out of the shared CommandService.cpp.

    Every module appends its specs to the list that CommandService::buildSpecs passes in.
    A module owns only its own file; making a command reachable needs no edit to the shared
    service except the single call that is already wired at the end of buildSpecs.
*/

void appendLibrarySpecs(std::vector<CommandSpec>& list);
void appendPluginHostingSpecs(std::vector<CommandSpec>& list);
void appendEngineMaintenanceSpecs(std::vector<CommandSpec>& list);
void appendChordIdSpecs(std::vector<CommandSpec>& list);
void appendAudioToMidiSpecs(std::vector<CommandSpec>& list);
void appendWorkflowSpecs(std::vector<CommandSpec>& list);
void appendSmartControlSpecs(std::vector<CommandSpec>& list);
void appendKomitesLiveSpecs(std::vector<CommandSpec>& list);
void appendArrangementSpecs(std::vector<CommandSpec>& list);
void appendRehearsalSpecs(std::vector<CommandSpec>& list);
void appendSoundSpecs(std::vector<CommandSpec>& list);

} // namespace kantus
