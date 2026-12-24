#include "FxArt.h"
#include <cmath>
#include <map>
#include <vector>

// The effects' icons and animations picked in the mockups (24 Dec). Each animation is drawn on a 210 x 116 stage; `p` is
// the place in its loop, `a` how far the effect is turned up. Everything is a line, a dot or a filled shape: no images.
namespace ss::ui::fxart
{
namespace
{
using d = double; using P = juce::Point<float>; using std::sin; using std::cos; using std::abs; using std::pow; using std::exp; using std::floor; using std::sqrt; using std::tanh;
constexpr d PI = 3.14159265358979, TAU = 2 * PI;
juce::Graphics* G = nullptr; d p = 0, a = 0; juce::Colour col;     // the painter (message thread only), the place in the loop 0..1, the amount 0..1, the colour
inline d hs (d n) { const d v = sin (n * 12.9898 + 78.233) * 43758.5453; return v - floor (v); }
inline d mx (d x, d y) { return x > y ? x : y; }  inline d mn (d x, d y) { return x < y ? x : y; }
inline d cl (d x, d lo = 0, d hi = 1) { return x < lo ? lo : (x > hi ? hi : x); }
inline d mix (d x, d y, d t) { return x + (y - x) * t; }  inline d fr (d x) { return x - floor (x); }  inline d sg (d x) { return x < 0 ? -1 : 1; }
inline d sm (d x) { x = cl (x); return x * x * (3 - 2 * x); }  inline d tri (d x) { return 4 * abs (fr (x) - 0.5) - 1; }
inline d S (d k, d ph = 0) { return sin (TAU * (k * p + ph)); }      // whole k = loops
inline d F (d k, d ph = 0) { return fr (k * p + ph); }
inline d N (d rate, d i) { return hs (i * 7.13 + floor (p * rate) * 3.77); }   // random, changing rate times a loop
inline P pt (d x, d y) { return { (float) x, (float) y }; }  inline P pol (d r, d th, d sx = 1, d sy = 1) { return pt (cos (th) * r * sx, sin (th) * r * sy); }
inline juce::Colour C (d al, int w) { return (w == 1 ? juce::Colours::white : w == 2 ? juce::Colour (0xff0b0b0e) : col).withAlpha ((float) cl (al)); }
inline void stk (const juce::Path& q, d al, d w, int wh, bool glow)
{
    const auto j = juce::PathStrokeType::curved; const auto e = juce::PathStrokeType::rounded;
    if (glow && al > 0.05) { G->setColour (C (al * 0.09, wh)); G->strokePath (q, juce::PathStrokeType ((float) (w * 4.5), j, e)); G->setColour (C (al * 0.22, wh)); G->strokePath (q, juce::PathStrokeType ((float) (w * 2.3), j, e)); }
    G->setColour (C (al, wh)); G->strokePath (q, juce::PathStrokeType ((float) w, j, e));
}
inline void ln (d x0, d y0, d x1, d y1, d al = 1, d w = 1.2, int wh = 0) { G->setColour (C (al, wh)); G->drawLine ((float) x0, (float) y0, (float) x1, (float) y1, (float) w); }
inline void dt (d x, d y, d r, d al = 1, int wh = 0) { if (al <= 0.01 || r <= 0) return; G->setColour (C (al, wh)); G->fillEllipse ((float) (x - r), (float) (y - r), (float) (2 * r), (float) (2 * r)); }
inline void ov (d x, d y, d rx, d ry, d al = 1, d w = 1.2, int wh = 0) { if (al <= 0.01 || rx <= 0 || ry <= 0) return; juce::Path q; q.addEllipse ((float) (x - rx), (float) (y - ry), (float) (2 * rx), (float) (2 * ry)); stk (q, al, w, wh, w > 1.1); }
inline void rc (d x, d y, d w, d h, d al = 1, int wh = 0, bool fill = true, d rad = 1.5, d lw = 1.2)
{ if (w <= 0 || h <= 0 || al <= 0.01) return; G->setColour (C (al, wh)); const juce::Rectangle<float> r ((float) (x - w / 2), (float) (y - h / 2), (float) w, (float) h); if (fill) G->fillRoundedRectangle (r, (float) rad); else G->drawRoundedRectangle (r, (float) rad, (float) lw); }
inline void hal (d x, d y, d r, d al, int wh = 0) { ss::ui::drawGlow (*G, pt (x, y), (float) r, wh ? juce::Colours::white : col, (float) cl (al)); }
template <class Fn> void crv (Fn f, d al = 1, d w = 1.3, int wh = 0, bool closed = false, d fill = 0, int n = 160, bool glow = true)
{ if (al <= 0.01) return; juce::Path q; for (int i = 0; i <= n; ++i) { const P z = f ((d) i / n); i ? q.lineTo (z) : q.startNewSubPath (z); } if (closed) q.closeSubPath(); if (fill > 0) { juce::Path k (q); k.closeSubPath(); G->setColour (C (fill, wh)); G->fillPath (k); } stk (q, al, w, wh, glow); }
template <class Fn> void plt (d x0, d x1, Fn f, d al = 1, d w = 1.3, int wh = 0, int n = 150, bool glow = true) { crv ([&] (d u) { return pt (mix (x0, x1, u), f (u)); }, al, w, wh, false, 0, n, glow); }
template <class Fn> void und (d x0, d x1, Fn f, d yb, d al, int wh = 0, int n = 120)   // fill between a curve and a line
{ juce::Path q; q.startNewSubPath (pt (x0, yb)); for (int i = 0; i <= n; ++i) q.lineTo (pt (mix (x0, x1, (d) i / n), f ((d) i / n))); q.lineTo (pt (x1, yb)); q.closeSubPath(); G->setColour (C (al, wh)); G->fillPath (q); }
inline void ply (std::initializer_list<P> v, d al = 1, d w = 1.2, int wh = 0, bool closed = true, d fill = 0)
{ juce::Path q; bool f = true; for (auto z : v) { f ? q.startNewSubPath (z) : q.lineTo (z); f = false; } if (closed) q.closeSubPath(); if (fill > 0) { juce::Path k (q); k.closeSubPath(); G->setColour (C (fill, wh)); G->fillPath (k); } if (al > 0.01) stk (q, al, w, wh, false); }
inline void tx (d x, d y, const char* s, d al = 0.5, d size = 9) { G->setColour (C (al, 1)); G->setFont (ss::ui::body ((float) size)); G->drawText (s, juce::Rectangle<float> (60, 12).withCentre (pt (x, y)), juce::Justification::centred); }
struct Cut { Cut (d x, d y, d w, d h) { G->saveState(); G->reduceClipRegion (juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getSmallestIntegerContainer()); } ~Cut() { G->restoreState(); } };
struct Mv { Mv (d x, d y, d rot = 0, d sc = 1) { G->saveState(); G->addTransform (juce::AffineTransform::scale ((float) sc).rotated ((float) rot).translated ((float) x, (float) y)); } ~Mv() { G->restoreState(); } };
template <class Fn> void scr (int n, int loops, Fn f, d x0 = -102, d x1 = 102)          // n columns scrolling left, the pattern coming round "loops" times
{ const d s = p * loops * n; const int fl = (int) floor (s); for (int i = 0; i <= n; ++i) { const d x = x0 + (x1 - x0) * (i - fr (s)) / (n - 1); if (x >= x0 - .01 && x <= x1 + .01) f (x, (i + fl) % n); } }
inline d lvl (int k) { const d v[] { 1, .5, .82, .36 }; return v[((k % 4) + 4) % 4]; }
inline d hitI (int id, int n, d dec = 4.5) { const d x = 4.0 * id / n; return lvl ((int) x) * exp (-dec * fr (x)); }   // four hits of different loudness across n columns

// ---- Filter: the frequencies stay behind as a grey shadow where they are filtered out; the curve is the filter's own ----
struct FilterView { d fc = 1, res = 0; int mode = 0; std::vector<float> resp, turns; } flt;
inline d at_ (const std::vector<float>& v, d f) { const d x = cl (f) * (d) (v.size() - 1); const size_t i = (size_t) x, j = i + 1 < v.size() ? i + 1 : i; return mix (v[i], v[j], x - (d) i); }
d lo_ (d f, d fc, d r) { return 1 / sqrt (1 + pow (f / mx (fc, .01), 7)) + .45 * r * exp (-pow ((f - fc) / .055, 2)); }
d hi_ (d f, d fc, d r) { return 1 / sqrt (1 + pow (mx (fc, .01) / mx (f, .001), 7)) + .45 * r * exp (-pow ((f - fc) / .055, 2)); }
d gain (d f)
{
    if (! flt.resp.empty()) { const d v = at_ (flt.resp, f); return v <= 1 ? v : 1 + .42 * (1 - exp (-.45 * (v - 1))); }   // (a boost rises, but stays in the picture)
    const d w = .085 - .05 * flt.res;
    switch (flt.mode)
    {
        case 1: return hi_ (f, flt.fc, flt.res);
        case 2: return (.95 + .25 * flt.res) * exp (-pow ((f - flt.fc) / (w * 1.5), 2)) + .02;
        case 3: return 1 - .97 * exp (-pow ((f - flt.fc) / w, 2));
        default: return lo_ (f, flt.fc, flt.res);
    }
}
d spe (int i, d f) { return (1 - .5 * f) * (.5 + .22 * S (2, hs (i)) + .28 * exp (-3.4 * F (4, hs (i + 40) * .12))); }
// the diffuser: nothing is taken away, so every bar keeps its height, but around the cutoff each hit arrives later than next to it:
// it runs through the bars like a ripple. The white line is the phase, once down for every stage
void diffuserA()
{
    const int N = 46; const d width = .05 + .16 * (1 - flt.res);
    for (int i = 0; i < N; ++i)
    {
        const d f = (i + .5) / N, near = exp (-pow ((f - flt.fc) / width, 2)), late = near * a * .9;
        const d e = exp (-3.0 * fr (2 * p - late + 1)), H = 92 * (1 - .5 * f) * (.34 + .12 * S (2, hs (i)) + .54 * e);
        ln (-101 + 202 * f, 52, -101 + 202 * f, 52 - H, .5 + .45 * e, 3);
    }
    juce::Path q; bool down = false; const int n = (int) flt.turns.size();
    for (int i = 0; i < n; ++i)
    {
        const d x = -102 + 204.0 * i / (n - 1), y = 44 - 92 * flt.turns[(size_t) i];
        if (down && i && abs (flt.turns[(size_t) i] - flt.turns[(size_t) i - 1]) > .5) down = false;
        down ? q.lineTo (pt (x, y)) : q.startNewSubPath (pt (x, y)); down = true;
    }
    int lines = 0; for (int i = 1; i < n; ++i) lines += abs (flt.turns[(size_t) i] - flt.turns[(size_t) i - 1]) > .5;
    const d many = cl (lines / 64.0); stk (q, .92 - .4 * many, 1.3 - .5 * many, 1, false);   // (many stages: finer lines)
}
void filterA()
{
    if (! flt.turns.empty()) { diffuserA(); return; }
    for (int i = 0; i < 46; ++i) { const d f = (i + .5) / 46, H = 92 * spe (i, f); ln (-101 + 202 * f, 52, -101 + 202 * f, 52 - H, .23, 3, 1); ln (-101 + 202 * f, 52, -101 + 202 * f, 52 - H * mn (1.15, gain (f)), .92, 3); }
    plt (-102, 102, [] (d u) { return 50 - 78 * gain (u); }, 1, 1.7, 1, flt.resp.empty() ? 200 : 300);
}
// ---- Compressor, and Multiband (three of it, each band by its own knob) ----
void compressorA() { const d T = 46 * (1 - .62 * a); scr (110, 1, [T] (d x, int id) { const d e = 46 * hitI (id, 110, 3.2 - 1.6 * a) * (.7 + .3 * hs (id)); const d o = mn (e * (1 + 1.4 * a), T); ln (x, -o, x, o, .4 + .6 * a, 1.2 + .5 * a); if (a > .1 && o > T * .98) for (int q = -1; q <= 1; q += 2) ln (x, q * (T - 7 * a), x, q * T, a, 1.7, 1); }); for (int s = -1; s <= 1; s += 2) { ln (-104, s * T, 104, s * T, 1, 1.5, 1); hal (0, s * T, 30, .3 * a); } }
d bandAmt[3] { .5, .5, .5 };
void multibandA()
{
    for (int b = 0; b < 3; ++b)
    {
        const d am = bandAmt[b], y0 = (b - 1) * -37, H = 16, T = H * (1 - .6 * am);
        scr (110, 1, [=] (d x, int id0) { const int id = (id0 + b * 9) % 110; const d e = H * hitI (id, 110, (1.8 + 1.7 * b) * (1 - .45 * am)) * (.7 + .3 * hs (id + b * 200)), o = mn (e * (1 + 1.4 * am), T); ln (x, y0 - o, x, y0 + o, .4 + .6 * am, 1.2 + .4 * am); if (am > .1 && o > T * .98) for (int q = -1; q <= 1; q += 2) ln (x, y0 + q * (T - 2.4 * am), x, y0 + q * T, am, 1.7, 1); });
        for (int s = -1; s <= 1; s += 2) ln (-104, y0 + s * T, 104, y0 + s * T, .95, 1.2, 1);
    }
}
// ---- Saturation: fine grain, slow drift ----
d bl (d x, d y, d cx, d cy, d r, d st = 1) { return exp (-(pow (x - cx, 2) + pow ((y - cy) * st, 2)) / (r * r)); }
void em4 (d x, d y, d r, d h) { h = cl (h); if (h > .5) hal (x, y, r * 3.2, .42 * (h - .35)); const d R = r * (.5 + .65 * h); dt (x, y, R, .12 + .88 * h); dt (x, y, R, (h - .74) / .26, 1); }
template <class Fn> void fine (Fn h, d g = 5, d r = 1.7) { const int m = (int) (103 / g), n = (int) (53 / g); for (int i = -m; i <= m; ++i) for (int j = -n; j <= n; ++j) em4 (i * g, j * g, r, h (i * g, j * g)); }
d ht() { return .5 + .6 * a; }
d five (d x, d y, d amp = 1, d k = 1) { static const d X[] { -68, 6, 64, -22, 86 }, Y[] { -16, 24, -24, -34, 30 }; d h = 0; for (int i = 0; i < 5; ++i) h += bl (x, y, X[i] + amp * 15 * S (1, hs (i)), Y[i] + amp * 11 * S (1, hs (i + 7)), (9 + 21 * a) * k); return h; }
void saturationA() { fine ([] (d x, d y) { return five (x, y) * ht(); }); }
// ---- Distortion: jagged ranges coming at you from the floor and the ceiling ----
d sf4 (d x, d l) { return sin (TAU * x) * .6 + sin (TAU * 2 * x + l) * .35; }
d jg4 (d x) { return tri (2 * x) * .5 + tri (5 * x + .2) * .5 + tri (11 * x) * .35 + tri (23 * x) * .15; }
d rg4 (d x, d l) { return mix (sf4 (x, l), jg4 (x) * (.65 + .6 * pow (abs (sin (TAU * 1.5 * x)), 3)), a); }
d hit() { return exp (-4 * F (4)); }
struct Tw { int s = 1; d hz = -34, reach = 92, jump = 0, amp = 1; int style = 0; d seed = 0; };         // s: 1 = floor, -1 = ceiling
void tow (Tw t)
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
void distortionA() { tow ({ 1, 5, 58, 0, .62 }); tow ({ -1, -5, 58, 0, .62, 0, .37 }); }
void clipperA() { plt (-100, 100, [] (d u) { const d e = .35 + .65 * exp (-5 * fr (4 * u - p * 4)); return 0 * e; }, .1, 1, 1); for (int i = 0; i < 100; ++i) { const d u = i / 100.0, e = .22 + .78 * exp (-5 * fr (4 * u + 4 * (1 - p))); const d h = mn (e * (1 + 3.4 * a), 1) * 38; const bool hit = e * (1 + 3.4 * a) > 1; ln (-100 + 200 * u, -h, -100 + 200 * u, h, hit ? 1 : .7, 1.7, hit && i % 2); } for (int s = -1; s <= 1; s += 2) ln (-104, s * 41, 104, s * 41, .6, 1, 1); }
// ---- Waveshaper: the curve (the one you draw, or the mode's own) and the wave through it ----
std::vector<float> curve; bool curveMine = false;
d through (d x) { if (curve.size() < 2) return x; const d i = cl (abs (x)) * (d) (curve.size() - 1); const int k = (int) mn (i, (d) curve.size() - 2); return sg (x) * mix (curve[(size_t) k], curve[(size_t) k + 1], i - k); }
void waveshaperA()
{
    rc (-58, 0, 92, 92, .35, 1, false, 4, 1.2);
    for (int k = 1; k < 4; ++k) { ln (-104 + k * 23, -46, -104 + k * 23, 46, .07, 1, 1); ln (-104, -46 + k * 23, -12, -46 + k * 23, .07, 1, 1); }
    if (curveMine) ln (-104, 46, -12, -46, .18, 1, 1); else ln (-104, 0, -12, -46, .18, 1, 1);
    { Cut c (-105, -47, 94, 94); plt (-104, -12, [] (d x) { return curveMine ? 46 - 92 * through (x) : -46 * through (x); }, 1, 2, 0, 260); }
    plt (2, 104, [] (d u) { return -30 - 18 * sin (TAU * (2 * u - 2 * p)); }, .45, 1.2, 1, 140, false);
    plt (2, 104, [] (d u) { return 22 - 28 * cl (through (sin (TAU * (2 * u - 2 * p))), -1, 1); }, 1, 1.8, 0, 340);
}
void chorusA() { for (int j = 0; j < 11; ++j) plt (-100, 100, [j] (d u) { return -48 + j * 9.6 + a * 6 * sin (TAU * (2 * u + p) + j * .6) * sin (TAU * (u - p) + j * .3); }, .45 + .5 * abs (sin (j * .6)), 1.3, j == 5, 110, false); }
// ---- Flanger: the light runs down the ribbons in plates. Keep the plates and the scale lines: that's the metallic look ----
d Bn() { return .3 + .7 * a; }
d fal (d i, d v, d gap, d A = 12) { return i * gap * (1 + .5 * Bn() * sin (TAU * (v * .8 - 2 * p))) + A * Bn() * sin (TAU * (v - p)); }
d yv (d v) { return -66 + 132 * v; }
template <class A, class B> void rib (A l, B r, juce::Colour c, d v0 = 0, d v1 = 1, int n = 44)
{ juce::Path q; for (int k = 0; k <= n; ++k) { const d v = mix (v0, v1, (d) k / n); const P z = pt (l (v), yv (v)); k ? q.lineTo (z) : q.startNewSubPath (z); } for (int k = n; k >= 0; --k) { const d v = mix (v0, v1, (d) k / n); q.lineTo (pt (r (v), yv (v))); } q.closeSubPath(); G->setColour (c); G->fillPath (q); }
d drip (d v, d ph, int sp = 3, d k = 1.1, d pw = 4) { return pow (.5 + .5 * cos (TAU * (v * k - sp * p + ph)), pw); }
void flangerA() { for (int i = -19; i <= 19; ++i) for (int j = 0; j < 48; ++j) { const d v = j / 48.0, g = floor (drip (v + .02, i * .06, 3, 1.2, 2) * 5 + .5) / 5; const bool scale = j % 2 == 0; rib ([i] (d w) { return fal (i, w, 15); }, [i] (d w) { return fal (i + .6, w, 15); }, C (.14 * (scale ? 1 : .9), 0), v, v + 1.05 / 48, 1); if (g > 0) rib ([i] (d w) { return fal (i, w, 15); }, [i] (d w) { return fal (i + .6, w, 15); }, C (.92 * g * (scale ? 1 : .9), i % 4 == 0), v, v + 1.05 / 48, 1); } }
void phaserA() { for (int i = -26; i <= 26; ++i) { const d th = i * .032; d v = 1; for (int k = 0; k < 3; ++k) v *= 1 - a * .97 * exp (-pow ((th - .62 * S (1, k * .21) ) / .1, 2)); ln (0, -54, 175 * sin (th * 1.25), -54 + 110, .05 + .8 * v, 2.4); } dt (0, -54, 5, 1, 1); }
void hyperA() { for (int s = -1; s <= 1; s += 2) { for (int i = -9; i <= 9; ++i) ln (i * (2 + 5 * a), s * 9, i * (9 + 26 * a), s * 60, .25 + .5 * (i % 3 == 0), 1.2, i == 0); for (int k = 0; k < 9; ++k) { const d f = pow (F (2, k / 9.0), 2.2), y = 9 + 51 * f; const d W2 = 9 * mix (2 + 5 * a, 9 + 26 * a, f); ln (-mn (W2, 106), s * y, mn (W2, 106), s * y, .2 + .75 * f, 1.4, k % 3 == 0); } } }
void bodeA() { const d dl = 5 + 2.5 * S (1); for (int j = 0; j < 27; ++j) for (int q = 0; q < 3; ++q) { const d x = -130 + 260 * F (3 + j % 3, hs (j * 3 + q)), L = 26 + 30 * a, y = -54 + j * 4.15; for (int s = 0; s < 6; ++s) { const d xs = x + L * s / 6, v = mix (.8, pow (.5 + .5 * cos (TAU * (dl * (xs + 104) / 208 - 3 * p)), 2), a); ln (xs, y, xs + L / 6, y, v * (.3 + .7 * s / 6), 1.6, j % 6 == 0); } } }
d fb() { return .42 + .5 * a; }
d rep (int k) { return k == 0 ? 1 : (k <= 1 + 8.5 * a ? pow (fb(), k) : 0); }
void delayA() { for (int i = 0; i < 21; ++i) for (int j = 0; j < 11; ++j) { const d r = mx (abs (i - 10), abs (j - 5) * 1.7); d v = 0; for (int k = 0; k < 9; ++k) { const d q = 13 * fr (2 * p - (k * 1.25 + r * .16) / 13 + 1); v = mx (v, rep (k) * exp (-1.9 * q)); } rc (-100 + i * 10, -50 + j * 10, 8.4, 8.4, .05 + .95 * v, v > .8, true, 1.5); } }
// ---- Reverb: rain. A light mix sprinkles on a steady beat; turned up it pours, every drop landing at its own moment ----
void rain()
{
    // only the water: every hit is a flash and the rings running out from it (no falling lines)
    const d count = 5 + 640 * pow (a, 1.75), gold = 0.61803398875; const int R = 2;            // R rounds a loop
    const d size = mix (1, .36, sm (a * 1.15)), life = mix (.74, .5, a);
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < 646; ++i)
        {
            const d al = cl (count - i); if (al <= 0) break;
            const d ph = i < 8 ? i / 8.0 : fr (i * gold + .031), s = R * p + ph; const int round = (int) floor (s) % R; const d t = fr (s);
            const d q = t / life; if (q >= 1) continue;
            const d hx = fr (hs (i * 3 + 7) + round * .37 + i * .013), hy = fr (hs (i * 5 + 11) + round * .53), hz = pow (hy, .8);
            const d x = -106 + 212 * hx, y = -51 + 104 * hz, dep = .42 + .58 * hz, small = i < 8 ? mix (1, .72, a) : size * (.7 + .6 * hs (i + 3)); const int wh = i % 5 == 0;
            if (pass == 0)
            {
                const int rings = small > .75 ? 3 : small > .42 ? 2 : 1;
                for (int r = 0; r < rings; ++r) { const d g = q - r * .17; if (g > 0) ov (x, y, (1.5 + 30 * pow (g, .8)) * dep * small, (.7 + 12 * pow (g, .8)) * dep * small, al * pow (1 - q, 1.35) * (r == 0 ? .95 : r == 1 ? .6 : .36), mix (1.4, 1, a) * (r ? .85 : 1), wh); }
            }
            else
            {
                const d k = exp (-q * 10); if (k < .05) continue;
                if (small > .7) hal (x, y, 11 * dep, al * k * .6, 1);
                ov (x, y, (1.6 + 1.6 * small) * dep * k + .3, (.8 + .8 * small) * dep * k + .2, al * k, mix (1.8, 1.3, a), 1);
            }
        }
}
void convolveA() { for (int i = 0; i < 38; ++i) for (int j = 0; j < 20; ++j) { const d x = -102 + i * 5.5, y = -52 + j * 5.5; d v = 0; const d sx[] { -60, 40, 70, -10 }, sy[] { -20, 30, -34, 6 }; for (int k = 0; k < 4; ++k) { const d r = sqrt (pow (x - sx[k], 2) + pow (y - sy[k], 2)); v += (k ? a : .8) * sin (r * .24 - TAU * 3 * p + k) * exp (-r * (.03 - .016 * a)); } dt (x, y, .6 + 2 * cl (abs (v)), .1 + .9 * cl (abs (v)), v > .95); } }
void utilityA() { plt (-100, 100, [] (d u) { return -(9 + 36 * a) * sin (TAU * (2 * u - p)) * (.75 + .25 * sin (TAU * 3 * u)); }, 1, 1.8); und (-100, 100, [] (d u) { return -(9 + 36 * a) * sin (TAU * (2 * u - p)) * (.75 + .25 * sin (TAU * 3 * u)); }, 0, .2); }

struct Entry { void (*draw)(); double seconds; };
const std::map<juce::String, Entry>& table()
{
    static const std::map<juce::String, Entry> t { { "Filter", { filterA, 4 } }, { "Compressor", { compressorA, 4 } }, { "Multiband", { multibandA, 4 } }, { "Saturation", { saturationA, 7 } }, { "Distortion", { distortionA, 4 } },
        { "Clipper", { clipperA, 4 } }, { "Waveshaper", { waveshaperA, 4 } }, { "Chorus", { chorusA, 4 } }, { "Flanger", { flangerA, 4 } }, { "Phaser", { phaserA, 4 } }, { "Hyper / Dimension", { hyperA, 4 } }, { "Bode", { bodeA, 4 } },
        { "Delay", { delayA, 4 } }, { "Reverb", { rain, 4 } }, { "Convolve", { convolveA, 4 } }, { "Utility", { utilityA, 4 } } };
    return t;
}
struct IconArt { const char* name; const char* art; };
// line art in a 24 x 24 box; a layer is kind|path: s stroke, w wide, t thin, f faint, d filled, aNN / eNN stroke / fill at NN %
const IconArt iconArt[] {
    { "Splitter L/H",
        "e100|M7.4 5h2.2a1.4 1.4 0 0 1 1.4 1.4v11.2a1.4 1.4 0 0 1 -1.4 1.4h-2.2a1.4 1.4 0 0 1 -1.4 -1.4v-11.2a1.4 1.4 0 0 1 1.4 -1.4Z;e38|M14.4 5h2.2a1.4 1.4 0 0 1 1.4 1.4v11.2a1.4 1.4 0 0 1 -1.4 1.4h-2.2a1.4 1.4 0 0 1 -1.4 -1.4v-11.2a1.4 1.4 0 0 1 1.4 -1.4Z" },
    { "Splitter L/M/H",
        "e100|M3.9 5h2.2a1.4 1.4 0 0 1 1.4 1.4v11.2a1.4 1.4 0 0 1 -1.4 1.4h-2.2a1.4 1.4 0 0 1 -1.4 -1.4v-11.2a1.4 1.4 0 0 1 1.4 -1.4Z;e65|M10.9 5h2.2a1.4 1.4 0 0 1 1.4 1.4v11.2a1.4 1.4 0 0 1 -1.4 1.4h-2.2a1.4 1.4 0 0 1 -1.4 -1.4v-11.2a1.4 1.4 0 0 1 1.4 -1.4Z;e35|M17.9 5h2.2a1.4 1.4 0 0 1 1.4 1.4v11.2a1.4 1.4 0 0 1 -1.4 1.4h-2.2a1.4 1.4 0 0 1 -1.4 -1.4v-11.2a1.4 1.4 0 0 1 1.4 -1.4Z" },
    { "Filter",
        "d|M2.9 11.08h0.2a0.8 0.8 0 0 1 0.8 0.8v8.32a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-8.32a0.8 0.8 0 0 1 0.8 -0.8ZM5.5 5h0.2a0.8 0.8 0 0 1 0.8 0.8v14.4a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-14.4a0.8 0.8 0 0 1 0.8 -0.8ZM8.1 9.16h0.2a0.8 0.8 0 0 1 0.8 0.8v10.24a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-10.24a0.8 0.8 0 0 1 0.8 -0.8ZM10.7 6.6h0.2a0.8 0.8 0 0 1 0.8 0.8v12.8a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-12.8a0.8 0.8 0 0 1 0.8 -0.8Z;e30|M13.3 12.2h0.2a0.8 0.8 0 0 1 0.8 0.8v7.2a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-7.2a0.8 0.8 0 0 1 0.8 -0.8ZM15.9 8.2h0.2a0.8 0.8 0 0 1 0.8 0.8v11.2a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-11.2a0.8 0.8 0 0 1 0.8 -0.8ZM18.5 11.4h0.2a0.8 0.8 0 0 1 0.8 0.8v8a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-8a0.8 0.8 0 0 1 0.8 -0.8ZM21.1 9.8h0.2a0.8 0.8 0 0 1 0.8 0.8v9.6a0.8 0.8 0 0 1 -0.8 0.8h-0.2a0.8 0.8 0 0 1 -0.8 -0.8v-9.6a0.8 0.8 0 0 1 0.8 -0.8Z;s|M2 2.6L2.42 2.6L2.83 2.61L3.25 2.62L3.67 2.62L4.08 2.64L4.5 2.65L4.92 2.67L5.33 2.7L5.75 2.74L6.17 2.79L6.58 2.86L7 2.95L7.42 3.06L7.83 3.22L8.25 3.42L8.67 3.68L9.08 4.02L9.5 4.45L9.92 4.98L10.33 5.64L10.75 6.42L11.17 7.34L11.58 8.37L12 9.48L12.42 10.64L12.83 11.8L13.25 12.91L13.67 13.93L14.08 14.83L14.5 15.61L14.92 16.25L15.33 16.78L15.75 17.2L16.17 17.53L16.58 17.79L17 17.98L17.42 18.14L17.83 18.25L18.25 18.34L18.67 18.4L19.08 18.45L19.5 18.49L19.92 18.52L20.33 18.54L20.75 18.55L21.17 18.57L21.58 18.57L22 18.58" },
    { "EQ",
        "a22|M7 3L7 21M12 3L12 21M17 3L17 21;a38|M2 12L22 12;s|M2 11.85L2.42 11.73L2.83 11.54L3.25 11.25L3.67 10.84L4.08 10.3L4.5 9.62L4.92 8.84L5.33 8.02L5.75 7.24L6.17 6.59L6.58 6.15L7 6L7.42 6.15L7.83 6.59L8.25 7.24L8.67 8.02L9.08 8.84L9.5 9.62L9.92 10.3L10.33 10.85L10.75 11.27L11.17 11.57L11.58 11.8L12 11.98L12.42 12.15L12.83 12.34L13.25 12.61L13.67 12.96L14.08 13.42L14.5 13.98L14.92 14.63L15.33 15.32L15.75 15.97L16.17 16.51L16.58 16.87L17 17L17.42 16.87L17.83 16.51L18.25 15.97L18.67 15.32L19.08 14.63L19.5 13.98L19.92 13.42L20.33 12.97L20.75 12.62L21.17 12.38L21.58 12.22L22 12.12;d|M5 6A2 2 0 1 0 9 6A2 2 0 1 0 5 6ZM15 17A2 2 0 1 0 19 17A2 2 0 1 0 15 17Z" },
    { "Compressor",
        "s|M3 7.4L3 16.6M5.6 7.4L5.6 16.6M8.2 7.4L8.2 16.6M10.8 7.94L10.8 16.06M13.4 8.93L13.4 15.07M16 9.68L16 14.32M18.6 10.25L18.6 13.75M21.2 10.68L21.2 13.32;a34|M3 2.6L3 6.2M3 17.8L3 21.4M5.6 4.9L5.6 6.2M5.6 17.8L5.6 19.1" },
    { "Multiband",
        "e38|M1.3 2.2h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v4.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-4.39a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM1.3 16.4h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v4.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-4.39a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM3.12 5.4h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v1.59a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-1.59a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM3.12 16h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v1.59a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-1.59a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM9.21 2.2h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v4.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-4.39a0.5040000000000001 0.5040000000000001 0 0 1 0.504000000000000"
        "1 -0.5040000000000001ZM9.21 16.4h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v4.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-4.39a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM11.03 5.4h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v1.59a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-1.59a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM11.03 16h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v1.59a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-1.59a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM17.12 2.2h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v4.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-4.39a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM17.12 16.4h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v4.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-4.39a0.5040000000000001 0.504000000000000"
        "1 0 0 1 0.5040000000000001 -0.5040000000000001ZM18.94 5.4h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v1.59a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-1.59a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM18.94 16h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v1.59a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-1.59a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001Z;d|M1.3 7.1h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v8.79a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-8.79a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM3.12 7.5h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v7.99a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-7.99a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM4.94 8.9h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v5.19a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-5.19a0.50400000000"
        "00001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM6.76 10.3h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v2.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-2.39a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM9.21 7.1h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v8.79a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-8.79a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM11.03 7.5h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v7.99a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-7.99a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM12.85 8.9h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v5.19a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-5.19a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM14.67 10.3h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v2.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.50400000000"
        "00001v-2.39a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM17.12 7.1h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v8.79a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-8.79a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM18.94 7.5h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v7.99a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-7.99a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM20.76 8.9h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v5.19a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-5.19a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001ZM22.58 10.3h0.11a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 0.5040000000000001v2.39a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 0.5040000000000001h-0.11a0.5040000000000001 0.5040000000000001 0 0 1 -0.5040000000000001 -0.5040000000000001v-2.39a0.5040000000000001 0.5040000000000001 0 0 1 0.5040000000000001 -0.5040000000000001Z" },
    { "Saturation",
        "e14|M1.77 2.2A0.43 0.43 0 1 0 2.63 2.2A0.43 0.43 0 1 0 1.77 2.2Z;e14|M4.19 2.2A0.46 0.46 0 1 0 5.11 2.2A0.46 0.46 0 1 0 4.19 2.2Z;e14|M6.65 2.2A0.45 0.45 0 1 0 7.55 2.2A0.45 0.45 0 1 0 6.65 2.2Z;e14|M9.12 2.2A0.43 0.43 0 1 0 9.98 2.2A0.43 0.43 0 1 0 9.12 2.2Z;e14|M11.58 2.2A0.42 0.42 0 1 0 12.42 2.2A0.42 0.42 0 1 0 11.58 2.2Z;e14|M14.02 2.2A0.43 0.43 0 1 0 14.88 2.2A0.43 0.43 0 1 0 14.02 2.2Z;e14|M16.39 2.2A0.51 0.51 0 1 0 17.41 2.2A0.51 0.51 0 1 0 16.39 2.2Z;e19|M18.8 2.2A0.55 0.55 0 1 0 19.9 2.2A0.55 0.55 0 1 0 18.8 2.2Z;e14|M21.35 2.2A0.45 0.45 0 1 0 22.25 2.2A0.45 0.45 0 1 0 21.35 2.2Z;e18|M1.66 4.65A0.54 0.54 0 1 0 2.74 4.65A0.54 0.54 0 1 0 1.66 4.65Z;e49|M3.85 4.65A0.8 0.8 0 1 0 5.45 4.65A0.8 0.8 0 1 0 3.85 4.65Z;e39|M6.39 4.65A0.71 0.71 0 1 0 7.81 4.65A0.71 0.71 0 1 0 6.39 4.65Z;e14|M9.08 4.65A0.47 0.47 0 1 0 10.02 4.65A0.47 0.47 0 1 0 9.08 4.65Z;e14|M11.58 4.65A0.42 0.42 0 1 0 12.42 4.65A0.42 0.42 0 1 0 11.58 4.65Z;e14|M13.96 4.65A0.49 0.49 0 1 0 14.94 4.65A0.49 0.49 0 1 0 13.96 4.65Z;e65|M15.96 4.65A0.94 0.94 0 1 0 17.84 4.65A0.94 0.94 0 1 0 15.96 4.65Z;e85|M18.22 4.65A1.13 1.13 0 1 0 20.48 4.65A1.13 1.13 0 1 0 18.22 4.65Z;e27|M21.19 4.65A0.61 0.61 0 1 0 22.41 4.65A0.61 0.61 0 1 0 21.19 4.65Z;e39|M1.49 7.1A0.71 0.71 0 1 0 2.91 7.1A0.71 0.71 0 1 0 1.49 7.1Z;e100|M3.37 7.1A1.28 1.28 0 1 0 5.93 7.1A1.28 1.28 0 1 0 3.37 7.1Z;e83|M5.99 7.1A1.11 1.11 0 1 0 8.21 7.1A1.11 1.11 0 1 0 5.99 7.1Z;e19|M9 7.1A0.55 0.55 0 1 0 10.1 7.1A0.55 0.55 0 1 0 9 7.1Z;e14|M11.57 7.1A0.43 0.43 0 1 0 12.43 7.1A0.43 0.43 0 1 0 11.57 7.1Z;e14|M13.95 7.1A0.5 0.5 0 1 0 14.95 7.1A0.5 0.5 0 1 0 13.95 7.1Z;e69|M15.92 7.1A0.98 0.98 0 1 0 17.88 7.1A0.98 0.98 0 1 0 15.92 7.1Z;e91|M18.15 7.1A1.2 1.2 0 1 0 20.55 7.1A1.2 1.2 0 1 0 18.15 7.1Z;e29|M21.17 7.1A0.63 0.63 0 1 0 22.43 7.1A0.63 0.63 0 1 0 21."
        "17 7.1Z;e25|M1.61 9.55A0.59 0.59 0 1 0 2.79 9.55A0.59 0.59 0 1 0 1.61 9.55Z;e66|M3.7 9.55A0.95 0.95 0 1 0 5.6 9.55A0.95 0.95 0 1 0 3.7 9.55Z;e52|M6.27 9.55A0.83 0.83 0 1 0 7.93 9.55A0.83 0.83 0 1 0 6.27 9.55Z;e14|M9.05 9.55A0.5 0.5 0 1 0 10.05 9.55A0.5 0.5 0 1 0 9.05 9.55Z;e14|M11.56 9.55A0.44 0.44 0 1 0 12.44 9.55A0.44 0.44 0 1 0 11.56 9.55Z;e14|M14 9.55A0.45 0.45 0 1 0 14.9 9.55A0.45 0.45 0 1 0 14 9.55Z;e18|M16.36 9.55A0.54 0.54 0 1 0 17.44 9.55A0.54 0.54 0 1 0 16.36 9.55Z;e24|M18.77 9.55A0.58 0.58 0 1 0 19.93 9.55A0.58 0.58 0 1 0 18.77 9.55Z;e14|M21.34 9.55A0.46 0.46 0 1 0 22.26 9.55A0.46 0.46 0 1 0 21.34 9.55Z;e14|M1.76 12A0.44 0.44 0 1 0 2.64 12A0.44 0.44 0 1 0 1.76 12Z;e14|M4.15 12A0.5 0.5 0 1 0 5.15 12A0.5 0.5 0 1 0 4.15 12Z;e14|M6.61 12A0.49 0.49 0 1 0 7.59 12A0.49 0.49 0 1 0 6.61 12Z;e15|M9.04 12A0.51 0.51 0 1 0 10.06 12A0.51 0.51 0 1 0 9.04 12Z;e32|M11.35 12A0.65 0.65 0 1 0 12.65 12A0.65 0.65 0 1 0 11.35 12Z;e24|M13.87 12A0.58 0.58 0 1 0 15.03 12A0.58 0.58 0 1 0 13.87 12Z;e14|M16.44 12A0.46 0.46 0 1 0 17.36 12A0.46 0.46 0 1 0 16.44 12Z;e14|M18.91 12A0.44 0.44 0 1 0 19.79 12A0.44 0.44 0 1 0 18.91 12Z;e14|M21.37 12A0.43 0.43 0 1 0 22.23 12A0.43 0.43 0 1 0 21.37 12Z;e14|M1.75 14.45A0.45 0.45 0 1 0 2.65 14.45A0.45 0.45 0 1 0 1.75 14.45Z;e14|M4.15 14.45A0.5 0.5 0 1 0 5.15 14.45A0.5 0.5 0 1 0 4.15 14.45Z;e14|M6.62 14.45A0.48 0.48 0 1 0 7.58 14.45A0.48 0.48 0 1 0 6.62 14.45Z;e41|M8.82 14.45A0.73 0.73 0 1 0 10.28 14.45A0.73 0.73 0 1 0 8.82 14.45Z;e96|M10.76 14.45A1.24 1.24 0 1 0 13.24 14.45A1.24 1.24 0 1 0 10.76 14.45Z;e73|M13.44 14.45A1.01 1.01 0 1 0 15.46 14.45A1.01 1.01 0 1 0 13.44 14.45Z;e30|M16.26 14.45A0.64 0.64 0 1 0 17.54 14.45A0.64 0.64 0 1 0 16.26 14.45Z;e34|M18.69 14.45A0.66 0.66 0 1 0 20.01 14.45A0.66 0.66 0 1 0 18.69 14.45Z;e17|M21.27 14.45A0.53 0.53 0 1 "
        "0 22.33 14.45A0.53 0.53 0 1 0 21.27 14.45Z;e37|M1.51 16.9A0.69 0.69 0 1 0 2.89 16.9A0.69 0.69 0 1 0 1.51 16.9Z;e82|M3.54 16.9A1.11 1.11 0 1 0 5.76 16.9A1.11 1.11 0 1 0 3.54 16.9Z;e38|M6.4 16.9A0.7 0.7 0 1 0 7.8 16.9A0.7 0.7 0 1 0 6.4 16.9Z;e41|M8.82 16.9A0.73 0.73 0 1 0 10.28 16.9A0.73 0.73 0 1 0 8.82 16.9Z;e92|M10.79 16.9A1.21 1.21 0 1 0 13.21 16.9A1.21 1.21 0 1 0 10.79 16.9Z;e73|M13.43 16.9A1.02 1.02 0 1 0 15.47 16.9A1.02 1.02 0 1 0 13.43 16.9Z;e63|M15.97 16.9A0.93 0.93 0 1 0 17.83 16.9A0.93 0.93 0 1 0 15.97 16.9Z;e100|M18.07 16.9A1.28 1.28 0 1 0 20.63 16.9A1.28 1.28 0 1 0 18.07 16.9Z;e55|M20.95 16.9A0.85 0.85 0 1 0 22.65 16.9A0.85 0.85 0 1 0 20.95 16.9Z;e45|M1.44 19.35A0.76 0.76 0 1 0 2.96 19.35A0.76 0.76 0 1 0 1.44 19.35Z;e99|M3.37 19.35A1.28 1.28 0 1 0 5.93 19.35A1.28 1.28 0 1 0 3.37 19.35Z;e43|M6.36 19.35A0.74 0.74 0 1 0 7.84 19.35A0.74 0.74 0 1 0 6.36 19.35Z;e14|M9.04 19.35A0.51 0.51 0 1 0 10.06 19.35A0.51 0.51 0 1 0 9.04 19.35Z;e28|M11.38 19.35A0.62 0.62 0 1 0 12.62 19.35A0.62 0.62 0 1 0 11.38 19.35Z;e25|M13.86 19.35A0.59 0.59 0 1 0 15.04 19.35A0.59 0.59 0 1 0 13.86 19.35Z;e47|M16.13 19.35A0.77 0.77 0 1 0 17.67 19.35A0.77 0.77 0 1 0 16.13 19.35Z;e86|M18.2 19.35A1.15 1.15 0 1 0 20.5 19.35A1.15 1.15 0 1 0 18.2 19.35Z;e46|M21.03 19.35A0.77 0.77 0 1 0 22.57 19.35A0.77 0.77 0 1 0 21.03 19.35Z;e14|M1.72 21.8A0.48 0.48 0 1 0 2.68 21.8A0.48 0.48 0 1 0 1.72 21.8Z;e23|M4.07 21.8A0.58 0.58 0 1 0 5.23 21.8A0.58 0.58 0 1 0 4.07 21.8Z;e14|M6.62 21.8A0.48 0.48 0 1 0 7.58 21.8A0.48 0.48 0 1 0 6.62 21.8Z;e14|M9.12 21.8A0.43 0.43 0 1 0 9.98 21.8A0.43 0.43 0 1 0 9.12 21.8Z;e14|M11.57 21.8A0.43 0.43 0 1 0 12.43 21.8A0.43 0.43 0 1 0 11.57 21.8Z;e14|M14.01 21.8A0.44 0.44 0 1 0 14.89 21.8A0.44 0.44 0 1 0 14.01 21.8Z;e14|M16.42 21.8A0.48 0.48 0 1 0 17.38 21.8A0.48 0.48 0 1 0 16.42 21.8"
        "Z;e19|M18.8 21.8A0.55 0.55 0 1 0 19.9 21.8A0.55 0.55 0 1 0 18.8 21.8Z;e14|M21.32 21.8A0.48 0.48 0 1 0 22.28 21.8A0.48 0.48 0 1 0 21.32 21.8Z" },
    { "Distortion",
        "s|M1.6 21.28L4.2 18.86L6.8 21.07L9.4 18.71L12 21.51L14.6 17.98L17.2 20.36L19.8 16.79L22.4 20.57;a62|M3.4 16.24L5.55 13.71L7.7 16.08L9.85 13.31L12 16.13L14.15 13.35L16.3 16.77L18.45 14.26L20.6 15.95;a32|M5.4 13.2L7.05 11.8L8.7 13.36L10.35 12.41L12 13.6L13.65 11.97L15.3 13.36L16.95 11.86L18.6 13.41;s|M1.6 3.03L4.2 5.94L6.8 2.59L9.4 7.4L12 2.41L14.6 6.32L17.2 3.61L19.8 5.07L22.4 3.15;a62|M3.4 7.71L5.55 9.67L7.7 7.72L9.85 9.23L12 7.93L14.15 10.45L16.3 7.79L18.45 9.14L20.6 7.67;a32|M5.4 10.63L7.05 11.92L8.7 10.86L10.35 11.81L12 10.65L13.65 11.95L15.3 10.49L16.95 11.86L18.6 10.71" },
    { "Clipper",
        "d|M2.2 6h2.4a0.4 0.4 0 0 1 0.4 0.4v11.2a0.4 0.4 0 0 1 -0.4 0.4h-2.4a0.4 0.4 0 0 1 -0.4 -0.4v-11.2a0.4 0.4 0 0 1 0.4 -0.4ZM6.5 6h2.4a0.4 0.4 0 0 1 0.4 0.4v11.2a0.4 0.4 0 0 1 -0.4 0.4h-2.4a0.4 0.4 0 0 1 -0.4 -0.4v-11.2a0.4 0.4 0 0 1 0.4 -0.4ZM10.8 6.6h2.4a0.4 0.4 0 0 1 0.4 0.4v10a0.4 0.4 0 0 1 -0.4 0.4h-2.4a0.4 0.4 0 0 1 -0.4 -0.4v-10a0.4 0.4 0 0 1 0.4 -0.4ZM15.1 8.6h2.4a0.4 0.4 0 0 1 0.4 0.4v6a0.4 0.4 0 0 1 -0.4 0.4h-2.4a0.4 0.4 0 0 1 -0.4 -0.4v-6a0.4 0.4 0 0 1 0.4 -0.4ZM19.4 10.4h2.4a0.4 0.4 0 0 1 0.4 0.4v2.4a0.4 0.4 0 0 1 -0.4 0.4h-2.4a0.4 0.4 0 0 1 -0.4 -0.4v-2.4a0.4 0.4 0 0 1 0.4 -0.4Z;a60|M2 3.4L22 3.4M2 20.6L22 20.6" },
    { "Waveshaper",
        "a55|M3 8L3 3L8 3M16 3L21 3L21 8M21 16L21 21L16 21M8 21L3 21L3 16;s|M5 12L5.16 10.56L5.31 9.17L5.47 7.88L5.62 6.75L5.78 5.79L5.93 5.03L6.09 4.49L6.24 4.15L6.4 4.01L6.56 4.04L6.71 4.22L6.87 4.52L7.02 4.9L7.18 5.33L7.33 5.78L7.49 6.23L7.64 6.66L7.8 7.04L7.96 7.36L8.11 7.61L8.27 7.78L8.42 7.87L8.58 7.87L8.73 7.78L8.89 7.61L9.04 7.36L9.2 7.04L9.36 6.66L9.51 6.23L9.67 5.78L9.82 5.33L9.98 4.9L10.13 4.52L10.29 4.22L10.44 4.04L10.6 4.01L10.76 4.15L10.91 4.49L11.07 5.03L11.22 5.79L11.38 6.75L11.53 7.88L11.69 9.17L11.84 10.56L12 12L12.16 13.44L12.31 14.83L12.47 16.12L12.62 17.25L12.78 18.21L12.93 18.97L13.09 19.51L13.24 19.85L13.4 19.99L13.56 19.96L13.71 19.78L13.87 19.48L14.02 19.1L14.18 18.67L14.33 18.22L14.49 17.77L14.64 17.34L14.8 16.96L14.96 16.64L15.11 16.39L15.27 16.22L15.42 16.13L15.58 16.13L15.73 16.22L15.89 16.39L16.04 16.64L16.2 16.96L16.36 17.34L16.51 17.77L16.67 18.22L16.82 18.67L16.98 19.1L17.13 19.48L17.29 19.78L17.44 19.96L17.6 19.99L17.76 19.85L17.91 19.51L18.07 18.97L18.22 18.21L18.38 17.25L18.53 16.12L18.69 14.83L18.84 13.44L19 12" },
    { "Chorus",
        "a25|M2 3.6L2.33 3.41L2.67 3.23L3 3.06L3.33 2.89L3.67 2.75L4 2.63L4.33 2.53L4.67 2.46L5 2.41L5.33 2.4L5.67 2.41L6 2.46L6.33 2.53L6.67 2.63L7 2.75L7.33 2.89L7.67 3.06L8 3.23L8.33 3.41L8.67 3.6L9 3.79L9.33 3.97L9.67 4.14L10 4.31L10.33 4.45L10.67 4.57L11 4.67L11.33 4.74L11.67 4.79L12 4.8L12.33 4.79L12.67 4.74L13 4.67L13.33 4.57L13.67 4.45L14 4.31L14.33 4.14L14.67 3.97L15 3.79L15.33 3.6L15.67 3.41L16 3.23L16.33 3.06L16.67 2.89L17 2.75L17.33 2.63L17.67 2.53L18 2.46L18.33 2.41L18.67 2.4L19 2.41L19.33 2.46L19.67 2.53L20 2.63L20.33 2.75L20.67 2.89L21 3.06L21.33 3.23L21.67 3.41L22 3.6;a45|M2 7.22L2.33 7.06L2.67 6.93L3 6.81L3.33 6.71L3.67 6.65L4 6.61L4.33 6.6L4.67 6.62L5 6.67L5.33 6.75L5.67 6.85L6 6.98L6.33 7.13L6.67 7.29L7 7.47L7.33 7.65L7.67 7.84L8 8.02L8.33 8.21L8.67 8.38L9 8.54L9.33 8.67L9.67 8.79L10 8.89L10.33 8.95L10.67 8.99L11 9L11.33 8.98L11.67 8.93L12 8.85L12.33 8.75L12.67 8.62L13 8.47L13.33 8.31L13.67 8.13L14 7.95L14.33 7.76L14.67 7.58L15 7.39L15.33 7.22L15.67 7.06L16 6.93L16.33 6.81L16.67 6.71L17 6.65L17.33 6.61L17.67 6.6L18 6.62L18.33 6.67L18.67 6.75L19 6.85L19.33 6.98L19.67 7.13L20 7.29L20.33 7.47L20.67 7.65L21 7.84L21.33 8.02L21.67 8.21L22 8.38;a70|M2 10.99L2.33 10.9L2.67 10.84L3 10.81L3.33 10.8L3.67 10.83L4 10.88L4.33 10.97L4.67 11.08L5 11.21L5.33 11.36L5.67 11.52L6 11.7L6.33 11.89L6.67 12.08L7 12.26L7.33 12.44L7.67 12.61L8 12.76L8.33 12.9L8.67 13.01L9 13.1L9.33 13.16L9.67 13.19L10 13.2L10.33 13.17L10.67 13.12L11 13.03L11.33 12.92L11.67 12.79L12 12.64L12.33 12.48L12.67 12.3L13 12.11L13.33 11.92L13.67 11.74L14 11.56L14.33 11.39L14.67 11.24L15 11.1L15.33 10.99L15.67 10.9L16 10.84L16.33 10.81L16.67 10.8L17 10.83L17.33 10.88L17.67 10.97L18 11.08L18.33 11.21L18.67 11.36L19 11.52L19.33 11.7L19.67 11.89L20 12.08L20.33 12.26L20.67 12.44L21 12.61L21.33 12.76L21.67 12.9L22 13"
        ".01;a100|M2 15L2.33 15.01L2.67 15.04L3 15.1L3.33 15.19L3.67 15.3L4 15.44L4.33 15.59L4.67 15.76L5 15.94L5.33 16.12L5.67 16.31L6 16.5L6.33 16.68L6.67 16.84L7 16.99L7.33 17.12L7.67 17.23L8 17.32L8.33 17.37L8.67 17.4L9 17.39L9.33 17.36L9.67 17.3L10 17.21L10.33 17.1L10.67 16.96L11 16.81L11.33 16.64L11.67 16.46L12 16.28L12.33 16.09L12.67 15.9L13 15.72L13.33 15.56L13.67 15.41L14 15.28L14.33 15.17L14.67 15.08L15 15.03L15.33 15L15.67 15.01L16 15.04L16.33 15.1L16.67 15.19L17 15.3L17.33 15.44L17.67 15.59L18 15.76L18.33 15.94L18.67 16.12L19 16.31L19.33 16.5L19.67 16.68L20 16.84L20.33 16.99L20.67 17.12L21 17.23L21.33 17.32L21.67 17.37L22 17.4;a100|M2 19.31L2.33 19.41L2.67 19.53L3 19.66L3.33 19.82L3.67 19.99L4 20.18L4.33 20.36L4.67 20.55L5 20.73L5.33 20.91L5.67 21.07L6 21.22L6.33 21.35L6.67 21.45L7 21.53L7.33 21.58L7.67 21.6L8 21.59L8.33 21.55L8.67 21.49L9 21.39L9.33 21.27L9.67 21.14L10 20.98L10.33 20.81L10.67 20.62L11 20.44L11.33 20.25L11.67 20.07L12 19.89L12.33 19.73L12.67 19.58L13 19.45L13.33 19.35L13.67 19.27L14 19.22L14.33 19.2L14.67 19.21L15 19.25L15.33 19.31L15.67 19.41L16 19.53L16.33 19.66L16.67 19.82L17 19.99L17.33 20.18L17.67 20.36L18 20.55L18.33 20.73L18.67 20.91L19 21.07L19.33 21.22L19.67 21.35L20 21.45L20.33 21.53L20.67 21.58L21 21.6L21.33 21.59L21.67 21.55L22 21.49" },
    { "Flanger",
        "e96|M3.8 2L4.14 2.5L4.46 3L4.75 3.5L5 4L7.1 4L6.85 3.5L6.56 3L6.24 2.5L5.9 2Z;e72|M5 4L5.22 4.5L5.39 5L5.51 5.5L5.58 6L7.68 6L7.61 5.5L7.49 5L7.32 4.5L7.1 4Z;e41|M5.58 6L5.6 6.5L5.57 7L5.49 7.5L5.35 8L7.45 8L7.59 7.5L7.67 7L7.7 6.5L7.68 6Z;e23|M5.35 8L5.17 8.5L4.95 9L4.69 9.5L4.39 10L6.49 10L6.79 9.5L7.05 9L7.27 8.5L7.45 8Z;e20|M4.39 10L4.07 10.5L3.73 11L3.37 11.5L3 12L5.1 12L5.47 11.5L5.83 11L6.17 10.5L6.49 10Z;e22|M3 12L2.63 12.5L2.27 13L1.93 13.5L1.61 14L3.71 14L4.03 13.5L4.37 13L4.73 12.5L5.1 12Z;e39|M1.61 14L1.31 14.5L1.05 15L0.83 15.5L0.65 16L2.75 16L2.93 15.5L3.15 15L3.41 14.5L3.71 14Z;e69|M0.65 16L0.51 16.5L0.43 17L0.4 17.5L0.42 18L2.52 18L2.5 17.5L2.53 17L2.61 16.5L2.75 16Z;e95|M0.42 18L0.49 18.5L0.61 19L0.78 19.5L1 20L3.1 20L2.88 19.5L2.71 19L2.59 18.5L2.52 18Z;e97|M1 20L1.25 20.5L1.54 21L1.86 21.5L2.2 22L4.3 22L3.96 21.5L3.64 21L3.35 20.5L3.1 20Z;e87|M7.4 2L7.74 2.5L8.06 3L8.35 3.5L8.6 4L10.7 4L10.45 3.5L10.16 3L9.84 2.5L9.5 2Z;e99|M8.6 4L8.82 4.5L8.99 5L9.11 5.5L9.18 6L11.28 6L11.21 5.5L11.09 5L10.92 4.5L10.7 4Z;e85|M9.18 6L9.2 6.5L9.17 7L9.09 7.5L8.95 8L11.05 8L11.19 7.5L11.27 7L11.3 6.5L11.28 6Z;e55|M8.95 8L8.77 8.5L8.55 9L8.29 9.5L7.99 10L10.09 10L10.39 9.5L10.65 9L10.87 8.5L11.05 8Z;e29|M7.99 10L7.67 10.5L7.33 11L6.97 11.5L6.6 12L8.7 12L9.07 11.5L9.43 11L9.77 10.5L10.09 10Z;e20|M6.6 12L6.23 12.5L5.87 13L5.53 13.5L5.21 14L7.31 14L7.63 13.5L7.97 13L8.33 12.5L8.7 12Z;e20|M5.21 14L4.91 14.5L4.65 15L4.43 15.5L4.25 16L6.35 16L6.53 15.5L6.75 15L7.01 14.5L7.31 14Z;e29|M4.25 16L4.11 16.5L4.03 17L4 17.5L4.02 18L6.12 18L6.1 17.5L6.13 17L6.21 16.5L6.35 16Z;e55|M4.02 18L4.09 18.5L4.21 19L4.38 19.5L4.6 20L6.7 20L6.48 19.5L6.31 19L6.19 18.5L6.12 18Z;e85|M4.6 20L4.85 20.5L5.14 21L5.46 21.5L5.8 22L7.9 22L7.56 21.5L7.24 21L6.95 20.5L6.7 20Z;e44|M11 2L11.34 2.5L11.66 3L11."
        "95 3.5L12.2 4L14.3 4L14.05 3.5L13.76 3L13.44 2.5L13.1 2Z;e75|M12.2 4L12.42 4.5L12.59 5L12.71 5.5L12.78 6L14.88 6L14.81 5.5L14.69 5L14.52 4.5L14.3 4Z;e97|M12.78 6L12.8 6.5L12.77 7L12.69 7.5L12.55 8L14.65 8L14.79 7.5L14.87 7L14.9 6.5L14.88 6Z;e95|M12.55 8L12.37 8.5L12.15 9L11.89 9.5L11.59 10L13.69 10L13.99 9.5L14.25 9L14.47 8.5L14.65 8Z;e69|M11.59 10L11.27 10.5L10.93 11L10.57 11.5L10.2 12L12.3 12L12.67 11.5L13.03 11L13.37 10.5L13.69 10Z;e39|M10.2 12L9.83 12.5L9.47 13L9.13 13.5L8.81 14L10.91 14L11.23 13.5L11.57 13L11.93 12.5L12.3 12Z;e22|M8.81 14L8.51 14.5L8.25 15L8.03 15.5L7.85 16L9.95 16L10.13 15.5L10.35 15L10.61 14.5L10.91 14Z;e20|M7.85 16L7.71 16.5L7.63 17L7.6 17.5L7.62 18L9.72 18L9.7 17.5L9.73 17L9.81 16.5L9.95 16Z;e23|M7.62 18L7.69 18.5L7.81 19L7.98 19.5L8.2 20L10.3 20L10.08 19.5L9.91 19L9.79 18.5L9.72 18Z;e41|M8.2 20L8.45 20.5L8.74 21L9.06 21.5L9.4 22L11.5 22L11.16 21.5L10.84 21L10.55 20.5L10.3 20Z;e21|M14.6 2L14.94 2.5L15.26 3L15.55 3.5L15.8 4L17.9 4L17.65 3.5L17.36 3L17.04 2.5L16.7 2Z;e33|M15.8 4L16.02 4.5L16.19 5L16.31 5.5L16.38 6L18.48 6L18.41 5.5L18.29 5L18.12 4.5L17.9 4Z;e60|M16.38 6L16.4 6.5L16.37 7L16.29 7.5L16.15 8L18.25 8L18.39 7.5L18.47 7L18.5 6.5L18.48 6Z;e89|M16.15 8L15.97 8.5L15.75 9L15.49 9.5L15.19 10L17.29 10L17.59 9.5L17.85 9L18.07 8.5L18.25 8Z;e99|M15.19 10L14.87 10.5L14.53 11L14.17 11.5L13.8 12L15.9 12L16.27 11.5L16.63 11L16.97 10.5L17.29 10Z;e83|M13.8 12L13.43 12.5L13.07 13L12.73 13.5L12.41 14L14.51 14L14.83 13.5L15.17 13L15.53 12.5L15.9 12Z;e52|M12.41 14L12.11 14.5L11.85 15L11.63 15.5L11.45 16L13.55 16L13.73 15.5L13.95 15L14.21 14.5L14.51 14Z;e28|M11.45 16L11.31 16.5L11.23 17L11.2 17.5L11.22 18L13.32 18L13.3 17.5L13.33 17L13.41 16.5L13.55 16Z;e20|M11.22 18L11.29 18.5L11.41 19L11.58 19.5L11.8 20L13.9 20L13.68 19.5L13.51 19L13.39 18.5L13.32 18Z;e2"
        "0|M11.8 20L12.05 20.5L12.34 21L12.66 21.5L13 22L15.1 22L14.76 21.5L14.44 21L14.15 20.5L13.9 20Z;e21|M18.2 2L18.54 2.5L18.86 3L19.15 3.5L19.4 4L21.5 4L21.25 3.5L20.96 3L20.64 2.5L20.3 2Z;e20|M19.4 4L19.62 4.5L19.79 5L19.91 5.5L19.98 6L22.08 6L22.01 5.5L21.89 5L21.72 4.5L21.5 4Z;e25|M19.98 6L20 6.5L19.97 7L19.89 7.5L19.75 8L21.85 8L21.99 7.5L22.07 7L22.1 6.5L22.08 6Z;e46|M19.75 8L19.57 8.5L19.35 9L19.09 9.5L18.79 10L20.89 10L21.19 9.5L21.45 9L21.67 8.5L21.85 8Z;e77|M18.79 10L18.47 10.5L18.13 11L17.77 11.5L17.4 12L19.5 12L19.87 11.5L20.23 11L20.57 10.5L20.89 10Z;e98|M17.4 12L17.03 12.5L16.67 13L16.33 13.5L16.01 14L18.11 14L18.43 13.5L18.77 13L19.13 12.5L19.5 12Z;e93|M16.01 14L15.71 14.5L15.45 15L15.23 15.5L15.05 16L17.15 16L17.33 15.5L17.55 15L17.81 14.5L18.11 14Z;e66|M15.05 16L14.91 16.5L14.83 17L14.8 17.5L14.82 18L16.92 18L16.9 17.5L16.93 17L17.01 16.5L17.15 16Z;e37|M14.82 18L14.89 18.5L15.01 19L15.18 19.5L15.4 20L17.5 20L17.28 19.5L17.11 19L16.99 18.5L16.92 18Z;e22|M15.4 20L15.65 20.5L15.94 21L16.26 21.5L16.6 22L18.7 22L18.36 21.5L18.04 21L17.75 20.5L17.5 20Z" },
    { "Phaser",
        "a99|M13.53 4.1L23.52 17.86;a99|M13.18 4.32L20.9 19.46;a99|M12.8 4.47L18.06 20.64;a89|M12.41 4.57L15.07 21.36;a47|M12 4.6L12 21.6;a14|M11.59 4.57L8.93 21.36;a52|M11.2 4.47L5.94 20.64;a90|M10.82 4.32L3.1 19.46;a99|M10.47 4.1L0.48 17.86" },
    { "Hyper / Dimension",
        "a100|M2 12L22 12;a72|M2 8.4L22 15.6M2 15.6L22 8.4;a44|M2 5L22 19M2 19L22 5;a22|M2 2L22 22M2 22L22 2" },
    { "Bode",
        "s|M2 5L9 5M14 8.5L22 8.5M4 12L12 12M15 15.5L21 15.5M2 19L10 19;a38|M12 5L16 5M6 8.5L11 8.5M15 12L18 12M8 15.5L12 15.5M13 19L19 19" },
    { "Delay",
        "e100|M3.4 2.4h2.6a1 1 0 0 1 1 1v2.6a1 1 0 0 1 -1 1h-2.6a1 1 0 0 1 -1 -1v-2.6a1 1 0 0 1 1 -1Z;e68|M8.2 7.2h2.6a1 1 0 0 1 1 1v2.6a1 1 0 0 1 -1 1h-2.6a1 1 0 0 1 -1 -1v-2.6a1 1 0 0 1 1 -1Z;e42|M13 12h2.6a1 1 0 0 1 1 1v2.6a1 1 0 0 1 -1 1h-2.6a1 1 0 0 1 -1 -1v-2.6a1 1 0 0 1 1 -1Z;e22|M17.8 16.8h2.6a1 1 0 0 1 1 1v2.6a1 1 0 0 1 -1 1h-2.6a1 1 0 0 1 -1 -1v-2.6a1 1 0 0 1 1 -1Z" },
    { "Reverb",
        "a60|M16.7 4.6A1.3 0.55 0 1 0 19.3 4.6A1.3 0.55 0 1 0 16.7 4.6Z;a30|M15.4 4.6A2.6 1.09 0 1 0 20.6 4.6A2.6 1.09 0 1 0 15.4 4.6Z;a80|M5.84 9A1.56 0.66 0 1 0 8.96 9A1.56 0.66 0 1 0 5.84 9Z;a50|M4.27 9A3.13 1.31 0 1 0 10.53 9A3.13 1.31 0 1 0 4.27 9Z;a26|M2.8 9A4.6 1.93 0 1 0 12 9A4.6 1.93 0 1 0 2.8 9Z;a100|M11.88 17.4A2.52 1.06 0 1 0 16.92 17.4A2.52 1.06 0 1 0 11.88 17.4Z;a58|M9.37 17.4A5.03 2.11 0 1 0 19.43 17.4A5.03 2.11 0 1 0 9.37 17.4Z;a28|M7 17.4A7.4 3.11 0 1 0 21.8 17.4A7.4 3.11 0 1 0 7 17.4Z" },
    { "Convolve",
        "e40|M1.76 7.2A0.64 0.64 0 1 0 3.04 7.2A0.64 0.64 0 1 0 1.76 7.2Z;e32|M1.82 9.6A0.58 0.58 0 1 0 2.98 9.6A0.58 0.58 0 1 0 1.82 9.6Z;e66|M1.53 12A0.87 0.87 0 1 0 3.27 12A0.87 0.87 0 1 0 1.53 12Z;e62|M1.57 14.4A0.83 0.83 0 1 0 3.23 14.4A0.83 0.83 0 1 0 1.57 14.4Z;e13|M1.98 16.8A0.42 0.42 0 1 0 2.82 16.8A0.42 0.42 0 1 0 1.98 16.8Z;e26|M4.28 4.8A0.52 0.52 0 1 0 5.32 4.8A0.52 0.52 0 1 0 4.28 4.8Z;e18|M4.34 7.2A0.46 0.46 0 1 0 5.26 7.2A0.46 0.46 0 1 0 4.34 7.2Z;e50|M4.07 9.6A0.73 0.73 0 1 0 5.53 9.6A0.73 0.73 0 1 0 4.07 9.6Z;e57|M4.01 12A0.79 0.79 0 1 0 5.59 12A0.79 0.79 0 1 0 4.01 12Z;e100|M3.65 14.4A1.15 1.15 0 1 0 5.95 14.4A1.15 1.15 0 1 0 3.65 14.4Z;e63|M3.96 16.8A0.84 0.84 0 1 0 5.64 16.8A0.84 0.84 0 1 0 3.96 16.8Z;e66|M3.93 19.2A0.87 0.87 0 1 0 5.67 19.2A0.87 0.87 0 1 0 3.93 19.2Z;e48|M6.49 2.4A0.71 0.71 0 1 0 7.91 2.4A0.71 0.71 0 1 0 6.49 2.4Z;e43|M6.53 4.8A0.67 0.67 0 1 0 7.87 4.8A0.67 0.67 0 1 0 6.53 4.8Z;e71|M6.29 7.2A0.91 0.91 0 1 0 8.11 7.2A0.91 0.91 0 1 0 6.29 7.2Z;e70|M6.3 9.6A0.9 0.9 0 1 0 8.1 9.6A0.9 0.9 0 1 0 6.3 9.6Z;e12|M6.9 12A0.3 0.3 0 1 0 7.5 12A0.3 0.3 0 1 0 6.9 12Z;e38|M6.57 14.4A0.63 0.63 0 1 0 7.83 14.4A0.63 0.63 0 1 0 6.57 14.4Z;e20|M6.72 16.8A0.48 0.48 0 1 0 7.68 16.8A0.48 0.48 0 1 0 6.72 16.8Z;e12|M6.83 19.2A0.37 0.37 0 1 0 7.57 19.2A0.37 0.37 0 1 0 6.83 19.2Z;e95|M6.09 21.6A1.11 1.11 0 1 0 8.31 21.6A1.11 1.11 0 1 0 6.09 21.6Z;e65|M8.74 2.4A0.86 0.86 0 1 0 10.46 2.4A0.86 0.86 0 1 0 8.74 2.4Z;e81|M8.61 4.8A0.99 0.99 0 1 0 10.59 4.8A0.99 0.99 0 1 0 8.61 4.8Z;e12|M9.26 7.2A0.34 0.34 0 1 0 9.94 7.2A0.34 0.34 0 1 0 9.26 7.2Z;e12|M9.27 9.6A0.33 0.33 0 1 0 9.93 9.6A0.33 0.33 0 1 0 9.27 9.6Z;e31|M9.03 12A0.57 0.57 0 1 0 10.17 12A0.57 0.57 0 1 0 9.03 12Z;e100|M8.45 14.4A1.15 1.15 0 1 0 10.75 14.4A1.15 1.15 0 1 0 8.45 14.4Z;e60|M8.79 16.8A0.81 0.81 0 1 0 10.4"
        "1 16.8A0.81 0.81 0 1 0 8.79 16.8Z;e24|M9.1 19.2A0.5 0.5 0 1 0 10.1 19.2A0.5 0.5 0 1 0 9.1 19.2Z;e49|M8.88 21.6A0.72 0.72 0 1 0 10.32 21.6A0.72 0.72 0 1 0 8.88 21.6Z;e64|M11.15 2.4A0.85 0.85 0 1 0 12.85 2.4A0.85 0.85 0 1 0 11.15 2.4Z;e86|M10.96 4.8A1.04 1.04 0 1 0 13.04 4.8A1.04 1.04 0 1 0 10.96 4.8Z;e28|M11.46 7.2A0.54 0.54 0 1 0 12.54 7.2A0.54 0.54 0 1 0 11.46 7.2Z;e69|M11.11 9.6A0.89 0.89 0 1 0 12.89 9.6A0.89 0.89 0 1 0 11.11 9.6Z;e93|M10.9 12A1.1 1.1 0 1 0 13.1 12A1.1 1.1 0 1 0 10.9 12Z;e69|M11.11 14.4A0.89 0.89 0 1 0 12.89 14.4A0.89 0.89 0 1 0 11.11 14.4Z;e28|M11.46 16.8A0.54 0.54 0 1 0 12.54 16.8A0.54 0.54 0 1 0 11.46 16.8Z;e86|M10.96 19.2A1.04 1.04 0 1 0 13.04 19.2A1.04 1.04 0 1 0 10.96 19.2Z;e64|M11.15 21.6A0.85 0.85 0 1 0 12.85 21.6A0.85 0.85 0 1 0 11.15 21.6Z;e49|M13.68 2.4A0.72 0.72 0 1 0 15.12 2.4A0.72 0.72 0 1 0 13.68 2.4Z;e24|M13.9 4.8A0.5 0.5 0 1 0 14.9 4.8A0.5 0.5 0 1 0 13.9 4.8Z;e60|M13.59 7.2A0.81 0.81 0 1 0 15.21 7.2A0.81 0.81 0 1 0 13.59 7.2Z;e100|M13.25 9.6A1.15 1.15 0 1 0 15.55 9.6A1.15 1.15 0 1 0 13.25 9.6Z;e31|M13.83 12A0.57 0.57 0 1 0 14.97 12A0.57 0.57 0 1 0 13.83 12Z;e12|M14.07 14.4A0.33 0.33 0 1 0 14.73 14.4A0.33 0.33 0 1 0 14.07 14.4Z;e12|M14.06 16.8A0.34 0.34 0 1 0 14.74 16.8A0.34 0.34 0 1 0 14.06 16.8Z;e81|M13.41 19.2A0.99 0.99 0 1 0 15.39 19.2A0.99 0.99 0 1 0 13.41 19.2Z;e65|M13.54 21.6A0.86 0.86 0 1 0 15.26 21.6A0.86 0.86 0 1 0 13.54 21.6Z;e95|M15.69 2.4A1.11 1.11 0 1 0 17.91 2.4A1.11 1.11 0 1 0 15.69 2.4Z;e12|M16.43 4.8A0.37 0.37 0 1 0 17.17 4.8A0.37 0.37 0 1 0 16.43 4.8Z;e20|M16.32 7.2A0.48 0.48 0 1 0 17.28 7.2A0.48 0.48 0 1 0 16.32 7.2Z;e38|M16.17 9.6A0.63 0.63 0 1 0 17.43 9.6A0.63 0.63 0 1 0 16.17 9.6Z;e12|M16.5 12A0.3 0.3 0 1 0 17.1 12A0.3 0.3 0 1 0 16.5 12Z;e70|M15.9 14.4A0.9 0.9 0 1 0 17.7 14.4A0.9 0.9 0 1 0 15.9 14.4Z;e71|M15.89 1"
        "6.8A0.91 0.91 0 1 0 17.71 16.8A0.91 0.91 0 1 0 15.89 16.8Z;e43|M16.13 19.2A0.67 0.67 0 1 0 17.47 19.2A0.67 0.67 0 1 0 16.13 19.2Z;e48|M16.09 21.6A0.71 0.71 0 1 0 17.51 21.6A0.71 0.71 0 1 0 16.09 21.6Z;e66|M18.33 4.8A0.87 0.87 0 1 0 20.07 4.8A0.87 0.87 0 1 0 18.33 4.8Z;e63|M18.36 7.2A0.84 0.84 0 1 0 20.04 7.2A0.84 0.84 0 1 0 18.36 7.2Z;e100|M18.05 9.6A1.15 1.15 0 1 0 20.35 9.6A1.15 1.15 0 1 0 18.05 9.6Z;e57|M18.41 12A0.79 0.79 0 1 0 19.99 12A0.79 0.79 0 1 0 18.41 12Z;e50|M18.47 14.4A0.73 0.73 0 1 0 19.93 14.4A0.73 0.73 0 1 0 18.47 14.4Z;e18|M18.74 16.8A0.46 0.46 0 1 0 19.66 16.8A0.46 0.46 0 1 0 18.74 16.8Z;e26|M18.68 19.2A0.52 0.52 0 1 0 19.72 19.2A0.52 0.52 0 1 0 18.68 19.2Z;e13|M21.18 7.2A0.42 0.42 0 1 0 22.02 7.2A0.42 0.42 0 1 0 21.18 7.2Z;e62|M20.77 9.6A0.83 0.83 0 1 0 22.43 9.6A0.83 0.83 0 1 0 20.77 9.6Z;e66|M20.73 12A0.87 0.87 0 1 0 22.47 12A0.87 0.87 0 1 0 20.73 12Z;e32|M21.02 14.4A0.58 0.58 0 1 0 22.18 14.4A0.58 0.58 0 1 0 21.02 14.4Z;e40|M20.96 16.8A0.64 0.64 0 1 0 22.24 16.8A0.64 0.64 0 1 0 20.96 16.8Z" },
    { "Utility",
        "s|M20 6.500A5.500 5.500 0 0 1 12.500 13L6 20.500A2.300 2.300 0 0 1 2.800 17.300L10.500 11A5.500 5.500 0 0 1 17 3.700L14 7L17 10Z" } };
struct Layer { juce::Path path; float width = 1.7f, alpha = 1.0f; bool fill = false; };
const std::vector<Layer>& layersFor (const juce::String& type)
{
    static std::map<juce::String, std::vector<Layer>> made;
    auto it = made.find (type);
    if (it != made.end()) return it->second;
    std::vector<Layer> v;
    for (const auto& i : iconArt)
        if (type == i.name)
            for (const auto& l : juce::StringArray::fromTokens (i.art, ";", ""))
            {
                Layer y; const auto kind = l.upToFirstOccurrenceOf ("|", false, false);
                y.path = juce::Drawable::parseSVGPath (l.fromFirstOccurrenceOf ("|", false, false));
                if (kind == "f") y.alpha = 0.42f; else if (kind == "w") y.width = 3.2f; else if (kind == "t") y.width = 1.0f; else if (kind == "d") y.fill = true;
                else if (kind.startsWith ("a")) y.alpha = kind.substring (1).getFloatValue() / 100.0f;
                else if (kind.startsWith ("e")) { y.alpha = kind.substring (1).getFloatValue() / 100.0f; y.fill = true; }
                v.push_back (std::move (y));
            }
    return made.emplace (type, std::move (v)).first->second;
}
}
bool hasAnimation (const juce::String& type) { return table().count (type) > 0; }
double loopSeconds (const juce::String& type) { const auto it = table().find (type); return it == table().end() ? 4.0 : it->second.seconds; }
void drawAnimation (juce::Graphics& g, juce::Rectangle<float> box, const juce::String& type, juce::Colour colour, double phase, const State& s)
{
    const auto it = table().find (type);
    if (it == table().end() || box.isEmpty()) return;
    juce::Graphics::ScopedSaveState keep (g);
    juce::Path clip; clip.addRoundedRectangle (box, 14.0f); g.reduceClipRegion (clip);
    g.addTransform (juce::AffineTransform::scale (juce::jmin (box.getHeight() / 138.0f, box.getWidth() / 246.0f)).translated (box.getCentreX(), box.getCentreY()));
    G = &g; col = colour; p = phase - floor (phase); a = cl (s.amount);
    flt = { s.cutoff, s.res, s.mode, s.response, s.turns }; for (int i = 0; i < 3; ++i) bandAmt[i] = cl (s.band[i]);
    curve = s.curve; curveMine = s.curveMine;
    it->second.draw();
    G = nullptr;
}
juce::Rectangle<float> waveshaperField (juce::Rectangle<float> box)
{
    const float k = juce::jmin (box.getHeight() / 138.0f, box.getWidth() / 246.0f);
    return { box.getCentreX() - 104.0f * k, box.getCentreY() - 46.0f * k, 92.0f * k, 92.0f * k };
}
void drawIcon (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& type, juce::Colour c)
{
    const float k = r.getWidth() / 24.0f; const auto t = juce::AffineTransform::scale (k).translated (r.getX(), r.getY());
    for (const auto& l : layersFor (type))
    {
        g.setColour (c.withMultipliedAlpha (l.alpha));
        if (l.fill) g.fillPath (l.path, t);
        else g.strokePath (l.path, juce::PathStrokeType (l.width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t);
    }
}
}
