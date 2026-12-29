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
// ---- third round (28 Dec, 05:19): Through-zero as the ribbons of 654 (the Triad chat's picture: they bend one way, stand straight and white at zero, bend the other way; the light runs through them four times a turn),
// in the look of the old 22 (squares) and 55 (LED wall): 1496-1502. Glue as the standard picture, bars between two plates, slow: 1503-1509 ----
struct Zero { d ph, D, one; explicit Zero (d T) : ph (T / 2), D (sin (TAU * ph)), one (exp (-pow (D / .14, 2))) {}
    d q (d x, d w, d pitch) const { return (x - 35.4 * D * sin (TAU * (w - .15))) / (pitch * (1 + .55 * D * sin (TAU * (w * .8 - .1)))); }   // which ribbon is there
    d x (d q_, d w, d pitch) const { return q_ * pitch * (1 + .55 * D * sin (TAU * (w * .8 - .1))) + 35.4 * D * sin (TAU * (w - .15)); }
    d light (d i, d w, d step) const { return pow (.5 + .5 * cos (TAU * ((w + .02) * 1.2 + i * step - ph * 4)), 2); } };
void px (d x, d y, d w, d h, d lum, d white, bool round = false) { if (lum < .015) return; G->setColour (col.interpolatedWith (juce::Colours::white, (float) cl (white)).withAlpha ((float) cl (lum))); const R b ((float) (x - w / 2), (float) (y - h / 2), (float) w, (float) h); if (round) G->fillEllipse (b); else G->fillRect (b); }
d steps (d v, int n) { return floor (cl (v) * n + .5) / n; }
void zero654 (const std::vector<d>&, d T) { const Zero z (T); const int rows = 44; for (int i = -26; i <= 26; ++i) for (int j = 0; j < rows; ++j) { const d w0 = (d) j / rows, w1 = (j + 1.06) / rows, gl = steps (z.light (i, w0, .06), 5), al = (.14 + .70 * gl + .7 * z.one) * (j % 2 ? .9 : 1); auto y = [] (d w) { return -69 + 138 * w; }; juce::Path p; p.addQuadrilateral ((float) z.x (i, w0, 10.4), (float) y (w0), (float) z.x (i + .62, w0, 10.4), (float) y (w0), (float) z.x (i + .62, w1, 10.4), (float) y (w1), (float) z.x (i, w1, 10.4), (float) y (w1)); G->setColour (col.interpolatedWith (juce::Colours::white, (float) mx (.80 * z.one, i % 4 == 0 ? .35 * gl : 0)).withAlpha ((float) cl (al))); G->fillPath (p); } }
template <class Fn> void grid (int nx, int ny, Fn f) { for (int i = 0; i < nx; ++i) for (int j = 0; j < ny; ++j) f (-123 + 246 * (i + .5) / nx, -69 + 138 * (j + .5) / ny, (j + .5) / ny, i, j); }
void zeroSquares (const std::vector<d>&, d T) { const Zero z (T); grid (52, 24, [&] (d x, d y, d w, int, int) { const d q = z.q (x, w, 26), c = pow (.5 + .5 * cos (TAU * q), 1.5), l = z.light (q, w, .15), v = steps (c * (.34 + .66 * l) + c * z.one, 6); px (x, y, 3.9, 4.9, .07 + .93 * v, mx (.9 * z.one * c, v > .82 ? 1 : .15 * v)); }); }                  // 1496
void zeroLamps (const std::vector<d>&, d T) { const Zero z (T); grid (48, 27, [&] (d x, d y, d w, int, int) { const d q = z.q (x, w, 26), c = pow (.5 + .5 * cos (TAU * q), 1.7), l = z.light (q, w, .15), v = cl (c * (.42 + .58 * l) + c * z.one), s = 1.1 + 3.4 * v; px (x, y, s, s, .12 + .88 * v, mx (.95 * z.one * c, sm ((v - .62) / .25)), true); }); }               // 1497
void zeroFine (const std::vector<d>&, d T) { const Zero z (T); grid (82, 46, [&] (d x, d y, d w, int, int) { const d q = z.q (x, w, 15.6); if (fr (q) > .62) { px (x, y, 2.3, 2.3, .05, 0); return; } const d v = steps (.12 + .88 * z.light (floor (q), w, .09) + z.one, 4); px (x, y, 2.3, 2.3, .16 + .84 * v, mx (.9 * z.one, v > .95 ? .85 : 0)); }); }                                    // 1498
void zeroBands (const std::vector<d>&, d T) { const Zero z (T); grid (52, 24, [&] (d x, d y, d w, int i, int) { const d f = 1 - w, dl = 13 * sin (TAU * (i / 52.0 * .55 - z.ph * 2)), c = pow (abs (cos (PI * f * dl)), 2), at0 = exp (-pow (dl / 1.1, 2)), v = steps (c, 6) * (1 - .25 * f); px (x, y, 3.9, 4.9, .05 + .95 * v, mx (.9 * at0, c > .95 ? .9 : 0)); }); }                              // 1499
void zeroRibbonBlocks (const std::vector<d>&, d T)   // 1500: the ribbons themselves, lit in large blocks as in 22
{
    const Zero z (T); const int rows = 24; for (int i = -20; i <= 20; ++i) for (int j = 0; j < rows; ++j) { const d w0 = (d) j / rows, w1 = (j + .84) / rows, f = 1 - (j + .5) / rows, dl = 8 + 6 * sin (TAU * (i / 22.0 + z.ph * 4)), l = pow (abs (cos (PI * f * dl)), 2), v = steps (l, 5); auto y = [] (d w) { return -69 + 138 * w; }; juce::Path p; p.addQuadrilateral ((float) z.x (i, w0, 13), (float) y (w0), (float) z.x (i + .74, w0, 13), (float) y (w0), (float) z.x (i + .74, w1, 13), (float) y (w1), (float) z.x (i, w1, 13), (float) y (w1)); G->setColour (col.interpolatedWith (juce::Colours::white, (float) mx (.85 * z.one, l > .95 ? .9 : 0)).withAlpha ((float) cl (.09 + .86 * v + .7 * z.one))); G->fillPath (p); }
}
void zeroStrings (const std::vector<d>&, d T) { const Zero z (T); const int rows = 27; for (int i = -22; i <= 22; ++i) for (int j = 0; j < rows; ++j) { const d w = (j + .5) / rows, l = z.light (i, w, .06), v = cl (.30 + .70 * l + z.one), s = 1.4 + 2.9 * v; px (z.x (i, w, 10.4), -69 + 138 * w, s, s, .14 + .86 * v, mx (.92 * z.one, sm ((v - .72) / .22)), true); } }                                 // 1501: strings of lamps
void zeroDither (const std::vector<d>&, d T)   // 1502: only on or off, as on the first computers
{
    static const int b[4][4] { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } }; const Zero z (T); grid (90, 50, [&] (d x, d y, d w, int i, int j) { const d q = z.q (x, w, 26), c = .5 + .5 * cos (TAU * q), v = cl (c * (.24 + .76 * z.light (q, w, .15)) * 1.10 + c * c * z.one), th = (b[j % 4][i % 4] + .5) / 16; if (v > th) px (x, y, 2.5, 2.5, 1, mx (.95 * z.one, v > .86 ? 1 : 0)); });
}
// Glue in the standard look
struct Press { d Th, rt, g, hold, plate; Press (const std::vector<d>& v) : Th (mix (9, 61, v[0])), rt (1 + 19 * v[1] * v[1]), g (1 + 1.1 * v[2]), hold (cl ((slow (0) - .16) / .56) * (1 - 1 / rt) * 1.1), plate (mix (66, Th + 2, sm (hold))) {}
    d e (d ago, d T) const { return 64 * pow (loudBefore (ago), .9) * (.80 + .20 * hs (floor ((T - ago) * 54) + 400)); } };
