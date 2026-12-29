#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

// The lights of a mutation (0.29.0): twenty-one of them, the ones Thomas kept (873 to 920, 29 and 30 December 2026); one is chosen under More settings, "Lights when mutating". Everything is worked out from the time since the click, so the same code draws
// them over the window and, small, in the panel one chooses from. Only what changed lights up: the plug-ins, and the part of the band they stand in.
namespace triad::mutate
{
enum Light { noLight = -1, flying, sparks, stars, stardust, fireflies, pixels, cells, underglow, glowLights, embers, constellation, glimmer, streaks, underline, reading, roundOnce, toKnob, openLine, edgeLight, halo, glowWave, numLights };
constexpr int stockLight = glimmer;
juce::String lightName (int);                               // "Off" for noLight
int lightNamed (const juce::String&);                       // unknown: the stock one
struct Goal { juce::Rectangle<float> r; int band; double when = 0; juce::Image text; };        // a plug-in's row; when: seconds after the click; text: its letters, to be lit
struct Area { juce::Rectangle<float> r; int band; double when = 0; juce::Rectangle<float> floor {}; };   // where a band's plug-ins stand; floor: all of it, down to its volume
struct Scene { juce::Point<float> me; juce::Rectangle<float> room; std::vector<Goal> goals; std::vector<Area> bands; juce::Colour lamp; float k = 1; };   // me: the icon; k: 1 as in the window
void plan (Scene&, int light);                              // when the light reaches each
double first (const Scene&); double last (const Scene&);
double lasts (const Scene&, int light);                     // when all of it is over
void draw (juce::Graphics&, const Scene&, int light, double seconds);
void miniature (juce::Graphics&, juce::Rectangle<float>, int light, double seconds, juce::Colour lamp);
juce::Image lettersOf (juce::Component& window, juce::Rectangle<int> row);   // what is written there, as light
}
