#pragma once
// 789 to 805 (29 December 2026, 15:38): "Mutate preset" again, out of what he liked of the twenty: the helix (770), the cell that divides (771), the branches (775); all of it in 3D, and purple already before the mouse comes.
// Mutate stands left of Save, Save beside Settings. On top of every picture (15:39): what he liked, that it comes from. 804 and 805: the right-click on it, in Triad's own window.
#include "Mock58.h"
namespace mock59
{
using namespace mock58;
struct V { float x = 0, y = 0, z = 0; V operator+ (V o) const { return { x + o.x, y + o.y, z + o.z }; } V operator- (V o) const { return { x - o.x, y - o.y, z - o.z }; } V operator* (float k) const { return { x * k, y * k, z * k }; } };
inline V rx (V v, float a) { const float c = std::cos (a), s = std::sin (a); return { v.x, v.y * c - v.z * s, v.y * s + v.z * c }; }
inline V ry (V v, float a) { const float c = std::cos (a), s = std::sin (a); return { v.x * c + v.z * s, v.y, v.z * c - v.x * s }; }
inline V rz (V v, float a) { const float c = std::cos (a), s = std::sin (a); return { v.x * c - v.y * s, v.x * s + v.y * c, v.z }; }
inline C solid (C c) { return juce::Colours::black.overlaidWith (c); }
// Things in a room: each is drawn from the back to the front; what is near is brighter, thicker, larger, and cuts what it passes over.
struct Space
{
    const Pen& p; float deep = 7; bool flat = false;   // flat: the light of 770 (near is bright, far is dim, nothing shines)
    std::vector<std::pair<float, std::function<void()>>> bits;
    P at (V v) const { const float s = 1 / (1 - v.z * .018f); return { v.x * s, v.y * s }; }
    float near_ (float z) const { return juce::jlimit (0.0f, 1.0f, .5f + .5f * z / deep); }
    C shade (C c, float z, float least = .40f) const { if (flat) return juce::Colours::black.interpolatedWith (solid (c), .44f + .56f * juce::jmin (1.0f, near_ (z) * 1.35f)); return juce::Colours::black.interpolatedWith (solid (c), least + (1 - least) * std::pow (near_ (z), .62f)); }
    void seg (V a, V b, C c, float k = 1, float halo = 1.5f) { const float z = (a.z + b.z) * .5f; bits.push_back ({ z, [this, a, b, c, k, halo, z] { const float n = near_ (z), w = p.w * k * (.70f + .48f * n); Path q; q.startNewSubPath (at (a)); q.lineTo (at (b)); if (halo > 0) { p.g.setColour (juce::Colours::black); p.g.strokePath (q, St (w + halo, St::curved, St::butt)); } p.g.setColour (shade (c, z)); p.g.strokePath (q, St (w, St::curved, St::rounded)); } }); }
    void curve (std::function<V (float)> f, int n, std::function<C (float)> c, float k = 1, float from = 0, float to = 1, float joins = 0) { if (to - from < .004f) return; for (int i = 0; i < n; ++i) { const float u = from + (to - from) * (float) i / (float) n, v = from + (to - from) * (float) (i + 1) / (float) n; seg (f (u), f (v), c ((u + v) * .5f), k, u < joins ? 0.0f : 1.5f); } }
    void ball (V c, float r, C k) { if (r < .08f) return; bits.push_back ({ c.z + r * .6f, [this, c, r, k] { auto& g = p.g; const P m = at (c); const float s = r * (.84f + .28f * near_ (c.z)); if (! flat) { g.setColour (juce::Colours::black); g.fillEllipse (R (2 * s + 1.5f, 2 * s + 1.5f).withCentre (m)); } const C full = shade (k, c.z, .5f); if (flat) { g.setColour (full); g.fillEllipse (R (2 * s, 2 * s).withCentre (m)); return; } juce::ColourGradient q (full.interpolatedWith (juce::Colours::white, .55f), m.translated (-s * .36f, -s * .42f), full.interpolatedWith (juce::Colours::black, .50f), m.translated (s * .72f, s * .84f), true); q.addColour (.45, full); g.setGradientFill (q); g.fillEllipse (R (2 * s, 2 * s).withCentre (m)); } }); }
    // A cell: a bubble, bright at its rim, a light on its upper left, its core a little off the middle.
    void cell (V c, float r, C skin, C core, float coreR, float k = 1)
    {
        if (r < .3f) return; bits.push_back ({ c.z, [this, c, r, skin, core, coreR, k]
        {
            auto& g = p.g; const P m = at (c); const float n = near_ (c.z), s = r * (.90f + .18f * n), w = p.w * k * .62f * (.80f + .30f * n); const C o = shade (skin, c.z, .5f), in = shade (core, c.z, .5f); g.setColour (juce::Colours::black); g.fillEllipse (R (2 * s + 1.5f, 2 * s + 1.5f).withCentre (m));
            juce::ColourGradient q (o.withAlpha (.05f), m.translated (-s * .16f, -s * .18f), o.withAlpha (.74f), m.translated (s * .72f, s * .84f), true); q.addColour (.52, o.withAlpha (.12f)); q.addColour (.80, o.withAlpha (.34f)); g.setGradientFill (q); g.fillEllipse (R (2 * s, 2 * s).withCentre (m)); g.setColour (o); g.drawEllipse (R (2 * s - w, 2 * s - w).withCentre (m), w);
            if (coreR > .1f) { const float z = coreR * (.90f + .18f * n); const P e = m.translated (s * .13f, s * .15f); juce::ColourGradient h (in.interpolatedWith (juce::Colours::white, .5f), e.translated (-z * .35f, -z * .4f), in.interpolatedWith (juce::Colours::black, .42f), e.translated (z * .7f, z * .8f), true); h.addColour (.45, in); g.setGradientFill (h); g.fillEllipse (R (2 * z, 2 * z).withCentre (e)); }
            G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::rotation (-.72f).translated (m.x - s * .46f, m.y - s * .52f)); g.setColour (juce::Colours::white.withAlpha (.80f * (.5f + .5f * n))); g.fillEllipse (R (s * .52f, s * .22f).withCentre ({ 0, 0 }));
        } });
    }
    void draw() { std::stable_sort (bits.begin(), bits.end(), [] (const auto& a, const auto& b) { return a.first < b.first; }); for (auto& b : bits) b.second(); bits.clear(); }
};
struct Twist { float half = 11.4f, r = 5.2f, turns = 1.12f, spin = 0, tip = .34f, lean = .62f; V middle; V on (float u, float side, float bulge = 1) const { const float a = pi * turns * u + spin + side * pi; return rz (rx ({ r * bulge * std::sin (a), half * u, r * bulge * std::cos (a) }, tip), lean) + middle; } };
inline float smooth (float x) { x = juce::jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }
inline V bend (V a, V b, V c, float u) { return a * ((1 - u) * (1 - u)) + b * (2 * u * (1 - u)) + c * (u * u); }
inline const char* const names59[] { "Helix whose rungs change", "Helix of beads", "Helix that opens", "A purple stretch that travels", "Ribbon with a purple inside", "A cell with a helix in it", "Cells from two to eight", "Two cells and a helix between", "A cell whose wall is a helix", "The helix divides like a cell",
                                     "Branches purple from the start", "Branches out of a helix", "Branches whose ends divide", "Branches from the corner", "Tree with a purple path" };
