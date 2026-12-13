#include "tests/P4ComposerSelfTests.h"

#include "engine/AgentBridgeClient.h"
#include "engine/AudioSession.h"
#include "ui/ComposerComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

/** Paints the whole component into an offscreen software image. No peer and no desktop
    window are created, so the suite runs headless. */
void paintOffscreen (juce::Component& component, int width, int height)
{
    juce::Image image (juce::Image::ARGB, width, height, true, juce::SoftwareImageType());
    juce::Graphics graphics (image);
    component.paintEntireComponent (graphics, true);
}

void resetCounters()
{
    composerTranscriptCounters() = ComposerTranscriptCounters{};
}

AgentBridgeEvent deltaEvent (const juce::String& text)
{
    AgentBridgeEvent event;
    event.kind = "delta";
    event.text = text;
    return event;
}

void buildStaticItems (ComposerComponent& composer, int count)
{
    for (int i = 0; i < count; ++i)
    {
        if (i % 3 == 0)
        {
            composer.appendUserMessageForTest (
                "Question " + juce::String (i)
                + ": can you tighten the low end and keep the vocal sitting above it?");
        }
        else
        {
            composer.appendAgentMessageForTest (
                "Reply **" + juce::String (i) + "** with `HPF 45 Hz` and a short list:\n\n"
                "- Keep the kick around `-6 dBFS`.\n"
                "- Solo the drum bus before you compare.\n\n"
                "The rest of the mix should stay exactly where it is.");
        }
    }
}

} // namespace

