#pragma once
// 769 to 788 (29 December 2026, 15:17): twenty icons for "Mutate preset", between Save and Settings on the top bar, each its own GIF: the real bar with the icon in its place, and the icon large under it.
// The mouse comes, the icon wakes up; two clicks, two mutations; it leaves, and it is as it was.
#include "Mock57.h"
namespace mock58
{
using namespace mock57; using d = double; constexpr float pi = juce::MathConstants<float>::pi, tau = 2 * pi; using St = juce::PathStrokeType;
constexpr d secs = 5.2, wakes = .95, first = 1.55, second = 2.95, leaves = 4.15;
inline float cl (d v) { return (float) juce::jlimit (0.0, 1.0, v); }
inline float spring (d t) { return t <= 0 ? 0.0f : t >= 1 ? 1.0f : (float) (1 - std::exp (-6.5 * t) * std::cos (9.5 * t) * (1 - t)); }   // a little past it and back
struct Pen
{
    G& g; d t; C ink, lit; float on; float w = 1.75f;                     // t: the film's time; on: the mouse is there (0..1)
    d since (int k) const { return t - (k == 0 ? first : second); }         // seconds since the first, the second click
    float go (int k, d late = 0, d over = .75) const { const float away = ez (t, leaves + .15, leaves + .75); return spring ((since (k) - late) / over) * (1 - away); }
    float flash (d late = 0) const { float v = 0; for (int k = 0; k < 2; ++k) if (const d s = since (k) - late; s > 0) v = juce::jmax (v, (float) std::exp (-s * 3.2)); return v; }
    float three (float a, float b, float c, d late = 0) const { const float x = go (0, late), y = go (1, late); return a + (b - a) * x + (c - b) * y; }   // as it came, after one, after two
    d run() const { return (t - wakes) * on; }
    C mix (float q) const { return ink.interpolatedWith (lit, juce::jlimit (0.0f, 1.0f, q)); }
    void line (const Path& p, C c, float k = 1) const { g.setColour (c); g.strokePath (p, St (w * k, St::curved, St::rounded)); }
    void line (P a, P b, C c, float k = 1) const { Path p; p.startNewSubPath (a); p.lineTo (b); line (p, c, k); }
    void dot (P c, float r, C k) const { g.setColour (k); g.fillEllipse (R (2 * r, 2 * r).withCentre (c)); }
    void ring (P c, float r, C k, float m = 1) const { g.setColour (k); g.drawEllipse (R (2 * r, 2 * r).withCentre (c), w * m); }
    void glow (P c, float r, C k, float a) const { if (a < .01f) return; g.setGradientFill (juce::ColourGradient (k.withAlpha (a), c, k.withAlpha (0.0f), c.translated (r, 0), true)); g.fillEllipse (R (2 * r, 2 * r).withCentre (c)); }
    void hollow (const Path& p, C c, float k = 1) const { g.setColour (juce::Colours::black); g.fillPath (p); line (p, c, k); }
};
inline P pol (float r, float a) { return { r * std::sin (a), -r * std::cos (a) }; }
inline Path polar (std::function<float (float)> r, int n = 120) { Path p; for (int i = 0; i < n; ++i) { const float a = tau * (float) i / (float) n; const P z = pol (r (a), a); if (i) p.lineTo (z); else p.startNewSubPath (z); } p.closeSubPath(); return p; }
// The outline where f is 1, on a fine grid (cells that part).
inline Path outline (std::function<float (float, float)> f, float half = 12, int n = 72)
{
    Path p; std::vector<float> v ((size_t) ((n + 1) * (n + 1))); const auto at = [&] (int i) { return -half + 2 * half * (float) i / (float) n; }; for (int y = 0; y <= n; ++y) for (int x = 0; x <= n; ++x) v[(size_t) (y * (n + 1) + x)] = f (at (x), at (y)) - 1;
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x)
    {
        const float c[] { v[(size_t) (y * (n + 1) + x)], v[(size_t) (y * (n + 1) + x + 1)], v[(size_t) ((y + 1) * (n + 1) + x + 1)], v[(size_t) ((y + 1) * (n + 1) + x)] }; const P q[] { { at (x), at (y) }, { at (x + 1), at (y) }, { at (x + 1), at (y + 1) }, { at (x), at (y + 1) } }; P cut[4]; int m = 0;
        for (int k = 0; k < 4; ++k) { const int j = (k + 1) % 4; if ((c[k] > 0) != (c[j] > 0) && m < 4) cut[m++] = q[k] + (q[j] - q[k]) * (c[k] / (c[k] - c[j])); } for (int k = 0; k + 1 < m; k += 2) { p.startNewSubPath (cut[k]); p.lineTo (cut[k + 1]); }
    }
    return p;
}
inline const char* const names[] { "DNA turning", "DNA with new pairs", "A cell that divides", "One shape into another", "A living drop", "Butterfly", "New branches", "Wave that changes", "Three faders", "Knob with its versions",
                                   "Molecule", "Chromosome", "A copy that is different", "The three hills", "Round and new", "Flask", "Gene strip", "Spikes that grow", "Six facets", "A ball of lines" };
