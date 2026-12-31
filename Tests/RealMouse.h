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
// A window may be larger than the test computer's screen (GitHub's Macs: 1024 wide), and macOS and Windows ignore what is beside it: the window is moved until the place is on the screen.
inline void inSight (juce::Component& c, juce::Point<float> at)
{
    const auto* screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay(); auto* top = c.getTopLevelComponent(); if (screen == nullptr || top == nullptr) return;
    const auto area = screen->userArea.reduced (12); const auto p = c.localPointToGlobal (at).roundToInt(); if (area.isEmpty() || area.contains (p)) return;
    const auto to = area.getConstrainedPoint (p); top->setTopLeftPosition (top->getPosition() + (to - p)); waiting::pump (60);
}
// What is there for the mouse (for the message when a test on another computer finds something else).
inline juce::String whatIsAt (juce::Component& c, juce::Point<float> at)
{
    inSight (c, at); const auto global = c.localPointToGlobal (at); auto* there = juce::Desktop::getInstance().findComponentAt (global.roundToInt()); auto* top = c.getTopLevelComponent(); auto* peer = top->getPeer(); const auto* screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
    return "at " + global.toString() + ", window " + top->getScreenBounds().toString() + ", screen " + (screen != nullptr ? screen->totalArea.toString() + " usable " + screen->userArea.toString() : juce::String ("none")) + ", the window takes it: " + (peer != nullptr && peer->contains (peer->globalToLocal (global).roundToInt(), false) ? "yes" : "no") + ", there: " + (there == nullptr ? juce::String ("nothing") : there == &c ? juce::String ("itself") : "\"" + there->getName() + "\" " + there->getBounds().toString());
}
inline void move (juce::Component& c, juce::Point<float> at) { inSight (c, at); event (c, at, {}); waiting::pump (25); }
inline void click (juce::Component& c, juce::Point<float> at, bool right = false)
{
    move (c, at); event (c, at, right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier); waiting::pump (30); event (c, at, {}); waiting::pump (30);
}
inline void drag (juce::Component& c, juce::Point<float> from, juce::Point<float> to, int steps = 12)
{
    move (c, from); event (c, from, juce::ModifierKeys::leftButtonModifier); for (int k = 1; k <= steps; ++k) { event (c, from + (to - from) * ((float) k / (float) steps), juce::ModifierKeys::leftButtonModifier); waiting::pump (12); } event (c, to, {}); waiting::pump (30);
}
}
