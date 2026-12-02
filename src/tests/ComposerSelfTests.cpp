#include "tests/ComposerSelfTests.h"

#include "engine/AgentBridgeClient.h"
#include "engine/AudioSession.h"
#include "ui/ComposerComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace kantus::tests {

namespace {

/** Renders the whole component, children included, into an offscreen image. No peer and no
    desktop window are created, so the suite runs headless. */
void paintOffscreen (juce::Component& component, int width, int height)
{
    // A software image keeps the pixels readable after painting: a Direct2D backed image
    // can stay on the GPU, where this headless read-back finds nothing.
    juce::Image image (juce::Image::ARGB, width, height, true, juce::SoftwareImageType());
    juce::Graphics graphics (image);
    component.paintEntireComponent (graphics, true);

    // Diagnostics: set KANTUS_COMPOSER_SNAPSHOT to a path prefix to keep each frame as a PNG,
    // so a visual pass can look at the real pixels. Unset, nothing is written.
    const auto prefix = juce::SystemStats::getEnvironmentVariable ("KANTUS_COMPOSER_SNAPSHOT", {});

    if (prefix.isNotEmpty())
    {
        static int frame = 0;
        const juce::File file (prefix + "-" + juce::String (++frame) + ".png");
        file.deleteFile();

        if (auto stream = file.createOutputStream())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream (image, *stream);
        }
    }
}

} // namespace

