#include "FactoryPresets.h"
#include "TriadPresetPack.h"

namespace triad::factoryPresets
{
namespace
{
struct Pack
{
    juce::MemoryInputStream data { TriadPresetPack::TriadPresets_zip, (size_t) TriadPresetPack::TriadPresets_zipSize, false };
    juce::ZipFile zip { data }; std::vector<Entry> entries; juce::CriticalSection lock;
    juce::String text (const juce::String& path) { const juce::ScopedLock hold (lock); const int i = zip.getIndexOfFileName (path); if (i < 0) return {}; const std::unique_ptr<juce::InputStream> in (zip.createStreamForEntry (i)); return in != nullptr ? in->readEntireStreamAsString() : juce::String(); }
    Pack()
    {
        for (const auto& line : juce::StringArray::fromLines (text ("index.txt")))   // section|category|name|its effects
        {
            const auto part = juce::StringArray::fromTokens (line, "|", ""); if (part.size() < 4) continue;
            Entry e { part[0], part[1], part[2], {} }; for (const auto& f : juce::StringArray::fromTokens (part[3], ",", "")) if (f.trim().isNotEmpty()) e.effects.push_back (f.trim()); entries.push_back (std::move (e));
        }
    }
};
Pack& pack() { static Pack p; return p; }
}
const std::vector<Entry>& list() { return pack().entries; }
std::unique_ptr<juce::XmlElement> load (int index)
{
    const auto& all = list(); if (! juce::isPositiveAndBelow (index, (int) all.size())) return nullptr; const auto& e = all[(size_t) index];
    auto xml = juce::XmlDocument::parse (pack().text (e.section + "/" + e.category + "/" + e.name + ".triadpreset")); if (xml == nullptr || ! xml->hasTagName ("TriadState")) return nullptr;
    xml->setAttribute ("preset", e.name); return xml;
}
int find (const juce::String& name) { const auto& all = list(); for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].name == name) return i; return -1; }
}
