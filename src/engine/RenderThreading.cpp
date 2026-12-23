#include "engine/RenderThreading.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/LeadInPlayback.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace kantus {
namespace {

/** The biggest pianos take seconds. A load that takes longer than this has gone wrong. */
constexpr int kLongestLoadMs = 60000;

std::atomic<bool> lastWorkerAcquireOnMessageThread { false };
std::atomic<bool> lastRenderTaskDestroyOnMessageThread { false };
std::atomic<int> destroyedRenderTaskCount { 0 };

std::mutex orphanMutex;
std::vector<std::unique_ptr<te::Edit::ScopedRenderStatus>> orphans;
std::vector<std::unique_ptr<te::Renderer::RenderTask>> renderTaskOrphans;

bool canTouchEditWithoutHop()
{
    return juce::MessageManager::getInstanceWithoutCreating() == nullptr
           || juce::MessageManager::existsAndIsCurrentThread();
}

/** True when this thread has been asked to exit, so a hop to the message thread is refused and
    a render task destroyed here cannot hand its node player back. */
bool isCurrentThreadExiting()
{
    if (te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit())
        return true;

    if (auto* thread = juce::Thread::getCurrentThread())
        return thread->threadShouldExit();

    return false;
}

/** Records the thread and destroys the task. Never call while holding orphanMutex: the task's
    node player may call back into the message thread. */
void destroyRenderTaskNow(std::unique_ptr<te::Renderer::RenderTask> task)
{
    if (task == nullptr)
        return;

    lastRenderTaskDestroyOnMessageThread.store(canTouchEditWithoutHop());
    destroyedRenderTaskCount.fetch_add(1);
    task.reset();
}

/** Tracktion rebuilds a curve's iterator on a 10 ms timer after the curve changes (clip
    curve modifiers in particular), so a render that starts before that timer fires would
    play the old curve. updateStream runs any pending rebuild now. Message thread only. */
void flushPendingAutomationStreams(te::Edit& edit)
{
    if (!juce::MessageManager::existsAndIsCurrentThread())
        return;

    for (auto* parameter : edit.getAllAutomatableParams(true))
        if (parameter != nullptr)
            parameter->updateStream();
}

} // namespace

//==============================================================================
RenderTracks::RenderTracks(const juce::Array<te::Track*>& tracks)
{
    for (auto* track : tracks)
        if (track != nullptr)
            ids.add(track->itemID);
}

RenderTracks RenderTracks::wholeSong()
{
    RenderTracks tracks;
    tracks.everything = true;
    return tracks;
}

juce::Array<te::Track*> RenderTracks::find(te::Edit& edit) const
{
    if (everything)
        return te::getAllTracks(edit);

    juce::Array<te::Track*> tracks;
    for (const auto& id : ids)
        if (auto* track = te::findTrackForID(edit, id))
            tracks.addIfNotAlreadyThere(track);
    return tracks;
}

juce::Array<te::Track*> RenderTracks::findWithSources(te::Edit& edit, juce::Array<te::EditItemID>& sources) const
{
    auto tracks = find(edit);
    sources.clear();
    if (everything || tracks.isEmpty())
        return tracks;

    sources = te::findStemSourceTracks(edit, ids);
    for (const auto& id : sources)
        if (auto* source = te::findTrackForID(edit, id))
            tracks.addIfNotAlreadyThere(source);
    return tracks;
}

std::unique_ptr<te::Renderer::RenderTask> makeRenderTask(const juce::String& name, const RenderTracks& tracks,
                                                         te::Renderer::Parameters params, bool playLeadIns)
{
    std::unique_ptr<te::Renderer::RenderTask> task;
    const auto build = [&] {
        const LeadInPlayback::ScopedInRender leadIns(playLeadIns);
        const auto found = tracks.findWithSources(*params.edit, params.tracksToProcessWhileMuted);
        if (found.isEmpty())
            return;
        params.tracksToDo = te::toBitSet(found);
        task = std::make_unique<te::Renderer::RenderTask>(name, params, nullptr, nullptr);
    };

    if (canTouchEditWithoutHop())
        build();
    else if (! te::callBlockingCatching(build))
        return nullptr;
    return task;
}

//==============================================================================
bool MessageThreadRenderStatus::isAnySoundLoading(te::Edit& edit)
{
    for (auto* plugin : te::getAllPlugins(edit, false))
        if (auto* synth = dynamic_cast<StarterInstrumentPlugin*>(plugin); synth != nullptr && synth->isBankLoading())
            return true;

    return false;
}

