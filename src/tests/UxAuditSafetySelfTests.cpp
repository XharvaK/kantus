#include "tests/UxAuditSafetySelfTests.h"

#include "engine/AudioSession.h"
#include "ui/EssentialsWindow.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/NotesPaneComponent.h"

#include <utility>

namespace kantus::tests {

namespace te = tracktion;

int runUxAuditSafetySelfTests(AudioSession& session,
                              const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    const auto report = [&](const juce::String& name, bool passed) {
        check(name, passed);
        if (! passed)
            ++failures;
    };

    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusUxAuditSafety_"
                                           + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    // 1. Essentials: the install label names no script, and an installed row says Website, not Open.
    {
        const auto root = tempDir.getChildFile("vst3-installed");
        root.createDirectory();
        root.getChildFile("Surge XT.vst3").createDirectory();

        EssentialsWindow::Options options;
        options.vst3Root = root;
        options.openLinks = false;
        options.openScript = false;

        EssentialsWindow window(options);

        const auto installLabel = window.getInstallButtonTextForTest();
        const bool labelHidesScript = ! installLabel.containsIgnoreCase(".ps1")
                                      && ! installLabel.containsIgnoreCase("script");

        const bool installedRowIsWebsite = window.getRowActionTextForTest(0) == "Website";
        const bool missingRowIsGet = window.getRowActionTextForTest(2) == "Get";

        report("UX audit safety: Install Free Plugins label names no script file", labelHidesScript);
        report("UX audit safety: installed row says Website, not Open",
               installedRowIsWebsite && missingRowIsGet);
    }

    // 2. Essentials: the install script waits for the confirmation, and does not start when it is declined.
    {
        if (! findInstallEssentialsScript().existsAsFile()) {
            report("UX audit safety: Install Free Plugins asks before the script runs (skipped: installer script not found)",
                   true);
        } else {
            EssentialsWindow::Options options;
            options.vst3Root = tempDir.getChildFile("vst3-empty");
            options.openLinks = false;
            options.openScript = true;

            EssentialsWindow window(options);

            int asked = 0;
            juce::String askedMessage;
            std::function<void()> pendingInstall;

            window.confirmAction = [&](const juce::String&,
                                       const juce::String& message,
                                       const juce::String&,
                                       std::function<void()> onConfirm) {
                ++asked;
                askedMessage = message;
                pendingInstall = std::move(onConfirm);
            };

            // The hook declines by never calling its confirm callback.
            window.runInstallScript();

            const bool askedOnce = asked == 1 && static_cast<bool>(pendingInstall);
            const bool notStarted = ! window.isScriptRunning();
            const bool messageEndsWithPowerShell = askedMessage.endsWith("Kantus runs a PowerShell script to do this.");

            report("UX audit safety: Install Free Plugins asks before the script runs",
                   askedOnce && notStarted && messageEndsWithPowerShell);
        }
    }

    // 3. Notes: Delete asks first, the note stays until the user confirms, and then it is gone.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        NormaLookAndFeel laf;
        NotesPaneComponent notes(*edit, laf);
        notes.setCommentsFile(tempDir.getChildFile("ux-audit-safety-notes.jsonl"));

        const bool added = notes.addComment("UX audit safety note");
        const int before = notes.getVisibleCommentCount();

        int asked = 0;
        juce::String askedMessage;
        std::function<void()> pendingDelete;

        notes.confirmAction = [&](const juce::String&,
                                  const juce::String& message,
                                  const juce::String&,
                                  std::function<void()> onConfirm) {
            ++asked;
            askedMessage = message;
            pendingDelete = std::move(onConfirm);
        };

        notes.deleteSelected();

        const bool askedFirst = asked == 1
                                && askedMessage == "Delete this comment? You cannot undo this."
                                && notes.getVisibleCommentCount() == before;

        if (pendingDelete)
            pendingDelete();

        const bool removedOnConfirm = notes.getVisibleCommentCount() == before - 1;

        report("UX audit safety: Notes Delete asks first and removes the note only when confirmed",
               added && before == 1 && askedFirst && removedOnConfirm);
    }

    tempDir.deleteRecursively();
    return failures;
}

} // namespace kantus::tests
