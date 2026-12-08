#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace kantus {

namespace te = tracktion;

/** Per-pad MIDI filter for a drum machine kit. The conductor's MIDI reaches every pad track;
    this keeps only the notes belonging to one pad, and turns a sibling pad's choke note into a
    Kantus choke (CC 119 = 127, which fades this pad's voices over 5 ms) so a closed hat chokes an
    open hat without a click. RT-01: the buffer is filtered in place and nothing is allocated on
    the audio thread. */
class KitPadFilterPlugin final : public te::Plugin {
public:
    explicit KitPadFilterPlugin(te::PluginCreationInfo info);
    ~KitPadFilterPlugin() override;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Kit Pad Filter"; }

    juce::String getName() const override { return "Kit Pad Filter"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Pad"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kit Pad MIDI Filter Plugin"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool shouldSanitiseOutput() const noexcept override { return false; }

    void initialise(const te::PluginInitialisationInfo&) override {}
    void deinitialise() override {}
    void reset() override {}

    void applyToBuffer(const te::PluginRenderContext& fc) override;
    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    int getPadNote() const noexcept { return padNote.load(std::memory_order_acquire); }
    void setPadNote(int note);

    std::vector<int> getChokeNotes() const;
    void setChokeNotes(const std::vector<int>& notes);

    /** Test seam: the choke set as the audio thread sees it. */
    bool isChokedBy(int note) const noexcept;

private:
    void applyState();
    void writeState(juce::UndoManager* um);

    juce::CachedValue<int> padNoteValue;
    juce::CachedValue<juce::String> chokeNotesValue;

    std::atomic<int> padNote { -1 };
    std::array<std::atomic<std::uint32_t>, 4> chokeMask {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KitPadFilterPlugin)
};

} // namespace kantus
