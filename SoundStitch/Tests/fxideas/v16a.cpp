// V16 mockups (28 Dec): pictures for the modes that had none of their own. Flanger Through-zero 1479-1481, Hyper / Dimension Wide 1482-1484, Compressor Punchy 1485-1486, Glue 1487-1488.
// What is picked goes into Source/FxLive.cpp. Beside each: how the first mode looks (it stays)
#include "../../Source/FxKit.h"
#include "../../Source/FxLive.h"
#include <cstdio>
#include <iostream>
#include <functional>
namespace ss::ui::live
{
namespace
{
using R = juce::Rectangle<float>;
struct Hits { d age[4] { 9, 9, 9, 9 }; std::vector<float> past; d pastAt = 0; } now;
d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
d struck (d in = .012, d out = .20) { d s = 0; for (d t : now.age) if (t > 0) s += (1 - exp (-t / in)) * exp (-t / out); return tanh (1.25 * s); }
d loudBefore (d ago) { const auto& q = now.past; const d x = (d) q.size() - 1 - (ago * 60 - now.pastAt) - 1; if (x < 0) return 0; const size_t i = (size_t) mn (x, (d) q.size() - 2); return mix (q[i], q[i + 1], cl (x - (d) i)); }
// ---- Flanger, Through-zero. How far the copy is from the original: -1 .. 1, through 0 twice a turn ----
d apart (d T) { return sin (TAU * T); }
// what the sound looks like here: one swing after another, dying away (so the copy fits only where it belongs)
d swing (d x) { const d u = (x + 74) / 150; if (u < 0 || u > 1.25) return 0; return (u < .06 ? u / .06 : exp (-1.55 * (u - .06))) * sin (TAU * 4.6 * pow (u, .86)) * (1 - sm ((u - .8) / .4)); }
// 1479: the sound as bars; the copy's bars slide through between them
void tzBars (const std::vector<d>& v, d T)
{
    const d B = v[1], m = v[2], A = struck(), D = apart (T), off = 40 * D, meet = gau (D, .16); auto tall = [] (int i) { const d u = (i + 15) / 30.0; return 7 + 44 * (u < .10 ? u / .10 : exp (-1.5 * (u - .10))) * (.35 + .65 * abs (sin (i * 1.13 + 1.2))) * (.8 + .2 * hs (i + 60)); };
    for (int i = -15; i <= 15; ++i) { const d x = i * 5.2, h = tall (i) * (1 + .22 * A); ln (x, -h, x, h, mix (.62, 1, meet), 2.2 + 1.2 * meet, 1); }
    for (int e = 3; e >= 0; --e) { const d al = e ? .55 * pow (B, e) * (1 - meet) : 1; if (al < .03) continue; for (int i = -15; i <= 15; ++i) { const d x = i * 5.2 + off * (1 + .30 * e), h = tall (i) * (1 + .22 * A); ln (x, -h, x, h, al * mix (.35, .95, m) * (1 - .75 * meet), 2.2); } }
    if (meet > .02) for (int i = -15; i <= 15; ++i) { const d h = tall (i) * (1 + .22 * A) * (1 + .10 * meet); ln (i * 5.2, -h, i * 5.2, h, .55 * meet * m, 5.0); }
}
// 1480: one line and its copy. FEEDBACK: copies of the copy, further out; all of them fall into one line and open again on the other side
void tzLine (const std::vector<d>& v, d T)
{
    const d B = v[1], m = v[2], A = struck(), D = apart (T), meet = gau (D, .15), H = 50 * (1 + .25 * A); const int n = 3 + (int) (7.99 * B);
    auto wave = [&] (d off, d al, d w, int white) { juce::Path q; for (int i = 0; i <= 260; ++i) { const d x = -126 + 252 * i / 260.0; const P z = pt (x, -H * swing (x - off)); i ? q.lineTo (z) : q.startNewSubPath (z); } stk (q, al, w, white, w > 1.6); };
    for (int k = n; k >= 1; --k) { const d f = (d) k / n; wave (48 * D * f, m * (k == n ? 1 : .20 + .40 * f) * (1 - .6 * meet), k == n ? 2.4 : 1.1, 0); }
    wave (0, mix (.72, 1, meet), 2.0 + 1.6 * meet, 1); if (meet > .02) { juce::Path q; for (int i = 0; i <= 260; ++i) { const d x = -126 + 252 * i / 260.0; const P z = pt (x, -H * swing (x)); i ? q.lineTo (z) : q.startNewSubPath (z); } G->setColour (col.withAlpha ((float) (.28 * meet * m))); G->strokePath (q, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
// 1481: rings and the same rings again, sliding through: the bands between them open out, and at the middle there is one set of rings
void tzRings (const std::vector<d>& v, d T)
{
    const d B = v[1], m = v[2], D = apart (T), meet = gau (D, .10), gap = mix (6.4, 4.6, B); auto rings = [&] (d cx, d al, d w, int white) { for (int k = 1; k * gap < 215; ++k) { d hit = 0; for (d t : now.age) hit += gau (k * gap - 230 * t, 16) * exp (-t * 2.2); const d r = k * gap; juce::Path q; q.addEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (pt (cx, 0))); G->setColour (C (al * (1 + 1.2 * hit), white)); G->strokePath (q, juce::PathStrokeType ((float) (w * (1 + .55 * hit)))); } };
    rings (0, mix (.55, 1, meet), 1.7, 1); rings (52 * D, mix (.40, 1.0, m) * (1 - .5 * meet), 2.2, 0); dt (0, 0, 2.6, 1, 1); dt (52 * D, 0, 2.6, 1 - .5 * meet, 0);
}
// ---- Hyper / Dimension, Wide ----
void sheet (const std::vector<d>& v, d T, d al, int white, d open, d side)   // one floor and one ceiling. open: how far its lines run to the sides, side: where its vanishing point is
{
    const d cnt = 3 + 17 * v[0], sz = mix (.46, 1.12, v[1]), m = v[2], gap = 9.0 / mx (3, cnt);
    for (int s = -1; s <= 1; s += 2)
    {
        for (int i = -20; i <= 20; ++i) { const d on = cl (cnt - abs (i)); if (on <= 0) continue; ln (side + i * gap * (3 + 9 * m) * sz * 1.3 * open, s * 9 * sz, side * 1.0 + i * gap * (10 + 46 * m) * sz * open, s * 62 * sz, al * on * (.30 + .60 * m) * (i % 3 == 0 ? 1 : .62), 1.25, white == 1 || (white == 0 && i == 0 && m > .15)); }
        for (int k = 0; k < 9; ++k) { const d f = pow (fr (k / 9.0 + T * .22), 2.2), y = (9 + 53 * f) * sz, W2 = 9 * mix (3 + 9 * m, 10 + 46 * m, f) * sz * 1.08 * open; ln (side - W2, s * y, side + W2, s * y, al * (.16 + .74 * f) * (.45 + .55 * m), 1.4, white == 1 || (white == 0 && k % 3 == 0 && m > .15)); }
    }
}
// 1482: five rooms side by side, each with its own white middle; a note throws them apart
void wideRooms (const std::vector<d>& v, d T)
{
    const d A = struck (.02, .28), sz = mix (.46, 1.12, v[1]), m = v[2], far = (20 + 28 * m) * (1 + .20 * A), W1 = .44 * (20 + 34 * m); const int per = 2 + (int) (4.99 * v[0]);
    for (int e : { -2, 2, -1, 1, 0 }) { const d al = e == 0 ? 1 : abs (e) == 1 ? .80 : .62, x0 = e * far, dy = (e == 0 ? 0 : 3.0 * abs (e)) * (1 + A); for (int s = -1; s <= 1; s += 2)
    {
        for (int i = -per; i <= per; ++i) ln (x0 + i * W1 * .26 / per, s * (8 * sz + dy), x0 + i * W1 / per, s * (60 * sz + dy), al * (.34 + .56 * m) * (i ? .8 : 1) + (i ? 0 : .3 * A), i ? 1.2 : 1.7 + .8 * A, i == 0);
        for (int k = 0; k < 8; ++k) { const d f = pow (fr (k / 8.0 + T * .22 + .05 * abs (e)), 2.2), w = W1 * mix (.26, 1, f), y = s * ((8 + 52 * f) * sz + dy); ln (x0 - w, y, x0 + w, y, al * (.16 + .74 * f) * (.45 + .55 * m), 1.4); }
    } }
}
// 1483: one very wide hall with five aisles: five vanishing points on one horizon
void wideHall (const std::vector<d>& v, d T)
{
    const d A = struck (.02, .28), sz = mix (.46, 1.12, v[1]), m = v[2], far = (17 + 27 * m) * (1 + .28 * A); const int per = 1 + (int) (4.99 * v[0]);
    for (int s = -1; s <= 1; s += 2)
    {
        for (int k = 0; k < 9; ++k) { const d f = pow (fr (k / 9.0 + T * .22), 2.2), y = (8 + 56 * f) * sz; ln (-124, s * y, 124, s * y, (.12 + .60 * f) * (.45 + .55 * m), 1.3); }
        for (int e = -2; e <= 2; ++e) for (int i = -per; i <= per; ++i) { const d x0 = e * far, x1 = e * far * 1.9 + i * (20 + 26 * m) / per * 1.35, al = (.34 + .56 * m) * (i == 0 ? 1 : .62); ln (x0, s * 8 * sz, x1, s * 64 * sz, al + (i == 0 ? .3 * A : 0), i == 0 ? 1.6 + .9 * A : 1.2, i == 0); }
    }
}
// 1484: five sheets opened like a fan, each with its white middle; a note opens it further
void wideFan (const std::vector<d>& v, d T)
{
    const d A = struck (.02, .30), step = (.13 + .16 * v[2]) * (1 + .55 * A), sz = mix (.46, 1.12, v[1]); static const int order[] { -2, 2, -1, 1, 0 }; for (int e : order) { juce::Graphics::ScopedSaveState keep (*G); G->addTransform (juce::AffineTransform::rotation ((float) (e * step))); sheet (v, T, e == 0 ? .95 : abs (e) == 1 ? .46 : .30, 2 + abs (e), 1.12, 0); for (int q = -1; q <= 1; q += 2) ln (0, q * 9 * sz, 0, q * 72, .55 + .35 * v[2] - .10 * abs (e), 1.5 + .8 * A, 1); }
}
// ---- Compressor. The bars are how loud it was, newest at the right, as in Clean ----
const d secs = 1.9; const int bars = 104;
d hitBefore (d ago, d& since) { since = 9; for (d t : now.age) { const d q = t - ago; if (q >= -.004 && q < since) since = mx (0, q); } return since; }   // how long before that moment the last hit was
d grip (d since) { return since < .060 ? 0 : (since < .085 ? sm ((since - .060) / .025) : exp (-mx (0, since - .30) / .16)); }                            // Punchy: lets the first moment through, then clamps at once
void plates (d plate, d al = 1) { for (int q = -1; q <= 1; q += 2) { G->setGradientFill (juce::ColourGradient (C (.50 * al, 0), pt (0, q * plate), C (.12 * al, 0), pt (0, q * 72), false)); G->fillRect (R (-124, (float) (q > 0 ? plate : -72), 248, (float) mx (0, 72 - plate))); ln (-124, q * plate, 124, q * plate, al, 2.0, 1); } }
// 1485: the hit shoots out past the plates, white; a moment later they slam down on everything after it
void punchSlam (const std::vector<d>& v, d T)
{
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.1 * v[2]; d s0; hitBefore (0, s0); const d jolt = s0 > .060 ? 5.5 * exp (-(s0 - .060) / .05) * cos (TAU * 9 * (s0 - .060)) : 0, plate = mix (66, Th + 1, grip (s0)) - jolt * grip (s0); plates (mn (68, plate));
    for (int i = 0; i <= bars; ++i)
    {
        const d u = i / (d) bars, x = -124 + 248 * u, ago = secs * (1 - u), e = 64 * pow (loudBefore (ago), .9) * (.84 + .16 * hs (floor ((T - ago) * 54) + 400)); d since; hitBefore (ago, since); const bool free = since < .062; if (e < .6) { ln (x, -.6, x, .6, .4, 1.4); continue; }
        const d held = Th + (mx (e, Th) - Th) / rt, o = mn (66, mn (e, held) * g); if (free) { const d o2 = 71 - 260 * since; ln (x, -o2, x, o2, 1 - 4 * since, 1.7, 1); } else { ln (x, -o, x, o, e > Th ? .95 : .55, 1.7); if (e > Th) for (int q = -1; q <= 1; q += 2) ln (x, q * mx (0, o - 3), x, q * o, 1, 1.9, 1); }
    }
}
// 1486: the plates carry the shape of the clamp along with the sound: open for the hit, shut behind it, slowly up again
void punchShape (const std::vector<d>& v, d T)
{
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.1 * v[2]; auto lid = [&] (d ago) { d s; hitBefore (ago, s); return s > 8 ? 66.0 : mix (66, Th + 3, grip (s)); };
    for (int i = 0; i <= bars; ++i)
    {
        const d u = i / (d) bars, x = -124 + 248 * u, ago = secs * (1 - u), e = 64 * pow (loudBefore (ago), .9) * (.84 + .16 * hs (floor ((T - ago) * 54) + 400)); d since; hitBefore (ago, since); const bool free = since < .062; if (e < .6) { ln (x, -.6, x, .6, .4, 1.4); continue; }
        const d held = Th + (mx (e, Th) - Th) / rt, o = free ? 63 - 260 * since : mn (lid (ago) - 2, mn (e, held) * g); ln (x, -o, x, o, free ? 1 - 4 * since : e > Th ? .95 : .55, 1.7, free);
    }
    for (int q = -1; q <= 1; q += 2) { juce::Path a, l; a.startNewSubPath (pt (-126, q * 72)); for (int i = 0; i <= 400; ++i) { const d u = i / 400.0; const P z = pt (-126 + 252 * u, q * lid (secs * (1 - u))); a.lineTo (z); i ? l.lineTo (z) : l.startNewSubPath (z); } a.lineTo (pt (126, q * 72)); a.closeSubPath(); G->setGradientFill (juce::ColourGradient (C (.50, 0), pt (0, q * Th), C (.12, 0), pt (0, q * 72), false)); G->fillPath (a); stk (l, 1, 2.0, 1, false); }
}
// Glue: slow. How hard it holds, a moment ago
d slow (d ago) { d s = 0; for (d t : now.age) { const d q = t - ago; if (q > 0) s += (1 - exp (-q / .14)) * exp (-q / .75); } return tanh (.85 * s); }
d soft (d ago) { d s = 0, w = 0; for (int k = -24; k <= 24; ++k) { const d q = gau (k, 11); s += q * loudBefore (mx (0, ago + k * .0125)); w += q; } return s / w; }
// 1487: the bars are woven into one cloth, and all of it sinks and rises as one
void glueCloth (const std::vector<d>& v, d T)
{
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.1 * v[2], hold = slow (0), all = 1 - .50 * hold * (1 - 1 / rt); auto h = [&] (d u) { const d ago = secs * (1 - u), e = 64 * pow (soft (ago), .8); return (6 + 62 * tanh ((e > Th ? Th + (e - Th) / mix (1, rt, .5) : e) * g * 1.45 / 62)) * all; };
    for (int i = 0; i <= bars; ++i) { const d u = i / (d) bars, x = -124 + 248 * u, o = h (u); ln (x, -o, x, o, .42 + .20 * hs (floor ((T - secs * (1 - u)) * 54)), 1.5); } for (int q = -1; q <= 1; q += 2) for (int k = 1; k <= 5; ++k) plt (-126, 126, [&] (d u) { return q * h (u) * k / 5.0; }, k == 5 ? 1 : .22 + .10 * k, k == 5 ? 2.0 : 1.0, k == 5, 150, false); plt (-126, 126, [] (d) { return 0.0; }, .5, 1.0, 0, 8, false); plates (66 * all + 4 * (1 - all), .8);
}
// ---- second round (28 Dec, 04:36: "more like that digitally looking waveform in it as well"): the cloth of 1487 with the sound's bars in it, 1489-1495 ----
struct Cloth { d Th, rt, g, all; Cloth (const std::vector<d>& v) : Th (mix (9, 61, v[0])), rt (1 + 19 * v[1] * v[1]), g (1 + 1.1 * v[2]), all (1 - .50 * slow (0) * (1 - 1 / rt)) {}
    d h (d u) const { const d e = 64 * pow (soft (secs * (1 - u)), .8); return (6 + 62 * tanh ((e > Th ? Th + (e - Th) / mix (1, rt, .5) : e) * g * 1.45 / 62)) * all; }            // how high it stands there
    d bar (d u, d T) const { const d ago = secs * (1 - u); return mn (1, (.06 + 1.02 * pow (loudBefore (ago), .75)) * (.78 + .22 * hs (floor ((T - ago) * 54) + 400))); }          // the sound itself, as a part of that: 0..1
    void edge (d al = 1, d w = 2.0) const { for (int q = -1; q <= 1; q += 2) plt (-126, 126, [&] (d u) { return q * h (u); }, al, w, 1, 150, false); }
    void threads (d al, int n = 4) const { for (int q = -1; q <= 1; q += 2) for (int k = 1; k <= n; ++k) plt (-126, 126, [&] (d u) { return q * h (u) * k / (n + 1.0); }, al * (.6 + .4 * k / n), 1.0, 0, 120, false); plt (-126, 126, [] (d) { return 0.0; }, al, 1.0, 0, 8, false); }
    void press (d al = .8) const { plates (66 * all + 4 * (1 - all), al); } };
void at (int n, const std::function<void (d u, d x, int i)>& f) { for (int i = 0; i <= n; ++i) { const d u = i / (d) n; f (u, -124 + 248 * u, i); } }
void cloth1 (const std::vector<d>& v, d T) { const Cloth c (v); c.press(); c.threads (.42); at (104, [&] (d u, d x, int) { const d b = c.bar (u, T), o = c.h (u) * b; ln (x, -o, x, o, .55 + .45 * b, 1.7); }); c.edge(); }                                                      // 1489: bars under the threads
void cloth2 (const std::vector<d>& v, d T) { const Cloth c (v); c.press(); at (62, [&] (d u, d x, int) { const d H = c.h (u), b = mx (2, H * c.bar (u, T)); for (int q = -1; q <= 1; q += 2) for (d y = 1.8; y + 2.4 < H; y += 3.9) { const bool on = y < b; const bool top = on && y + 3.9 >= b; rc (x, q * (y + 1.3), 2.9, 2.6, top ? 1 : on ? .95 : .17, top, true, .4); } }); c.edge(); }   // 1490: small lamps
void cloth3 (const std::vector<d>& v, d T) { const Cloth c (v); const int rows = 9; c.press(); at (52, [&] (d u, d x, int) { const d H = c.h (u), b = c.bar (u, T), cell = H / rows; for (int q = -1; q <= 1; q += 2) for (int k = 0; k < rows; ++k) { const d on = cl ((b * rows - k) * 1.0); rc (x, q * (k + .5) * cell, 4.0, mx (.7, cell - .9), .12 + .85 * on, on > .02 && on < 1, true, .3); } }); c.edge(); }   // 1491: squares that stretch with the cloth
void cloth4 (const std::vector<d>& v, d T)   // 1492: everything in steps
{
    const Cloth c (v); const int n = 48; const d w = 252.0 / n; auto H = [&] (int i) { return mx (4, 4 * floor (c.h ((i + .5) / n) / 4 + .5)); }; c.press(); for (int i = 0; i < n; ++i) { const d x = -126 + w * i, h = H (i), b = mx (4, 4 * floor (h * c.bar ((i + .5) / n, T) / 4 + .5)); rc (x + w / 2, 0, w - 1.2, 2 * b, .80, 0, true, 0); for (int k = 4; k < h; k += 8) for (int q = -1; q <= 1; q += 2) ln (x, q * k, x + w, q * k, k < b ? 0 : .30, 1.0); }
    for (int q = -1; q <= 1; q += 2) { juce::Path p; for (int i = 0; i < n; ++i) { const d x = -126 + w * i, h = H (i); i ? p.lineTo (pt (x, q * h)) : p.startNewSubPath (pt (x, q * h)); p.lineTo (pt (x + w, q * h)); } G->setColour (C (1, 1)); G->strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::square)); }
}
void cloth5 (const std::vector<d>& v, d T)   // 1493: the sound as it came in, behind; the cloth lies over it and holds it down
{
    const Cloth c (v); at (104, [&] (d u, d x, int) { const d ago = secs * (1 - u), o = mn (68, 70 * pow (loudBefore (ago), .85) * (.80 + .20 * hs (floor ((T - ago) * 54) + 400)) + 1); ln (x, -o, x, o, .30, 1.6, 1); });
    for (int q = -1; q <= 1; q += 2) { juce::Path a; a.startNewSubPath (pt (-126, 0)); for (int i = 0; i <= 150; ++i) { const d u = i / 150.0; a.lineTo (pt (-126 + 252 * u, q * c.h (u) * .86)); } a.lineTo (pt (126, 0)); a.closeSubPath(); G->setColour (juce::Colour (0xff050506).withAlpha (.80f)); G->fillPath (a); } G->saveState(); G->addTransform (juce::AffineTransform::scale (1.0f, .86f)); c.threads (.50); at (104, [&] (d u, d x, int) { const d o = c.h (u) * c.bar (u, T); ln (x, -o, x, o, .95, 1.7); }); c.edge (1, 2.2); G->restoreState();
}
void cloth6 (const std::vector<d>& v, d T)   // 1494: the threads themselves swing with the sound
{
    const Cloth c (v); c.press(); for (int k = -4; k <= 4; ++k) { juce::Path p; for (int i = 0; i <= 420; ++i) { const d u = i / 420.0, ago = secs * (1 - u), b = c.bar (u, T), y = c.h (u) * (k / 5.0 + (1 - abs (k) / 5.0) * .62 * b * sin (TAU * 17 * (T - ago) + k * .22)); const P z = pt (-126 + 252 * u, y); i ? p.lineTo (z) : p.startNewSubPath (z); } G->setColour (C (k == 0 ? 1 : .80 - .12 * abs (k), 0)); G->strokePath (p, juce::PathStrokeType (k == 0 ? 1.6f : 1.1f, juce::PathStrokeType::curved)); } c.edge();
}
void cloth7 (const std::vector<d>& v, d T)   // 1495: bars above, cloth below, one line round both
{
    const Cloth c (v); c.press(); at (104, [&] (d u, d x, int) { const d h = c.h (u), o = h * c.bar (u, T); ln (x, -o, x, 0, .95, 1.7); ln (x, 0, x, h, .34, 1.2); }); for (int k = 1; k <= 5; ++k) plt (-126, 126, [&] (d u) { return c.h (u) * k / 6.0; }, .62, 1.0, 0, 120, false); ln (-126, 0, 126, 0, .7, 1.0); c.edge();
}
// 1488: the plates are soft and lie on the sound; bars and plates hang together and move slowly
void glueSoft (const std::vector<d>& v, d T)
{
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.1 * v[2], all = 1.12 - .40 * slow (0) * (1 - 1 / rt); auto lid = [&] (d u) { const d ago = secs * (1 - u), k = slow (ago) * (1 - 1 / rt), e = 64 * pow (soft (ago), .8) * g; return (mix ((12 + 54 * tanh (1.35 * e / 54)), Th + 6, .45 * k) + 1.5 * sin (u * 7 + T * 1.3)) * all; };
    for (int i = 0; i <= bars; ++i) { const d u = i / (d) bars, x = -124 + 248 * u, o = lid (u); G->setGradientFill (juce::ColourGradient (C (.95, 0), pt (x, -o), C (.95, 0), pt (x, o), false)); auto gr = juce::ColourGradient (C (1, 0), pt (x, -o), C (1, 0), pt (x, o), false); gr.addColour (.5, C (.18, 0)); G->setGradientFill (gr); G->drawLine ((float) x, (float) -o, (float) x, (float) o, 1.7f); }
    for (int q = -1; q <= 1; q += 2) { juce::Path a, l; a.startNewSubPath (pt (-126, q * 72)); for (int i = 0; i <= 240; ++i) { const d u = i / 240.0; const P z = pt (-126 + 252 * u, q * lid (u)); a.lineTo (z); i ? l.lineTo (z) : l.startNewSubPath (z); } a.lineTo (pt (126, q * 72)); a.closeSubPath(); G->setGradientFill (juce::ColourGradient (C (.46, 0), pt (0, q * 20), C (.12, 0), pt (0, q * 72), false)); G->fillPath (a); stk (l, 1, 2.6, 1, false); }
}
}
}
namespace
{
using namespace ss::ui; using RR = juce::Rectangle<float>;
struct Pic { int no; const char* name; const char* type; int mode; void (*f) (const std::vector<double>&, double); };
const std::vector<double> loopHits { 0, .6, 1.2, 1.8, 2.4, 2.85, 3.6, 4.2 }; constexpr double loop = 4.8;
double loudAt (double t) { double s = 0; for (int k = -1; k <= 1; ++k) for (size_t i = 0; i < loopHits.size(); ++i) { const double q = t - loopHits[i] - k * loop; if (q >= 0) s = juce::jmax (s, (i % 2 ? .72 : 1.0) * (.80 * std::exp (-q / .11) + .20 * std::exp (-q / .45))); } return s; }
void draw (juce::Graphics& g, RR box, const Pic& p, double t)
{
    const juce::Colour c (0xffb466e0); g.setColour (juce::Colour (0xff050506)); g.fillRoundedRectangle (box, 14.0f); std::vector<double> ages; for (int k = -1; k <= 0; ++k) for (double h : loopHits) if (t - h - k * loop >= 0) ages.push_back (t - h - k * loop); std::sort (ages.begin(), ages.end());
    fxart::Live l; const juce::String type (p.type); l.v = type == "Flanger" ? std::vector<double> { .5, .55, .75 } : type == "Compressor" ? std::vector<double> { .42, .62, .10 } : std::vector<double> { .30, .55, .62 }; for (size_t i = 0; i < 4; ++i) l.age[i] = i < ages.size() ? ages[i] : 9; l.mode = p.mode; l.T = type == "Flanger" ? t / 2.4 * (p.no ? 1.0 : 2.0) : t / loop * 5 / 1.1 ; l.past.resize (130); const double at = t * 60; l.pastAt = at - std::floor (at); for (int i = 0; i < 130; ++i) l.past[(size_t) i] = (float) loudAt ((std::floor (at) - (129 - i)) / 60.0); l.light = 1.0; l.level = loudAt (t);
    if (p.f == nullptr) { fxart::drawLive (g, box, type, c, l); return; }
    juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (box, 14.0f); g.reduceClipRegion (clip); const float k0 = juce::jmax (box.getWidth() / 246.0f, box.getHeight() / 138.0f); g.addTransform (juce::AffineTransform::scale (k0).translated (box.getCentreX(), box.getCentreY())); live::G = &g; live::col = c; live::shine = 1; live::pale = 0; for (int i = 0; i < 4; ++i) live::now.age[i] = l.age[i]; live::now.past = l.past; live::now.pastAt = l.pastAt; p.f (l.v, l.T); live::G = nullptr;
}
}
int v16Pictures (const juce::File& dir, const juce::String& how)
{
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; using namespace live; struct Set { const char* file; std::vector<Pic> p; }; const std::vector<Set> sets {
        { "Flanger", { { 0, "Classic (stays)", "Flanger", 0, nullptr }, { 1479, "Bars", "Flanger", 1, tzBars }, { 1480, "Line", "Flanger", 1, tzLine }, { 1481, "Rings", "Flanger", 1, tzRings } } },
        { "Hyper", { { 0, "Classic (stays)", "Hyper / Dimension", 1, nullptr }, { 1482, "Five rooms", "Hyper / Dimension", 0, wideRooms }, { 1483, "Wide hall", "Hyper / Dimension", 0, wideHall }, { 1484, "Fan", "Hyper / Dimension", 0, wideFan } } },
        { "Compressor Punchy", { { 0, "Clean (stays)", "Compressor", 0, nullptr }, { 1485, "The hit gets out, then the plates slam", "Compressor", 1, punchSlam }, { 1486, "The plates open for the hit", "Compressor", 1, punchShape } } },
        { "Compressor Glue", { { 0, "Clean (stays)", "Compressor", 0, nullptr }, { 1487, "One cloth", "Compressor", 2, glueCloth }, { 1488, "Soft plates", "Compressor", 2, glueSoft } } },
        { "Built", { { 0, "Punchy, built", "Compressor", 1, nullptr }, { 1485, "as picked", "Compressor", 1, punchSlam }, { 0, "Glue, built", "Compressor", 2, nullptr }, { 1487, "as picked", "Compressor", 2, glueCloth }, { 0, "Wide, built", "Hyper / Dimension", 0, nullptr }, { 1484, "as picked", "Hyper / Dimension", 0, wideFan } } },
        { "Glue A", { { 1487, "One cloth (your pick)", "Compressor", 2, glueCloth }, { 1489, "Bars in the cloth", "Compressor", 2, cloth1 }, { 1490, "Small lamps", "Compressor", 2, cloth2 }, { 1491, "Squares that stretch", "Compressor", 2, cloth3 } } },
        { "Glue B", { { 1492, "In steps", "Compressor", 2, cloth4 }, { 1493, "Cloth over the bars", "Compressor", 2, cloth5 }, { 1494, "Threads that swing", "Compressor", 2, cloth6 }, { 1495, "Bars above, cloth below", "Compressor", 2, cloth7 } } } };
    const auto only = juce::StringArray::fromTokens (how, "|", ""); for (const auto& s : sets)
    {
        if (only.size() > 1 && ! juce::String (s.file).contains (only[1])) continue;
        const bool one = s.p.size() == 3; const int cw = one ? 600 : 440, ch = one ? 336 : 248, gx = 24, lab = 54, cols = one ? 1 : 2, W = gx + cols * (cw + gx), rows = ((int) s.p.size() + cols - 1) / cols, H = gx + rows * (ch + lab); const double fps = 50.0 / 3.0; const int frames = only[0] == "film" ? (int) std::round (loop * fps) : 0; juce::Image im (juce::Image::RGB, W, H, true); FILE* ff = nullptr;
        if (frames > 0) { const auto out = dir.getChildFile (juce::String (s.file) + ".gif"); out.deleteFile(); ff = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + std::to_string (W) + "x" + std::to_string (H) + " -r 50/3 -i - -filter_complex \"[0:v]split[a][b];[a]palettegen=max_colors=64:stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle\" -loop 0 \"" + out.getFullPathName().toStdString() + "\"").c_str(), "w"); }
        const std::vector<double> stills { .02, .10, .34, .62, 1.24, 2.10 }; std::vector<unsigned char> raw ((size_t) (W * H * 3));
        for (int n = 0; n < (frames > 0 ? frames : (int) stills.size()); ++n)
        {
            const double t = frames > 0 ? n / fps : stills[(size_t) n]; { juce::Graphics g (im); g.fillAll (juce::Colours::black); for (size_t i = 0; i < s.p.size(); ++i) { const int at = (int) i; const RR b ((float) (gx + (at % cols) * (cw + gx)), (float) (gx + (at / cols) * (ch + lab)), (float) cw, (float) ch); draw (g, b, s.p[i], t); g.setColour (juce::Colours::white.withAlpha (s.p[i].no ? .92f : .45f)); g.setFont (body (17.0f, true)); g.drawText ((s.p[i].no ? juce::String (s.p[i].no) + "   " : juce::String()) + s.p[i].name, b.translated (4, 0).withTop (b.getBottom() + 6).withHeight (26), juce::Justification::centredLeft); } }
            if (ff == nullptr) { const auto f = dir.getChildFile (juce::String (s.file) + "_" + juce::String (n) + ".png"); f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); continue; }
            const juce::Image::BitmapData b (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const auto c = b.getPixelColour (x, y); raw[o++] = c.getRed(); raw[o++] = c.getGreen(); raw[o++] = c.getBlue(); } fwrite (raw.data(), 1, raw.size(), ff);
        }
        if (ff) pclose (ff); std::cout << s.file << std::endl;
    }
    return 0;
}
#ifdef V16_ALONE
int main (int argc, char** argv) { return v16Pictures (juce::File (argv[1]), argc > 2 ? argv[2] : ""); }
#endif
