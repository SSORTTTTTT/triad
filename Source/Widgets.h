#pragma once
#include "PluginProcessor.h"
#include "UiCommon.h"
#include "Look.h"
#include "Stitch/StitchWidgets.h"

namespace triad::ui
{
// The destinations an LFO can move, as menu items: Band Mix, Band Volume, each slot's mix, then the knobs
// inside each loaded effect (a submenu per effect, 40 knobs per page). Item ids are 1 + index into `chosen`.
void addDestinationItems (juce::PopupMenu& menu, TriadProcessor& processor, int band, const TriadProcessor::Destination* current,
                          std::vector<TriadProcessor::Destination>& chosen);

// A route's SOURCE and DESTINATION menus (the matrix's rows and its card use the same ones).
void showRouteSourceMenu (TriadProcessor&, int band, int route, juce::Component& target, std::function<void (int band, int lfo)> onEditLfo);
void showRouteDestinationMenu (TriadProcessor&, int band, int route, juce::Component& target);
}
