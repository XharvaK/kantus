#include "dsp/KitPadSourcePlugin.h"

#include "engine/Profiling.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace kantus {

namespace {

const juce::Identifier kConductorIdProp { "conductorTrackId" };
const juce::Identifier kPadNoteProp { "padNote" };
const juce::Identifier kChokeNotesProp { "chokeNotes" };

/** A conductor note shorter than this still gets a note off after its note on, never at the same time. */
constexpr double kMinimumNoteSeconds = 0.001;

/** An edit time gap larger than this between two blocks counts as a jump (loop, seek or render start). */
constexpr double kJumpToleranceSeconds = 0.0005;

constexpr int kMidiChannel = 1;

juce::String formatNoteList(const std::vector<int>& notes)
{
    juce::String text;

    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (i > 0)
            text << ",";
        text << juce::String(notes[i]);
    }

    return text;
}

std::vector<int> parseNoteList(const juce::String& text)
{
    std::vector<int> notes;
    if (text.isEmpty())
        return notes;

    for (const auto& token : juce::StringArray::fromTokens(text, ",", "")) {
        const int note = token.trim().getIntValue();
        if (note >= 0 && note <= 127)
            notes.push_back(note);
    }

    return notes;
}

struct ScopedAudioFlight {
    std::atomic<int>& counter;

    explicit ScopedAudioFlight(std::atomic<int>& c) noexcept : counter(c)
    {
        counter.fetch_add(1, std::memory_order_seq_cst);
    }

    ~ScopedAudioFlight() noexcept
    {
        counter.fetch_sub(1, std::memory_order_seq_cst);
    }
};

} // namespace

//==============================================================================
const char* KitPadSourcePlugin::xmlTypeName = "kantusKitPadSource";

juce::ValueTree KitPadSourcePlugin::create(te::EditItemID conductorTrackId, int padNote, const std::vector<int>& chokeNotes)
{
    juce::ValueTree v(te::IDs::PLUGIN);
    v.setProperty(te::IDs::type, xmlTypeName, nullptr);
    v.setProperty(kConductorIdProp, conductorTrackId.isValid() ? conductorTrackId.toString() : juce::String {}, nullptr);
    v.setProperty(kPadNoteProp, padNote, nullptr);
    v.setProperty(kChokeNotesProp, formatNoteList(chokeNotes), nullptr);
    return v;
}

//==============================================================================
KitPadSourcePlugin::StateWatcher::StateWatcher(std::function<void()> onChangeToUse, bool midiClipsOnlyIn)
    : onChange(std::move(onChangeToUse)),
      midiClipsOnly(midiClipsOnlyIn)
{
}

KitPadSourcePlugin::StateWatcher::~StateWatcher()
{
    detach();
}

void KitPadSourcePlugin::StateWatcher::attach(const juce::ValueTree& tree)
{
    if (tree == watched)
        return;

    detach();

    if (tree.isValid()) {
        watched = tree;
        watched.addListener(this);
    }
}

void KitPadSourcePlugin::StateWatcher::detach()
{
    if (watched.isValid())
        watched.removeListener(this);

    watched = juce::ValueTree {};
}

bool KitPadSourcePlugin::StateWatcher::isRelevantTree(const juce::ValueTree& tree) const
{
    if (! midiClipsOnly)
        return true;

    for (auto t = tree; t.isValid(); t = t.getParent()) {
        if (t.hasType(te::IDs::MIDICLIP))
            return true;
        if (t == watched)
            break;
    }

    return false;
}

bool KitPadSourcePlugin::StateWatcher::isRelevantChild(const juce::ValueTree& parent,
                                                       const juce::ValueTree& child) const
{
    if (! midiClipsOnly)
        return true;

    return child.hasType(te::IDs::MIDICLIP) || isRelevantTree(parent);
}

void KitPadSourcePlugin::StateWatcher::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier&)
{
    if (isRelevantTree(tree))
        notify();
}

void KitPadSourcePlugin::StateWatcher::valueTreeChildAdded(juce::ValueTree& parent, juce::ValueTree& child)
{
    if (isRelevantChild(parent, child))
        notify();
}