void bar (d x, d o, d al, bool cap, d w = 1.7) { ln (x, -o, x, o, al, w); if (cap) for (int q = -1; q <= 1; q += 2) ln (x, q * mx (0, o - 3), x, q * o, 1, w + .2, 1); }
void glueSlow (const std::vector<d>& v, d T) { const Press p (v); at (104, [&] (d u, d x, int) { const d ago = secs * (1 - u), e = mix (p.e (ago, T), 64 * pow (soft (ago), .8), .35) * p.g, o = mn (p.plate - 1.5, e * (1 - .30 * p.hold) + 2); bar (x, o, o > p.plate - 6 ? 1 : .55 + .3 * p.hold, o > p.plate - 6); }); plates (p.plate); }                                                                 // 1503
void glueRide (const std::vector<d>& v, d T) { const Press p (v); const d now = 18 + 46 * sm (cl ((slow (0) - .10) / .66)); at (104, [&] (d u, d x, int) { const d ago = secs * (1 - u), r = cl (pow (loudBefore (ago), .55)) * (.86 + .14 * hs (floor ((T - ago) * 54) + 400)), o = (now - 2) * (.34 + .66 * r); bar (x, o, .50 + .45 * r, r > .80); }); plates (now); }                                              // 1504
void glueBend (const std::vector<d>& v, d T)   // 1505: the plates bend softly over the bars
{
    const Press p (v); auto lid = [&] (d u) { return 15 + 45 * tanh (1.9 * soft (secs * (1 - u))) * (1 - .30 * p.hold); }; at (104, [&] (d u, d x, int) { const d ago = secs * (1 - u), r = cl (pow (loudBefore (ago), .6)) * (.84 + .16 * hs (floor ((T - ago) * 54) + 400)), o = (lid (u) - 3) * (.30 + .70 * r); bar (x, o, .52 + .43 * r, r > .80); });
    for (int q = -1; q <= 1; q += 2) { juce::Path a, l; a.startNewSubPath (pt (-126, q * 72)); for (int i = 0; i <= 160; ++i) { const d u = i / 160.0; const P z = pt (-126 + 252 * u, q * lid (u)); a.lineTo (z); i ? l.lineTo (z) : l.startNewSubPath (z); } a.lineTo (pt (126, q * 72)); a.closeSubPath(); G->setGradientFill (juce::ColourGradient (C (.50, 0), pt (0, q * 22), C (.12, 0), pt (0, q * 72), false)); G->fillPath (a); stk (l, 1, 2.0, 1, false); }
}
void glueHills (const std::vector<d>& v, d T) { const Press p (v); at (104, [&] (d u, d x, int) { const d ago = secs * (1 - u), o = mn (p.plate - 1.5, 62 * tanh (1.9 * soft (ago)) * (.94 + .06 * hs (floor ((T - ago) * 54) + 400)) * (1 - .25 * p.hold) + 4); auto gr = juce::ColourGradient (C (1, 0), pt (x, -o), C (1, 0), pt (x, o), false); gr.addColour (.5, C (.22, 0)); G->setGradientFill (gr); G->drawLine ((float) x, (float) -o, (float) x, (float) o, 1.7f); if (o > p.plate - 7) for (int q = -1; q <= 1; q += 2) ln (x, q * (o - 3), x, q * o, 1, 1.9, 1); }); plates (p.plate); }   // 1506
void glueThree (const std::vector<d>& v, d T)   // 1507: three sounds under one press
{
    const Press p (v); at (104, [&] (d u, d x, int i) { const d ago = secs * (1 - u); const int k = i % 3; const d l = k == 0 ? loudBefore (ago) : k == 1 ? .80 * loudBefore (mn (2.1, ago + .30)) : .34 + .16 * sin (TAU * (T - ago) * .8), e = 64 * pow (cl (l), .8) * (.82 + .18 * hs (floor ((T - ago) * 54) + 400 + 90 * k)) * (1 - .32 * p.hold) + 2, o = mn (p.plate - 1.5, e); const bool cap = o > p.plate - 6; const d w = 1.8; if (k == 1) { G->setColour (juce::Colours::white.withAlpha (.62f)); G->drawLine ((float) x, (float) -o, (float) x, (float) o, (float) w); } else ln (x, -o, x, o, k == 0 ? 1 : .42, w); if (cap) for (int q = -1; q <= 1; q += 2) ln (x, q * (o - 3), x, q * o, 1, w + .2, 1); }); plates (p.plate);
}
void glueThick (const std::vector<d>& v, d T) { const Press p (v); at (62, [&] (d u, d x, int) { const d ago = secs * (1 - u), e = mix (p.e (ago, T), 64 * pow (soft (ago), .8), .35 + .35 * p.hold) * p.g, o = mn (p.plate - 1.5, e * (1 - .22 * p.hold) + 2); bar (x, o, .55 + .4 * p.hold, o > p.plate - 6, mix (1.4, 3.7, sm (p.hold))); }); plates (p.plate); }                                          // 1508: pressed together until they touch
void glueLamps (const std::vector<d>& v, d T) { const Press p (v); at (62, [&] (d u, d x, int) { const d ago = secs * (1 - u), e = mix (p.e (ago, T), 64 * pow (soft (ago), .8), .35) * p.g, o = mx (3, mn (p.plate - 1.5, e * (1 - .28 * p.hold) + 2)); for (int q = -1; q <= 1; q += 2) for (d y = 1.8; y + 2.4 < p.plate; y += 3.9) { const bool on = y < o, top = on && y + 3.9 >= o; rc (x, q * (y + 1.3), 2.9, 2.6, on ? 1 : .13, top, true, .4); } }); plates (p.plate); }    // 1509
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
// ---- 659 to 661, from the Triad chat (branch v27, Tests/Mock49.h, Thomas's own repository): its three pictures for the Compressor, here in this window's shape, to put beside 1485 ----
namespace bands
{
using namespace ss::ui::live; using R = juce::Rectangle<float>;
using P = juce::Point<float>; using Path = juce::Path; using Gl = juce::PathStrokeType; using C = juce::Colour;
constexpr float pw = 480, ph = 270, my = ph / 2, pi = 3.14159265f, tau_ = 6.2831853f; constexpr double loopT = 4.8;
inline C lit() { return col.brighter (.1f); }
inline C pur (float a) { return lit().withMultipliedAlpha (a); }
inline C W (float a) { return juce::Colours::white.withAlpha (a); }
inline float ease (double t, double a, double b) { const double q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (q * q * (3 - 2 * q)); }
inline void line (juce::Graphics& g, std::initializer_list<P> q, C c, float w) { Path p; bool on = false; for (auto z : q) { if (on) p.lineTo (z); else p.startNewSubPath (z); on = true; } g.setColour (c); g.strokePath (p, Gl (w, Gl::curved, Gl::rounded)); }
inline float beatEnv (double t, double every = .6, float fall = .17f) { const double q = std::fmod (t + 48, every); return (float) (std::exp (-q / fall) * (1 - std::exp (-q / .006))); }
inline float rnd (int i) { const double v = std::sin (i * 12.9898 + 4.1) * 43758.5453; return (float) (v - std::floor (v)); }
void bandsA (juce::Graphics& g, int m, double t)
{
    const float ce = 62, top = 122; const auto gate = [&] (double tt) { const double q = std::fmod (tt + 48, .6); return m == 0 ? (q < .055 ? 0.0f : (float) (std::exp (-(q - .055) / .20) * (1 - std::exp (-(q - .055) / .010)))) : .55f + .25f * (float) std::sin (tau_ * (tt / 2.4)); }; const float now = gate (t), plate = m == 0 ? top - (top - ce) * now : 74 + 10 * (float) std::sin (tau_ * t / 2.4); const int n = m == 0 ? 69 : 110; Path up, dn;
    for (int i = 0; i <= n; ++i) { const float u = (float) i / (float) n, x = pw * u; const double at = t - 2.0 * (1 - u), q = std::fmod (at + 48, .6); const float e = 118 * beatEnv (at, .6, .20f) + 8; if (m == 0) { const bool hit = q < .055; const float o = hit ? juce::jmin (top, e * 1.12f) : juce::jmin (e, ce * (.92f + .10f * rnd (i))); g.setColour (hit ? W (1) : pur (e > ce ? .95f : .55f)); g.fillRoundedRectangle (R (hit ? 4.4f : 3.4f, 2 * o).withCentre ({ x, my }), 1.6f); } else { const float slow = 58 + 10 * (float) std::sin (tau_ * at / 2.4), o = slow * (.72f + .28f * beatEnv (at, .6, .30f)); g.setColour (pur (.16f)); g.fillRect (R (1.6f, 2 * o).withCentre ({ x, my })); if (i) { up.lineTo (x, my - o); dn.lineTo (x, my + o); } else { up.startNewSubPath (x, my - o); dn.startNewSubPath (x, my + o); } } }
    if (m == 1) { Path b (up); for (int i = n; i >= 0; --i) { const float u = (float) i / (float) n; const double at = t - 2.0 * (1 - u); b.lineTo (pw * u, my + (58 + 10 * (float) std::sin (tau_ * at / 2.4)) * (.72f + .28f * beatEnv (at, .6, .30f))); } b.closeSubPath(); g.setColour (pur (.35f)); g.fillPath (b); g.setColour (lit()); g.strokePath (up, Gl (2.8f, Gl::curved, Gl::rounded)); g.strokePath (dn, Gl (2.8f, Gl::curved, Gl::rounded)); }
    for (int s : { -1, 1 }) { const float y = my + (float) s * plate; g.setGradientFill ({ pur (.42f), 0, y, pur (.06f), 0, my + (float) s * my, false }); g.fillRect (R (0, s < 0 ? 0 : y, pw, my - plate)); g.setColour (W (1)); g.fillRect (R (0, y - 1.6f, pw, 3.2f)); }
}
void bandsB (juce::Graphics& g, int m, double t)
{
    const int n = 16; const double q = std::fmod (t + 48, .6); if (m == 0) { const float out = q < .05 ? ease (q, 0, .05) : (float) std::exp (-(q - .05) / .045), sq = (float) (q < .05 ? 0 : std::exp (-(q - .05) / .16)); for (int s : { -1, 1 }) { const float y = my + (float) s * (30 + 96 * (q < .06 ? 1.0f : 1 - sq)); g.setColour (W (.9f)); g.fillRoundedRectangle (R (pw - 40, 4).withCentre ({ pw / 2, y }), 2); g.setColour (pur (.13f)); g.fillRect (R (20, s < 0 ? 0 : y, pw - 40, s < 0 ? y : ph - y)); } const int hit = (int) std::floor (t / .6); for (int i = 0; i < n; ++i) { const float x = 38 + (pw - 76) * (float) i / (n - 1), way = (rnd (i + 31 * (hit % 8)) - .5f) * 2, y = my + way * 104 * out; for (int k = 1; k <= 5; ++k) { g.setColour (pur (.16f * out)); const float s = 15 - 1.6f * (float) k; g.fillEllipse (R (s, s).withCentre ({ x, my + way * 104 * out * (1 - .16f * (float) k) })); } g.setColour (lit().interpolatedWith (W (1), out)); g.fillEllipse (R (16, 16).withCentre ({ x, y })); } }
    else { const auto at = [&] (float u) { return P (38 + (pw - 76) * u, my + 46 * std::sin (tau_ * (.75f * u - (float) (t / loopT * 2))) * (.75f + .25f * beatEnv (t, .6, .4f)) + 10 * std::sin (tau_ * (2.0f * u + (float) (t / loopT)))); }; Path p; for (int i = 0; i <= 160; ++i) { const P z = at ((float) i / 160); if (i) p.lineTo (z); else p.startNewSubPath (z); } for (int k = 4; k > 0; --k) { g.setColour (pur (.07f)); g.strokePath (p, Gl (12.0f + 12.0f * (float) k, Gl::curved, Gl::rounded)); } g.setColour (pur (.75f)); g.strokePath (p, Gl (11, Gl::curved, Gl::rounded)); for (int i = 0; i < n; ++i) { const P z = at ((float) i / (n - 1)); g.setColour (lit().interpolatedWith (W (1), .35f + .4f * beatEnv (t, .6, .3f))); g.fillEllipse (R (21, 21).withCentre (z)); } }
}
void bandsC (juce::Graphics& g, int m, double t)
{
    const P c (pw / 2, my); if (m == 0) { const double q = std::fmod (t + 48, .6); const float burst = (float) (1 - std::exp (-q / .05)), a = (float) std::exp (-q / .13), hold = q < .07 ? 118.0f : 58 + 60 * (float) (1 - std::exp (-(q - .07) / .25)) * 1.0f, squeeze = q < .07 ? 0.0f : ease (q, .07, .12); for (int i = 0; i < 40; ++i) { const float th = tau_ * (float) i / 40; const P d (std::cos (th), std::sin (th)); const float r0 = 52, r1 = 52 + (70 + 120 * rnd (i)) * burst; line (g, { c + P (d.x * r0 * 1.0f, d.y * r0), c + P (d.x * r1 * 1.25f, d.y * juce::jmin (r1, 130.0f)) }, W (a), 2.6f); } const float rr = q < .07 ? 40 + 40 * burst : 80 - 34 * squeeze + 0 * hold; g.setColour (pur (.30f)); g.fillEllipse (R (2 * rr, 2 * rr).withCentre (c)); g.setColour (lit().interpolatedWith (W (1), a)); g.drawEllipse (R (2 * rr, 2 * rr).withCentre (c), 4); const float jaw = q < .07 ? 150.0f : 150 - 92 * squeeze + 70 * ease (q, .2, .6); for (int s : { -1, 1 }) { Path j; const float x = c.x + (float) s * jaw; j.addCentredArc (c.x, c.y, jaw, juce::jmin (jaw, 120.0f), 0, (s > 0 ? pi / 2 : -pi / 2) - .8f, (s > 0 ? pi / 2 : -pi / 2) + .8f, true); g.setColour (W (.95f)); g.strokePath (j, Gl (6, Gl::curved, Gl::rounded)); juce::ignoreUnused (x); } }
    else { const float near_ = .5f + .5f * (float) std::sin (tau_ * t / 2.4), gap = 118 - 52 * near_, b = 6 * beatEnv (t, .6, .4f); const auto each = [&] (float more, C col) { g.setColour (col); for (int i = 0; i < 4; ++i) { const float r = 56 + 6 * std::sin ((float) i * 1.7f + tau_ * (float) (t / loopT)) + b + more; const P z (c.x + gap * ((float) i - 1.5f), c.y + 8 * std::sin (tau_ * (float) (t / loopT) + (float) i)); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); } }; each (12, C (0xff241a30)); each (4, lit().brighter (.25f)); each (0, C (0xff3c2a50)); for (int i = 0; i < 4; ++i) { const P z (c.x + gap * ((float) i - 1.5f), c.y + 8 * std::sin (tau_ * (float) (t / loopT) + (float) i)); g.setColour (W (.35f + .5f * beatEnv (t, .6, .3f))); g.fillEllipse (R (12, 12).withCentre (z)); } }
}
// the Clipper: 650 (Tests/Mock49.h), 685 and 692 (Tests/Mock51.h)
inline float clipOf (float x, int mode, float knee = .55f) { const float a = std::abs (x), s = x < 0 ? -1.0f : 1.0f; if (mode == 1) return s * juce::jmin (1.0f, a); if (mode == 2) return s * std::tanh (a * 1.5f) / std::tanh (1.5f) * (x > 0 ? 1.0f : .84f) * .98f; const float k = 1 - knee; return s * (a <= k ? a : k + knee * std::tanh ((a - k) / knee)); }
constexpr float ce = 84; inline float ampAt (double t) { return .62f + 1.05f * beatEnv (t); }
inline float rawAt (float x, double t) { return ampAt (t) * std::sin (tau_ * (2.5f * x / pw - (float) (t / loopT * 3))); }
inline Path waveOf (int m, double t, bool closed, float late = 0) { Path p; for (int i = 0; i <= 640; ++i) { const float x = (float) i, r = rawAt (x, t - late); const P z (x, my - clipOf (r, m) * ce); if (i) p.lineTo (z); else p.startNewSubPath (z); } if (closed) { p.lineTo (pw, my); p.lineTo (0, my); p.closeSubPath(); } return p; }
inline void uncut (juce::Graphics& g, double t) { Path p; for (int i = 0; i <= 320; ++i) { const float x = 2.0f * (float) i; const P z (x, my - rawAt (x, t) * ce); if (i) p.lineTo (z); else p.startNewSubPath (z); } g.setColour (W (.20f)); g.strokePath (p, Gl (1.1f)); }
inline std::vector<std::pair<float, float>> tops (double t, int sign) { std::vector<std::pair<float, float>> o; float from = -1; for (int i = 0; i <= 640; ++i) { const bool on = rawAt ((float) i, t) * (float) sign > 1; if (on && from < 0) from = (float) i; if ((! on || i == 640) && from >= 0) { o.push_back ({ from, (float) i }); from = -1; } } return o; }
void bandsHard (juce::Graphics& g, int n, double t)
{
    const auto body = [&] (float a) { g.setColour (pur (a)); g.fillPath (waveOf (1, t, true)); }; const auto edge = [&] (float w) { g.setColour (lit()); g.strokePath (waveOf (1, t, false), Gl (w, Gl::mitered)); };
    if (n == 1) { uncut (g, t); body (.26f); edge (3); for (int q : { 1, -1 }) for (const auto& z : tops (t, q)) { const double since = std::fmod (t + 48, .6); const float fly = 9 + 46 * (float) since, a = juce::jlimit (0.0f, 1.0f, 1.5f - (float) since * 2.6f); Path cap; cap.startNewSubPath (z.first, my - (float) q * (ce + fly)); for (float x = z.first; x <= z.second; x += 2) cap.lineTo (x, my - rawAt (x, t) * ce - (float) q * fly); cap.lineTo (z.second, my - (float) q * (ce + fly)); cap.closeSubPath(); g.setColour (W (.85f * a)); g.fillPath (cap); g.setColour (W (1)); g.fillRect (R (z.first - 3, my - (float) q * ce - 2, z.second - z.first + 6, 4)); } for (int q : { -1, 1 }) { g.setColour (W (.55f)); g.fillRect (R (0, my + (float) q * ce - .7f, pw, 1.4f)); } }
}
void bandsAnalog (juce::Graphics& g, int n, double t)
{
    const auto line_ = [&] (float w, bool) { g.setColour (lit().brighter (.4f)); g.strokePath (waveOf (2, t, false), Gl (w, Gl::curved, Gl::rounded)); }; const auto fill = [&] (float a) { g.setColour (pur (a)); g.fillPath (waveOf (2, t, true)); };
    if (n == 3) { for (int i = 7; i > 0; --i) { g.setColour (pur (.34f - .042f * (float) i)); g.strokePath (waveOf (2, t, false, .030f * (float) i), Gl (3.0f + 3.4f * (float) i, Gl::curved, Gl::rounded)); } fill (.16f); line_ (2.6f, false); }
}
void bandsSoft (juce::Graphics& g, int m, double t)
{
    const float amp = .62f + 1.05f * beatEnv (t), ce = 84; const auto raw = [&] (float x) { return amp * std::sin (tau_ * (2.5f * x / pw - (float) (t / loopT * 3))); }; const auto lift = [&] (float x) { return m == 0 ? 22 * std::tanh (1.5f * std::pow (juce::jmax (0.0f, std::abs (raw (x)) - .35f), 2.0f)) : 0.0f; }; Path was, w; for (int i = 0; i <= 400; ++i) { const float x = pw * (float) i / 400, r = raw (x), y = clipOf (r, m) * ce + (r < 0 ? -1.0f : 1.0f) * lift (x) * .92f; const P a (x, my - r * ce), b (x, my - y); if (i) { was.lineTo (a); w.lineTo (b); } else { was.startNewSubPath (a); w.startNewSubPath (b); } } Path body (w); body.lineTo (pw, my); body.lineTo (0, my); body.closeSubPath();
    if (m == 2) for (int q : { -1, 1 }) { const float y = my - ce * (float) q; g.setGradientFill ({ pur (.10f + .34f * juce::jmin (1.0f, amp)), 0, y, pur (0), 0, y - 46.0f * (float) q, false }); g.fillRect (R (0, q > 0 ? y - 46 : y, pw, 46)); g.setGradientFill ({ pur (.10f + .34f * juce::jmin (1.0f, amp)), 0, y, pur (0), 0, y + 60.0f * (float) q, false }); g.fillRect (R (0, q > 0 ? y : y - 60, pw, 60)); }
    g.setColour (pur (m == 2 ? .34f : .24f)); g.fillPath (body); g.setColour (W (.20f)); g.strokePath (was, Gl (1.1f)); if (m == 2) for (int i = 4; i > 0; --i) { g.setColour (pur (.10f)); g.strokePath (w, Gl (3.0f + 4.0f * (float) i, Gl::curved, Gl::rounded)); } g.setColour (m == 2 ? lit().brighter (.35f) : lit()); g.strokePath (w, Gl (3, m == 1 ? Gl::mitered : Gl::curved));
    if (m == 1) { for (int q : { -1, 1 }) { g.setColour (W (.85f)); g.fillRect (R (0, my - ce * (float) q - (q > 0 ? 7.0f : -3.0f), pw, 4)); } bool in = false; for (int i = 0; i <= 640; ++i) { const float r = raw ((float) i); const bool o = std::abs (r) > 1; if (o) { g.setColour (W (1)); g.fillRect (R ((float) i, my - (r > 0 ? ce : -ce) - 1.8f, 1.6f, 3.6f)); } if (o != in) { const float y = my - (r > 0 ? ce : -ce), d = r > 0 ? -1.0f : 1.0f; for (int s = 0; s < 3; ++s) line (g, { { (float) i + (float) (s - 1) * 5, y + d * 9 }, { (float) i + (float) (s - 1) * 11, y + d * (15 + 14 * juce::jmin (1.0f, amp - .9f)) } }, W (.8f), 1.7f); in = o; } } }
    if (m == 0) for (int q : { -1, 1 }) { Path c; for (int i = 0; i <= 320; ++i) { const float x = pw * (float) i / 320, r = raw (x), up = r * (float) q > 0 ? lift (x) : 0.0f; const P a (x, my - (float) q * (ce + 5 + up)); if (i) c.lineTo (a); else c.startNewSubPath (a); } g.setColour (W (.80f)); g.strokePath (c, Gl (2.2f, Gl::curved, Gl::rounded)); }
}
template <void (*F) (juce::Graphics&, int, double), int mode> void show (const std::vector<d>&, d T) { juce::Graphics::ScopedSaveState keep (*G); G->addTransform (juce::AffineTransform::translation (-pw / 2, -ph / 2).scaled (246.0f / pw)); F (*G, mode, T * 1.056); }
}

