#include "engine/KomitesEngineClient.h"

// Stub: the implementation lands in L0 (docs/komites-live-protocol.md).
namespace kantus::komites {

struct KomitesEngineClient::Impl {
    int voices = 1;
};

std::unique_ptr<KomitesEngineClient::Launcher> KomitesEngineClient::createWin32Launcher() { return nullptr; }

KomitesEngineClient::KomitesEngineClient (int voices) : impl (std::make_unique<Impl>()) { impl->voices = voices; }
KomitesEngineClient::~KomitesEngineClient() { stop(); }

bool KomitesEngineClient::start (const Paths&, juce::String& error, std::unique_ptr<Launcher>)
{
    error = "not implemented";
    return false;
}

bool KomitesEngineClient::openChannelsOnly (juce::String& error)
{
    error = "not implemented";
    return false;
}

void KomitesEngineClient::stop() {}
bool KomitesEngineClient::pushInput (int, const float*, const FrameHeader&) noexcept { return false; }
void KomitesEngineClient::signalInput() noexcept {}
bool KomitesEngineClient::popOutput (int, float*, FrameHeader&) noexcept { return false; }
int KomitesEngineClient::availableOutput (int) const noexcept { return 0; }
bool KomitesEngineClient::sendControl (const juce::var&) { return false; }
bool KomitesEngineClient::requestEmbedText (const juce::String&, const juce::String&) { return false; }
bool KomitesEngineClient::requestEmbedAudio (const juce::String&, const juce::File&) { return false; }
KomitesEngineClient::Status KomitesEngineClient::getStatus() const { return {}; }
bool KomitesEngineClient::isPipeConnected() const noexcept { return false; }
juce::String KomitesEngineClient::getMappingName() const { return {}; }
juce::String KomitesEngineClient::getEventName() const { return {}; }
juce::String KomitesEngineClient::getPipeName() const { return {}; }
int KomitesEngineClient::getVoices() const noexcept { return impl->voices; }
SharedBlock* KomitesEngineClient::getSharedBlockForTesting() noexcept { return nullptr; }

} // namespace kantus::komites
