#include "engine/OnnxRuntimeBridge.h"
#include "engine/AppPaths.h"
#include "engine/PatchLibrary.h"

#if KANTUS_HAS_ONNX
 #include <onnxruntime_c_api.h>
#endif

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX 1
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN 1
 #endif
 #include <windows.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numeric>

namespace kantus {

#if KANTUS_HAS_ONNX

namespace {

struct OrtDmlApiTable
{
    OrtStatus*(ORT_API_CALL* SessionOptionsAppendExecutionProvider_DML)(OrtSessionOptions* options, int deviceId);
};

using GetApiBaseFn = const OrtApiBase*(ORT_API_CALL*)();
using AppendDmlLegacyFn = OrtStatus*(ORT_API_CALL*)(OrtSessionOptions* options, int deviceId);

void releaseStatus(const OrtApi* api, OrtStatus* st) noexcept
{
    if (api != nullptr && st != nullptr)
        api->ReleaseStatus(st);
}

juce::String consumeStatus(const OrtApi* api, OrtStatus* st)
{
    if (st == nullptr)
        return {};
    juce::String msg = "ONNX Runtime error";
    if (api != nullptr) {
        if (const char* text = api->GetErrorMessage(st))
            msg = juce::String::fromUTF8(text);
        api->ReleaseStatus(st);
    }
    return msg;
}

juce::File findOnnxRuntimeDll()
{
    const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    const juce::File nextToExe = exeDir.getChildFile("onnxruntime.dll");
    if (nextToExe.existsAsFile())
        return nextToExe;

    const juce::File cwdLib = juce::File::getCurrentWorkingDirectory()
                                  .getChildFile("third_party/onnxruntime/lib/onnxruntime.dll");
    if (cwdLib.existsAsFile())
        return cwdLib;

    auto dir = exeDir;
    for (int i = 0; i < 6 && dir.exists() && ! dir.isRoot(); ++i) {
        const auto candidate = dir.getChildFile("third_party/onnxruntime/lib/onnxruntime.dll");
        if (candidate.existsAsFile())
            return candidate;
        dir = dir.getParentDirectory();
    }

    return {};
}

std::vector<OnnxRuntimeBridge::TensorSpec> inspectSpecs(const OrtApi* api,
                                                        OrtSession* session,
                                                        OrtAllocator* allocator,
                                                        bool inputs)
{
    std::vector<OnnxRuntimeBridge::TensorSpec> out;
    if (api == nullptr || session == nullptr || allocator == nullptr)
        return out;

    size_t count = 0;
    OrtStatus* st = inputs ? api->SessionGetInputCount(session, &count)
                           : api->SessionGetOutputCount(session, &count);
    if (st != nullptr) {
        releaseStatus(api, st);
        return out;
    }

    out.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        OnnxRuntimeBridge::TensorSpec spec;

        char* namePtr = nullptr;
        st = inputs ? api->SessionGetInputName(session, i, allocator, &namePtr)
                    : api->SessionGetOutputName(session, i, allocator, &namePtr);
        if (st == nullptr && namePtr != nullptr) {
            spec.name = juce::String::fromUTF8(namePtr);
            releaseStatus(api, api->AllocatorFree(allocator, namePtr));
        } else {
            releaseStatus(api, st);
            spec.name = (inputs ? "input_" : "output_") + juce::String(static_cast<int>(i));
        }

        OrtTypeInfo* typeInfo = nullptr;
        st = inputs ? api->SessionGetInputTypeInfo(session, i, &typeInfo)
                    : api->SessionGetOutputTypeInfo(session, i, &typeInfo);
        if (st == nullptr && typeInfo != nullptr) {
            const OrtTensorTypeAndShapeInfo* tensorInfo = nullptr;
            if (auto st2 = api->CastTypeInfoToTensorInfo(typeInfo, &tensorInfo); st2 == nullptr && tensorInfo != nullptr) {
                ONNXTensorElementDataType elemType = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT;
                releaseStatus(api, api->GetTensorElementType(tensorInfo, &elemType));
                spec.elemType = static_cast<int>(elemType);

                size_t dimsCount = 0;
                if (auto st3 = api->GetDimensionsCount(tensorInfo, &dimsCount); st3 == nullptr && dimsCount > 0) {
                    spec.shape.resize(dimsCount, -1);
                    releaseStatus(api, api->GetDimensions(tensorInfo, spec.shape.data(), dimsCount));
                } else {
                    releaseStatus(api, st3);
                }
            }
            api->ReleaseTypeInfo(typeInfo);
        } else {
            releaseStatus(api, st);
        }

        out.push_back(std::move(spec));
    }