void KitPadSourcePlugin::StateWatcher::valueTreeChildRemoved(juce::ValueTree& parent, juce::ValueTree& child, int)
{
    if (isRelevantChild(parent, child))
        notify();
}

void KitPadSourcePlugin::StateWatcher::valueTreeChildOrderChanged(juce::ValueTree& parent, int, int)
{
    if (! midiClipsOnly || parent == watched || isRelevantTree(parent))
        notify();
}

void KitPadSourcePlugin::StateWatcher::valueTreeParentChanged(juce::ValueTree& tree)
{
    if (! midiClipsOnly || tree == watched || isRelevantTree(tree))
        notify();
}

void KitPadSourcePlugin::StateWatcher::valueTreeRedirected(juce::ValueTree& tree)
{
    if (! midiClipsOnly || tree == watched || isRelevantTree(tree))
        notify();
}

void KitPadSourcePlugin::StateWatcher::notify()
{
    if (onChange)
        onChange();
}

//==============================================================================
KitPadSourcePlugin::KitPadSourcePlugin(te::PluginCreationInfo info)
    : te::Plugin(info),
      conductorWatcher([this] { requestSnapshotRebuild(); }, true),
      tempoWatcher([this] { requestSnapshotRebuild(); }, false)
{
    auto* um = getUndoManager();

    conductorIdValue.referTo(state, kConductorIdProp, um, juce::String {});
    padNoteValue.referTo(state, kPadNoteProp, um, -1);
    chokeNotesValue.referTo(state, kChokeNotesProp, um, juce::String {});

    requestSnapshotRebuild();
}

KitPadSourcePlugin::~KitPadSourcePlugin()
{
    conductorWatcher.detach();
    tempoWatcher.detach();

    aliveToken->store(false, std::memory_order_release);
    activeSnapshot.store(nullptr, std::memory_order_seq_cst);
    notifyListenersOfDeletion();

    std::lock_guard<std::mutex> lock(snapshotManageMutex);
    ownedSnapshot.reset();
    retiredSnapshots.clear();
}

te::EditItemID KitPadSourcePlugin::getConductorTrackId() const
{
    const auto text = conductorIdValue.get();
    return text.isEmpty() ? te::EditItemID {} : te::EditItemID::fromString(text);
}

int KitPadSourcePlugin::getPadNote() const
{
    return padNoteValue.get();
}

std::vector<int> KitPadSourcePlugin::getChokeNotes() const
{
    return parseNoteList(chokeNotesValue.get());
}

juce::String KitPadSourcePlugin::getName() const
{
    return getPluginName();
}

juce::String KitPadSourcePlugin::getShortName(int suggestedLength)
{
    if (suggestedLength <= 6)
        return "KitSrc";

    return "Kit Pad Source";
}

int KitPadSourcePlugin::getNumOutputChannelsGivenInputs(int)
{
    return 2;
}

te::Plugin::BusLayout KitPadSourcePlugin::getBusses() const
{
    return BusLayout::singleStereoInOut();
}

void KitPadSourcePlugin::initialise(const te::PluginInitialisationInfo& info)
{
    currentSampleRate = info.sampleRate > 0.0 ? info.sampleRate : 48000.0;
    sampleRate = currentSampleRate;
    blockSizeSamples = info.blockSizeSamples > 0 ? info.blockSizeSamples : 512;

    hasLastBlock = false;
    lastBlockEnd = 0.0;
}

void KitPadSourcePlugin::deinitialise()
{
    std::lock_guard<std::mutex> lock(snapshotManageMutex);
    reclaimRetiredSnapshotsLocked();
}

void KitPadSourcePlugin::reset()
{
    timelineResetRequested.store(true, std::memory_order_release);
}

void KitPadSourcePlugin::midiPanic()
{
    // The pad note's voices belong to the Quick Sampler, which panics on its own. Only the timeline state resets here.
    timelineResetRequested.store(true, std::memory_order_release);
}

void KitPadSourcePlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void KitPadSourcePlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, conductorIdValue, padNoteValue, chokeNotesValue);
    requestSnapshotRebuild();
}

void KitPadSourcePlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree == state && (property == kConductorIdProp || property == kPadNoteProp || property == kChokeNotesProp))
        requestSnapshotRebuild();

    te::Plugin::valueTreePropertyChanged(tree, property);
}

