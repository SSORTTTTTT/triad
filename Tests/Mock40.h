#pragma once
// Mock-ups for v26, part seventeen (27 December, 00:55): Time 506 and Volume 476 with the same number of rings and the same light through both; ten pairs, 507 to 516, from two rings to sixteen.
#include "Mock39.h"
namespace mock40
{
using namespace mock39;
constexpr int counts[] { 2, 3, 4, 5, 6, 7, 8, 10, 12, 16 };
// n rings round a corner: Time's at the right, Volume's at the left, each other's mirror image. The light runs from left to right through both, in the same time however many there are.
inline void rings (const Pen& p, bool volume, int n, d u)
{
    const C c = hue (volume ? 1 : 0), white = W (.95f); const d pitch = 23.4 / (n + .5), gap = mn (1.1, pitch * .26), side = volume ? 1 : -1, x = -16.5 * side;
    for (int i = n - 1; i >= 0; --i)
    {
        const d r = pitch * (i + 1.5), late = .48 * (volume ? i : n - 1 - i) / (n - 1), hit = std::pow (.5 + .5 * std::cos (TAU * (u * 2 - late)), 3.0); Path o; o.startNewSubPath (p.at (x, 11));
        for (int q = 0; q <= 60; ++q) { const d a = -PI / 2 + PI / 2 * q / 60; o.lineTo (p.at (x + side * 1.42 * r * std::cos (a), 11 + r * std::sin (a))); } o.closeSubPath();
        hole (p, o, i == n - 1 ? 0 : gap); pour (p, o, c.interpolatedWith (white, (float) (.62 * hit)), 11 - r, .40 + .60 * hit, 11, .08 + .16 * hit);
    }
}
// The two combined, for the button that opens Time and Volume: a dome (they stand back to back, the light goes on from one into the other), or crossing each other (their lights add up).
inline void quarter (const Pen& p, bool volume, int n, d x, d wide, d tall, d base, const std::function<d (d)>& light, bool holes = true, d open = 0)
{
    const C c = hue (volume ? 1 : 0), white = W (.95f); const d pitch = 1.0 / (n + .5), gap = mn (1.05, tall * pitch * .26), side = volume ? 1 : -1; juce::ignoreUnused (open);
    for (int i = n - 1; i >= 0; --i)
    {
        const d r = pitch * (i + 1.5), hit = light (x + side * wide * r * .82); Path o; o.startNewSubPath (p.at (x, base)); for (int q = 0; q <= 60; ++q) { const d a = -PI / 2 + PI / 2 * q / 60; o.lineTo (p.at (x + side * wide * r * std::cos (a), base + tall * r * std::sin (a))); } o.closeSubPath();
        if (holes) { hole (p, o, i == n - 1 ? 0 : gap); pour (p, o, c.interpolatedWith (white, (float) (.62 * hit)), base - tall * r, .40 + .60 * hit, base, .08 + .16 * hit); }
        else { Path ring = o; if (i > 0) { const d r2 = pitch * (i + .5) + gap / tall; Path in; in.startNewSubPath (p.at (x, base)); for (int q = 0; q <= 60; ++q) { const d a = -PI / 2 + PI / 2 * q / 60; in.lineTo (p.at (x + side * wide * r2 * std::cos (a), base + tall * r2 * std::sin (a))); } in.closeSubPath(); ring.addPath (in); ring.setUsingNonZeroWinding (false); } pour (p, ring, c.interpolatedWith (white, (float) (.62 * hit)), base - tall * r, .42 + .55 * hit, base, .10 + .16 * hit); }
    }
}
inline void button (const Pen& p, int k, d u)
{
    const auto sweepAt = [&] (d x, d x0, d x1) { const d v = (x - x0) / (x1 - x0); return std::pow (.5 + .5 * std::cos (TAU * (u * 2 - v * .82)), 3.0); }; const auto across = [&] (d x) { return sweepAt (x, -18, 18); }; const int n = k == 517 || k == 521 ? 3 : k == 518 || k == 520 || k == 522 || k == 524 ? 5 : 8;
    if (k <= 519) { quarter (p, false, n, -.0, 18.4, 23.4, 11, across); quarter (p, true, n, .0, 18.4, 23.4, 11, across); }
    if (k == 520) { quarter (p, false, n, -1.1, 17.4, 23.4, 11, across); quarter (p, true, n, 1.1, 17.4, 23.4, 11, across); }
    if (k >= 521 && k <= 523) added (p, { [=] (const Pen& q) { quarter (q, false, n, 18, 30, 23.4, 11, [&] (d x) { return across (x); }, false); }, [=] (const Pen& q) { quarter (q, true, n, -18, 30, 23.4, 11, [&] (d x) { return across (x); }, false); } });
    if (k == 524) { quarter (p, false, n, -.6, 17.4, 11.6, -.7, across); G::ScopedSaveState keep (p.g); p.g.addTransform (juce::AffineTransform::scale (1, -1, p.c.x, p.c.y)); quarter (p, true, n, .6, 17.4, 11.6, -.7, across); }
}
inline void buttons (G& g, d u)
{
    static const char* const what[] { "dome, 3 rings", "dome, 5 rings", "dome, 8 rings", "dome, a gap between", "crossing, 3 rings", "crossing, 5 rings", "crossing, 8 rings", "one up, one down" };
    say (g, "The button: both shapes combined", 28, 36, 24, W (0.95f), J::centredLeft, true); for (int i = 0; i < 8; ++i) { const float x = 190 + 380.0f * (float) (i % 2), y = 150 + 184.0f * (float) (i / 2); say (g, S (517 + i), x - 150, y - 58, 17, W (.90f), J::centredLeft); say (g, what[i], x - 108, y - 58, 15, W (.55f), J::centredLeft); button (Pen { g, { x - 34, y + 6 }, 3.5, W (.95f), violet(), 1 }, 517 + i, u); caret (g, x + 88, y + 6, 1.1f); button (Pen { g, { x + 124, y + 6 }, 1.05, W (.95f), violet(), 1 }, 517 + i, u); }
}
inline void cell (G& g, int k, float x, float y, d u)
{
    const int n = counts[k - 507]; say (g, S (k), x - 150, y - 66, 17, W (.90f), J::centredLeft); say (g, S (n) + " rings", x - 108, y - 66, 15, W (.55f), J::centredLeft);
    for (bool v : { false, true }) rings (Pen { g, { x + (v ? 74.0f : -74.0f), y }, 3.0, W (.95f), violet(), 1 }, v, n, u);
    const float a = x - 128, yy = y + 70; rings (Pen { g, { a + 15, yy }, .86, W (.95f), violet(), 1 }, false, n, u); say (g, "Time", a + 40, yy, 24, hue (0), J::centredLeft, true); Path q; q.startNewSubPath (a + 104, yy - 4); q.lineTo (a + 108, yy); q.lineTo (a + 104, yy + 4); g.setColour (W (.35f)); g.strokePath (q, juce::PathStrokeType (1.3f)); rings (Pen { g, { a + 136, yy }, .86, W (.95f), violet(), 1 }, true, n, u); say (g, "Volume", a + 161, yy, 24, hue (1), J::centredLeft, true);
}
inline void sheet (G& g, d u) { for (int i = 0; i < 10; ++i) cell (g, 507 + i, 190 + 380.0f * (float) (i % 2), 100 + 224.0f * (float) (i / 2), u); }
inline void make (const juce::File& dir, const S& part)
{
    if (part.contains ("gifs")) gif (dir, "507 to 516 Time and Volume rings", 760, 1130, [] (G& g, double u) { sheet (g, u); }), gif (dir, "517 to 524 Button with both shapes", 760, 810, [] (G& g, double u) { buttons (g, u); });
    if (part.contains ("check")) still (dir, "check", 1520, 1130, [&] (G& g) { g.fillAll (juce::Colours::black); sheet (g, .12); G::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::translation (760, 0)); buttons (g, .12); }, 1.2f);
}
}
