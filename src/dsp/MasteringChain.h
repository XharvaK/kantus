#pragma once

#include <tracktion_engine/tracktion_engine.h>

namespace kantus::mastering_chain {

namespace te = tracktion;

/** Marks the plugins that "Master the song" put on the master. */
inline const juce::Identifier& tag()
{
    static const juce::Identifier id("kantusMasteringAssistant");
    return id;
}

inline bool isPartOfIt(const te::Plugin& plugin)
{
    return static_cast<bool>(plugin.state.getProperty(tag(), false));
}

/** While one of these lives, a graph built on the message thread leaves the mastering out.
    So the song can be measured as it is without it, and nothing in the song changes. */
class ScopedLeaveOut final {
public:
    explicit ScopedLeaveOut(bool shouldLeaveOut) : active(shouldLeaveOut)
    {
        JUCE_ASSERT_MESSAGE_THREAD
        depth() += active ? 1 : 0;
    }
    ~ScopedLeaveOut() { depth() -= active ? 1 : 0; }

    static bool leavesOut(const te::Plugin& plugin)
    {
        return depth() > 0 && isPartOfIt(plugin);
    }

private:
    static int& depth()
    {
        static int value = 0;
        return value;
    }

    bool active;
    JUCE_DECLARE_NON_COPYABLE(ScopedLeaveOut)
};

} // namespace kantus::mastering_chain