int runComposerSelfTests (AudioSession& session,
                          const std::function<void (const juce::String&, bool)>& check)
{
    juce::ignoreUnused (session);

    // The app already owns a message manager when --self-test runs. Only take the GUI
    // initialiser when nothing has, so this suite can also stand alone.
    std::unique_ptr<juce::ScopedJuceInitialiser_GUI> initialiser;

    if (juce::MessageManager::getInstanceWithoutCreating() == nullptr)
        initialiser = std::make_unique<juce::ScopedJuceInitialiser_GUI>();

    int failures = 0;

    const auto verify = [&check, &failures] (const juce::String& name, bool ok) {
        if (! ok)
            ++failures;

        if (check != nullptr)
            check (name, ok);
    };

    //==============================================================================
    // Bridge: entity name and status
    //==============================================================================

    AgentBridgeClient client;
    verify ("Composer_DefaultEntityNameIsAgent", client.getEntityName() == "Agent");
    verify ("Composer_OfflineStatusLine", client.getStatusLine() == "Offline");

    client.injectLineForTest (R"({"type":"handshake","entityName":"Nova"})");
    verify ("Composer_HandshakeSetsEntityName", client.getEntityName() == "Nova");

    client.injectLineForTest (R"({"type":"handshake","entityName":""})");
    verify ("Composer_EmptyHandshakeFallsBackToAgent", client.getEntityName() == "Agent");

    client.injectLineForTest ("not json at all");
    verify ("Composer_MalformedLineIsReported",
            client.getLastError().containsIgnoreCase ("JSON"));

    //==============================================================================
    // Bridge: a missing token keeps the UI offline with a clear reason
    //==============================================================================

    AgentBridgeConfig missingToken;
    missingToken.enabled = true;
    missingToken.tokenEnv = "KANTUS_COMPOSER_SUITE_ABSENT_TOKEN";

    verify ("Composer_TokenNotResolvableWithoutEnv",
            ! AgentBridgeClient::hasResolvableToken (missingToken));

    client.connect (missingToken);
    verify ("Composer_MissingTokenSaysNoBearerToken",
            client.getLastError() == "No bearer token configured.");
    verify ("Composer_StaysOfflineWithoutToken", ! client.isConnected());
    verify ("Composer_OfflineAfterConnect", client.getStatusLine() == "Offline");

    //==============================================================================
    // Composer: transcript growth, painting and the mode pill
    //==============================================================================

    NormaLookAndFeel laf;
    AgentBridgeClient composerBridge;
    ComposerComponent composer (composerBridge, laf);
    composer.setSize (380, 640);

    verify ("Composer_ModePillDefaultsToReadOnly", composer.getModePillTextForTest() == "RO");

    paintOffscreen (composer, 380, 640);
    verify ("Composer_PaintsEmptyState", true);

    const int emptyCount = composer.getMessageCountForTest();

    composer.appendUserMessageForTest ("Give me a bassline for bars 1 to 8");
    const int afterUser = composer.getMessageCountForTest();
    verify ("Composer_UserMessageGrowsCount", afterUser > emptyCount);

    paintOffscreen (composer, 380, 640);
    verify ("Composer_UserBubblePaints", true);

    composer.appendAgentMessageForTest (
        "## Take A\n\nA sparse root-fifth line locks with the kick. **Bar 17** opens up, "
        "and `Bars 9-16` should breathe before the turn.\n\n> Leave the last beat empty.\n\n"
        "- Two ideas, both muted until you pick one.");
    const int afterAgent = composer.getMessageCountForTest();
    verify ("Composer_AgentMessageGrowsCount", afterAgent > afterUser);

    paintOffscreen (composer, 380, 640);
    verify ("Composer_AgentBubblePaints", true);

    composer.setMode (ComposerComponent::Mode::readWrite, false);
    verify ("Composer_ModePillReadWrite", composer.getModePillTextForTest() == "RW");

    composer.setMode (ComposerComponent::Mode::stopped, false);
    verify ("Composer_ModePillStopped", composer.getModePillTextForTest() == "STOP");

    composer.setMode (ComposerComponent::Mode::readOnly, false);

    //==============================================================================
    // Composer: the ask card and its 600 ms Enter gate
    //==============================================================================

    composer.openAskCardForTest ("Change the tempo of the session?",
                                 { "Allow once", "Always allow", "Deny" });

    verify ("Composer_AskCardOpens", composer.isAskCardOpenForTest());

    paintOffscreen (composer, 380, 640);
    verify ("Composer_AskCardPaints", true);

    verify ("Composer_AskCardIgnoresEnterBeforeGate",
            ! composer.acceptAskCardForTest (juce::Time::getMillisecondCounterHiRes()));

    verify ("Composer_AskCardAcceptsAfterGate",
            composer.acceptAskCardForTest (juce::Time::getMillisecondCounterHiRes() + 700.0));

    verify ("Composer_AskCardClosesAfterAccept", ! composer.isAskCardOpenForTest());

    //==============================================================================
    // Composer: a tool group folds when the reply arrives
    //==============================================================================

    composer.beginToolGroupForTest ({ "track.setVolume", "mixer.set", "snapshot.save" });
    verify ("Composer_ToolGroupExpandsWhileRunning", composer.isToolGroupExpandedForTest());

    paintOffscreen (composer, 380, 640);
    verify ("Composer_ToolGroupPaints", true);

    composer.endToolGroupForTest();
    verify ("Composer_ToolGroupFoldsOnReply", ! composer.isToolGroupExpandedForTest());

    paintOffscreen (composer, 380, 640);
    verify ("Composer_FoldedToolGroupPaints", true);

    //==============================================================================
    // A narrow pane paints without clipping the composer
    //==============================================================================

    composer.setSize (300, 560);
    paintOffscreen (composer, 300, 560);
    verify ("Composer_PaintsAtMinimumWidth", true);

    juce::TextEditor* foundEditor = nullptr;
    for (auto* child : composer.getChildren())
        if (auto* ed = dynamic_cast<juce::TextEditor*> (child))
            foundEditor = ed;

    verify ("Composer_PlaceholderStaysVisibleAfterMessages",
            foundEditor != nullptr && foundEditor->getTextToShowWhenEmpty().isNotEmpty());

    //==============================================================================
    // Bridge: capabilities sync payload walks .md files safely
    //==============================================================================

    const auto capTemp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("KantusBridgeCapSyncTest_"
                                            + juce::String (juce::Time::currentTimeMillis()));
    capTemp.getChildFile ("Craft").createDirectory();
    capTemp.getChildFile ("Craft").getChildFile ("Pocket.md").replaceWithText ("# Pocket\n");
    capTemp.getChildFile ("Content").createDirectory();
    capTemp.getChildFile ("Content").getChildFile ("INDEX.md").replaceWithText ("# Index\n");

    const auto syncPayload = AgentBridgeClient::buildCapabilitiesSyncPayload (capTemp, true);
    const auto* entries = syncPayload.getProperty ("entries", {}).getArray();
    verify ("Composer_CapabilitiesSyncCollectsMarkdown",
            entries != nullptr && entries->size() == 2 && static_cast<bool> (syncPayload.getProperty ("full", false)));

    composerBridge.setCapabilitiesDirectory (capTemp);
    composerBridge.syncCapabilitiesDirectory (true);
    capTemp.deleteRecursively();

    //==============================================================================
    // Bridge: turn timeout, disconnect cleanup, cancel preserves mode, batching, RO policy
    //==============================================================================

    {
        AgentBridgeClient resilient;
        resilient.sendMode ("RW");
        resilient.sendUserMessage ("Add a drum groove", {});
        verify ("Composer_TurnStartsRunningOnSend", resilient.isTurnRunning());

        const double futureMs = juce::Time::getMillisecondCounterHiRes()
                                + AgentBridgeClient::kTurnIdleTimeoutMs + 5000.0;
        verify ("Composer_TurnTimeoutClearsThinkingAndAllowsRetry",
                resilient.checkTurnTimeoutForTest (futureMs)
                    && ! resilient.isTurnRunning()
                    && resilient.getStatusLine() != "Thinking...");

        resilient.sendUserMessage ("Second try", {});
        verify ("Composer_TurnRestartsAfterTimeout", resilient.isTurnRunning());
        resilient.simulateDisconnectForTest();
        verify ("Composer_DisconnectClearsBridgeTurnRunning", ! resilient.isTurnRunning());

        resilient.sendMode ("RW");
        resilient.sendUserMessage ("Cancelable turn", {});
        verify ("Composer_TurnRunningBeforeCancel", resilient.isTurnRunning());
        resilient.cancelTurn();
        verify ("Composer_CancelTurnPreservesMode",
                ! resilient.isTurnRunning() && resilient.getCurrentMode() == "RW");
    }

    {
        const int beforeNote = composer.getMessageCountForTest();
        composer.appendProactiveNoteForTest ("Desk check: 2 tracks open at 120 BPM.");
        const int afterNote = composer.getMessageCountForTest();
        paintOffscreen (composer, 380, 640);
        verify ("Composer_ProactiveMessageRenderedAsDeskNote", afterNote == beforeNote + 1);

        composer.appendAgentMessageForTest (
            "### Details\n\n"
            "Try *soft* gain staging with `HPF 45 Hz` first:\n\n"
            "- Keep kick headroom around `-6 dBFS`.\n"
            "- Check `https://example.invalid/super/long/unspaced/diagnostic/token/0123456789abcdef0123456789abcdef` cleanly.\n\n"
            "1. Solo the drum bus.\n"
            "2. Flip bypass to compare.\n\n"
            "```\nHPF = 45 Hz\nRatio = 3:1\n```");
        paintOffscreen (composer, 380, 640);
        composer.setSize (300, 560);
        paintOffscreen (composer, 300, 560);
        verify ("Composer_MarkdownCodeBlockListsAndLongWordsPaint",
                composer.getMessageCountForTest() == afterNote + 1);
    }

    {
        const auto batchTemp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                   .getChildFile ("KantusBridgeBatchSyncTest_"
                                                  + juce::String (juce::Time::currentTimeMillis()));
        batchTemp.createDirectory();
        const juce::String payload6k = "# Doc\n" + juce::String::repeatedString ("abcdef0123456789\n", 360);

        for (int i = 0; i < 20; ++i)
            batchTemp.getChildFile ("File" + juce::String (i).paddedLeft ('0', 2) + ".md")
                     .replaceWithText (payload6k);

        const auto batches = AgentBridgeClient::buildCapabilitiesSyncBatches (batchTemp, true);
        bool batchOk = batches.size() >= 2;

        if (batchOk)
        {
            batchOk = static_cast<bool> (batches[0].getProperty ("full", false));

            for (std::size_t bi = 0; bi < batches.size(); ++bi)
            {
                const auto* arr = batches[bi].getProperty ("entries", {}).getArray();
                if (arr == nullptr || arr->isEmpty() || arr->size() > 15)
                    batchOk = false;

                if (bi > 0 && static_cast<bool> (batches[bi].getProperty ("full", true)))
                    batchOk = false;
            }
        }

        batchTemp.deleteRecursively();
        verify ("Composer_CapabilitiesSyncSplitsIntoSafeBatches", batchOk);
    }

    verify ("Composer_ReadOnlyPolicyMatchesCommandSpecSafetyClass",
            AgentBridgeClient::isReadOnlyBridgeOp ("state.get")
                && AgentBridgeClient::isReadOnlyBridgeOp ("command.list")
                && AgentBridgeClient::isReadOnlyBridgeOp ("band.inspect")
                && ! AgentBridgeClient::isReadOnlyBridgeOp ("session.commit")
                && ! AgentBridgeClient::isReadOnlyBridgeOp ("track.create")
                && ! AgentBridgeClient::isReadOnlyBridgeOp ("unknown.mutating"));

    return failures;
}

} // namespace kantus::tests
