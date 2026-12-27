#include "FactoryPresets.h"
#include "Settings.h"
#include "TriadPresetPack.h"
#include <set>

namespace triad::factoryPresets
{
namespace
{
struct Pack   // a zip with index.txt: Triad's own, inside the plug-in, or one that came later
{
    std::unique_ptr<juce::InputStream> data; juce::ZipFile zip; std::vector<Entry> entries; juce::CriticalSection lock;
    juce::String text (const juce::String& path) { const juce::ScopedLock hold (lock); const int i = zip.getIndexOfFileName (path); if (i < 0) return {}; const std::unique_ptr<juce::InputStream> in (zip.createStreamForEntry (i)); return in != nullptr ? in->readEntireStreamAsString() : juce::String(); }
    Pack() : data (std::make_unique<juce::MemoryInputStream> (TriadPresetPack::TriadPresets_zip, (size_t) TriadPresetPack::TriadPresets_zipSize, false)), zip (*data) { read(); }
    explicit Pack (juce::MemoryBlock b) : data (std::make_unique<juce::MemoryInputStream> (std::move (b))), zip (*data) { read(); }
    void read()
    {
        for (const auto& line : juce::StringArray::fromLines (text ("index.txt")))   // section|category|name|its effects
        {
            const auto part = juce::StringArray::fromTokens (line, "|", ""); if (part.size() < 4) continue;
            Entry e { part[0], part[1], part[2], {} }; for (const auto& f : juce::StringArray::fromTokens (part[3], ",", "")) if (f.trim().isNotEmpty()) e.effects.push_back (f.trim()); entries.push_back (std::move (e));
        }
    }
};
struct All
{
    std::vector<std::unique_ptr<Pack>> packs; std::vector<Entry> entries; std::vector<std::pair<int, int>> from;   // of each: which pack, where in it
    All() { packs.push_back (std::make_unique<Pack>()); gather(); }
    void gather()
    {
        // Triad's own first, so that their places stay as they are; a name that is there already is left out (a new Triad has the added ones inside).
        packs.resize (1); auto files = addedFolder().findChildFiles (juce::File::findFiles, false, "*.zip"); files.sort();
        for (const auto& f : files) if (juce::MemoryBlock b; f.getSize() < 100 * 1024 * 1024 && f.loadFileAsData (b)) packs.push_back (std::make_unique<Pack> (std::move (b)));
        entries.clear(); from.clear(); std::set<juce::String> names;
        for (int p = 0; p < (int) packs.size(); ++p) for (int i = 0; i < (int) packs[(size_t) p]->entries.size(); ++i) if (const auto& e = packs[(size_t) p]->entries[(size_t) i]; names.insert (e.name.toLowerCase()).second) { entries.push_back (e); from.push_back ({ p, i }); }
    }
};
All& all() { static All a; return a; }
}
juce::File addedFolder() { return TriadSettings::settingsFolder().getChildFile ("Added presets"); }
juce::StringArray addedPacks() { juce::StringArray n; auto files = addedFolder().findChildFiles (juce::File::findFiles, false, "*.zip"); files.sort(); for (const auto& f : files) n.add (f.getFileNameWithoutExtension()); return n; }
void reload() { all().gather(); }
const std::vector<Entry>& list() { return all().entries; }
std::unique_ptr<juce::XmlElement> load (int index)
{
    const auto& l = list(); if (! juce::isPositiveAndBelow (index, (int) l.size())) return nullptr; const auto& e = l[(size_t) index]; auto& pack = *all().packs[(size_t) all().from[(size_t) index].first];
    auto xml = juce::XmlDocument::parse (pack.text (e.section + "/" + e.category + "/" + e.name + ".triadpreset")); if (xml == nullptr || ! xml->hasTagName ("TriadState")) return nullptr;
    xml->setAttribute ("preset", e.name); return xml;
}
int find (const juce::String& name) { const auto& l = list(); for (int i = 0; i < (int) l.size(); ++i) if (l[(size_t) i].name == name) return i; return -1; }
}
