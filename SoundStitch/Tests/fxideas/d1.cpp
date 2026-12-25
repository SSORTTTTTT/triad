#include "kit.h"
namespace fxi
{
// ---- flanger, round 4: bent lines that keep pouring down ----
static d Bn() { return .3 + .7 * a; }                                               // always some bend, so it never stops flowing
static d fal (d i, d v, d gap, d A = 12) { return i * gap * (1 + .5 * Bn() * sin (TAU * (v * .8 - 2 * p))) + A * Bn() * sin (TAU * (v - p)); }
static d yv (d v) { return -66 + 132 * v; }
template <class A, class B> static void rib (A l, B r, juce::Colour c, d v0 = 0, d v1 = 1, int n = 44)
{ juce::Path q; for (int k = 0; k <= n; ++k) { const d v = mix (v0, v1, (d) k / n); const P z = pt (l (v), yv (v)); k ? q.lineTo (z) : q.startNewSubPath (z); } for (int k = n; k >= 0; --k) { const d v = mix (v0, v1, (d) k / n); q.lineTo (pt (r (v), yv (v))); } q.closeSubPath(); G->setColour (c); G->fillPath (q); }
static d drip (d v, d ph, int sp = 3, d k = 1.1, d pw = 4) { return pow (.5 + .5 * cos (TAU * (v * k - sp * p + ph)), pw); }   // light running down
template <class Fn> static void lit (Fn x, d ph, d base, d w, int wh = 0, int sp = 3, d k = 1.1, int n = 44) { for (int j = 0; j < n; ++j) { const d v = (d) j / n, v2 = (j + 1.0) / n, g = drip ((v + v2) / 2, ph, sp, k); ln (x (v), yv (v), x (v2), yv (v2) + .4, base + (1 - base) * g, w * (1 + .7 * g), wh); } }
Set flanger4() { return { "Flanger: round 4", "The bent ribbons, the slanted stripes, the mirrored lines and the checkerboard, now all pouring downwards like a waterfall. The bends are the flanger's notches sliding through.", "The bends get deeper. It keeps falling the whole time.", {
 V ("Wide ribbons falling", for (int i = -19; i <= 19; ++i) rib ([i] (d v) { return fal (i, v, 15); }, [i] (d v) { return fal (i + .56, v, 15); }, C (.85, i % 3 == 0));),
 V ("Slanted stripes falling", for (int i = -46; i <= 46; ++i) crv ([i] (d v) { return pt (fal (i, v, 7.2) + 66 * (v - .5), yv (v)); }, .45 + .45 * (i % 2 == 0), 1.7, i % 6 == 0, false, 0, 44, i % 6 == 0);),
 V ("Mirrored lines falling", for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 46; ++i) crv ([=] (d v) { return pt (s * (2.5 + i * 6 * (1 + .62 * Bn() * sin (TAU * (v * .8 - 2 * p))) + 10 * Bn() * (1 + sin (TAU * (v - p)))), yv (v)); }, .9, 1.6, i % 4 == 0, false, 0, 50, i % 4 == 0);),
 V ("Light runs down every line", for (int i = -36; i <= 36; ++i) lit ([i] (d v) { return fal (i, v, 7.6); }, hs (i) , .16, 1.7, i % 5 == 0);),
 V ("Light bands pour down the ribbons", for (int i = -19; i <= 19; ++i) for (int j = 0; j < 48; ++j) { const d v = j / 48.0, g = floor (drip (v + .02, i * .06, 3, 1.2, 2) * 5 + .5) / 5; const bool scale = j % 2 == 0; rib ([i] (d w) { return fal (i, w, 15); }, [i] (d w) { return fal (i + .6, w, 15); }, C (.14 * (scale ? 1 : .9), 0), v, v + 1.05 / 48, 1); if (g > 0) rib ([i] (d w) { return fal (i, w, 15); }, [i] (d w) { return fal (i + .6, w, 15); }, C (.92 * g * (scale ? 1 : .9), i % 4 == 0), v, v + 1.05 / 48, 1); }),
 V ("Mirrored ribbons falling", for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 20; ++i) { auto e = [s] (d k) { return [=] (d v) { return s * (2 + k * 14 * (1 + .6 * Bn() * sin (TAU * (v * .8 - 2 * p))) + 9 * Bn() * (1 + sin (TAU * (v - p)))); }; }; rib (e (i), e (i + .55), C (.86, i % 3 == 0)); }),
 V ("Wide ribbons on a slant", for (int i = -24; i <= 24; ++i) { auto e = [] (d k) { return [k] (d v) { return fal (k, v, 15, 9) + 90 * (v - .5); }; }; rib (e (i), e (i + .56), C (.4 + .5 * ((i + 30) % 2), i % 5 == 0)); }),
 V ("Broken into falling dashes", for (int i = -34; i <= 34; ++i) { const int sp = 4 + (i + 40) % 3; for (int q = -1; q < 6; ++q) { const d v0 = (q + fr (sp * p + hs (i))) / 5.0, L = .11; for (int k = 0; k < 5; ++k) { const d v = v0 + L * k / 5, w = v + L / 5; ln (fal (i, v, 7.6), yv (v), fal (i, w, 7.6), yv (w), .25 + .7 * (k + 1) / 5.0, 1.9, i % 5 == 0); } } }),
 V ("Spreads as it falls", for (int i = -22; i <= 22; ++i) lit ([i] (d v) { return i * (2.6 + 6.4 * v * v) * (1 + .42 * Bn() * sin (TAU * (v * .9 - 2 * p))) + 10 * Bn() * v * sin (TAU * (v - p)); }, .09 * i, .32, 1.6, i % 5 == 0, 3, 1);),
 V ("Pours around a stone", const d v0 = .47 + .07 * S (1), R = 15 + 17 * a; for (int i = -26; i < 26; ++i) lit ([=] (d v) { const d D = i * 5.4 + 2.7, e = exp (-pow ((v - v0) / .2, 2)); return D + sg (D) * R * e * exp (-abs (D) / 30) + 5 * Bn() * sin (TAU * (v - 2 * p)); }, hs (i), .26, 1.5, i % 6 == 0);),
 V ("Checkered ribbons falling", const d o = fr (4 * p); const int fl = (int) floor (4 * p); auto X = [] (d i, d v) { return fal (i, v, 16); }; for (int i = -18; i < 18; ++i) for (int j = -1; j < 9; ++j) if ((i + j - fl + 60) % 2 == 0) { const d v0 = (j + o) / 9, v1 = (j + 1 + o) / 9; rib ([&] (d v) { return X (i, v); }, [&] (d v) { return X (i + 1, v); }, C (.4 + .5 * pow (.5 + .5 * sin (i * .7 + TAU * (j / 9.0)), 2), i % 6 == 0), v0, v1, 5); }),
 V ("Falls towards you", for (int i = -9; i <= 9; ++i) { auto e = [] (d k) { return [k] (d v) { return k * (4 + 22 * v * v) * (1 + .4 * Bn() * sin (TAU * (v * .8 - 2 * p))) + 12 * v * Bn() * sin (TAU * (v - p)); }; }; for (int j = 0; j < 44; ++j) { const d v = j / 44.0, g = drip (sqrt (v), i * .05, 3, 1.5, 2); rib (e (i), e (i + .58), C (.18 + .75 * g, i % 4 == 0), v, v + 1.05 / 44, 1); } }),
 V ("Bent checkerboard falling", const d o = fr (2 * p); const int fl = (int) floor (2 * p); auto X = [] (d k, d v) { return fal (k, v, 15, 13); }; auto Y = [] (d k, d v) { return v + .07 * Bn() * sin (TAU * (k / 9 + p)); }; for (int i = -20; i < 20; ++i) for (int j = -2; j < 11; ++j) if ((i + j - fl + 60) % 2 == 0) { juce::Path q; const d v0 = (j + o) / 10, h = .1; auto pp = [&] (d k, d v) { const d w = Y (k, v); return pt (X (k, w), yv (w)); }; q.startNewSubPath (pp (i, v0)); for (int k = 0; k <= 4; ++k) q.lineTo (pp (i + 1, v0 + h * k / 4)); for (int k = 4; k >= 0; --k) q.lineTo (pp (i, v0 + h * k / 4)); q.closeSubPath(); G->setColour (C (.32 + .6 * drip (v0, i * .07, 2, 1, 1.5), (i + 36) % 7 == 0)); G->fillPath (q); }),
 V ("Beads falling down the lines", for (int i = -28; i <= 28; ++i) for (int j = -1; j < 17; ++j) { const d v = (j + fr ((3 + (i + 30) % 2) * p + hs (i))) / 16, g = drip (v, .11 * i, 2, 1, 2); dt (fal (i, v, 9.4), yv (v), .8 + 2 * g, .2 + .8 * g, i % 5 == 0); }),
 V ("Falling V shapes", for (int s = -1; s <= 1; s += 2) { Cut half (s > 0 ? 0 : -124, -70, 124, 140); for (int i = -11; i < 24; ++i) crv ([=] (d v) { const d x = i * 8.6 * (1 + .4 * Bn() * sin (TAU * (v * .8 - 2 * p))) + 78 * v + 8 * Bn() * sin (TAU * (v - p)); return pt (s * x, yv (v)); }, .85, 2, (i + 40) % 4 == 0, false, 0, 60, (i + 40) % 4 == 0); }),
 V ("A few huge bends", for (int i = -7; i <= 7; ++i) { auto e = [] (d k) { return [k] (d v) { return k * 34 * (1 + .42 * Bn() * sin (TAU * (v * .7 - 2 * p))) + 24 * Bn() * sin (TAU * (v * .9 - p)); }; }; rib (e (i), e (i + .3), C (.9, 0)); rib (e (i + .38), e (i + .5), C (.95, 1)); rib (e (i + .58), e (i + .82), C (.45, 0)); }),
 V ("Braids falling", const int n = 56; for (int i = -3; i <= 3; ++i) { auto s1 = [i] (d w, d q, d o) { return i * 38 + q * (8 + 7 * a) * sin (TAU * (1.5 * w - 2 * p) + i) + o; }; for (int t = 0; t < 3; ++t) for (int j = 0; j < n; ++j) { const d v = j / (d) n; const bool up = cos (TAU * (1.5 * (v + .5 / n) - 2 * p) + i) > 0; const d q = (t == 0) == up ? -1 : 1, wd = t == 1 ? 6.8 : 5; rib ([&] (d w) { return s1 (w, q, -wd); }, [&] (d w) { return s1 (w, q, wd); }, t == 1 ? juce::Colour (0xff0b0b0e) : C (.5 + .46 * sm (.5 + .5 * q * cos (TAU * (1.5 * (v + .5 / n) - 2 * p) + i)), q > 0 && i % 2 == 0), v, v + 1.06 / n, 1); } }),
 V ("Mirrored checkerboard falling", const d o = fr (2 * p); const int fl = (int) floor (2 * p); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 19; ++i) for (int j = -2; j < 11; ++j) if ((i + j - fl + 60) % 2 == 0) { auto pp = [&] (d k, d v) { const d w = v + .012 * k * Bn() * sin (TAU * (k / 12 - p)); return pt (s * (k * 14 * (1 + .55 * Bn() * sin (TAU * (w * .8 - 2 * p))) + (k > 0 ? 7 * Bn() * (1 + sin (TAU * (w - p))) : 0)), yv (w)); }; const d v0 = (j + o) / 10; juce::Path q; q.startNewSubPath (pp (i, v0)); for (int k = 0; k <= 4; ++k) q.lineTo (pp (i + 1, v0 + .025 * k)); for (int k = 4; k >= 0; --k) q.lineTo (pp (i, v0 + .025 * k)); q.closeSubPath(); G->setColour (C (.3 + .62 * drip (v0, i * .09, 2, 1, 1.5), i % 5 == 2)); G->fillPath (q); }),
 V ("Pours out of one point", for (int i = -20; i <= 20; ++i) lit ([i] (d v) { return i * 8.4 * pow (v, .8) * (1 + .45 * Bn() * sin (TAU * (v * .9 - 2 * p))) + 13 * Bn() * v * sin (TAU * (v - p)); }, .05 * i, .3, 1.6, i % 5 == 0);),
 V ("Waists slide down, one after another", for (int i = -20; i <= 20; ++i) crv ([i] (d v) { d q = 0; for (int k = 0; k < 2; ++k) q += exp (-pow ((v - (-.35 + 1.7 * F (1, k * .5))) / .2, 2)); return pt (i * 8.8 * (1 - .84 * Bn() * mn (1, q)) + 5 * Bn() * sin (TAU * (v - p)), yv (v)); }, .88, 1.7, i % 4 == 0, false, 0, 60, i % 4 == 0);) } }; }