    return out;
}

} // namespace

struct OnnxRuntimeBridge::ModelSession::Impl
{
    const OrtApi* api = nullptr;
    OrtSession* session = nullptr;
    OrtMemoryInfo* memInfo = nullptr;

    ~Impl()
    {
        if (api != nullptr && session != nullptr)
            api->ReleaseSession(session);
    }
};

struct OnnxRuntimeBridge::Impl
{
#if JUCE_WINDOWS
    HMODULE dll = nullptr;
    AppendDmlLegacyFn appendDmlLegacy = nullptr;
#endif
    const OrtApi* api = nullptr;
    const OrtDmlApiTable* dmlApi = nullptr;
    OrtEnv* env = nullptr;
    OrtAllocator* allocator = nullptr;
    OrtMemoryInfo* cpuMemoryInfo = nullptr;
    juce::File dllFile;
    bool initialized = false;
    bool directMlSupported = false;
    juce::String initError;

    void ensureLoaded()
    {
        if (initialized)
            return;
        initialized = true;

#if JUCE_WINDOWS
        dllFile = findOnnxRuntimeDll();
        if (dllFile.existsAsFile())
            dll = LoadLibraryW(dllFile.getFullPathName().toWideCharPointer());
        if (dll == nullptr)
            dll = LoadLibraryW(L"onnxruntime.dll");

        if (dll == nullptr) {
            initError = "onnxruntime.dll not found";
            return;
        }

        const auto getApiBase = reinterpret_cast<GetApiBaseFn>(GetProcAddress(dll, "OrtGetApiBase"));
        if (getApiBase == nullptr) {
            initError = "OrtGetApiBase export missing";
            return;
        }

        const OrtApiBase* base = getApiBase();
        if (base == nullptr) {
            initError = "OrtGetApiBase returned null";
            return;
        }

        for (uint32_t ver = ORT_API_VERSION; ver >= 17 && api == nullptr; --ver)
            api = base->GetApi(ver);

        if (api == nullptr) {
            initError = "Compatible ORT C API version unavailable";
            return;
        }

        if (OrtStatus* st = api->CreateEnv(ORT_LOGGING_LEVEL_ERROR, "KantusAudioToMidi", &env); st != nullptr) {
            initError = consumeStatus(api, st);
            return;
        }

        releaseStatus(api, api->GetAllocatorWithDefaultOptions(&allocator));
        releaseStatus(api, api->CreateCpuMemoryInfo(OrtArenaAllocator, OrtMemTypeDefault, &cpuMemoryInfo));

        const void* rawDmlApi = nullptr;
        if (OrtStatus* st = api->GetExecutionProviderApi("DML", ORT_API_VERSION, &rawDmlApi);
            st == nullptr && rawDmlApi != nullptr) {
            dmlApi = reinterpret_cast<const OrtDmlApiTable*>(rawDmlApi);
            directMlSupported = (dmlApi->SessionOptionsAppendExecutionProvider_DML != nullptr);
        } else {
            releaseStatus(api, st);
        }

        appendDmlLegacy = reinterpret_cast<AppendDmlLegacyFn>(
            GetProcAddress(dll, "OrtSessionOptionsAppendExecutionProvider_DML"));
        if (appendDmlLegacy != nullptr)
            directMlSupported = true;
#else
        initError = "Dynamic ORT bridge is Windows-only in this build";
#endif
    }

    ~Impl()
    {
        if (api != nullptr) {
            if (cpuMemoryInfo != nullptr)
                api->ReleaseMemoryInfo(cpuMemoryInfo);
            if (env != nullptr)
                api->ReleaseEnv(env);
        }
#if JUCE_WINDOWS
        if (dll != nullptr)
            FreeLibrary(dll);
#endif
    }
};

#else // !KANTUS_HAS_ONNX

struct OnnxRuntimeBridge::ModelSession::Impl {};
struct OnnxRuntimeBridge::Impl {};

#endif // KANTUS_HAS_ONNX

//==============================================================================
OnnxRuntimeBridge::ModelSession::ModelSession(std::unique_ptr<Impl> implIn,
                                              juce::File fileIn,
                                              bool dmlIn,
                                              std::vector<TensorSpec> inSpecs,
                                              std::vector<TensorSpec> outSpecs)
    : impl(std::move(implIn)),
      file(std::move(fileIn)),
      directMlActive(dmlIn),
      inputSpecs(std::move(inSpecs)),
      outputSpecs(std::move(outSpecs))
{
}

OnnxRuntimeBridge::ModelSession::~ModelSession() = default;

