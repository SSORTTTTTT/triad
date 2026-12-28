#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace triad
{
// A click is a press let go where it began, however long it was held. (JUCE's mouseWasClicked() is false after 0.3 s: a slow press on an arrow did nothing.)
inline bool wasClick (const juce::MouseEvent& e) { return e.getDistanceFromDragStart() < 6; }
}
