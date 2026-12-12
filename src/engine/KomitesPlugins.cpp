#include "engine/KomitesPlugins.h"

// L1 contract stub: worker job A fills this in (see the header). Both plugins pass audio through.

namespace kantus::komites {

const char* KomitesTapPlugin::xmlTypeName = "kantusKomitesTap";
const char* KomitesPlayerPlugin::xmlTypeName = "kantusKomitesPlayer";

KomitesTapPlugin::KomitesTapPlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
KomitesTapPlugin::~KomitesTapPlugin() { notifyListenersOfDeletion(); }
void KomitesTapPlugin::initialise (const te::PluginInitialisationInfo& info) { sampleRate = info.sampleRate; }
void KomitesTapPlugin::deinitialise() {}
void KomitesTapPlugin::applyToBuffer (const te::PluginRenderContext&) {}
KomitesListenHub::SourceId KomitesTapPlugin::getSourceId() const noexcept { return sourceId.load(); }
void KomitesTapPlugin::attachForTesting (std::shared_ptr<KomitesListenHub> h, KomitesListenHub::SourceId id)
{
    hub = std::move (h);
    hubForAudio.store (hub.get());
    sourceId.store (id);
}

KomitesPlayerPlugin::KomitesPlayerPlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
KomitesPlayerPlugin::~KomitesPlayerPlugin() { notifyListenersOfDeletion(); }
void KomitesPlayerPlugin::initialise (const te::PluginInitialisationInfo& info) { sampleRate = info.sampleRate; }
void KomitesPlayerPlugin::deinitialise() {}
void KomitesPlayerPlugin::applyToBuffer (const te::PluginRenderContext&) {}
std::shared_ptr<KomitesPlayerCore> KomitesPlayerPlugin::getCore() const { return core; }
void KomitesPlayerPlugin::attachForTesting (std::shared_ptr<KomitesPlayerCore> c)
{
    core = std::move (c);
    coreForAudio.store (core.get());
}

} // namespace kantus::komites
