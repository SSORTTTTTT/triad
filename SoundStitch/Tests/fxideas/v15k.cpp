// V15 mockups, fourth round, second part: Glide, the ring modulations, MPE so that nobody takes it for Poly, Poly / Mono / Legato as he put them together, the header with the little figure coming out
#include "v15pen.h"
#include "../../Source/WordLight.h"
#include "../../Source/NightIcons.h"
namespace v15
{
using juce::Graphics;
void waveLook (Graphics&, std::vector<P>, float base, juce::Colour, d w, d light, bool middle);
void stitchTile (Graphics&, R, int, d), stitchLabel (int, juce::String&, juce::String&), folderTile (Graphics&, R, int, d, juce::String&, juce::String&), levelSign (const Pen&, int, int), loadedSign (const Pen&, int); int stitchKind (int); const char* levelName (int); const char* loadedName (int);
void zapTile (Graphics&, R, int, d, int mode), glide2 (const Pen&, int), tail (const Pen&, int, int); const char* zapName (int); const char* glide2Name (int); const char* tailName (int); const char* tailWord (int, int);   // (the fifth round, v15l.cpp)
namespace
{
const juce::Colour ground (0xff050506), dark (0xff070708); d hov (d t, d a, d b) { return sm (cl ((t - a) / .18)) * (1 - sm (cl ((t - b) / .2))); }
template <class F> void look (const Pen& p, d x0, d x1, d y0, F f, d al = 1, d w = 1.7, d light = 1, bool middle = true) { std::vector<P> v; for (int i = 0; i <= 110; ++i) { const d x = mix (x0, x1, i / 110.0); v.push_back (p.at (x, y0 - f (x))); } waveLook (p.g, v, p.at (0, y0).y, p.col (al), w * p.s, light, middle); }
// ---- Glide: a long way from one note to the next, nothing that looks like Legato's step ----
const char* const glideNames[] { "821, slides from low to high", "829, three lines slide", "A ball on a long slope", "A drop on its arc", "A finger over the strings", "The pitch climbs, defined", "A comet", "Steps, smoothed over", "From key to key", "A fan of lines", "Up the ramp", "A drop runs over to the next note" };
void glide (const Pen& p, int k)
{
    const d T = p.t, u = T < 0 ? .62 : sm (cl (fr (T / 1.5) * 1.5 / 1.05)), fade = T < 0 ? 1 : 1 - sm (cl ((fr (T / 1.5) * 1.5 - 1.25) / .25));
    switch (k)
    {
        case 1: p.line ({ { -18, 9 }, { 18, -9 } }, 2, .42); p.dot (-18, 9, 2.4, .6); p.dot (18, -9, 2.4, .6); { const d x = mix (-18, 18, u); p.line ({ { -18, 9 }, { (float) x, (float) (-x * .5) } }, 3, .95 * fade); p.dot (x, -x * .5, 4.4, fade); } break;
        case 2: p.ring (-14, 6, 5, 2, .6); p.ring (14, 6, 5, 2, .6); { juce::Path q; for (int i = 0; i <= 40; ++i) { const d an = PI * (1 - i / 40.0 * u); const P z = p.at (14 * cos (an), 6 - 17 * sin (an)); i ? q.lineTo (z) : q.startNewSubPath (z); } p.stroke (q, 2, .55 * fade); const d an = PI * (1 - u); p.dot (14 * cos (an), 6 - 17 * sin (an), 4, fade); } break;
        case 3: { const d x = mix (-15, 15, u); for (int i = -1; i <= 1; ++i) p.fn (-20, 20, [=] (d v) { return 7.5 * i + (i == 0 ? 3.0 : 1.6) * exp (-pow ((v - x) / 5.5, 2)) * fade; }, 1.6, i == 0 ? .95 : .55); p.dot (x, -.6, 4.6, fade); p.ring (x, -.6, 4.6 + 4 * fr (T < 0 ? .4 : T / .7), 1.4, .5 * (1 - fr (T < 0 ? .4 : T / .7)) * fade); break; }
        case 4: look (p, -20, 20, 0, [&] (d x) { const d v = (x + 20) / 40; return 9.5 * sin (TAU * (1.1 * v + 2.9 * v * v - (T < 0 ? 0 : T / 1.3))); }); break;
        case 5: { const d x = mix (-14, 15, u), y = mix (8, -8, u); for (int i = 0; i < 16; ++i) { const d b = i / 16.0; p.dot (x - 1.35 * i, y + .74 * i, 4.6 * (1 - b), (.9 * (1 - b)) * fade * (x - 1.35 * i > -21 ? 1 : 0)); } p.dot (x, y, 4.6, fade); break; }
        case 6: { juce::Path q; q.startNewSubPath (p.at (-20, 11)); for (int i = 0; i < 6; ++i) { q.lineTo (p.at (-20 + 6.67 * i, 11 - 3.7 * (i + 1))); q.lineTo (p.at (-20 + 6.67 * (i + 1), 11 - 3.7 * (i + 1))); } auto st = q; q.lineTo (p.at (20, 11)); q.closeSubPath(); p.g.setColour (p.col (.16)); p.g.fillPath (q); p.stroke (st, 1.3, .45); auto f = [] (d x) { return 11 - 22.2 * (x + 20) / 40 - 1.8; }; p.fn (-20, mix (-19.5, 20, T < 0 ? 1 : u), f, 3, .95 * fade); break; }
        case 7: for (int i = 0; i < 6; ++i) { const d g1 = gau (i / 5.0 - u, .12) * fade; const P z = p.at (-20 + 6.8 * i, -1); const R r (z.x, z.y, (float) (5.8 * p.s), (float) (13 * p.s)); p.g.setColour (p.col (.16 + .8 * g1)); p.g.fillRoundedRectangle (r, (float) (1.4 * p.s)); p.g.setColour (p.col (.65)); p.g.drawRoundedRectangle (r, (float) (1.4 * p.s), (float) (1.2 * p.s)); } p.ring (0, -3, 17, 2, .8 * fade, PI * 1.02, PI * (1.02 + .96 * u), 9); break;
        case 8: for (int i = 0; i < 7; ++i) { const d an = mix (0.10, 1.0, i / 6.0), on = T < 0 ? (i + 1) / 7.0 : gau (i / 6.0 - u, .22) * fade + .16; p.line ({ { -18, 11 }, P ((float) (-18 + 37 * cos (an * .95)), (float) (11 - 30 * sin (an * .82))) }, 2, cl (on)); } break;
        case 9: { juce::Path q; q.startNewSubPath (p.at (-20, 11)); q.lineTo (p.at (20, 11)); q.lineTo (p.at (20, -5)); q.quadraticTo (p.at (2, 10), p.at (-20, 11)); q.closeSubPath(); p.g.setColour (p.col (.24)); p.g.fillPath (q); p.stroke (q, 1.8, .9); const d v = u, x = mix (-16, 16, v), cy = pow (cl ((x + 20) / 40), 2.05) * 16; p.dot (x, 11 - cy - 4.4, 4.1, fade); break; }
        default: { const P A = p.at (-13, 6), B = p.at (13, -6); const d r1 = (1.6 + 4.6 * (1 - u)) * p.s, r2 = (1.6 + 4.6 * u) * p.s, an = atan2 (B.y - A.y, B.x - A.x); const P nn = pt (-sin (an), cos (an)); const float neck = (float) (mx (.6, 2.2 - 2.6 * sin (PI * u) * .6) * p.s); const P m = (A + B) * .5f; juce::Path q; q.startNewSubPath (A + nn * (float) r1); q.quadraticTo (m + nn * neck, B + nn * (float) r2); q.lineTo (B - nn * (float) r2); q.quadraticTo (m - nn * neck, A - nn * (float) r1); q.closeSubPath(); q.addEllipse (R ((float) (2 * r1), (float) (2 * r1)).withCentre (A)); q.addEllipse (R ((float) (2 * r2), (float) (2 * r2)).withCentre (B)); q.setUsingNonZeroWinding (true); p.g.setColour (p.col (.95 * fade)); p.g.fillPath (q); break; }
    }
}
// ---- Ring A x B, AM, A x |B| ----
const char* const ringNames[] { "844, bars", "849, dots", "Fine bars", "Bars with their outline", "Defined wave", "Defined wave in its outline", "A on top, B below, the result between", "B draws over A's bars", "Bars in the colors of A and B", "Fine dots, light runs through", "Bars from the middle, rounded", "Bars that light up as they rise" };
void rings (const Pen& p, int k, int i)
{
    const d T = p.t < 0 ? .12 : .12 + p.t / 2.4; auto B = [=] (d u) { return sin (TAU * (u - T)); }; auto env = [=] (d u) { const d b = B (u); return i == 0 ? b : i == 1 ? .56 + .44 * b : abs (b); }; auto A = [] (d u, d f = 7) { return sin (TAU * f * u); }; auto U = [] (d x) { return (x + 20) / 40; }; const auto red = v12::lit (v12::cA), blue = v12::lit (v12::cB); const float ink = p.ink.getFloatAlpha();
    auto bars = [&] (int n, d w, auto al, bool fill = true) { for (int q = 0; q < n; ++q) { const d u = (q + .5) / n, e = env (u), h = mx (.09, abs (e)), x = -20 + 40 * u; const d top = i == 0 ? (e > 0 ? -11 * h : 0) : i == 1 ? -10.5 * h : 10.5 - 21 * h, hh = i == 0 ? 11 * h : 21 * h; juce::ignoreUnused (fill); p.bar (x - w / 2, top, w, hh, al (u, e)); } }; auto outline = [&] (d w, d al) { if (i == 2) p.fn (-20, 20, [=] (d x) { return 10.5 - 21 * env (U (x)) - 1.6; }, w, al); else { p.fn (-20, 20, [=] (d x) { return -11 * env (U (x)) - (i == 1 ? 1 : 0); }, w, al); if (i == 1) p.fn (-20, 20, [=] (d x) { return 11 * env (U (x)) + 1; }, w, al); } };
    switch (k)
    {
        case 1: bars (19, 1.25, [] (d, d) { return .95; }); break;
        case 2: bars (9, 2.7, [] (d, d) { return .55; }); outline (1.9, 1); break;
        case 3: look (p, -20, 20, 0, [=] (d x) { return 11 * A (U (x), 6) * env (U (x)); }, 1, 1.4); break;
        case 4: look (p, -20, 20, 0, [=] (d x) { return 10 * A (U (x), 6) * env (U (x)); }, .9, 1.1, .9); for (int s = -1; s <= 1; s += 2) p.fn (-20, 20, [=] (d x) { return s * 11 * abs (env (U (x))) + (i == 0 ? 0 : 0); }, 1.7, 1); break;
        case 5: { for (int q = 0; q < 13; ++q) { const d u = (q + .5) / 13, x = -20 + 40 * u, ha = .7 + 2.5 * abs (A (u, 3.2)), hb = i == 2 ? .7 + 2.5 * abs (B (u)) : .7 + 2.5 * (.5 + .5 * B (u)), e = env (u), h = .7 + 5.0 * abs (e); auto put = [&] (juce::Colour own, d y, d hh, d w) { const P z = p.at (x - w / 2, y - hh); p.g.setColour (own); p.g.fillRoundedRectangle (z.x, z.y, (float) (w * p.s), (float) (2 * hh * p.s), (float) (w / 2 * p.s)); }; put (red.withAlpha (.8f * ink), -11, ha, 1.3); put (blue.withAlpha (.8f * ink), 11, hb, 1.3); if (i == 0) { const P z = p.at (x - .95, e > 0 ? -h : 0); p.g.setColour (p.col (1)); p.g.fillRoundedRectangle (z.x, z.y, (float) (1.9 * p.s), (float) (h * p.s), (float) (.95 * p.s)); } else put (p.col (1), 0, h, 1.9); } break; }
        case 6: { bars (11, 2.1, [&] (d u, d) { return .40 + .60 * gau (u - fr (T), .16) + .60 * gau (u - fr (T) + 1, .16); }); juce::Path q; for (int j = 0; j <= 80; ++j) { const d u = j / 80.0, y = i == 2 ? 10.5 - 21 * abs (B (u)) : i == 1 ? -10.5 * (.56 + .44 * B (u)) : -11 * B (u); const P z = p.at (-20 + 40 * u, y); j ? q.lineTo (z) : q.startNewSubPath (z); } p.g.setColour (blue.withAlpha (.95f * ink)); p.g.strokePath (q, juce::PathStrokeType ((float) (1.8 * p.s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); break; }
        case 7: for (int q = 0; q < 11; ++q) { const d u = (q + .5) / 11, e = env (u), h = mx (.09, abs (e)), x = -20 + 40 * u, w = 2.3; const auto col_ = red.interpolatedWith (blue, (float) (.5 + .5 * B (u))).withAlpha (.98f * ink); p.g.setColour (col_); const d top = i == 0 ? (e > 0 ? -11 * h : 0) : i == 1 ? -10.5 * h : 10.5 - 21 * h, hh = i == 0 ? 11 * h : 21 * h; const P z = p.at (x - w / 2, top); p.g.fillRoundedRectangle (z.x, z.y, (float) (w * p.s), (float) (hh * p.s), (float) (w / 2 * p.s)); } break;
        case 8: for (int a = 0; a < 17; ++a) for (int j = 0; j < 9; ++j) { const d u = (a + .5) / 17, e = env (u), y = (j - 4) / 4.0; const bool on = i == 0 ? (-y * e >= 0 && abs (y) <= abs (e) + .06) : i == 1 ? abs (y) <= e + .04 : (4 - (j - 4)) / 8.0 <= e + .05; const d run = p.t < 0 ? 1 : .55 + .45 * gau (fr (p.t / 1.3) * 1.5 - .25 - u, .18); p.dot (-19.2 + 2.4 * a, (j - 4) * 2.7, .98, on ? run : .13); } break;
        case 9: for (int q = 0; q < 8; ++q) { const d u = (q + .5) / 8, e = env (u), h = mx (.10, abs (e)), x = -20 + 40 * u; if (i == 0) { const d top = e > 0 ? -11 * h : -1.6; p.bar (x - 1.6, top, 3.2, 11 * h + 1.6, .95, 1.6); } else if (i == 1) p.bar (x - 1.6, -10.5 * h, 3.2, 21 * h, .95, 1.6); else { p.bar (x - 1.6, -11 * h, 3.2, 11 * h + 1.6, .95, 1.6); p.bar (x - 1.6, 2.6, 3.2, 7 * h, .26, 1.6); } } p.line ({ { -21, 0 }, { 21, 0 } }, 1.2, i == 1 ? .0 : .4); break;
        default: for (int q = 0; q < 11; ++q) { const d u = (q + .5) / 11, e = env (u), h = mx (.09, abs (e)), x = -20 + 40 * u, w = 2.4; const d top = i == 0 ? (e > 0 ? -11 * h : 0) : i == 1 ? -10.5 * h : 10.5 - 21 * h, hh = i == 0 ? 11 * h : 21 * h; const P z = p.at (x - w / 2, top); const float y0 = z.y, y1 = z.y + (float) (hh * p.s); const bool dn = i == 0 && e < 0; p.g.setGradientFill (juce::ColourGradient (p.col (dn ? .18 : .2 + .8 * h), 0, y0, p.col (dn ? .2 + .8 * h : i == 1 ? .2 + .8 * h : .18), 0, y1, false)); p.g.fillRoundedRectangle (z.x, z.y, (float) (w * p.s), (float) (hh * p.s), (float) (w / 2 * p.s)); } break;
    }
}
// ---- MPE: thin lines, more of them ----
const char* const mpeNames[] { "Thin lines that come together and cross", "Six thin lines, each bends alone", "Notes, a bend in each", "Four lines cross, a dot on each", "Out of each note its own bend", "They meet in one point and part" };
void mpe (const Pen& p, int k)
{
    const d T = p.t; auto own = [&] (int n) { return T < 0 ? sin (n * 2.4 + .8) : sin (TAU * (T / (1.5 + .23 * n) + .17 * n) + .8); }; const d go = T < 0 ? 1 : sm (cl (T / .5));
    switch (k)
    {
        case 1: for (int n = 0; n < 5; ++n) { const d y0 = -10 + 5 * n, y1 = (n % 2 ? 1 : -1) * (10 - 4.4 * n) * .9 + 1.6 * own (n); p.fn (-20, 20, [=] (d x) { const d u = (x + 20) / 40; return mix (y0, mix (y0, y1, go), sm (cl ((u - .22) / .62))); }, 1.35, .95 - .06 * n); } break;
        case 2: for (int n = 0; n < 6; ++n) { const d y0 = -10.5 + 4.2 * n, b = 3.4 * own (n) * go; p.fn (-20, 20, [=] (d x) { return y0 - b * exp (-pow ((x - (-8 + 5.5 * fr (n * .618) * 4)) / 7, 2)); }, 1.3, .95); } break;
        case 3: for (int n = 0; n < 3; ++n) { const d y = -8.4 + 8.4 * n, x0 = -20 + 5 * n, w = 30 - 3 * n; const P z = p.at (x0, y - 3.3); const R r (z.x, z.y, (float) (w * p.s), (float) (6.6 * p.s)); p.g.setColour (p.col (.16)); p.g.fillRoundedRectangle (r, (float) (1.5 * p.s)); p.g.setColour (p.col (.45)); p.g.drawRoundedRectangle (r, (float) (1.5 * p.s), (float) (1 * p.s)); p.fn (x0 + 1.5, x0 + w - 1.5, [=] (d x) { const d u = (x - x0) / w; return y - 2.3 * own (n) * go * sin (PI * mn (1, u * 1.2)) * sin (TAU * (.55 + .3 * n) * u + n); }, 1.4, 1); } break;
        case 4: for (int n = 0; n < 4; ++n) { const d y0 = -10 + 6.67 * n, y1 = 10 - 6.67 * ((n * 3 + 1) % 4) + 1.4 * own (n); auto f = [=] (d x) { const d u = (x + 18) / 34; return mix (y0, mix (y0, y1, go), sm (cl (u))); }; p.fn (-20, 16, f, 1.3, .85); p.dot (16.5, f (16.5), 2.2, 1); } break;
        case 5: for (int n = 0; n < 3; ++n) { const d y = -8.5 + 8.5 * n; p.bar (-20, y - 2.1, 13, 4.2, .9, 1.4); p.fn (-6, 20, [=] (d x) { const d u = (x + 6) / 26; return y - 5.4 * own (n) * go * sm (u); }, 1.4, .95); } break;
        default: for (int n = 0; n < 7; ++n) { const d y0 = -10.5 + 3.5 * n, y1 = -10.5 + 3.5 * ((n * 3 + 2) % 7) + 1.2 * own (n); p.fn (-20, 20, [=] (d x) { const d u = x / 20; return u < 0 ? mix (0, y0, pow (abs (u), 1.5 - .4 * (1 - go))) : mix (0, mix (y0, y1, go), pow (u, 1.5)); }, 1.15, .9); } p.dot (0, 0, 1.6 + .8 * (T < 0 ? 0 : .5 + .5 * sin (TAU * T / 1.2)), 1); break;
    }
}
// ---- Poly from 851, Mono as one line with the same light, Legato running by like notes (860) with the light in it ----
void voices (const Pen& p, int k, int i)
{
    if (i == 0) { signAgain (p, 5, 1, 0); return; } const d T = p.t; if (i == 1) { if (T < 0) { p.bar (-20, -2.3, 40, 4.6, .95); return; } p.bar (-20, -2.3, 40, 4.6, .34); const d lp = fr (T / 1.3); for (int q = 0; q < 40; ++q) { const d u = (q + .5) / 40, g1 = gau (u - lp * 1.6 + .2, .20); if (g1 > .04) p.bar (-20 + q, -2.3, 1.25, 4.6, g1, q == 0 || q == 39 ? .6 : 0); } return; }
    if (T < 0) { signAgain (p, 5, 1, 2); return; }
    juce::Graphics::ScopedSaveState keep (p.g); p.g.reduceClipRegion (R (p.at (-20.5, -13), p.at (20.5, 13)).toNearestInt()); const d speed = k == 1 ? 1.8 : 2.6, sh = T / speed * 40; auto f = [=] (d x) { const d v = fr ((x + sh + 22) / 40) * 40 - 20; return v < -2 ? 7.0 : v < 4 ? 7 - 14 * sm ((v + 2) / 6) : v < 14 ? -7.0 : -7 + 14 * sm ((v - 14) / 6); }; p.fn (-21, 21, f, 4.4, k == 1 ? .34 : .50); const d lp = fr (T / 1.3); p.lit (-21, 21, f, 4.4, 1, lp * 1.6 - .2, .20); if (k == 2) p.lit (-21, 21, f, 4.4, 1, fr (lp + .5) * 1.6 - .2, .12);
}
// ---- a tile with signs and words ----
template <class Draw> void signTile (Graphics& g, R b, std::vector<juce::String> words, int kind, d t, d secs, Draw draw)   // kind: 0 words under signs, 1 Tune to C under the first, 2 Glide, 3 MPE and Pitch bend
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const int n = (int) words.size(); const d t0 = .45, per = (secs - 1.0) / n; const auto f = v12::bf (24, true); const auto purple = v12::lit (v12::cC); const float iconY = b.getY() + (kind == 1 ? 40.0f : 46.0f), wordY = iconY + 48; float w[3], x[3], all = 0; for (int i = 0; i < n; ++i) { w[i] = juce::jmax (64.0f, v12::wordW (words[(size_t) i], f)); all += w[i]; }
    const float gap = kind >= 2 ? 30.0f : juce::jmin (56.0f, (b.getWidth() - 44 - all) / juce::jmax (1, n - 1)); float at = kind >= 2 ? b.getX() + 24 : b.getCentreX() - (all + gap * (n - 1)) / 2; for (int i = 0; i < n; ++i) { x[i] = at; at += w[i] + gap; }
    int chosen = 0; for (int i = 0; i < n; ++i) if (t >= t0 + per * i + per * .62 && kind != 2) chosen = i; if (kind == 3) chosen = t >= t0 + per * .62 ? 0 : -1; if (kind == 2) chosen = -1; d cx = b.getRight() - 40, cy = b.getBottom() + 4; auto go = [&] (d a0, d x1, d y1) { const d v = sm (cl ((t - a0) / .34)); cx = mix (cx, x1, v); cy = mix (cy, y1, v); };
    for (int i = 0; i < n; ++i)
    {
        const d in = t0 + per * i, tt = t - in, on = t < in ? 0 : t < in + per ? sm (cl (tt / .16)) : 1 - sm (cl ((t - in - per) / .2)), click = kind == 2 ? 99 : tt - per * .62; const bool mine = i == chosen; const auto rest = mine ? purple : v12::W (.55); const auto ink = rest.interpolatedWith (mine ? purple.brighter (.25f) : v12::W (.95), (float) on); const P c (x[i] + (kind < 2 ? w[i] / 2 : 32), iconY);
        draw (Pen { g, c, 1.42 * (1 + .07 * on), ink, purple, on > .02 && tt >= 0 ? tt : -1, on }, i); ss::ui::drawLitWordAt (g, R (x[i], wordY - 17, w[i], 34), words[(size_t) i], f, kind < 2 ? v12::M : v12::L, rest, purple, c.x < b.getCentreX() ? -1 : 1, (float) on, mx (0, tt), click >= 0 ? click : 99); if (kind == 1) go (in - .30, x[i] + w[i] + 10, wordY + 6); else go (in - .30, x[i] + w[i] * .5 + 6, wordY + 20);
    }
    if (kind == 1) { const float y = wordY + 34, xx = x[0] + w[0] / 2; const auto q = v12::W (chosen == 0 ? .62 : .28); v12::word (g, "Tune to C", R (120, 22).withCentre ({ xx - 9, y }), v12::bf (16, true), q, v12::M); juce::Path z; z.startNewSubPath (xx + 36, y - 3); z.lineTo (xx + 41, y + 2.5f); z.lineTo (xx + 46, y - 3); g.setColour (q); g.strokePath (z, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    if (kind == 2) { const d sx = x[0] + 124, sw = b.getRight() - 26 - sx; sliderAgain (g, sx, b.getY() + 48, sw, .34, "Time", "80 ms"); const auto f2 = v12::bf (20, true); const float wA = v12::wordW ("Always", f2); ss::ui::drawLitWordAt (g, R ((float) sx, wordY - 12, wA + 4, 30), "Always", f2, v12::L, purple, purple, 1, 0, 0, 99); ss::ui::drawLitWordAt (g, R ((float) sx + wA + 26, wordY - 12, 90, 30), "Legato", f2, v12::L, v12::W (.55), purple, 1, 0, 0, 99); }
    if (kind == 3) { const d sx = x[1] + w[1] + 26, sw = b.getRight() - 22 - sx; const bool on = chosen == 0; sliderAgain (g, sx, b.getY() + 60, sw, on ? .72 : .18, on ? "Each note" : "All notes", on ? "48 st" : juce::String::fromUTF8 ("\xc2\xb1" "2 st")); }
    go (secs - .5, b.getRight() - 40, b.getBottom() + 4); v12::cursor (g, cx, cy, .9);
}
// ---- the header: Sound Stitch's two beams move, the little figure comes out when the mouse is on the name ----
const char* const headNames[] { "The figure pops up to the right of the name", "The figure pops up on the left, the rest makes room", "The figure takes the place of the beams for a moment" };
void beams (Graphics& g, P c, d s, d t, d al = 1)   // light runs in along both beams, meets, and goes on as one
{
    if (al < .02) return; const bool layer = al < .995; if (layer) g.beginTransparencyLayer ((float) al); ss::ui::nightui::drawLogo (g, R ((float) (38 * s), (float) (38 * s)).withCentre (c)); const d q = fr (t / 2.2) * 2.2, u = cl (q / .75), out = cl ((q - .80) / .45), flash = exp (-pow ((q - .80) / .13, 2)); const auto white = juce::Colours::white, purple = v12::lit (v12::cC);
    for (int side = -1; side <= 1; side += 2) if (u < 1) for (int i = 0; i < 9; ++i) { const d v = u - .035 * i; if (v < 0) continue; const P z = c + pt (-17 * (1 - v) * s, side * 10.5 * (1 - v) * s); g.setColour ((side < 0 ? white : purple).withAlpha ((float) ((1 - i / 9.0) * .95 * sm (cl (v * 4))))); g.fillEllipse (R ((float) (3.2 * s * (1 - i / 12.0)), (float) (3.2 * s * (1 - i / 12.0))).withCentre (z)); }
    if (flash > .02) { const float r = (float) ((3 + 9 * flash) * s); juce::ColourGradient z (white.withAlpha ((float) (.9 * flash)), c, white.withAlpha (0.0f), c + P (r, 0), true); g.setGradientFill (z); g.fillEllipse (R (2 * r, 2 * r).withCentre (c)); }
    if (out > 0 && out < 1) for (int i = 0; i < 9; ++i) { const d v = out - .05 * i; if (v < 0) continue; g.setColour (white.withAlpha ((float) ((1 - i / 9.0) * (1 - .4 * out)))); g.fillEllipse (R ((float) (3.4 * s * (1 - i / 12.0)), (float) (3.4 * s * (1 - i / 12.0))).withCentre (c + pt (17 * v * s, 0))); } if (layer) g.endTransparencyLayer();
}
void headTile (Graphics& g, R b, int k, d t)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const float cy = b.getCentreY(); const d s = 1.85, in = 1.3, out = 4.3; const d o = hov (t, in - .1, out), pop = t < in ? 0 : t < out ? 1 - exp (-6.5 * (t - in)) * cos (9 * (t - in)) : 1 - sm (cl ((t - out) / .25)); const auto f = v12::bf ((float) (22 * s), true); const float w = v12::wordW ("Sound Stitch", f), fig = (float) (54 * s);
    auto figure = [&] (P c) { if (pop < .02) return; juce::Graphics::ScopedSaveState z (g); const float q = (float) mx (.01, pop); g.addTransform (juce::AffineTransform::scale (q, q, c.x, c.y + fig * .35f)); logoMark (g, R (fig, fig * .96f).withCentre (c), 1.55); };
    const float shift = k == 2 ? (float) (pop * (fig + 14)) : 0, x0 = b.getX() + 20; if (k == 2) figure ({ x0 + fig / 2, cy }); const P lg (x0 + shift + (float) ((k == 3 ? 27 : 21) * s), cy); beams (g, lg, 1.12 * s, t, k == 3 ? 1 - cl (pop) : 1); if (k == 3) figure (lg); const float tx = lg.x + (float) ((k == 3 ? 24 + 10 * pop : 26) * s); ss::ui::drawLitWordAt (g, R (tx, cy - 32, w + 6, 64), "Sound Stitch", f, v12::L, v12::W (.95), v12::lit (v12::cC), 1, (float) (.35 * o), mx (0, t - in), 99); const float vx = tx + w + 22; if (k == 1) figure ({ vx + fig / 2 + 4, cy }); v12::word (g, "V15", R (vx + (k == 1 ? (float) (pop * (fig + 18)) : 0), cy - 20, 60, 40), v12::bf ((float) (12 * s)), v12::W (.42));
    const d v = sm (cl ((t - .7) / .5)) * (1 - sm (cl ((t - out + .1) / .5))); v12::cursor (g, mix (b.getRight() - 50, tx + w * .55, v), mix (b.getBottom() - 10, cy + 26, v), 1.1);
}
}
int more (const juce::File& out, const juce::StringArray& args)   // v15more|stitch, folder, level, loaded, glide, ring, mpe, voices or head|film or a time|0, 12, 24 (stitch)
{
    const juce::String key = args[1]; const bool film = args[2] == "film"; const int from = args[3].getIntValue(), delay = 4; struct Plan { const char* key; const char* name; int cols, count, w, h; d secs; }; const Plan plans[] { { "stitch", "Stitch icon", 3, 35, 306, 92, 5.6 }, { "folder", "Folder with arrow and light 951 to 960", 4, 12, 220, 124, 4.6 }, { "level", "Icons Soft clip Normalize Export as is 961 to 970", 2, 10, 466, 128, 6.6 }, { "loaded", "Icon As loaded 981 to 990", 2, 10, 466, 142, 6.8 }, { "glide", "Icon Glide 991 to 1000", 2, 12, 466, 128, 5.0 }, { "ring", "Icons Ring AM 1001 to 1010", 2, 12, 466, 128, 6.6 }, { "mpe", "Icon MPE 1011 to 1016", 2, 6, 466, 128, 6.2 }, { "voices", "Poly Mono Legato 1017 and 1018", 1, 2, 466, 128, 7.4 }, { "head", "Header, the figure comes out 1021 to 1023", 1, 3, 700, 132, 5.4 },
        { "zap", "Stitch zap, red and blue become purple 1041 to 1050", 2, 10, 466, 116, 7.2 }, { "zapwhite", "Stitch zap, white, red and blue, purple 1051 to 1060", 2, 10, 466, 116, 8.2 }, { "glide2", "Icon Glide, one or two lines 1031 to 1035", 2, 6, 466, 128, 6.4 }, { "tail", "Icons Cut and Ring out 1061 to 1070", 2, 10, 466, 128, 9.0 } };
    const Plan* q = nullptr; for (auto& z : plans) if (key == z.key) q = &z; if (q == nullptr) return 1; const int page = key == "stitch" ? 12 : q->count, N = juce::jmin (page, q->count - from), rowH = q->h + 36, W0 = q->cols * q->w + (q->cols + 1) * 14, H0 = 8 + ((N + q->cols - 1) / q->cols) * rowH + 2; juce::String title = q->name; if (key == "stitch") title += from == 0 ? " 921 to 927 and the five you like" : " " + juce::String (921 + from - 5) + " to " + juce::String (921 + from + N - 6);
    Out o (out, title, W0, H0, delay, film); const int frames = film ? juce::roundToInt (q->secs * 100 / delay) : 1; const juce::String times = juce::String::fromUTF8 (" \xc3\x97 ");
    for (int m = 0; m < frames; ++m)
    {
        const d t = film ? m * delay / 100.0 : args[2].getDoubleValue(); { Graphics g (o.im); g.fillAll (ground); for (int j = 0; j < N; ++j)
        {
            const int k = from + j + 1; const R b ((float) (14 + (j % q->cols) * (q->w + 14)), (float) (8 + j / q->cols * rowH), (float) q->w, (float) q->h); juce::String no, name;
            if (key == "stitch") { stitchTile (g, b, stitchKind (k), t); stitchLabel (k, no, name); }
            else if (key == "folder") folderTile (g, b, k, t, no, name);
            else if (key == "level") { signTile (g, b, { "Soft clip", "Normalize", "Export as is" }, 0, t, q->secs, [k] (const Pen& p, int i) { levelSign (p, k, i); }); no = juce::String (960 + k); name = levelName (k); }
            else if (key == "loaded") { signTile (g, b, { "Auto tuning", "As loaded" }, 1, t, q->secs, [k] (const Pen& p, int i) { if (i == 0) signAgain (p, 1, 1, 0); else loadedSign (p, k); }); no = juce::String (980 + k); name = loadedName (k); }
            else if (key == "glide") { signTile (g, b, { "Glide" }, 2, t, q->secs, [k] (const Pen& p, int) { if (k <= 2) signAgain (p, 2, k == 1 ? 1 : 9, 0); else glide (p, k - 2); }); no = k == 1 ? "821" : k == 2 ? "829" : juce::String (988 + k); name = k <= 2 ? juce::String (glideNames[k - 1]).fromFirstOccurrenceOf (", ", false, false) : juce::String (glideNames[k - 1]); }
            else if (key == "ring") { signTile (g, b, { "Ring A" + times + "B", "AM", "A" + times + "|B|" }, 0, t, q->secs, [k] (const Pen& p, int i) { if (k <= 2) signAgain (p, 4, k == 1 ? 4 : 9, i); else rings (p, k - 2, i); }); no = k == 1 ? "844" : k == 2 ? "849" : juce::String (998 + k); name = k <= 2 ? juce::String (ringNames[k - 1]).fromFirstOccurrenceOf (", ", false, false) : juce::String (ringNames[k - 1]); }
            else if (key == "mpe") { signTile (g, b, { "MPE", "Pitch bend" }, 3, t, q->secs, [k] (const Pen& p, int i) { if (i == 1) signAgain (p, 3, 1, 1); else mpe (p, k); }); no = juce::String (1010 + k); name = mpeNames[k - 1]; }
            else if (key == "voices") { signTile (g, b, { "Poly", "Mono", "Legato" }, 0, t, q->secs, [k] (const Pen& p, int i) { voices (p, k, i); }); no = juce::String (1016 + k); name = k == 1 ? "851 and 860 together" : "Slower, two lights in Legato"; }
            else if (key == "zap" || key == "zapwhite") { const int mode = key == "zap" ? 0 : 1; zapTile (g, b, k, t, mode); no = juce::String ((mode ? 1050 : 1040) + k); name = zapName (k); }
            else if (key == "glide2") { signTile (g, b, { "Glide" }, 2, t, q->secs, [k] (const Pen& p, int) { if (k == 1) signAgain (p, 2, 9, 0); else glide2 (p, k); }); no = k == 1 ? "829" : juce::String (1029 + k); name = k == 1 ? "three lines slide" : glide2Name (k); }
            else if (key == "tail") { signTile (g, b, { tailWord (k, 0), tailWord (k, 1) }, 0, t, q->secs, [k] (const Pen& p, int i) { tail (p, k, i); }); no = juce::String (1060 + k); name = tailName (k); }
            else { headTile (g, b, k, t); no = juce::String (1020 + k); name = headNames[k - 1]; }
            const bool small = key == "stitch" || key == "folder"; const float nw = no.length() > 3 ? 48.0f : 38.0f; v12::word (g, no, R (b.getX() + 2, b.getBottom() + 4, nw, 24), v12::bf (16, true), v12::W (.97)); v12::word (g, name, R (b.getX() + nw, b.getBottom() + 4, (float) q->w - nw, 24), v12::bf (small ? 12.5f : 15.5f), v12::W (.62));
        } } o.add();
    }
    return 0;
}
}