bool OnnxRuntimeBridge::ModelSession::isValid() const noexcept
{
#if KANTUS_HAS_ONNX
    return impl != nullptr && impl->api != nullptr && impl->session != nullptr && impl->memInfo != nullptr;
#else
    return false;
#endif
}

bool OnnxRuntimeBridge::ModelSession::run(const std::vector<FloatInput>& feeds,
                                          std::vector<FloatOutput>& results,
                                          juce::String* error)
{
    auto fail = [error](const juce::String& msg) {
        if (error != nullptr)
            *error = msg;
        return false;
    };

#if ! KANTUS_HAS_ONNX
    juce::ignoreUnused(feeds, results);
    return fail("Compiled with KANTUS_HAS_ONNX=0");
#else
    if (! isValid())
        return fail("ONNX session is not valid");

    const std::lock_guard<std::mutex> lock(runMutex);
    const OrtApi* api = impl->api;

    std::vector<std::string> inputNameStorage;
    std::vector<const char*> inputNames;
    std::vector<OrtValue*> inputTensors;
    inputNameStorage.reserve(feeds.size());
    inputNames.reserve(feeds.size());
    inputTensors.reserve(feeds.size());

    auto cleanupInputs = [&]() {
        for (OrtValue* val : inputTensors)
            if (val != nullptr)
                api->ReleaseValue(val);
        inputTensors.clear();
    };

    for (const auto& feed : feeds) {
        inputNameStorage.push_back(feed.name.toStdString());
        inputNames.push_back(inputNameStorage.back().c_str());

        std::size_t expectedCount = 1;
        for (const auto d : feed.shape)
            expectedCount *= static_cast<std::size_t>(std::max<std::int64_t>(0, d));

        if (feed.count < expectedCount || (expectedCount > 0 && feed.data == nullptr)) {
            cleanupInputs();
            return fail("Input buffer size mismatch for tensor " + feed.name);
        }

        OrtValue* tensor = nullptr;
        OrtStatus* st = api->CreateTensorWithDataAsOrtValue(
            impl->memInfo,
            const_cast<float*>(feed.data),
            feed.count * sizeof(float),
            feed.shape.empty() ? nullptr : feed.shape.data(),
            feed.shape.size(),
            ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,
            &tensor);
        if (st != nullptr || tensor == nullptr) {
            cleanupInputs();
            return fail(consumeStatus(api, st));
        }
        inputTensors.push_back(tensor);
    }

    std::vector<std::string> outputNameStorage;
    std::vector<const char*> outputNames;
    outputNameStorage.reserve(outputSpecs.size());
    outputNames.reserve(outputSpecs.size());
    for (const auto& outSpec : outputSpecs) {
        outputNameStorage.push_back(outSpec.name.toStdString());
        outputNames.push_back(outputNameStorage.back().c_str());
    }

    std::vector<OrtValue*> outputTensors(outputNames.size(), nullptr);
    auto cleanupOutputs = [&]() {
        for (OrtValue* val : outputTensors)
            if (val != nullptr)
                api->ReleaseValue(val);
        outputTensors.clear();
    };

    OrtStatus* runSt = api->Run(impl->session,
                                nullptr,
                                inputNames.empty() ? nullptr : inputNames.data(),
                                inputTensors.empty() ? nullptr : inputTensors.data(),
                                inputTensors.size(),
                                outputNames.empty() ? nullptr : outputNames.data(),
                                outputNames.size(),
                                outputTensors.empty() ? nullptr : outputTensors.data());
    cleanupInputs();

    if (runSt != nullptr) {
        cleanupOutputs();
        return fail(consumeStatus(api, runSt));
    }

    results.clear();
    results.resize(outputTensors.size());

    for (std::size_t i = 0; i < outputTensors.size(); ++i) {
        OrtValue* val = outputTensors[i];
        results[i].name = outputSpecs[i].name;
        if (val == nullptr)
            continue;

        OrtTensorTypeAndShapeInfo* info = nullptr;
        if (auto st = api->GetTensorTypeAndShape(val, &info); st == nullptr && info != nullptr) {
            ONNXTensorElementDataType elemType = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT;
            releaseStatus(api, api->GetTensorElementType(info, &elemType));

            size_t dimsCount = 0;
            releaseStatus(api, api->GetDimensionsCount(info, &dimsCount));
            if (dimsCount > 0) {
                results[i].shape.resize(dimsCount, 0);
                releaseStatus(api, api->GetDimensions(info, results[i].shape.data(), dimsCount));
            }

            size_t totalElems = 0;
            releaseStatus(api, api->GetTensorShapeElementCount(info, &totalElems));
            api->ReleaseTensorTypeAndShapeInfo(info);

            void* rawPtr = nullptr;
            if (auto stPtr = api->GetTensorMutableData(val, &rawPtr);
                stPtr == nullptr && rawPtr != nullptr && totalElems > 0) {
                results[i].data.resize(totalElems, 0.0f);
                if (elemType == ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
                    std::memcpy(results[i].data.data(), rawPtr, totalElems * sizeof(float));
                } else if (elemType == ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE) {
                    const auto* src = static_cast<const double*>(rawPtr);
                    for (size_t k = 0; k < totalElems; ++k)
                        results[i].data[k] = static_cast<float>(src[k]);
                } else if (elemType == ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64) {
                    const auto* src = static_cast<const std::int64_t*>(rawPtr);
                    for (size_t k = 0; k < totalElems; ++k)
                        results[i].data[k] = static_cast<float>(src[k]);
                } else if (elemType == ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32) {
                    const auto* src = static_cast<const std::int32_t*>(rawPtr);
                    for (size_t k = 0; k < totalElems; ++k)
                        results[i].data[k] = static_cast<float>(src[k]);
                }
            } else {
                releaseStatus(api, stPtr);
            }
        } else {
            releaseStatus(api, st);
        }
    }

    cleanupOutputs();
    return true;
#endif
}

