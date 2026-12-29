// The drawing kit of the effects' live pictures (V12). The stage is 246 x 138, centred on 0,0, filling its box.
#pragma once
#include "Ui.h"
#include <cmath>
#include <vector>
#include <thread>
#include <functional>
namespace ss::ui::live
{
// V13: the pictures worked out point by point share the work: part (n, of) does every of-th line. More cores: more hands, and finer pictures
inline int cores() { static const int n = juce::SystemStats::getNumCpus() >= 6 ? 4 : 2; return n; }  inline float finer() { return cores() > 2 ? 1.4f : 1.0f; }
// V17.0.1: the small pictures of a panel are painted beside the message thread, several at once (Painters, Modes.cpp). So everything a picture keeps while it is drawn belongs to its thread; who shares the work of one
// picture gets a copy of it: what is not in here (G, col, shine, pale) a file adds with a Carries of its own. One of those painters does its picture alone
inline thread_local bool painter = false;  inline thread_local int crew = 0;   /* V18: the big picture's painter works alone in the background, so it may take helpers */  inline int hands() { return crew > 0 ? crew : painter ? 1 : cores(); }
inline std::vector<std::function<std::function<void()>()>>& carried() { static std::vector<std::function<std::function<void()>()>> all; return all; }
struct Carries { explicit Carries (std::function<std::function<void()>()> f) { carried().push_back (std::move (f)); } };
using d = double; using P = juce::Point<float>; using std::sin; using std::cos; using std::abs; using std::pow; using std::exp; using std::floor; using std::sqrt; using std::tanh;
constexpr d PI = 3.14159265358979, TAU = 2 * PI;
inline thread_local juce::Graphics* G = nullptr; inline thread_local d p = 0, a = 0, J = 0;   /* J: how far the amount has carried things (0..1 over the loop, no jumps) */
extern thread_local juce::Colour col;   // (its home is FxLive.cpp: the Mac's linker finds an inline one that has to be set up twice)
inline thread_local d shine = 1, pale = 0;  inline thread_local float realX = 2, realY = 2;   // realX, realY: how many points of the screen one of the stage's is
template <class Fn> void together (Fn part)
{
    const int n = hands(); if (n < 2) { part (0, 1); return; } std::vector<std::function<void()>> put; for (auto& c : carried()) put.push_back (c()); const auto c0 = col; const d s0 = shine, p0 = pale; std::vector<std::thread> t;
    for (int i = 1; i < n; ++i) t.emplace_back ([&, i, n] { col = c0; shine = s0; pale = p0; for (auto& q : put) q(); part (i, n); }); part (0, n); for (auto& q : t) q.join();
}
inline juce::Image sheet (int w, int h) { return painter ? juce::Image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()) : juce::Image (juce::Image::ARGB, w, h, true); }
// V17.0.1: a picture worked out point by point, as sharp as the screen. line (j, out): the values of row j of ny, nx of them; put (values, first, last, pixels, noise): the points. Where there are fewer values than points on
// the screen, the ones between are worked out from their neighbours (a smooth curve through them, in full precision) and not by stretching a finished small picture: no steps, no blocks. A little noise takes the bands out of the dark
inline const float* noiseLine (int j) { static const std::vector<float> all = [] { std::vector<float> v (64 * 64); juce::Random r (17); for (auto& q : v) q = r.nextFloat(); return v; }(); return all.data() + (j & 63) * 64; }
struct Between { std::vector<int> at; std::vector<float> w; Between (int from, int to) : at ((size_t) to), w ((size_t) to * 4) { for (int i = 0; i < to; ++i) { const float u = ((float) i + .5f) / (float) to * (float) from - .5f, k = std::floor (u), f = u - k; at[(size_t) i] = (int) k; auto* q = w.data() + 4 * i; q[0] = ((-.5f * f + 1) * f - .5f) * f; q[1] = (1.5f * f - 2.5f) * f * f + 1; q[2] = ((-1.5f * f + 2) * f + .5f) * f; q[3] = (.5f * f - .5f) * f * f; } } };
template <class Line, class Put> void fine (int nx, int ny, juce::Rectangle<float> where, Line line, Put put)
{
    const int W = juce::jlimit (8, 1800, juce::roundToInt (where.getWidth() * realX)), H = juce::jlimit (8, 1200, juce::roundToInt (where.getHeight() * realY)); auto im = sheet (W, H); const bool straight = nx >= W;
    {
        juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly);
        if (straight) together ([&] (int o, int of) { std::vector<float> v ((size_t) W); for (int j = o; j < H; j += of) { line (((float) j + .5f) / (float) H, W, v.data()); put (v.data(), W, (juce::PixelARGB*) b.getLinePointer (j), noiseLine (j)); } });
        else
        {
            const Between across (nx, W), down (ny, H); std::vector<float> all ((size_t) (ny * W));
            together ([&] (int o, int of) { std::vector<float> v ((size_t) nx + 6); for (int j = o; j < ny; j += of) { line (((float) j + .5f) / (float) ny, nx, v.data() + 3); v[0] = v[1] = v[2] = v[3]; v[(size_t) nx + 3] = v[(size_t) nx + 4] = v[(size_t) nx + 5] = v[(size_t) nx + 2]; auto* q = all.data() + (size_t) (j * W); for (int i = 0; i < W; ++i) { const float *w = across.w.data() + 4 * i, *s = v.data() + across.at[(size_t) i] + 2; q[i] = w[0] * s[0] + w[1] * s[1] + w[2] * s[2] + w[3] * s[3]; } } });
            together ([&] (int o, int of) { std::vector<float> v ((size_t) W); for (int j = o; j < H; j += of) { const float* w = down.w.data() + 4 * j; const float* r[4]; for (int k = 0; k < 4; ++k) r[k] = all.data() + (size_t) (juce::jlimit (0, ny - 1, down.at[(size_t) j] - 1 + k) * W); for (int i = 0; i < W; ++i) v[(size_t) i] = w[0] * r[0][i] + w[1] * r[1][i] + w[2] * r[2][i] + w[3] * r[3][i]; put (v.data(), W, (juce::PixelARGB*) b.getLinePointer (j), noiseLine (j)); } });
        }
    }
    juce::Graphics::ScopedSaveState k (*G); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->setOpacity (1); G->drawImage (im, where);
}
// 0: nothing, 1: the colour, 2: white
struct Tinted { float r, g, b, much; Tinted (float m) : r (col.getFloatRed()), g (col.getFloatGreen()), b (col.getFloatBlue()), much (m) {} void operator() (const float* v, int n, juce::PixelARGB* px, const float* noise) const { for (int i = 0; i < n; ++i) { const float q = juce::jlimit (0.0f, 2.0f, v[i] * much), al = juce::jmin (1.0f, q), w = juce::jmax (0.0f, q - 1), k = al * 255, z = noise[i & 63]; auto one = [&] (float c) { return (juce::uint8) (k * (c + (1 - c) * w) + z * .999f); }; px[i].setARGB ((juce::uint8) (k + z * .999f), one (r), one (g), one (b)); } } };
inline d hs (d n) { const d v = sin (n * 12.9898 + 78.233) * 43758.5453; return v - floor (v); }
inline d mx (d x, d y) { return x > y ? x : y; }  inline d mn (d x, d y) { return x < y ? x : y; }
inline d cl (d x, d lo = 0, d hi = 1) { return x < lo ? lo : (x > hi ? hi : x); }
inline d mix (d x, d y, d t) { return x + (y - x) * t; }  inline d fr (d x) { return x - floor (x); }  inline d sg (d x) { return x < 0 ? -1 : 1; }
inline d sm (d x) { x = cl (x); return x * x * (3 - 2 * x); }  inline d tri (d x) { return 4 * abs (fr (x) - 0.5) - 1; }
inline d S (d k, d ph = 0) { return sin (TAU * (k * p + ph)); }      // whole k = loops
inline d F (d k, d ph = 0) { return fr (k * p + ph); }
inline d N (d rate, d i) { return hs (i * 7.13 + floor (p * rate) * 3.77); }   // random, changing rate times a loop
inline P pt (d x, d y) { return { (float) x, (float) y }; }  inline P pol (d r, d th, d sx = 1, d sy = 1) { return pt (cos (th) * r * sx, sin (th) * r * sy); }
// V15: how much brighter than drawn (1 and more): the louder the sound and the further the knobs are up. What is already full goes on towards white
inline d over (d al) { return cl ((al * shine - 1) * .9 + (shine - 1) * .35 * cl (al)); }
inline juce::Colour C (d al, int w) { if (w == 2) return juce::Colour (0xff0b0b0e).withAlpha ((float) cl (al)); const auto c = w == 1 ? (pale > 0 ? juce::Colours::white.interpolatedWith (col.brighter (.45f), (float) (.85 * pale)) : juce::Colours::white) : shine > 1 ? col.interpolatedWith (juce::Colours::white, (float) over (al)) : col; return c.withAlpha ((float) cl (al * shine)); }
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
inline void hal (d x, d y, d r, d al, int wh = 0) { drawGlow (*G, pt (x, y), (float) r, wh ? juce::Colours::white : col, (float) cl (al)); }
template <class Fn> void crv (Fn f, d al = 1, d w = 1.3, int wh = 0, bool closed = false, d fill = 0, int n = 160, bool glow = true)
{ if (al <= 0.01) return; juce::Path q; for (int i = 0; i <= n; ++i) { const P z = f ((d) i / n); i ? q.lineTo (z) : q.startNewSubPath (z); } if (closed) q.closeSubPath(); if (fill > 0) { juce::Path k (q); k.closeSubPath(); G->setColour (C (fill, wh)); G->fillPath (k); } stk (q, al, w, wh, glow); }
template <class Fn> void plt (d x0, d x1, Fn f, d al = 1, d w = 1.3, int wh = 0, int n = 150, bool glow = true) { crv ([&] (d u) { return pt (mix (x0, x1, u), f (u)); }, al, w, wh, false, 0, n, glow); }
template <class Fn> void und (d x0, d x1, Fn f, d yb, d al, int wh = 0, int n = 120)   // fill between a curve and a line
{ juce::Path q; q.startNewSubPath (pt (x0, yb)); for (int i = 0; i <= n; ++i) q.lineTo (pt (mix (x0, x1, (d) i / n), f ((d) i / n))); q.lineTo (pt (x1, yb)); q.closeSubPath(); G->setColour (C (al, wh)); G->fillPath (q); }
inline void ply (std::initializer_list<P> v, d al = 1, d w = 1.2, int wh = 0, bool closed = true, d fill = 0)
{ juce::Path q; bool f = true; for (auto z : v) { f ? q.startNewSubPath (z) : q.lineTo (z); f = false; } if (closed) q.closeSubPath(); if (fill > 0) { juce::Path k (q); k.closeSubPath(); G->setColour (C (fill, wh)); G->fillPath (k); } if (al > 0.01) stk (q, al, w, wh, false); }
inline void tx (d x, d y, const char* s, d al = 0.5, d size = 9) { G->setColour (C (al, 1)); G->setFont (body ((float) size)); G->drawText (s, juce::Rectangle<float> (60, 12).withCentre (pt (x, y)), juce::Justification::centred); }
struct Cut { Cut (d x, d y, d w, d h) { G->saveState(); G->reduceClipRegion (juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getSmallestIntegerContainer()); } ~Cut() { G->restoreState(); } };
}
