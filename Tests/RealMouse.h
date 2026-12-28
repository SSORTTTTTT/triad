#pragma once
#include "Waiting.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Clicks the way a real mouse does: through the window, so that every part that listens hears it as often as it would in a DAW.
// (Calling a component's mouseUp directly hid that 0.27.0's preset menu heard each click twice: hearts and "Only presets with" went on and off at once.)
namespace realMouse
{
inline void event (juce::Component& c, juce::Point<float> at, juce::ModifierKeys mods)
{
    auto* top = c.getTopLevelComponent(); auto* peer = top != nullptr ? top->getPeer() : nullptr; jassert (peer != nullptr); if (peer == nullptr) return;
    peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, peer->globalToLocal (c.localPointToGlobal (at)), mods, 0.0f, 0.0f, juce::Time::currentTimeMillis());
}
inline void move (juce::Component& c, juce::Point<float> at) { event (c, at, {}); waiting::pump (25); }
inline void click (juce::Component& c, juce::Point<float> at, bool right = false)
{
    move (c, at); event (c, at, right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier); waiting::pump (30); event (c, at, {}); waiting::pump (30);
}
inline void drag (juce::Component& c, juce::Point<float> from, juce::Point<float> to, int steps = 12)
{
    move (c, from); event (c, from, juce::ModifierKeys::leftButtonModifier); for (int k = 1; k <= steps; ++k) { event (c, from + (to - from) * ((float) k / (float) steps), juce::ModifierKeys::leftButtonModifier); waiting::pump (12); } event (c, to, {}); waiting::pump (30);
}
}
