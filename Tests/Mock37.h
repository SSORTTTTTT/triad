#pragma once
// Mock-ups for v26, part fourteen (27 December, 00:26): "389 plus 401 could be cool make 10 more mock ups for each icon and make one pair specifically of 389 and 401 vertically
// flipped". Time 439 to 448 after 389, Volume 449 to 458 after 401, 459 and 460 the two upside down.
#include "Mock36.h"
namespace mock37
{
using namespace mock35;
inline void next (const Pen& p, int k, d u)
{
    if (k == 459 || k == 460) { G::ScopedSaveState keep (p.g); p.g.addTransform (juce::AffineTransform::scale (1, -1, p.c.x, p.c.y)); any (p, k == 459 ? 389 : 401, u); return; }
    const C c = hue (k < 449 ? 0 : 1), white = W (.95f); const auto t = tinted (p, c); const auto pulse = [&] (d late, d sharp = 2) { return std::pow (.5 + .5 * std::cos (TAU * (u * 2 - late)), sharp); };
    const auto echo = [&] (d x, d w, d h, d a, d hit, d base = 11) { h *= .90 + .12 * hit; cut (p, x, base + .6, w + .7, h + .9); mound (p, x, base, w, h, c, cl (a * .92 + .35 * hit), .10 * a + .06); }; const auto ground = [&] (d y = 11.8) { p.line ({ pt (-19, y), pt (19, y) }, 2.2, .75); };
    // ---- Time, after 389 ----
    if (k == 439) for (int i = 3; i >= 0; --i) echo (12.6 - 8.4 * i, 7.8 - .5 * i, 22 - 2.6 * i, std::pow (.76, i), pulse (i * .17, 5));
    if (k == 440) { for (int i = 3; i >= 0; --i) echo (12.0 - 8.2 * i, 7.4 - .8 * i, 21 - 3.4 * i, std::pow (.64, i), pulse (i * .17, 5), 10); ground(); }
    if (k == 441) for (int i = 5; i >= 0; --i) echo (14.0 - 6.0 * i, 5.2 - .35 * i, 22.5 - 3.0 * i, std::pow (.72, i), pulse (i * .12, 5));
    if (k == 442) for (int i = 3; i >= 0; --i) echo (12.0 - 8.0 * i, 7.6, 21, std::pow (.52, i), pulse (i * .17, 5));
    if (k == 443) { for (int i = 3; i >= 0; --i) echo (13.0 - 8.6 * i, 7.5 - .8 * i, 22 - 3.4 * i, std::pow (.62, i), 0); const d q = fr (u * 2), x = mix (-19, 19, q); p.line ({ pt (x, -13), pt (x, 12) }, 2.1, cl (q / .07) * cl ((1 - q) / .07)); }
    if (k == 444) { for (int i = 3; i > 0; --i) echo (8.6 - 8.4 * i, 7.0 - .8 * i, 17 - 3.0 * i, std::pow (.62, i), pulse (i * .17, 5)); for (int i = 1; i >= 0; --i) { const d w = 6.0 + 4.8 * i, h = 13.0 + 9.0 * i, hit = pulse (0, 3); cut (p, 8.6, 11.6, w + 1.2, h + 1.4); mound (p, 8.6, 11, w, h, c, i ? .78 + .22 * hit : 1, .14); } }
    if (k == 445) { static const d xs[] { 11.5, -1.5, -10.0, -15.6 }, ws[] { 8.4, 6.0, 4.2, 3.0 }, hs[] { 22, 15.5, 10.5, 7 }; for (int i = 3; i >= 0; --i) echo (xs[i], ws[i], hs[i], std::pow (.72, i), pulse (i * .17, 5)); }
    if (k == 446) { for (int i = 3; i > 0; --i) { const auto o = hill (p, 12.0 - 8.2 * i, 11, 7.6 - .7 * i, 22 - 3.4 * i, false); trace (p, o, juce::Colours::black, 4.6); trace (p, o, c, 2.0, std::pow (.70, i) + .4 * pulse (i * .17, 4)); } echo (12.0, 7.6, 22, 1, pulse (0, 5)); }
    if (k == 447) for (int i = 0; i < 4; ++i) { const int j = 3 - i; const d hit = pulse (i * .2, 3), h = (22 - 3.4 * j) * (.94 + .08 * hit), x = 13.0 - 8.6 * j, w = 7.5 - .8 * j; cut (p, x, 11.6, w + .7, h + .9); mound (p, x, 11, w, h, c.interpolatedWith (white, (float) (.65 * hit)), .34 + .66 * hit, .08 + .22 * hit); }
    if (k == 448) { for (int s : { -1, 1 }) for (int i = 2; i > 0; --i) echo (s * 7.8 * i, 6.8 - .9 * i, 21 - 4.6 * i, std::pow (.58, i), pulse (i * .17, 5)); echo (0, 7.6, 22, 1, pulse (0, 5)); }
    // ---- Volume, after 401 ----
    const auto layer = [&] (d x, d w, d h, d a, d foot, d gap = 1.35, d base = 11) { cut (p, x, base + .6, w + gap, h + gap + .15); mound (p, x, base, w, h, c, cl (a), foot); };
    if (k == 449) for (int i = 3; i >= 0; --i) { const d hit = pulse (i * .13); layer (0, 5.6 + 4.4 * i, 7.0 + 5.4 * i, .36 + .64 * hit, .12 + .2 * hit, 1.1); }
    if (k == 450) { for (int i = 2; i >= 0; --i) { const d hit = pulse (i * .16); if (i) layer (0, 7.0 + 5.0 * i, 8.6 + 6.4 * i, .40 + .60 * hit, .12 + .2 * hit, 1.3, 10); else { cut (p, 0, 10.6, 8.3, 10.0); mound (p, 0, 10, 7.0, 8.6, white.interpolatedWith (c, .25f), .85 + .15 * hit, .40); } } ground(); }
    if (k == 451) for (int i = 2; i >= 0; --i) { const d hit = pulse (i * .16); layer (-9.6 + 4.6 * i, 7.0 + 4.2 * i, 9.5 + 6.6 * i, .38 + .62 * hit, .12 + .2 * hit); }
    if (k == 452) { for (int i = 3; i >= 0; --i) { const d v = (i + fr (u * 2)) / 4, a = (1 - sm (cl ((v - .62) / .38))) * sm (cl (v / .08)); if (a > .01) { cut (p, 0, 11.6, 4 + 15 * v + 1.1, 4 + 19 * v + 1.2); mound (p, 0, 11, 4 + 15 * v, 4 + 19 * v, c, a * (.95 - .35 * v), .14 * a); } } }
    if (k == 453) { fill (p, hill (p, 0, 11, 18.4, 23, true), c, .92); for (int i = 0; i < 2; ++i) trace (p, hill (p, 0, 11.4, 6.6 + 5.8 * i, 8.6 + 7.0 * i, false), juce::Colours::black, 1.8, .55 + .45 * (1 - pulse (i * .2))); }
    if (k == 454) { for (int i = 2; i > 0; --i) trace (p, hill (p, 0, 11, 7.2 + 5.5 * i, 9.0 + 6.9 * i, false), c, 2.3, .34 + .66 * pulse (i * .16)); mound (p, 0, 11, 7.6, 10.0 * (.94 + .08 * pulse (0)), c, 1, .30); }
    if (k == 455) for (int i = 2; i >= 0; --i) { const d hit = pulse (i * .16); layer (0, 4.8 + 3.6 * i, 10.5 + 6.6 * i, .38 + .62 * hit, .12 + .2 * hit, 1.15); }
    if (k == 456) { for (int s : { -1, 1 }) { const d hit = pulse (.34, 4); layer (s * 12.4, 6.0, 11.5, .30 + .40 * hit, .08); } for (int i = 1; i >= 0; --i) { const d hit = pulse (i * .16); layer (0, 6.4 + 5.0 * i, 13 + 9.6 * i, .46 + .54 * hit, .12 + .2 * hit); } }
    if (k == 457) for (int i = 2; i >= 0; --i) { const d on = sm (cl (3.6 * std::pow (.5 + .5 * wave (u, 2), .8) - i)); layer (0, 7.4 + 5.6 * i, 9.5 + 7.0 * i, .24 + .76 * on, .08 + .24 * on); }
    if (k == 458) for (int i = 2; i >= 0; --i) { const d hit = pulse (i * .16), h = (9.5 + 7.0 * i) * (.90 + .12 * hit); layer (0, 7.4 + 5.6 * i, h, .55 + .45 * hit, .14); }
}
inline void one (G& g, int k, const S& under, bool volume, float x, float y, d u, float size) { const C c = hue (volume ? 1 : 0); const auto draw = [&] (Pen p) { k < 439 ? any (p, k, u) : next (p, k, u); }; say (g, S (k), x - 84, y - 50, 15.0f, W (0.55f), J::centred); draw (Pen { g, { x, y }, size, W (.95f), violet(), 1 }); const auto f = stitch::light (22.0f); const float w = textWidth (under, f), a = x - (w + 42) * 0.5f, yy = y + 28 * size; draw (Pen { g, { a + 15, yy }, .82, W (.95f), violet(), 1 }); say (g, under, a + 42, yy, 22, c, J::centredLeft, true); }
inline void sheet (G& g, bool volume, d u)   // 760 x 1200
{
    const S name = volume ? "Volume" : "Time"; say (g, "Liked", 28, 34, 24, W (0.95f), J::centredLeft, true); one (g, volume ? 401 : 389, name, volume, 380, 120, u, 2.8f); g.setColour (W (0.10f)); g.fillRect (R (28, 236, 704, 1)); say (g, volume ? "More like 401" : "More like 389", 28, 272, 24, W (0.95f), J::centredLeft, true);
    for (int i = 0; i < 10; ++i) one (g, (volume ? 449 : 439) + i, name, volume, 190 + 380.0f * (float) (i % 2), 362 + 182.0f * (float) (i / 2), u, 3.0f);
}
inline void pair (G& g, int a, int b, const S& what, float x, float y, d u, bool large)
{
    const auto draw = [&] (Pen p, int k) { k < 439 ? any (p, k, u) : next (p, k, u); }; say (g, S (a) + " and " + S (b) + what, x, y - (large ? 74 : 40), 14, W (.55f), J::centredLeft);
    if (large) { draw (Pen { g, { x + 62, y }, 3.1, W (.95f), violet(), 1 }, a); draw (Pen { g, { x + 222, y }, 3.1, W (.95f), violet(), 1 }, b); y += 82; }
    draw (Pen { g, { x + 17, y }, 1.08, W (.95f), violet(), 1 }, a); say (g, "Time", x + 46, y, 27, hue (0), J::centredLeft, true); Path q; q.startNewSubPath (x + 116, y - 4); q.lineTo (x + 120, y); q.lineTo (x + 116, y + 4); g.setColour (W (.35f)); g.strokePath (q, juce::PathStrokeType (1.4f)); draw (Pen { g, { x + 150, y }, .92, W (.95f), violet(), 1 }, b); say (g, "Volume", x + 178, y, 20, hue (1).withMultipliedAlpha (.85f), J::centredLeft, true);
}
inline void pairs (G& g, d u)   // 760 x 720
{
    pair (g, 389, 401, "", 50, 100, u, true); pair (g, 459, 460, ", upside down", 420, 100, u, true); g.setColour (W (0.10f)); g.fillRect (R (28, 232, 704, 1));
    static const std::pair<int, int> more_[] { { 439, 449 }, { 440, 450 }, { 442, 457 }, { 444, 451 }, { 445, 455 }, { 446, 454 }, { 447, 452 }, { 448, 456 } }; for (int i = 0; i < 8; ++i) pair (g, more_[i].first, more_[i].second, "", 50 + 370.0f * (float) (i % 2), 304 + 112.0f * (float) (i / 2), u, false);
}
inline void make (const juce::File& dir, const S& part)
{
    if (part.contains ("gifs")) { gif (dir, "Pairs of Time and Volume", 760, 700, [] (G& g, double u) { pairs (g, u); }); gif (dir, "439 to 448 Time like 389", 760, 1200, [] (G& g, double u) { sheet (g, false, u); }); gif (dir, "449 to 458 Volume like 401", 760, 1200, [] (G& g, double u) { sheet (g, true, u); }); }
    if (part.contains ("check")) for (double u : { 0.12, 0.40 }) still (dir, "check " + S (u, 2), 2280, 1200, [&] (G& g) { g.fillAll (juce::Colours::black); sheet (g, false, u); { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (760, 0)); sheet (g, true, u); } G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (1520, 0)); pairs (g, u); }, 0.8f);
}
}