inline void icon (const Pen& p, int k)
{
    auto& g = p.g; const float f = p.flash(); const d run = p.run();
    if (k == 0 || k == 1)   // DNA
    {
        G::ScopedSaveState s (g); if (k == 1) g.addTransform (juce::AffineTransform::rotation (.62f)); const float turns = p.three (.62f, .86f, .70f), spin = (float) run * 1.5f + p.three (0, 2.2f, 4.9f), half = k == 0 ? 10.5f : 11.5f, wide_ = k == 0 ? 6.0f : 5.4f;
        const auto at = [&] (float y, int side) { return P (wide_ * std::sin (tau * turns * (y / (2 * half)) + spin + (side ? pi : 0)), y); }; const auto near_ = [&] (float y, int side) { return .5f + .5f * std::cos (tau * turns * (y / (2 * half)) + spin + (side ? pi : 0)); };
        constexpr int rungs = 6; const int hot[] { 2, 4 }; for (int i = 0; i < rungs; ++i)
        {
            const float y = -half + 2 * half * ((float) i + .5f) / rungs; float z = 0; if (i == hot[0]) z = p.go (0); if (i == hot[1]) z = juce::jmax (z, p.go (1)); if (k == 1) { if (i == 1) z = juce::jmax (z, p.go (0, .12)); if (i == 5) z = juce::jmax (z, p.go (1, .12)); } const P a = at (y, 0), b = at (y, 1); const float jump = 1 + .45f * z * f;
            if (k == 0) p.line (a * jump, P (b.x * jump, b.y), p.mix (z).withMultipliedAlpha (.55f + .45f * z), .8f); else { const P m = (a + b) * .5f; p.line (a, m + (a - m) * .22f, p.ink.withAlpha (.75f), .8f); p.line (b, m + (b - m) * .22f, p.mix (z).withMultipliedAlpha (.75f + .25f * z), .8f); if (z > .02f) p.dot (b, 1.9f * z * jump, p.lit); }
        }
        for (int part = 0; part < 2; ++part) for (int side = 0; side < 2; ++side) for (int i = 0; i < 40; ++i) { const float y0 = -half + 2 * half * (float) i / 40, y1 = -half + 2 * half * (float) (i + 1) / 40, n = near_ ((y0 + y1) * .5f, side); if ((n > .5f) != (part == 1)) continue; p.line (at (y0, side), at (y1, side), p.ink.withMultipliedAlpha (.42f + .58f * n), .85f + .35f * n); }
    }
    if (k == 2)   // a cell: one, two, three
    {
        const float a = p.go (0), b = p.go (1), breathe = .35f * (float) std::sin (run * 5) * p.on; const P c[] { P (-5.4f * a, 3.0f * b) , P (5.4f * a, 3.0f * b), P (5.4f * a * (1 - b), -6.2f * b) }; const float r[] { 8.2f - 3.3f * a - .4f * b + breathe, 8.2f - 3.3f * a - .4f * b - breathe, b > .01f ? 4.5f * juce::jmin (1.0f, b) : 0.0f };
        p.line (outline ([&] (float x, float y) { float v = 0; for (int i = 0; i < 3; ++i) { const float q = (x - c[i].x) * (x - c[i].x) + (y - c[i].y) * (y - c[i].y); v += r[i] * r[i] / juce::jmax (.2f, q) * (i == 1 ? a : 1); } return v * v; }), p.ink);
        p.dot (c[0], 2.5f - .8f * a, p.ink.withAlpha (.9f)); if (a > .02f) { p.glow (c[1], 7, p.lit, .5f * f); p.dot (c[1], 2.5f - .8f * a, p.lit); } if (b > .02f) p.dot (c[2], 1.7f * juce::jmin (1.0f, b), p.lit.interpolatedWith (C (0xff7cc4ec), .55f));
    }
    if (k == 3)   // circle, square, triangle: the one before stays as dots
    {
        const float a = p.go (0), b = p.go (1), turn = .10f * (float) std::sin (run * 3) * p.on; const auto poly = [] (float t_, int n, float r) { const float s = tau / (float) n, q = std::fmod (t_ + 4 * tau, s) - s * .5f; return r * std::cos (s * .5f) / std::cos (q); };
        const auto round_ = [] (float) { return 8.6f; }; const auto square = [&] (float t_) { return juce::jmin (10.4f, poly (t_ + pi / 4, 4, 11.8f)); }; const auto tri = [&] (float t_) { return juce::jmin (11.6f, poly (t_ - pi + pi / 3, 3, 13.4f)); }; juce::ignoreUnused (round_);
        const auto shape = [&] (float x, float y) { return [&, x, y] (float t_) { const float u = 8.6f + (square (t_ + turn) - 8.6f) * x; return u + (tri (t_ + turn) - u) * y; }; }; const auto dotted = [&] (const Path& q, float al) { if (al < .02f) return; const float dash[] { .01f, 3.0f }; Path o; St (p.w * .8f, St::curved, St::rounded).createDashedStroke (o, q, dash, 2); g.setColour (p.ink.withAlpha (al)); g.fillPath (o); };
        dotted (polar (shape (0, 0)), .5f * cl (a) * (1 - cl (b))); dotted (polar (shape (1, 0)), .5f * cl (b)); G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (0, 1.8f * cl (b))); p.line (polar (shape (a, b), 180), p.mix (juce::jmax (cl (a) * .0f, f)).interpolatedWith (p.lit, juce::jmax (cl (a), cl (b)) * .85f));
    }
    if (k == 4)   // a drop that lives
    {
        const float a1 = p.three (.6f, 1.9f, .8f), a2 = p.three (.4f, .7f, 2.3f), a3 = p.three (.2f, 1.2f, .7f), u = (float) run * 1.8f; const auto r = [&] (float t_) { return 8.0f + (.35f + .5f * p.on) * std::sin (2 * t_ + u) + a1 * std::sin (3 * t_ - .8f * u + .4f) * .9f + a2 * std::sin (2 * t_ + 1.1f) + a3 * std::sin (5 * t_ + .6f * u); };
        p.glow ({ 0, 0 }, 9, p.lit, .25f + .5f * f); const P c (1.8f * std::sin (u * .9f) * p.on + p.three (0, 2.2f, -2.0f), p.three (0, -1.6f, 1.8f)); p.dot (c, p.three (2.6f, 3.1f, 2.4f) + .7f * f, p.lit); p.line (polar (r, 160), p.ink);
    }
    if (k == 5)   // butterfly
    {
        const float flap = 1 - .55f * (.5f - .5f * std::cos ((float) run * 9)) * p.on - .25f * f, tail = p.three (0, 1, .35f), point = p.three (0, .35f, 1); for (int s : { -1, 1 })
        {
            G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale ((float) s * flap, 1)); Path up; up.startNewSubPath (.6f, -1.5f); up.cubicTo (2.5f, -9 - 1.5f * point, 9 + 1.5f * point, -11.5f, 10.4f + .6f * point, -8 - 1.6f * point); up.cubicTo (11.2f, -3.5f + 1.5f * point, 6.5f, 0, .6f, .6f); up.closeSubPath(); Path low; low.startNewSubPath (.6f, .6f); low.cubicTo (5, .5f, 9.2f, 2.5f, 8.2f, 6.4f); low.cubicTo (7.8f + tail, 8.2f + 2.5f * tail, 5.6f + tail, 9.6f + 2.2f * tail, 4.2f, 8.6f - 1.4f * tail); low.cubicTo (2.2f, 7, 1, 4.5f, .6f, .6f); low.closeSubPath();
            g.setColour (p.lit.withAlpha (.10f + .32f * cl (p.go (0)) + .3f * f)); g.fillPath (up); g.setColour (p.lit.withAlpha (.42f * cl (p.go (1)))); g.fillPath (low); p.line (up, p.ink, .9f); p.line (low, p.ink, .9f); p.dot ({ 7.0f, -6.2f }, 1.2f + .5f * cl (p.go (0)), p.mix (cl (p.go (0))));
        }
        p.line ({ 0, -4 }, { 0, 6.5f }, p.ink, 1.15f); for (int s : { -1, 1 }) { Path q; q.startNewSubPath (0, -4); q.quadraticTo ((float) s * 1.2f, -7.5f, (float) s * 3.2f, -9); p.line (q, p.ink, .65f); }
    }
    if (k == 6)   // branches that were not there
    {
        const float a = cl (p.go (0)), b = cl (p.go (1)), sway = .5f * (float) std::sin (run * 3.4) * p.on; const auto grow = [&] (P from, P bend, P to, float q, C c, float dotR) { if (q < .01f) return; Path w; w.startNewSubPath (from); for (int i = 1; i <= 24; ++i) { const float u = q * (float) i / 24; w.lineTo (from * ((1 - u) * (1 - u)) + bend * (2 * u * (1 - u)) + to * (u * u)); } p.line (w, c); p.dot (w.getCurrentPosition(), dotR * (.5f + .5f * q), c); };
        grow ({ 0, 10 }, { sway * .5f, 2 }, { sway - 2.6f, -9 }, 1, p.ink.withMultipliedAlpha (1 - .3f * a), 2.0f); grow ({ .1f, 5.5f }, { .3f, .6f }, { 7.0f + sway, -1.6f }, 1, p.ink.withMultipliedAlpha (1 - .3f * a), 2.0f); grow ({ .1f, 3.0f }, { -.8f, -1.2f }, { -8.6f + sway, -2.6f }, a, p.lit.interpolatedWith (p.ink, .5f * b), 2.0f + .9f * f * (1 - b)); grow ({ -.9f, -2.2f }, { -.4f, -5.6f }, { 4.8f + sway, -9.2f }, b, p.lit, 2.0f + .9f * f * b); p.dot ({ 0, 10 }, 1.7f, p.ink);
    }
    if (k == 7)   // sine, saw, steps
    {
        const float a = p.go (0), b = p.go (1), move = (float) run * .35f; Path w; const auto v = [&] (float u) { const float q = u + move, fr = q - std::floor (q), sine = std::sin (tau * q), saw = 1.7f * (.5f - fr) * juce::jmin (1.0f, fr * 14) , step = (fr < .25f ? .9f : fr < .5f ? -.35f : fr < .75f ? .35f : -.9f); return sine + (saw - sine) * a + (step - saw) * b; }; for (int i = 0; i <= 160; ++i) { const float u = (float) i / 160; const P z (-11 + 22 * (float) i / 160, -7.4f * v (u)); if (i) w.lineTo (z); else w.startNewSubPath (z); }
        p.line (w, p.mix (juce::jmax (f, .9f * juce::jmax (cl (a), cl (b))))); for (int i : { 1, 3 }) { const float u = (float) i / 4; const P z (-11 + 22 * (float) i / 4, -7.4f * v (u)); p.dot (z, 2.4f + .8f * f, juce::Colours::black); p.dot (z, 1.7f + .7f * f, p.ink); }
    }
    if (k == 8)   // three faders, each a little elsewhere
    {
        const float at[3][3] { { 3.5f, -1.5f, -4.6f }, { -4, -4, 2.6f }, { .5f, 5.2f, 5.2f } }; for (int i = 0; i < 3; ++i) { const float x = -7.4f + 7.4f * (float) i, y = p.three (at[i][0], at[i][1], at[i][2], .06 * i) + .5f * (float) std::sin (run * 5 + i * 2) * p.on, was = p.since (1) > 0 ? at[i][1] : at[i][0], moved = std::abs (y - was) > .8f ? 1.0f : 0.0f; p.line ({ x, -10 }, { x, 10 }, p.ink.withAlpha (.38f), .85f); const float away = 1 - ez (p.t, leaves, leaves + .5); if (moved > 0) { p.line ({ x, was }, { x, y }, p.lit.withAlpha (.85f * away), 1.1f); p.line ({ x - 2.6f, was }, { x + 2.6f, was }, p.ink.withAlpha (.35f * away), .8f); } g.setColour (juce::Colours::black); const R cap = R (6.6f, 4.2f).withCentre ({ x, y }); g.fillRoundedRectangle (cap.expanded (.9f), 2); g.setColour (p.mix (moved * away)); g.drawRoundedRectangle (cap, 1.5f, p.w * .9f); }
    }
    if (k == 9)   // a knob and where else it could stand
    {
        const float now = p.three (-.9f, .55f, 1.75f) + .10f * (float) std::sin (run * 5) * p.on; for (int i = 0; i < 5; ++i) { const float a = -1.9f + .95f * (float) i, z = juce::jmax (p.on * .5f, f); p.line (pol (9.6f, a), pol (11.4f, a), p.lit.withAlpha (juce::jlimit (0.0f, 1.0f, .25f + z)), .9f); } Path arc; arc.addCentredArc (0, 0, 6.8f, 6.8f, 0, -.9f, now, true); p.ring ({ 0, 0 }, 6.8f, p.ink); if (std::abs (now + .9f) > .15f) p.line (arc, p.lit, 1.15f); for (int i = 3; i > 0; --i) { const float back = now - (float) i * .34f * f; p.line (pol (1.5f, back), pol (4.6f, back), p.lit.withAlpha (.5f * f / (float) i)); } p.line (pol (1.0f, now), pol (4.8f, now), p.ink, 1.15f);
    }
    if (k == 10)   // six atoms, one becomes another
    {
        const float turn = p.three (0, pi / 3, 2 * pi / 3) + .12f * (float) std::sin (run * 2.6) * p.on, a = cl (p.go (0)), b = cl (p.go (1)); std::array<P, 6> z; for (int i = 0; i < 6; ++i) z[(size_t) i] = pol (8.2f + (i == 1 ? 1.9f * a : i == 4 ? 1.9f * b : 0), turn + tau * (float) i / 6); for (int i = 0; i < 6; ++i) p.line (z[(size_t) i], z[(size_t) ((i + 1) % 6)], p.ink.withAlpha (.8f), .85f); const auto twice = [&] (int i, float q) { if (q < .02f) return; const P x = z[(size_t) i] * .70f, y = z[(size_t) ((i + 1) % 6)] * .70f, m = (x + y) * .5f; p.line (m + (x - m) * q, m + (y - m) * q, p.lit, .85f); }; twice (1, a); twice (4, b);
        for (int i = 0; i < 6; ++i) { const float q = i == 1 ? a : i == 4 ? b : 0; if (q > 0) p.glow (z[(size_t) i], 6, p.lit, .5f * f * q); p.dot (z[(size_t) i], 2.0f + 1.0f * q, p.mix (q)); }
    }
    if (k == 11)   // chromosome: its arms change their ends
    {
        const float a = cl (p.go (0)), b = cl (p.go (1)), wob = .7f * (float) std::sin (run * 4) * p.on, wide_ = 7.0f + .6f * f; Path arms; std::array<P, 4> ends { P (-6.6f - wob, -7.8f), P (6.6f + wob, -7.8f), P (6.0f - wob, 7.8f), P (-6.0f + wob, 7.8f) }; for (int i : { 0, 1 }) { arms.startNewSubPath (ends[(size_t) i]); arms.quadraticTo ({ 0, 0 }, ends[(size_t) (i + 2)]); }
        Path rim; St (wide_ - 1.4f, St::curved, St::rounded).createStrokedPath (rim, arms, {}, 6.0f); g.setColour (p.ink); g.strokePath (arms, St (wide_ + p.w * .1f, St::curved, St::rounded)); g.setColour (juce::Colours::black); g.strokePath (arms, St (wide_ - 2.0f * p.w * .92f, St::curved, St::rounded)); for (int i = 0; i < 4; ++i) { const float q = i == 1 || i == 3 ? a : b; if (q < .02f) continue; const P e = ends[(size_t) i], in = e * (1 - .46f * q); g.setColour (p.lit); Path w; w.startNewSubPath (e); w.lineTo (in); g.strokePath (w, St (wide_ - 2.0f * p.w * .92f - 1.0f, St::curved, St::rounded)); }
    }
    if (k == 12)   // the preset, and a copy that is not quite the same
    {
        const float a = p.go (0), b = p.go (1); const auto card = [&] (P c, float al, C line_, int kind) { if (al < .02f) return; const R r = R (13.0f, 14.5f).withCentre (c); g.setColour (juce::Colours::black); g.fillRoundedRectangle (r.expanded (1.1f), 3.8f); g.setColour (line_.withMultipliedAlpha (al)); g.drawRoundedRectangle (r, 2.8f, p.w * .92f); Path w; for (int i = 0; i <= 30; ++i) { const float u = (float) i / 30, v = kind == 0 ? std::sin (tau * u) : kind == 1 ? std::sin (tau * u) * .5f + std::sin (3 * tau * u) * .6f : (std::fmod (2 * u, 1.0f) < .5f ? .85f : -.85f); const P z (r.getX() + 3 + (r.getWidth() - 6) * u, c.y - 3.0f * v); if (i) w.lineTo (z); else w.startNewSubPath (z); } p.line (w, line_.withMultipliedAlpha (al), .85f); };
        const float idle = .8f * p.on * (float) std::sin (run * 3.2); card ({ -4.4f * cl (a), -2.2f * cl (a) - 1.4f * cl (b) }, 1 - .45f * cl (a) - .2f * cl (b), p.ink, 0); card ({ .5f + 3.0f * a - 3.0f * b + idle * (1 - cl (a)), .5f + 1.2f * a - .6f * b }, cl (a) * (1 - .4f * cl (b)), p.lit.interpolatedWith (p.ink, .6f * cl (b)), 1); card ({ 1.5f + 3.2f * b, 1 + 2.0f * b }, cl (b), p.lit, 2);
    }
    if (k == 13)   // Triad's three hills
    {
        const float h[3][3] { { 11, 6.5f, 14 }, { 15.5f, 18, 9 }, { 9, 13.5f, 16.5f } }; const C own[] { C (0xffa6d86a), C (0xff6fc7bd), C (0xffa38ee6) }; for (int i : { 0, 2, 1 }) { const float high = p.three (h[i][0], h[i][1], h[i][2], .07 * i) + 1.0f * (float) std::sin (run * 5 + i * 1.7) * p.on, x = -6.2f + 6.2f * (float) i, wd = 6.2f; Path q; q.startNewSubPath (x - wd, 9); q.cubicTo (x - wd * .42f, 9, x - wd * .5f, 9 - high, x, 9 - high); q.cubicTo (x + wd * .5f, 9 - high, x + wd * .42f, 9, x + wd, 9); const float z = juce::jmax (f, cl (p.go (0))); g.setGradientFill (juce::ColourGradient (own[i].withAlpha (.55f * z), 0, 9 - high, own[i].withAlpha (0.0f), 0, 9, false)); g.fillPath (q); p.line (q, p.ink.interpolatedWith (own[i], z)); }
    }
    if (k == 14)   // once round, and it is another
    {
        const float turn = tau * (p.go (0, 0, .9) + p.go (1, 0, .9)) + .25f * (float) std::sin (run * 2.8) * p.on; Path arc; arc.addCentredArc (0, 0, 9, 9, turn, .55f, tau - .25f, true); p.line (arc, p.ink); const P tip = pol (9, turn + .55f), along_ (std::cos (turn + .55f), std::sin (turn + .55f)), out = pol (1, turn + .55f); { Path q; const P head = tip - along_ * 3.2f; q.startNewSubPath (head + along_ * 3.6f + out * 3.0f); q.lineTo (head + along_ * .4f); q.lineTo (head + along_ * 3.6f - out * 3.0f); p.line (q, p.ink); }
        const float a = p.go (0), b = p.go (1); const auto r = [&] (float t_) { const float circle = 2.9f, star = 2.9f + 1.4f * std::cos (5 * t_), tri = juce::jmin (5.0f, 2.5f / std::cos (std::fmod (t_ + tau + pi, tau / 3) - pi / 3)); const float u = circle + (star - circle) * a; return u + (tri - u) * b; }; p.glow ({ 0, 0 }, 7, p.lit, .5f * f); g.setColour (p.mix (juce::jmax (cl (a), p.on * .4f))); g.fillPath (polar (r, 100));
    }
    if (k == 15)   // a flask
    {
        Path q; q.startNewSubPath (-2.8f, -10); q.lineTo (-2.8f, -3.5f); q.lineTo (-8.4f, 7.0f); q.quadraticTo (-9.4f, 10, -6.4f, 10); q.lineTo (6.4f, 10); q.quadraticTo (9.4f, 10, 8.4f, 7.0f); q.lineTo (2.8f, -3.5f); q.lineTo (2.8f, -10); { G::ScopedSaveState s (g); Path in (q); in.closeSubPath(); g.reduceClipRegion (in); const float level = p.three (4.2f, 1.6f, -.4f); Path l; l.startNewSubPath (-12, 12); for (int i = 0; i <= 40; ++i) { const float x = -12 + 24 * (float) i / 40; l.lineTo (x, level + (.5f + .5f * p.on + 1.2f * f) * std::sin (x * .7f + (float) run * 6)); } l.lineTo (12, 12); l.closeSubPath(); const C liquid = p.lit.interpolatedWith (C (0xff6fc7bd), cl (p.go (1))).interpolatedWith (p.ink, .55f * (1 - juce::jmax (cl (p.go (0)), p.on * .7f))); g.setColour (liquid.withAlpha (.8f)); g.fillPath (l); for (int i = 0; i < 5; ++i) { const d u = std::fmod (.31 * i + run * (.7 + .1 * i), 1.0); if (p.on > .1f) p.dot ({ -4.5f + 2.3f * (float) i, 9 - (9 - level) * (float) u }, .8f + .25f * (float) (i % 3), juce::Colours::black.withAlpha (.55f * p.on)); } }
        p.line (q, p.ink); p.line ({ -4.6f, -10 }, { 4.6f, -10 }, p.ink); for (int k_ = 0; k_ < 2; ++k_) for (int i = 0; i < 3; ++i) if (const d u = (p.since (k_) - .12 - .1 * i) / .8; u > 0 && u < 1) p.ring ({ (float) (-2.4 + 2.4 * i + 1.6 * std::sin (u * 5 + i)), (float) (-10.5 - 5.0 * u) }, .9f + .6f * (float) u, p.lit.withAlpha ((float) (1 - u)), .6f);
    }
    if (k == 16)   // a strip of genes
    {
        const float h[3][7] { { 4, 8.5f, 5.5f, 10, 3.5f, 7.5f, 5 }, { 4, 8.5f, 9.6f, 10, 3.5f, 3.2f, 5 }, { 9, 8.5f, 9.6f, 5.0f, 3.5f, 3.2f, 5 } }; for (int i = 0; i < 7; ++i) { const float x = -10.2f + 3.4f * (float) i, v = p.three (h[0][i], h[1][i], h[2][i], .03 * i) * (1 + .13f * p.on * (float) std::sin (run * 6 - i * .9)); float z = 0; if (! juce::exactlyEqual (h[0][i], h[1][i])) z = cl (p.go (0)); if (! juce::exactlyEqual (h[1][i], h[2][i])) z = juce::jmax (z, cl (p.go (1))); p.line ({ x, -v }, { x, v }, p.mix (z), 1.15f); }
    }
    if (k == 17)   // spikes
    {
        const float a = p.go (0), b = p.go (1), turn = (float) run * .5f; const auto r = [&] (float t_) { const float q = t_ + turn, s1 = std::pow (std::abs (std::cos (3 * q)), 7.0f), s2 = std::pow (std::abs (std::cos (5.0f * q)), 5.0f); return 7.0f + .5f * p.on * std::sin (4 * t_ + (float) run * 4) * (1 - cl (a)) + (4.4f * s1) * a * (1 - cl (b)) + (4.6f * s2 - 1.0f) * b; }; p.line (polar (r, 260), p.ink); p.dot ({ 0, 0 }, 2.3f + .8f * f, p.mix (juce::jmax (cl (a), p.on * .4f)));
    }
    if (k == 18)   // six facets round a middle, turning over
    {
        const float a = p.go (0), b = p.go (1), turn = .16f * (float) std::sin (run * 2.6) * p.on + pi / 3 * (a + b); const float hot[3][6] { { 0, 0, 0, 0, 0, 0 }, { 1, 0, 0, 1, 0, 0 }, { 1, 0, 1, 0, 1, 0 } }; for (int i = 0; i < 6; ++i) { const float q = p.three (hot[0][i], hot[1][i], hot[2][i], .05 * i), x = turn + tau * (float) i / 6, fill = juce::jlimit (0.0f, 1.0f, q); const P m = pol (1.1f + 1.2f * f * fill, x + pi / 6); Path w; w.startNewSubPath (m); w.lineTo (m + pol (9.8f, x)); w.lineTo (m + pol (9.8f, x + tau / 6)); w.closeSubPath(); if (fill > .01f) { g.setColour (p.lit.withAlpha (.85f * fill)); g.fillPath (w); } p.line (w, p.mix (fill), .72f); }
    }
    if (k == 19)   // a ball of lines; they shift
    {
        const float off[3][6] { { 0, 0, 0, 0, 0, 0 }, { 0, 3.8f, 0, -3.4f, 0, 2.6f }, { -2.8f, 0, 3.6f, -1.2f, -3.6f, 0 } }, more[3][6] { { 1, 1, 1, 1, 1, 1 }, { 1, .72f, 1, .80f, 1, 1.2f }, { 1.3f, 1, .66f, 1, .74f, 1 } }; for (int i = 0; i < 6; ++i) { const float y = -8.25f + 3.3f * (float) i, half = std::sqrt (juce::jmax (4.0f, 94.0f - y * y)), x = p.three (off[0][i], off[1][i], off[2][i], .04 * i) + p.on * .8f * (float) std::sin (run * 5 + i * 1.1), l = half * p.three (more[0][i], more[1][i], more[2][i], .04 * i), z = juce::jlimit (0.0f, 1.0f, (std::abs (p.three (off[0][i], off[1][i], off[2][i], .04 * i))) / 2.0f); p.line ({ x - l, y }, { x + l, y }, p.mix (z), 1.1f); }
    }
}
inline void gifs (const juce::File& dir, const S& only)
{
    Host h; h.bands (3); pump (300); auto& e = *h.e; const R part (640, 0, 360, 54); constexpr float k = 2.5f; const auto bar = e.createComponentSnapshot (part.toNearestInt(), true, k); auto* save = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Save preset"; }); auto* gear = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Settings"; }); const P sc = mid (*save), gc = mid (*gear); const float step = gc.x - sc.x; const C lit = triad::stitch::menuLit (stitch::accent()), black_ = bar.getPixelAt (juce::roundToInt ((sc.x - part.getX() - 60) * k), 20);
    std::cout << "save " << sc.toString() << " gear " << gc.toString() << std::endl;
    for (int i = 0; i < 20; ++i)
    {
        const S number (769 + i); if (only.isNotEmpty() && ! only.contains (number)) continue; const int W_ = 900, H_ = 470;
        mock27::gif (dir, number + " " + names[i], W_, H_, [&] (G& g, d u)
        {
            const d t = u * secs; g.fillAll (juce::Colours::black); const P at = along (t, { { 0, { 742, 40 } }, { .25, { 742, 40 } }, { wakes, sc.translated (3, 5) }, { leaves, sc.translated (3, 5) }, { leaves + .8, { 742, 40 } } }); const float on = ez (t, wakes - .15, wakes + .15) * (1 - ez (t, leaves + .1, leaves + .45));
            { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (-part.getX(), 0).scaled (k)); g.setImageResamplingQuality (G::highResamplingQuality); g.drawImage (bar, part); g.setColour (black_); g.fillRect (R (step + 6, 44).withCentre (sc.translated (0, 0))); { G::ScopedSaveState q (g); g.reduceClipRegion (R (step - 2, 44).withCentre (sc.translated (-step, 0)).toNearestInt()); g.addTransform (juce::AffineTransform::translation (-step, 0)); g.drawImage (bar, part); }
              { G::ScopedSaveState q (g); g.addTransform (juce::AffineTransform::scale (.86f + .06f * on).translated (sc.x, sc.y)); icon ({ g, t, W (.80f + .2f * on), lit, on }, i); } hand (g, at, t, { first, second }); }
            { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (9.5f).translated (W_ * .5f, 305)); icon ({ g, t, W (.95f), lit, on, 1.35f }, i); }
        }, 1.0f, 25, secs);
    }
}
}
