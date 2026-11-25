#include "engine/BankCache.h"

namespace kantus {

std::size_t BankCacheKeyHash::operator() (const BankCacheKey& key) const noexcept
{
    std::size_t hash = static_cast<std::size_t>(key.canonicalPath.hashCode64());

    auto mix = [&hash](std::uint64_t value) {
        hash ^= static_cast<std::size_t>(value)
                + static_cast<std::size_t>(0x9e3779b97f4a7c15ULL)
                + (hash << 6) + (hash >> 2);
    };

    mix(static_cast<std::uint64_t>(key.fileSize));
    mix(static_cast<std::uint64_t>(key.modificationTimeMs));
    mix(static_cast<std::uint64_t>(static_cast<std::uint32_t>(key.sf2PresetIndex)));
    mix(key.loop ? 1u : 0u);
    return hash;
}

BankCacheKey makeBankCacheKey(const juce::File& file, int sf2PresetIndex, bool loop)
{
    BankCacheKey key;
    key.canonicalPath = file.getFullPathName().toLowerCase();

    if (file.existsAsFile()) {
        key.fileSize = file.getSize();
        key.modificationTimeMs = file.getLastModificationTime().toMilliseconds();
    }

    key.sf2PresetIndex = sf2PresetIndex;
    key.loop = loop;
    return key;
}

} // namespace kantus
