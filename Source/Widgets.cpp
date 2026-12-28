#include "InkMenu.h"
#include "Widgets.h"
#include "TriadSigns.h"

namespace triad::ui
{
void showRouteSourceMenu (TriadProcessor& processor, int band, int route, juce::Component& target, std::function<void (int, int)> onEditLfo)
{
    const auto info = processor.getRouteInfo (band, route);
    using namespace triad::ink; Sheet s; s.title = "From which LFO"; s.lamp = bandColour (band); Part list { Part::large, {}, {}, 0 }, edit { Part::list, {}, {}, 0, 4, true };
    for (int i = 0; i < processor.getLfoCount (band); ++i) { const auto l = processor.getLfoInfo (band, i); Entry e; e.id = i + 1; e.word = l.name; e.note = l.target; e.lit = i == info.lfo; list.entries.push_back (std::move (e)); }
    { Entry e; e.id = 1000; e.word = "Edit this LFO"; e.sign = "bend"; edit.entries.push_back (std::move (e)); } s.parts = { std::move (list), std::move (edit) };
    juce::Component::SafePointer<juce::Component> safe (&target);
    show (std::move (s), target, [safe, &processor, band, route, lfo = info.lfo, onEditLfo] (int choice)
    {
        if (safe == nullptr || choice == 0) return;
        if (choice == 1000) { if (onEditLfo) onEditLfo (band, lfo); return; }
        processor.setRouteSource (band, route, choice - 1);
    });
}
void showRouteDestinationMenu (TriadProcessor& processor, int band, int route, juce::Component& target)
{
    const auto info = processor.getRouteInfo (band, route);
    juce::PopupMenu menu;
    menu.addSectionHeader ("What it moves");
    std::vector<TriadProcessor::Destination> list;
    addDestinationItems (menu, processor, band, &info.destination, list);
    juce::Component::SafePointer<juce::Component> safe (&target);
    auto sheet = triad::ink::sheetOf (menu); sheet.lamp = bandColour (band); triad::ink::show (std::move (sheet), target, [safe, &processor, band, route, list] (int choice)
    {
        if (safe == nullptr || choice < 1 || choice > (int) list.size()) return;
        processor.setRouteDestination (band, route, list[(size_t) choice - 1]);
    });
}
}

void triad::ui::addDestinationItems (juce::PopupMenu& menu, TriadProcessor& processor, int band, const TriadProcessor::Destination* current,
                                     std::vector<TriadProcessor::Destination>& chosen)
{
    bool edgesHeader = false;
    for (const auto& [destination, name] : processor.getDestinations (band))
    {
        // The band's edges (0.18.0) under their own title.
        if (destination.kind == TriadProcessor::Destination::bandEdges && ! edgesHeader) { menu.addSectionHeader ("The band's edges"); edgesHeader = true; }
        else if (destination.kind != TriadProcessor::Destination::bandEdges && edgesHeader) { menu.addSectionHeader ("Effects"); edgesHeader = false; }
        chosen.push_back (destination);
        menu.addItem ((int) chosen.size(), name, true, current != nullptr && destination == *current);
    }
    bool header = false;
    for (int slot = 0; slot < processor.getSlotCount (band); ++slot)
    {
        const auto knobs = processor.getEffectParameters (band, slot);
        if (knobs.empty()) continue;
        if (! header) { menu.addSectionHeader ("Knobs inside effects"); header = true; }
        const auto info = processor.getSlotInfo (band, slot);
        juce::PopupMenu effectMenu;
        effectMenu.addSectionHeader (info.name.toUpperCase());
        constexpr int page = 40;
        auto addRange = [&] (juce::PopupMenu& m, int from, int to)
        {
            for (int k = from; k < to; ++k)
            {
                chosen.push_back (knobs[(size_t) k].first);
                m.addItem ((int) chosen.size(), knobs[(size_t) k].second, true, current != nullptr && knobs[(size_t) k].first == *current);
            }
        };
        if ((int) knobs.size() <= page) addRange (effectMenu, 0, (int) knobs.size());
        else
            for (int from = 0; from < (int) knobs.size(); from += page)
            {
                juce::PopupMenu part;
                const int to = juce::jmin ((int) knobs.size(), from + page);
                const auto range = knobs[(size_t) from].second + juce::String::fromUTF8 (" \xe2\x80\xa6 ") + knobs[(size_t) to - 1].second;
                part.addSectionHeader (range.toUpperCase());
                addRange (part, from, to);
                addSubMenu (effectMenu, range, std::move (part), juce::String (to - from));
            }
        addSubMenu (menu, juce::String (slot + 1) + juce::String::fromUTF8 (" \xc2\xb7 ") + info.name, std::move (effectMenu), juce::String ((int) knobs.size()));
    }
}