//==============================================================================
OnnxRuntimeBridge::OnnxRuntimeBridge()
    : impl(std::make_unique<Impl>())
{
}

OnnxRuntimeBridge::~OnnxRuntimeBridge() = default;

OnnxRuntimeBridge& OnnxRuntimeBridge::shared()
{
    static OnnxRuntimeBridge instance;
    return instance;
}

juce::File OnnxRuntimeBridge::locateModelsDirectory()
{
    const auto userModels = AppPaths::roamingDir().getChildFile("Models");
    if (userModels.isDirectory() && userModels.getChildFile("swift_f0.onnx").existsAsFile())
        return userModels;

    // Sandboxed runs still read preinstalled ONNX models read-only without copying huge binaries.
    if (AppPaths::isSandboxed()) {
        const auto realUserModels = AppPaths::realRoamingDir().getChildFile("Models");
        if (realUserModels.isDirectory() && realUserModels.getChildFile("swift_f0.onnx").existsAsFile())
            return realUserModels;
    }

    // Same rule as patches and other content catalogs: KANTUS_RESOURCES, then next to the exe and its parents,
    // and the working directory last (PatchLibrary::resourcesRoot).
    const auto sharedModels = PatchLibrary::resourcesRoot().getChildFile("models");
    if (sharedModels.isDirectory())
        return sharedModels;

    const auto cwdModels = juce::File::getCurrentWorkingDirectory().getChildFile("resources/models");
    if (cwdModels.isDirectory())
        return cwdModels;

    auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    for (int i = 0; i < 6 && dir.exists() && ! dir.isRoot(); ++i) {
        const auto candidate = dir.getChildFile("resources/models");
        if (candidate.isDirectory())
            return candidate;
        dir = dir.getParentDirectory();
    }

    return {};
}

juce::File OnnxRuntimeBridge::locateModelFile(const juce::String& fileName)
{
    const auto dir = locateModelsDirectory();
    if (! dir.isDirectory())
        return {};
    const auto f = dir.getChildFile(fileName);
    return f.existsAsFile() ? f : juce::File();
}

OnnxRuntimeBridge::RuntimeStatus OnnxRuntimeBridge::status()
{
    const std::lock_guard<std::mutex> lock(mutex);
    RuntimeStatus s;
#if KANTUS_HAS_ONNX
    s.compiledWithOnnx = true;
    impl->ensureLoaded();
    s.dllLoaded = (impl->api != nullptr && impl->env != nullptr);
    s.directMlAvailable = impl->directMlSupported;
    s.dllFile = impl->dllFile;
    if (s.dllLoaded) {
        s.providerSummary = s.directMlAvailable ? "DirectML GPU + CPU fallback" : "CPU Execution Provider";
    } else {
        s.providerSummary = impl->initError.isNotEmpty() ? impl->initError : "ONNX Runtime unavailable";
    }
#else
    s.compiledWithOnnx = false;
    s.providerSummary = "Compiled without ONNX Runtime";
#endif

    s.modelsDir = locateModelsDirectory();
    s.hasSwiftF0 = locateModelFile("swift_f0.onnx").existsAsFile();
    s.hasBasicPitch = locateModelFile("basic_pitch.onnx").existsAsFile();
    s.hasBeatThis = locateModelFile("beat_this_logmel.onnx").existsAsFile()
                    && locateModelFile("beat_this_small0.onnx").existsAsFile();
    return s;
}

