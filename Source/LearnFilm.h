#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// What Learn does, as a film of eleven seconds (0.27.0; Thomas's pick 696, "genuinely perfect"): a plug-in's window comes, the mouse turns one of its knobs, a spark, the window draws back and the LFO's own
// comes forward, its wave standing up out of the screen and moving the knob. Drawn with lines, as sharp on every screen.
namespace triad::learnFilm
{
constexpr float wide = 300.0f, high = 276.0f; constexpr double length = 11.2;
void draw (juce::Graphics&, juce::Point<float> topLeft, double seconds, juce::Colour lamp, float opacity = 1.0f, const juce::String& lfo = "LFO 1");
}
