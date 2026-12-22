#pragma once

#include "engine/KomitesEngineService.h"
#include "ui/CardPicker.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/SoundPicker.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/**
    What the New Tracks sheet asks the app to create.

    One struct covers the four kinds: only the fields that belong to the chosen kind are
    meaningful, which keeps the sheet's result a single plain value the caller can switch on.
*/
struct NewTracksRequest {
    enum class Kind {
        instrument,
        audio,
        bus,
        komitesPlayer
    };

    Kind kind = Kind::instrument;

    // Komites player (Komites Live L2): a KomitesPresets id; the main window creates it with
    // KomitesController::createPlayer, selects it and opens its dock tab.
    juce::String komitesPresetId;
    juce::String komitesStylePrompt;
    juce::String komitesRole;
    int komitesListenPreset = 0;  // 0 = Everything else, 1 = Live inputs, 2 = Recorded tracks, 3 = Nothing
    bool komitesStartLive = false;
    bool openKomitesEditor = true;
    bool komitesDrumsAndBass = false; // a drums player and a bass player at once; the preset above plays its own part

    // Software Instrument
    juce::String patchId;         // library patch id; empty is the piano that is built in
    int trackCount = 1;           // 1..16

    // Audio
    int inputChannel = 1;         // 1-based hardware input
    bool stereoInput = false;
    juce::String audioPatchId;    // library patch id of the effects, may be empty
    bool inputMonitoring = false;
    bool recordEnable = true;

    // Aux / Bus
    juce::String busSource;       // "selected", "all", "none"
    juce::String busEffect;       // "", "room", "plate", "delay"
};

struct KomitesSheetStatus {
    komites::KomitesEngineService::Status engine;
    int activeVoices = 0;
    int maxVoices = 2;
};

/**
    The choices the New Tracks sheet offers. The app fills these from the library and the
    hardware inputs, so the sheet itself never reads the engine.
*/
struct NewTracksOptions {
    struct Input {
        juce::String name;     // e.g. "Input 1"
        int channel = 1;       // 1-based, the left one of a pair
        bool stereo = false;
    };

    std::vector<CardChoice> sounds;       // the first one is chosen when the sheet opens
    std::vector<CardChoice> voiceEffects; // the sheet itself adds "No effects"
    std::vector<Input> inputs;

    /** During a jam a new player plays at once, and the jam stays in view. */
    bool forJam = false;

    /** The card the sheet opens on; the Jam tab's New Player asks for the Komites card. */
    NewTracksRequest::Kind initialKind = NewTracksRequest::Kind::instrument;

    /** To listen to Magenta's sounds with; without it the cards have no listen button. */
    AudioSession* session = nullptr;

    /** Live Magenta RealTime status and actions for the Komites creation page. */
    std::function<KomitesSheetStatus()> getKomitesStatus;
    std::function<void()> onStartKomitesEngine;
    std::function<void()> onOpenKomitesSettings;
};

