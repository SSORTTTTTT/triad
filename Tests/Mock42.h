#pragma once
// Mock-ups for v26, part nineteen (27 December, 01:11): the button for Time and Volume "more to the same scale as the dice, it looks too long": 529 to 532, drawn by the plug-in's own code beside the dice, large and at the size of the window.
#include "Mock41.h"
#include "../Source/MovingIcons.h"
namespace mock42
{
using namespace mock41;
struct Size { float wide, high, apart; };
constexpr float whole = triad::moving::ringsApart;
constexpr Size sizes[] { { 1.42f, 12.5f, whole }, { 1.0f, 17.0f, whole }, { 0.8f, 20.0f, whole }, { 0.85f, 15.0f, whole },   { 1.42f, 14.0f, .16f }, { 1.0f, 17.0f, .25f }, { 1.0f, 17.0f, .12f }, { 0.8f, 20.0f, .22f },   { 1.42f, 11.0f, .25f }, { 1.2f, 12.0f, .16f }, { 1.6f, 11.0f, .12f }, { 1.0f, 13.0f, .25f } };
inline void bar (G& g, float right, float y, float scale, const Size& z, d time)
{
    static const triad::moving::DiceRoll dice (5, 7); G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (scale).translated (right, y)); const float icon = (2 + z.apart) * z.wide * z.high;
    const auto arrow = [&] (float x) { Path c; c.startNewSubPath (x + 2.5f, -5); c.lineTo (x - 2.5f, 0); c.lineTo (x + 2.5f, 5); g.setColour (triad::stitch::quiet (0.62f)); g.strokePath (c, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    triad::moving::drawDice (g, R (20.5f, 20.5f).withCentre ({ -12, 0 }), dice, 0.0, 0.0f); arrow (-32); triad::moving::drawTimeAndVolume (g, R (icon, z.high).withCentre ({ -43 - icon * .5f, 0 }), time * loop, hue (0), hue (1), 0.0f, z.wide, z.apart); arrow (-52 - icon);
}
inline void sheet (G& g, d time)
{
    static const char* const groups[] { "Shorter and rounder, the gap to scale", "A shorter gap", "Lower" };
    for (int i = 0; i < 12; ++i)
    {
        const float top = 34 + 296.0f * (float) (i / 4), x = i % 2 == 0 ? 0.0f : 380.0f, y = top + 40 + 122.0f * (float) (i % 4 / 2); if (i % 4 == 0) say (g, groups[i / 4], 28, top, 22, W (.95f), J::centredLeft, true);
        say (g, S (529 + i), x + 28, y, 17, W (.90f), J::centredLeft); bar (g, x + 246, y + 42, 2.1f, sizes[i], time); bar (g, x + 366, y + 42, 1.0f, sizes[i], time);
    }
}
inline void make (const juce::File& dir, const S& part)
{
    if (part.contains ("check")) still (dir, "check", 760, 900, [&] (G& g) { g.fillAll (juce::Colours::black); sheet (g, .0); }, 1.5f);
    if (part.contains ("gifs")) gif (dir, "529 to 540 Button beside the dice", 760, 900, [] (G& g, double u) { sheet (g, u * .25); }, 1.0f, 25, 3.0);
}
}
