#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace kantus {

/** Identity of one decoded instrument bank as it exists on disk.

    The path is stored lowercased because Windows file names compare without
    case. The loop flag is part of the key even though the current SFZ and SF2
    loaders have no loop option, so a future option cannot silently reuse a
    bank that was decoded under different settings. */
struct BankCacheKey {
    juce::String canonicalPath;
    juce::int64 fileSize = 0;
    juce::int64 modificationTimeMs = 0;
    int sf2PresetIndex = -1;
    bool loop = false;

    bool operator== (const BankCacheKey& other) const noexcept
    {
        return fileSize == other.fileSize
            && modificationTimeMs == other.modificationTimeMs
            && sf2PresetIndex == other.sf2PresetIndex
            && loop == other.loop
            && canonicalPath == other.canonicalPath;
    }
};

struct BankCacheKeyHash {
    std::size_t operator() (const BankCacheKey& key) const noexcept;
};

/** Stats the file now and builds its cache key. Message or loader thread only. */
BankCacheKey makeBankCacheKey(const juce::File& file, int sf2PresetIndex, bool loop);

/** Process-wide cache of decoded instrument banks.

    Values are weak pointers, so the cache never keeps a bank alive on its own;
    each plugin instance owns its bank through a shared_ptr. The mutex is taken
    on the message and loader threads only, never on the audio thread. */
template <typename Bank>
class DecodedBankCache final {
public:
    static DecodedBankCache& getInstance()
    {
        static DecodedBankCache cache;
        return cache;
    }

    std::shared_ptr<const Bank> find(const BankCacheKey& key)
    {
        std::lock_guard<std::mutex> lock(mutex);
        const auto it = entries.find(key);

        if (it == entries.end())
            return {};

        if (auto bank = it->second.lock())
            return bank;

        entries.erase(it);
        return {};
    }

    void store(const BankCacheKey& key, std::shared_ptr<const Bank> bank)
    {
        if (bank == nullptr)
            return;

        std::lock_guard<std::mutex> lock(mutex);
        entries[key] = std::move(bank);
    }

    void erase(const BankCacheKey& key)
    {
        std::lock_guard<std::mutex> lock(mutex);
        entries.erase(key);
    }

    void clear()
    {
        std::lock_guard<std::mutex> lock(mutex);
        entries.clear();
    }

    std::size_t size() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return entries.size();
    }

private:
    DecodedBankCache() = default;

    mutable std::mutex mutex;
    std::unordered_map<BankCacheKey, std::weak_ptr<const Bank>, BankCacheKeyHash> entries;
};

} // namespace kantus
