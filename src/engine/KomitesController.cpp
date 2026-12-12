#include "engine/KomitesController.h"

#include "engine/AudioSession.h"
#include "engine/KomitesEngineService.h"
#include "engine/ProjectController.h"

// L1 contract stub: worker job B fills this in (see the header).

namespace kantus::komites {

const juce::Identifier KomitesController::kPlayerProp { "kantusKomitesPlayer" };
const juce::Identifier KomitesController::kStateNode { "KOMITES_PLAYER" };

juce::ValueTree KomitesController::PlayerState::toValueTree() const { return juce::ValueTree (kStateNode); }
KomitesController::PlayerState KomitesController::PlayerState::fromValueTree (const juce::ValueTree&) { return {}; }

KomitesController::PlayerState KomitesController::PlayerState::fromPreset (const KomitesPreset& p)
{
    PlayerState s;
    s.presetId = p.id;
    s.role = p.role;
    s.styleText = p.prompt;
    s.styleLevels = p.styleLevels;
    s.follow = p.follow;
    s.styleAmount = p.styleAmount;
    s.variation = p.variation;
    return s;
}

struct KomitesController::Impl {
    Impl (AudioSession& s, KomitesEngineService& v) : session (s), service (v) {}
    AudioSession& session;
    KomitesEngineService& service;
};

KomitesController::KomitesController (AudioSession& session, KomitesEngineService& service)
    : impl (std::make_unique<Impl> (session, service))
{
}

KomitesController::~KomitesController() { stopTimer(); }

void KomitesController::setEdit (te::Edit&, ProjectController&) {}
te::AudioTrack* KomitesController::createPlayer (const juce::String&, const juce::String&) { return nullptr; }

bool KomitesController::isPlayerTrack (const te::Track& track)
{
    return (bool) track.state.getProperty (kPlayerProp, false);
}

juce::Array<te::AudioTrack*> KomitesController::getPlayerTracks() const { return {}; }
std::optional<KomitesController::PlayerState> KomitesController::getState (const te::AudioTrack&) const { return std::nullopt; }
bool KomitesController::setState (te::AudioTrack&, const PlayerState&) { return false; }
juce::var KomitesController::buildSetMessage (const PlayerState&, int) { return {}; }

bool KomitesController::keepLast (te::AudioTrack&, juce::String& error, juce::String*, int*)
{
    error = "not implemented";
    return false;
}

void KomitesController::pumpCapture() {}
juce::StringArray KomitesController::getCommandIds() { return {}; }
juce::var KomitesController::describeCommands() { return juce::var (juce::Array<juce::var>()); }
juce::var KomitesController::applyCommand (const juce::String&, const juce::var&) { return {}; }
void KomitesController::timerCallback() {}

} // namespace kantus::komites