bool OnnxRuntimeBridge::isAvailable()
{
#if KANTUS_HAS_ONNX
    const std::lock_guard<std::mutex> lock(mutex);
    impl->ensureLoaded();
    return impl->api != nullptr && impl->env != nullptr;
#else
    return false;
#endif
}

std::shared_ptr<OnnxRuntimeBridge::ModelSession> OnnxRuntimeBridge::getOrLoadSession(
    const juce::File& modelFile,
    bool preferDirectMl,
    juce::String* error)
{
    auto fail = [error](const juce::String& msg) -> std::shared_ptr<ModelSession> {
        if (error != nullptr)
            *error = msg;
        return {};
    };

#if ! KANTUS_HAS_ONNX
    juce::ignoreUnused(modelFile, preferDirectMl);
    return fail("Compiled without ONNX support");
#else
    if (! modelFile.existsAsFile())
        return fail("Missing model file: " + modelFile.getFullPathName());

    const std::lock_guard<std::mutex> lock(mutex);
    impl->ensureLoaded();
    if (impl->api == nullptr || impl->env == nullptr)
        return fail(impl->initError.isNotEmpty() ? impl->initError : "ONNX Runtime unavailable");

    const bool tryDml = preferDirectMl && impl->directMlSupported;
    const juce::String key = modelFile.getFullPathName() + "|" + (tryDml ? "dml" : "cpu");
    if (const auto it = sessionCache.find(key); it != sessionCache.end() && it->second != nullptr)
        return it->second;

    const OrtApi* api = impl->api;
    auto createWithProvider = [&](bool useDml, juce::String& outErr) -> OrtSession* {
        OrtSessionOptions* opts = nullptr;
        if (OrtStatus* st = api->CreateSessionOptions(&opts); st != nullptr || opts == nullptr) {
            outErr = consumeStatus(api, st);
            return nullptr;
        }

        releaseStatus(api, api->SetSessionGraphOptimizationLevel(opts, ORT_ENABLE_ALL));

        if (useDml) {
            releaseStatus(api, api->DisableMemPattern(opts));
            releaseStatus(api, api->SetSessionExecutionMode(opts, ORT_SEQUENTIAL));
            OrtStatus* dmlSt = nullptr;
            if (impl->dmlApi != nullptr && impl->dmlApi->SessionOptionsAppendExecutionProvider_DML != nullptr)
                dmlSt = impl->dmlApi->SessionOptionsAppendExecutionProvider_DML(opts, 0);
            else if (impl->appendDmlLegacy != nullptr)
                dmlSt = impl->appendDmlLegacy(opts, 0);

            if (dmlSt != nullptr) {
                outErr = consumeStatus(api, dmlSt);
                api->ReleaseSessionOptions(opts);
                return nullptr;
            }
        } else {
            releaseStatus(api, api->SetIntraOpNumThreads(opts, 4));
        }

        OrtSession* sess = nullptr;
        const auto widePath = modelFile.getFullPathName().toWideCharPointer();
        OrtStatus* st = api->CreateSession(impl->env, widePath, opts, &sess);
        api->ReleaseSessionOptions(opts);
        if (st != nullptr || sess == nullptr) {
            outErr = consumeStatus(api, st);
            return nullptr;
        }
        return sess;
    };

    bool activeDml = false;
    juce::String loadErr;
    OrtSession* rawSession = nullptr;

    if (tryDml) {
        rawSession = createWithProvider(true, loadErr);
        if (rawSession != nullptr)
            activeDml = true;
    }

    if (rawSession == nullptr) {
        loadErr.clear();
        rawSession = createWithProvider(false, loadErr);
        activeDml = false;
    }

    if (rawSession == nullptr)
        return fail(loadErr.isNotEmpty() ? loadErr : "Failed to create ONNX session");

    auto inSpecs = inspectSpecs(api, rawSession, impl->allocator, true);
    auto outSpecs = inspectSpecs(api, rawSession, impl->allocator, false);

    auto sessImpl = std::make_unique<ModelSession::Impl>();
    sessImpl->api = api;
    sessImpl->session = rawSession;
    sessImpl->memInfo = impl->cpuMemoryInfo;

    auto wrapped = std::shared_ptr<ModelSession>(
        new ModelSession(std::move(sessImpl), modelFile, activeDml, std::move(inSpecs), std::move(outSpecs)));
    sessionCache[key] = wrapped;
    return wrapped;
#endif
}

} // namespace kantus
