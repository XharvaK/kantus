#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace kantus {

/**
    Offline dynamic bridge to ONNX Runtime (DirectML GPU with automatic CPU fallback).
    Never invoke from the real-time audio callback; all inference runs on caller or worker threads.
*/
class OnnxRuntimeBridge final
{
public:
    struct TensorSpec
    {
        juce::String name;
        std::vector<std::int64_t> shape;
        int elemType = 1; // ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT
    };

    struct FloatInput
    {
        juce::String name;
        std::vector<std::int64_t> shape;
        const float* data = nullptr;
        std::size_t count = 0;
    };

    struct FloatOutput
    {
        juce::String name;
        std::vector<std::int64_t> shape;
        std::vector<float> data;
    };

    struct RuntimeStatus
    {
        bool compiledWithOnnx = false;
        bool dllLoaded = false;
        bool directMlAvailable = false;
        juce::String providerSummary;
        juce::File dllFile;
        juce::File modelsDir;
        bool hasSwiftF0 = false;
        bool hasBasicPitch = false;
        bool hasBeatThis = false;
    };

    class ModelSession final
    {
    public:
        ~ModelSession();

        ModelSession(const ModelSession&) = delete;
        ModelSession& operator=(const ModelSession&) = delete;

        bool isValid() const noexcept;
        bool usedDirectMl() const noexcept { return directMlActive; }
        const juce::File& modelFile() const noexcept { return file; }
        const std::vector<TensorSpec>& inputs() const noexcept { return inputSpecs; }
        const std::vector<TensorSpec>& outputs() const noexcept { return outputSpecs; }

        /** Executes inference synchronously under an internal session mutex. Converts float,
            double, int32, and int64 output tensors into float buffers for downstream stages. */
        bool run(const std::vector<FloatInput>& feeds,
                 std::vector<FloatOutput>& results,
                 juce::String* error = nullptr);

    private:
        friend class OnnxRuntimeBridge;
        struct Impl;
        explicit ModelSession(std::unique_ptr<Impl> implIn,
                              juce::File fileIn,
                              bool dmlIn,
                              std::vector<TensorSpec> inSpecs,
                              std::vector<TensorSpec> outSpecs);

        std::unique_ptr<Impl> impl;
        juce::File file;
        bool directMlActive = false;
        std::vector<TensorSpec> inputSpecs;
        std::vector<TensorSpec> outputSpecs;
        std::mutex runMutex;
    };

    static OnnxRuntimeBridge& shared();

    RuntimeStatus status();
    bool isAvailable();

    /** Searches %APPDATA%\Kantus\Models, then PatchLibrary::resourcesRoot()/models (KANTUS_RESOURCES,
        next to the exe and its parents, the working directory last), then the older cwd and exe walks. */
    static juce::File locateModelsDirectory();
    static juce::File locateModelFile(const juce::String& fileName);

    /** Loads and caches an ONNX model session (DirectML GPU if available and requested, else CPU). */
    std::shared_ptr<ModelSession> getOrLoadSession(const juce::File& modelFile,
                                                   bool preferDirectMl = true,
                                                   juce::String* error = nullptr);

private:
    OnnxRuntimeBridge();
    ~OnnxRuntimeBridge();

    OnnxRuntimeBridge(const OnnxRuntimeBridge&) = delete;
    OnnxRuntimeBridge& operator=(const OnnxRuntimeBridge&) = delete;

    struct Impl;
    std::unique_ptr<Impl> impl;
    std::mutex mutex;
    std::map<juce::String, std::shared_ptr<ModelSession>> sessionCache;
};

} // namespace kantus
