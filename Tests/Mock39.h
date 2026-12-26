#pragma once
// Mock-ups for v26, part sixteen (27 December, 00:44): "make more mock ups of 481 with more angular shapes like the volume mock ups": Time 485 to 496, 447's light, six rows, the tallest at the left.
#include "Mock38.h"
namespace mock39
{
using namespace mock38;
inline void angular (const Pen& p, int k, d u)
{
    const C c = hue (0), white = W (.95f); const int n = 6; const auto X = [] (int i) { return -14.0 + 5.9 * i; }; const auto H = [&] (int i) { return 22.5 - 3.1 * i; };
    const auto hitOf = [&] (int i) { return std::pow (.5 + .5 * std::cos (TAU * (u * 2 - i * .13)), 3.0); };
    const auto coat = [&] (const Path& o, int i, d h, d gap = 1.0) { const d hit = hitOf (i); hole (p, o, gap); pour (p, o, c.interpolatedWith (white, (float) (.65 * hit)), 11 - h, .36 + .64 * hit, 11, .09 + .22 * hit); };
    const auto each = [&] (auto make_, d gap = 1.0) { for (int i = n - 1; i >= 0; --i) { const d h = H (i) * (.95 + .06 * hitOf (i)); coat (make_ (i, X (i), h), i, h, gap); } };   // (the tallest in front)
    if (k == 485) each ([&] (int i, d x, d h) { const d w = 6.4 - .35 * i; return poly (p, { pt (x - w + 1, 11), pt (x, 11 - h), pt (x + w, 11) }); });
    if (k == 486) each ([&] (int i, d x, d h) { const d w = 10.2 - .7 * i; return poly (p, { pt (x - 4, 11), pt (x - 4, 11 - h), pt (x - 4 + w, 11) }); });
    if (k == 487) each ([&] (int, d x, d h) { return poly (p, { pt (x - 3.9, 11), pt (x + 1.2, 11 - h), pt (x + 1.2, 11) }); }, .3);
    if (k == 488) each ([&] (int i, d x, d h) { const d w = 5.6 - .3 * i; return poly (p, { pt (x - w + 1, 11), pt (x - w * .28, 11 - h), pt (x + w * .28, 11 - h), pt (x + w, 11) }); });
    if (k == 489) for (int i = 0; i < n; ++i) { const d h = H (i) * (.95 + .06 * hitOf (i)), hit = hitOf (i); const auto a = p.at (X (i) - 2.35, 11 - h); Path o; o.addRoundedRectangle (a.x, a.y, (float) (4.7 * p.s), (float) (h * p.s), (float) (1.2 * p.s)); pour (p, o, c.interpolatedWith (white, (float) (.65 * hit)), 11 - h, .42 + .58 * hit, 11, .12 + .22 * hit); }
    if (k == 490) for (int i = 0; i < n; ++i) { const d h = H (i) + .6, h2 = h - 2.6, x = X (i), hit = hitOf (i); const auto o = poly (p, { pt (x - 2.45, 11), pt (x - 2.45, 11 - h), pt (x + 2.45, 11 - h2), pt (x + 2.45, 11) }); pour (p, o, c.interpolatedWith (white, (float) (.65 * hit)), 11 - h, .42 + .58 * hit, 11, .12 + .22 * hit); }
    if (k == 491) for (int i = 0; i < n; ++i) { const d h = H (i), x = X (i) - 1.6, hit = hitOf (i), l = h * .20; const auto o = poly (p, { pt (x - 2.3, 11), pt (x - 2.3 + l, 11 - h), pt (x + 2.3 + l, 11 - h), pt (x + 2.3, 11) }); pour (p, o, c.interpolatedWith (white, (float) (.65 * hit)), 11 - h, .42 + .58 * hit, 11, .12 + .22 * hit); }
    if (k == 492) for (int i = n - 1; i >= 0; --i) { const d h = H (i), x = X (i), w = 6.4 - .35 * i, hit = hitOf (i); hole (p, poly (p, { pt (x - w + 1, 11), pt (x, 11 - h), pt (x + w, 11) }), 1.0); fill (p, poly (p, { pt (x - w + 1, 11), pt (x, 11 - h), pt (x + .6, 11) }), c.interpolatedWith (white, (float) (.65 * hit)), .55 + .45 * hit); fill (p, poly (p, { pt (x + .6, 11), pt (x, 11 - h), pt (x + w, 11) }), c, .24 + .12 * hit); }
    if (k == 493) for (int i = 0; i < n; ++i) { const d h = H (i), x = X (i), hit = hitOf (i); const auto o = poly (p, { pt (x - 2.45, 11), pt (x - 2.45, 11 - h + 2.6), pt (x - .8, 11 - h), pt (x + .8, 11 - h), pt (x + 2.45, 11 - h + 2.6), pt (x + 2.45, 11) }); pour (p, o, c.interpolatedWith (white, (float) (.65 * hit)), 11 - h, .42 + .58 * hit, 11, .12 + .22 * hit); }
    if (k == 494) { const P top = pt (-12.5, -12); for (int i = 0; i < n; ++i) { const auto edge = [&] (d q) { const d v = q / n; return pt (mix (-12.5, 19.5, std::pow (v, .92)), mix (-12, 11, std::pow (v, .92))); }; const auto foot = [&] (d q) { return mix (-18.5, 19.5, q / n); }; const d hit = hitOf (i); const P a = edge (i + (i ? .13 : 0)), b = edge (i + .87); const auto o = poly (p, { pt (foot (i + (i ? .13 : 0)), 11), a, b, pt (foot (i + .87), 11) }); pour (p, o, c.interpolatedWith (white, (float) (.65 * hit)), a.y, .42 + .58 * hit, 11, .12 + .22 * hit); } juce::ignoreUnused (top); }
    if (k == 495) for (int i = n - 1; i >= 0; --i) { const d h = H (i), x = X (i), w = 6.2 - .35 * i, hit = hitOf (i); const auto o = poly (p, { pt (x - w + 1, 11), pt (x, 11 - h), pt (x + w, 11) }); hole (p, o, .9); fill (p, o, c, .10 + .20 * hit); p.g.setColour (c.interpolatedWith (white, (float) (.65 * hit)).withMultipliedAlpha ((float) (.50 + .50 * hit))); p.g.strokePath (o, juce::PathStrokeType ((float) (1.5 * p.s), juce::PathStrokeType::mitered)); }
    if (k == 496) each ([&] (int i, d x, d h) { const d w = 6.6 - .4 * i; return poly (p, { pt (x - w * .55, 11), pt (x - w * .75, 11 - h), pt (x + w, 11) }); });
}
// 497 to 506: the depth of 473, 474 and 476 (layers over each other, a shadow between), for Time: the tallest behind, at the left.
inline void deep (const Pen& p, int k, d u)
{
    const C c = hue (0), white = W (.95f); const auto hitAt_ = [&] (d late, d sharp = 2) { return std::pow (.5 + .5 * std::cos (TAU * (u * 2 - late)), sharp); };
    const auto coat = [&] (const Path& o, d h, d hit, bool bright, d gap = 1.3) { hole (p, o, gap); const C ink = bright ? c.interpolatedWith (white, (float) (.62 * hit)) : c; pour (p, o, ink, 11 - h, .40 + .60 * hit, 11, .08 + .16 * hit); };
    const auto at_ = [] (int i, int n) { const d v = (d) i / (n - 1); return Layer { mix (13.2, -6.2, v), mix (4.6, 13.4, v), mix (6.0, 23.0, v) }; };   // i: from the front
    const auto stack = [&] (int n, bool bright, d gap, auto make_) { for (int i = n - 1; i >= 0; --i) { const auto l = at_ (i, n); coat (make_ (l), l.h, hitAt_ ((n - 1 - i) * .12, bright ? 3 : 2), bright, gap); } };
    const auto spike = [&] (const Layer& l) { return peak (p, l, -.10); }; const auto cutBlock = [&] (const Layer& l) { const d q = l.w * .38; return poly (p, { pt (l.x - l.w, 11), pt (l.x - l.w, 11 - l.h * .52), pt (l.x - q, 11 - l.h), pt (l.x + q, 11 - l.h), pt (l.x + l.w, 11 - l.h * .52), pt (l.x + l.w, 11) }); };
    const auto arcs = [&] (int n, bool bright) { for (int i = n - 1; i >= 0; --i) { const d r = mix (6.4, 23.4, (d) i / (n - 1)), x = 16.5; Path o; o.startNewSubPath (p.at (x, 11)); for (int q = 0; q <= 40; ++q) { const d a = PI + PI / 2 * q / 40; o.lineTo (p.at (x + 1.42 * r * std::cos (a), 11 + r * std::sin (a))); } o.closeSubPath(); coat (o, r, hitAt_ ((n - 1 - i) * .12, bright ? 3 : 2), bright, 1.1); } };
    if (k == 497) stack (5, false, 1.3, spike); if (k == 498) stack (4, false, 1.4, cutBlock); if (k == 499) arcs (5, false);
    if (k == 500) stack (5, false, 1.3, [&] (const Layer& l) { return poly (p, { pt (l.x - l.w, 11), pt (l.x - l.w * .42, 11 - l.h), pt (l.x + l.w * .42, 11 - l.h), pt (l.x + l.w, 11) }); });
    if (k == 501) for (int i = 0; i < 5; ++i) { const d x = -18 + 7.0 * i, h = 20.5 - 4.0 * i, hit = hitAt_ (i * .14, 3), dx = 2.6, dy = 2.4; const auto face = poly (p, { pt (x, 11), pt (x, 11 - h), pt (x + 5.6, 11 - h), pt (x + 5.6, 11) }), top = poly (p, { pt (x, 11 - h), pt (x + dx, 11 - h - dy), pt (x + 5.6 + dx, 11 - h - dy), pt (x + 5.6, 11 - h) }), side = poly (p, { pt (x + 5.6, 11), pt (x + 5.6, 11 - h), pt (x + 5.6 + dx, 11 - h - dy), pt (x + 5.6 + dx, 11 - dy) }); juce::ignoreUnused (side); pour (p, face, c, 11 - h, .50 + .35 * hit, 11, .10); fill (p, side, c, .16 + .10 * hit); fill (p, top, c.interpolatedWith (white, (float) (.25 + .60 * hit)), .95); }
    if (k == 502) stack (5, false, 1.3, [&] (const Layer& l) { return hill (p, l.x, 11, l.w, l.h, true); });
    if (k == 503) { const int n = 6; for (int i = 0; i < n; ++i) { const d x0 = -19 + 6.3 * i, x1 = x0 + 6.3, h0 = 23 - 3.4 * i, h1 = h0 - 3.4, hit = hitAt_ (i * .13, 3); const bool lit = i % 2 == 0; const auto o = poly (p, { pt (x0, 11 + (lit ? 0 : 1.6)), pt (x0, 11 - h0), pt (x1, 11 - h1 + (lit ? 1.6 : 0) - (lit ? 0 : 0)), pt (x1, 11 + (lit ? 1.6 : 0)) }); pour (p, o, c.interpolatedWith (white, (float) (.60 * hit)), 11 - h0, lit ? .70 + .30 * hit : .34 + .40 * hit, 12, lit ? .26 : .10); } }
    if (k == 504) stack (5, true, 1.3, spike); if (k == 505) stack (4, true, 1.4, cutBlock); if (k == 506) arcs (5, true);
}
inline void any3 (const Pen& p, int k, d u) { if (k < 485) any2 (p, k, u); else if (k < 497) angular (p, k, u); else deep (p, k, u); }
inline void single (G& g, int k, float x, float y, d u, float size) { say (g, S (k), x - 84, y - 50, 15.0f, W (0.55f), J::centred); any3 (Pen { g, { x, y }, size, W (.95f), violet(), 1 }, k, u); const auto f = stitch::light (22.0f); const float w = textWidth ("Time", f), a = x - (w + 42) * 0.5f, yy = y + 28 * size; any3 (Pen { g, { a + 15, yy }, .82, W (.95f), violet(), 1 }, k, u); say (g, "Time", a + 42, yy, 22, hue (0), J::centredLeft, true); }
inline void two (G& g, int a, int b, float x, float y, d u) { say (g, S (a) + " and " + S (b), x, y - 38, 14, W (.55f), J::centredLeft); any3 (Pen { g, { x + 17, y }, 1.08, W (.95f), violet(), 1 }, a, u); say (g, "Time", x + 46, y, 27, hue (0), J::centredLeft, true); Path q; q.startNewSubPath (x + 116, y - 4); q.lineTo (x + 120, y); q.lineTo (x + 116, y + 4); g.setColour (W (.35f)); g.strokePath (q, juce::PathStrokeType (1.4f)); any3 (Pen { g, { x + 150, y }, .92, W (.95f), violet(), 1 }, b, u); say (g, "Volume", x + 178, y, 20, hue (1).withMultipliedAlpha (.85f), J::centredLeft, true); }
inline void sheet (G& g, d u)
{
    say (g, "Liked", 28, 34, 24, W (0.95f), J::centredLeft, true); single (g, 481, 380, 120, u, 2.8f); g.setColour (W (0.10f)); g.fillRect (R (28, 236, 704, 1)); say (g, "481, angular", 28, 272, 24, W (0.95f), J::centredLeft, true); for (int i = 0; i < 12; ++i) single (g, 485 + i, 190 + 380.0f * (float) (i % 2), 362 + 182.0f * (float) (i / 2), u, 3.0f);
}
inline void sheet3 (G& g, d u)
{
    say (g, "Liked", 28, 34, 24, W (0.95f), J::centredLeft, true); for (int i = 0; i < 3; ++i) { const int k[] { 473, 474, 476 }; const float x = 144 + 236.0f * (float) i; say (g, S (k[i]), x - 74, 70, 15.0f, W (0.55f), J::centred); any3 (Pen { g, { x, 118 }, 2.8, W (.95f), violet(), 1 }, k[i], u); } g.setColour (W (0.10f)); g.fillRect (R (28, 186, 704, 1)); say (g, "Time with that depth", 28, 222, 24, W (0.95f), J::centredLeft, true); for (int i = 0; i < 10; ++i) single (g, 497 + i, 190 + 380.0f * (float) (i % 2), 312 + 182.0f * (float) (i / 2), u, 3.0f);
}
inline void pairs (G& g, d u) { static const std::pair<int, int> all[] { { 485, 461 }, { 488, 465 }, { 490, 466 }, { 492, 469 }, { 493, 474 }, { 495, 479 }, { 497, 473 }, { 498, 474 }, { 499, 476 }, { 504, 473 }, { 506, 476 } }; for (int i = 0; i < 11; ++i) two (g, all[i].first, all[i].second, 50 + 370.0f * (float) (i % 2), 76 + 112.0f * (float) (i / 2), u); }
inline void make (const juce::File& dir, const S& part)
{
    if (part.contains ("gifs")) { gif (dir, "485 to 496 Time angular", 760, 1370, [] (G& g, double u) { sheet (g, u); }); gif (dir, "497 to 506 Time with depth", 760, 1150, [] (G& g, double u) { sheet3 (g, u); }); gif (dir, "Time and Volume angular pairs", 760, 700, [] (G& g, double u) { pairs (g, u); }); }
    if (part.contains ("check")) still (dir, "check", 2280, 1370, [&] (G& g) { g.fillAll (juce::Colours::black); sheet (g, .12); G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (760, 0)); sheet3 (g, .12); g.addTransform (juce::AffineTransform::translation (760, 0)); pairs (g, .12); }, 0.8f);
}
}
