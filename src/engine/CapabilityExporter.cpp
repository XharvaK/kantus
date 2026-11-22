#include "engine/CapabilityExporter.h"

// Red stubs: roadmap 6.5A-3 replaces these with the real harvest, diff and exporter.

namespace kantus {

juce::String FileFingerprint::key() const { return {}; }
bool FileFingerprint::operator==(const FileFingerprint& other) const { return path == other.path; }
juce::var FileFingerprint::toVar() const { return {}; }
FileFingerprint FileFingerprint::fromVar(const juce::var&) { return {}; }

juce::var ParameterCapability::toVar() const { return {}; }
ParameterCapability ParameterCapability::fromVar(const juce::var&) { return {}; }

juce::var PluginCapability::toVar() const { return {}; }
PluginCapability PluginCapability::fromVar(const juce::var&) { return {}; }

std::vector<ParameterCapability> CapabilityExporter::harvestParameters(juce::AudioProcessor&,
                                                                       const juce::PluginDescription*)
{
    return {};
}

PluginCapability CapabilityExporter::harvestPlugin(juce::AudioPluginInstance&, const juce::PluginDescription&)
{
    return {};
}

PluginCapability CapabilityExporter::describeOnly(const juce::PluginDescription&, const juce::String&,
                                                  const juce::String&)
{
    return {};
}

juce::String CapabilityExporter::uidFor(const juce::PluginDescription&) { return {}; }
juce::String CapabilityExporter::keyFor(const PluginCapability&) { return {}; }

std::map<juce::String, PluginCapability> CapabilityExporter::byKey(const std::vector<PluginCapability>&)
{
    return {};
}

CapabilityDiff CapabilityExporter::computeCapabilityDiff(const std::map<juce::String, PluginCapability>&,
                                                         const std::map<juce::String, PluginCapability>&)
{
    return {};
}

CapabilityCache CapabilityExporter::loadCache(const juce::File&) { return {}; }
bool CapabilityExporter::saveCache(const juce::File&, const CapabilityCache&) { return false; }
std::vector<PluginCapability> CapabilityExporter::flatten(const CapabilityCache&) { return {}; }
juce::File CapabilityExporter::defaultRoot() { return {}; }
juce::String CapabilityExporter::sanitizeMarkdown(const juce::String& text) { return text; }
void CapabilityExporter::exportVst3(const juce::File&, const std::vector<PluginCapability>&, const juce::StringArray&) {}
void CapabilityExporter::exportBuiltIns(te::Engine&, const juce::File&) {}
void CapabilityExporter::exportContent(const juce::File&) {}
void CapabilityExporter::rebuildIndex(const juce::File&, const std::vector<PluginCapability>&) {}
bool CapabilityExporter::publishDiff(const CapabilityDiff&) { return false; }

int CapabilityExporter::runExportCommand(te::Engine&, const juce::File&, const juce::File&,
                                         const std::function<void(const juce::String&)>&)
{
    return 1;
}

} // namespace kantus
