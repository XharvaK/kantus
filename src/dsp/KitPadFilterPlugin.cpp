#include "dsp/KitPadFilterPlugin.h"

namespace kantus {

const char* KitPadFilterPlugin::xmlTypeName = "kantusKitPadFilter";

namespace {

const juce::Identifier kPadNoteId("padNote");
const juce::Identifier kChokeNotesId("chokeNotes");

/** Kantus choke controller (the MIDI spec leaves 119 undefined). Keep in step with
    StarterInstrumentPlugin::kChokeController and QuickSamplerPlugin::kChokeController. */
constexpr int kKitChokeController = 119;

void setMaskBit(std::array<std::atomic<std::uint32_t>, 4>& mask, int note, bool value)
{
    if (note < 0 || note > 127)
        return;

    const auto index = static_cast<std::size_t>(note / 32);
    const auto bit = static_cast<std::uint32_t>(1u) << (note % 32);
    auto& word = mask[index];

    if (value)
        word.fetch_or(bit, std::memory_order_acq_rel);
    else
        word.fetch_and(~bit, std::memory_order_acq_rel);
}

bool maskHas(const std::array<std::atomic<std::uint32_t>, 4>& mask, int note) noexcept
{
    if (note < 0 || note > 127)
        return false;

    const auto index = static_cast<std::size_t>(note / 32);
    const auto bit = static_cast<std::uint32_t>(1u) << (note % 32);
    return (mask[index].load(std::memory_order_acquire) & bit) != 0;
}

} // namespace

KitPadFilterPlugin::KitPadFilterPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();
    padNoteValue.referTo(state, kPadNoteId, um, -1);
    chokeNotesValue.referTo(state, kChokeNotesId, um, juce::String {});
    applyState();
}

KitPadFilterPlugin::~KitPadFilterPlugin()
{
    notifyListenersOfDeletion();
}

void KitPadFilterPlugin::setPadNote(int note)
{
    const int clamped = juce::jlimit(-1, 127, note);

    if (padNoteValue.get() == clamped)
        return;

    padNoteValue = clamped;
    applyState();
    changed();
}

std::vector<int> KitPadFilterPlugin::getChokeNotes() const
{
    std::vector<int> notes;
    auto text = chokeNotesValue.get();

    for (auto token : juce::StringArray::fromTokens(text, ",", ""))
        if (token.trim().isNotEmpty())
            notes.push_back(juce::jlimit(0, 127, token.trim().getIntValue()));

    return notes;
}

void KitPadFilterPlugin::setChokeNotes(const std::vector<int>& notes)
{
    juce::StringArray tokens;

    for (int note : notes)
        if (note >= 0 && note <= 127)
            tokens.add(juce::String(note));

    const auto text = tokens.joinIntoString(",");

    if (chokeNotesValue.get() == text)
        return;

    chokeNotesValue = text;
    applyState();
    changed();
}

bool KitPadFilterPlugin::isChokedBy(int note) const noexcept
{
    return maskHas(chokeMask, note);
}

void KitPadFilterPlugin::applyState()
{
    padNote.store(juce::jlimit(-1, 127, padNoteValue.get()), std::memory_order_release);

    for (auto& word : chokeMask)
        word.store(0, std::memory_order_release);

    for (int note : getChokeNotes())
        setMaskBit(chokeMask, note, true);
}

void KitPadFilterPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (! isEnabled() || fc.bufferForMidiMessages == nullptr)
        return;

    const int wantedNote = padNote.load(std::memory_order_acquire);
    auto& midi = *fc.bufferForMidiMessages;

    // One pass, in place: a sibling pad's choke note-on becomes a Kantus choke at the same sample position;
    // every note that is not this pad's note is dropped. No allocation.
    for (int i = midi.size(); --i >= 0;)
    {
        const auto& message = midi[static_cast<std::size_t>(i)];
        const int note = message.getNoteNumber();

        if (message.isNoteOn() && note != wantedNote && maskHas(chokeMask, note))
        {
            // The choke is CC 119 = 127, which fades this pad's sounding voices over 5 ms. All Sound Off would
            // cut them and click. QuickSamplerPlugin and StarterInstrumentPlugin answer it (dsp-spec 4).
            juce::MidiMessage choke = juce::MidiMessage::controllerEvent(message.getChannel(), kKitChokeController, 127);
            choke.setTimeStamp(message.getTimeStamp());
            midi[static_cast<std::size_t>(i)] =
                te::MidiMessageWithSource(choke, message.mpeSourceID);
            continue;
        }

        if ((message.isNoteOn() || message.isNoteOff()) && note != wantedNote)
            midi.remove(i);
    }
}

void KitPadFilterPlugin::flushPluginStateToValueTree()
{
    writeState(nullptr);
    te::Plugin::flushPluginStateToValueTree();
}

void KitPadFilterPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    if (v.hasProperty(kPadNoteId))
        padNoteValue = juce::jlimit(-1, 127, static_cast<int>(v[kPadNoteId]));
    if (v.hasProperty(kChokeNotesId))
        chokeNotesValue = v[kChokeNotesId].toString();
    applyState();
}

void KitPadFilterPlugin::writeState(juce::UndoManager* um)
{
    state.setProperty(kPadNoteId, padNoteValue.get(), um);
    state.setProperty(kChokeNotesId, chokeNotesValue.get(), um);
}

} // namespace kantus
