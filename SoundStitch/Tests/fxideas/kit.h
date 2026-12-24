// V11 FX animation ideas: a tiny drawing kit. The stage is 210 x 116, centred on 0,0. p = 0..1 through the loop, a = the amount.
#pragma once
#include "../../Source/Ui.h"
#include <cmath>
#include <vector>
namespace fxi
{
using d = double; using P = juce::Point<float>; using std::sin; using std::cos; using std::abs; using std::pow; using std::exp; using std::floor; using std::sqrt; using std::tanh;
constexpr d PI = 3.14159265358979, TAU = 2 * PI;
inline juce::Graphics* G = nullptr; inline d p = 0, a = 0, J = 0;   /* J: how far the amount has carried things (0..1 over the loop, no jumps) */
 inline juce::Colour col;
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
struct Anim { const char* name; void (*draw)(); };
struct Set { const char* name; const char* how; const char* turn; std::vector<Anim> v; };
#define V(n, ...) { n, [] { __VA_ARGS__ } }
Set distortion(), saturation(), waveshaper(), clipper(), filter(), compressor(), hyper(), chorus(), flanger(), phaser(), bode(), delay(), reverb(), convolve(), singles();
}
// ---- round 2 helpers ----
namespace fxi
{
template <class Fn> void scr (int n, int loops, Fn f, d x0 = -102, d x1 = 102)          // n columns scrolling left, the pattern coming round "loops" times
{ const d s = p * loops * n; const int fl = (int) floor (s); for (int i = 0; i <= n; ++i) { const d x = x0 + (x1 - x0) * (i - fr (s)) / (n - 1); if (x >= x0 - .01 && x <= x1 + .01) f (x, (i + fl) % n); } }
inline d lvl (int k) { const d v[] { 1, .5, .82, .36 }; return v[((k % 4) + 4) % 4]; }
inline d hitI (int id, int n, d dec = 4.5) { const d x = 4.0 * id / n; return lvl ((int) x) * exp (-dec * fr (x)); }   // four hits of different loudness across n columns
inline d hitU (d u, d k = 1, d dec = 4.5) { const d x = 4 * u + 4 * k * p; return lvl ((int) floor (x)) * exp (-dec * fr (x)); }
inline d press (d e, d T, d r = .15) { return e > T ? T + (e - T) * r : e; }
}