std::vector<double> loopHits { 0, .6, 1.2, 1.8, 2.4, 2.85, 3.6, 4.2 }; constexpr double loop = 4.8;
double loudAt (double t) { double s = 0; for (int k = -1; k <= 1; ++k) for (size_t i = 0; i < loopHits.size(); ++i) { const double q = t - loopHits[i] - k * loop; if (q >= 0) s = juce::jmax (s, (i % 2 ? .72 : 1.0) * (.80 * std::exp (-q / .11) + .20 * std::exp (-q / .45))); } return s; }
void draw (juce::Graphics& g, RR box, const Pic& p, double t)
{
    const juce::Colour c (0xffb466e0); g.setColour (juce::Colour (0xff050506)); g.fillRoundedRectangle (box, 14.0f); std::vector<double> ages; for (int k = -1; k <= 0; ++k) for (double h : loopHits) if (t - h - k * loop >= 0) ages.push_back (t - h - k * loop); std::sort (ages.begin(), ages.end());
    fxart::Live l; const juce::String type (p.type); l.v = type == "Flanger" ? std::vector<double> { .5, .55, .75 } : type == "Compressor" ? std::vector<double> { .42, .62, .10 } : type == "Clipper" ? std::vector<double> { .967, .35, .167 } : std::vector<double> { .30, .55, .62 }; for (size_t i = 0; i < 4; ++i) l.age[i] = i < ages.size() ? ages[i] : 9; l.mode = p.mode; l.T = type == "Flanger" ? (p.no == 0 && p.mode == 1 ? t / 4.8 : t / 2.4 * (p.no ? 1.0 : 2.0)) : t / loop * 5 / 1.1 ; l.past.resize (130); const double at = t * 60; l.pastAt = at - std::floor (at); for (int i = 0; i < 130; ++i) l.past[(size_t) i] = (float) loudAt ((std::floor (at) - (129 - i)) / 60.0); l.light = 1.0; l.level = loudAt (t);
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
        { "Both Punchy", { { 1485, "Sound Stitch, your pick", "Compressor", 1, punchSlam }, { 659, "Bands: columns", "Compressor", 1, bands::show<bands::bandsA, 0> }, { 660, "Bands: beads", "Compressor", 1, bands::show<bands::bandsB, 0> }, { 661, "Bands: rings", "Compressor", 1, bands::show<bands::bandsC, 0> } } },
        { "All Built", { { 0, "Clipper, Soft   650", "Clipper", 0, nullptr }, { 0, "Clipper, Hard   685", "Clipper", 1, nullptr }, { 0, "Clipper, Analog   692", "Clipper", 2, nullptr }, { 0, "Compressor, Clean   as before", "Compressor", 0, nullptr }, { 0, "Compressor, Punchy   659", "Compressor", 1, nullptr }, { 0, "Compressor, Glue   1506", "Compressor", 2, nullptr }, { 0, "Flanger, Through-zero   1496", "Flanger", 1, nullptr }, { 0, "Hyper, Wide   1484", "Hyper / Dimension", 0, nullptr } } },
        { "Cut Built", { { 0, "Soft, built", "Clipper", 0, nullptr }, { 650, "as picked", "Clipper", 0, bands::show<bands::bandsSoft, 0> }, { 0, "Hard, built", "Clipper", 1, nullptr }, { 685, "as picked", "Clipper", 1, bands::show<bands::bandsHard, 1> }, { 0, "Analog, built", "Clipper", 2, nullptr }, { 692, "as picked", "Clipper", 2, bands::show<bands::bandsAnalog, 3> } } },
        { "Press Built", { { 0, "Punchy, built", "Compressor", 1, nullptr }, { 659, "as picked", "Compressor", 1, bands::show<bands::bandsA, 0> }, { 0, "Glue, built", "Compressor", 2, nullptr }, { 1506, "as picked", "Compressor", 2, glueHills } } },
        { "Built", { { 0, "Through-zero, built", "Flanger", 1, nullptr }, { 1496, "as picked", "Flanger", 1, zeroSquares }, { 0, "Wide, built", "Hyper / Dimension", 0, nullptr }, { 1484, "as picked", "Hyper / Dimension", 0, wideFan } } },
        { "Zero A", { { 654, "yours, from the Triad chat", "Flanger", 1, zero654 }, { 1496, "Squares, like 22", "Flanger", 1, zeroSquares }, { 1497, "LED wall", "Flanger", 1, zeroLamps }, { 1498, "Small squares", "Flanger", 1, zeroFine } } },
        { "Zero B", { { 1499, "22 itself, through zero", "Flanger", 1, zeroBands }, { 1500, "Ribbons lit in blocks", "Flanger", 1, zeroRibbonBlocks }, { 1501, "Strings of lamps", "Flanger", 1, zeroStrings }, { 1502, "Only on or off", "Flanger", 1, zeroDither } } },
        { "Press A", { { 0, "Clean (stays)", "Compressor", 0, nullptr }, { 1503, "Slow plates", "Compressor", 2, glueSlow }, { 1504, "Plates ride on the bars", "Compressor", 2, glueRide }, { 1505, "Plates bend softly", "Compressor", 2, glueBend } } },
        { "Press B", { { 1506, "Bars like hills", "Compressor", 2, glueHills }, { 1507, "Three sounds, one press", "Compressor", 2, glueThree }, { 1508, "Pressed until they touch", "Compressor", 2, glueThick }, { 1509, "Small lamps", "Compressor", 2, glueLamps } } },
        { "Glue A", { { 1487, "One cloth (your pick)", "Compressor", 2, glueCloth }, { 1489, "Bars in the cloth", "Compressor", 2, cloth1 }, { 1490, "Small lamps", "Compressor", 2, cloth2 }, { 1491, "Squares that stretch", "Compressor", 2, cloth3 } } },
        { "Glue B", { { 1492, "In steps", "Compressor", 2, cloth4 }, { 1493, "Cloth over the bars", "Compressor", 2, cloth5 }, { 1494, "Threads that swing", "Compressor", 2, cloth6 }, { 1495, "Bars above, cloth below", "Compressor", 2, cloth7 } } } };
    const auto only = juce::StringArray::fromTokens (how, "|", ""); for (const auto& s : sets)
    {
        if (only.size() > 1 && ! juce::String (s.file).contains (only[1])) continue;
        loopHits = juce::String (s.file).startsWith ("Both") || juce::String (s.file).contains ("Built") ? std::vector<double> { 0, .6, 1.2, 1.8, 2.4, 3.0, 3.6, 4.2 } : juce::String (s.file).startsWith ("Press") ? std::vector<double> { 0, .45, .9, 1.2, 1.5, 1.95, 3.45, 4.05 } : std::vector<double> { 0, .6, 1.2, 1.8, 2.4, 2.85, 3.6, 4.2 }; const bool one = s.p.size() == 3; const int cw = one ? 600 : 440, ch = one ? 336 : 248, gx = 24, lab = 54, cols = one ? 1 : 2, W = gx + cols * (cw + gx), rows = ((int) s.p.size() + cols - 1) / cols, H = gx + rows * (ch + lab); const double fps = 50.0 / 3.0; const int frames = only[0] == "film" ? (int) std::round (loop * fps) : 0; juce::Image im (juce::Image::RGB, W, H, true); FILE* ff = nullptr;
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
