// EQ, Compressor, Multiband
#include "v15.h"
namespace v15
{
// how loud it was so many seconds ago. decay: how fast this part of the sound dies away
d lev (d ago, d decay) { for (d a0 : now.age) if (a0 >= ago) { const d q = a0 - ago; return (1 - exp (-q / .006)) * exp (-q / decay); } return 0; }
namespace
{
const juce::Colour nodeC[] { juce::Colour (0xffe8825f), juce::Colour (0xffa45fe0), juce::Colour (0xff5b86e8), juce::Colour (0xff45c4b4) };
// the sound's spectrum so long ago: the lows stay, the mids go sooner, the highs are only there for a moment
d spec (d u, d ago = 0)
{
    const d lo = lev (ago, .46), mi = lev (ago, .17), hi = lev (ago, .06), rip = .5 + .5 * sin (u * 61 + 3 * sin (u * 17)) , rip2 = vn (u * 46, now.count + 3);
    d v = .10 + .05 * rip2 + 1.02 * lo * gau (u - .20, .085) + .62 * lo * gau (u - .345, .045) + mi * .66 * gau (u - .47, .12) * (.55 + .45 * rip) + hi * .62 * sm ((u - .45) / .2) * (.55 + .45 * rip2) + .10 * mi * rip2; v *= cl (u / .10) * (.4 + .6 * cl (u / .10)); return 1.12 * tanh (v / 1.12);
}
d curveDb (d u) { auto bell = [&] (d c, d w, d db) { return db * gau (u - c, w); }; return -26 * pow (cl ((.12 - u) / .12), 1.6) + bell (.34, .07, 6.5) + bell (.58, .10, -6) + 5 * sm ((u - .78) / .12); }
void eq (int k, d)
{
    const d H = 49, base = 47, A = A1(), hit = now.count; auto X = [] (d u) { return -123 + 246 * u; }; auto top = [&] (d v) { return base - 82 * v; }; auto cy = [&] (d u) { return -4 - 2.15 * curveDb (u); }; const int n = 246;
    G->setColour (juce::Colours::white.withAlpha (.05f)); for (d u : { .13, .23, .33, .47, .57, .67, .80, .90 }) { d q = k == 16 ? cl (spec (u) * 1.1 - .1) : 0; if (k == 16) { ln (X (u), -H, X (u), base, .10 + .5 * q, 1 + 2.4 * q, q > .7); G->setColour (juce::Colours::white.withAlpha (.05f)); } else G->fillRect (R ((float) X (u), (float) -H, .6f, (float) (2 * H))); } for (d y : { -28.0, -4.0, 20.0 }) G->fillRect (R (-123, (float) y, 246, .6f));
    auto area = [&] (auto f, d fill, d al, d w, int wh = 0) { juce::Path q; q.startNewSubPath (pt (-124, base + 6)); for (int i = 0; i <= n; ++i) q.lineTo (pt (X (i / (d) n), f (i / (d) n))); q.lineTo (pt (124, base + 6)); q.closeSubPath(); if (fill > 0) { G->setGradientFill (juce::ColourGradient (C (fill, 0), pt (0, -40), C (fill * .30, 0), pt (0, base), false)); G->fillPath (q); } if (al > 0) plt (-123, 123, f, al, w, wh, n, false); };
    d wob = 0; const d soft = .55; juce::ignoreUnused (soft); if (k != 4 && k != 5 && k != 6 && k != 7 && k != 10 && k != 13 && k != 14 && k != 15 && k != 17 && k != 18) area ([&] (d u) { return top (spec (u)); }, .60, .85, 1.1);
    switch (k)
    {
        case 4: for (int i = 0; i < 62; ++i) { const d u = (i + .5) / 62, v = spec (u), y = top (v); rc (X (u), (y + base) / 2, 2.6, base - y, .30 + .65 * v, 0, true, 1.2); rc (X (u), y, 2.6, 2.0, .35 + .65 * v, 1, true, .8); } break;
        case 5: for (int s = -1; s <= 1; s += 2) { juce::Path q; q.startNewSubPath (pt (-124, 0)); for (int i = 0; i <= n; ++i) q.lineTo (pt (X (i / (d) n), s * 44 * spec (i / (d) n))); q.lineTo (pt (124, 0)); q.closeSubPath(); G->setColour (C (.34, 0)); G->fillPath (q); plt (-123, 123, [&] (d u) { return s * 44 * spec (u); }, .9, 1.1, 0, n, false); } break;
        case 6: for (int z = 6; z >= 0; --z) { const d ago = z * .055, up = z * 7.0, sc = 1 - .05 * z; auto f = [&] (d u) { return base - up - 66 * sc * spec ((u - .5) / sc + .5, ago) * (abs (u - .5) < .5 * sc ? 1 : 0); }; juce::Path q; q.startNewSubPath (pt (-124 * sc, base + 6 - up)); for (int i = 0; i <= n; ++i) { const d u = .5 + (i / (d) n - .5) * sc; q.lineTo (pt (X (u), f (u))); } q.lineTo (pt (124 * sc, base + 6 - up)); q.closeSubPath(); G->setColour (juce::Colour (0xff08080a)); G->fillPath (q); G->setColour (C (.10 + .30 * (1 - z / 6.0), 0)); G->fillPath (q); juce::Path e; for (int i = 0; i <= n; ++i) { const d u = .5 + (i / (d) n - .5) * sc; i ? e.lineTo (pt (X (u), f (u))) : e.startNewSubPath (pt (X (u), f (u))); } stk (e, .25 + .75 * (1 - z / 6.0), 1.0 + .5 * (z == 0), z == 0, false); } break;
        case 7: { juce::Path q; q.startNewSubPath (pt (-124, base + 6)); const int m = 74; for (int i = 0; i <= 2 * m; ++i) { const d u = i / (2.0 * m), v = spec (u); q.lineTo (pt (X (u), i % 2 ? top (v * (.75 + .5 * hs (i * 3.1 + hit)) * 1.05) : top (v * .30))); } q.lineTo (pt (124, base + 6)); q.closeSubPath(); G->setGradientFill (juce::ColourGradient (C (.85, 0), pt (0, -40), C (.15, 0), pt (0, base), false)); G->fillPath (q); G->setColour (C (.95, 0)); G->strokePath (q, juce::PathStrokeType (.8f)); break; }
        case 8: for (int q = 0; q < 3; ++q) { const d t = now.age[q]; if (t > .9) continue; for (int i = 0; i < 60; ++i) { const d u = .04 + .92 * hs (i * 3.7 + hit - q), h1 = hs (i * 9.1 + hit - q), v0 = spec (u, mx (0, t - .02)); if (v0 < .18) continue; const d y = top (v0) - (70 + 130 * h1) * t + 90 * t * t; dt (X (u) + 20 * (h1 - .5) * t, y, .8 + 1.3 * h1, exp (-t * 3.2), h1 > .5); } } break;
        case 10: for (int z = 1; z <= 9; ++z) plt (-123, 123, [&] (d u) { return top (spec (u) * z / 9.0); }, .16 + .80 * z / 9.0, 1.0 + .5 * (z == 9), z == 9, n, false); break;
        case 13: for (int z = 7; z >= 0; --z) { const d ago = z * .05; plt (-123, 123, [&] (d u) { return top (spec (u, ago)) - 150 * ago * (.4 + ago); }, (z ? .62 : 1) * pow (.78, z), z ? 1.0 : 1.7, z == 0, n, false); } break;
        case 14: for (int i = 0; i < 41; ++i) { const d u = (i + .5) / 41, v = spec (u); const int on = (int) (v * 16.5); for (int j = 0; j < 16; ++j) { const d y = base - 3 - j * 5.3; rc (X (u), y, 4.6, 3.9, j < on ? .45 + .5 * j / 16 : .05, j == on - 1 && on > 2, true, .8); } } break;
        case 15: for (int z = 0; z < 4; ++z) area ([&, z] (d u) { const d v = spec (u, z * .015), f = .55 + .75 * pow (vn (u * (22 + 7 * z) + z * 9, now.t * (6 + z) + z * 5), 1.6); return top (v * f * (1.18 - .17 * z)); }, .22 + .12 * z, .4 + .16 * z, .8 + .2 * z, z == 3); break;
        case 17: for (int i = 0; i < 49; ++i) for (int j = 0; j < 19; ++j) { const d u = (i + .5) / 49, y = base - 2 - j * 5.0, v = spec (u), q = cl ((y - top (v)) / 22 + .15); const bool in = y > top (v) - 3; dt (X (u), y, in ? .7 + 1.55 * (1 - .6 * q) : .55, in ? .45 + .55 * (1 - q) : .10, in && y < top (v) + 3.4); } break;
        case 18: { area ([&] (d u) { d w = 0; for (d t : now.age) { const d r = abs (u - .20) - .75 * t; w += .9 * sin (r * 95) * gau (r, .06 + .10 * t) * exp (-t * 1.7); } return 10 - 22 * w - 13 * lev (0, .46) * gau (u - .20, .05) - 2 * sin (u * 21 + now.t * 2) ; }, .62, 1, 1.6, 1); for (int z = 1; z < 5; ++z) plt (-123, 123, [&] (d u) { return 10 + 8 * z - 3 * lev (0, .3) * sin (u * 40 - now.t * 9 + z); }, .42 - .08 * z, .9, 0, n, false); break; }
        default: break;
    }
    if (k == 9) { for (d t : now.age) { const d c = 1.5 * t; if (c > 1.3) continue; juce::Path q; q.startNewSubPath (pt (-124, base + 6)); for (int i = 0; i <= n; ++i) q.lineTo (pt (X (i / (d) n), cy (i / (d) n))); q.lineTo (pt (124, base + 6)); q.closeSubPath(); juce::Graphics::ScopedSaveState s (*G); G->reduceClipRegion (q); juce::ColourGradient g (C (0, 1), pt (X (c - .22), 0), C (0, 1), pt (X (c + .06), 0), false); g.addColour (.75, C (.62 * exp (-t * 1.1), 1)); G->setGradientFill (g); G->fillRect (R (-124, -50, 248, 110)); } }
    if (k == 19) { plt (-123, 123, [&] (d u) { d v = 0; for (int z = 0; z < 16; ++z) v = mx (v, spec (u, z * .05) - .9 * pow (z * .05, 2)); return top (v) - 1.5; }, .95, 1.2, 1, n, false); }
    juce::Path line; for (int i = 0; i <= n; ++i) { const d u = i / (d) n; d y = cy (u); if (k == 2) y += 13 * Spr (3.0, .26) * sin (PI * 3 * u) + 5 * Spr (4.4, .2) * sin (PI * 7 * u); if (k == 20) { const d over = mx (0, cy (u) - top (spec (u)) + 5); y -= over * .92; } i ? line.lineTo (pt (X (u), y)) : line.startNewSubPath (pt (X (u), y)); } juce::ignoreUnused (wob);
    if (k == 12) for (int i = 0; i < 82; ++i) { const d u = i / 82.0, v = cl (spec (u) * 1.15 - .12); if (v < .04) continue; const P a1 = pt (X (u), cy (u)), b1 = pt (X (u + 1.15 / 82), cy (u + 1.15 / 82)); ln (a1.x, a1.y, b1.x, b1.y, .22 * v, 1 + 13 * v, 0); ln (a1.x, a1.y, b1.x, b1.y, .5 * v, 1 + 6 * v, 0); }
    stk (line, k == 12 ? .55 : .95, 1.6, 1, false); const d nu[] { .075, .34, .58, .84 };
    for (int i = 0; i < 4; ++i)
    {
        const d u = nu[i], v = spec (u); d y = cy (u); if (k == 2) y += 13 * Spr (3.0, .26) * sin (PI * 3 * u) + 5 * Spr (4.4, .2) * sin (PI * 7 * u); if (k == 20) y -= mx (0, cy (u) - top (v) + 5) * .92; const auto c = nodeC[i]; d r = 3.6;
        if (k == 3) for (d t : now.age) if (t < .9) { const d q = (6 + 62 * t) * (i == 0 ? 1.1 : i == 1 ? 1 : i == 2 ? .7 : .5); G->setColour (c.withAlpha ((float) cl (.95 * exp (-t * 3.6)))); G->drawEllipse (R ((float) (2 * q), (float) (2 * q)).withCentre (pt (X (u), y)), 1.5f); }
        if (k == 11) { const d q = cl (v * 1.2 - .1); r += 6.5 * q; juce::ColourGradient g (c.withAlpha (0.0f), pt (0, -49), c.withAlpha ((float) (.62 * q)), pt (0, y), false); G->setGradientFill (g); G->fillRect (R ((float) (X (u) - 1.2 - 2.4 * q), -49, (float) (2.4 + 4.8 * q), (float) (y + 49))); juce::ColourGradient g2 (c.withAlpha ((float) (.62 * q)), pt (0, y), c.withAlpha (0.0f), pt (0, 52), false); G->setGradientFill (g2); G->fillRect (R ((float) (X (u) - 1.2 - 2.4 * q), (float) y, (float) (2.4 + 4.8 * q), (float) (52 - y))); }
        G->setColour (c); G->fillEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (pt (X (u), y))); if (k == 1 && i == 1) { G->setColour (juce::Colours::white); G->drawEllipse (R (10.5f, 10.5f).withCentre (pt (X (u), y)), .9f); }
    }
    juce::ignoreUnused (A);
}
void compressor (int k, d)
{
    const d A = A1(), L = now.level, hit = now.count, secs = 1.9; d Th = 33; const d ratio = 5; const int n = 104; auto held = [&] (d e, d th) { return e > th ? th + (e - th) / ratio : e; };
    if (k == 3) Th += 25 * A1 (.012, .10) - 13 * Dip (.24, .09); if (k == 9) Th = 33; std::unique_ptr<Mv> mv; if (k == 9) { G->saveState(); const d q = A1 (.012, .16); G->addTransform (juce::AffineTransform::scale ((float) (1 + .22 * q), (float) (1 - .52 * q + .22 * Dip (.26, .10)))); }
    const d plate = k == 5 ? mix (66, Th, cl (1.1 * A1 (.018, .26))) : k == 17 ? Th + 31 * (1 - cl (1.15 * A1 (.02, .20))) : 0;
    auto bars = [&] (auto x, auto ago, d grow = 1)
    {
        for (int i = 0; i <= n; ++i)
        {
            const d u = i / (d) n, g = ago (u), e = 64 * lev (g, .30) * (.80 + .20 * hs (floor ((now.t - g) * 54) + 400)), X = x (u), th = k == 5 || k == 17 ? mn (66, plate) : Th; d o = held (e, th) * grow; const bool over = e > th; if (e < .6) { ln (X, -.6, X, .6, .4, 1.4); continue; }
            if (k == 20) { d q = 0; for (d t : now.age) { const d s = t - .45 * abs (X) / 124; if (s > 0) q += exp (-s / .16) * sin (TAU * 3.4 * s); } o *= 1 + .45 * q; }
            if (k == 12) { for (d y = 3; y < e; y += 5.6) for (int s = -1; s <= 1; s += 2) { const d y1 = y < th ? y : th + (y - th) / ratio; dt (X, s * y1, 1.25, over && y > th - 6 ? 1 : .75, over && y > th - 6); } continue; }
            if (k == 19) { for (d y = 2.8; y < e; y += 5.2) for (int s = -1; s <= 1; s += 2) { const bool cut = y > th; const d t = g; rc (X, s * (cut ? y + 40 * t * t * (1 + hs (i + y)) : y), 3.2, 4.0, cut ? exp (-t * 3.2) : .75, cut, true, .7); } continue; }
            ln (X, -o, X, o, over ? 1 : .55, 1.7);
            if (over && k != 5 && k != 17 && k != 6 && k != 9) for (int s = -1; s <= 1; s += 2) { ln (X, s * o, X, s * e, k == 11 ? .10 : .24, 1.2, 1); ln (X, s * (o - 4), X, s * o, 1, 1.9, 1); }
            if (k == 6 && over) for (int s = -1; s <= 1; s += 2) { const d go = 95 * g + 20 * hs (i * 3) * g, al = exp (-g * 4.2); const P c = pt (X + 60 * (hs (i * 7) - .5) * g, s * ((o + e) / 2 + go)); const d th1 = 5 * (hs (i * 5) - .5) * g, h1 = mx (2, (e - o) / 2); ln (c.x - sin (th1) * h1, c.y - cos (th1) * h1, c.x + sin (th1) * h1, c.y + cos (th1) * h1, al, 1.9, 1); }
            if ((k == 5 || k == 17) && over) for (int s = -1; s <= 1; s += 2) ln (X, s * (o - 3), X, s * o, 1, 1.9, 1);
        }
    };
    auto right = [] (d u) { return -124 + 248 * u; }; auto then = [&] (d u) { return secs * (1 - u); };
    switch (k)
    {
        case 2: for (int s = -1; s <= 1; s += 2) bars ([s] (d u) { return s * 124 * u; }, [&] (d u) { return .95 * u; }); break;
        case 7: { const d q = cl (1.15 * A1 (.012, .18)), hy = mix (33, 15, q), wx = mix (33, 104, q), po = mix (2, 4.6, q); for (int z = 0; z < 9; ++z) { juce::Path s; const d f = 1 - z / 9.0; for (int i = 0; i <= 120; ++i) { const d th = TAU * i / 120, c = cos (th), v = sin (th); const P e = pt (sg (c) * pow (abs (c), 2 / po) * wx * f, sg (v) * pow (abs (v), 2 / po) * hy * f); i ? s.lineTo (e) : s.startNewSubPath (e); } s.closeSubPath(); G->setColour (C (z ? .05 : .16, 0)); G->fillPath (s); stk (s, (z ? .55 : 1) * pow (.86, z), z ? 1.0 : 1.8, z == 0 && q > .4, false); } Th = mix (52, hy + 3, q); break; }
        case 8: { const d q = cl (1.15 * A1 (.012, .16)) - .35 * Dip (.24, .08), h = mix (46, 17, q); for (int c = -2; c <= 2; ++c) { juce::Path s; const d x0 = c * 47.0, w = 15 + 5 * q; for (int i = 0; i <= 150; ++i) { const d u = i / 150.0; const P e = pt (x0 + w * sin (TAU * u * 5), mix (-h, h, u) + 2.6 * cos (TAU * u * 5)); i ? s.lineTo (e) : s.startNewSubPath (e); } stk (s, .55 + .45 * q, 1.9 + .6 * q, q > .55 && c % 2 == 0, false); } for (int s = -1; s <= 1; s += 2) rc (0, s * (h + 5), 236, 5, .35 + .65 * q, 1, true, 2); Th = -1; break; }
        case 10: for (int i = 0; i <= n; ++i) { const d u = i / (d) n, w = pow (sin (PI * u), .8) * (.35 + .65 * vn (i * .5, floor (now.t * 9))), e = 74 * L * w, o = held (e, Th), X = right (u); ln (X, -o, X, o, .35 + .65 * L, 1.7); if (e > Th) for (int s = -1; s <= 1; s += 2) { ln (X, s * o, X, s * e, .22, 1.2, 1); ln (X, s * (o - 4), X, s * o, 1, 1.9, 1); } } break;
        case 11: for (int z = 0; z < 2; ++z) for (int s = -1; s <= 1; s += 2) { juce::Path q; q.startNewSubPath (pt (-124, 0)); for (int i = 0; i <= 240; ++i) { const d u = i / 240.0, e = 64 * lev (then (u), .30); q.lineTo (pt (right (u), s * (z ? held (e, Th) : e))); } q.lineTo (pt (124, 0)); q.closeSubPath(); G->setColour (z ? C (.62, 0) : C (.10, 1)); G->fillPath (q); G->setColour (z ? C (1, 0) : C (.42, 1)); G->strokePath (q, juce::PathStrokeType (z ? 1.4f : .9f)); } break;
        case 13: bars ([&] (d u) { return 124 - 248 * pow (1 - u, 1.0) * (1 - .66 * cl (1.1 * A1 (.02, .18)) * 1.0); }, then); break;
        case 14: { for (int i = 0; i < 128; ++i) { const d u = i / 128.0, th = -PI / 2 + TAU * u, e = 48 * lev (.75 * mn (u, 1 - u) * 2, .30) * (.8 + .2 * hs (i)), lim = 20, o = e > lim ? lim + (e - lim) / ratio : e, r0 = 15; const d c = cos (th), s = sin (th); if (e > lim) ln (c * (r0 + o), s * (r0 + o), c * (r0 + e), s * (r0 + e), .25, 1.2, 1); ln (c * r0, s * r0, c * (r0 + o), s * (r0 + o), e > lim ? 1 : .55, 1.7); if (e > lim) ln (c * (r0 + o - 4), s * (r0 + o - 4), c * (r0 + o), s * (r0 + o), 1, 1.9, 1); } ov (0, 0, 35, 35, 1, 1.4 + 1.6 * A, 1); Th = -1; break; }
        case 16: { const int m = 15; for (int j = -m; j <= m; ++j) { const d y0 = j * 4.3, q = A1 (.014, .20) * 1.05, y = abs (y0) > 17 ? sg (y0) * mix (abs (y0), 17 + (abs (y0) - 17) / 6, mn (1, q)) : y0; const d bow = 9 * q * (1 - abs (j) / (d) m); plt (-124, 124, [=] (d u) { return y + sg (j) * bow * 0 - sg (j + .01) * mn (1, q) * 3 * cos (PI * (u - .5) * 2) ; }, .30 + .5 * (1 - abs (j) / (d) m) + .4 * q, 1.4, abs (j) == m, 60, false); } Th = mix (66, 25, mn (1, A1 (.014, .20) * 1.05)); break; }
        case 18: { const int rows = 9; for (int j = 0; j <= rows; ++j) { const d v = (j + fr (now.t * 2.4)) / rows; const d id = j - floor (now.t * 2.4), y0 = -34 + 104 * pow (v, 1.4), W = 84 + 44 * v, H = 13 + 34 * v; const d ago = (1 - v) * 1.2; auto f = [&] (d u) { const d e = 1.5 * lev (ago + .0 * id, .34) * (.10 + pow (sin (PI * u), 1.5) * (.55 + .75 * vn (u * 9, id))); return y0 - H * mn (e, .62 + (e - .62) * .1); }; juce::Path q; q.startNewSubPath (pt (-W, y0 + 14)); for (int i = 0; i <= 150; ++i) q.lineTo (pt (-W + 2 * W * i / 150, f (i / 150.0))); q.lineTo (pt (W, y0 + 14)); q.closeSubPath(); G->setColour (juce::Colour (0xff08080a)); G->fillPath (q); G->setColour (C (.10 + .22 * v, 0)); G->fillPath (q); plt (-W, W, f, cl (v * 5) * (.25 + .75 * v), .8 + 1.1 * v, (int) abs (id) % 4 == 1, 150, false); } Th = -1; break; }
        default: bars (right, then); break;
    }
    if (k == 9) G->restoreState();
    if (k == 5 || k == 17) for (int s = -1; s <= 1; s += 2) { const d y = mn (68, plate); G->setGradientFill (juce::ColourGradient (C (.50, 0), pt (0, s * y), C (.12, 0), pt (0, s * 72), false)); G->fillRect (R (-124, (float) (s > 0 ? y : -72), 248, (float) (72 - y))); if (k == 17) for (int i = 0; i < 13; ++i) ln (-118 + i * 20, s * (y + 5), -108 + i * 20, s * (y + 26), .5, 1.4); ln (-124, s * y, 124, s * y, 1, 2.2, 1); }
    else if (Th > 0)
    {
        const d y9 = k == 9 ? Th * (1 - .52 * A1 (.012, .16) + .22 * Dip (.26, .10)) : Th;
        for (int s = -1; s <= 1; s += 2)
        {
            if (k == 4) plt (-124, 124, [&] (d u) { d q = 0; for (int z = -3; z <= 3; ++z) q += mx (0, 64 * lev (mx (0, then (u + z * .008)), .30) - Th) / 7; return s * (Th + 1 + .92 * q); }, 1, 1.9, 1, 200, false);
            else if (k == 15) { plt (-124, 124, [&] (d u) { d w = 0; for (d t : now.age) { const d r = (1 - u) - 1.4 * t; w += 9 * sin (r * 62) * gau (r, .05 + .06 * t) * exp (-t * 1.4); } return s * (Th + w); }, 1, 1.7, 1, 260, false); hal (122, s * Th, 26 * A, .9 * A, 1); }
            else ln (-124, s * y9, 124, s * y9, 1, k == 3 ? 1.7 + 1.5 * A : 1.6, 1);
        }
    }
    juce::ignoreUnused (hit);
}
void multiband (int k, d)
{
    const d A = A1(), secs = 1.9, hit = now.count; const auto keep = col; const juce::Colour tint[] { keep.withRotatedHue (.115f).brighter (.12f), keep, keep.withRotatedHue (-.115f).brighter (.05f) }; const d dec[] { .055, .16, .46 }; auto then = [&] (d u) { return secs * (1 - u); }; auto hats = [&] (d ago) { const d q = fr ((now.t - ago) / .2143 + 40) * .2143; return .42 * exp (-q / .035); };
    auto level = [&] (int b, d ago) { d v = lev (ago, dec[b]); if (b == 0) v = mx (v, hats (ago)); return b == 1 ? .85 * v : v; }; d cy[] { -34, 0, 34 }, half[] { 14.5, 14.5, 14.5 };
    if (k == 3) { d w[3], sum = 0; for (int b = 0; b < 3; ++b) { w[b] = .30 + 1.6 * level (b, 0) * (b == 0 ? .7 : 1); sum += w[b]; } d y = -48.5; for (int b = 0; b < 3; ++b) { const d h = 91 * w[b] / sum; cy[b] = y + h / 2; half[b] = h / 2; y += h + 3; } }
    if (k == 20) { const d q = 9 * Spr (2.6, .22); cy[0] -= q * 1.5; cy[1] -= q; cy[2] += 0; half[2] += 0; } if (k == 14) for (int b = 0; b < 3; ++b) { cy[b] = 0; half[b] = 47; }
    std::unique_ptr<Mv> mv; if (k == 15)
    {
        for (int b = 0; b < 3; ++b) { const d cx = (b - 1) * 80.0, r0 = 9, lim = 14; col = tint[2 - b]; const int bb = 2 - b; for (int i = 0; i < 72; ++i) { const d u = i / 72.0, th = -PI / 2 + TAU * u, e = 31 * level (bb, .7 * mn (u, 1 - u) * 2) + 2, o = e > lim ? lim + (e - lim) / 5 : e, c = cos (th), s = sin (th); if (e > lim) ln (cx + c * (r0 + o), s * (r0 + o), cx + c * (r0 + e), s * (r0 + e), .25, 1.1, 1); ln (cx + c * r0, s * r0, cx + c * (r0 + o), s * (r0 + o), e > lim ? 1 : .6, 1.6); if (e > lim) ln (cx + c * (r0 + o - 3), s * (r0 + o - 3), cx + c * (r0 + o), s * (r0 + o), 1, 1.8, 1); } ov (cx, 0, r0 + lim, r0 + lim, .95, 1.2, 1); } col = keep; return;
    }
    for (int bi = 0; bi < 3; ++bi)
    {
        const int b = k == 14 ? 2 - bi : bi; col = tint[b]; const d c = cy[b], H = half[b], now0 = level (b, 0); d Th = .62, low = .30; juce::Graphics::ScopedSaveState st (*G); d shift = 0; if (k == 7) shift = (b == 1 ? -1 : 1) * (26 - 6 * b) * Spr (1.7 + .5 * (2 - b), .26);
        if (k != 14) { G->setColour (juce::Colour (0xff0d0d11).interpolatedWith (col, (float) (k == 10 ? .72 * mn (1, now0) : 0))); G->fillRoundedRectangle (R (-123, (float) (c - H), 246, (float) (2 * H)), 5); if (k != 5 && k != 6) G->reduceClipRegion (R (-123, (float) (c - H - .5), 246, (float) (2 * H + 1)).getSmallestIntegerContainer()); }
        if (k == 16) { G->addTransform (juce::AffineTransform (1, 0, 0, (float) (.22 * Spr (1.5, .30) * (b - 1 == 0 ? .6 : b - 1)), 1, 0)); } if (k == 17) Th += .30 * A1 (.012, .10) * (b == 0 ? .5 : 1) - .14 * Dip (.22, .08); auto X = [&] (d u) { return -123 + 246 * u + shift; }; const int n = 82; auto held = [&] (d e) { return e > Th ? Th + (e - Th) * .22 : e < low && e > .02 ? e + (low - e) * .45 : e; };
        auto ring = [&] (d x) { const d r = hypot (x / 124, c / 70); return Ring (r, 1.8, .16, .8); };
        if (k == 8 || k == 14 || k == 13)
        {
            for (int z = 0; z < 2; ++z) for (int s = -1; s <= 1; s += 2) { juce::Path q; q.startNewSubPath (pt (-124, c)); const int m = k == 13 ? 116 : 200; for (int i = 0; i <= m; ++i) { const d u = i / (d) m; d e = level (b, then (u)); if (k == 13) e *= i % 2 ? 1.12 : .22; q.lineTo (pt (X (u), c + s * H * (z ? held (e) : e) * .97)); } q.lineTo (pt (124, c)); q.closeSubPath(); G->setColour (z ? C (k == 14 ? .42 : .62, 0) : C (.10, 1)); G->fillPath (q); G->setColour (z ? C (1, 0) : C (.35, 1)); G->strokePath (q, juce::PathStrokeType (z ? 1.1f : .7f)); }
        }
        else for (int i = 0; i <= n; ++i)
        {
            d u = i / (d) n, g = then (u), x = X (u); if (k == 2) { const d q = 2 * u - 1; g = .95 * abs (q); } if (k == 9) g = 0; d e = level (b, g) * (.84 + .16 * hs (floor ((now.t - g) * 44) + b * 77 + 300)); if (k == 9) e *= pow (sin (PI * u), .7) * (.4 + .6 * vn (i * .6 + b * 9, floor (now.t * 10))); if (e < .015) e = .015;
            const d o = held (e) * H * .97, raw = e * H * .97; const bool over = e > Th, up = e < low; d lean = k == 18 ? 13 * Spr (1.8, .26) : 0; d more = k == 6 ? ring (x) : 0;
            if (k == 11) { for (d y = 1.8; y < mx (raw, o); y += 3.9) for (int s = -1; s <= 1; s += 2) dt (x, c + s * (y < Th * H ? y : Th * H + (y - Th * H) * .25), 1.05, .85, over && y > Th * H - 3); continue; }
            if (k == 12) { if (i % 2) continue; for (d y = 1.9; y < raw; y += 3.7) for (int s = -1; s <= 1; s += 2) { const bool cut = y > Th * H; rc (x, c + s * y, 4.8, 2.9, cut ? .95 : .72, cut, true, .6); } continue; }
            ln (x - lean * .5, c - o * (1 + .5 * more), x + lean * .5, c + o * (1 + .5 * more), over ? 1 : up ? .55 : .70, 1.7 + 1.2 * more, more > .5);
            if (over && k != 5) for (int s = -1; s <= 1; s += 2) { ln (x + s * lean * .5, c + s * o, x + s * lean * .5, c + s * raw, .22, 1.1, 1); ln (x + s * lean * .5, c + s * (o - 2), x + s * lean * .5, c + s * o, 1, 1.9, 1); }
            if (over && k == 5) for (int s = -1; s <= 1; s += 2) { const d y = c + s * ((o + raw) / 2 + 62 * g * (.6 + .8 * hs (i * 3))), h1 = mx (1.4, (raw - o) / 2); ln (x + 40 * (hs (i * 7) - .5) * g, y - h1, x + 40 * (hs (i * 7) - .5) * g, y + h1, exp (-g * 4), 1.9, 1); }
            if (k == 19) { d pk = 0; for (int z = 0; z < 14; ++z) pk = mx (pk, level (b, g + z * .05) - 1.3 * pow (z * .05, 2)); for (int s = -1; s <= 1; s += 2) ln (x - 1.1, c + s * (pk * H * .97 + 1), x + 1.1, c + s * (pk * H * .97 + 1), .95, 1.1, 1); }
        }
        if (k != 14) for (int s = -1; s <= 1; s += 2)
        {
            if (k == 4) plt (-123, 123, [&] (d u) { d q = 0; for (int z = -2; z <= 2; ++z) q += mx (0, level (b, mx (0, then (u + z * .007))) - Th) / 5; return c + s * H * mn (.97, Th + 1.0 * q); }, .95, 1.4, 1, 160, false); else ln (-123, c + s * Th * H, 123, c + s * Th * H, .95, 1.1, 1);
            for (d x = -123; x < 122; x += 6.4) ln (x, c + s * low * H, x + 3.2, c + s * low * H, .7, .9);
        }
    }
    col = keep; if (k == 6) for (d t : now.age) if (t < .8) ov (0, 0, 124 * (1.8 * t - .06), 70 * (1.8 * t - .06), .55 * exp (-t * 2.4), 1.2, 1); juce::ignoreUnused (A, hit);
}
}
Look eqLook() { return { "EQ", 541, { "The sound behind it, as it is now", "The line trembles like a string", "Every dot throws a ring", "Bars with white tips", "Up and down from the middle", "Ridge behind ridge", "Sharp thorns", "Sparks fly off the peaks", "Light runs from lows to highs", "Lines inside lines", "Dots swell with what sounds there", "The line glows where it is loud", "The sound rises and fades", "Little blocks", "Flames", "The grid lights up", "Dots", "Water with a splash in it", "The highest point stays a moment", "The sound pushes the line up" }, eq, 1, 2.5 }; }
Look compressorLook() { return { "Compressor", 561, { "The sound runs through it", "Out from the middle", "The lines are pushed apart", "The lines bend round it", "A press comes down", "What is held flies off", "A ball is pressed flat", "Springs are pressed", "The whole picture is pressed", "Follows the loudness", "Held against how it was", "Dots", "Time is pressed together", "Round", "The line rings", "Layers pressed together", "Two plates clap", "Rows, cut flat", "Blocks fall off", "Every bar bounces" }, compressor, 1, 246.0 / 138 }; }
Look multibandLook() { return { "Multiband", 581, { "The sound runs through it", "Out from the middle", "The loud one takes the room", "The lines bend round it", "What is held flies off", "A ring through all three", "Every band springs its own way", "Held against how it was", "Follows the loudness", "The band lights up behind it", "Dots", "Little blocks", "Sharp thorns", "All three in one picture", "Three round ones", "The bands tilt", "The lines are pushed apart", "The bars lean over", "The highest point stays a moment", "The lows shake the others" }, multiband, 1, 2.42 }; }
}
