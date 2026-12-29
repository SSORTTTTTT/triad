#pragma once
// 806 to 815 (29 December 2026, 15:53): Mutate's icon, third time. "I like the look of like 802 mixed with like 801. I like the dividing and like showing a new path"; the helix that duplicates (798), easier to read;
// the light of 770 (flat: near is bright, far is dim), angled, and nothing spins: it rocks a little under the mouse, and a click grows something.
#include "Mock59.h"
namespace mock60
{
using namespace mock59;
inline const char* const names60[] { "Corner branches that divide", "Each end divides on", "New ways off the old one", "Open rings that divide", "Helix that goes two ways", "Helix whose rungs change flat", "Helix and its changed copy", "Helix with new ways out of it", "Cells with a helix divide", "Helixes out of one corner" };
inline const std::vector<int> from60[] { { 801, 802 }, { 801, 802 }, { 802 }, { 771, 802 }, { 770, 802 }, { 770, 789 }, { 770, 798 }, { 770, 801, 802 }, { 771, 798 }, { 798, 802 } };
constexpr int icons60 = 10;
inline void draw60 (const Pen& p, int k)
{
    auto& g = p.g; Space s { p }; s.flat = true; const float f = p.flash(); const d run = p.run(); const C ink_ = solid (p.ink), lit_ = solid (p.lit), blue = solid (p.lit.interpolatedWith (C (0xff7cc4ec), .55f)); const float rock = .20f * (float) std::sin (run * 2.0) * p.on, a = cl (p.go (0, 0, 1.0)), b = cl (p.go (1, 0, 1.0));
    const auto place = [&] (V v) { return ry (v, rock); }; const auto way = [&] (V x, V y, V z, C c, float q = 1, float w = 1.08f, float joins = .3f) { s.curve ([&] (float u) { return place (bend (x, y, z, u)); }, 30, [&] (float) { return c; }, w, 0, q, joins); };
    // An end that divides: two out of one, and the new one goes its own way and leaves a line.
    const auto divide = [&] (V x, V y, V z, float q, C c, float r) { if (q < .015f) return; const float u = smooth (q); const V e = bend (x, y, z, u); const float gone = std::hypot (e.x - x.x, e.y - x.y); way (x, y, z, c, u, 1.08f, 2); if (gone < 2.9f * r) s.seg (place (x), place (e), c, 2.0f * r / p.w * (1 - gone / (2.9f * r)), 0); s.ball (place (e), r * (.80f + .20f * u) + .5f * f * (1 - std::abs (2 * u - 1)), c); };
    constexpr float R0 = 2.15f;
    if (k == 0)
    {
        const V o { -9.6f, 9.6f }, m { 9.2f, -8.8f, 1 }, l { -7.4f, -5.0f, 2 }, r { 5.6f, 7.0f, -2 }; way (o, { -3.4f, 3.4f }, m, ink_, 1, 1.12f, 2); way ({ -6.6f, 6.6f }, { -5.0f, 1.4f, 1 }, l, lit_); way ({ -5.6f, 5.6f }, { -.2f, 5.0f, -1 }, r, lit_); s.ball (place (o), 2.0f, ink_); s.ball (place (m), R0, ink_); s.ball (place (l), R0, lit_); s.ball (place (r), R0, lit_);
        divide (l, { -6.6f, -9.0f, 2 }, { -.6f, -10.2f, 2 }, a, lit_, R0); divide (r, { 9.6f, 6.2f, -2 }, { 10.4f, .4f, -1 }, b, lit_, R0);
    }
    if (k == 1)   // what was new becomes the way it came; only the newest is purple
    {
        const V o { -9.8f, 9.8f }, t { -4.0f, 4.0f }, w { -6.4f, -5.4f, 1 }, q { 3.4f, .8f }, q1 { 1.0f, -8.4f, 1 }, q2 { 10.4f, 2.4f, -1 }, r1 { -3.4f, -11.0f, 1 }, r2 { 7.6f, -9.6f, 1 }; const C was = lit_.interpolatedWith (ink_, a), then = lit_.interpolatedWith (ink_, b); way (o, { -7, 7 }, t, ink_, 1, 1.12f, 2); way (t, { -6.2f, .4f }, w, ink_); way (t, { -1.6f, 1.6f }, q, was, 1, 1.08f, .5f); s.ball (place (o), 1.9f, ink_); s.ball (place (w), 1.95f, ink_); s.ball (place (q), R0 - .7f * a, was);
        divide (q, { 1.8f, -3.0f }, q1, a, then, R0 - .5f * b); divide (q, { 6.6f, .6f }, q2, a, then, R0 - .1f * b); divide (q1, { -.2f, -10.6f }, r1, b, lit_, R0 - .1f); divide (q1, { 3.6f, -10.0f }, r2, b, lit_, R0 - .1f);
    }
    if (k == 2)   // a dot runs along the old way, and leaves it
    {
        const V o { -9.8f, 9.6f }, m { 9.6f, -9.4f }; const auto old = [&] (float u) { return o + (m - o) * u; }; s.curve ([&] (float u) { return place (old (u)); }, 30, [&] (float) { return ink_; }, 1.12f, 0, 1, 2); s.ball (place (o), 1.9f, ink_); s.ball (place (m), R0, ink_);
        struct Way { float at; V end; float q; C c; }; const Way ways[] { { .34f, { 10.0f, 1.2f, -2 }, 1, lit_ }, { .30f, { -5.4f, -8.0f, 2 }, a, lit_ }, { .12f, { 4.4f, 9.4f, -2 }, b, lit_ } }; for (const auto& w : ways) { if (w.q < .015f) continue; const float first_ = .34f; if (w.q < first_) { s.ball (place (old (w.at * w.q / first_)) + V { 0, 0, 3 }, R0, w.c); continue; } const float u = smooth ((w.q - first_) / (1 - first_)); const V x = old (w.at), y = old (w.at + .20f); way (x, y, w.end, w.c, u, 1.08f, 2); V e = place (bend (x, y, w.end, u)); e.z += 3 * (1 - u); s.ball (e, R0 + .5f * f, w.c); }
    }
    if (k == 3)   // open rings, as the cell has: one draws itself out into two, and the new one goes on
    {
        const V o { -9.0f, 9.0f }, m { 8.4f, -8.4f }, l { -7.2f, -3.6f }, r { 4.0f, 7.4f }, up { -1.0f, -9.6f }, on_ { 9.4f, 1.4f }; const V bl { -7.4f, -8.4f }, br { 8.8f, 7.0f }; const float qa = smooth (a), qb = smooth (b), size = 2.75f; way (o, { 0, 0 }, m, ink_, 1, 1.05f, 2); way ({ -5.6f, 5.6f }, { -6.4f, 2.0f }, l, lit_, 1, 1.05f, 2); way ({ -5.6f, 5.6f }, { -1.6f, 7.2f }, r, lit_, 1, 1.05f, 2); way (l, bl, up, lit_, qa, 1.05f, 2); way (r, br, on_, lit_, qb, 1.05f, 2); s.draw();
        const auto group = [&] (std::vector<std::pair<V, float>> all_, C c) { std::vector<P> z; for (auto& q : all_) z.push_back (s.at (place (q.first))); for (size_t i = 0; i < z.size(); ++i) { const float e = size * juce::jmin (1.0f, all_[i].second * 5); g.setColour (juce::Colours::black); g.fillEllipse (R (2 * e, 2 * e).withCentre (z[i])); if (i > 0 && z[i].getDistanceFrom (z[0]) < 2.1f * size) { Path w; w.startNewSubPath (z[0]); w.lineTo (z[i]); g.strokePath (w, St (size * 1.3f)); } } p.line (outline ([&] (float x, float y) { float v = 0; for (size_t i = 0; i < z.size(); ++i) { const float e = size * juce::jmin (1.0f, all_[i].second * 5); v += e * e / juce::jmax (.1f, (x - z[i].x) * (x - z[i].x) + (y - z[i].y) * (y - z[i].y)); } return v * v; }, 14, 104), c, .98f); };
        group ({ { o, 1.0f } }, ink_); group ({ { m, 1.0f } }, ink_); if (qa > .01f) group ({ { l, 1.0f }, { bend (l, bl, up, qa), a } }, lit_); else group ({ { l, 1.0f } }, lit_); if (qb > .01f) group ({ { r, 1.0f }, { bend (r, br, on_, qb), b } }, lit_); else group ({ { r, 1.0f } }, lit_);
    }
    if (k == 4)   // it comes as a helix; its two strands go their own ways, and those divide
    {
        const auto lean = [&] (V v) { return rz (rx (ry (v, rock), .12f), .74f); }; constexpr float r = 2.9f, low = 12.8f, top = -2.6f; const V ends[] { { 6.4f, -8.8f, 1 }, { -6.4f, -8.8f, -1 } }; const auto strand = [&] (float y, float side) { const float w = pi * 2.3f * (y - top) / (low - top) + pi / 2 + side * pi; return V { r * std::sin (w), y, r * std::cos (w) }; };
        for (int i = 0; i < 7; ++i) { const float y = top + .2f + (low - top - .9f) * (float) i / 6; const V x = strand (y, 0), z = strand (y, 1), m = (x + z) * .5f; s.seg (lean (x), lean (m + (x - m) * .24f), ink_, .72f, .6f); s.seg (lean (z), lean (m + (z - m) * .24f), lit_, .72f, .6f); }
        for (int side : { 0, 1 }) { const C c = side ? lit_ : ink_; s.curve ([&] (float u) { return lean (strand (low + (top - low) * u, (float) side)); }, 44, [&] (float) { return c; }, 1.08f); const V x = strand (top, (float) side); s.curve ([&] (float u) { return lean (bend (x, { x.x, top - 3.4f, 0 }, ends[side], u)); }, 22, [&] (float) { return c; }, 1.08f, 0, 1, .3f); s.ball (lean (ends[side]), R0, c); }
        const auto part = [&] (V x, V y, V z, float q, C c) { if (q < .015f) return; const float u = smooth (q); const V e = bend (x, y, z, u); const float gone = std::hypot (e.x - x.x, e.y - x.y); s.curve ([&] (float v) { return lean (bend (x, y, z, v)); }, 24, [&] (float) { return c; }, 1.05f, 0, u, 2); if (gone < 6) s.seg (lean (x), lean (e), c, 2.0f * R0 / p.w * (1 - gone / 6), 0); s.ball (lean (e), R0 * (.85f + .15f * u), c); }; part (ends[1], { -4.8f, -12.0f }, { -.2f, -12.6f, 0 }, a, lit_); part (ends[0], { 10.4f, -7.6f }, { 11.0f, -2.6f, 0 }, b, lit_);
    }
    if (k == 5)
    {
        Twist t; t.half = 12.0f; t.turns = 1.15f; t.spin = .55f + rock * 1.5f + .35f * f; for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 54, [&] (float) { return ink_; }, 1.08f); const auto pick = [&] (std::initializer_list<int> x, std::initializer_list<int> y, std::initializer_list<int> z, int i) { const auto has = [i] (std::initializer_list<int> l) { return std::find (l.begin(), l.end(), i) != l.end() ? 1.0f : 0.0f; }; return cl (p.three (has (x), has (y), has (z), .05 * i)); };
        for (int i = 0; i < 6; ++i) { const float u = -1 + 2 * ((float) i + .5f) / 6, z = pick ({ 1, 4 }, { 0, 3 }, { 2, 5 }, i); const V x = t.on (u, 0), y = t.on (u, 1), m = (x + y) * .5f; const C c = ink_.interpolatedWith (juce::Colours::black, .22f).interpolatedWith (lit_, z); const float open = .24f * (1 - z); s.seg (x, m + (x - m) * open, c, .78f + .15f * z, .7f); s.seg (y, m + (y - m) * open, c, .78f + .15f * z, .7f); if (z > .05f) { s.ball (x, 1.9f * z + .7f * f * z, lit_); s.ball (y, 1.9f * z + .7f * f * z, lit_); } }
    }
    if (k == 6)   // the first stays as it is, white; the copy comes out of it, and is not the same
    {
        struct Copy { float off, turns, r, half; C c; float al; }; const float qa = p.go (0, 0, .9), qb = smooth (b); const Copy copies[] { { -3.5f - 2.1f * qb, 1.12f, 3.2f - .5f * qb, 11.2f, ink_, 1 }, { 3.5f - 3.5f * qb, 1.12f + .85f * qa, 3.2f - .7f * cl (qa), 11.2f - 1.4f * qa, lit_, 1 }, { -5.6f + 11.4f * qb, .70f + .4f * (1 - qb), 3.0f * qb, 11.2f - 2.6f * qb, blue, qb } };
        for (const auto& c : copies) { if (c.al < .03f) continue; Twist t; t.r = c.r; t.half = c.half; t.turns = c.turns; t.spin = .55f + rock * 1.5f; t.middle = rz ({ c.off, 0, c.al < .98f ? -4.0f * (1 - c.al) : 0 }, t.lean); for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 50, [&] (float) { return c.c; }, 1.0f); for (int j = 0; j < 5; ++j) { const float u = -.8f + .4f * (float) j; s.seg (t.on (u, 0), t.on (u, 1), c.c.interpolatedWith (juce::Colours::black, .35f), .62f, .5f); } }
    }
    if (k == 7)
    {
        Twist t; t.half = 12.4f; t.r = 3.4f; t.turns = 1.5f; t.spin = .75f + rock * 1.2f; for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 60, [&] (float) { return ink_; }, 1.0f); for (int i = 0; i < 7; ++i) { const float u = -1 + 2 * ((float) i + .5f) / 7; const V x = t.on (u, 0), y = t.on (u, 1); s.seg (x, y, ink_.interpolatedWith (juce::Colours::black, .42f), .62f, .5f); }
        const V l0 { -3.0f, 2.2f, 4 }, l { -9.6f, -4.4f, 4 }, r0 { 3.0f, -1.6f, 4 }, r { 9.6f, 5.0f, 4 }; way (l0, { -5.0f, -2.4f, 4 }, l, lit_, 1, 1.12f, 0); way (r0, { 5.0f, 3.0f, 4 }, r, lit_, 1, 1.12f, 0); for (const V& v : { l0, r0 }) s.ball (place (v), 1.25f, lit_); s.ball (place (l), R0, lit_); s.ball (place (r), R0, lit_); divide (l, { -9.8f, -8.6f, 4 }, { -4.6f, -10.6f, 4 }, a, lit_, R0); divide (r, { 9.6f, 9.0f, 4 }, { 4.0f, 10.4f, 4 }, b, lit_, R0);
    }
    if (k == 8)   // two, three, four, on the slant
    {
        const float qa = smooth (a), qb = smooth (b); const auto mix3 = [&] (V x, V y, V z) { return x + (y - x) * qa + (z - y) * qb; }; const V c[] { mix3 ({ -4.5f, 3.9f }, { -5.6f, 5.0f }, { -6.6f, 5.0f }), mix3 ({ 4.5f, -3.9f }, { 5.6f, 4.2f }, { 5.2f, 6.4f }), mix3 ({ 4.5f, -3.9f }, { .4f, -5.8f }, { -5.0f, -6.4f }), mix3 ({ 4.5f, -3.9f }, { .4f, -5.8f }, { 6.6f, -5.0f }) }; const float r[] { 5.5f - .6f * qa - .5f * qb, 5.5f - .6f * qa - .5f * qb, (4.9f - .5f * qb) * juce::jmin (1.0f, qa * 3), 4.4f * juce::jmin (1.0f, qb * 3) }; const C own[] { ink_, lit_, blue, lit_ }; const float al[] { 1, 1, qa, qb };
        p.line (outline ([&] (float x, float y) { float v = 0; for (int i = 0; i < 4; ++i) { if (al[i] < .02f) continue; const float q = (x - c[i].x) * (x - c[i].x) + (y - c[i].y) * (y - c[i].y); v += r[i] * r[i] / juce::jmax (.2f, q); } return v * v; }, 14, 96), ink_, .92f); s.deep = 3; for (int i = 0; i < 4; ++i) { if (al[i] < .3f) continue; Twist t; const float z = r[i] / 5.5f; t.half = 3.9f * z; t.r = 1.9f * z; t.turns = 1.0f; t.spin = .55f + rock * 2; t.middle = { c[i].x, c[i].y, 0 }; for (int side : { 0, 1 }) s.curve ([&] (float u) { return t.on (2 * u - 1, (float) side); }, 30, [&] (float) { return own[i]; }, .66f, 0, 1, 2); for (int j = 0; j < 3; ++j) { const float u = -.66f + .66f * (float) j; s.seg (t.on (u, 0), t.on (u, 1), own[i].interpolatedWith (juce::Colours::black, .35f), .48f, 0); } s.draw(); }
    }
    if (k == 9)   // helixes out of one corner: the copy swings out of the first, and goes its own way
    {
        const float qa = smooth (a), qb = smooth (b); struct Arm { float lean; C c; float al; }; const Arm arms[] { { .50f - .02f * qb, ink_, 1 }, { 1.07f, lit_, 1 }, { 1.07f + .53f * qa, lit_, qa }, { .50f - .53f * qb, lit_, qb } }; const V corner { -10.4f, 10.4f, 0 }; int n = 0;
        for (const auto& w : arms) { ++n; if (w.al < .03f) continue; const float len = 21.5f * (.80f + .20f * w.al), back_ = -5.0f * (1 - w.al); const auto on_ = [&, n] (float u, float side) { const float an = pi * 1.9f * u + .4f + (float) n * .5f + rock * 1.4f + side * pi, r = 2.75f * smooth (u * 2.6f + .10f); return rz (rx ({ r * std::sin (an), -len * u, r * std::cos (an) }, 0), w.lean) + corner + V { 0, 0, back_ }; }; for (int side : { 0, 1 }) s.curve ([&] (float u) { return on_ (u, (float) side); }, 54, [&] (float) { return w.c; }, 1.12f); for (int i = 0; i < 5; ++i) { const float u = .30f + .165f * (float) i; s.seg (on_ (u, 0), on_ (u, 1), w.c.interpolatedWith (juce::Colours::black, .32f), .72f, .5f); } }
    }
    s.draw();
}
inline void any (const Pen& p, int number) { if (number < 789) icon (p, number - 769); else if (number < 804) draw59 (p, number - 789); else draw60 (p, number - 806); }
inline void gifs (const juce::File& dir, const S& only)
{
    Host h; h.bands (3); pump (300); auto& e = *h.e; const R part (640, 0, 360, 54); constexpr float k = 2.5f; const auto bar = e.createComponentSnapshot (part.toNearestInt(), true, k); auto* save = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Save preset"; }); auto* gear = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Settings"; }); const P gc = mid (*gear), sv = mid (*save); const float step = gc.x - sv.x; const P sc = sv.translated (-step, 0); const C lit = triad::stitch::menuLit (stitch::accent());
    for (int i = 0; i < icons60; ++i)
    {
        const S number (806 + i); if (only.isNotEmpty() && ! only.contains (number)) continue; const int W_ = 900, H_ = 590; constexpr float head = 104;
        mock27::gif (dir, number + " " + names60[i], W_, H_, [&] (G& g, d u)
        {
            const d t = u * secs; g.fillAll (juce::Colours::black); const P from (700, 46); const P at = along (t, { { 0, from }, { .25, from }, { wakes, sc.translated (3, 5) }, { leaves, sc.translated (3, 5) }, { leaves + .8, from } }); const float on = ez (t, wakes - .15, wakes + .15) * (1 - ez (t, leaves + .1, leaves + .45));
            { g.setFont (stitch::body (19.0f, true)); g.setColour (W (.55f)); g.drawText ("You liked", R (36, 0, 200, head), juce::Justification::centredLeft, false); float x = 190; for (int j : from60[i]) { { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (2.9f).translated (x, head * .5f)); any ({ g, t, W (.92f), lit, on, 1.5f }, j); } g.setFont (stitch::body (19.0f, true)); g.setColour (W (.92f)); g.drawText (S (j), R (x + 46, 0, 60, head), juce::Justification::centredLeft, false); x += 160; } g.setColour (W (.14f)); g.fillRect (R (0, head - 1, (float) W_, 1)); }
            { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (-part.getX(), 0).scaled (k).translated (0, head)); g.setImageResamplingQuality (G::highResamplingQuality); g.setOpacity (1.0f); g.drawImage (bar, part); { G::ScopedSaveState q (g); g.addTransform (juce::AffineTransform::scale (.86f + .06f * on).translated (sc.x, sc.y)); draw60 ({ g, t, W (.80f + .2f * on), lit, on }, i); } hand (g, at, t, { first, second }); }
            { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (10.5f).translated (W_ * .5f, 412)); draw60 ({ g, t, W (.95f), lit, on, 1.35f }, i); }
        }, 1.0f, 25, secs);
    }
}
}