MessageThreadRenderStatus::MessageThreadRenderStatus(te::Edit& editToRender)
    : edit(editToRender)
{
    if (canTouchEditWithoutHop()) {
        for (auto* plugin : te::getAllPlugins(edit, false))
            if (auto* synth = dynamic_cast<StarterInstrumentPlugin*>(plugin))
                synth->finishLoading(kLongestLoadMs);

        flushPendingAutomationStreams(edit);
        status = std::make_unique<te::Edit::ScopedRenderStatus>(edit, true);
        return;
    }

    // Worker thread: Tracktion frees the playback context here, which must run on the message
    // thread. A worker that is asked to exit while it waits gets false and holds nothing.
    // The lambda only runs if the wait succeeded, so it never outlives this constructor.
    // A sound that is still loading arrives on the message thread too, so the wait is out here.
    const auto deadline = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(kLongestLoadMs);
    bool acquired = false, loading = true;

    while (loading) {
        loading = false;
        acquired = te::callBlockingCatching([this, &loading, deadline] {
            loading = juce::Time::getMillisecondCounter() < deadline && isAnySoundLoading(edit);
            if (loading)
                return;

            lastWorkerAcquireOnMessageThread.store(juce::MessageManager::existsAndIsCurrentThread());
            flushPendingAutomationStreams(edit);
            status = std::make_unique<te::Edit::ScopedRenderStatus>(edit, true);
        });

        if (loading && isCurrentThreadExiting())
            break;
        if (loading)
            juce::Thread::sleep(30);
    }

    if (!acquired) {
        lastWorkerAcquireOnMessageThread.store(false);
        status.reset();
    }
}

MessageThreadRenderStatus::~MessageThreadRenderStatus()
{
    if (status == nullptr)
        return;

    if (canTouchEditWithoutHop()) {
        status.reset();
        return;
    }

    // Releasing may reallocate the playback context, so it hops to the message thread too. If the
    // hop is refused because this worker is being cancelled, the status is parked in the orphan
    // list until the message thread releases it.
    auto* raw = status.release();
    const bool released = te::callBlockingCatching([raw] {
        std::unique_ptr<te::Edit::ScopedRenderStatus> owned(raw);
    });

    if (!released) {
        {
            std::scoped_lock lock(orphanMutex);
            orphans.emplace_back(raw);
        }

        juce::MessageManager::callAsync([] { MessageThreadRenderStatus::releaseOrphans(); });
    }
}

bool MessageThreadRenderStatus::isHeld() const noexcept
{
    return status != nullptr;
}

void MessageThreadRenderStatus::releaseOrphans()
{
    jassert(juce::MessageManager::getInstance()->isThisTheMessageThread());

    std::vector<std::unique_ptr<te::Edit::ScopedRenderStatus>> toRelease;
    std::vector<std::unique_ptr<te::Renderer::RenderTask>> tasksToDestroy;
    {
        std::scoped_lock lock(orphanMutex);
        toRelease.swap(orphans);
        tasksToDestroy.swap(renderTaskOrphans);
    }

    // The task owns the render graph, so it goes before the status that guards the Edit: a
    // playback graph may only be built once the render graph has released its plugins.
    for (auto& task : tasksToDestroy)
        destroyRenderTaskNow(std::move(task));

    // Destroyed outside the lock, on the message thread.
    toRelease.clear();
}

void MessageThreadRenderStatus::orphanRenderTask(std::unique_ptr<te::Renderer::RenderTask> task)
{
    if (task == nullptr)
        return;

    // Destroying the task before the status that guards the Edit keeps the render graph alive
    // until its node player has been handed back. That is safe here whenever this thread can
    // still hop to the message thread: only an exiting worker cannot.
    if (canTouchEditWithoutHop() || !isCurrentThreadExiting()) {
        destroyRenderTaskNow(std::move(task));
        return;
    }

    {
        std::scoped_lock lock(orphanMutex);
        renderTaskOrphans.emplace_back(std::move(task));
    }

    juce::MessageManager::callAsync([] { MessageThreadRenderStatus::releaseOrphans(); });
}

int MessageThreadRenderStatus::getOrphanedRenderTaskCountForTest()
{
    std::scoped_lock lock(orphanMutex);
    return static_cast<int>(renderTaskOrphans.size());
}

bool MessageThreadRenderStatus::didLastRenderTaskDestructionRunOnMessageThreadForTest()
{
    return lastRenderTaskDestroyOnMessageThread.load();
}

int MessageThreadRenderStatus::getDestroyedRenderTaskCountForTest()
{
    return destroyedRenderTaskCount.load();
}

void MessageThreadRenderStatus::resetRenderTaskStatsForTest()
{
    destroyedRenderTaskCount.store(0);
    lastRenderTaskDestroyOnMessageThread.store(false);
}

int MessageThreadRenderStatus::getOrphanCountForTest()
{
    std::scoped_lock lock(orphanMutex);
    return static_cast<int>(orphans.size());
}

bool MessageThreadRenderStatus::lastAcquireRanOnMessageThreadForTest()
{
    return lastWorkerAcquireOnMessageThread.load();
}

} // namespace kantus
