#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>

namespace kantus {

/** Single source of truth for per-user roaming/local Kantus directories and Tracktion PropertyStorage.

    In normal interactive runs both directories resolve to %APPDATA%/Kantus and %LOCALAPPDATA%/Kantus.
    When KANTUS_APP_DATA or KANTUS_LOCAL_APP_DATA are set (for example by ScopedTestSandbox inside
    --self-test or --screenshot), every Kantus store and Tracktion Settings.xml writes inside the
    sandbox instead of the user's own folders. */
class AppPaths final {
public:
    AppPaths() = delete;

    static constexpr const char* kAppDataEnvVar = "KANTUS_APP_DATA";
    static constexpr const char* kLocalAppDataEnvVar = "KANTUS_LOCAL_APP_DATA";

    static juce::File realRoamingDir();
    static juce::File realLocalDir();

    static juce::File roamingDir();
    static juce::File localDir();
    /** Documents/Kantus, where the user's own sounds and unsaved recordings are; in a sandbox, inside it. */
    static juce::File documentsDir();

    static bool isSandboxed();

    static std::unique_ptr<tracktion::PropertyStorage> createPropertyStorage(
        const juce::String& appName = "Kantus");

    /** Creates an isolated temporary roaming/local app-data tree, sets KANTUS_APP_DATA and
        KANTUS_LOCAL_APP_DATA for this process and all children, seeds safe read-only/test-safe
        copies of vst3-cache.xml, vst3-capabilities.json, and KomitesLive settings, and restores the
        environment on destruction. */
    class ScopedTestSandbox final {
    public:
        ScopedTestSandbox();
        ~ScopedTestSandbox();

        ScopedTestSandbox(const ScopedTestSandbox&) = delete;
        ScopedTestSandbox& operator=(const ScopedTestSandbox&) = delete;

        const juce::File& root() const noexcept { return sandboxRoot; }
        const juce::File& roaming() const noexcept { return roamingRoot; }
        const juce::File& local() const noexcept { return localRoot; }

    private:
        juce::File sandboxRoot;
        juce::File roamingRoot;
        juce::File localRoot;
        juce::String previousAppData;
        juce::String previousLocalAppData;
        bool hadPreviousAppData = false;
        bool hadPreviousLocalAppData = false;
    };
};

} // namespace kantus
