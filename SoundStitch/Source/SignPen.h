// V15: the pen the small signs over a word are drawn with. A sign stands in a box 40 wide and 24 high, its middle at 0; s: how large, t: seconds under the mouse (under 0: it stands still)
#pragma once
#include <cmath>
#include <vector>
#include <juce_gui_extra/juce_gui_extra.h>
namespace ss::ui::sign
{
using d = double; using P = juce::Point<float>; using R = juce::Rectangle<float>;
constexpr d PI = 3.14159265358979, TAU = 2 * PI;
inline d cl (d x, d lo = 0, d hi = 1) { return x < lo ? lo : x > hi ? hi : x; }
inline d sm (d x) { x = cl (x); return x * x * (3 - 2 * x); }
inline d mx (d a, d b) { return a > b ? a : b; }
inline d mn (d a, d b) { return a < b ? a : b; }
inline d mix (d a, d b, d u) { return a + (b - a) * u; }
inline d fr (d x) { return x - std::floor (x); }
inline d gau (d x, d w) { return std::exp (-(x * x) / (w * w)); }
inline P pt (d x, d y) { return { (float) x, (float) y }; }
struct Pen
{
    juce::Graphics& g; P c; d s; juce::Colour ink, warm; d t = -1;
    P at (d x, d y) const { return pt (c.x + x * s, c.y + y * s); }
    d act (d late = 0, d len = .55) const { return t < 0 ? 1 : sm (cl ((t - late) / len)); }                      // 0 when the mouse comes, then to the resting place
    d bell (d late, d w) const { return t < 0 ? 0 : std::exp (-std::pow ((t - late) / w, 2.0)); }
    juce::Colour col (d al) const { return ink.withMultipliedAlpha ((float) cl (al)); }
    void stroke (const juce::Path& p, d w, d al) const { g.setColour (col (al)); g.strokePath (p, juce::PathStrokeType ((float) (w * s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    void line (std::initializer_list<P> q, d w = 3, d al = 1) const { juce::Path p; bool on = false; for (auto z : q) { on ? p.lineTo (at (z.x, z.y)) : p.startNewSubPath (at (z.x, z.y)); on = true; } stroke (p, w, al); }
    template <class F> void fn (d x0, d x1, F f, d w = 3, d al = 1) const { juce::Path p; const int n = 80; for (int i = 0; i <= n; ++i) { const d x = mix (x0, x1, (d) i / n); i ? p.lineTo (at (x, f (x))) : p.startNewSubPath (at (x, f (x))); } stroke (p, w, al); }
    // a light on a line, where: 0 at its start, 1 at its end
    template <class F> void lit (d x0, d x1, F f, d w, d al, d where, d wide = .16) const { for (int i = 0; i < 44; ++i) { const d u = (i + .5) / 44, k = gau (u - where, wide); if (k < .03) continue; const d a = mix (x0, x1, i / 44.0), b = mix (x0, x1, (i + 1.1) / 44); line ({ pt (a, f (a)), pt (b, f (b)) }, w, al * k); } }
    void bar (d x, d y, d w, d hh, d al = 1, d r = -1) const { if (w <= 0 || hh <= 0) return; g.setColour (col (al)); const auto z = at (x, y); g.fillRoundedRectangle (z.x, z.y, (float) (w * s), (float) (hh * s), (float) ((r < 0 ? mn (w, hh) / 2 : r) * s)); }
    void dot (d x, d y, d r, d al = 1) const { g.setColour (col (al)); g.fillEllipse (R ((float) (2 * r * s), (float) (2 * r * s)).withCentre (at (x, y))); }
    void ring (d x, d y, d r, d w = 2, d al = 1, d a0 = 0, d a1 = TAU, d ry = -1) const { juce::Path p; for (int i = 0; i <= 60; ++i) { const d a = mix (a0, a1, i / 60.0); const P z = at (x + r * std::cos (a), y + (ry < 0 ? r : ry) * std::sin (a)); i ? p.lineTo (z) : p.startNewSubPath (z); } stroke (p, w, al); }
    void tip (d x, d y, d ang, d size, d w = 3, d al = 1) const { const d a0 = ang + 2.45, a1 = ang - 2.45; line ({ pt (x + size * std::cos (a0), y + size * std::sin (a0)), pt (x, y), pt (x + size * std::cos (a1), y + size * std::sin (a1)) }, w, al); }
    // the waveform he likes (872): a thin outline, a little light under it, the line through its middle. f: up is positive
    template <class F> void look (d x0, d x1, d y0, F f, d al = 1, d w = 1.8, d light = 1) const
    {
        juce::Path o, q; const float base = at (0, y0).y; float lo = base, hi = base; q.startNewSubPath (at (x0, y0)); for (int i = 0; i <= 90; ++i) { const d x = mix (x0, x1, i / 90.0); const P z = at (x, y0 - f (x)); i ? o.lineTo (z) : o.startNewSubPath (z); q.lineTo (z); lo = juce::jmin (lo, z.y); hi = juce::jmax (hi, z.y); } q.lineTo (at (x1, y0)); q.closeSubPath();
        const float half = juce::jmax (1.0f, juce::jmax (base - lo, hi - base)); const auto k = col (al * .62 * light); juce::ColourGradient z (k, 0, base - half, k, 0, base + half, false); z.addColour (.5, col (al * .20 * light)); g.setGradientFill (z); g.fillPath (q); line ({ pt (x0, y0), pt (x1, y0) }, w * .8, al * .85); stroke (o, w, al);
    }
};
}
