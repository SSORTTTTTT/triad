// V13, next round (25 Dec, 19:24): the top bar's arrows, undo and redo. No light behind them: only the line itself lights up. 271 to 290
#include "v12.h"
namespace v12
{
namespace
{
struct Pt { P p; d s; };                       // a place on the sign and how far along it is: 0 the tail, 1 the tip
using Line = std::vector<Pt>; using Sign = std::vector<Line>;
struct Now { int kind; d hov, th, tc, t; d dir() const { return kind % 2 ? 1 : -1; } bool bow() const { return kind > 1; } };   // kind: 0 left, 1 right, 2 undo, 3 redo
d kick (d t, d len = .16) { return t < 0 || t > 5 ? 0 : exp (-t / len); }  d knock (d t, d len = .28) { return t < 0 || t > len ? 0 : sin (PI * t / len); }
d easeO (d x) { x = cl (x); return 1 - pow (1 - x, 3); }  d bumpy (d x, d w) { return exp (-(x * x) / (w * w)); }
juce::Colour ink_ (d b, d pur = 0) { return juce::Colour (0xff050506).interpolatedWith (juce::Colours::white.interpolatedWith (lit (cC), (float) cl (pur)), (float) cl (b)); }
Line seg (P a0, P b0, d s0, d s1, int n = 14) { Line l; for (int i = 0; i <= n; ++i) { const d u = i / (d) n; l.push_back ({ pt (mix (a0.x, b0.x, u), mix (a0.y, b0.y, u)), mix (s0, s1, u) }); } return l; }
// a chevron with its tip at x: two arms, each from its end to the tip
void chev (Sign& s, d x, d h, d dir, d s0 = 0, d s1 = 1) { for (int k = -1; k <= 1; k += 2) s.push_back (seg (pt (x - dir * h * .62, k * h), pt (x, 0), s0, s1)); }
P bowAt (d u) { auto b = [] (d a0, d b0, d c0, d e0, d v) { const d w = 1 - v; return w * w * w * a0 + 3 * w * w * v * b0 + 3 * w * v * v * c0 + v * v * v * e0; }; return pt (b (14, 15.5, 3, -14, u), b (12.5, -1.5, -5.5, -5.5, u)); }   // undo: from the tail up and round to the left
Sign bow (d dir, d headAt = 1, d headSize = 7) { Sign s; Line l; for (int i = 0; i <= 44; ++i) { const d u = i / 44.0; auto q = bowAt (u); q.x *= (float) -dir; l.push_back ({ q, u * .86 }); } s.push_back (l); auto tip = bowAt (headAt); tip.x *= (float) -dir; for (int k = -1; k <= 1; k += 2) s.push_back (seg (pt (tip.x - dir * headSize * .8, tip.y + k * headSize), tip, .86, 1, 8)); return s; }
Sign plain (const Now& n, int count = 3, d gap = 8, d h = 9) { Sign s; if (n.bow()) return bow (n.dir()); for (int i = 0; i < count; ++i) chev (s, n.dir() * (gap * (i - (count - 1) / 2.0) + h * .31), h, n.dir(), i / (d) count, (i + 1.0) / count); return s; }
template <class B, class O> void draw (juce::Graphics& g, P at, const Sign& s, B bright, O move, d w = 1.7, d pur = 0)
{   // dark parts first, so the bright ones lie on top
    struct Bit { P a, b; d v; }; std::vector<Bit> bits; for (auto& l : s) for (size_t i = 1; i < l.size(); ++i) bits.push_back ({ move (l[i - 1]), move (l[i]), bright ((l[i - 1].s + l[i].s) / 2) }); std::stable_sort (bits.begin(), bits.end(), [] (const Bit& x, const Bit& y) { return x.v < y.v; });
    for (auto& b : bits) if (b.v > .015) { juce::Path q; q.startNewSubPath (b.a + at); q.lineTo (b.b + at); g.setColour (ink_ (b.v, pur)); g.strokePath (q, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
const auto stay = [] (const Pt& q) { return q.p; };
auto shift (d x, d y = 0) { return [x, y] (const Pt& q) { return pt (q.p.x + x, q.p.y + y); }; }
void dot (juce::Graphics& g, P at, d x, d y, d r, d b, d pur = 0) { if (b <= .015 || r <= 0) return; g.setColour (ink_ (b, pur)); g.fillEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (at + pt (x, y))); }
Pt along (const Sign& s, d u) { const Pt* best = &s[0][0]; d m = 9; for (auto& l : s) for (auto& q : l) if (abs (q.s - u) < m) { m = abs (q.s - u); best = &q; } return *best; }
d REST = .58;
d base (const Now& n) { return mix (REST, .95, n.hov); }
// ---- the twenty ----
void a271 (juce::Graphics& g, P at, const Now& n) { const d run = fr (n.th / 1.15) * 1.7 - .35, c = n.tc < .45 ? n.tc / .45 * 1.7 - .35 : 9, o = n.dir() * 3 * knock (n.tc); draw (g, at, plain (n), [&] (d s) { return mix (REST * (n.bow() ? 1 : .55 + .55 * s), .42 + .60 * bumpy (s - run, .24), n.hov) + .8 * bumpy (s - c, .22); }, shift (o), 1.7, kick (n.tc, .35)); }
void a272 (juce::Graphics& g, P at, const Now& n) { const d open = easeO (n.hov) * (1 - .9 * knock (n.tc, .34)), o = n.dir() * 4 * knock (n.tc, .34); if (n.bow()) { draw (g, at, bow (n.dir()), [&] (d) { return base (n); }, shift (o), 1.7, kick (n.tc)); for (int k = 1; k < 3; ++k) { Sign s = bow (n.dir(), 1 - .19 * k * open); s.erase (s.begin()); draw (g, at, s, [&] (d) { return (.75 - .28 * k) * open; }, shift (o)); } return; } for (int k = 2; k >= 0; --k) { Sign s; chev (s, n.dir() * (3 + 8.5 * (1 - k) * open + 0.0), 9, n.dir()); draw (g, at, s, [&] (d) { return k == 0 ? base (n) : (.80 - .26 * k) * open; }, shift (o), 1.7, k == 0 ? kick (n.tc) : 0); } }
void a273 (juce::Graphics& g, P at, const Now& n) { const Sign s = n.bow() ? bow (n.dir()) : plain (n, 2, 10, 10); const d st = 3.9, fill = n.th / .5, run = n.tc < .5 ? n.tc / .4 * 1.5 - .25 : 9; for (int i = -5; i <= 5; ++i) for (int j = -4; j <= 4; ++j) { const d x = i * st, y = j * st; d m = 99, u = 0; for (auto& l : s) for (auto& q : l) { const d e = hypot (q.p.x - x, q.p.y - y); if (e < m) { m = e; u = q.s; } } const d on = cl (1.35 - m / 2.1); if (on <= 0) { dot (g, at, x, y, .75, .10 * n.hov); continue; } const d lv = mix (REST, .45 + .55 * sm ((fill - u) / .3) * (.8 + .2 * sin (n.th * 5 + i * 2.1 + j * 1.3)), n.hov); dot (g, at, x, y, mix (.8, 1.55, on) * (1 + .35 * bumpy (u - run, .2)), on * lv + .6 * bumpy (u - run, .2) * on, kick (n.tc, .4)); } }
void a274 (juce::Graphics& g, P at, const Now& n) { auto bar = [&] (P c, d ang, d h, d b) { juce::Path q; q.addRoundedRectangle (-1.35f, (float) -h, 2.7f, (float) (2 * h), 1.3f); q.applyTransform (juce::AffineTransform::rotation ((float) ang).translated (at + c)); g.setColour (ink_ (b, kick (n.tc))); g.fillPath (q); }; const int m = 6; for (int i = 0; i < m; ++i) { const d u = i / (m - 1.0), beat = mix (1, .72 + .28 * sin (n.th * 5.2 - i * 1.1), n.hov) * (1 + .5 * bumpy (n.tc * 3.2 - u, .22)); if (n.bow()) { if (i == 0) { Sign s = bow (n.dir(), 1, 6.5); s.erase (s.begin()); draw (g, at, s, [&] (d) { return base (n); }, stay, 2.2, kick (n.tc)); } const d v = .02 + .80 * u; auto c = bowAt (v), e = bowAt (mn (1, v + .03)); c.x *= (float) -n.dir(); e.x *= (float) -n.dir(); bar (c, atan2 (e.y - c.y, e.x - c.x), mix (5.4, 2.0, u) * beat, base (n) * (.40 + .60 * u)); } else bar (pt (n.dir() * (-13 + 5.2 * i), 0), 0, mx (1.4, (11.5 - 10.4 * u) * beat), base (n) * (.40 + .60 * u)); } }
void a275 (juce::Graphics& g, P at, const Now& n) { const d A0 = mix (2.2, 3.6, n.hov) + 3 * kick (n.tc, .25), ph = n.th * 7 + 14 * easeO (n.tc / .6) * (n.tc < 5 ? 1 : 0); Sign s; if (n.bow()) s = bow (n.dir()); else { s.push_back (seg (pt (-15 * n.dir(), 0), pt (13 * n.dir(), 0), 0, .86, 44)); for (int k = -1; k <= 1; k += 2) s.push_back (seg (pt (n.dir() * 7, k * 7), pt (n.dir() * 13.5, 0), .86, 1, 8)); } draw (g, at, s, [&] (d u) { return base (n) * (.45 + .55 * u); }, [&] (const Pt& q) { if (q.s >= .86) return q.p; const d f = A0 * pow (sin (PI * cl (q.s / .86)), .8) * sin (q.s * 17 - ph); return n.bow() ? pt (q.p.x + f * .35 * n.dir(), q.p.y + f) : pt (q.p.x, q.p.y + f); }, 1.6, kick (n.tc)); }
void a276 (juce::Graphics& g, P at, const Now& n) { const d scan = fr (n.th / 1.6) * 5, o = n.dir() * 4 * knock (n.tc); for (int k = 4; k >= 0; --k) { d e = scan - k; if (e < 0) e += 5; const d on = k == 0 ? base (n) : mix (.30 - .05 * k, .12 + .55 * mx (0, 1 - e / 2.2), n.hov); draw (g, at, n.bow() ? bow (n.dir()) : plain (n, 1, 0, 10), [&] (d) { return on; }, shift (o * (1 - .15 * k) - n.dir() * k * mix (3.0, 4.2, n.hov) + n.dir() * 5, n.bow() ? k * 1.6 - 2 : -k * 1.5 + 2), k ? 1.25 : 1.8, k ? 0 : kick (n.tc)); } }
void a277 (juce::Graphics& g, P at, const Now& n) { Sign s; if (n.bow()) s = bow (n.dir()); else { s.push_back (seg (pt (-16 * n.dir(), 0), pt (15 * n.dir(), 0), 0, .86, 30)); for (int k = -1; k <= 1; k += 2) s.push_back (seg (pt (n.dir() * 9, k * 6), pt (n.dir() * 15, 0), .86, 1, 8)); } draw (g, at, s, [&] (d u) { return base (n) * (.55 + .45 * u); }, stay, 1.5); const d u = cl (mix (.10, .58, easeO (n.th / .35) * n.hov) + .26 * knock (n.tc, .30)); const auto a0 = along (s, u), b0 = along (s, mn (.85, u + .06)); juce::Graphics::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::rotation ((float) (n.bow() ? atan2 (b0.p.y - a0.p.y, b0.p.x - a0.p.x) : 0)).translated (at + a0.p)); const R cap (-3.2f, -6.2f, 6.4f, 12.4f); g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd2d3d7), cap.getTopLeft(), juce::Colour (0xff4c4d52), cap.getBottomRight(), false)); g.fillRoundedRectangle (cap, 1.6f); g.setColour (juce::Colour (0xff202124)); g.fillRect (-2.4f, -3.9f, 4.8f, .8f); g.fillRect (-2.4f, 3.1f, 4.8f, .8f); g.setColour (juce::Colours::white.interpolatedWith (lit (cC), (float) mx (n.hov, kick (n.tc)))); g.fillRect (-3.0f, -.6f, 6.0f, 1.2f); }
void a278 (juce::Graphics& g, P at, const Now& n) { const bool c = n.tc < .6; const d q = c ? easeO (n.tc / .5) * 1.25 : easeO (n.th / .55) * 1.25; Sign s; if (n.bow()) s = bow (n.dir()); else { s.push_back (seg (pt (-16 * n.dir(), 0), pt (15 * n.dir(), 0), 0, .70, 30)); for (int k = -1; k <= 1; k += 2) { auto l = seg (pt (n.dir() * 15, 0), pt (n.dir() * 7, k * 8), .72, 1, 10); s.push_back (l); } } const d dim = c ? .16 : mix (REST, .22, n.hov); draw (g, at, s, [&] (d u) { return dim + (.98 - dim) * mx (n.hov, c ? 1.0 : 0.0) * sm ((q - u) / .10); }, stay, 1.7, kick (n.tc, .45)); }
void a279 (juce::Graphics& g, P at, const Now& n)   // lines stacked like the FX rack, loading one after the other
{
    const int m = n.bow() ? 3 : 5; for (int k = 0; k < m; ++k)
    {
        const d late = .10 * k, in = mix (1, easeO ((n.th - late) / .32), n.hov), go = n.tc < 5 ? knock (n.tc - .035 * k, .30) : 0, b = base (n) * mix (.35, 1, in);
        if (n.bow()) { const d off = (k - 1) * 4.2; Sign q = bow (n.dir(), 1, 7); if (k != 1) q.resize (1); draw (g, at, q, [&] (d u) { return (k == 1 ? 1 : .5) * b * sm ((in * 1.15 - u) / .15); }, shift (n.dir() * 4 * go, off * .8), k == 1 ? 1.7 : 1.2, kick (n.tc)); continue; }
        const d y = (k - 2) * 4.6, L0 = 25 - 9.5 * abs (k - 2), x0 = -12.5 * n.dir() + n.dir() * 5 * go; g.setColour (ink_ (b, kick (n.tc))); juce::Path q; q.startNewSubPath (at + pt (x0, y)); q.lineTo (at + pt (x0 + n.dir() * L0 * mix (.25, 1, in), y)); g.strokePath (q, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}
void a280 (juce::Graphics& g, P at, const Now& n)   // rings on water: each goes out, grows and fades
{
    const d run = n.th / 1.7 + (n.tc < 5 ? .9 * easeO (n.tc / .5) : 0); if (n.bow()) { auto tip = bowAt (1); tip.x *= (float) -n.dir(); for (int k = 0; k < 3; ++k) { const d u = fr (run + k / 3.0), h = 7 + 7 * u; Sign q; for (int e = -1; e <= 1; e += 2) q.push_back (seg (pt (tip.x + n.dir() * (9 * u - h * .8), tip.y + e * h), pt (tip.x + n.dir() * 9 * u, tip.y), 0, 1, 8)); draw (g, at, q, [&] (d) { return n.hov * .8 * sin (PI * sm (u)); }, stay, 1.3); } draw (g, at, bow (n.dir()), [&] (d) { return base (n); }, stay, 1.7, kick (n.tc)); return; }
    for (int k = 0; k < 3; ++k) { const d u = mix ((k + 1) / 3.6, fr (run + k / 3.0), n.hov); Sign q; chev (q, n.dir() * (-5 + 23 * u), 7 + 6 * u, n.dir()); draw (g, at, q, [&] (d) { return mix (.42 * (1 - u), .85 * sin (PI * sm (cl (u * .92 + .08))), n.hov); }, stay, 1.7 - .6 * u); } draw (g, at, [&] { Sign q; chev (q, n.dir() * -5, 7, n.dir()); return q; }(), [&] (d) { return base (n); }, stay, 1.7, kick (n.tc));
}
void a281 (juce::Graphics& g, P at, const Now& n)   // the two fades of a stitch cross and end in a point
{
    const d sw = n.hov * 2.6 * sin (n.th * 3) + 6 * knock (n.tc), D_ = n.dir(); const juce::Colour ca = lit (cA), cb = lit (cB);
    for (int k = 0; k < 2; ++k) { const int e = k ? 1 : -1; Line l; for (int i = 0; i <= 40; ++i) { const d u = i / 40.0; P q; if (n.bow()) { q = bowAt (u * .97); const auto z = bowAt (mn (1, u * .97 + .03)), y = bowAt (mx (0, u * .97 - .03)); const d dx = z.x - y.x, dy = z.y - y.y, L0 = hypot (dx, dy) + 1e-6, off = e * (4.4 + .5 * sw) * cos (PI * 1.5 * u) * (1 - u * u); q = pt (q.x - dy / L0 * off, q.y + dx / L0 * off); q.x *= (float) -D_; } else { const d x = -16 + 31 * u; q = pt (D_ * x, e * (9.5 + .4 * sw) * cos (PI * 1.5 * u) * (1 - .15 * u)); } l.push_back ({ q, u }); }
        juce::Path q; for (size_t i = 0; i < l.size(); ++i) i ? q.lineTo (l[i].p + at) : q.startNewSubPath (l[i].p + at); g.setColour (juce::Colour (0xff050506).interpolatedWith (juce::Colours::white.interpolatedWith (k ? cb : ca, (float) n.hov), (float) base (n))); g.strokePath (q, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    if (n.bow()) { Sign s = bow (D_, 1, 5.5); s.erase (s.begin()); draw (g, at, s, [&] (d) { return base (n); }, stay, 1.7, kick (n.tc)); }
}
void a282 (juce::Graphics& g, P at, const Now& n)   // grains: a click blows them on, they gather again
{
    const Sign s = plain (n, 2, 10, 10); int id = 0; const d go = n.tc < 1.0 ? pow (sin (PI * cl (pow (n.tc / .95, .55))), 1.3) : 0; for (auto& l : s) for (size_t i = 0; i < l.size(); i += (n.bow() ? 1 : 2)) for (int k = 0; k < 2; ++k) { ++id; const d r1 = hs (id), r2 = hs (id + 77), r3 = hs (id + 191), a0 = n.t * (1 + r1) + r2 * 9, jit = .55 + .9 * n.hov; const d x = l[i].p.x + jit * sin (a0) * r3 + go * n.dir() * (6 + 20 * r1), y = l[i].p.y + jit * cos (a0 * 1.2) * r3 + go * 22 * (r2 - .5); dot (g, at, x, y, .65 + .65 * r2, base (n) * (.55 + .45 * r1) * (1 - .45 * go) + .25 * n.hov * sin (a0 * 2) * r3, kick (n.tc, .5)); }
}
void a283 (juce::Graphics& g, P at, const Now& n)   // brushed metal, the light on it turns like on the knobs
{
    const d a0 = -.9 + n.hov * n.th * 1.5 + 2.6 * easeO (n.tc / .6) * (n.tc < 5 ? 1 : 0), o = n.dir() * 3 * knock (n.tc); Sign s = plain (n, 2, 10.5, 9.5); for (int pass = 0; pass < 2; ++pass) for (auto& l : s) for (size_t i = 1; i < l.size(); ++i)
    { const P a1 = l[i - 1].p, b1 = l[i].p; const d nx = -(b1.y - a1.y), ny = b1.x - a1.x, L0 = hypot (nx, ny) + 1e-6, f = abs ((nx * cos (a0) + ny * sin (a0)) / L0), sh = pow (f, 3.2); juce::Path q; q.startNewSubPath (a1 + at + pt (o, pass ? -.5 : .5)); q.lineTo (b1 + at + pt (o, pass ? -.5 : .5)); g.setColour (pass ? ink_ (mix (.30, .42, n.hov) + .62 * sh, kick (n.tc) * .7) : ink_ (.20)); g.strokePath (q, juce::PathStrokeType (pass ? 2.4f : 3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
void a284 (juce::Graphics& g, P at, const Now& n)   // it turns round its own axis, like a page
{
    const d a0 = n.tc < .65 ? TAU * .5 * 2 * easeO (n.tc / .6) : n.hov * .55 * sin (n.th * 2.6), c = cos (a0), z = sin (a0); draw (g, at, plain (n), [&] (d s) { return base (n) * (n.bow() ? 1 : .55 + .45 * s) * (.45 + .55 * abs (c)); }, [&] (const Pt& q) { const d f = 1 / (1 + z * q.p.x * .018); return pt (q.p.x * c * f, q.p.y * f); }, 1.7, kick (n.tc, .3));
}
void a285 (juce::Graphics& g, P at, const Now& n)   // the dots under the name: joined by a line, a click draws them into one
{
    const d in = n.tc < .6 ? knock (pow (n.tc / .6, .6) * .28, .28) : 0, joined = easeO (n.th / .35) * n.hov * (1 - in); const Sign s = n.bow() ? bow (n.dir()) : plain (n, 1, 0, 11); const P tip = n.bow() ? along (s, 1).p : pt (n.dir() * 5, 0); auto to = [&] (P q) { return pt (mix (q.x, tip.x + n.dir() * 4, in), mix (q.y, tip.y, in)); };
    draw (g, at, s, [&] (d u) { return .75 * joined * sm ((joined * 1.2 - u) / .2 + .2); }, [&] (const Pt& q) { return to (q.p); }, 1.3); std::vector<P> v; if (n.bow()) { for (d u : { 0.0, .22, .43, .64 }) v.push_back (along (s, u).p); v.push_back (s[1][0].p); v.push_back (s[2][0].p); } else { for (int k = -1; k <= 1; k += 2) { v.push_back (s[k < 0 ? 0 : 1][0].p); v.push_back (s[k < 0 ? 0 : 1][7].p); } } for (auto q : v) { q = to (q); dot (g, at, q.x, q.y, mix (1.6, 1.9, n.hov), base (n), kick (n.tc)); } const auto q = to (tip); dot (g, at, q.x, q.y, 2.0 + 1.6 * in, base (n) + .1, mx (n.hov * .9, kick (n.tc)));
}
void a286 (juce::Graphics& g, P at, const Now& n)   // a folded line: it opens and closes like a bellows
{
    const d open = mix (.62, .95 + .13 * sin (n.th * 3.2), n.hov) - .55 * knock (n.tc, .36); if (n.bow()) { draw (g, at, bow (n.dir()), [&] (d) { return base (n); }, stay, 1.7, kick (n.tc)); for (int k = 1; k < 3; ++k) { Sign s = bow (n.dir(), 1 - .20 * open * k, 7 - .8 * k); s.erase (s.begin()); draw (g, at, s, [&] (d) { return base (n) * (.85 - .22 * k); }, stay, 1.6); } return; }
    Sign s; const int m = 3; for (int k = 0; k < m; ++k) chev (s, n.dir() * (2.8 + 9.5 * open * (k - 1)), 9, n.dir()); draw (g, at, s, [&] (d) { return base (n); }, stay, 1.7, kick (n.tc)); for (int k = 1; k < m; ++k) for (int e = -1; e <= 1; e += 2) { const d x0 = n.dir() * (2.8 + 9.5 * open * (k - 2)), x1 = n.dir() * (2.8 + 9.5 * open * (k - 1)) - n.dir() * 5.6; draw (g, at, { seg (pt (x0, 0), pt (x1, e * 9), 0, 1) }, [&] (d) { return .34 * base (n) * n.hov; }, stay, 1.1); }
}
void a287 (juce::Graphics& g, P at, const Now& n)   // a clear shape that fills up with colour; a click lets it run out through the tip
{
    const d fill = n.tc < .7 ? (n.tc < .3 ? 1 - easeO (n.tc / .3) : easeO ((n.tc - .3) / .4)) : easeO (n.th / .7) * n.hov; juce::Path q; if (n.bow()) { juce::Path l; Sign s = bow (n.dir(), 1, 8); for (size_t i = 0; i < s[0].size(); ++i) i ? l.lineTo (s[0][i].p) : l.startNewSubPath (s[0][i].p); juce::PathStrokeType (4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (q, l); juce::Path h; const auto tip = s[1].back().p; h.startNewSubPath (tip + pt (n.dir() * 5, 0)); const bool turned = n.dir() > 0; h.lineTo (s[turned ? 2 : 1][0].p + pt (0, turned ? 1 : -1)); h.lineTo (s[turned ? 1 : 2][0].p + pt (0, turned ? -1 : 1)); h.closeSubPath(); q.addPath (h); } else { q.startNewSubPath (pt (-10 * n.dir(), -10)); q.lineTo (pt (12 * n.dir(), 0)); q.lineTo (pt (-10 * n.dir(), 10)); q.closeSubPath(); q = q.createPathWithRoundedCorners (3.5f); }
    const auto b = q.getBounds(); q.applyTransform (juce::AffineTransform::translation (at)); g.setColour (ink_ (base (n))); g.strokePath (q, juce::PathStrokeType (2.4f)); g.setColour (ink_ (.10 + .05 * n.hov)); g.fillPath (q); { juce::Graphics::ScopedSaveState k (g); g.reduceClipRegion (q); juce::Path w; const float top = at.y + b.getBottom() - (float) (fill * (b.getHeight() + 3)); w.startNewSubPath (at.x - 30, at.y + 30); for (int i = 0; i <= 40; ++i) w.lineTo (at.x - 30 + i * 1.5f, top + (float) (1.1 * sin (i * .42 + n.t * 5))); w.lineTo (at.x + 30, at.y + 30); w.closeSubPath(); g.setColour (lit (cC).interpolatedWith (juce::Colours::white, .15f)); g.fillPath (w); } if (! n.bow()) { g.setColour (ink_ (base (n))); g.strokePath (q, juce::PathStrokeType (1.2f)); }
}
void a288 (juce::Graphics& g, P at, const Now& n)   // drawn back like a spring, a click lets go
{
    const d back = easeO (n.th / .35) * n.hov, let = n.tc < 1.2 ? exp (-n.tc / .22) * cos (TAU * 3.0 * n.tc) : 0, o = n.tc < 1.2 ? 7.5 * exp (-n.tc / .22) * sin (TAU * 3.0 * n.tc + .3) : -3.2 * back; (void) let; const Sign s = plain (n, 3, mix (8, 6.2, back) + (n.tc < 1.2 ? .35 * o : 0), 9); draw (g, at, s, [&] (d u) { return base (n) * (n.bow() ? 1 : .50 + .50 * u); }, [&] (const Pt& q) { return n.bow() ? pt (q.p.x + n.dir() * o * (q.s), q.p.y - abs (o) * .25 * sin (PI * q.s)) : pt (q.p.x + n.dir() * o * (.4 + .6 * q.s), q.p.y); }, 1.7, kick (n.tc));
}
void a289 (juce::Graphics& g, P at, const Now& n)   // two halves, one from above, one from below, meet in the tip
{
    const d apart = n.tc < .55 ? 1 - easeO (n.tc / .5) : mix (.0, .32 * (.5 + .5 * sin (n.th * 3.4)), n.hov); if (n.bow()) { Sign s = bow (n.dir()); draw (g, at, { s[0] }, [&] (d) { return base (n); }, shift (n.dir() * -5 * apart, 0), 1.7, kick (n.tc)); for (int k = 1; k < 3; ++k) draw (g, at, { s[(size_t) k] }, [&] (d) { return base (n); }, shift (n.dir() * -4 * apart, (k == 1 ? -1 : 1) * 9 * apart), 1.7, kick (n.tc)); return; }
    for (int i = 0; i < 2; ++i) for (int k = -1; k <= 1; k += 2) { Sign s; s.push_back (seg (pt (n.dir() * (-9 + 10 * i), k * 10), pt (n.dir() * (-1 + 10 * i), 0), 0, 1)); draw (g, at, s, [&] (d) { return base (n) * (i ? 1 : .62) * (1 - .4 * apart); }, shift (-n.dir() * 7 * apart * (1 + .4 * (1 - i)), k * 9 * apart), 1.8, kick (n.tc)); }
}
void a290 (juce::Graphics& g, P at, const Now& n)   // it flies out and comes in again from the other side, leaving a fading trail
{
    auto where = [&] (d t) { if (t < 0 || t > .62) return mix (0, 2.2 * sin (n.th * 3.4), n.hov * (n.tc > .62 ? 1 : 0)); const d u = t / .62; return u < .42 ? 34 * pow (u / .42, 2) : -26 * pow (1 - (u - .42) / .58, 3); }; auto seen = [&] (d t) { if (t < 0 || t > .62) return 1.0; const d u = t / .62; return u < .42 ? 1 - pow (u / .42, 3) : easeO ((u - .42) / .30); };
    for (int k = 7; k >= 0; --k) { const d t = n.tc - .022 * k; const bool fly = n.tc < .62 + .15; if (k && ! fly) { draw (g, at, plain (n, 1, 0, 10), [&] (d) { return n.hov * .30 * pow (.62, k); }, shift (n.dir() * (where (99) - 2.6 * k), 0), 1.2); continue; } draw (g, at, plain (n, 1, 0, 10), [&] (d) { return base (n) * seen (t) * pow (.60, k); }, shift (n.dir() * where (t), 0), k ? 1.3 : 1.9, k ? .5 : kick (n.tc)); }
}
struct Way { const char* name; void (*f) (juce::Graphics&, P, const Now&); int nameMove; };
const Way ways[] { { "Light runs through it", a271, 0 }, { "One opens into three", a272, 1 }, { "Dots fill in", a273, 2 }, { "Bars", a274, 1 }, { "A wave runs into the tip", a275, 0 }, { "Frames behind it", a276, 3 }, { "A mixer cap on a rail", a277, 0 }, { "Draws itself", a278, 3 }, { "Rack lines", a279, 1 }, { "Rings on water", a280, 2 },
    { "The crossing fades", a281, 0 }, { "Grains blown on", a282, 2 }, { "Metal edge", a283, 0 }, { "Turns like a page", a284, 3 }, { "Joined dots", a285, 1 }, { "Bellows", a286, 0 }, { "Fills up", a287, 2 }, { "Drawn back, let go", a288, 0 }, { "Two halves meet", a289, 3 }, { "Flies on with a trail", a290, 0 } };
// the name changes with the arrow: 0 slides, 1 letter by letter from below, 2 spreads and fades, 3 a soft edge passes over it
void title (juce::Graphics& g, P at, const juce::String& a0, const juce::String& b0, d t, d dir, int how)
{
    const auto f = bf (19, true); auto letters = [&] (const juce::String& s, const std::function<void (int, int, d&, d&, d&)>& change, d track = 0) { d x = at.x - (wordW (s, f) + track * (s.length() - 1)) / 2; for (int i = 0; i < s.length(); ++i) { const auto c = s.substring (i, i + 1); const d w = wordW (s.substring (0, i + 1), f) - wordW (s.substring (0, i), f); d dx = 0, dy = 0, al = 1; change (i, s.length(), dx, dy, al); if (al > .01) word (g, c, R ((float) (x + dx - 2), (float) (at.y - 14 + dy), (float) w + 14, 28), f, W (al * .96)); x += w + track; } };
    const d u = cl (t / .42); if (t < 0) { letters (a0, [] (int, int, d&, d&, d&) {}); return; } if (u >= 1) { letters (b0, [] (int, int, d&, d&, d&) {}); return; } const d e = easeO (u);
    if (how == 0) { letters (a0, [&] (int, int, d& x, d&, d& al) { x = dir * -34 * e; al = 1 - sm (u * 2.8); }); letters (b0, [&] (int, int, d& x, d&, d& al) { x = dir * 34 * (1 - e); al = sm (u * 1.9 - .72); }); }
    if (how == 1) { letters (a0, [&] (int i, int n, d&, d& y, d& al) { const d v = easeO (u * 2.0 - .7 * (dir > 0 ? i : n - 1 - i) / n); y = -11 * v; al = 1 - v; }); letters (b0, [&] (int i, int n, d&, d& y, d& al) { const d v = easeO (u * 2.0 - .35 - .7 * (dir > 0 ? i : n - 1 - i) / n); y = 11 * (1 - v); al = v; }); }
    if (how == 2) { letters (a0, [&] (int, int, d&, d&, d& al) { al = 1 - sm (u * 2); }, 6 * e); letters (b0, [&] (int, int, d&, d&, d& al) { al = sm (u * 2 - .7); }, 6 * (1 - e)); }
    if (how == 3) { letters (a0, [&] (int i, int n, d&, d&, d& al) { const d q = (dir > 0 ? i : n - 1 - i) / (d) n; al = 1 - sm ((u * 1.5 - q) / .35); }); letters (b0, [&] (int i, int n, d&, d&, d& al) { const d q = (dir > 0 ? i : n - 1 - i) / (d) n; al = sm ((u * 1.5 - .15 - q) / .35); }); }
}
}
void topArrow (juce::Graphics& g, P at, int no, int kind, d hov, d th, d tc, d t) { ways[juce::jlimit (0, 19, no - 271)].f (g, at, { kind, hov, th, tc, t }); }
void topName (juce::Graphics& g, P at, const juce::String& a0, const juce::String& b0, d t, d dir, int how) { title (g, at, a0, b0, t, dir, how); }
int arrows14 (const juce::File& out, const juce::String& what)   // arrows|film  or  arrows|still time
{
    const auto args = juce::StringArray::fromTokens (what, "|", ""); const bool film = args[1] == "film"; const int fps = 20, W0 = 1320, H0 = 5 * 132 + 16; const d len = 8.0; struct Part { int kind; d x, in, click, out; }; const Part parts[] { { 1, 515, 1.0, 1.9, 2.7 }, { 0, 235, 3.1, 3.9, 4.6 }, { 2, 48, 5.0, 5.6, 6.2 }, { 3, 124, 6.4, 6.9, 7.45 } };
    for (int half = 0; half < 2; ++half)
    {
        Frames f { out.getChildFile ("arrows" + juce::String (half + 1)) }; f.dir.deleteRecursively();
        for (int n = 0; n < (film ? (int) (len * fps) : 1); ++n)
        {
            const d t = film ? n / (d) fps : args[1].getDoubleValue(); auto im = canvas (W0, H0, 1); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506));
            for (int k = 0; k < 10; ++k)
            {
                const int i = half * 10 + k; const d x0 = 20 + (k % 2) * 655, y0 = 12 + (k / 2) * 132, y = y0 + 74; word (g, juce::String (271 + i), R ((float) x0, (float) y0 + 4, 44, 22), bf (14, true), W (.95)); word (g, ways[i].name, R ((float) x0 + 40, (float) y0 + 4, 420, 22), bf (14), W (.5));
                for (auto& q : parts) { const d hov = sm ((t - q.in) / .16) * (1 - sm ((t - q.out) / .22)), th = mx (0, t - q.in), tc = t >= q.click ? t - q.click : 99; juce::Graphics::ScopedSaveState ks (g); g.addTransform (juce::AffineTransform::scale (1.35f).translated ((float) (x0 + q.x), (float) y)); ways[i].f (g, pt (0, 0), { q.kind, hov, hov > 0 ? th : 0, tc, t }); }
                const P at = pt (x0 + 375, y - 5); if (t < 3.9) title (g, at, "Init", "Soft Punch", t - 1.9, 1, ways[i].nameMove); else title (g, at, "Soft Punch", "Init", t - 3.9, -1, ways[i].nameMove); const d pos = t < 3.9 ? easeO ((t - 1.9) / .4) : 1 - easeO ((t - 3.9) / .4);
                for (int e = 0; e < 5; ++e) dot (g, at, (e - 2) * 11, 25, 1.9, .22); const d mid = sin (PI * fr (mn (.999, pos))); g.setColour (lit (cC)); g.fillRoundedRectangle (R ((float) (6 + 7 * mid), 4.4f).withCentre (at + pt ((pos - 2) * 11, 25)), 2.2f);
                d cx = 375, cy = 62; auto go = [&] (d from, d to, d x) { const d u = sm ((t - from) / (to - from)); cx = mix (cx, x, u); cy = mix (cy, 13, u); }; go (.55, 1.0, 515); go (2.7, 3.1, 235); go (4.6, 5.0, 48); go (6.2, 6.4, 124); { const d u = sm ((t - 7.45) / .5); cx = mix (cx, 375, u); cy = mix (cy, 62, u); } cursor (g, x0 + cx + 3, y + cy, .95);
            }
            if (film) f.add (im); else savePng (im, out.getChildFile ("arrows" + juce::String (half + 1) + ".png"));
        }
    }
    return 0;
}
}
