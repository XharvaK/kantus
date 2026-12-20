#pragma once

#include "engine/KomitesEngineService.h"
#include "ui/NormaLookAndFeel.h"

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
    juce::String patchId;         // library patch id, may be empty
    bool openLibraryPane = false;
    int trackCount = 1;           // 1..16

    // Audio
    int inputChannel = 1;         // 1-based hardware input
    bool stereoInput = false;
    juce::String audioPatchId;    // "dry", "broadcast", "cleanGuitar"
    bool inputMonitoring = false;
    bool recordEnable = false;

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
    The choices the New Tracks sheet offers. The app fills these from the library, the
    artist styles and the hardware inputs, so the sheet itself never reads the engine.
    Display arrays are index-parallel to their id arrays.
*/
struct NewTracksOptions {
    juce::StringArray patchNames;        // first entry "None" or "Auto (Style Match)"
    juce::StringArray patchIds;          // "" for None, "__auto__" for auto style match
    juce::StringArray inputNames;        // e.g. "Input 1 (Mono)"
    juce::StringArray busEffectNames;    // "Empty", "Studio Room Reverb", ...
    juce::StringArray busEffectIds;      // "", "room", "plate", "delay"
    /** The card the sheet opens on; the Jam tab's New Player asks for the Komites card. */
    NewTracksRequest::Kind initialKind = NewTracksRequest::Kind::instrument;

    /** Live Magenta RealTime status and actions for the Komites creation page. */
    std::function<KomitesSheetStatus()> getKomitesStatus;
    std::function<void()> onStartKomitesEngine;
    std::function<void()> onOpenKomitesSettings;

    /** Plays a Komites preset's preview file. The session has no sample preview player yet, so
        the sheet leaves this empty and the Play preview button only checks the file. */
    std::function<void(const juce::File&)> playPreviewFile;
};

/**
    Logic-style New Tracks sheet.

    Four track kind cards across the top; below them the settings of the chosen kind. The
    sheet holds a NewTracksRequest, so Create only needs to hand the value back. Create is
    enabled exactly when the chosen kind has the fields it needs (an Audio track needs an
    input channel).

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

    NewTracksRequest getRequestForTest() const;
    void selectKindForTest(NewTracksRequest::Kind kind);
    void acceptForTest();     // runs the same validation and callback path as Create
    void pressDrumsAndBassForTest() { drumsAndBassButton.onClick(); }
    bool isDrumsAndBassShownForTest() const { return drumsAndBassButton.isVisible(); }
    bool isCreateEnabledForTest() const;

    /** Test seams for the Komites card and its preset picker. */
    NewTracksRequest::Kind getKindCardKindForTest(int cardIndex) const;
    bool isKindCardSelectedForTest(int cardIndex) const;
    juce::StringArray getKindCardTitleLinesForTest(int cardIndex) const;
    void selectKindCardForTest(int cardIndex);
    juce::StringArray getKomitesFamilyHeadersForTest() const;
    bool selectKomitesPresetForTest(const juce::String& presetId);

private:
    class KindCard;
    class SegmentControl;
    class PrimaryButton;
    class PresetPicker;

    void buildKindCards();
    void buildKomitesPage();
    void buildInstrumentPage();
    void buildAudioPage();
    void buildBusPage();
    void addCaption(juce::Label& label, const juce::String& text);

    void setKind(NewTracksRequest::Kind kind);
    void updatePageVisibility();
    void updateCreateState();
    void applyThemeColours();
    void accept();
    void accept(const NewTracksRequest& chosen);
    void cancel();
    void dismissContainingWindow();

    /** Every offered id is required for Create; an empty list means the host offered nothing. */
    bool createEnabled() const;
    void setTrackCount(int count);
    void syncKomitesPage();
    void syncInstrumentPage();
    void syncAudioPage();
    void syncBusPage();

    void layoutKomitesPage(juce::Rectangle<int> area);
    void layoutInstrumentPage(juce::Rectangle<int> area);
    void layoutAudioPage(juce::Rectangle<int> area);
    void layoutBusPage(juce::Rectangle<int> area);

    void timerCallback() override;
    void refreshKomitesEngineStatus();
    void applyKomitesFamilyFilter(const juce::String& family);
    void updateCreateButtonLabel();

    /** Selects a preset in the picker and the request; false when the id is not in the list. */
    bool selectKomitesPreset(const juce::String& presetId, bool updateList);
    /** <the Kantus data folder>/komites/previews, where the preview WAVs live. */
    static juce::File komitesPreviewDir();

    NormaLookAndFeel& laf;
    NewTracksOptions options;
    NewTracksRequest request;
    std::function<void(const NewTracksRequest&)> onAccept;

    std::array<std::unique_ptr<KindCard>, 4> kindCards;
    std::array<NewTracksRequest::Kind, 4> kindCardKinds {};
    int hoveredCard = -1;

    // Komites player page (Magenta RealTime)
    juce::Rectangle<int> komitesBannerBounds;
    juce::Rectangle<int> komitesFilterRowBounds;
    KomitesSheetStatus komitesStatus;
    bool hasKomitesStatus = false;
    juce::TextButton komitesActionBtn { "Start Engine" };
    juce::String activeKomitesFamily { "All" };
    std::vector<std::unique_ptr<juce::TextButton>> komitesFamilyButtons;
    std::unique_ptr<PresetPicker> komitesPicker;
    juce::Label komitesPromptLabel;
    juce::TextEditor komitesStyleEditor;
    juce::Label komitesRoleLabel;
    std::unique_ptr<SegmentControl> komitesRoleSegments;
    juce::Label komitesListenLabel;
    juce::ComboBox komitesListenBox;
    juce::TextButton komitesPreviewBtn { "Play preview" };
    juce::ToggleButton komitesStartLiveToggle { "Start Live (I on)" };
    juce::ToggleButton komitesOpenToggle { "Open player dock" };

    // Software Instrument page
    juce::Label instrumentPatchLabel;
    juce::Label trackCountLabel;
    juce::ComboBox instrumentPatchBox;
    juce::ToggleButton libraryToggle { "Open Library Pane" };
    juce::TextButton trackCountDown { "-" };
    juce::TextButton trackCountUp { "+" };
    juce::Label trackCountValue;

    // Audio page
    juce::Label inputLabel;
    juce::Label inputModeLabel;
    juce::Label audioPatchLabel;
    juce::ComboBox inputBox;
    std::unique_ptr<SegmentControl> inputModeSegments;
    juce::ComboBox audioPatchBox;
    juce::ToggleButton monitorToggle { "Input Monitoring" };
    juce::ToggleButton recordToggle { "Record Enable" };

    // Aux / Bus page
    juce::Label busSourceLabel;
    juce::Label busEffectLabel;
    std::unique_ptr<SegmentControl> busSourceSegments;
    juce::ComboBox busEffectBox;

    std::unique_ptr<PrimaryButton> createButton;
    juce::TextButton cancelButton { "Cancel" };
    juce::TextButton drumsAndBassButton { "Create Drums and Bass" };

    juce::Rectangle<int> titleBounds;
    juce::Rectangle<int> subtitleBounds;
    juce::Rectangle<int> settingsCardBounds;
    juce::Rectangle<int> settingsCaptionBounds;
    juce::Rectangle<int> hintBounds;
    int settingsDividerY = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NewTracksDialog)
};

} // namespace kantus
