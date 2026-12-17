#pragma once

#include <juce_core/juce_core.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <list>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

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

    The map holds weak pointers, and a bounded LRU list beside it keeps recently
    used banks strongly alive so going back to a bank skips decoding it again.
    A bank evicted from the LRU stays reachable while a plugin still owns it,
    but does not re-enter the LRU. Released buffers are freed after the mutex
    unlocks, so freeing a large bank never holds other loaders. The mutex is
    taken on the message and loader threads only, never on the audio thread.

    beginLoad()/endLoad() claim one decode per key, so two instances that load the
    same file at the same time wait for the first decode instead of decoding twice
    (plan 22 item 2H-B02). A store also prunes the expired entries of every other
    key, so the map cannot grow with dead weak pointers. */
template <typename Bank>
class DecodedBankCache final {
public:
    /** Total decoded sample bytes kept alive by the strong LRU list. */
    static constexpr std::size_t kStrongBudgetBytes = 768u * 1024u * 1024u;

    static DecodedBankCache& getInstance()
    {
        static DecodedBankCache cache;
        return cache;
    }

    std::shared_ptr<const Bank> find(const BankCacheKey& key)
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (const auto strongIt = strongIndex.find(key); strongIt != strongIndex.end()) {
            auto bank = strongIt->second->bank;
            strongOrder.splice(strongOrder.begin(), strongOrder, strongIt->second);
            return bank;
        }

        const auto it = entries.find(key);

        if (it == entries.end())
            return {};

        if (auto bank = it->second.lock())
            return bank;

        entries.erase(it);
        return {};
    }

    void store(const BankCacheKey& key, std::shared_ptr<const Bank> bank, std::size_t bytes)
    {
        if (bank == nullptr)
            return;

        std::vector<std::shared_ptr<const Bank>> released;
        {
            std::lock_guard<std::mutex> lock(mutex);
            pruneExpiredLocked();
            entries[key] = bank;

            if (const auto existing = strongIndex.find(key); existing != strongIndex.end()) {
                strongTotalBytes -= existing->second->bytes;
                released.push_back(std::move(existing->second->bank));
                strongOrder.erase(existing->second);
                strongIndex.erase(existing);
            }

            strongOrder.push_front(StrongEntry { key, std::move(bank), bytes });
            strongTotalBytes += bytes;
            strongIndex[key] = strongOrder.begin();

            while (strongTotalBytes > kStrongBudgetBytes && strongOrder.size() > 1u) {
                auto& oldest = strongOrder.back();
                strongTotalBytes -= oldest.bytes;
                strongIndex.erase(oldest.key);
                released.push_back(std::move(oldest.bank));
                strongOrder.pop_back();
            }
        }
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
        std::vector<std::shared_ptr<const Bank>> released;
        {
            std::lock_guard<std::mutex> lock(mutex);
            entries.erase(key);
            if (const auto it = strongIndex.find(key); it != strongIndex.end()) {
                strongTotalBytes -= it->second->bytes;
                released.push_back(std::move(it->second->bank));
                strongOrder.erase(it->second);
                strongIndex.erase(it);
            }
        }
    }

    void clear()
    {
        std::vector<std::shared_ptr<const Bank>> released;
        {
            std::lock_guard<std::mutex> lock(mutex);
            entries.clear();
            for (auto& entry : strongOrder)
                released.push_back(std::move(entry.bank));
            strongOrder.clear();
            strongIndex.clear();
            strongTotalBytes = 0;
        }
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

    std::size_t strongBytes() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return strongTotalBytes;
    }

    int strongCount() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return static_cast<int>(strongOrder.size());
    }

private:
    struct StrongEntry {
        BankCacheKey key;
        std::shared_ptr<const Bank> bank;
        std::size_t bytes = 0;
    };

    using StrongList = std::list<StrongEntry>;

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
    StrongList strongOrder;
    std::unordered_map<BankCacheKey, typename StrongList::iterator, BankCacheKeyHash> strongIndex;
    std::size_t strongTotalBytes = 0;
    std::unordered_set<BankCacheKey, BankCacheKeyHash> loadingKeys;
    std::condition_variable loadFinished;
};

} // namespace kantus