//==============================================================================
// Message thread

void KitPadSourcePlugin::requestSnapshotRebuild()
{
    triggerAsyncUpdate();
}

void KitPadSourcePlugin::handleAsyncUpdate()
{
    attachWatchers();
    publishSnapshot(buildSnapshot());
}

void KitPadSourcePlugin::attachWatchers()
{
    const auto conductorId = getConductorTrackId();
    auto* conductor = conductorId.isValid() ? dynamic_cast<te::AudioTrack*>(te::findTrackForID(edit, conductorId))
                                            : nullptr;

    conductorWatcher.attach(conductor != nullptr ? conductor->state : juce::ValueTree {});
    tempoWatcher.attach(edit.tempoSequence.getState());
}

std::shared_ptr<KitPadSourcePlugin::Snapshot> KitPadSourcePlugin::buildSnapshot() const
{
    auto snapshot = std::make_shared<Snapshot>();
    snapshot->padNote = juce::jlimit(-1, 127, padNoteValue.get());

    if (snapshot->padNote < 0)
        return snapshot;

    const auto chokeNotes = getChokeNotes();

    const auto conductorId = getConductorTrackId();
    auto* conductor = conductorId.isValid() ? dynamic_cast<te::AudioTrack*>(te::findTrackForID(edit, conductorId))
                                            : nullptr;
    if (conductor == nullptr)
        return snapshot;

    for (auto* clip : conductor->getClips()) {
        auto* midiClip = dynamic_cast<te::MidiClip*>(clip);
        if (midiClip == nullptr || midiClip->isMuted())
            continue;

        // Edit-time seconds, with the clip's start, offset, loop, tempo and groove already applied.
        auto sequence = midiClip->getSequenceLooped()
                            .exportToPlaybackMidiSequence(*midiClip, te::MidiList::TimeBase::seconds, false);
        sequence.updateMatchedPairs();

        for (int i = 0; i < sequence.getNumEvents(); ++i) {
            auto* holder = sequence.getEventPointer(i);
            if (holder == nullptr || !holder->message.isNoteOn())
                continue;

            const int note = holder->message.getNoteNumber();
            const bool isPadNote = note == snapshot->padNote;
            const bool isChokeNote = std::find(chokeNotes.begin(), chokeNotes.end(), note) != chokeNotes.end();

            if (!isPadNote && !isChokeNote)
                continue;

            const double start = sequence.getEventTime(i);

            if (isChokeNote)
                snapshot->chokeStarts.push_back(start);

            if (isPadNote) {
                const int offIndex = sequence.getIndexOfMatchingKeyUp(i);
                const double rawEnd = offIndex >= 0 ? sequence.getEventTime(offIndex) : start;

                NoteSpan span;
                span.start = start;
                span.end = std::max(rawEnd, start + kMinimumNoteSeconds);
                span.velocity = juce::jlimit(1, 127, static_cast<int>(holder->message.getVelocity()));
                snapshot->byStart.push_back(span);
            }
        }
    }

    std::sort(snapshot->byStart.begin(), snapshot->byStart.end(),
              [](const NoteSpan& a, const NoteSpan& b) { return a.start < b.start; });

    snapshot->byEnd = snapshot->byStart;
    std::sort(snapshot->byEnd.begin(), snapshot->byEnd.end(),
              [](const NoteSpan& a, const NoteSpan& b) { return a.end < b.end; });

    std::sort(snapshot->chokeStarts.begin(), snapshot->chokeStarts.end());

    return snapshot;
}

void KitPadSourcePlugin::publishSnapshot(std::shared_ptr<Snapshot> snapshot)
{
    std::lock_guard<std::mutex> lock(snapshotManageMutex);

    snapshot->revision = ++revisionCounter;

    if (ownedSnapshot != nullptr)
        retiredSnapshots.push_back(std::move(ownedSnapshot));

    ownedSnapshot = std::move(snapshot);
    activeSnapshot.store(ownedSnapshot.get(), std::memory_order_seq_cst);

    reclaimRetiredSnapshotsLocked();
    if (! retiredSnapshots.empty())
        scheduleRetiredSnapshotReclaim();
}

