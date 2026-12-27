#pragma once
// Mock-ups for v26, part ten (26 December, 23:54, his screenshot of Triad Time's two names: "can we make icons for this actually"): Time 385 to 396, Volume 397 to 408,
// in the two lines' own colours; under each the icon as small as in the header, beside its name.
#include "Mock32.h"
namespace mock33
{
using namespace mock32;
inline void page (const Pen& p, int k, d u)
{
    const bool time = k < 397; const C c = hue (time ? 0 : 1), white = W (.95f); const auto t = tinted (p, c); const auto bright = c.brighter (.35f); const auto swell = [&] (int times = 2, d late = 0) { return .5 + .5 * wave (u, times, late); };
    const auto sail = [&] (d x0, d x1, d base, d h, d low, d high, C col) { sweep (p, shape (p, { pt (x0, base), pt (x1, base - h), pt (x1, base) }), pt (x0, 0), col.withMultipliedAlpha ((float) low), pt (x1, 0), col.withMultipliedAlpha ((float) high)); };
    // ---- Time ----
    if (k == 385) { const d h = 21 * (.86 + .14 * wave (u, 2, -.125)); sail (-18, 18, 11, h, .06, 1, c); const d at_ = fr (u * 2) * 1.4 - .2; if (at_ > 0 && at_ < 1) ball (p, mix (-18, 18, at_), 11 - h * at_, 2.6, white, cl (at_ * 8) * cl ((1 - at_) * 8)); }
    if (k == 386) { const d a = -PI / 2 + TAU * u; t.ring (0, 0, 11.6, 2.6); fill (p, pie (p, 0, 0, 8.6, a - 1.5, a), c, .38); p.line ({ pt (0, 0), pt (7.8 * std::cos (a), 7.8 * std::sin (a)) }, 2.6, 1); }
    if (k == 387) { mound (p, 0, 11, 18, 22, c, .95, .12); const d x = mix (-19, 19, fr (u * 2)); const d a = cl (fr (u * 2) / .08) * cl ((1 - fr (u * 2)) / .08); p.line ({ pt (x, -13), pt (x, 12) }, 2.2, a); }
    if (k == 388) { const d v = sm (cl (fr (u) / .85)), gone = cl ((1 - fr (u)) / .10); const auto low = hill (p, 0, 12, 11, 12.4, true), up = hill (p, 0, -12, 11, -12.4, true); fill (p, low, c, .26); fill (p, up, c, .26); { G::ScopedSaveState keep (p.g); p.g.reduceClipRegion (R (p.at (-14, mix (-12, .4, v)), p.at (14, .4)).toNearestInt()); fill (p, up, c, 1); } { G::ScopedSaveState keep (p.g); p.g.reduceClipRegion (R (p.at (-14, mix (12, 1.5, v)), p.at (14, 12.5)).toNearestInt()); fill (p, low, c, gone); } for (int s : { -1, 1 }) t.line ({ pt (-11.5, 12.6 * s), pt (11.5, 12.6 * s) }, 2.0); }
    if (k == 389) for (int i = 0; i < 4; ++i) { const d q = fr (u * 2) + i, x = 13.5 - 8.4 * (i + .0), a = std::pow (.52, i) * 1.0; juce::ignoreUnused (q); const d hit = std::pow (.5 + .5 * std::cos (TAU * (u * 2 - i * .17)), 5.0); const d h = (22 - 3.4 * i) * (.90 + .12 * hit); cut (p, x, 11.6, 8.0 - .8 * i, h + .9); mound (p, x, 11, 7.4 - .8 * i, h, c, a * .9 + .3 * hit, .10 * a); }
    if (k == 390) { p.g.setGradientFill (lightAt (p, c, fr (u * 2) * 1.6 - .3, .82, .45)); p.g.fillPath (ribbon (p, { 0, 6.6 }, true)); }
    if (k == 391) { const d a = .62 * wave (u, 2); const P o = pt (0, 12), q = pt (24 * std::sin (a), 12 - 24 * std::cos (a)), m = pt (15 * std::sin (a), 12 - 15 * std::cos (a)); for (int i = 1; i <= 5; ++i) { const d b = .62 * wave (u, 2, i * .022); t.line ({ o, pt (24 * std::sin (b), 12 - 24 * std::cos (b)) }, 2.2, .24 / i); } t.line ({ o, q }, 2.6); ball (p, m.x, m.y, 4.4, white); t.line ({ pt (-9, 12.4), pt (9, 12.4) }, 2.6); }
    if (k == 392) for (int i = 0; i < 3; ++i) { const d hit = std::pow (.5 + .5 * std::cos (TAU * (u * 2 - (2 - i) * .2)), 2.0), x = -13 + 11.5 * i - .8 * hit; fill (p, shape (p, { pt (x - 4.5, 0), pt (x + 6, -10), pt (x + 6, 10) }), c, .30 + .70 * hit); }
    if (k == 393) { static const P s[] { { -19, -10 }, { -8.5, -10 }, { -8.5, -2 }, { 1, -2 }, { 1, 5 }, { 10, 5 }, { 10, 11 }, { 19, 11 } }; Path o; for (int i = 0; i < 8; ++i) { const auto z = p.at (s[i].x, s[i].y); i ? o.lineTo (z) : o.startNewSubPath (z); } p.g.setColour (c); p.g.strokePath (o, juce::PathStrokeType ((float) (3.2 * p.s), juce::PathStrokeType::mitered, juce::PathStrokeType::rounded)); const d q = fr (u * 2) * o.getLength(); const auto z = o.getPointAlongPath ((float) q); const d a = cl (fr (u * 2) / .06) * cl ((1 - fr (u * 2)) / .06); p.g.setColour (white.withMultipliedAlpha ((float) a)); p.g.fillEllipse (R ((float) (7.6 * p.s), (float) (7.6 * p.s)).withCentre (z)); }
    if (k == 394) for (int i = 0; i < 12; ++i) { const d a = -PI / 2 + TAU * i / 12, late = fr (u * 1 - i / 12.0), lit_ = std::exp (-late * 5); ball (p, 11.4 * std::cos (a), 11.4 * std::sin (a), 1.6 + 1.5 * lit_, c.interpolatedWith (white, (float) (lit_ * .7)), .45 + .55 * lit_); }
    if (k == 395) { const d s = .5 - .5 * std::cos (TAU * u); t.look (-19, 19, 0, [&] (d x) { const d v = (x + 19) / 38, z = std::pow (v, mix (.55, 1.8, s)); return 11 * std::sin (TAU * 2.5 * z); }, 1, 2.0); }
    if (k == 396) { const d spin = -TAU * u; const d a0 = -PI / 2 + .55, a1 = a0 + TAU - 1.15; t.ring (0, .5, 11, 2.9, 1, a0, a1); const P e = pt (11 * std::cos (a0), .5 + 11 * std::sin (a0)); fill (p, shape (p, { pt (e.x - 6.4, e.y - 1.6), pt (e.x + 2.6, e.y - 6.2), pt (e.x + 2.2, e.y + 4.6) }), c); p.line ({ pt (0, .5), pt (6.6 * std::cos (spin - PI / 2), .5 + 6.6 * std::sin (spin - PI / 2)) }, 2.5, 1); p.line ({ pt (0, .5), pt (4.6, .5) }, 2.5, 1); }
    // ---- Volume ----
    if (k == 397) { const d h = 21 * (.86 + .14 * wave (u, 2, -.125)); sail (18, -18, 11, h, .06, 1, c); }
    if (k == 398) { const auto o = shape (p, { pt (-17, -4), pt (-11.5, -4), pt (-4, -10.5), pt (-4, 10.5), pt (-11.5, 4), pt (-17, 4) }); fill (p, o, c); trace (p, o, c, 2.0); for (int i = 0; i < 3; ++i) { const d hit = std::pow (.5 + .5 * std::cos (TAU * (u * 2 - i * .16)), 2.0); t.ring (-4, 0, 7.5 + 5.2 * i, 2.6, .28 + .72 * hit, -.66, .66); } }
    if (k == 399) { static const d h[] { 6, 11, 16.5, 22.5 }; const d v = 4.6 * std::pow (swell(), .8); for (int i = 0; i < 4; ++i) { const d on = sm (cl (v - i)); rod (p, -14.4 + 9.6 * i, 11.5 - h[i], 11.5, 6.0, c, .28 + .72 * on); } }
    if (k == 400) { const d h = 9 + 14 * swell(); mound (p, 0, 10, 16, h, c, 1, .15); p.line ({ pt (-19, 11.6), pt (19, 11.6) }, 2.2, .75); }
    if (k == 401) for (int i = 2; i >= 0; --i) { const d hit = std::pow (.5 + .5 * std::cos (TAU * (u * 2 - i * .16)), 2.0), w = 7.4 + 5.6 * i, h = 9.5 + 7.0 * i; cut (p, 0, 11.6, w + 1.3, h + 1.5); mound (p, 0, 11, w, h, c, .38 + .62 * hit, .12 + .2 * hit); }
    if (k == 402) t.look (-19, 19, 0, [&] (d x) { const d v = (x + 19) / 38; return 12 * std::pow (v, 1.15) * std::sin (x * .82 - TAU * u * 3); }, 1, 2.0);
    if (k == 403) for (int i = 0; i < 3; ++i) { const d x = -12 + 12 * i, y = 6.5 * wave (u, 1, i * .29 + .1); p.line ({ pt (x, -12), pt (x, 12) }, 2.4, .22); t.line ({ pt (x, y), pt (x, 12) }, 3.2, 1); block (p, x - 5.4, y - 3.4, 10.8, 6.8, juce::Colours::black, 1, 2.6); block (p, x - 4.6, y - 2.6, 9.2, 5.2, white, 1, 2.0); }
    if (k == 404) { const d a0 = PI * .75, v = .55 + .40 * wave (u, 1), a = a0 + 1.5 * PI * v; t.ring (0, 1.4, 11.8, 3.2, .26, a0, a0 + 1.5 * PI); t.ring (0, 1.4, 11.8, 3.2, 1, a0, a); p.line ({ pt (2.0 * std::cos (a), 1.4 + 2.0 * std::sin (a)), pt (6.8 * std::cos (a), 1.4 + 6.8 * std::sin (a)) }, 3.0, 1); }
    if (k == 405) for (int i = 0; i < 7; ++i) { const d h[] { 5, 10, 16, 23, 16, 10, 5 }, z = h[i] * (.80 + .26 * wave (u, 2, std::abs (i - 3) * .13)); rod (p, -18 + 6.0 * i, -z / 2, z / 2, 3.7, c, .65 + .35 * h[i] / 23); }
    if (k == 406) { static const d h[] { 8, 15, 22 }; for (int i = 0; i < 3; ++i) { const d hit = std::pow (.5 + .5 * std::cos (TAU * (u * 2 - i / 3.0)), 2.0); sail (-19 + 12.8 * i, -7.6 + 12.8 * i, 11, h[i] * (.90 + .10 * hit), .12, .55 + .45 * hit, c); } }
    if (k == 407) { const d q = fr (u * 2); for (int i = 0; i < 3; ++i) { const d v = fr (q + i / 3.0); t.ring (0, 0, mix (4.5, 13, v), 2.4, (1 - v) * sm (cl (v / .12))); } ball (p, 0, 0, 4.4 + 1.2 * std::pow (.5 + .5 * std::cos (TAU * 3 * q), 3.0), bright); }
    if (k == 408) { const d m = .55 + .45 * swell(); p.g.setGradientFill (along (p, c, .12, 1.0)); p.g.fillPath (ribbon (p, { 0, 11.5 * m })); }
}
inline void sheet (G& g, bool time, d u)   // 760 x 960: twelve, each large, and as small as in the header beside its name
{
    const S name = time ? "Time" : "Volume"; const int from = time ? 385 : 397; const C c = hue (time ? 0 : 1);
    for (int i = 0; i < 12; ++i)
    {
        const float x = 130 + 250.0f * (float) (i % 3), y = 92 + 236.0f * (float) (i / 3); say (g, S (from + i), x - 92, y - 58, 15.0f, W (0.55f), J::centred); page (Pen { g, { x, y }, 3.2, W (.95f), violet(), 1 }, from + i, u);
        const auto f = stitch::light (24.0f); const float w = textWidth (name, f), a = x - (w + 44) * 0.5f; page (Pen { g, { a + 16, y + 92 }, .86, W (.95f), violet(), 1 }, from + i, u); say (g, name, a + 44, y + 92, 24, c, J::centredLeft, true);
    }
}
inline void make (const juce::File& dir, const S& part)
{
    if (part.contains ("gifs")) { gif (dir, "385 to 396 Time", 760, 950, [] (G& g, double u) { sheet (g, true, u); }); gif (dir, "397 to 408 Volume", 760, 950, [] (G& g, double u) { sheet (g, false, u); }); }
    if (part.contains ("check")) for (double u : { 0.12, 0.58 }) still (dir, "check " + S (u, 2), 1520, 950, [&] (G& g) { g.fillAll (juce::Colours::black); sheet (g, true, u); G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (760, 0)); sheet (g, false, u); }, 1.0f);
}
}
