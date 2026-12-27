#pragma once
// Mock-ups for v26, part five (26 December, 22:33, his picks): LFO 140 in the bands' three colours and ten with points (171 to 180), Matrix 149 and 142 in the three
// colours and twenty more (181 to 200), the logo 164 with its middle white until the two others spread. What he likes stands at the top of every sheet.
#include "Mock27.h"
namespace mock28
{
using namespace mock27;
inline d turn (d u, int i, d sharp = 2.0) { return std::pow (.5 + .5 * std::cos (TAU * (u * 2 - i / 3.0)), sharp); }   // each of the three in turn, twice a round
// ---- LFO ----
inline void tri (const Pen& p, d x, d w, d base, d h, C c, d al, d low = 0.0) { juce::Path o; o.startNewSubPath (p.at (x, base)); o.lineTo (p.at (x + w, base - h)); o.lineTo (p.at (x + w, base)); o.closeSubPath(); p.g.setGradientFill (juce::ColourGradient (c.withMultipliedAlpha ((float) cl (low)), p.at (x, base), c.withMultipliedAlpha ((float) cl (al)), p.at (x + w, base - h), false)); p.g.fillPath (o); }
struct Three { d x[3], w, base, h[3], hit[3]; P foot (int i) const { return pt (x[i], base); } P peak (int i) const { return pt (x[i] + w, base - h[i]); } P corner (int i) const { return pt (x[i] + w, base); } P on (int i, d u) const { return foot (i) + (peak (i) - foot (i)) * (float) u; } };
inline Three three (d u, d step = 11, d grow = 5) { Three t; t.w = 16; t.base = 9; for (int i = 0; i < 3; ++i) { t.hit[i] = turn (u, i); t.x[i] = -19 + step * i; t.h[i] = 12 + grow * t.hit[i]; } return t; }
inline void saws (const Pen& p, const Three& t, d low = .45, d high = .95) { for (int i = 0; i < 3; ++i) tri (p, t.x[i], t.w, t.base, t.h[i], band (i), mix (low, high, t.hit[i])); }
inline void lfo (const Pen& p, int k, d u)
{
    const auto dot = [&] (P z, d r, C c, d al = 1) { tinted (p, c).dot (z.x, z.y, r, al); }; const C white = p.ink;
    if (k == 140) { saws (p, three (u), .55, 1.0); return; }
    if (k == 171) { const auto t = three (u); saws (p, t); for (int i = 0; i < 3; ++i) dot (t.peak (i), 2.0 + .9 * t.hit[i], white); }
    if (k == 172) { const auto t = three (u); saws (p, t); for (int i = 0; i < 3; ++i) { dot (t.peak (i), 2.0 + .7 * t.hit[i], white); dot (t.foot (i), 1.6, band (i).brighter (.3f)); } dot (t.corner (2), 1.6, band (2).brighter (.3f)); }
    if (k == 173) { const auto t = three (u, 11, 3); saws (p, t, .5, .9); const d q = fr (u * 2) * 3; const int i = juce::jmin (2, (int) q); const d v = q - i; for (int z = 7; z >= 0; --z) { const d s = v - z * .06; if (s > 0) dot (t.on (i, s), 2.6 * (1 - z / 9.0), white, z == 0 ? 1.0 : .35 * (1 - z / 8.0)); } }
    if (k == 174) { const auto t = three (u); saws (p, t); for (int i = 0; i < 3; ++i) { const auto z = t.peak (i); dot (z, 2.9 + .7 * t.hit[i], band (i).brighter (.35f)); dot (z, 1.5 + .4 * t.hit[i], juce::Colours::black); } }
    if (k == 175) { const auto t = three (u, 12, 5); for (int i = 0; i < 3; ++i) { tri (p, t.x[i], 12, t.base, t.h[i], band (i), .35 + .25 * t.hit[i], .05); const auto c = tinted (p, band (i).brighter (.15f)); c.line ({ t.foot (i), pt (t.x[i] + 12, t.base - t.h[i]), pt (t.x[i] + 12, t.base) }, 1.6, .95); } for (int i = 0; i < 3; ++i) dot (pt (t.x[i] + 12, t.base - t.h[i]), 2.1 + .5 * t.hit[i], white); dot (t.foot (0), 2.0, white); dot (pt (t.x[2] + 12, t.base), 2.0, white); }
    if (k == 176) { Three t = three (u, 12, 0); std::vector<P> q; for (int i = 0; i < 3; ++i) { t.h[i] = 15; tri (p, t.x[i], 12, t.base, 15, band (i), .55); q.push_back (t.foot (i)); q.push_back (pt (t.x[i] + 12, t.base - 15)); } q.push_back (pt (t.x[2] + 12, t.base)); const d go = fr (u * 2), in = cl (go / .06) * cl ((1 - go) / .06); const P z = along (q, go); const C c = band (juce::jlimit (0, 2, (int) ((z.x + 19) / 12))); dot (z, 4.4 * in, c.brighter (.3f), .35); dot (z, 2.7 * in, white); }
    if (k == 177) { const auto t = three (u, 11, 0); for (int i = 0; i < 3; ++i) { tri (p, t.x[i], t.w, t.base, 14, band (i), .5 + .3 * t.hit[i]); const d q = fr (u * 2 - i / 3.0 + .5), fall = std::abs (std::cos (q * PI)); dot (pt (t.x[i] + t.w, t.base - 14 * fall), 2.4, white); } }
    if (k == 178) { const auto t = three (u, 11, 2); saws (p, t, .4, .7); for (int i = 0; i < 3; ++i) for (int z = 0; z < 4; ++z) { const d hit = std::pow (.5 + .5 * std::cos (TAU * (u * 2 - (i + z / 4.0) / 3.0)), 6.0); const P q = t.on (i, .25 + .25 * z); dot (q, 1.1 + 1.3 * hit, white, .5 + .5 * hit); } }
    if (k == 179) { std::vector<std::function<void (G&)>> l; const auto t = three (u, 8.5, 4); for (int i = 0; i < 3; ++i) l.push_back ([=, &p] (G& g) { tri (Pen { g, p.c, p.s, p.ink, p.warm, p.t }, t.x[i] + 2.5, 16, t.base, t.h[i], band (i), .8); }); addLights (p.g, R ((float) (46 * p.s), (float) (30 * p.s)).withCentre (p.c), 2, l); for (int i = 0; i < 3; ++i) dot (pt (t.x[i] + 18.5, t.base - t.h[i]), 1.9 + .8 * t.hit[i], white); }
    if (k == 180) { const auto t = three (u, 12, 5); for (int i = 0; i < 3; ++i) { const P top = pt (t.x[i] + 12, t.base - t.h[i]), low = t.foot (i); tri (p, t.x[i], 12, t.base, t.h[i], band (i), .45, .06); const auto c = tinted (p, band (i).brighter (.1f)); c.line ({ low, top, pt (t.x[i] + 12, t.base) }, 1.5, .95); const P m = low + (top - low) * .5f; dot (m, 1.9, band (i).brighter (.1f)); dot (m, 1.0, juce::Colours::black); dot (top, 2.1, white); } }
}
// ---- Matrix ----
inline d way (d x) { return sm ((x + 14) / 26); }
struct Ribbon { d y = 0, wide = 3.6, x0 = -18, x1 = 18; };
inline juce::Path ribbon (const Pen& p, const Ribbon& r, bool round = false, std::function<d (d)> sway = {})
{
    juce::Path o; const int n = 48; const auto mid = [&] (d x) { return r.y * way (x) + (sway ? sway (x) : 0.0); }; const auto w = [&] (d x) { d v = r.wide * sm ((x + 18) / 30) + .45; if (round) { const d left = r.x1 - x; if (left < r.wide) v *= std::sqrt (juce::jmax (0.0, 1 - std::pow (1 - left / r.wide, 2.0))); } return v; };
    for (int q = 0; q <= n; ++q) { const d x = mix (r.x0, r.x1, (d) q / n); const P z = p.at (x, mid (x) - w (x)); q ? o.lineTo (z) : o.startNewSubPath (z); } for (int q = n; q >= 0; --q) { const d x = mix (r.x0, r.x1, (d) q / n); o.lineTo (p.at (x, mid (x) + w (x))); } o.closeSubPath(); return o;
}
inline juce::ColourGradient along (const Pen& p, C c, d a, d b, d x0 = -18, d x1 = 18) { return juce::ColourGradient (c.withMultipliedAlpha ((float) cl (a)), p.at (x0, 0), c.withMultipliedAlpha ((float) cl (b)), p.at (x1, 0), false); }
inline juce::ColourGradient lightAt (const Pen& p, C c, d where, d rest, d peak, d wide = .16) { auto g = along (p, c, 0, 0); g.clearColours(); for (int i = 0; i <= 14; ++i) { const d q = i / 14.0; g.addColour (q, c.withMultipliedAlpha ((float) cl (rest * (.25 + .75 * q) + peak * gau (q - where, wide)))); } return g; }
inline void matrix (const Pen& p, int k, d u)
{
    const C white = p.ink; const auto dot = [&] (P z, d r, C c, d al = 1) { tinted (p, c).dot (z.x, z.y, r, al); }; const auto wide = [&] (int i, d a = 3.6, d b = 1.2) { return a + b * wave (u, 2, i / 3.0); }; const d ys[] { -9.5, 0, 9.5 };
    const auto fill = [&] (const juce::Path& o, juce::ColourGradient z) { p.g.setGradientFill (z); p.g.fillPath (o); };
    // 142 in the bands' colours: a quiet line, its band's light through it, a ring that fills
    const auto line = [&] (int i, d at_, d w, C rest, d restAl, d lightW, bool ring_, d r = 3.0, C end = {}) { const auto f = [&, i] (d x) { return (i - 1) * 9.0 * sm ((x + 12) / 22); }; tinted (p, rest).fn (-12, 10, f, w, restAl); tinted (p, band (i)).lit (-12, 10, f, lightW, 1, at_, .2); const d hit = gau (at_ - 1, .18); if (ring_) { tinted (p, end.isTransparent() ? white : end).ring (14, (i - 1) * 9.0, r, 1.5, .75); dot (pt (14, (i - 1) * 9.0), r * .74 + .7 * hit, band (i), .12 + .88 * hit); } return hit; };
    if (k == 149) for (int i = 0; i < 3; ++i) fill (ribbon (p, { ys[i], wide (i) }), along (p, band (i), .15, .85));
    if (k == 141) for (int i = 0; i < 3; ++i) { const auto f = [&] (d x) { return (i - 1) * 9.0 * sm ((x + 12) / 22); }; const auto c = tinted (p, band (i)); const d at_ = fr (u * 2) * 1.5 - .1; c.fn (-12, 12, f, 1.9, .55); c.lit (-12, 12, f, 3.0, 1, at_, .18); c.dot (14.5, (i - 1) * 9.0, 2.6 + 1.3 * gau (at_ - 1, .16)); if (i == 1) p.dot (-15, 0, 3.4 + .8 * gau (at_, .15)); }
    if (k == 142) { for (int i = 0; i < 3; ++i) line (i, fr (u * 2 - i / 3.0) * 1.4 - .1, 1.6, white, .45, 2.9, true); p.dot (-15, 0, 3.2); }
    if (k == 181) for (int i = 0; i < 3; ++i) fill (ribbon (p, { ys[i], 3.8 }), lightAt (p, band (i), fr (u * 2 - i / 3.0) * 1.5 - .25, .38, .75));
    if (k == 182) for (int i = 0; i < 3; ++i) fill (ribbon (p, { ys[i], wide (i) }, true), along (p, band (i), .15, .95));
    if (k == 183) for (int i = 0; i < 3; ++i) fill (ribbon (p, { ys[i], 1.0 + 3.6 * turn (u, i, 1.4) }), along (p, band (i), .2, .95));
    if (k == 184) { for (int i = 0; i < 3; ++i) fill (ribbon (p, { ys[i], wide (i), -15, 18 }), along (p, band (i), .25, .9)); dot (pt (-15, 0), 3.0, white); }
    if (k == 185) for (int i = 0; i < 3; ++i) { const d at_ = fr (u * 2 - i / 3.0) * 1.5 - .25; fill (ribbon (p, { ys[i], 2.2, -18, 12 }), lightAt (p, band (i), at_, .4, .7)); tinted (p, band (i)).ring (15, ys[i], 3.2, 1.5, .95); dot (pt (15, ys[i]), 2.6, band (i), gau (at_ - .92, .16)); }
    if (k == 186) for (int i = 0; i < 3; ++i) fill (ribbon (p, { (i - 1) * 11.0, 2.7 + .8 * wave (u, 2, i / 3.0) }, true), along (p, band (i), .1, .95));
    if (k == 187) for (int i = 0; i < 3; ++i) fill (ribbon (p, { ys[i], 3.3 }, false, [&, i] (d x) { return 1.5 * sm ((x + 16) / 18) * std::sin ((x + 18) * .42 - TAU * u * 2 - i * .8); }), along (p, band (i), .15, .9));
    if (k == 188) { for (int i = 0; i < 3; ++i) fill (ribbon (p, { ys[i], wide (i) }), along (p, band (i), .95, .0, -16, 18)); dot (pt (-17, 0), 1.8, white); }
    if (k == 189) { std::vector<std::function<void (G&)>> l; for (int i = 0; i < 3; ++i) l.push_back ([=, &p] (G& g) { const Pen q { g, p.c, p.s, p.ink, p.warm, p.t }; g.setGradientFill (along (q, band (i), .8, .75)); g.fillPath (ribbon (q, { (i - 1) * 8.0, 4.8 + 1.0 * wave (u, 2, i / 3.0) })); }); addLights (p.g, R ((float) (44 * p.s), (float) (34 * p.s)).withCentre (p.c), 2, l); }
    if (k == 190) for (int i = 0; i < 3; ++i) { const auto o = ribbon (p, { ys[i], wide (i) }); fill (o, along (p, band (i), .02, .22)); p.g.setGradientFill (along (p, band (i).brighter (.15f), .35, 1.0)); p.g.strokePath (o, juce::PathStrokeType ((float) (1.1 * p.s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    if (k == 191) { for (int i = 0; i < 3; ++i) line (i, fr (u * 2) * 1.4 - .1, 1.6, white, .45, 2.9, true); p.dot (-15, 0, 3.2 + .7 * gau (fr (u * 2) * 1.4 - .1, .14)); }
    if (k == 192) { const d q = fr (u) * 3; for (int i = 0; i < 3; ++i) { const d at_ = q - i; line (i, at_ >= 0 && at_ <= 1.3 ? at_ * 1.25 - .1 : at_ < 0 && q < .3 && i == 2 ? (at_ + 3) * 1.25 - .1 : -9, 1.6, white, .45, 2.9, true); } p.dot (-15, 0, 3.2 + .7 * gau (fr (q) - .05, .1)); }
    if (k == 193) { for (int i = 0; i < 3; ++i) { const d hit = line (i, fr (u * 2 - i / 3.0) * 1.4 - .1, 1.7, band (i), .4, 3.0, false); dot (pt (14, (i - 1) * 9.0), 2.5 + 1.5 * hit, band (i)); } p.dot (-15, 0, 3.2); }
    if (k == 194) for (int i = 0; i < 3; ++i) { const auto f = [&] (d x) { return (i - 1) * 9.0 * sm ((x + 6) / 16); }; auto z = juce::ColourGradient (white, p.at (-12, 0), band (i), p.at (4, 0), false); juce::Path o; for (int q = 0; q <= 40; ++q) { const d x = -12 + 22.0 * q / 40; const P y = p.at (x, f (x)); q ? o.lineTo (y) : o.startNewSubPath (y); } p.g.setGradientFill (z); p.g.strokePath (o, juce::PathStrokeType ((float) (2.0 * p.s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); const d at_ = fr (u * 2) * 1.4 - .1; tinted (p, white).lit (-12, 10, f, 2.6, .85, at_, .13); tinted (p, band (i)).ring (14, (i - 1) * 9.0, 3.0, 1.6, .95); dot (pt (14, (i - 1) * 9.0), 2.4, band (i), gau (at_ - 1, .2)); if (i == 1) p.dot (-15, 0, 3.0); }
    if (k == 195) { for (int i = 0; i < 3; ++i) { const d at_ = fr (u * 2 - i / 3.0) * 1.4 - .1, hit = gau (at_ - 1.05, .25), y = (i - 1) * 9.5; const auto f = [&] (d x) { return y * sm ((x + 12) / 18); }; p.fn (-12, 6, f, 1.5, .4); tinted (p, band (i)).lit (-12, 6, f, 2.8, 1, at_, .2); const auto a = p.at (13, y + 3.2); p.g.setGradientFill (juce::ColourGradient (band (i), 0, a.y - (float) ((5 + 3 * hit) * p.s), band (i).withAlpha (.12f), 0, a.y, false)); p.g.fillPath (mountain (a.x, a.y, (float) (6.5 * p.s), (float) ((5 + 3 * hit) * p.s))); } p.dot (-15, 0, 3.0); }
    if (k == 196) { for (int i = 0; i < 3; ++i) line (i, fr (u * 2 - i / 3.0) * 1.4 - .1, 2.9, white, .30, 3.6, true, 3.4, band (i)); p.dot (-15, 0, 3.8); }
    if (k == 197) { for (int i = 0; i < 3; ++i) { const d y = (i - 1) * 9.0; for (int q = 0; q < 5; ++q) { const d v = fr (u * 2 + q / 5.0), x = mix (-11, 11, v); dot (pt (x, y * sm ((x + 12) / 22)), 1.5, band (i), cl (v / .15) * cl ((1 - v) / .15)); } p.ring (14, y, 3.0, 1.5, .75); dot (pt (14, y), 2.2, band (i), .35 + .5 * std::pow (.5 + .5 * std::cos (TAU * u * 10), 2.0)); } p.dot (-15, 0, 3.2); }
    if (k == 198) { for (int i = 0; i < 3; ++i) { const d at_ = fr (u * 2 - i / 3.0) * 1.5 - .25, hit = gau (at_ - .95, .16); fill (ribbon (p, { (i - 1) * 9.0, 1.7, -15, 11 }), lightAt (p, band (i), at_, .45, .7)); dot (pt (14.2, (i - 1) * 9.0), 3.6 + .5 * hit, band (i)); dot (pt (14.2, (i - 1) * 9.0), 2.0 * (1 - .75 * hit), juce::Colours::black); } dot (pt (-15, 0), 3.2, white); }
    if (k == 199) { static const int to[] { 1, 2, 0 }; std::vector<std::function<void (G&)>> l; for (int i = 0; i < 3; ++i) l.push_back ([=, &p] (G& g) { const Pen q { g, p.c, p.s, p.ink, p.warm, p.t }; const auto f = [=] (d x) { return mix ((i - 1) * 9.0, (to[i] - 1) * 9.0, sm ((x + 11) / 22)); }; tinted (q, band (i)).fn (-15, 15, f, 3.4, .5); tinted (q, band (i)).lit (-15, 15, f, 3.4, .6, fr (u * 2 - i / 3.0) * 1.5 - .25, .16); }); addLights (p.g, R ((float) (44 * p.s), (float) (30 * p.s)).withCentre (p.c), 2, l); for (int i = 0; i < 3; ++i) { dot (pt (-16, (i - 1) * 9.0), 2.6, band (i)); dot (pt (16, (to[i] - 1) * 9.0), 2.6, band (i)); } }
    if (k == 200) { const d open = .12 + .88 * sm (.5 - .5 * std::cos (TAU * u * 2)); for (int i = 0; i < 3; ++i) fill (ribbon (p, { (i - 1) * 9.8 * open, 1.4 + 2.6 * open }), juce::ColourGradient (white.withAlpha ((float) (.35 + .4 * (1 - open))), p.at (-18, 0), band (i).withAlpha (.9f), p.at (mix (14, 4, open), 0), false)); }
}
inline void put (G& g, bool isLfo, int k, float cx, float cy, d u, float size = 3.1f, const S& under = {})
{
    say (g, S (k), cx - 156, cy - 46, 14.0f, W (0.5f), J::centred); const auto draw = [&] (Pen p) { isLfo ? lfo (p, k, u) : matrix (p, k, u); }; draw (Pen { g, { cx, cy }, size, W (0.94f), violet().brighter (0.25f), 1 }); const S name = isLfo ? "LFO" : "Matrix";
    const float w = textWidth (name, stitch::body (16.0f, true)), a = cx - (w + 46) * 0.5f, y = cy + 92; draw (Pen { g, { a + 15, y }, 0.78, W (0.9f), violet().brighter (0.5f), 1 }); say (g, name, a + 40, y, 16.0f, violet().brighter (0.15f)); if (under.isNotEmpty()) say (g, under, cx, y + 30, 13.0f, W (0.62f), J::centred);
}
inline void sheet (G& g, bool isLfo, int from, d u)   // the liked ones at the top, ten under them
{
    say (g, "Liked mock-ups", 28, 34, 24, W (0.95f), J::centredLeft, true); float y = 122;
    if (isLfo) put (g, true, 140, 380, y, u, 3.1f, "Currently selected"); else { put (g, false, 149, 180, y, u, 2.9f, "Liked the most"); put (g, false, 142, 440, y, u, 2.5f, "In the bands' colours"); put (g, false, 141, 660, y, u, 2.2f); }
    g.setColour (W (0.10f)); g.fillRect (R (28, 262, 704, 1)); say (g, isLfo ? "With points" : from == 181 ? "More of 149" : "More of 142", 28, 296, 24, W (0.95f), J::centredLeft, true);
    for (int i = 0; i < 10; ++i) put (g, isLfo, from + i, 190 + 380.0f * (float) (i % 2), 382 + 205.0f * (float) (i / 2), u);
}
// ---- the logo: one white mound, then two more come out of it, to the left and to the right, and all take their colour ----
inline void mark164 (G& g, P c, float s, d u, float pixels)
{
    const d open = sm (cl ((u - .14) / .28)) * (1 - sm (cl ((u - .80) / .17))), tint = sm (cl ((u - .17) / .26)) * (1 - sm (cl ((u - .80) / .14))); const auto X = [&] (d x) { return c.x + (float) x * s; }; const auto Y = [&] (d y) { return c.y + (float) y * s; }; std::vector<std::function<void (G&)>> l;
    for (int i = 0; i < 3; ++i) l.push_back ([=] (G& q) { const C col = C (0xfff4f4f8).interpolatedWith (band (i), (float) (i == 1 ? tint : .55 + .45 * tint)); const d h = i == 1 ? 24 : mix (20, 17.5, open), al = i == 1 ? mix (.96, .86, tint) : .86 * std::pow (cl (open), 1.35); if (al < .01) return; q.setGradientFill (juce::ColourGradient (col.withAlpha ((float) al), 0, Y (11 - h), col.withAlpha ((float) (al * mix (.20, .10, tint))), 0, Y (11), false)); q.fillPath (mountain (X ((i - 1) * 9.6 * open), Y (11), (float) mix (10.4, 9.8, open) * s, (float) h * s)); });
    addLights (g, R (52 * s, 52 * s).withCentre (c), pixels, l);
}
inline void logoFrame (G& g, d u) { mark164 (g, { 300, 236 }, 8.2f, u, 1); const float w = textWidth ("Triad", stitch::light (34.0f)), a = 300 - (w + 74) * 0.5f; mark164 (g, { a + 28, 518 }, 1.5f, u, 2); say (g, "Triad", a + 74, 522, 34, W (0.95f), J::centredLeft, true); say (g, "164", 34, 32, 16, W (0.45f), J::centred); }
inline void make (const juce::File& dir, const S& part)
{
    if (part.contains ("logo")) gif (dir, "164 Logo, white first", 600, 600, [] (G& g, double u) { logoFrame (g, u); });
    if (part.contains ("gifs")) { gif (dir, "171 to 180 LFO with points", 760, 1330, [] (G& g, double u) { sheet (g, true, 171, u); }); gif (dir, "181 to 190 Matrix", 760, 1330, [] (G& g, double u) { sheet (g, false, 181, u); }); gif (dir, "191 to 200 Matrix", 760, 1330, [] (G& g, double u) { sheet (g, false, 191, u); }); gif (dir, "164 Logo, white first", 600, 600, [] (G& g, double u) { logoFrame (g, u); }); }
    if (part.contains ("check")) { for (double u : { 0.08, 0.3, 0.62 }) still (dir, "check " + S (u, 2), 2280, 1330, [&] (G& g) { g.fillAll (juce::Colours::black); for (int k = 0; k < 3; ++k) { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (760.0f * (float) k, 0)); sheet (g, k == 0, k == 0 ? 171 : k == 1 ? 181 : 191, u); } }, 1.0f); still (dir, "check logo", 1500, 300, [&] (G& g) { g.fillAll (juce::Colours::black); for (int i = 0; i < 5; ++i) { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (0.5f).translated (300.0f * (float) i, 0)); logoFrame (g, 0.06 + 0.1 * i); } }, 1.0f); }
}
}
