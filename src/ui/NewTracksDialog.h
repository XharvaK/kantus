#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>

namespace kantus {

/**
    What the New Tracks sheet asks the app to create.

    One struct covers the four kinds: only the fields that belong to the chosen kind are
    meaningful, which keeps the sheet's result a single plain value the caller can switch on.
*/
struct NewTracksRequest {
    enum class Kind {
        sessionPlayer,
        instrument,
        audio,
        bus,
        komitesPlayer
    };

    Kind kind = Kind::instrument;

    // Session Player
    juce::String playerRole;      // "drummer", "bass", "keys", "section"
    juce::String styleId;         // one of NewTracksOptions::genreIds
    int regionBars = 8;           // 4 or 8
    bool loopWithCycle = true;
    bool openSessionPlayerEditor = true;

    // Komites player (Komites Live L2): a KomitesPresets id; the main window creates it with
    // KomitesController::createPlayer, selects it and opens its dock tab.
    juce::String komitesPresetId;
    bool openKomitesEditor = true;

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

/**
    The choices the New Tracks sheet offers. The app fills these from the library, the
    artist styles and the hardware inputs, so the sheet itself never reads the engine.
    Display arrays are index-parallel to their id arrays.
*/
struct NewTracksOptions {
    juce::StringArray playerRoleNames;   // display names, index-parallel to playerRoleIds
    juce::StringArray playerRoleIds;
    juce::StringArray genreNames;        // grouped display names, e.g. "Rock · Driving"
    juce::StringArray genreIds;
    juce::StringArray drummerGenreNames; // optional role-specific styles (falls back to genreNames when empty)
    juce::StringArray drummerGenreIds;
    juce::StringArray percussionGenreNames;
    juce::StringArray percussionGenreIds;
    juce::StringArray bassGenreNames;
    juce::StringArray bassGenreIds;
    juce::StringArray keysGenreNames;
    juce::StringArray keysGenreIds;
    juce::StringArray guitarGenreNames;
    juce::StringArray guitarGenreIds;
    juce::StringArray synthGenreNames;
    juce::StringArray synthGenreIds;
    juce::StringArray stringsGenreNames;
    juce::StringArray stringsGenreIds;
    juce::StringArray hornsGenreNames;
    juce::StringArray hornsGenreIds;
    juce::StringArray sectionGenreNames;
    juce::StringArray sectionGenreIds;
    juce::StringArray patchNames;        // first entry "None" or "Auto (Style Match)"
    juce::StringArray patchIds;          // "" for None, "__auto__" for auto style match
    juce::StringArray inputNames;        // e.g. "Input 1 (Mono)"
    juce::StringArray busEffectNames;    // "Empty", "Studio Room Reverb", ...
    juce::StringArray busEffectIds;      // "", "room", "plate", "delay"

    /** Plays a Komites preset's preview file. The session has no sample preview player yet, so
        the sheet leaves this empty and the Play preview button only checks the file. */
    std::function<void(const juce::File&)> playPreviewFile;
};

/**
    Logic-style New Tracks sheet.

    Four track kind cards across the top; below them the settings of the chosen kind. The
    sheet holds a NewTracksRequest, so Create only needs to hand the value back. Create is
    enabled exactly when the chosen kind has the fields it needs (a Session Player needs a
    role and a style; an Audio track needs an input channel).

    Paint only reads Norma tokens: surface_overlay for the sheet, surface_raised for the
    cards, accent_fill for the selected card border, and the daw.track_* badge colours.
*/
class NewTracksDialog final : public juce::Component {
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
    bool isCreateEnabledForTest() const;

    /** Test seam: selects a Session Player role by id. False when the role is not offered. */
    bool selectPlayerRoleForTest(const juce::String& roleId);

    /** Test seams for the Komites card and its preset picker. */
    NewTracksRequest::Kind getKindCardKindForTest(int cardIndex) const;
    void selectKindCardForTest(int cardIndex);
    juce::StringArray getKomitesFamilyHeadersForTest() const;
    bool selectKomitesPresetForTest(const juce::String& presetId);

private:
    class KindCard;
    class SegmentControl;
    class PrimaryButton;
    class PresetPicker;

    void buildKindCards();
    void buildSessionPlayerPage();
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
    void cancel();
    void dismissContainingWindow();

    /** Every offered id is required for Create; an empty list means the host offered nothing. */
    bool createEnabled() const;
    void setTrackCount(int count);
    void syncSessionPlayerPage();
    void syncKomitesPage();
    void syncInstrumentPage();
    void syncAudioPage();
    void syncBusPage();

    void layoutSessionPlayerPage(juce::Rectangle<int> area);
    void layoutKomitesPage(juce::Rectangle<int> area);
    void layoutInstrumentPage(juce::Rectangle<int> area);
    void layoutAudioPage(juce::Rectangle<int> area);
    void layoutBusPage(juce::Rectangle<int> area);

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

    // Komites player page
    std::unique_ptr<PresetPicker> komitesPicker;
    juce::Label komitesAuditionLabel;
    juce::TextButton komitesPreviewBtn { "Play preview" };
    juce::ToggleButton komitesOpenToggle { "Open the player after creating" };

    // Session Player page
    juce::Label roleLabel;
    juce::Label styleLabel;
    juce::Label playerPatchLabel;
    juce::Label lengthLabel;
    std::unique_ptr<SegmentControl> roleSegments;
    std::unique_ptr<SegmentControl> lengthSegments;
    juce::ComboBox styleBox;
    juce::ComboBox playerPatchBox;
    juce::ToggleButton loopToggle { "Loop with Cycle" };
    juce::ToggleButton openEditorToggle { "Open Komites Editor" };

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

    juce::Rectangle<int> titleBounds;
    juce::Rectangle<int> subtitleBounds;
    juce::Rectangle<int> settingsCaptionBounds;
    juce::Rectangle<int> hintBounds;
    int settingsDividerY = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NewTracksDialog)
};

} // namespace kantus