void runP4ComposerSelfTests (AudioSession& session,
                             const std::function<void (const juce::String&, bool)>& check)
{
    juce::ignoreUnused (session);

    std::unique_ptr<juce::ScopedJuceInitialiser_GUI> initialiser;

    if (juce::MessageManager::getInstanceWithoutCreating() == nullptr)
        initialiser = std::make_unique<juce::ScopedJuceInitialiser_GUI>();

    ComposerComponent::setTimestampOverrideForScreenshot ("12:00");

    NormaLookAndFeel laf;
    AgentBridgeClient bridge;

    //==============================================================================
    // Two identical paints: the second re-parses and re-measures nothing
    //==============================================================================

    {
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        buildStaticItems (composer, 20);

        check ("P4Composer_TranscriptHasTwentyItems", composer.getMessageCountForTest() == 20);

        paintOffscreen (composer, 380, 640);
        resetCounters();
        paintOffscreen (composer, 380, 640);

        check ("P4Composer_SecondPaintParsesNoMarkdown",
                composerTranscriptCounters().parseBlocksCalls == 0);
        check ("P4Composer_SecondPaintMeasuresNoItem",
                composerTranscriptCounters().itemMeasurements == 0);
        check ("P4Composer_SecondPaintDoesNoLayout",
                composerTranscriptCounters().transcriptLayouts == 0
                    && composerTranscriptCounters().layoutEverythingCalls == 0);
    }

    //==============================================================================
    // Thirty deltas into the last of twenty items: one drain, one item re-measured
    //==============================================================================

    {
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        buildStaticItems (composer, 19);
        resetCounters();

        juce::String full;

        for (int i = 0; i < 30; ++i)
        {
            const auto chunk = juce::String (" chunk ") + juce::String (i);
            full += chunk;
            composer.handleBridgeEventForTest (deltaEvent (chunk));
        }

        check ("P4Composer_DeltasAddOneStreamingItem", composer.getMessageCountForTest() == 20);
        check ("P4Composer_DeltasWaitForTheTick",
                composerTranscriptCounters().transcriptLayouts == 0
                    && composerTranscriptCounters().layoutEverythingCalls == 0
                    && composerTranscriptCounters().deltaDrains == 0);
        check ("P4Composer_DeltasDoNoLayoutWorkPerDelta",
                composerTranscriptCounters().parseBlocksCalls == 0
                    && composerTranscriptCounters().itemMeasurements == 0);
        check ("P4Composer_DeltasAppendTheWholeStreamedText",
                composer.getMessageTextForTest (19) == full);

        composer.runTimerTickForTest();

        const auto& counters = composerTranscriptCounters();

        check ("P4Composer_OneDrainPerTick", counters.deltaDrains == 1);
        check ("P4Composer_OneLayoutPerDrain", counters.transcriptLayouts == 1
                                                   && counters.layoutEverythingCalls == 0);
        check ("P4Composer_DrainMeasuresOnlyTheStreamingItem",
                counters.itemMeasurements >= 1 && counters.itemMeasurements <= 2
                    && counters.lastMeasuredItemIndex == 19);
        check ("P4Composer_DrainParsesOnlyTheStreamingItem", counters.parseBlocksCalls == 1);
        check ("P4Composer_DrainLandsTheWholeStreamedText",
                composer.getMessageTextForTest (19) == full);

        const int measurementsAfterDrain = counters.itemMeasurements;
        composer.runTimerTickForTest();

        check ("P4Composer_IdleTickDoesNoWork",
                composerTranscriptCounters().deltaDrains == 1
                    && composerTranscriptCounters().transcriptLayouts == 1
                    && composerTranscriptCounters().itemMeasurements == measurementsAfterDrain);
    }

    //==============================================================================
    // The held delta shows one tick later; done, error and cancel drain at once
    //==============================================================================

    {
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        buildStaticItems (composer, 3);
        resetCounters();

        const juce::String held = " The last words that stop arriving.";
        composer.handleBridgeEventForTest (deltaEvent (held));

        check ("P4Composer_HeldDeltaIsNotLaidOutImmediately",
                composerTranscriptCounters().transcriptLayouts == 0
                    && composerTranscriptCounters().deltaDrains == 0);
        check ("P4Composer_HeldDeltaHoldsTheText",
                composer.getMessageTextForTest (3).endsWith (held));

        composer.runTimerTickForTest();

        check ("P4Composer_HeldDeltaShowsOnTheNextTick",
                composerTranscriptCounters().deltaDrains == 1
                    && composerTranscriptCounters().transcriptLayouts == 1);
        check ("P4Composer_HeldDeltaShowsTheFullText",
                composer.getMessageTextForTest (3).endsWith (held));
    }

    {
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        buildStaticItems (composer, 3);
        resetCounters();

        composer.handleBridgeEventForTest (deltaEvent ("draft words"));
        check ("P4Composer_DoneBeforeDrainIsPending",
                composerTranscriptCounters().transcriptLayouts == 0);

        AgentBridgeEvent done;
        done.kind = "chat";
        done.text = "The finished reply, whole.";
        composer.handleBridgeEventForTest (done);

        check ("P4Composer_DoneDrainsAtOnce",
                composerTranscriptCounters().transcriptLayouts == 1
                    && composerTranscriptCounters().deltaDrains == 0);
        check ("P4Composer_DoneReplacesTheStreamedText",
                composer.getMessageTextForTest (3) == "The finished reply, whole.");
    }

    {
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        buildStaticItems (composer, 3);
        resetCounters();

        composer.handleBridgeEventForTest (deltaEvent ("draft words"));

        AgentBridgeEvent error;
        error.kind = "error";
        error.text = "The bridge dropped.";
        composer.handleBridgeEventForTest (error);

        check ("P4Composer_ErrorDrainsAtOnce",
                composerTranscriptCounters().transcriptLayouts >= 1
                    && composerTranscriptCounters().deltaDrains == 0);
    }

    {
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        buildStaticItems (composer, 3);
        resetCounters();

        composer.handleBridgeEventForTest (deltaEvent ("draft words"));
        composer.cancelTurnForTest();

        check ("P4Composer_CancelDrainsAtOnce",
                composerTranscriptCounters().transcriptLayouts >= 1
                    && composerTranscriptCounters().deltaDrains == 0);
    }

    //==============================================================================
    // The cache changes nothing visible: streamed and one-go layouts match
    //==============================================================================

    {
        const juce::String streamedReply =
            "## Take B\n\n"
            "A **sparse** root-fifth line locks with the kick, and `Bars 9-16` should breathe "
            "before the turn. Leave the last beat empty so the next section lands cleanly.\n\n"
            "> Keep the low end still while the top moves.\n\n"
            "- Two ideas, both muted until you pick one.\n"
            "- Check the timing against the drum take.\n\n"
            "```\nHPF = 45 Hz\nRatio = 3:1\n```";

        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);

        const auto buildStatic = [&composer] {
            composer.appendUserMessageForTest ("Give me a bassline for bars 1 to 8.");
            composer.appendAgentMessageForTest ("Try a root-fifth pulse under the kick.");
            composer.appendUserMessageForTest ("Make it breathe after bar 8.");
            composer.appendAgentMessageForTest ("Mute the second idea until the turn.");
            composer.appendUserMessageForTest ("How is the timing now?");
        };

        buildStatic();

        for (int start = 0; start < streamedReply.length(); start += 11)
        {
            composer.handleBridgeEventForTest (
                deltaEvent (streamedReply.substring (start, start + 11)));
            composer.runTimerTickForTest();
        }

        AgentBridgeEvent done;
        done.kind = "chat";
        done.text = streamedReply;

        resetCounters();
        composer.handleBridgeEventForTest (done);

        check ("P4Composer_StreamedFinishParsesOnlyTheStreamingItem",
                composerTranscriptCounters().parseBlocksCalls == 1
                    && composerTranscriptCounters().itemMeasurements >= 1
                    && composerTranscriptCounters().itemMeasurements <= 2);

        const int streamedWidth = composer.getTranscriptWidthForTest();
        const int streamedCount = composer.getMessageCountForTest();
        const int streamedTotal = composer.getTranscriptHeightForTest();
        std::vector<int> streamedHeights;

        for (int i = 0; i < streamedCount; ++i)
            streamedHeights.push_back (composer.getItemHeightForTest (i, streamedWidth));

        composer.clearConversation();
        buildStatic();
        composer.appendAgentMessageForTest (streamedReply);

        const int oneGoWidth = composer.getTranscriptWidthForTest();
        const int oneGoCount = composer.getMessageCountForTest();
        const int oneGoTotal = composer.getTranscriptHeightForTest();
        std::vector<int> oneGoHeights;

        for (int i = 0; i < oneGoCount; ++i)
            oneGoHeights.push_back (composer.getItemHeightForTest (i, oneGoWidth));

        check ("P4Composer_StreamedAndOneGoSameItemCount",
                streamedCount == oneGoCount && streamedCount == 6);
        check ("P4Composer_StreamedAndOneGoSameWidth", streamedWidth == oneGoWidth);
        check ("P4Composer_StreamedAndOneGoSameItemHeights",
                streamedHeights == oneGoHeights);
        check ("P4Composer_StreamedAndOneGoSameTotalHeight",
                streamedTotal == oneGoTotal);
    }

    ComposerComponent::setTimestampOverrideForScreenshot ({});
}

} // namespace kantus::tests
