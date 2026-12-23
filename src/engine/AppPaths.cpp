#include "engine/AppPaths.h"

#include "engine/UserSettingsStore.h"

#include <cstdlib>

#if JUCE_WINDOWS
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#endif

namespace kantus {

namespace {

namespace te = tracktion;

juce::String readEnvVar(const char* name, bool& exists)
{
#if JUCE_WINDOWS
    const juce::String wideName(name);
    const DWORD needed = GetEnvironmentVariableW(wideName.toWideCharPointer(), nullptr, 0);
    if (needed == 0) {
        exists = (GetLastError() != ERROR_ENVVAR_NOT_FOUND);
        return {};
    }
    exists = true;
    juce::HeapBlock<wchar_t> buffer(static_cast<std::size_t>(needed) + 1);
    const DWORD written = GetEnvironmentVariableW(wideName.toWideCharPointer(), buffer.get(), needed);
    return juce::String(buffer.get(), static_cast<std::size_t>(written)).trim();
#else
    if (const char* value = std::getenv(name)) {
        exists = true;
        return juce::String::fromUTF8(value).trim();
    }
    exists = false;
    return {};
#endif
}

void writeEnvVar(const char* name, const juce::String& value, bool present)
{
#if JUCE_WINDOWS
    const juce::String wideName(name);
    if (present) {
        SetEnvironmentVariableW(wideName.toWideCharPointer(), value.toWideCharPointer());
        _wputenv_s(wideName.toWideCharPointer(), value.toWideCharPointer());
    } else {
        SetEnvironmentVariableW(wideName.toWideCharPointer(), nullptr);
        _wputenv_s(wideName.toWideCharPointer(), L"");
    }
#else
    if (present)
        setenv(name, value.toRawUTF8(), 1);
    else
        unsetenv(name);
#endif
}

class KantusPropertyStorage final : public te::PropertyStorage {
public:
    explicit KantusPropertyStorage(const juce::String& appNameToUse)
        : te::PropertyStorage(appNameToUse)
    {
    }

    juce::File getAppPrefsFolder() override
    {
        if (! AppPaths::isSandboxed())
            return te::PropertyStorage::getAppPrefsFolder();

        const auto currentAppName = getApplicationName();
        auto folder = currentAppName == "Kantus"
                          ? AppPaths::roamingDir()
                          : AppPaths::roamingDir().getChildFile("tracktion-" + currentAppName);
        if (! folder.isDirectory())
            folder.createDirectory();
        return folder;
    }
};

} // namespace

juce::File AppPaths::realRoamingDir()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus");
}

juce::File AppPaths::realLocalDir()
{
#if JUCE_WINDOWS
    return juce::File::getSpecialLocation(juce::File::windowsLocalAppData)
        .getChildFile("Kantus");
#else
    return realRoamingDir();
#endif
}

juce::File AppPaths::roamingDir()
{
    bool exists = false;
    const auto env = readEnvVar(kAppDataEnvVar, exists);
    if (exists && env.isNotEmpty())
        return juce::File(env);
    return realRoamingDir();
}

juce::File AppPaths::localDir()
{
    bool exists = false;
    const auto env = readEnvVar(kLocalAppDataEnvVar, exists);
    if (exists && env.isNotEmpty())
        return juce::File(env);

    // Setting KANTUS_APP_DATA alone still redirects local app-data into a sibling directory so
    // an external runner setting only KANTUS_APP_DATA never touches %LOCALAPPDATA%/Kantus.
    bool roamingExists = false;
    const auto roamingEnv = readEnvVar(kAppDataEnvVar, roamingExists);
    if (roamingExists && roamingEnv.isNotEmpty())
        return juce::File(roamingEnv).getSiblingFile("local");

    return realLocalDir();
}

juce::File AppPaths::documentsDir()
{
    return isSandboxed() ? localDir().getChildFile("Documents")
                         : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Kantus");
}

bool AppPaths::isSandboxed()
{
    bool appExists = false;
    const auto appEnv = readEnvVar(kAppDataEnvVar, appExists);
    if (appExists && appEnv.isNotEmpty())
        return true;

    bool localExists = false;
    const auto localEnv = readEnvVar(kLocalAppDataEnvVar, localExists);
    return localExists && localEnv.isNotEmpty();
}

std::unique_ptr<te::PropertyStorage> AppPaths::createPropertyStorage(const juce::String& appName)
{
    return std::make_unique<KantusPropertyStorage>(appName);
}

AppPaths::ScopedTestSandbox::ScopedTestSandbox()
{
    previousAppData = readEnvVar(kAppDataEnvVar, hadPreviousAppData);
    previousLocalAppData = readEnvVar(kLocalAppDataEnvVar, hadPreviousLocalAppData);

    const auto tempBase = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusTestSandbox");
    tempBase.createDirectory();
    sandboxRoot = tempBase.getChildFile(
        "pid-" + juce::String(juce::Time::currentTimeMillis()) + "-" + juce::Uuid().toString());
    roamingRoot = sandboxRoot.getChildFile("roaming");
    localRoot = sandboxRoot.getChildFile("local");
    roamingRoot.createDirectory();
    localRoot.createDirectory();

    writeEnvVar(kAppDataEnvVar, roamingRoot.getFullPathName(), true);
    writeEnvVar(kLocalAppDataEnvVar, localRoot.getFullPathName(), true);

    const auto sourceRoaming = realRoamingDir();

    for (const auto* fileName : { "vst3-cache.xml", "vst3-capabilities.json" }) {
        const auto sourceFile = sourceRoaming.getChildFile(fileName);
        if (sourceFile.existsAsFile())
            sourceFile.copyFileTo(roamingRoot.getChildFile(fileName));
    }

    const auto sourceSettings = sourceRoaming.getChildFile("kantus-settings.xml");
    const auto sandboxSettings = roamingRoot.getChildFile("kantus-settings.xml");
    const auto sandboxKomitesLog = roamingRoot.getChildFile("komites-test.log").getFullPathName();

    if (sourceSettings.existsAsFile()) {
        if (auto komitesChild = UserSettingsStore::readChildCopy(sourceSettings, "KomitesLive")) {
            komitesChild->setAttribute("startAtLaunch", 0);
            komitesChild->setAttribute("logFile", sandboxKomitesLog);
            UserSettingsStore::updateChild(sandboxSettings, "KomitesLive",
                                           [&](juce::XmlElement& target) {
                                               target = *komitesChild;
                                           });
        }
    }

    if (! sandboxSettings.existsAsFile()) {
        UserSettingsStore::updateChild(sandboxSettings, "KomitesLive",
                                       [&](juce::XmlElement& target) {
                                           target.setAttribute("startAtLaunch", 0);
                                           target.setAttribute("logFile", sandboxKomitesLog);
                                       });
    }
}

AppPaths::ScopedTestSandbox::~ScopedTestSandbox()
{
    writeEnvVar(kAppDataEnvVar, previousAppData, hadPreviousAppData);
    writeEnvVar(kLocalAppDataEnvVar, previousLocalAppData, hadPreviousLocalAppData);

    if (sandboxRoot != juce::File{} && sandboxRoot.exists())
        sandboxRoot.deleteRecursively();
}

} // namespace kantus