inline const std::vector<int> from59[] { { 1 }, { 1 }, { 1 }, { 1 }, { 1 }, { 1, 2 }, { 2 }, { 1, 2 }, { 1, 2 }, { 1, 2 }, { 6 }, { 1, 6 }, { 2, 6 }, { 6 }, { 6 } };   // which of 769.. it comes from
constexpr int icons59 = 15;
inline void draw59 (const Pen& p, int k)
{
    auto& g = p.g; Space s { p }; const float f = p.flash(); const d run = p.run(); const C white_ = p.ink, lit_ = p.lit; const auto pick = [&] (std::initializer_list<int> a, std::initializer_list<int> b, std::initializer_list<int> c, int i, d late = 0) { const auto has = [i] (std::initializer_list<int> l) { return std::find (l.begin(), l.end(), i) != l.end() ? 1.0f : 0.0f; }; return cl (p.three (has (a), has (b), has (c), late)); };
    const auto tint = [&] (float q) { return solid (white_).interpolatedWith (solid (lit_), juce::jlimit (0.0f, 1.0f, q)); }; const float turn = (float) run * 1.5f + p.three (0, 2.2f, 4.9f), sway = .42f * (float) std::sin (run * 2.4) * p.on;
    if (k == 0)
    {
        Twist t; t.spin = turn + .5f; for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 54, [&] (float) { return tint (0); }, 1.05f);
        for (int i = 0; i < 6; ++i) { const float u = -1 + 2 * ((float) i + .5f) / 6, z = pick ({ 1, 4 }, { 0, 3 }, { 2, 5 }, i, .05 * i); const V a = t.on (u, 0), b = t.on (u, 1), m = (a + b) * .5f; s.seg (a, m, tint (z), .82f, 1.0f); s.seg (m, b, tint (z), .82f, 1.0f); if (z > .05f) { s.ball (a, (1.75f + .9f * f) * z, lit_); s.ball (b, (1.75f + .9f * f) * z, lit_); } }
    }
    if (k == 1)
    {
        Twist t; t.spin = turn + .5f; t.r = 5.6f; t.turns = 1.05f; for (int i = 0; i < 8; ++i) { const float u = -1 + 2 * ((float) i + .5f) / 8; float z[2]; for (int side : { 0, 1 }) { const int id = i * 2 + side; z[side] = pick ({ 2, 7, 13 }, { 0, 5, 10 }, { 4, 9, 15, 11 }, id, .03 * i); s.ball (t.on (u, (float) side), 1.55f + .6f * z[side] + .7f * f * z[side], tint (z[side])); } const V a = t.on (u, 0), b = t.on (u, 1); s.seg (a, b, tint (juce::jmax (z[0], z[1])).interpolatedWith (juce::Colours::black, .45f), .55f, .6f); } for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 54, [&] (float) { return tint (0).interpolatedWith (juce::Colours::black, .15f); }, .62f);
    }
    if (k == 2)   // the strands part, and each gets a new one
    {
        const float cut = p.three (.02f, -.62f, .30f), spin_ = sway + tau * (cl (p.go (0, 0, 1.0)) + cl (p.go (1, 0, 1.0))); const auto place = [&] (V v) { return rz (rx (ry (v, spin_), .20f), .30f); }; const float r = 4.4f, half = 11.6f; const auto old = [&] (float u, int side) { const float sg = side ? -1.0f : 1.0f; if (u <= cut) { const float a = pi * 1.35f * (u - cut) + pi / 2; return place ({ sg * r * std::sin (a), half * u, sg * r * std::cos (a) }); } const float q = u - cut, small = 1.7f * smooth (q * 4), a = 6.2f * q; return place ({ sg * (r + 4.6f * smooth (q * .95f) - small + small * std::cos (a)), half * u, sg * small * std::sin (a) }); };
        const auto fresh = [&] (float u, int side) { const float sg = side ? -1.0f : 1.0f, q = u - cut, small = 1.7f * smooth (q * 4), a = 6.2f * q; return place ({ sg * (r + 4.6f * smooth (q * .95f) - small - small * std::cos (a)), half * u, -sg * small * std::sin (a) }); };
        for (int side : { 0, 1 }) { s.curve ([&] (float u) { return old (2 * u - 1, side); }, 60, [&] (float) { return tint (0); }, .95f); s.curve ([&] (float u) { return fresh (cut + .10f + (.90f - cut) * u, side); }, 34, [&] (float) { return tint (1); }, .95f); } for (int i = 0; i < 7; ++i) { const float u = -.93f + .27f * (float) i; if (u < cut - .06f) s.seg (old (u, 0), old (u, 1), tint (0).interpolatedWith (juce::Colours::black, .25f), .7f, .8f); }
    }
    if (k == 3)
    {
        Twist t; t.spin = turn + .5f; const float c = p.three (.05f, -.62f, .60f), wide_ = .36f; const auto in = [&] (float u) { return smooth ((wide_ - std::abs (u - c)) * 14 + .5f); }; const auto fat = [&] (float u) { const float q = (u - c) / .42f; return 1 + (.16f + .30f * f) * std::exp (-q * q); };
        for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side, fat (2 * u - 1)); }, 60, [&] (float u) { return tint (in (2 * u - 1)); }, 1.08f); for (int i = 0; i < 7; ++i) { const float u = -1 + 2 * ((float) i + .5f) / 7; s.seg (t.on (u, 0, fat (u)), t.on (u, 1, fat (u)), tint (in (u)).interpolatedWith (juce::Colours::black, .18f), .74f, .9f); }
    }
    if (k == 4)   // two bands; their inside has the other colour
    {
        Twist t; t.spin = turn + .9f; t.r = 6.2f; t.turns = 1.2f; const float out = cl (p.three (0, 1, 0)), in = cl (p.three (1, 0, 1)), wide_ = .155f; for (int side : { 0, 1 }) for (int i = 0; i < 56; ++i)
        {
            const float u0 = -1 + 2 * (float) i / 56 * (1 - wide_) + wide_, u1 = -1 + 2 * (float) (i + 1) / 56 * (1 - wide_) + wide_, a = pi * t.turns * (u0 + u1) * .5f + t.spin + (float) side * pi; const auto edge = [&] (float u, float w) { const float an = pi * t.turns * u + t.spin + (float) side * pi; return rz (rx ({ t.r * std::sin (an), t.half * (u + w), t.r * std::cos (an) }, t.tip), t.lean); };
            const V n = rx ({ std::sin (a), 0, std::cos (a) }, t.tip); const V q[] { edge (u0, -wide_), edge (u1, -wide_), edge (u1, wide_), edge (u0, wide_) }, o[] { edge (u0, -wide_ - .05f), edge (u1, -wide_ - .05f), edge (u1, wide_ + .05f), edge (u0, wide_ + .05f) }; const float z = (q[0].z + q[2].z) * .5f; const bool outside = n.z > 0; const C c = tint (outside ? out : in).interpolatedWith (juce::Colours::black, .55f * (1 - std::pow (std::abs (n.z), .6f)) + (outside ? 0 : .10f));
            const std::array<P, 4> A { s.at (q[0]), s.at (q[1]), s.at (q[2]), s.at (q[3]) }, B { s.at (o[0]), s.at (o[1]), s.at (o[2]), s.at (o[3]) }; s.bits.push_back ({ z, [&g, A, B, c] { const auto quad = [] (const std::array<P, 4>& w) { Path w_; w_.startNewSubPath (w[0]); for (int i_ = 1; i_ < 4; ++i_) w_.lineTo (w[(size_t) i_]); w_.closeSubPath(); return w_; }; g.setColour (juce::Colours::black); g.fillPath (quad (B)); g.setColour (c); const auto w = quad (A); g.fillPath (w); g.strokePath (w, St (.22f)); } });
        }
    }
    if (k == 5)   // 771, with 770 for its core
    {
        const float a = p.go (0), b = p.go (1), breathe = .30f * (float) std::sin (run * 5) * p.on; const P c[] { P (-6.0f * a, 3.5f * b), P (6.0f * a, 3.5f * b), P (6.0f * a * (1 - b), -6.8f * b) }; const float r[] { 9.6f - 4.0f * a - .5f * b + breathe, 9.6f - 4.0f * a - .5f * b - breathe, b > .01f ? 5.1f * juce::jmin (1.0f, b) : 0.0f };
        const C own[] { lit_, lit_, lit_.interpolatedWith (C (0xff7cc4ec), .55f) }; for (int i = 0; i < 3; ++i) { const float al = i == 0 ? 1.0f : i == 1 ? cl (a) : cl (b); if (al < .02f || r[i] < .5f) continue; const float s_ = r[i] * 1.12f; juce::ColourGradient q (own[i].withAlpha (.03f), c[i].translated (-s_ * .3f, -s_ * .35f), own[i].withAlpha ((.30f + .3f * f) * al * (i == 0 && a > .02f ? .8f : 1.0f)), c[i].translated (s_ * .55f, s_ * .8f), true); g.setGradientFill (q); g.fillEllipse (R (2 * s_, 2 * s_).withCentre (c[i])); }
        p.line (outline ([&] (float x, float y) { float v = 0; for (int i = 0; i < 3; ++i) { const float q = (x - c[i].x) * (x - c[i].x) + (y - c[i].y) * (y - c[i].y); v += r[i] * r[i] / juce::jmax (.2f, q) * (i == 1 ? a : 1); } return v * v; }, 13, 78), p.ink);
        for (int i = 0; i < 3; ++i) { const float al = i == 0 ? 1.0f : i == 1 ? cl (a) : cl (b); if (al < .05f) continue; Twist t; const float z = r[i] / 9.6f * al; t.half = 6.0f * z; t.r = 2.9f * z; t.turns = 1.05f; t.spin = turn + .5f + (float) i; t.middle = { c[i].x, c[i].y, 0 }; s.deep = 3; for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 34, [&] (float) { return side || i ? solid (own[i]) : tint (0); }, .62f + .28f * z, 0, 1, 2); for (int j = 0; j < 4; ++j) { const float u = -.75f + .5f * (float) j; s.seg (t.on (u, 0), t.on (u, 1), solid (own[i]).interpolatedWith (juce::Colours::black, .3f), .5f, 0); } s.draw(); }
    }
    if (k == 6)
    {
        const float a = p.go (0), b = p.go (1), dx = 4.7f - .5f * a - .5f * b, r = 5.7f - .9f * cl (a) - .7f * cl (b); for (int i = 0; i < 8; ++i) { const int x = i & 1, y = (i >> 1) & 1, z = (i >> 2) & 1; if ((y && a < .02f) || (z && b < .02f)) continue; const V at_ { (x ? 1.0f : -1.0f) * dx, (y ? 1.0f : -1.0f) * 4.3f * a, (z ? 1.0f : -1.0f) * 4.2f * b }; const float q = ((x + y + z) & 1) ? 1.0f : 0.0f; s.cell (rx (ry (rz (at_, .35f), .45f + turn * .8f), .42f), r + .3f * p.on * (float) std::sin (run * 5 + i), tint (.25f * q), q > .5f ? solid (lit_) : tint (.12f), r * .36f + .4f * f, .95f); }
    }
    if (k == 7)
    {
        const float round = .62f - pi / 2 + sway * .5f + pi * (p.go (0, 0, .95) + p.go (1, 0, .95)), one_ = p.three (3.9f, 3.2f, 3.9f), two = p.three (3.2f, 3.9f, 3.2f), far = 9.4f + .9f * f; const auto place = [&] (V v) { return rz (rx (ry (v, .30f), .22f), round); }; const float r = 3.5f; const auto thread = [&] (float u, float side) { const float a = tau * .55f * u + turn * 1.6f + side * pi, thin = r * std::pow (juce::jmax (.05f, std::cos (u * pi * .5f)), .6f); return place ({ far * u * .80f, thin * std::sin (a), thin * std::cos (a) }); };
        for (int side : { 0, 1 }) s.curve ([&] (float u) { return thread (2 * u - 1, (float) side); }, 44, [&] (float) { return tint ((float) side); }, .85f); for (int i = 0; i < 4; ++i) { const float u = -.60f + .40f * (float) i; s.seg (thread (u, 0), thread (u, 1), tint (.5f).interpolatedWith (juce::Colours::black, .2f), .55f, .5f); }
        auto cell_ = [&] (float x, float rad, C skin, C core) { V c = place ({ x, 0, 0 }); c.z += 4; s.cell (c, rad, skin, core, rad * .40f + .4f * f); }; cell_ (-far, one_, tint (0), tint (.10f)); cell_ (far, two, solid (lit_), solid (lit_));
    }
    if (k == 8)   // the wall is wound of two; it pinches, and there are more
    {
        const float a = p.go (0), b = p.go (1), two = a * (1 - b), three_ = b; s.deep = 4.5f; const auto wall = [&] (float u, float side) { const float th = tau * u, mid_ = 7.9f + 2.3f * two * std::cos (2 * th) + 1.9f * three_ * std::cos (3 * (th - pi / 6)), w = 5 * th + turn * 1.3f + side * pi, rr = mid_ + 1.75f * std::cos (w); return rx (ry ({ rr * std::cos (th), rr * std::sin (th), 2.6f * std::sin (w) }, .18f + sway * .5f), .20f); };
        for (int side : { 0, 1 }) s.curve ([&] (float u) { return wall (u, (float) side); }, 130, [&] (float) { return tint ((float) side); }, .92f); const P nuc[] { { -4.6f * two - 3.9f * three_, 2.4f * three_ }, { 4.6f * two + 3.9f * three_, 2.4f * three_ }, { 0, -4.4f * three_ } }; for (int i = 0; i < 3; ++i) if (i == 0 || (i == 1 && a > .03f) || (i == 2 && b > .03f)) s.ball ({ nuc[i].x, nuc[i].y, 0 }, (2.5f - .5f * cl (a) - .3f * cl (b) + .6f * f) * (i == 0 ? 1.0f : i == 1 ? cl (a) : cl (b)), i == 0 ? tint (0) : solid (lit_));
    }
    if (k == 9)
    {
        const float a = p.go (0), b = p.go (1), big = 5.2f - 1.9f * cl (a) - .6f * cl (b); const float off[] { -5.0f * a - 2.6f * b, 5.0f * a - 5.0f * b, 7.6f * b }; for (int i = 0; i < 3; ++i) { const float al = i == 0 ? 1.0f : i == 1 ? cl (a) : cl (b); if (al < .04f) continue; Twist t; t.r = big * al; t.half = 11.4f - 1.2f * cl (a); t.spin = turn + .5f + .5f * (float) i; t.turns = 1.12f; t.middle = rz ({ off[i], 0, 0 }, t.lean); for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 50, [&] (float) { return tint (side == 1 || i == 2 ? 1.0f : 0.0f); }, 1.02f - .16f * cl (a) - .08f * cl (b)); for (int j = 0; j < 5; ++j) { const float u = -.8f + .4f * (float) j; s.seg (t.on (u, 0), t.on (u, 1), tint (i == 2 ? .8f : .3f).interpolatedWith (juce::Colours::black, .30f), .62f, .6f); } }
    }
    if (k == 10 || k == 12)   // 775 as it ends, from the start
    {
        const float round = sway + (k == 10 ? tau * (cl (p.go (0, 0, 1.0)) + cl (p.go (1, 0, 1.0))) : 0); const auto place = [&] (V v) { return rx (ry (v, round), .10f); }; struct Arm { V a, b, c; int purple; float on[3]; }; const Arm arms[] { { { 0, 10.4f, 0 }, { .4f, 1, 0 }, { -2.0f, -9.4f, 0 }, 0, { 1, 1, 1 } }, { { .1f, 5.2f, 0 }, { .6f, .4f, 1 }, { 7.6f, -1.2f, 2.6f }, 0, { 1, 1, 1 } }, { { .1f, 2.8f, 0 }, { -.8f, -1.6f, 1 }, { -8.8f, -2.8f, 2.4f }, 1, { 1, 0, 1 } }, { { -.8f, -2.4f, 0 }, { -.2f, -6.0f, -1 }, { 5.2f, -9.4f, -2.4f }, 1, { 1, 1, 0 } },
            { { .1f, 6.8f, 0 }, { -.6f, 4.0f, -1 }, { -7.6f, 3.6f, -3.0f }, 1, { 0, 1, 0 } }, { { .1f, 7.2f, 0 }, { .8f, 6.0f, 2 }, { 7.4f, 5.6f, 3.4f }, 1, { 0, 0, 1 } } };
        const float a = p.go (0), b = p.go (1); for (int i = 0; i < (k == 10 ? 6 : 4); ++i) { const auto& m = arms[i]; const float q = k == 12 ? 1.0f : cl (p.three (m.on[0], m.on[1], m.on[2], .05 * i)); if (q < .02f) continue; const C c = m.purple ? solid (lit_) : tint (0); s.curve ([&] (float u) { return place (bend (m.a, m.b, m.c, u)); }, 26, [&] (float) { return c; }, 1.08f, 0, q, i == 0 ? 2.0f : .34f); const V end = place (bend (m.a, m.b, m.c, q)); if (k == 10) { s.ball (end, (2.15f + .8f * f * (float) m.purple) * (.45f + .55f * q), c); continue; }
            const float part = i == 2 ? a : i == 3 ? b : i == 0 ? juce::jmin (1.0f, 0.0f) : 0.0f; const V side = place ({ .9f, i == 2 ? 1.0f : .35f, .6f }) * (2.3f * part); const float r = 2.75f - .45f * cl (part) + .4f * f * (float) m.purple; const C other = solid (lit_.interpolatedWith (C (0xff7cc4ec), .60f)); if (part > .02f) { const V far = side * 1.15f; s.ball (end - far, r, c); s.ball (end + far, r, solid (c).interpolatedWith (other, cl (part))); if (part < .85f) s.seg (end - far * .6f, end + far * .6f, c, 2.6f * (1 - cl (part)), 0); } else s.ball (end, r, c); }
        if (k == 10) s.ball (place ({ 0, 10.4f, 0 }), 1.7f, tint (0));
    }
    if (k == 11)   // a helix below; above, its strands go their own ways
    {
        const float round = sway + tau * (cl (p.go (0, 0, 1.0)) + cl (p.go (1, 0, 1.0))); const auto place = [&] (V v) { return rx (ry (v, round), .16f); }; const float r = 3.7f, low = 11.2f, top = -.4f; const V ends[] { { p.three (7.8f, 6.0f, 8.8f), p.three (-5.6f, -9.6f, -3.0f), 2.0f }, { p.three (-8.4f, -8.8f, -5.6f), p.three (-4.0f, -1.6f, -9.2f), -2.0f }, { p.three (-.6f, -2.0f, 2.4f), p.three (-10.4f, -9.4f, -10.6f), 0.0f } };
        const auto strand = [&] (float y, float side) { const float a = pi * 1.5f * (y - top) / (low - top) + pi / 2 + side * pi; return V { r * std::sin (a), y, r * std::cos (a) }; }; for (int side : { 0, 1 }) { const C c = side ? solid (lit_) : tint (0); s.curve ([&] (float u) { return place (strand (low + (top - low) * u, (float) side)); }, 40, [&] (float) { return c; }, 1.0f); const V b0 = strand (top, (float) side); s.curve ([&] (float u) { return place (bend (b0, { b0.x * 1.05f, top - 3.6f, 0 }, ends[side], u)); }, 22, [&] (float) { return c; }, 1.0f, 0, 1, .2f); s.ball (place (ends[side]), 2.1f + .7f * f, c); }
        for (int i = 0; i < 4; ++i) { const float y = top + .4f + (low - top - 1.2f) * (float) i / 3.0f; s.seg (place (strand (y, 0)), place (strand (y, 1)), tint (.35f).interpolatedWith (juce::Colours::black, .22f), .68f, .7f); } s.curve ([&] (float u) { return place (bend ({ 0, top + .4f, 0 }, { 0, -5.0f, 0 }, ends[2], u)); }, 22, [&] (float) { return solid (lit_); }, 1.0f); s.ball (place (ends[2]), 2.1f + .7f * f, lit_);
    }
    if (k == 13)   // out of the lower left corner
    {
        s.deep = 13; const float up = .22f * sway, a = p.go (0), b = p.go (1); const auto place = [&] (V v) { return rz (ry (rx (v - V { -9.4f, 9.4f, 0 }, up), sway * .55f), up * .3f) + V { -9.4f, 9.4f, 0 }; }; struct Arm { V a, b, c; int purple; float on[3]; }; const Arm arms[] { { { -9.4f, 9.4f, 0 }, { -3.4f, 3.8f, 0 }, { 9.0f, -8.6f, 1 }, 0, { 1, 1, 1 } }, { { -6.4f, 6.4f, 0 }, { -4.6f, 1.0f, 1 }, { -6.8f, -8.8f, 3 }, 1, { 1, .55f, 1 } }, { { -5.4f, 5.4f, 0 }, { .6f, 4.6f, -1 }, { 9.4f, 6.2f, -3 }, 1, { 1, 1, .55f } }, { { -2.0f, 2.4f, 0 }, { 0.0f, -2.0f, 1 }, { .6f, -9.6f, 3 }, 1, { 0, 1, 1 } }, { { -.4f, 1.0f, 0 }, { 4.4f, -.8f, -1 }, { 10.0f, -.8f, -3 }, 1, { 0, 0, 1 } } }; juce::ignoreUnused (a, b);
        for (int i = 0; i < 5; ++i) { const auto& m = arms[i]; const float q = cl (p.three (m.on[0], m.on[1], m.on[2], .04 * i)); if (q < .02f) continue; const C c = m.purple ? solid (lit_) : tint (0); s.curve ([&] (float u) { return place (bend (m.a, m.b, m.c, u)); }, 28, [&] (float) { return c; }, 1.12f, 0, q, i == 0 ? 2.0f : .30f); s.ball (place (bend (m.a, m.b, m.c, q)), (2.2f + .7f * f * (float) m.purple) * (.45f + .55f * q), c); } s.ball (place ({ -9.4f, 9.4f, 0 }), 2.5f, tint (0));
    }
    if (k == 14)   // one, two, four; one way through it is lit
    {
        const float round = sway * 1.2f + .25f + pi * (cl (p.go (0, 0, 1.0)) + cl (p.go (1, 0, 1.0))); const auto place = [&] (V v) { return rx (ry (v, round), .16f); }; const V root { 0, 10.6f, 0 }, fork { 0, 4.6f, 0 }, mids[] { { -5.2f, -1.6f, 1.4f }, { 5.2f, -1.6f, -1.4f } }, leaves_[] { { -8.6f, -8.8f, -2.4f }, { -2.7f, -9.6f, 4.4f }, { 2.7f, -9.6f, -4.4f }, { 8.6f, -8.8f, 2.4f } }; const auto edge = [&] (V a, V b, V c, float q) { s.curve ([&] (float u) { return place (bend (a, b, c, u)); }, 18, [&] (float) { return tint (q); }, 1.0f + .16f * q, 0, 1, .4f); };
        const float leaf[] { pick ({}, { 0 }, {}, 0), pick ({ 1 }, {}, {}, 1), pick ({}, {}, {}, 2), pick ({}, {}, { 3 }, 3) }; edge (root, { 0, 7, 0 }, fork, 1); for (int i : { 0, 1 }) { const float q = juce::jmin (1.0f, leaf[2 * i] + leaf[2 * i + 1]); edge (fork, { mids[i].x * .2f, 1.2f, 0 }, mids[i], q); for (int j : { 0, 1 }) { const V e = leaves_[2 * i + j]; edge (mids[i], { mids[i].x * (j == i ? 1.45f : .8f), -5.0f, (mids[i].z + e.z) * .5f }, e, leaf[2 * i + j]); s.ball (place (e), 1.75f + .55f * leaf[2 * i + j] + .7f * f * leaf[2 * i + j], tint (leaf[2 * i + j])); } } s.ball (place (root), 1.9f, solid (lit_));
    }
    s.draw();
}
// Three faders, as the dice has them, for the right-click's second version.
struct Sliders final : juce::Component
{
    triad::stitch::ValueSlider v[3]; const char* left[3] { "Subtle", "Soft", "Calm" }; const char* right[3] { "Extreme", "Harsh", "Wild" }; const char* word[3] { "Amount", "Soft to Harsh", "Chaos" }; static constexpr int each = 56;
    Sliders() { setSize (252, 3 * each + 2); const double start[] { 35, 25, 20 }; for (int i = 0; i < 3; ++i) { v[i].setSliderStyle (juce::Slider::LinearHorizontal); v[i].setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); v[i].setRange (0, 100, 0); v[i].setValue (start[i], juce::dontSendNotification); v[i].setColour (juce::Slider::trackColourId, triad::stitch::accent()); addAndMakeVisible (v[i]); } }
    void resized() override { for (int i = 0; i < 3; ++i) v[i].setBounds (-4, i * each + 14, getWidth() + 8, 20); }
    void paint (G& g) override { for (int i = 0; i < 3; ++i) { const int y = i * each; g.setFont (stitch::body (13.0f, true)); g.setColour (W (.94f)); g.drawText (word[i], 0, y, 160, 15, juce::Justification::centredLeft, false); g.drawText (S (juce::roundToInt (v[i].getValue())) + "%", getWidth() - 60, y, 60, 15, juce::Justification::centredRight, false); g.setFont (stitch::body (10.5f, true)); g.setColour (W (.42f)); g.drawText (left[i], 0, y + 32, 90, 12, juce::Justification::centredLeft, false); g.drawText (right[i], getWidth() - 90, y + 32, 90, 12, juce::Justification::centredRight, false); } }
};
// The icon in Triad's own window: a click mutates, a right-click opens its menu.
struct Button59 final : juce::Component
{
    double now = 0, came = -9, went = -9, hits[2] { -9, -9 }; bool volume = false, time = false, full = false; int looks = 0;
    void paint (G& g) override { const float on_ = (float) (juce::jlimit (0.0, 1.0, (now - came) / .3) * (1 - juce::jlimit (0.0, 1.0, (now - went) / .3) * (went > came ? 1 : 0))); d t = wakes + (now - came); if (hits[0] > 0) t = first + (now - hits[0]); else t = juce::jmin (t, first - .01); t = juce::jmin (t, second - .01); g.addTransform (juce::AffineTransform::scale (.86f + .06f * on_).translated ((float) getWidth() * .5f, (float) getHeight() * .5f)); draw59 ({ g, t, W (.80f + .2f * on_), triad::stitch::menuLit (stitch::accent()), on_ }, looks); }
    void mouseEnter (const juce::MouseEvent&) override { came = now; } void mouseExit (const juce::MouseEvent&) override { went = now; }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { hits[0] = now; return; } ink::Sheet s; s.small = s.edge = true; s.title = "Mutate preset"; if (full) { auto b = std::make_shared<Sliders>(); s.body = b; s.bodySize = { b->getWidth(), b->getHeight() }; } ink::Part q { ink::Part::list, full ? "" : "Change these as well", {}, full ? 2 : 0 }; for (int i : { 0, 1 }) { ink::Entry n; n.id = i + 1; n.word = i ? "Triad Volume as well" : "Triad Time as well"; auto* which = i ? &volume : &time; n.lit = *which; n.flip = [which] { return *which = ! *which; }; q.entries.push_back (std::move (n)); } q.rule = full; s.parts.push_back (std::move (q)); ink::show (std::move (s), *getTopLevelComponent(), [] (int) {}, false, getTopLevelComponent()->getLocalArea (this, getLocalBounds().withTrimmedBottom (4))); }
};
inline void menu (const juce::File& dir, int number, const char* words_, bool full)
{
    Host h; h.bands (3); pump (300); auto& e = *h.e; auto* save = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Save preset"; }); auto* gear = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Settings"; }); const P sc = mid (*save); const float step = mid (*gear).x - sc.x; Button59 b; b.full = full; e.addAndMakeVisible (b); b.setBounds (R (step - 2, 40).withCentre (sc.translated (-step, 0) - e.getPosition().toFloat()).toNearestInt()); b.toFront (false); pump (100);
    const P me = sc.translated (-step, 0), rest_ (me.x - 150, 250); const float wide_ = 420, high = full ? 330.0f : 230.0f; Film m (dir, S (number) + " " + words_, R (juce::jmin (me.x - 230, (float) e.getRight() - wide_), 0, wide_, high), 900, rest_); m.before = [&] { b.now = m.t() + 20; b.repaint(); }; m.hold (.4); m.to (me.translated (3, 5), .7); m.hold (.7); m.press (true); m.hold (.9);
    if (full) { std::vector<triad::stitch::ValueSlider*> v; all (e, v); auto* body = one<Sliders> (e); if (body != nullptr) { const float goal[] { .72f, .60f, .45f }; for (int i = 0; i < 3; ++i) { auto& q = body->v[i]; const float w = (float) q.getWidth(), y = (float) q.getHeight() * .5f, x0 = (float) q.getPositionOfValue (q.getValue()); m.to (on (q, { x0, y }), .45); m.drag (on (q, { w * goal[i], y }), .7); m.hold (.15); } m.still(); } }
    m.click (item (1).translated (20, 4), .5); m.hold (.45); m.click (item (2).translated (20, 4), .45); m.hold (.5); if (! full) m.still(); m.hold (.3); m.click ({ me.x - 212, 170 }, .55); m.hold (.35); m.click (me.translated (3, 5), .6); m.hold (1.1); m.to (rest_, .6); m.hold (.5);
}
inline void gifs (const juce::File& dir, const S& only)
{
    {
        Host h; h.bands (3); pump (300); auto& e = *h.e; const R part (640, 0, 360, 54); constexpr float k = 2.5f; const auto bar = e.createComponentSnapshot (part.toNearestInt(), true, k); auto* save = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Save preset"; }); auto* gear = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Settings"; }); const P gc = mid (*gear), sv = mid (*save); const float step = gc.x - sv.x; const P sc = sv.translated (-step, 0); const C lit = triad::stitch::menuLit (stitch::accent());
        for (int i = 0; i < icons59; ++i)
        {
            const S number (789 + i); if (only.isNotEmpty() && ! only.contains (number)) continue; const int W_ = 900, H_ = 590; constexpr float head = 104;
            mock27::gif (dir, number + " " + names59[i], W_, H_, [&] (G& g, d u)
            {
                const d t = u * secs; g.fillAll (juce::Colours::black); const P from (700, 46); const P at = along (t, { { 0, from }, { .25, from }, { wakes, sc.translated (3, 5) }, { leaves, sc.translated (3, 5) }, { leaves + .8, from } }); const float on = ez (t, wakes - .15, wakes + .15) * (1 - ez (t, leaves + .1, leaves + .45));
                { g.setFont (stitch::body (19.0f, true)); g.setColour (W (.55f)); g.drawText ("You liked", R (36, 0, 200, head), juce::Justification::centredLeft, false); float x = 190; for (int j : from59[i]) { { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (2.9f).translated (x, head * .5f)); icon ({ g, t, W (.92f), lit, on, 1.5f }, j); } g.setFont (stitch::body (19.0f, true)); g.setColour (W (.92f)); g.drawText (S (769 + j), R (x + 44, 0, 60, head), juce::Justification::centredLeft, false); x += 150; } g.setColour (W (.14f)); g.fillRect (R (0, head - 1, (float) W_, 1)); }
                { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (-part.getX(), 0).scaled (k).translated (0, head)); g.setImageResamplingQuality (G::highResamplingQuality); g.setOpacity (1.0f); g.drawImage (bar, part); { G::ScopedSaveState q (g); g.addTransform (juce::AffineTransform::scale (.86f + .06f * on).translated (sc.x, sc.y)); draw59 ({ g, t, W (.80f + .2f * on), lit, on }, i); } hand (g, at, t, { first, second }); }
                { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (10.5f).translated (W_ * .5f, 412)); draw59 ({ g, t, W (.95f), lit, on, 1.35f }, i); }
            }, 1.0f, 25, secs);
        }
    }
    if (only.isEmpty() || only.contains ("804")) menu (dir, 804, "Right-click with two switches", false);
    if (only.isEmpty() || only.contains ("805")) menu (dir, 805, "Right-click with the sliders too", true);
}
}
