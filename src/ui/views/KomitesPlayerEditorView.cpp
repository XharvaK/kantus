#include "ui/views/KomitesPlayerEditorView.h"

#include "engine/AudioSession.h"

// Komites Live L2 contract stub: the view comes with the L2 worker job.

namespace kantus::komites {

struct KomitesPlayerEditorView::Impl {
    AudioSession& session;
    NormaLookAndFeel& laf;
    bool detailsOpen = false;
};

KomitesPlayerEditorView::KomitesPlayerEditorView (AudioSession& session, te::AudioTrack& track,
                                                  NormaLookAndFeel& laf)
    : impl (std::make_unique<Impl> (Impl { session, laf })), trackId (track.itemID)
{
}

KomitesPlayerEditorView::~KomitesPlayerEditorView() = default;

void KomitesPlayerEditorView::paint (juce::Graphics&) {}
void KomitesPlayerEditorView::resized() {}
void KomitesPlayerEditorView::lookAndFeelChanged() {}
void KomitesPlayerEditorView::timerCallback() {}

juce::String KomitesPlayerEditorView::getHeaderStateTextForTesting() const { return {}; }
juce::String KomitesPlayerEditorView::getHeadroomTextForTesting() const { return {}; }
juce::StringArray KomitesPlayerEditorView::getListenRowNamesForTesting() const { return {}; }
juce::StringArray KomitesPlayerEditorView::getTakeRowTitlesForTesting() const { return {}; }
bool KomitesPlayerEditorView::isDetailsOpenForTesting() const { return impl->detailsOpen; }
void KomitesPlayerEditorView::setDetailsOpenForTesting (bool open) { impl->detailsOpen = open; }
void KomitesPlayerEditorView::pressRoleForTesting (ui::RoleToggle) {}
void KomitesPlayerEditorView::setControlPercentForTesting (ui::Control, float) {}
void KomitesPlayerEditorView::setStyleTextForTesting (const juce::String&) {}
void KomitesPlayerEditorView::toggleListenForTesting (const juce::String&) {}
bool KomitesPlayerEditorView::clickKeepLastForTesting (juce::String& error) { error = "not built"; return false; }
void KomitesPlayerEditorView::refreshForTesting() {}

} // namespace kantus::komites
