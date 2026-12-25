// V13, next round (25 Dec, 23:55): 271's light, running through other signs. 311 to 330: left and right; 331 to 350: undo and redo
#include "v12.h"
namespace v12
{
namespace
{
d easeO (d x) { x = cl (x); return 1 - pow (1 - x, 3); } d bump (d x, d w) { return exp (-(x * x) / (w * w)); } d kick (d t, d len) { return t < 0 || t > 5 ? 0 : exp (-t / len); } d knock (d t, d len) { return t < 0 || t > len ? 0 : sin (PI * t / len); }
const juce::Colour ground (0xff050506); juce::Colour ink (d b, d pur) { return ground.interpolatedWith (juce::Colours::white.interpolatedWith (lit (cC), (float) cl (pur)), (float) cl (b)); }
// everything is drawn as if it pointed to the right (arrows) or to the left (undo); dir turns it round. s = how far along the sign: 0 the tail, 1 the tip
struct Pen
{
    juce::Graphics& g; P at; d dir, hov, th, tc; bool even = false;
    d b (d s) const { const d run = fr (th / 1.15) * 1.7 - .35, c = tc < .45 ? tc / .45 * 1.7 - .35 : 9; return mix (.60 * (even ? .85 : .55 + .45 * s), .40 + .62 * bump (s - run, .24), hov) + .8 * bump (s - c, .22); }
    d pur() const { return kick (tc, .35); } P p (d x, d y) const { return pt (at.x + dir * (x + 3 * knock (tc, .28)), at.y + y); }
    struct Q { d x, y, s; };
    void line (const std::vector<Q>& v, d w, d w2 = -1) const { struct Bit { P a, b; d v, w; }; std::vector<Bit> bits; for (size_t i = 1; i < v.size(); ++i) { const int m = juce::jmax (1, (int) (hypot (v[i].x - v[i - 1].x, v[i].y - v[i - 1].y) / .8)); for (int k = 0; k < m; ++k) { const d u0 = k / (d) m, u1 = (k + 1) / (d) m, s = mix (v[i - 1].s, v[i].s, (u0 + u1) / 2); bits.push_back ({ p (mix (v[i - 1].x, v[i].x, u0), mix (v[i - 1].y, v[i].y, u0)), p (mix (v[i - 1].x, v[i].x, u1), mix (v[i - 1].y, v[i].y, u1)), b (s), w2 < 0 ? w : mix (w, w2, s) }); } } std::stable_sort (bits.begin(), bits.end(), [] (const Bit& x, const Bit& y) { return x.v < y.v; }); for (auto& q : bits) { juce::Path z; z.startNewSubPath (q.a); z.lineTo (q.b); g.setColour (ink (q.v, pur())); g.strokePath (z, juce::PathStrokeType ((float) q.w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
    void chev (d x, d h, d s0, d s1, d w = 1.8, d lean = .62) const { line ({ { x - h * lean, -h, s0 }, { x, 0, s1 } }, w); line ({ { x - h * lean, h, s0 }, { x, 0, s1 } }, w); }
    void dot (d x, d y, d r, d s) const { g.setColour (ink (b (s), pur())); g.fillEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (p (x, y))); }
    void bar (d x, d y, d halfW, d halfH, d s, d turn = 0) const { juce::Path q; q.addRoundedRectangle ((float) -halfW, (float) -halfH, (float) (2 * halfW), (float) (2 * halfH), (float) mn (halfW, halfH)); q.applyTransform (juce::AffineTransform::rotation ((float) (turn * dir)).translated (p (x, y))); g.setColour (ink (b (s), pur())); g.fillPath (q); }
    void fill (const juce::Path& shape, d x0, d x1, d s0 = 0, d s1 = 1) const { juce::Path q (shape); q.applyTransform (juce::AffineTransform::scale ((float) dir, 1).translated (p (0, 0))); juce::ColourGradient c (ink (b (s0), pur()), p (x0, 0), ink (b (s1), pur()), p (x1, 0), false); for (int i = 1; i < 14; ++i) c.addColour (i / 14.0, ink (b (mix (s0, s1, i / 14.0)), pur())); g.setGradientFill (c); g.fillPath (q); }
    std::vector<Q> arc (d cx, d cy, d rx, d ry, d a0, d a1, d s0, d s1, int n = 40) const { std::vector<Q> v; for (int i = 0; i <= n; ++i) { const d u = i / (d) n, a = mix (a0, a1, u) * PI / 180; v.push_back ({ cx + rx * cos (a), cy + ry * sin (a), mix (s0, s1, u) }); } return v; }
    // an open arrow head with its tip at x, y, looking along ang (degrees)
    void head (d x, d y, d ang, d size, d w = 1.8, d s0 = .84) const { for (int k = -1; k <= 1; k += 2) { const d a = (ang + 180 + k * 42) * PI / 180; line ({ { x + size * cos (a), y + size * sin (a), s0 }, { x, y, 1 } }, w); } }
    void tri (d x, d y, d ang, d size, d s0 = .8) const { juce::Path q; for (int k = 0; k < 3; ++k) { const d a = (ang + k * 120) * PI / 180; k ? q.lineTo (pt (x + size * cos (a), y + size * sin (a))) : q.startNewSubPath (pt (x + size * cos (a), y + size * sin (a))); } q.closeSubPath(); q = q.createPathWithRoundedCorners (1.6f); fill (q, x - size, x + size, s0, 1); }
};
struct Icon { const char* name; void (*f) (const Pen&); };
juce::Path wedge (d x0, d x1, d h, d r) { juce::Path q; q.startNewSubPath (pt (x0, -h)); q.lineTo (pt (x1, 0)); q.lineTo (pt (x0, h)); q.closeSubPath(); return q.createPathWithRoundedCorners ((float) r); }
const Icon arrows[] {
    { "One, wide", [] (const Pen& k) { k.chev (6, 11, 0, 1, 2.0, .60); } },
    { "Two", [] (const Pen& k) { k.chev (1, 10, 0, .5); k.chev (11, 10, .5, 1); } },
    { "Growing", [] (const Pen& k) { k.chev (-6, 5, 0, .3, 1.6); k.chev (2, 8, .33, .65, 1.8); k.chev (12, 11.5, .66, 1, 2.0); } },
    { "Running out", [] (const Pen& k) { k.chev (-3, 11, 0, .3, 2.2); k.chev (6, 7.5, .33, .65, 1.7); k.chev (13, 4.5, .66, 1, 1.3); } },
    { "Long line", [] (const Pen& k) { k.line ({ { -16, 0, 0 }, { 15, 0, 1 } }, 1.7); k.line ({ { 9, -6, .8 }, { 15, 0, 1 }, { 9, 6, .8 } }, 1.7); } },
    { "Soft triangle", [] (const Pen& k) { k.fill (wedge (-9, 12, 11, 4), -9, 12); } },
    { "Outline", [] (const Pen& k) { juce::Path q = wedge (-9, 12, 11, 4), o; juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (o, q); k.fill (o, -9, 12); } },
    { "Stacked lines", [] (const Pen& k) { for (int i = -3; i <= 3; ++i) { const d L0 = 22 * (1 - abs (i) / 3.7); k.line ({ { -10, i * 3.6, 0 }, { -10 + L0, i * 3.6, mx (.15, L0 / 22) } }, 1.6); } } },
    { "Bars", [] (const Pen& k) { for (int i = 0; i < 6; ++i) k.bar (-11 + i * 4.7, 0, 1.25, 12 - 2.05 * i, i / 5.0); } },
    { "Dots", [] (const Pen& k) { for (int i = -3; i <= 3; ++i) k.dot (8 - abs (i) * 3.6, i * 3.6, 1.45, 1 - abs (i) / 3.0); } },
    { "Field of dots", [] (const Pen& k) { for (int c = 0; c < 6; ++c) for (int r = -5 + c; r <= 5 - c; r += 2) k.dot (-10 + c * 4.1, r * 2.15, 1.35, c / 5.0); } },
    { "Up to the wall", [] (const Pen& k) { k.chev (6, 9.5, 0, .75, 1.9); k.bar (12, 0, 1.0, 9.5, 1); } },
    { "Double triangle", [] (const Pen& k) { k.fill (wedge (-13, 0, 9.5, 2.6), -13, 0, 0, .5); k.fill (wedge (0, 13, 9.5, 2.6), 0, 13, .5, 1); } },
    { "Sound waves", [] (const Pen& k) { for (int i = 0; i < 3; ++i) { const d r = 6 + i * 6.2; k.line (k.arc (-11, 0, r * 1.25, r, -46, 0, i / 3.0, (i + 1) / 3.0, 20), 1.8); k.line (k.arc (-11, 0, r * 1.25, r, 46, 0, i / 3.0, (i + 1) / 3.0, 20), 1.8); } } },
    { "Wave into a tip", [] (const Pen& k) { std::vector<Pen::Q> v; for (int i = 0; i <= 60; ++i) { const d u = i / 60.0; v.push_back ({ -17 + 30 * u, 5.5 * pow (1 - u, .8) * sin (u * 15), u * .86 }); } k.line (v, 1.7); k.line ({ { 7, -6.5, .84 }, { 13.5, 0, 1 }, { 7, 6.5, .84 } }, 1.7); } },
    { "Pen stroke", [] (const Pen& k) { k.line ({ { -2, -11, 0 }, { 8, 0, 1 } }, .9, 3.6); k.line ({ { -2, 11, 0 }, { 8, 0, 1 } }, .9, 3.6); } },
    { "Open at the tip", [] (const Pen& k) { for (int i = 0; i < 2; ++i) for (int e = -1; e <= 1; e += 2) k.line ({ { -5.0 + i * 9, e * 11.0, i / 2.0 }, { 2.4 + i * 9, e * 2.6, i / 2.0 + .5 } }, 2.0); } },
    { "Stairs", [] (const Pen& k) { for (int e = -1; e <= 1; e += 2) k.line ({ { -7, e * 11.0, 0 }, { -2, e * 11.0, .2 }, { -2, e * 7.0, .35 }, { 3, e * 7.0, .55 }, { 3, e * 3.0, .7 }, { 8, e * 3.0, .88 }, { 8, 0, 1 } }, 1.8); } },
    { "Fine lines", [] (const Pen& k) { for (int i = 0; i < 6; ++i) k.chev (-7 + i * 3.7, 11, i / 6.0, (i + 1) / 6.0, 1.05); } },
    { "Line and dot", [] (const Pen& k) { k.dot (-10, 0, 2.1, 0); k.dot (-3, 0, 1.6, .3); k.chev (10, 10, .45, 1, 1.9); } } };
const Icon backs[] {   // pointing left: undo
    { "Soft bow", [] (const Pen& k) { k.line ({ k.arc (-2, 11, 15, 15, 0, -96, 0, .86) }, 1.8); k.head (-5.5, -4, 180, 7.5); } },
    { "Half circle", [] (const Pen& k) { auto v = k.arc (0, 5, 12, 12, 0, -180, 0, .86); k.line (v, 1.8); k.head (-12, 6.5, 90, 7.5); } },
    { "Three quarters", [] (const Pen& k) { k.line (k.arc (0, 0, 11, 11, 130, -140, 0, .86), 1.8); k.head (-9.4, -7.4, 128, 7.5); } },
    { "Round a dot", [] (const Pen& k) { k.line (k.arc (0, 0, 11.5, 11.5, 150, -150, 0, .86), 1.7); k.head (-10.6, -5.8, 118, 7); k.dot (0, 0, 2.2, .1); } },
    { "Turns back", [] (const Pen& k) { std::vector<Pen::Q> v { { -8, 8, 0 }, { 5, 8, .25 } }; for (auto& q : k.arc (5, 1.2, 6.8, 6.8, 90, -90, .25, .62)) v.push_back (q); v.push_back ({ -12, -5.6, .95 }); k.line (v, 1.8); k.head (-13, -5.6, 180, 7.5); } },
    { "Round corner", [] (const Pen& k) { std::vector<Pen::Q> v { { 11, 11, 0 }, { 11, 0, .3 } }; for (auto& q : k.arc (6, 0, 5, 5, 0, -90, .3, .5, 14)) v.push_back (q); v.push_back ({ -12, -5, .95 }); k.line (v, 1.8); k.head (-13, -5, 180, 7.5); } },
    { "Dotted bow", [] (const Pen& k) { for (int i = 0; i < 7; ++i) { const d a = (-4 - 26 * i) * PI / 180; k.dot (1 + 12.5 * cos (a), 6 + 12.5 * sin (a), 1.25 + .07 * i, i / 8.0); } k.head (-11.8, 7, 92, 7.5); } },
    { "Ticks of a knob", [] (const Pen& k) { for (int i = 0; i < 10; ++i) { const d deg = 40 - 24.5 * i, a = deg * PI / 180; k.bar (11 * cos (a), 1 + 11 * sin (a), .85, 2.7, i / 11.0, a + PI / 2); } k.tri (-10.2, 5.2, 105, 5.0); } },
    { "Three bows", [] (const Pen& k) { for (int i = 0; i < 3; ++i) { const d r = 5.5 + 4.6 * i; k.line (k.arc (2, 8, r, r, 0, i == 2 ? -170 : -150, 0, i == 2 ? .86 : .7), i == 2 ? 1.8 : 1.2); } k.head (-12.4, 7.4, 98, 7); } },
    { "Swelling bow", [] (const Pen& k) { k.line (k.arc (-1, 9, 13, 13, 0, -112, 0, .9), .8, 3.4); k.tri (-10.5, -2.2, 172, 6.8); } },
    { "Filled tip", [] (const Pen& k) { k.line (k.arc (-1, 10, 13.5, 13.5, 0, -100, 0, .8), 1.8); k.tri (-8, -3.0, 180, 6.6); } },
    { "Over a dot", [] (const Pen& k) { k.line (k.arc (0, 6, 13, 12, -10, -168, 0, .86), 1.8); k.head (-13, 5, 98, 7.2); k.dot (0, 7.5, 2.2, .3); } },
    { "A wave turns back", [] (const Pen& k) { std::vector<Pen::Q> v; for (int i = 0; i <= 60; ++i) { const d u = i / 60.0; v.push_back ({ 16 - 28 * u, 7.5 * sin (u * 6.6 + .4) * (1 - .35 * u) * (1 - pow (u, 6)), u * .86 }); } k.line (v, 1.8); k.head (-13.5, 0, 180, 7.5); } },
    { "Loop", [] (const Pen& k) { std::vector<Pen::Q> v; for (int i = 0; i <= 80; ++i) { const d u = i / 80.0, a = u * TAU; v.push_back ({ 15 - 28 * u - 9.5 * sin (a), 6 - 8.0 * (1 - cos (a)), u * .88 }); } k.line (v, 1.7); k.head (-14, 6, 180, 7); } },
    { "Back to the wall", [] (const Pen& k) { k.bar (-13.5, 0, 1.0, 9, 1); k.line ({ { 14, 0, 0 }, { -9, 0, .8 } }, 1.8); k.head (-9.5, 0, 180, 7.8, 1.8, .6); } },
    { "One line, curled", [] (const Pen& k) { std::vector<Pen::Q> v { { 4, 11, 0 } }; for (auto& q : k.arc (3, 3.5, 8, 7.5, 80, -90, .05, .6)) v.push_back (q); v.push_back ({ -5, -4, .75 }); k.line (v, 1.8); k.fill (wedge (-4, -14, 7, 1.6), -4, -14, .75, 1); } },
    { "Clock turned back", [] (const Pen& k) { k.line (k.arc (0, 0, 12, 12, 170, -150, 0, .86), 1.7); k.head (-10.8, -6.2, 116, 6.6, 1.7); k.line ({ { 0, -6.5, .3 }, { 0, 0, .5 }, { 4.8, 2.8, .7 } }, 1.7); } },
    { "Steps back", [] (const Pen& k) { k.line ({ { 13, 9, 0 }, { 13, 3, .15 }, { 5, 3, .33 }, { 5, -3, .47 }, { -11, -3, .9 } }, 1.8); k.head (-13, -3, 180, 7.5); } },
    { "In pieces", [] (const Pen& k) { k.line (k.arc (-1, 8, 13.5, 13.5, 4, -30, 0, .22), 1.9); k.line (k.arc (-1, 8, 13.5, 13.5, -44, -80, .32, .54), 1.9); k.line (k.arc (-1, 8, 13.5, 13.5, -94, -134, .64, .88), 1.9); k.head (-11.4, -1.0, 146, 7.4); } },
    { "Big tip, short tail", [] (const Pen& k) { k.line ({ { -3, -11, .55 }, { -12, -2, 1 }, { -3, 7, .55 } }, 2.0); auto v = std::vector<Pen::Q> { { -11, -2, .98 }, { 5, -2, .5 } }; for (auto& q : k.arc (5, 4.5, 6.5, 6.5, -90, 20, .5, 0, 20)) v.push_back (q); k.line (v, 2.0); } } };
}
int icons14 (const juce::File& out, const juce::String& what)   // icons|arrows or undo|film or still time
{
    const auto args = juce::StringArray::fromTokens (what, "|", ""); const bool undo = args[1] == "undo", film = args[2] == "film"; const int fps = 25, cols = undo ? 4 : 2, rows = undo ? 5 : 10, cw = undo ? 325 : 650, chh = undo ? 140 : 112, W0 = cols * cw + 20, H0 = rows * chh + 16; const d len = 4.8;
    struct Part { bool right; d in, click, out_; }; const Part first { ! undo, .7, 1.5, 2.2 }, second { undo, 2.6, 3.4, 4.1 }; Frames f { out.getChildFile ("icons-" + args[1]) }; f.dir.deleteRecursively();
    for (int n = 0; n < (film ? (int) (len * fps) : 1); ++n)
    {
        const d t = film ? n / (d) fps : args[2].getDoubleValue(); auto im = canvas (W0, H0, 1); juce::Graphics g (im); g.fillAll (ground);
        for (int i = 0; i < 20; ++i)
        {
            const d x0 = 18 + (i % cols) * cw, y0 = 10 + (i / cols) * chh, y = y0 + (undo ? 82 : 68), xl = undo ? x0 + 96 : x0 + 190, xr = undo ? x0 + 190 : x0 + 450; word (g, juce::String ((undo ? 331 : 311) + i), R ((float) x0, (float) y0 + 2, 44, 22), bf (14, true), W (.95)); word (g, (undo ? backs : arrows)[i].name, R ((float) x0 + 40, (float) y0 + 2, 260, 22), bf (14), W (.5));
            for (auto& q : { first, second }) { const d hov = sm ((t - q.in) / .16) * (1 - sm ((t - q.out_) / .22)), tc = t >= q.click ? t - q.click : 99; juce::Graphics::ScopedSaveState ks (g); g.addTransform (juce::AffineTransform::scale (1.55f).translated ((float) (q.right ? xr : xl), (float) y)); const Pen k { g, pt (0, 0), undo ? (q.right ? -1.0 : 1.0) : (q.right ? 1.0 : -1.0), hov, mx (0, t - q.in), tc, undo }; (undo ? backs : arrows)[i].f (k); }
            if (! undo) { const d c = (xl + xr) / 2; const bool later = t >= second.click; const d u = later ? t - second.click : t - first.click, dir = later ? -1 : 1, e = easeO (u / .42); const char* was = later ? "Soft Punch" : "Init"; const char* is = later ? "Init" : "Soft Punch"; const auto fnt = bf (18, true); if (u < 0) word (g, was, R ((float) c - 100, (float) y - 20, 200, 28), fnt, W (.96), M); else { word (g, was, R ((float) (c - 100 - dir * 34 * e), (float) y - 20, 200, 28), fnt, W (.96 * (1 - sm (u / .15))), M); word (g, is, R ((float) (c - 100 + dir * 34 * (1 - e)), (float) y - 20, 200, 28), fnt, W (.96 * sm ((u - .13) / .2)), M); }
                const d pos = later ? 1 - easeO ((t - second.click) / .4) : easeO ((t - first.click) / .4); for (int k = 0; k < 5; ++k) { g.setColour (W (.22)); g.fillEllipse (R (3.8f, 3.8f).withCentre (pt (c + (k - 2) * 11, y + 21))); } g.setColour (lit (cC)); g.fillRoundedRectangle (R ((float) (7 + 6 * sin (PI * fr (mn (.999, pos)))), 4.2f).withCentre (pt (c + (pos - 2) * 11, y + 21)), 2.1f); }
            const d fx = first.right ? xr : xl, sx = second.right ? xr : xl; d cx = (xl + xr) / 2, cy = 46; auto go = [&] (d a0, d b0, d x, d yy) { const d u = sm ((t - a0) / (b0 - a0)); cx = mix (cx, x, u); cy = mix (cy, yy, u); }; go (.25, .7, fx, 17); go (2.2, 2.6, sx, 17); go (4.1, 4.6, (xl + xr) / 2, 46); cursor (g, cx + 3, y + cy, .95);
        }
        if (film) f.add (im); else savePng (im, out.getChildFile ("icons-" + args[1] + ".png"));
    }
    return 0;
}
}