void KitPadSourcePlugin::reclaimRetiredSnapshotsLocked()
{
    // Safe once no audio callback can be inside applyToBuffer with an old pointer.
    if (audioInFlight.load(std::memory_order_seq_cst) == 0)
        retiredSnapshots.clear();
}

void KitPadSourcePlugin::scheduleRetiredSnapshotReclaim()
{
    // The audio thread is often in flight on every publish, so the retired snapshots are
    // retried on a timer instead of waiting for a publish that happens to catch it idle
    // (plan 22 item 2H-B02).
    auto alive = aliveToken;
    juce::Timer::callAfterDelay(50, [this, alive] {
        if (! alive->load(std::memory_order_acquire))
            return;

        std::lock_guard<std::mutex> lock(snapshotManageMutex);
        reclaimRetiredSnapshotsLocked();
        if (! retiredSnapshots.empty())
            scheduleRetiredSnapshotReclaim();
    });
}

//==============================================================================
// Audio thread (no allocation beyond the engine's MIDI buffer, no locks, no logging)

void KitPadSourcePlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("KitPad applyToBuffer");
    if (fc.bufferForMidiMessages == nullptr)
        return;

    // Replace whatever arrived from the track input, but keep the all-notes-off flag from a playhead jump.
    auto& midi = *fc.bufferForMidiMessages;
    const bool allNotesOff = midi.isAllNotesOff;
    midi.clear();
    midi.isAllNotesOff = allNotesOff;

    const double blockStart = fc.editTime.getStart().inSeconds();
    const double blockEnd = fc.editTime.getEnd().inSeconds();

    const bool resetRequested = timelineResetRequested.exchange(false, std::memory_order_acq_rel);

    if (!isEnabled() || !fc.isPlaying || !(blockEnd > blockStart)) {
        hasLastBlock = false;
        return;
    }

    ScopedAudioFlight flightGuard(audioInFlight);

    const Snapshot* snapshot = activeSnapshot.load(std::memory_order_seq_cst);
    if (snapshot == nullptr || snapshot->padNote < 0) {
        hasLastBlock = false;
        return;
    }

    const bool jumped = resetRequested
                        || !hasLastBlock
                        || std::abs(blockStart - lastBlockEnd) > kJumpToleranceSeconds
                        || snapshot->revision != lastRevision;

    hasLastBlock = true;
    lastBlockEnd = blockEnd;
    lastRevision = snapshot->revision;

    // After a jump, release the pad note first so no voice is left ringing from the old position.
    if (jumped)
        midi.addMidiMessage(juce::MidiMessage::noteOff(kMidiChannel, snapshot->padNote), 0.0, 0);

    // 1. Note offs that end inside this block.
    const auto& ends = snapshot->byEnd;
    auto endIt = std::lower_bound(ends.begin(), ends.end(), blockStart,
                                  [](const NoteSpan& span, double time) { return span.end < time; });

    for (; endIt != ends.end() && endIt->end < blockEnd; ++endIt)
        midi.addMidiMessage(juce::MidiMessage::noteOff(kMidiChannel, snapshot->padNote),
                            endIt->end - blockStart, 0);

    // 2. Choke: All Sound Off for the Quick Sampler when a choke partner starts. Before the note ons, so a
    //    partner that starts at the same time as this pad does not cut the new voice.
    const auto& chokes = snapshot->chokeStarts;
    auto chokeIt = std::lower_bound(chokes.begin(), chokes.end(), blockStart);

    for (; chokeIt != chokes.end() && *chokeIt < blockEnd; ++chokeIt)
        midi.addMidiMessage(juce::MidiMessage::allSoundOff(kMidiChannel), *chokeIt - blockStart, 0);

    // 3. Note ons that start inside this block.
    const auto& starts = snapshot->byStart;
    auto startIt = std::lower_bound(starts.begin(), starts.end(), blockStart,
                                    [](const NoteSpan& span, double time) { return span.start < time; });

    for (; startIt != starts.end() && startIt->start < blockEnd; ++startIt)
        midi.addMidiMessage(juce::MidiMessage::noteOn(kMidiChannel, snapshot->padNote,
                                                      static_cast<juce::uint8>(startIt->velocity)),
                            startIt->start - blockStart, 0);
}

} // namespace kantus