// ---- saturation, round 4: slow, fine-grained, like a lava lamp (a longer loop, so nothing spins) ----
static d bl (d x, d y, d cx, d cy, d r, d st = 1) { return exp (-(pow (x - cx, 2) + pow ((y - cy) * st, 2)) / (r * r)); }
static d edge (d h) { return cl ((h - .22) / .62); }                                   // blobs with a clearer edge
static void em4 (d x, d y, d r, d h) { h = cl (h); if (h > .5) hal (x, y, r * 3.2, .42 * (h - .35)); const d R = r * (.5 + .65 * h); dt (x, y, R, .12 + .88 * h); dt (x, y, R, (h - .74) / .26, 1); }
template <class Fn> static void fine (Fn h, d g = 5, d r = 1.7) { const int m = (int) (103 / g), n = (int) (53 / g); for (int i = -m; i <= m; ++i) for (int j = -n; j <= n; ++j) em4 (i * g, j * g, r, h (i * g, j * g)); }
static d ht() { return .5 + .6 * a; }
static d lava (d x, d y, int n = 7, d st = .82) { d h = 0; for (int k = 0; k < n; ++k) h += bl (x, y, -88 + 176 * (k + .5) / n + 6 * S (1, hs (k + 3)), 44 * cos (TAU * (p + hs (k * 5 + 2))), (9 + 7 * hs (k + 1)) * (.75 + 1.05 * a), st); return h; }
static d five (d x, d y, d amp = 1, d k = 1) { static const d X[] { -68, 6, 64, -22, 86 }, Y[] { -16, 24, -24, -34, 30 }; d h = 0; for (int i = 0; i < 5; ++i) h += bl (x, y, X[i] + amp * 15 * S (1, hs (i)), Y[i] + amp * 11 * S (1, hs (i + 7)), (9 + 21 * a) * k); return h; }
Set saturation4() { return { "Saturation: round 4", "Hot spots with fine grain and slow movement, like a lava lamp. They warm up, drift, melt into each other and pull apart again. The loop is longer, so nothing spins.", "The blobs get bigger, brighter and run together.", {
 V ("Fine grain, slow drift", fine ([] (d x, d y) { return five (x, y) * ht(); });),
 V ("Lava lamp", fine ([] (d x, d y) { return edge (lava (x, y)) * (.55 + .6 * a); });),
 V ("Lava lamp, extra fine", fine ([] (d x, d y) { return edge (lava (x, y, 6)) * (.55 + .6 * a); }, 3.6, 1.25);),
 V ("One after another, then they melt", fine ([] (d x, d y) { static const d X[] { -72, 46, -12, 86, -44, 18 }, Y[] { 20, -24, -10, 26, -34, 36 }; d h = 0; for (int k = 0; k < 6; ++k) h += sm (a * 6.6 - k) * bl (x, y, X[k] + 8 * S (1, hs (k)), Y[k] + 6 * S (1, hs (k + 3)), 11 + 17 * a); return h * 1.05 + .02; });),
 V ("Two big blobs meet and part", fine ([] (d x, d y) { const d D = 56 + 20 * S (1) - 22 * a; return edge (bl (x, y, -D, 9 * S (1, .2), 20 + 20 * a) + bl (x, y, D, -9 * S (1, .2), 20 + 20 * a)) * (.55 + .6 * a); });),
 V ("Bubbles rise off a hot floor", fine ([] (d x, d y) { d h = exp (-(54 - y) / (6 + 12 * a)) * (.8 + .2 * sin (x * .06 + TAU * p)); for (int k = 0; k < 6; ++k) { const d q = F (1, hs (k * 3 + 1)); h += bl (x, y, -84 + 34 * k + 5 * S (1, hs (k)), 62 - 128 * q, (8 + 6 * hs (k + 4)) * (.7 + a) * (1 - .35 * q), .85); } return edge (h) * (.5 + .6 * a); });),
 V ("Hot floor and hot ceiling", fine ([] (d x, d y) { d h = exp (-(54 - y) / (5 + 10 * a)) + exp (-(54 + y) / (5 + 10 * a)); for (int k = 0; k < 6; ++k) h += bl (x, y, -84 + 34 * k + 5 * S (1, hs (k)), 52 * cos (TAU * (p + k * .37)), (9 + 5 * hs (k + 4)) * (.7 + .8 * a), .8); return edge (h) * (.5 + .6 * a); });),
 V ("Hot core, soft halo", fine ([] (d x, d y) { const d h = five (x, y, .8, 1.15); return .55 * cl (h) * ht() + .75 * a * sm ((h - .62) / .3); });),
 V ("One blob, slowly changing shape", fine ([] (d x, d y) { const d th = atan2 (y, x * .62), r = sqrt (x * x * .385 + y * y), R = 14 + 34 * a + (3 + 6 * a) * (sin (2 * th + TAU * p) + .8 * sin (3 * th - TAU * p + 1)); return sm ((R + 9 - r) / 20) * (.5 + .62 * a); });),
 V ("Drifting sideways", fine ([] (d x, d y) { d h = 0; for (int k = 0; k < 7; ++k) { const d X = -150 + 300 * F (1, k / 7.0); h += bl (x, y, X, 27 * sin (k * 2.4 + TAU * p), (11 + 6 * hs (k)) * (.7 + a)); } return h * ht(); });),
 V ("Many small drops become one", fine ([] (d x, d y) { d h = 0; for (int k = 0; k < 14; ++k) { const d q = 1 - .45 * a; h += bl (x, y, 176 * (hs (k + 2) - .5) * q + 6 * S (1, hs (k)), 86 * (hs (k + 31) - .5) * q + 5 * S (1, hs (k + 5)), 7 + 11 * a); } return h * (.55 + .45 * a); });),
 V ("Fine squares", for (int i = -20; i <= 20; ++i) for (int j = -10; j <= 10; ++j) { const d h = cl (edge (lava (i * 5, j * 5.1)) * (.55 + .6 * a)); rc (i * 5, j * 5.1, 4.1, 4.2, .07 + .9 * h, 0, true, .7); rc (i * 5, j * 5.1, 4.1, 4.2, (h - .74) / .26, 1, true, .7); }),
 V ("Only the dot size changes", for (int i = -20; i <= 20; ++i) for (int j = -11; j <= 11; ++j) { const d x = i * 5 + (j % 2 ? 2.5 : 0), y = j * 4.6, h = cl (five (x, y) * (.6 + .5 * a)); dt (x, y, .5 + 2.3 * h, .5 + .5 * h); dt (x, y, .5 + 2.3 * h, (h - .8) / .2, 1); }),
 V ("Bright edge around each blob", fine ([] (d x, d y) { const d h = lava (x, y); return (.42 * sm ((h - .3) / .3) + .85 * exp (-pow ((h - .5) / .13, 2))) * (.5 + .55 * a); });),
 V ("Tall, stretchy lava", fine ([] (d x, d y) { d h = 0; for (int k = 0; k < 5; ++k) { const d s = .5 + .35 * S (1, hs (k + 9)); h += bl (x, y, -76 + 38 * k + 5 * S (1, hs (k)), 36 * cos (TAU * (p + k * .29)), (10 + 5 * hs (k + 2)) * (.75 + .9 * a), s); } return edge (h) * (.55 + .6 * a); });),
 V ("Spots drift and melt, slowed down", fine ([] (d x, d y) { return five (x, y, 1.5) * ht(); }, 7.7, 2.6);) } }; }

