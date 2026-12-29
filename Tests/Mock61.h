#pragma once
// 816 to 823 (29 December 2026, 16:37): Mutate's menu with its film. The icon is 770. Three screens in one room, as in Learn's film, and the view turns slowly from left to right and back: the new way (each number shows it differently),
// the LFO as Learn has it, its wave changing, and a couple of effects, their knobs moving. Each new way sends its light to the other two, and they change.
#include "Mock60.h"
#include "../Source/LearnFilm.h"
namespace m61 { namespace triad { namespace stitch = ::triad::stitch; namespace learnFilm { constexpr double length = 11.2; } } 
#include "../Source/LearnFilm.cpp"
}
namespace mock61
{
using namespace mock60; namespace L = m61::triad::learnFilm; using L::Camera; using Flat = L::Pen;
constexpr double len = 13.0, steps[] { 1.0, 4.4, 7.4, 10.2 }, stepLong = 1.25; constexpr float filmWide = 300, filmHigh = 276; const C back61 (0xff101014);
inline float at61 (d t, d a, d b) { const d q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (q * q * (3 - 2 * q)); }
inline P mixP (P a, P b, float q) { return a + (b - a) * q; }
inline P bent (P a, P b, P c, float u) { return a * ((1 - u) * (1 - u)) + b * (2 * u * (1 - u)) + c * (u * u); }
inline float shape61 (int k, d u) { u -= std::floor (u); switch (k & 3) { case 1: return (float) (u < .5 ? (u < .25 ? .95 : .30) : (u < .75 ? .70 : .08)); case 2: return .5f + .42f * std::sin (tau * 2 * (float) u - 1.2f); case 3: return (float) (1 - std::abs (2 * std::fmod (3 * u, 1.0) - 1)) * (float) (.35 + .6 * u); default: return L::wave (u); } }
// The first screen: a world that goes on and on. n: how many new ways there have been; every four steps it looks the same again.
struct Way
{
    G& g; const Camera& c; float n, a, flash; d t; C lamp; P focus { 0, 0 }; struct Node { int i; P at; float q; float z = 13; }; std::vector<Node> nodes; float hotZ = 14; static R room() { return { 26, 52, 248, 198 }; }
    P flat (P w) const { return room().getCentre() + w - focus; }
    float edge (P w) const { const P f = flat (w); const R r = room(); const auto s = [] (float x) { x = juce::jlimit (0.0f, 1.0f, x / 26.0f); return x * x * (3 - 2 * x); }; return s (f.x - r.getX()) * s (r.getRight() - f.x) * s (f.y - r.getY()) * s (r.getBottom() - f.y); }
    C on (C k, float e) const { return back61.interpolatedWith (k, juce::jlimit (0.0f, 1.0f, e)).withMultipliedAlpha (a * juce::jlimit (0.0f, 1.0f, e * 5)); }
    float grown (int i) const { return smooth (n - (float) (i - 1)); }
    static C paper() { return C (0xffe9e9ee); }
    void curve (std::function<P (float)> f, float q, std::function<C (float)> k, float w, float z = 9, int m = 26) const { if (q < .01f) return; const Camera low = c.at (.5f), up = c.at (z); for (int pass = 0; pass < 2; ++pass) { const Flat pen { g, pass ? up : low }; P x = f (0); for (int i = 1; i <= m; ++i) { const float u = q * (float) i / (float) m; const P y = f (u); const float e = edge ((x + y) * .5f); if (e > .01f) { Path s; s.startNewSubPath (flat (x)); s.lineTo (flat (y)); pen.stroke (s, pass ? on (k (u), e) : on (juce::Colours::black, .75f * e), pass ? w : w * 1.5f); } x = y; } } }
    void way (P x, P y, P z, float q, C k, float w = 5.2f, float up = 9) const { curve ([&] (float u) { return bent (x, y, z, u); }, q, [k] (float) { return k; }, w, up); }
    void dot (P w, float r, C k, float z = 14) const { const float e = edge (w); if (e < .01f || r < .3f) return; Flat { g, c.at (.5f) }.dot (flat (w), 2.5f * r, on (juce::Colours::black, .7f * e)); Flat { g, c.at (z) }.dot (flat (w), 2 * r, on (k, e)); }
    // One out of another: they hang together until they are apart.
    void part (P x, P y, P z, float q, C k, float r, float w = 5.2f) const { if (q < .01f) return; way (x, y, z, q, k, w); const P e = bent (x, y, z, q); const float gone = e.getDistanceFrom (x); if (gone < 2.8f * r) { const Flat pen { g, c.at (14) }; const float ed = edge (x); if (ed > .01f) pen.line (flat (x), flat (e), on (k, ed), 2 * r * (1 - gone / (2.8f * r))); } dot (e, r * (.7f + .3f * q), k); }
    juce::AffineTransform lies (P w, float half, float z) const { const Camera k = c.at (z); const P f = flat (w), x = k.to (f + P (-half, -half)), y = k.to (f + P (half, -half)), v = k.to (f + P (-half, half)); return juce::AffineTransform::fromTargetPoints (P (0, 0), x, P (2 * half, 0), y, P (0, 2 * half), v); }
    // A small card with something on it (its content is drawn in a square of 2 * half).
    void card (P w, float half, C k, float lit_, std::function<void (float alpha)> content, float z = 13) const { const float e = juce::jlimit (0.0f, 1.0f, (edge (w) - .45f) * 1.9f); if (e < .02f || half < 2) return; const R r = R (2 * half, 2 * half).withCentre (flat (w)); { const Flat pen { g, c.at (z < 20 ? .5f : z - 8) }; pen.rect (r.expanded (2.5f), C (0xff000000).withAlpha (.6f * e * a), half * .5f); } const Flat pen { g, c.at (z) }; pen.rect (r, on (C (0xff060608), e), half * .42f); pen.frame (r.reduced (1), half * .40f, on (k, e), 2.1f + 1.4f * lit_ * flash); G::ScopedSaveState s (g); g.addTransform (lies (w, half, z)); content (e * a); }
};
inline const char* const effects61[] { "Filter", "Delay", "Distortion", "Reverb" };
inline const char* const names61[] { "New ways off a corner branch", "Tree whose ends divide", "Only the newest is purple", "The way that turns off", "From effect to effect", "From wave to wave", "From knob to knob", "Helix with new ways" };
inline const int from61[] { 802, 801, 807, 808, 807, 807, 807, 770 };
inline float turned61 (int i) { const float v[] { .22f, .80f, .45f, .95f }; return v[((i % 4) + 4) % 4]; }
// Gives back where the newest one is.
inline P newWay (Way& w, int kind)
{
    const int now = (int) std::floor (w.n + 1e-4f); const float fr = w.n - (float) now; const C white_ = Way::paper(), lit_ = w.lamp, blue = w.lamp.interpolatedWith (C (0xff7cc4ec), .6f); const auto side = [] (int i) { return (i & 1) ? -1.0f : 1.0f; }; const float puff = 1 + .28f * w.flash; P newest;
    const auto look = [&] (std::function<P (int)> f) { w.focus = mixP (f (now), f (now + 1), fr); };
    if (kind == 0)   // 802, going on: branches to both sides of one long way, and their ends divide
    {
        const P D (50, -36), across (.584f, .811f); look ([&] (int i) { return D * (float) i + D * .15f; }); const auto main_ = [&] (float s) { return D * s; }; w.curve ([&] (float u) { return main_ (w.n - 4 + 4.75f * u); }, 1, [&] (float) { return white_; }, 5.6f, 9, 44); w.dot (main_ (w.n + .75f), 9, white_);
        for (int i = now - 4; i <= now + 1; ++i) { const P b0 = D * ((float) i - .55f), e = b0 + D * .42f + across * (side (i) * 52), e2 = e + D * .62f + across * (side (i) * 6); w.way (b0, b0 + D * .52f, e, w.grown (i), lit_); if (w.grown (i) > .01f) { const P z = bent (b0, b0 + D * .52f, e, w.grown (i)); w.dot (z, 8.6f * (i == now + 1 || i == now ? puff : 1.0f), lit_); w.nodes.push_back ({ i, z, w.grown (i) }); if (i <= now) newest = z; } w.part (e, e + D * .30f + across * (side (i) * 14), e2, w.grown (i + 1), i + 1 >= now ? blue : lit_, 7.4f); if (i == now + 1 && fr > .5f) newest = e; }
    }
    if (kind == 1)   // 801, going up
    {
        const P D (0, -50); const auto tip = [&] (int i) { return D * (float) i + P (side (i) * 9, 0); }; look ([&] (int i) { return D * (float) i + P (0, 44); });
        for (int i = now - 4; i <= now + 1; ++i) { const float q = w.grown (i), s = side (i); const P x = tip (i - 1), z = tip (i), e = x + P (s * 74, -34); if (q < .01f) continue; w.way (x, x + D * .5f, z, q, white_, 5.8f); w.way (x, x + P (s * 20, -32), e, q, lit_); const P z1 = bent (x, x + P (s * 20, -32), e, q); const float q2 = w.grown (i + 1); w.dot (z1 + P (0, 9) * q2, 10 - 2.2f * q2, lit_); w.part (z1 + P (0, 9) * q2, z1 + P (s * 6, -6), z1 + P (s * 5, -14), q2, blue, 7.6f, 1); if (i == now + 1 || i == now) w.dot (mixP (bent (x, x + D * .5f, z, q), z, i == now ? 1.0f : 0.0f), i == now && fr > .02f ? 4.0f : 9.4f * puff, white_); w.nodes.push_back ({ i, z1 + P (0, 9) * q2, q }); newest = z1; }
    }
    if (kind == 2 || kind == 3)
    {
        if (kind == 2)   // 807: the newest divides in two, one of them goes on
        {
            const auto node = [&] (int i) { return P (62.0f * (float) i, side (i) * 20); }; const auto other = [&] (int i) { return P (62.0f * (float) i + 4, -side (i) * 58); }; look ([&] (int i) { return P (62.0f * (float) i - 26, 0); });
            for (int i = now - 4; i <= now + 1; ++i) { const float q = w.grown (i), next = w.grown (i + 1); if (q < .01f) continue; const C k = lit_.interpolatedWith (white_, next); const P x = node (i - 1); for (const P z : { other (i), node (i) }) { const P m = x + P (34, (z.y - x.y) * .18f); w.way (x, m, z, q, k); const P e = bent (x, m, z, q); const float gone = e.getDistanceFrom (x); if (gone < 24) { const Flat pen { w.g, w.c.at (14) }; const float ed = w.edge (x); if (ed > .01f) pen.line (w.flat (x), w.flat (e), w.on (k, ed), 18 * (1 - gone / 24)); } w.dot (e, (z == node (i) ? 9.0f - 3.6f * next : 8.0f) * (next < .5f ? puff : 1.0f), k); } newest = bent (x, x + P (34, (node (i).y - x.y) * .18f), node (i), q); }
        }
        else   // 808: it leaves the old way; soon it is the old way itself
        {
            const P dirs[] { P (.970f, .243f), P (.777f, -.629f) }; const auto dir = [&] (int i) { return dirs[i & 1]; }; const auto starts = [&] (int i) { P z; if (i >= 0) for (int j = 0; j < i; ++j) z += dir (j) * 66; else for (int j = i; j < 0; ++j) z -= dir (j) * 66; return z; }; look ([&] (int i) { return starts (i) + P (26, -6); });
            for (int i = now - 4; i <= now + 1; ++i) { const float q = w.grown (i), next = w.grown (i + 1); if (q < .01f) continue; const P s = starts (i), b0 = s - dir (i - 1) * 16, e = s + dir (i) * (96 + 70 * next); const C k = lit_.interpolatedWith (white_.interpolatedWith (back61, .35f), next); w.way (b0, s + dir (i - 1) * 8, e, q, k, 6.0f, i > now - 1 ? 11.0f : 8.0f); const P z = bent (b0, s + dir (i - 1) * 8, e, q); w.dot (z, 9.2f * (next < .3f ? puff : 1.0f), k); w.nodes.push_back ({ i, z, q }); newest = z; }
        }
    }
    if (kind >= 4 && kind <= 6)   // cards: what it was, and what it became
    {
        const auto node = [&] (int i) { return P (78.0f * (float) i, side (i) * 26); }; look ([&] (int i) { return P (78.0f * (float) i - 30, 0); }); const auto four = [] (int i) { return ((i % 4) + 4) % 4; };
        for (int i = now - 3; i <= now + 1; ++i) { const float q = w.grown (i); if (q < .01f) continue; const P x = node (i - 1), z = node (i), m = x + P (44, 0), o = x + P (58, side (i - 1) * 44); const float next = w.grown (i + 1); w.way (x, x + P (30, side (i - 1) * 6), o, q, white_.interpolatedWith (back61, .52f), 4.2f); w.dot (bent (x, x + P (30, side (i - 1) * 6), o, q), 5.2f, white_.interpolatedWith (back61, .45f)); w.way (x, m, z, q, lit_.interpolatedWith (white_, next), 5.4f); }
        for (int i = now - 3; i <= now + 1; ++i)
        {
            const float q = w.grown (i), next = w.grown (i + 1); if (q < .02f) continue; const P x = node (i - 1), z = bent (x, x + P (44, 0), node (i), q); const C k = lit_.interpolatedWith (white_, next); const float half = (23.0f + 2.0f * (1 - next)) * (.72f + .28f * q) * (next < .5f ? 1 + .06f * w.flash : 1.0f); newest = z;
            w.card (z, half, k, 1 - next, [&] (float al) { auto& g = w.g; const float s = 2 * half; const C ink_ = k.withMultipliedAlpha (al);
                if (kind == 4) { const auto draw = [&] (int j, float v) { if (v > .02f) ink::effectIcon() (g, R (s * .66f, s * .66f).withCentre ({ s * .5f, s * .5f }), effects61[four (j)], ink_.withMultipliedAlpha (v)); }; const float v = juce::jlimit (0.0f, 1.0f, q * 2.2f - .9f); draw (i - 1, 1 - v); draw (i, v); }
                if (kind == 5) { Path y; for (int j = 0; j <= 60; ++j) { const float u = (float) j / 60 * .998f, h = shape61 (four (i - 1), u) + (shape61 (four (i), u) - shape61 (four (i - 1), u)) * q; const P e (s * (.17f + .66f * u), s * (.74f - .48f * h)); if (j) y.lineTo (e); else y.startNewSubPath (e); } g.setColour (ink_); g.strokePath (y, St (2.9f, St::curved, St::rounded)); const float u = (float) (w.t * .35 - std::floor (w.t * .35)) * .998f, h = shape61 (four (i - 1), u) + (shape61 (four (i), u) - shape61 (four (i - 1), u)) * q; g.setColour (juce::Colours::white.withAlpha (al)); g.fillEllipse (R (6, 6).withCentre ({ s * (.17f + .66f * u), s * (.74f - .48f * h) })); }
                if (kind == 6) { const float v = turned61 (i - 1) + (turned61 (i) - turned61 (i - 1)) * q, th = -2.35f + 4.7f * v, r = s * .30f; const P m (s * .5f, s * .53f); Path a0, a1; a0.addCentredArc (m.x, m.y, r, r, 0, -2.35f, 2.35f, true); a1.addCentredArc (m.x, m.y, r, r, 0, -2.35f, th, true); g.setColour (juce::Colours::white.withAlpha (.22f * al)); g.strokePath (a0, St (3.4f, St::curved, St::rounded)); g.setColour (ink_); g.strokePath (a1, St (3.4f, St::curved, St::rounded)); const P e (std::sin (th), -std::cos (th)); Path h; h.startNewSubPath (m + e * (r * .10f)); h.lineTo (m + e * (r * .62f)); g.strokePath (h, St (3.4f, St::curved, St::rounded)); }
            });
        }
    }
    if (kind == 7)   // 770, going on; the new ways leave it at its purple pairs
    {
        const P D (52, -24), along_ = D / D.getDistanceFromOrigin(), across (-along_.y, along_.x); const float one_ = D.getDistanceFromOrigin(), wave_ = one_ * 2; look ([&] (int i) { return D * (float) i; }); const auto strand = [&] (float s, int k) { const float an = tau * s / wave_ + (float) k * pi; return std::pair<P, float> { along_ * s + across * (27.0f * std::sin (an)), 13.0f * std::cos (an) }; };
        const float from = (w.n - 3.2f) * one_, to_ = (w.n + 3.2f) * one_; struct Bit { float z; std::function<void()> f; }; std::vector<Bit> bits; const auto seg = [&] (P x, P y, float z, C k, float wd) { bits.push_back ({ z, [&w, x, y, z, k, wd] { const float e = w.edge ((x + y) * .5f); if (e < .01f) return; const Flat pen { w.g, w.c.at (12 + z) }; Path s; s.startNewSubPath (w.flat (x)); s.lineTo (w.flat (y)); { Path cut; St (wd + 4.4f, St::curved, St::butt).createStrokedPath (cut, s); pen.fill (cut, w.on (back61, e)); } pen.stroke (s, w.on (back61.interpolatedWith (k, .46f + .54f * juce::jlimit (0.0f, 1.0f, .5f + z / 14)), e), wd); } }); };
        constexpr int m = 120; for (int k : { 0, 1 }) for (int j = 0; j < m; ++j) { const float s0 = from + (to_ - from) * (float) j / m, s1 = from + (to_ - from) * (float) (j + 1) / m; const auto x = strand (s0, k), y = strand (s1, k); seg (x.first, y.first, (x.second + y.second) * .5f, white_, 5.4f); }
        const float pairs_ = one_ / 3; for (int j = (int) std::floor (from / pairs_); j <= (int) (to_ / pairs_); ++j) { const auto x = strand ((float) j * pairs_, 0), y = strand ((float) j * pairs_, 1); const int i = (int) std::floor ((float) j / 3.0f + .01f); const bool hot = j - i * 3 == 1; const float q = hot ? w.grown (i + 1) : 0.0f; const P mid_ = (x.first + y.first) * .5f; const C k = white_.interpolatedWith (back61, .25f).interpolatedWith (lit_, q); if (x.first.getDistanceFrom (y.first) > 6) { seg (x.first, mid_ + (x.first - mid_) * (.22f * (1 - q)), x.second * .6f, k, 3.8f); seg (y.first, mid_ + (y.first - mid_) * (.22f * (1 - q)), y.second * .6f, k, 3.8f); } }
        std::stable_sort (bits.begin(), bits.end(), [] (const Bit& x, const Bit& y) { return x.z < y.z; }); for (auto& q : bits) q.f();
        for (int i = now - 3; i <= now + 1; ++i) { const float q = w.grown (i); if (q < .01f) continue; const float s = ((float) (i - 1) * 3 + 1) * pairs_; const auto x = strand (s, 0), y = strand (s, 1); const float sd = side (i); const P b0 = (x.first - along_ * s).getDotProduct (across) * sd > 0 ? x.first : y.first, e = b0 + along_ * 34 + across * (sd * 46), e2 = e + along_ * 34 + across * (sd * 4); w.way (b0, b0 + across * (sd * 30), e, q, lit_, 5.0f, 22); const P z = bent (b0, b0 + across * (sd * 30), e, q); w.dot (b0, 5.6f, lit_, 24); w.dot (z, 8.4f * (i >= now ? puff : 1.0f), lit_, 24); w.part (e, e + along_ * 20 + across * (sd * 12), e2, w.grown (i + 1), lit_, 6.4f, 4.6f); newest = z; }
    }
    return newest;
}
inline void film (G& g, P topLeft, d t, C lamp, int kind, float scale)
{
    G::ScopedSaveState all_ (g); g.addTransform (juce::AffineTransform::scale (scale).translated (topLeft.x, topLeft.y)); t = std::fmod (t, len); const auto away = [&] (d a, d b) { return at61 (t, a, b); };
    const float apart = away (2.7, 3.9) * (1 - away (11.9, 12.9)), inB = away (3.1, 4.2) * (1 - away (11.7, 12.5)), inC = away (5.5, 6.6) * (1 - away (11.8, 12.6)); const float yaw = -.42f * (float) std::cos (2 * juce::MathConstants<d>::pi * t / len);
    float n = 0, flash = 0; for (d s : steps) { n += at61 (t, s, s + stepLong); if (const d q = t - s - .75; q > 0) flash = juce::jmax (flash, (float) std::exp (-q * 2.6)); }
    const auto camera = [&] (float px, float py, float ps, float z) { Camera c; c.yaw = yaw; c.pitch = .15f; c.s = .97f; c.ps = ps; c.px = px; c.py = py; c.z0 = z; c.set(); return c; }; const auto mix = [] (float a, float b, float q) { return a + (b - a) * q; };
    const Camera A = camera (mix (150, 90, apart), mix (138, 74, apart), mix (1, .60f, apart), -30 * apart), B = camera (mix (340, 224, inB), mix (104, 116, inB), .54f, mix (150, 40, inB)), D = camera (mix (90, 100, inC), mix (340, 212, inC), .52f, mix (150, 66, inC)); g.reduceClipRegion (-30, -14, 366, 304);
    // The first: the new way
    L::slab (g, A, 1); { const Flat p { g, A }; L::window (p, 1); p.rect (Way::room().expanded (0, 2), back61, 8); } Way w { g, A, n, 1, flash, t, lamp }; const P hot = newWay (w, kind); const P spot = A.at (14).to (w.flat (hot));
    { const float e = w.edge (hot); if (flash > .02f && e > .1f) { const float q = 1 - flash, r = (16 + 46 * q) * (1 - .4f * apart); g.setGradientFill ({ lamp.withAlpha (.40f * flash * e), spot, lamp.withAlpha (0.0f), spot.translated (r * 1.5f, 0), true }); g.fillEllipse (R (3 * r, 3 * r).withCentre (spot)); g.setColour (lamp.withAlpha (.8f * flash * e)); g.drawEllipse (R (2 * r, 2 * r).withCentre (spot), 2.0f * flash + .3f); } }
    const auto shadow = [&] (const Camera& c, float a) { g.setColour (juce::Colours::black.withAlpha (.45f * a)); g.fillPath (L::outline (c.at (-12), L::win.expanded (3), 14)); };
    // The second: the LFO, as Learn shows it; what it draws changes
    float shapeAt = 0; for (int i = 1; i < 4; ++i) shapeAt += at61 (t, steps[i] + 1.15, steps[i] + 1.75); const int was = (int) std::floor (shapeAt + 1e-4f); const float sf = shapeAt - (float) was; const d phase = juce::jmax (0.0, t - 3.4) / 3.2; const auto val = [&] (d u) { return shape61 (was, u) + (shape61 (was + 1, u) - shape61 (was, u)) * sf; }; const float v = val (phase); float hit = 0, hitC = 0; for (int i = 1; i < 4; ++i) { if (const d q = t - steps[i] - 1.2; q > 0) hit = juce::jmax (hit, (float) std::exp (-q * 2.4)); if (i > 1) if (const d q = t - steps[i] - 1.45; q > 0) hitC = juce::jmax (hitC, (float) std::exp (-q * 2.4)); }
    if (inB > .01f)
    {
        const float a = juce::jmin (1.0f, inB * 1.4f); shadow (B, a); L::slab (g, B, a); const Flat p { g, B }; L::window (p, a); const R r = L::lfoScreen, in = r.reduced (9, 11); const auto onW = [&] (d u) { return P (in.getX() + in.getWidth() * (float) u, in.getBottom() - in.getHeight() * val (juce::jmin (.9999, u))); }; p.rect (r, W (.055f * a), 7); for (int i = 0; i <= 8; ++i) p.rect ({ in.getX() + in.getWidth() * (float) i / 8 - .5f, r.getY() + 4, 1, r.getHeight() - 8 }, W ((i % 4 == 0 ? .13f : .06f) * a)); const C ink_ = lamp.interpolatedWith (juce::Colours::white, .5f * hit);
        Path y; for (int i = 0; i <= 200; ++i) { const P q = onW (i / 200.0); if (i) y.lineTo (q); else y.startNewSubPath (q); } Path f (y); f.lineTo (in.getRight(), r.getBottom() - 3); f.lineTo (in.getX(), r.getBottom() - 3); f.closeSubPath(); p.fill (f, lamp.withMultipliedAlpha ((.17f + .25f * hit) * a)); p.stroke (y, ink_.withMultipliedAlpha (a), 2.6f); p.line ({ 150, 181 }, { 150, 193 }, lamp.withMultipliedAlpha (.7f * a), 1.8f); L::knob (p, { 150, 217 }, 19, v, 1, lamp, a); p.text ("LFO 1", { 36, 217 }, 16, W (.8f * a)); p.text (S (juce::roundToInt (v * 100)) + "%", { 264, 217 }, 16, lamp.withMultipliedAlpha (a), true);
        const float h = 34 * away (4.0, 4.7) * (1 - away (11.5, 12.0)); if (h > .4f) { const Camera top = B.at (h); constexpr int m = 110; P low[m + 1], up[m + 1]; float yy[m + 1]; for (int i = 0; i <= m; ++i) { const P q = onW ((d) i / m); yy[i] = q.y; low[i] = B.to (q); up[i] = top.to (q); } for (int k = 0; k < m; ++k) { const int i = yaw > 0 ? m - 1 - k : k; Path s; s.startNewSubPath (low[i]); s.lineTo (low[i + 1]); s.lineTo (up[i + 1]); s.lineTo (up[i]); s.closeSubPath(); g.setColour (lamp.interpolatedWith (juce::Colours::black, .42f + .26f * juce::jlimit (-1.0f, 1.0f, (yy[i + 1] - yy[i]) * .225f)).withMultipliedAlpha (.88f * a)); g.fillPath (s); g.strokePath (s, St (.5f)); } Path e; e.startNewSubPath (up[0]); for (int i = 1; i <= m; ++i) e.lineTo (up[i]); g.setColour (lamp.brighter (.35f + .8f * hit).withMultipliedAlpha (a)); g.strokePath (e, St (2.1f, St::curved, St::rounded)); const P z = top.to (onW (phase - std::floor (phase))); g.setColour (lamp.withMultipliedAlpha (.35f * a)); g.fillEllipse (R (15, 15).withCentre (z)); g.setColour (W (a)); g.fillEllipse (R (7.5f, 7.5f).withCentre (z)); }
    }
    // The third: two effects; their knobs move, and one becomes another
    if (inC > .01f)
    {
        const float a = juce::jmin (1.0f, inC * 1.4f); shadow (D, a); L::slab (g, D, a); const Flat p { g, D }; L::window (p, a); const float k1 = at61 (t, steps[2] + 1.4, steps[2] + 2.2), k2 = at61 (t, steps[3] + 1.4, steps[3] + 2.2); const auto to_ = [&] (float x, float y, float z) { return x + (y - x) * k1 + (z - y) * k2; };
        for (int e = 0; e < 2; ++e)
        {
            const R r (28 + 124.0f * (float) e, 54, 120, 194); p.rect (r, W ((.05f + .05f * hitC) * a), 9); p.frame (r.reduced (.6f), 9, W (.13f * a).interpolatedWith (lamp.withMultipliedAlpha (a), .7f * hitC), 1.2f); const P m (r.getCentreX(), r.getY() + 40); const auto pic = [&] (const char* type, float al, float big) { if (al < .02f) return; const float half = 25 * big; const P x = D.to (m + P (-half, -half)), y = D.to (m + P (half, -half)), z = D.to (m + P (-half, half)); G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::fromTargetPoints (P (0, 0), x, P (50, 0), y, P (0, 50), z)); ink::effectIcon() (g, R (0, 0, 50, 50), type, W (.95f).interpolatedWith (lamp, .8f * hitC).withMultipliedAlpha (al * a)); };
            const char* const first_ = e ? "Delay" : "Filter"; const char* const then = e ? "Reverb" : "Filter"; if (e == 0) pic (first_, 1, 1 + .12f * hitC); else { pic (first_, 1 - k1, 1 - .3f * k1); pic (then, k1, .7f + .3f * k1 + .12f * hitC); } const S word = e && k1 > .5f ? then : first_; const auto fo = stitch::body (14.5f, true); p.text (word, { m.x - juce::GlyphArrangement::getStringWidth (fo, word) * .5f, r.getY() + 80 }, 14.5f, W (.85f * a));
            const float wob = .035f * (float) std::sin (t * 2.6 + e * 2); const float vals[] { e ? to_ (.30f, .74f, .42f) + wob : .12f + .76f * v, e ? to_ (.62f, .20f, .88f) - wob : to_ (.66f, .28f, .84f) + wob, to_ (.45f, .85f, .22f), to_ (.18f, .55f, .70f) }; const bool byLfo = e == 0; for (int k = 0; k < 4; ++k) L::knob (p, { r.getX() + (k % 2 ? 87.0f : 33.0f), r.getY() + (k < 2 ? 114.0f : 162.0f) }, 17, vals[k] + (k >= 2 && e ? .06f * (float) std::sin (t * 1.7 + k) : 0), byLfo && k == 0 ? 1.0f : juce::jmin (1.0f, hitC * 1.2f), lamp, a);
        }
    }
    // The light that goes from the new way to the others
    const auto fly = [&] (P from, P to_, d s, d lasts, float a) { const d q = (t - s) / lasts; if (q <= 0 || q >= 1.12 || a < .1f) return; for (int i = 11; i >= 0; --i) { const float u = juce::jlimit (0.0f, 1.0f, (float) (q - i * .022)), e = u * u * (3 - 2 * u); const P z = bent (from, { (from.x + to_.x) * .5f, juce::jmin (from.y, to_.y) - 34 }, to_, e); const float r = 5.0f * (1 - .07f * (float) i), al = a * (i == 0 ? 1.0f : .30f * (1 - (float) i / 12)) * (float) juce::jlimit (0.0, 1.0, (1.12 - q) * 6); if (i == 0) { g.setGradientFill ({ lamp.withAlpha (.5f * al), z, lamp.withAlpha (0.0f), z.translated (15, 0), true }); g.fillEllipse (R (30, 30).withCentre (z)); } g.setColour ((i == 0 ? juce::Colours::white : lamp).withAlpha (al)); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); } };
    for (int i = 1; i < 4; ++i) { const P x = spot; fly (x, B.at (20).to ({ 150, 110 }), steps[i] + .72, .52, inB); if (i > 1) fly (x, D.at (4).to ({ 150, 150 }), steps[i] + .86, .60, inC); }
}
struct Menu61 final : juce::Component
{
    Sliders three; double now = 0; int kind = 0; bool time = true, volume = false; static constexpr int wide_ = 612, high_ = 322;
    Menu61() { setSize (wide_, high_); three.setSize (232, 3 * Sliders::each + 2); addAndMakeVisible (three); three.setTopLeftPosition (0, 54); }
    void paint (G& g) override
    {
        g.setFont (stitch::light (23.0f)); g.setColour (W (.96f)); g.drawText ("Mutate preset", 0, 10, 240, 30, juce::Justification::centredLeft, false); g.setColour (W (.12f)); g.fillRect (0, 230, 232, 1); const C lamp = triad::stitch::menuLit (stitch::accent()); int y = 244; for (const auto& [word, is] : { std::pair { "Triad Time as well", time }, std::pair { "Triad Volume as well", volume } }) { g.setFont (stitch::body (13.0f, true)); g.setColour (W (.94f)); g.drawText (word, 0, y, 180, 28, juce::Justification::centredLeft, false); g.setColour (is ? lamp : W (.45f)); g.drawText (is ? "On" : "Off", 172, y, 60, 28, juce::Justification::centredRight, false); y += 28; }
        film (g, { 262, 4 }, now, lamp, kind, 1.14f);
    }
};
struct Icon61 final : juce::Component { void paint (G& g) override { g.addTransform (juce::AffineTransform::scale (.92f).translated ((float) getWidth() * .5f, (float) getHeight() * .5f)); icon ({ g, 0, W (.95f), triad::stitch::menuLit (stitch::accent()), 0 }, 1); } };
inline void gifs (const juce::File& dir, const S& only)
{
    Host h; h.bands (3); pump (300); auto& e = *h.e; auto* save = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Save preset"; }); auto* gear = one<juce::Button> (e, [] (juce::Button& b) { return b.getName() == "Settings"; }); const P sc = mid (*save); const float step = mid (*gear).x - sc.x; const P me = sc.translated (-step, 0); Icon61 b; e.addAndMakeVisible (b); b.setBounds (R (step - 2, 40).withCentre (me).toNearestInt()); b.toFront (false);
    for (int i = 0; i < 8; ++i)
    {
        const S number (816 + i); if (only.isNotEmpty() && ! only.contains (number)) continue; auto body = std::make_shared<Menu61>(); body->kind = i; ink::Sheet s; s.small = s.edge = true; s.body = body; s.bodySize = { Menu61::wide_, Menu61::high_ }; ink::show (std::move (s), e, [] (int) {}, false, e.getLocalArea (&b, b.getLocalBounds().withTrimmedBottom (4))); pump (400); ink::settle(); const R box = ink::sheetBounds(); const R view (box.getX() - 14, -50, box.getWidth() + 26, box.getBottom() + 62);
        { Film m (dir, number + " " + names61[i], view, 900, { 20, 900 }); m.before = [&] { body->now = m.t(); body->repaint(); }; m.over = [&] (G& g, d t) { g.setFont (stitch::body (13.0f, true)); g.setColour (W (.55f)); const float y = -25; g.drawText ("You liked", R (view.getX() + 18, y - 20, 80, 40), juce::Justification::centredLeft, false); { G::ScopedSaveState q (g); const d u = std::fmod (t * .8, secs); g.addTransform (juce::AffineTransform::scale (1.45f).translated (view.getX() + 108, y)); any ({ g, u, W (.92f), triad::stitch::menuLit (stitch::accent()), ez (u, .8, 1.1) * (1 - ez (u, leaves + .1, leaves + .45)), 1.5f }, from61[i]); } g.setFont (stitch::body (13.0f, true)); g.setColour (W (.92f)); g.drawText (S (from61[i]), R (view.getX() + 134, y - 20, 60, 40), juce::Justification::centredLeft, false); g.setColour (W (.14f)); g.fillRect (R (view.getX(), -1, view.getWidth(), 1)); }; m.hold (len); }
        ink::close(); pump (400);
    }
}
}
