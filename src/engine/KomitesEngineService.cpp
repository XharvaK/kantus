#include "engine/KomitesEngineService.h"

#include "engine/ProjectController.h"

// L1 contract stub: worker job B fills this in (see the header).

namespace kantus::komites {

struct KomitesEngineService::Impl {
    Impl (te::Engine& e, juce::File f) : engine (e), settingsFile (std::move (f)) {}
    te::Engine& engine;
    juce::File settingsFile;
    Settings settings;
    std::shared_ptr<KomitesListenHub> hub = std::make_shared<KomitesListenHub>();
};

KomitesEngineService::Settings KomitesEngineService::Settings::load (const juce::File&) { return {}; }
bool KomitesEngineService::Settings::save (const juce::File&) const { return false; }

bool KomitesEngineService::Settings::isComplete (juce::String& missing) const
{
    missing = "the Python program";
    return false;
}

juce::File KomitesEngineService::Settings::findDefaultServerScript (const juce::File&) { return {}; }

KomitesEngineClient::Paths KomitesEngineService::Settings::toPaths() const
{
    KomitesEngineClient::Paths p;
    p.pythonExe = pythonExe;
    p.serverScript = serverScript;
    p.portDir = portDir;
    p.modelDir = modelDir;
    p.musicCocaDir = musicCocaDir;
    p.cacheDir = cacheDir;
    return p;
}

KomitesEngineService::KomitesEngineService (te::Engine& engine, juce::File settingsFile)
    : impl (std::make_unique<Impl> (engine, std::move (settingsFile)))
{
}

KomitesEngineService::~KomitesEngineService() { stopTimer(); }

KomitesEngineService* KomitesEngineService::forEngine (te::Engine&) { return nullptr; }

void KomitesEngineService::setEdit (te::Edit&, ProjectController&) {}
void KomitesEngineService::setDeviceFormat (double, int) {}
const KomitesEngineService::Settings& KomitesEngineService::getSettings() const noexcept { return impl->settings; }
void KomitesEngineService::setSettings (const Settings& s) { impl->settings = s; }
void KomitesEngineService::ensureStarted() {}
void KomitesEngineService::retry() {}
void KomitesEngineService::stopEngine() {}

KomitesEngineService::Status KomitesEngineService::getStatus() const
{
    Status s;
    s.state = State::notSetUp;
    return s;
}

KomitesEngineClient* KomitesEngineService::getClient() noexcept { return nullptr; }
std::shared_ptr<KomitesListenHub> KomitesEngineService::getHub() const { return impl->hub; }
std::shared_ptr<KomitesPlayerCore> KomitesEngineService::coreForTrack (const juce::String&) { return {}; }
KomitesListenHub::SourceId KomitesEngineService::sourceForTrack (const juce::String&) { return -1; }
void KomitesEngineService::setWantsLive (const juce::String&, bool) {}
KomitesEngineService::PlayerLiveState KomitesEngineService::getLiveState (const juce::String&) const { return PlayerLiveState::off; }
int KomitesEngineService::getVoiceOf (const juce::String&) const { return -1; }
bool KomitesEngineService::sendControls (const juce::String&, const juce::var&) { return false; }
void KomitesEngineService::embedText (const juce::String&, std::function<void (juce::Array<int>)> onTokens)
{
    if (onTokens)
        onTokens ({});
}
void KomitesEngineService::syncEditPlugins() {}

bool KomitesEngineService::startWithChannelsOnlyForTesting (juce::String& error)
{
    error = "not implemented";
    return false;
}

void KomitesEngineService::tickForTesting() {}
void KomitesEngineService::timerCallback() {}

} // namespace kantus::komites