/**
    Logic-style New Tracks sheet.

    Four track kind cards across the top; below them the settings of the chosen kind. The
    sheet holds a NewTracksRequest, so Add only needs to hand the value back.

    Paint only reads Norma tokens: surface_overlay for the sheet, surface_raised for the
    cards, accent_fill for the selected card border, and the daw.track_* badge colours.
*/
class NewTracksDialog final : public juce::Component,
                              private juce::Timer {
public:
    NewTracksDialog(NewTracksOptions options,
                    NormaLookAndFeel& laf,
                    std::function<void(const NewTracksRequest&)> onAccept);
    ~NewTracksDialog() override;

    /** Opens the sheet as a modal card centred on parent. It deletes itself when it closes. */
    static void launch(juce::Component* parent,
                       NormaLookAndFeel& laf,
                       NewTracksOptions options,
                       std::function<void(const NewTracksRequest&)> onAccept);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    NewTracksRequest getRequestForTest() const { return request; }
    void selectKindForTest(NewTracksRequest::Kind kind) { setKind(kind); }
    void acceptForTest() { accept(); } // the same path as Add
    void pressDrumsAndBassForTest() { drumsAndBassButton.onClick(); }
    bool isDrumsAndBassShownForTest() const { return drumsAndBassButton.isVisible(); }
    bool isCreateEnabledForTest() const;

    /** Test seams for the kind cards and the pickers below them. */
    NewTracksRequest::Kind getKindCardKindForTest(int cardIndex) const;
    bool isKindCardSelectedForTest(int cardIndex) const;
    juce::StringArray getKindCardTitleLinesForTest(int cardIndex) const;
    void selectKindCardForTest(int cardIndex);
    juce::StringArray getKomitesFamilyHeadersForTest() const { return const_cast<SoundPicker&>(komitesPicker).getCards().getGroups(); }
    bool selectKomitesPresetForTest(const juce::String& presetId) { return selectKomitesPreset(presetId); }
    CardPicker& getSoundPickerForTest() { return soundPicker; }
    SoundPicker& getMagentaSoundsForTest() { return komitesPicker; }
    juce::String getPartForTest() const { return komitesRoleBox.getText(); }

private:
    class KindCard;
    class SegmentControl;

    void buildKindCards();
    void buildKomitesPage();
    void buildInstrumentPage();
    void buildAudioPage();
    void buildBusPage();
    void addToPage(NewTracksRequest::Kind kind, juce::Component& component);
    void addCaption(NewTracksRequest::Kind kind, juce::Label& label, const juce::String& text);

    void setKind(NewTracksRequest::Kind kind);
    void updateCreateState();
    void applyThemeColours();
    void accept();
    void accept(const NewTracksRequest& chosen);
    void dismissContainingWindow();
    void setTrackCount(int count);
    void focusPicker();

    /** Picks a player and takes over its words and its part; false for an unknown id. */
    bool selectKomitesPreset(const juce::String& presetId);

    void layoutKomitesPage(juce::Rectangle<int> area);
    void layoutInstrumentPage(juce::Rectangle<int> area);
    void layoutAudioPage(juce::Rectangle<int> area);
    void layoutBusPage(juce::Rectangle<int> area);
    void paintKomitesBanner(juce::Graphics& g);

    void timerCallback() override;
    void refreshKomitesEngineStatus();

    NormaLookAndFeel& laf;
    NewTracksOptions options;
    NewTracksRequest request;
    std::function<void(const NewTracksRequest&)> onAccept;

    std::array<std::unique_ptr<KindCard>, 4> kindCards;
    std::array<NewTracksRequest::Kind, 4> kindCardKinds {};
    /** What shows for each kind, by the kind's number. */
    std::array<std::vector<juce::Component*>, 4> pages;
    std::vector<juce::Label*> captions;

    // Magenta player
    juce::Rectangle<int> komitesBannerBounds;
    KomitesSheetStatus komitesStatus;
    bool hasKomitesStatus = false;
    juce::TextButton komitesActionBtn { "Start Magenta" };
    SoundPicker komitesPicker;
    juce::Label komitesPromptLabel;
    juce::TextEditor komitesStyleEditor;
    juce::Label komitesRoleLabel;
    juce::ComboBox komitesRoleBox;
    juce::Label komitesListenLabel;
    juce::ComboBox komitesListenBox;
    juce::Label komitesStartLabel;
    std::unique_ptr<SegmentControl> komitesStartSegments; ///< writes its part, or plays live
    juce::ToggleButton komitesOpenToggle { "Show its panel" };

    // Software instrument
    CardPicker soundPicker;
    juce::Label trackCountLabel;
    juce::TextButton trackCountDown { "-" };
    juce::TextButton trackCountUp { "+" };
    juce::Label trackCountValue;

    // Audio
    juce::Label inputLabel;
    juce::ComboBox inputBox;
    juce::ToggleButton recordToggle { "Ready to record" };
    juce::ToggleButton monitorToggle { "Hear yourself through Kantus" };
    juce::Label voiceLabel;
    CardPicker voicePicker;

    // Bus
    juce::Label busSourceLabel;
    std::unique_ptr<SegmentControl> busSourceSegments;
    juce::Label busEffectLabel;
    CardPicker busPicker;

    std::unique_ptr<juce::TextButton> createButton;
    juce::TextButton cancelButton { "Cancel" };
    juce::TextButton drumsAndBassButton { "Add drums and bass" };

    juce::Rectangle<int> titleBounds;
    juce::Rectangle<int> subtitleBounds;
    juce::Rectangle<int> hintBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NewTracksDialog)
};

} // namespace kantus
