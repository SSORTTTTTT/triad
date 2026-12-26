// The pen the V15 signs are drawn with: a sign stands in a box 40 wide and 24 high, its middle at 0
#pragma once
#include "v15.h"
namespace v15
{
struct Pen   // t: seconds under the mouse (< 0: none), h: 0..1 how far it is lit
{
    juce::Graphics& g; P c; d s; juce::Colour ink, warm; d t, h;
    P at (d x, d y) const { return pt (c.x + x * s, c.y + y * s); }
    d act (d late = 0, d len = .55) const { return t < 0 ? 1 : sm (cl ((t - late) / len)); }                      // 0 when the mouse comes, then to the resting place
    d back (d late = 0, d f = 2.2, d out = .28) const { return t < late ? 0 : exp (-(t - late) / out) * sin (TAU * f * (t - late)); }   // a spring
    d run (d per) const { return t < 0 ? 0 : t / per; }                                                            // keeps going
    d bell (d late, d w) const { return t < 0 ? 0 : exp (-pow ((t - late) / w, 2)); }
    juce::Colour col (d al) const { return ink.withMultipliedAlpha ((float) cl (al)); }
    void stroke (const juce::Path& p, d w, d al, bool w2 = false) const { g.setColour (w2 ? warm.withMultipliedAlpha ((float) cl (al)) : col (al)); g.strokePath (p, juce::PathStrokeType ((float) (w * s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    void line (std::initializer_list<P> q, d w = 3, d al = 1, bool w2 = false) const { juce::Path p; bool on = false; for (auto z : q) { on ? p.lineTo (at (z.x, z.y)) : p.startNewSubPath (at (z.x, z.y)); on = true; } stroke (p, w, al, w2); }
    template <class F> void fn (d x0, d x1, F f, d w = 3, d al = 1, bool w2 = false) const { juce::Path p; const int n = 90; for (int i = 0; i <= n; ++i) { const d x = mix (x0, x1, (d) i / n); i ? p.lineTo (at (x, f (x))) : p.startNewSubPath (at (x, f (x))); } stroke (p, w, al, w2); }
    template <class F> void lit (d x0, d x1, F f, d w, d al, d where, d wide = .16) const { for (int i = 0; i < 44; ++i) { const d u = (i + .5) / 44, k = gau (u - where, wide); if (k < .03) continue; const d a = mix (x0, x1, i / 44.0), b = mix (x0, x1, (i + 1.1) / 44); line ({ P ((float) a, (float) f (a)), P ((float) b, (float) f (b)) }, w, al * k); } }
    template <class F> void body (d x0, d x1, d base, F f, d al) const { juce::Path p; p.startNewSubPath (at (x0, base)); for (int i = 0; i <= 90; ++i) { const d x = mix (x0, x1, i / 90.0); p.lineTo (at (x, f (x))); } p.lineTo (at (x1, base)); p.closeSubPath(); g.setColour (col (al)); g.fillPath (p); }
    void bar (d x, d y, d w, d hh, d al = 1, d r = -1) const { if (w <= 0 || hh <= 0) return; g.setColour (col (al)); const auto z = at (x, y); g.fillRoundedRectangle (z.x, z.y, (float) (w * s), (float) (hh * s), (float) ((r < 0 ? mn (w, hh) / 2 : r) * s)); }
    void dot (d x, d y, d r, d al = 1, bool w2 = false) const { g.setColour (w2 ? warm.withMultipliedAlpha ((float) cl (al)) : col (al)); g.fillEllipse (R ((float) (2 * r * s), (float) (2 * r * s)).withCentre (at (x, y))); }
    void ring (d x, d y, d r, d w = 2, d al = 1, d a0 = 0, d a1 = TAU, d ry = -1) const { juce::Path p; for (int i = 0; i <= 60; ++i) { const d a = mix (a0, a1, i / 60.0); const P z = at (x + r * cos (a), y + (ry < 0 ? r : ry) * sin (a)); i ? p.lineTo (z) : p.startNewSubPath (z); } stroke (p, w, al); }
    void tip (d x, d y, d ang, d size, d w = 3, d al = 1) const { const d a0 = ang + 2.45, a1 = ang - 2.45; line ({ P ((float) (x + size * cos (a0)), (float) (y + size * sin (a0))), P ((float) x, (float) y), P ((float) (x + size * cos (a1)), (float) (y + size * sin (a1))) }, w, al); }
    void word (const juce::String& q, d x, d y, d size, d al = 1) const { v12::word (g, q, R ((float) (60 * s), (float) (size * 1.6 * s)).withCentre (at (x, y)), v12::bf ((float) (size * s), true), col (al), v12::M); }
};

void signAgain (const Pen&, int group, int set, int i);   // the signs of the third round (v15h.cpp)
void sliderAgain (juce::Graphics&, d x, d y, d w, d v, const juce::String&, const juce::String&);
void folderAgain (juce::Graphics&, P c, d s, int k, d t, juce::Colour), stitchAgain (juce::Graphics&, P c, d s, int k, d t, juce::Colour a, juce::Colour b), logoMark (juce::Graphics&, v12::R, d thick);
int more (const juce::File&, const juce::StringArray&);
}
