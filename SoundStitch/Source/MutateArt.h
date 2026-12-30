#pragma once
#include "Ui.h"
#include <cmath>
#include <map>

// What MUTATE's drawings are made of (0.29.0): the helix (770, Thomas's pick of 29 December 2026), and the small things its lights and its menu share.
namespace ss::mutate { namespace stitch = ss::ui; inline juce::Colour soundLight (int side) { const auto& q = ss::ui::soundColours(); return ss::ui::menuLit (side == 0 ? q.a : side == 1 ? q.b : q.c); } }   // Sound A, Sound B, after both
namespace ss::mutate::art
{
using G = juce::Graphics; using P = juce::Point<float>; using R = juce::Rectangle<float>; using Path = juce::Path; using C = juce::Colour; using S = juce::String; using St = juce::PathStrokeType; using d = double;
constexpr float pi = juce::MathConstants<float>::pi, tau = 2 * pi;
inline C W (float a) { return stitch::paper().withAlpha (juce::jlimit (0.0f, 1.0f, a)); }
inline float eased (d t, d a, d b) { const d q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (q * q * (3 - 2 * q)); }
inline float smooth (float x) { x = juce::jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }
inline P bent (P a, P b, P c, float u) { return a * ((1 - u) * (1 - u)) + b * (2 * u * (1 - u)) + c * (u * u); }
inline void dot (G& g, P z, float r, C k, float al) { g.setColour (k.withAlpha (juce::jlimit (0.0f, 1.0f, al))); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); }
inline float ez (double t, double a, double b) { const float q = (float) juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return q * q * (3 - 2 * q); }
// ---- The icon: a click makes the helix turn on, a dot of its strands changes. ----
constexpr d secs = 5.2, wakes = .95, first = 1.55, second = 2.95, leaves = 4.15;
inline float cl (d v) { return (float) juce::jlimit (0.0, 1.0, v); }
inline float spring (d t) { return t <= 0 ? 0.0f : t >= 1 ? 1.0f : (float) (1 - std::exp (-6.5 * t) * std::cos (9.5 * t) * (1 - t)); }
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
inline void helixIcon (const Pen& p)
{
    auto& g = p.g; const float f = p.flash(); const d run = p.run();
   
        G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (.62f)); const float turns = p.three (.62f, .86f, .70f), spin = (float) run * 1.5f + p.three (0, 2.2f, 4.9f), half = 11.5f, wide_ = 5.4f;
        const auto at = [&] (float y, int side) { return P (wide_ * std::sin (tau * turns * (y / (2 * half)) + spin + (side ? pi : 0)), y); }; const auto near_ = [&] (float y, int side) { return .5f + .5f * std::cos (tau * turns * (y / (2 * half)) + spin + (side ? pi : 0)); };
        constexpr int rungs = 6; const int hot[] { 2, 4 }; for (int i = 0; i < rungs; ++i)
        {
            const float y = -half + 2 * half * ((float) i + .5f) / rungs; float z = 0; if (i == hot[0]) z = p.go (0); if (i == hot[1]) z = juce::jmax (z, p.go (1)); { if (i == 1) z = juce::jmax (z, p.go (0, .12)); if (i == 5) z = juce::jmax (z, p.go (1, .12)); } const P a = at (y, 0), b = at (y, 1); const float jump = 1 + .45f * z * f;
            { const P m = (a + b) * .5f; p.line (a, m + (a - m) * .22f, p.ink.withAlpha (.75f), .8f); p.line (b, m + (b - m) * .22f, p.mix (z).withMultipliedAlpha (.75f + .25f * z), .8f); if (z > .02f) p.dot (b, 1.9f * z * jump, p.lit); }
        }
        for (int part = 0; part < 2; ++part) for (int side = 0; side < 2; ++side) for (int i = 0; i < 40; ++i) { const float y0 = -half + 2 * half * (float) i / 40, y1 = -half + 2 * half * (float) (i + 1) / 40, n = near_ ((y0 + y1) * .5f, side); if ((n > .5f) != (part == 1)) continue; p.line (at (y0, side), at (y1, side), p.ink.withMultipliedAlpha (.42f + .58f * n), .85f + .35f * n); }
}
// ---- The same, large, in space (behind the menu, and in its corner) ----
struct V { float x = 0, y = 0, z = 0; V operator+ (V o) const { return { x + o.x, y + o.y, z + o.z }; } V operator- (V o) const { return { x - o.x, y - o.y, z - o.z }; } V operator* (float k) const { return { x * k, y * k, z * k }; } };
inline V rz (V v, float a) { const float c = std::cos (a), s = std::sin (a); return { v.x * c - v.y * s, v.x * s + v.y * c, v.z }; }
inline C solid (C c) { return juce::Colours::black.overlaidWith (c); }
struct Space
{
    const Pen& p; float deep = 7; bool flat = false;   // flat: the light of 770 (near is bright, far is dim, nothing shines)
    std::vector<std::pair<float, std::function<void()>>> bits {};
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
inline void bigHelix (G& g, P centre, float scale, float spin, float light, C lamp, float al)
{
    g.beginTransparencyLayer (al); { G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (scale).translated (centre.x, centre.y)); Pen p { g, 0, W (.95f), lamp, 1, 1.45f }; Space s { p }; s.flat = true; constexpr float half = 12.4f, wide_ = 5.4f, lean = .62f, turns = .86f; const C white_ = solid (W (.95f));
      const auto on = [&] (float u, int side) { const float a = tau * turns * .5f * u + spin + (side ? pi : 0); return rz ({ wide_ * std::sin (a), half * u, wide_ * std::cos (a) }, lean); }; for (int side : { 0, 1 }) s.curve ([&] (float u) { return on (2 * u - 1, side); }, 70, [&] (float) { return white_; }, 1.0f, 0, 1, 2);
      for (int i = 0; i < 7; ++i) { const float u = -1 + 2 * ((float) i + .5f) / 7; const V a = on (u, 0), b = on (u, 1), m = (a + b) * .5f; const bool hot = i == 1 || i == 3 || i == 4 || i == 6; s.seg (a, m + (a - m) * .22f, white_.withMultipliedAlpha (.75f), .75f, 0); s.seg (b, m + (b - m) * .22f, hot ? solid (lamp) : white_.withMultipliedAlpha (.75f), .75f, 0); if (hot) s.ball (b, 1.55f + .5f * light, solid (lamp)); } s.draw(); } g.endTransparencyLayer();
}
// ---- What moves ----
inline C lampNow() { return stitch::menuLit (stitch::soundColours().c); }
inline void go (float& x, float to, float each, double dt) { x += (to - x) * (1 - std::pow (1 - each, (float) (dt * 30.0))); if (std::abs (to - x) < .002f) x = to; }   // (as fast at 60 pictures a second as at 120)
inline bool there (float x, float to) { return juce::exactlyEqual (x, to); }
inline double& heldClock() { static double t = -1; return t; }   // 0 or more: the time stands there (pictures and films)
inline double seconds() { const double t = heldClock(); return t >= 0 ? t : juce::Time::getMillisecondCounterHiRes() * .001; }
}
