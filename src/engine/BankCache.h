#pragma once

#include <juce_core/juce_core.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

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
    on the message and loader threads only, never on the audio thread.

    beginLoad()/endLoad() claim one decode per key, so two instances that load the
    same file at the same time wait for the first decode instead of decoding twice
    (plan 22 item 2H-B02). A store also prunes the expired entries of every other
    key, so the map cannot grow with dead weak pointers. */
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
        pruneExpiredLocked();
        entries[key] = std::move(bank);
    }

    /** Claims the right to decode `key`. False while another thread is decoding it; the
        caller then waits with waitForLoad() and looks in the cache again. */
    bool beginLoad(const BankCacheKey& key)
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (loadingKeys.count(key) != 0)
            return false;

        loadingKeys.insert(key);
        return true;
    }

    /** Releases a claim from beginLoad(), including on the failure path. */
    void endLoad(const BankCacheKey& key)
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            loadingKeys.erase(key);
        }
        loadFinished.notify_all();
    }

    /** Waits until no other thread is decoding `key`, the timeout passes, or `cancelled` returns true.
        The wait is sliced so a cancelled loader never sits here for the whole timeout (W1-FIX2). */
    template <typename Cancelled>
    void waitForLoad(const BankCacheKey& key, int timeoutMs, Cancelled&& cancelled)
    {
        std::unique_lock<std::mutex> lock(mutex);
        const auto deadline = std::chrono::steady_clock::now()
                              + std::chrono::milliseconds(juce::jmax(0, timeoutMs));

        while (loadingKeys.count(key) != 0 && !cancelled() && std::chrono::steady_clock::now() < deadline)
            loadFinished.wait_for(lock, std::chrono::milliseconds(10));
    }

    /** Waits until no other thread is decoding `key`, or the timeout passes. */
    void waitForLoad(const BankCacheKey& key, int timeoutMs)
    {
        waitForLoad(key, timeoutMs, [] { return false; });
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
        std::size_t count = 0;
        for (const auto& entry : entries)
            if (!entry.second.expired())
                ++count;
        return count;
    }

private:
    DecodedBankCache() = default;

    void pruneExpiredLocked()
    {
        for (auto it = entries.begin(); it != entries.end();) {
            if (it->second.expired())
                it = entries.erase(it);
            else
                ++it;
        }
    }

    mutable std::mutex mutex;
    std::unordered_map<BankCacheKey, std::weak_ptr<const Bank>, BankCacheKeyHash> entries;
    std::unordered_set<BankCacheKey, BankCacheKeyHash> loadingKeys;
    std::condition_variable loadFinished;
};

} // namespace kantus