// ---- distortion, round 4: ranges that come towards you, close in and jump, mixed together ----
static d sf4 (d x, d l) { return sin (TAU * x) * .6 + sin (TAU * 2 * x + l) * .35; }
static d jg4 (d x) { return tri (2 * x) * .5 + tri (5 * x + .2) * .5 + tri (11 * x) * .35 + tri (23 * x) * .15; }
static d rg4 (d x, d l) { return mix (sf4 (x, l), jg4 (x) * (.65 + .6 * pow (abs (sin (TAU * 1.5 * x)), 3)), a); }
static d hit() { return exp (-4 * F (4)); }
struct Tw { int s = 1; d hz = -34, reach = 92, jump = 0, amp = 1; int style = 0; d seed = 0; };         // s: 1 = floor, -1 = ceiling
static void tow (Tw t)
{
    const int fl = (int) floor (4 * p);
    for (int k = 6; k >= -2; --k)      // the last two have already passed you, so nothing pops off at the edge
    {
        const d z = 1 - (k + 1 - F (4)) / 7; if (z < .015) continue; const int id = ((k + fl) % 4 + 4) % 4;
        const d y0 = t.hz + t.s * t.reach * z * z, A = (4 + 27 * z) * t.amp * (1 + t.jump * (.25 + .75 * a) * hit());
        auto f = [=] (d u) { return y0 - t.s * A * (.35 + rg4 (.7 * (u - .5) / (.45 + .55 * z) + .5 + id * .23 + t.seed, id)); };
        if (t.style != 3) und (-122, 122, f, t.s * 72, 1, 2, 220);
        if (t.style == 4) und (-122, 122, f, t.s * 72, (id % 2 ? .8 : .22) * cl (z * 1.6), 0, 220); else if (t.style != 3) und (-122, 122, f, t.s * 72, .16 * z, 0, 220);
        if (t.style == 1) { for (int i = 0; i < 82; ++i) { const d u = i / 81.0, x = -122 + 244 * u, y = f (u); ln (x, y, x, t.s * 72, .1 + .55 * z * z, .7 + 1.2 * z); dt (x, y, .6 + 1.1 * z, z, id == 0); } continue; }
        if (t.style == 2) { for (int i = 0; i < 70; ++i) { const d u = i / 69.0, x = -122 + 244 * u, y = f (u); for (int m = 0; m < 5; ++m) dt (x, y + t.s * m * (1.4 + 3.2 * z), .5 + 1.2 * z, z * (1 - m * .19), id == 0 && m == 0); } continue; }
        plt (-122, 122, f, .15 + .85 * z, .8 + 1.3 * z, id == 0, 300, t.style == 3);
        if (t.style == 5) for (int i = 1; i < 120; ++i) { const d u = i / 120.0, y = f (u); const d e = t.s * (y0 - y) / A - .95; if (e > 0 && t.s * (f (u - 1 / 120.0) - y) > 0 && t.s * (f (u + 1 / 120.0) - y) >= 0) { hal (-122 + 244 * u, y, 5 + 12 * z, a * z * cl (e * 2 + .3)); dt (-122 + 244 * u, y, .8 + 2 * z, a * z, 1); } }
    }
}
Set distortion4() { return { "Distortion: round 4", "The three you liked, mixed: ranges coming towards you, ranges closing in from above and below, and the jump on every beat.", "Soft turns sharp, everything gets closer and the jumps get bigger.", {
 V ("Towards you, jumping on the beat", tow ({ 1, -34, 92, .9 });),
 V ("Towards you, floor and ceiling", tow ({ 1, 5, 58, 0, .62 }); tow ({ -1, -5, 58, 0, .62, 0, .37 });),
 V ("Floor and ceiling, jumping", tow ({ 1, 5, 58, 1, .56 }); tow ({ -1, -5, 58, 1, .56, 0, .37 });),
 V ("Closing in on every beat", for (int l = 0; l < 3; ++l) for (int s = -1; s <= 1; s += 2) { auto f = [=] (d u) { return s * (56 - (3 - l) * 6 - 9 * a * (3 - l) * .6 * (1 + .55 * hit()) + (10 + 7 * a) * (1 + .5 * a * hit()) * rg4 (u + (l + 1) * p + l * .3 + (s > 0 ? .21 : 0), l)); }; und (-122, 122, f, s * 72, 1, 2, 260); und (-122, 122, f, s * 72, .1 + .08 * l, 0, 260); plt (-122, 122, f, .45 + .27 * l, 1.5, l == 2, 340, l == 2); }),
 V ("Tips glow as they come at you", tow ({ 1, -34, 92, .5, 1, 5 });),
 V ("From above and below, tips glowing", tow ({ 1, 5, 58, .7, .56, 5 }); tow ({ -1, -5, 58, .7, .56, 5, .37 });),
 V ("Made of bars, towards you", tow ({ 1, -34, 92, .8, 1, 1 });),
 V ("Drawn in dots, above and below", tow ({ 1, 4, 58, .6, .56, 2 }); tow ({ -1, -4, 58, .6, .56, 2, .37 });),
 V ("Only lines, no fill", tow ({ 1, 3, 60, .7, .6, 3 }); tow ({ -1, -3, 60, .7, .6, 3, .37 });),
 V ("Solid layers, light and dark", tow ({ 1, -34, 92, .6, 1, 4 });),
 V ("Solid layers from both sides", tow ({ 1, 5, 58, .7, .56, 4 }); tow ({ -1, -5, 58, .7, .56, 4, .37 });),
 V ("Coming down from above", tow ({ -1, 34, 92, .9 });),
 V ("Jagged tunnel", const int fl = (int) floor (4 * p); for (int k = 8; k >= 0; --k) { const d z = 1 - (k + 1 - F (4)) / 9; if (z < .02) continue; const int id = (k + fl) % 4; const d R = 3 + 112 * z * z; crv ([=] (d u) { const d j = mix (.4 * sin (3 * TAU * u + id * 2) + .25 * sin (5 * TAU * u + id), jg4 (u + id * .23), a); return pol (R * (1 - (.1 + .16 * a) * (1 + .7 * hit()) * (j + .3)), TAU * u, 1.35, .82); }, .15 + .85 * z, .8 + 1.6 * z, id == 0, true, .05 * z, 360, id == 0); }),
 V ("Light escapes through the gap", for (int g = 6; g >= 1; --g) rc (0, 0, 244, g * (3 + 5 * a) * (1 + .5 * hit()), .07 + .07 * a, g < 3, true, 0); for (int l = 0; l < 2; ++l) for (int s = -1; s <= 1; s += 2) { auto f = [=] (d u) { return s * (30 - 13 * a * (l + .6) * .8 - 5 * a * hit() + (9 + 8 * a) * rg4 (u + (l + 1) * p + l * .3 + (s > 0 ? .21 : 0), l)); }; und (-122, 122, f, s * 72, 1, 2, 260); und (-122, 122, f, s * 72, l ? .26 : .12, 0, 260); plt (-122, 122, f, l ? 1 : .5, 1.5, l, 340, l); }),
 V ("Each beat sends a bright one at you", tow ({ 1, -34, 92, .35 }); { const d z = F (4), y0 = -34 + 100 * z * z, A = 6 + 30 * z; auto f = [=] (d u) { return y0 - A * (.35 + rg4 (.7 * (u - .5) / (.45 + .55 * z) + .5 + .11, 2)); }; plt (-122, 122, f, (.3 + .7 * a) * (1 - z * .55), 1.4 + 2.4 * z, 1, 300); }),
 V ("Ranges above, reflection below", for (int s = 1; s >= -1; s -= 2) { if (s > 0) { G->saveState(); } tow ({ s, 2.0 * s, 62, .9, .6, 0, 0 }); if (s > 0) { G->setColour (juce::Colour (0xa00b0b0e)); G->fillRect (-124, 2, 248, 80); G->restoreState(); } } ln (-122, 0, 122, 0, .9, 1.4, 1);) } }; }
}
