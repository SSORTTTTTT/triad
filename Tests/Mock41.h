#pragma once
// Mock-ups for v26, part eighteen (27 December, 01:00): 511 (six rings) with a slower light, 525 to 528, and the button with the same six rings at the same speed. The loop is 12 seconds, so that every speed fits a whole number of times.
#include "Mock40.h"
namespace mock41
{
using namespace mock40;
constexpr double loop = 12.0;
constexpr int passes[] { 6, 5, 4, 3, 2 };
inline void dome (const Pen& p, int n, d u) { const auto across = [&] (d x) { return std::pow (.5 + .5 * std::cos (TAU * (u * 2 - (x + 18) / 36 * .82)), 3.0); }; quarter (p, false, n, 0, 18.4, 23.4, 11, across); quarter (p, true, n, 0, 18.4, 23.4, 11, across); }
inline void row (G& g, int i, float y, d time)
{
    const d u = time * passes[i] / 2, every = loop / passes[i]; const int n = 6; const float x = 178, small = 392;
    say (g, i == 0 ? S (511) : S (524 + i), 28, y - 60, 17, W (.90f), J::centredLeft); say (g, (i == 0 ? "now, every " : "every ") + S (every, every == std::floor (every) ? 0 : 1) + " seconds", 70, y - 60, 15, W (.55f), J::centredLeft);
    for (bool v : { false, true }) rings (Pen { g, { x + (v ? 74.0f : -74.0f), y + 8 }, 3.0, W (.95f), violet(), 1 }, v, n, u);
    rings (Pen { g, { small, y + 10 }, .86, W (.95f), violet(), 1 }, false, n, u); say (g, "Time", small + 25, y + 10, 24, hue (0), J::centredLeft, true); rings (Pen { g, { small + 108, y + 10 }, .86, W (.95f), violet(), 1 }, true, n, u); say (g, "Volume", small + 133, y + 10, 24, hue (1), J::centredLeft, true);
    dome (Pen { g, { 690, y + 10 }, 1.7, W (.95f), violet(), 1 }, n, u);
}
inline void sheet (G& g, d time) { say (g, "Button", 690, 40, 15, W (.55f), J::centred); for (int i = 0; i < 5; ++i) row (g, i, 100 + 172.0f * (float) i, time); }
inline void make (const juce::File& dir, const S& part)
{
    if (part.contains ("check")) still (dir, "check", 760, 860, [&] (G& g) { g.fillAll (juce::Colours::black); sheet (g, .06); }, 1.5f);
    if (part.contains ("gifs")) gif (dir, "525 to 528 Slower light", 760, 860, [] (G& g, double u) { sheet (g, u); }, 1.0f, 25, loop);
}
}
