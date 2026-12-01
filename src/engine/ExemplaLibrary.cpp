#include "engine/ExemplaLibrary.h"

namespace kantus {

const ExemplaLibrary& ExemplaLibrary::shared()
{
    static ExemplaLibrary instance;
    return instance;
}

bool ExemplaLibrary::loadFromDirectory(const juce::File&)
{
    loaded = false;
    cards.clear();
    return false;
}

int ExemplaLibrary::cardCount(const juce::String&) const noexcept
{
    return 0;
}

const ExemplaCard* ExemplaLibrary::findDrumStyle(const juce::String&, int, int) const
{
    return nullptr;
}

bool ExemplaLibrary::hasDrumStyle(const juce::String&) const
{
    return false;
}

juce::StringArray ExemplaLibrary::drumGenres() const
{
    return {};
}

juce::var ExemplaLibrary::describeCatalog(const juce::String&) const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("count", 0);
    obj->setProperty("genres", juce::var(juce::Array<juce::var>()));
    return juce::var(obj);
}

juce::File ExemplaLibrary::locateExemplaDirectory()
{
    return {};
}

} // namespace kantus
