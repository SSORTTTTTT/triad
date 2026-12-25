#pragma once
// Films of moving icons for Thomas to pick from (25 Dec 2026, 18:08: "a more flat version of the die ... 10 mock ups", "a new
// icon for this side menu ... 10 mock ups";
// 18:11 "a softer lighting look for these dots ... 20 mock ups", 18:12 the dice in the knobs' metal): numbered, on Triad's page, at rest and then as if the mouse came over.
#include "../Source/Stitch/StitchBridge.h"
#include <cmath>

namespace iconsheets
{
constexpr int width = 1080;
using P = juce::Point<float>; using R = juce::Rectangle<float>; using Path = juce::Path; using Gr = juce::Graphics; using C = juce::Colour;
constexpr float pi = juce::MathConstants<float>::pi, tau = juce::MathConstants<float>::twoPi;
const C violet { 0xffb466e0 }, orange { 0xffe9794f };
inline C quiet (float a) { return stitch::page().interpolatedWith (stitch::paper(), a); }
inline float cl (float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float sm (float a, float b, float v) { const float t = cl ((v - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float outBack (float t, float o) { t = cl (t) - 1; return 1 + t * t * ((o + 1) * t + o); }
inline juce::PathStrokeType pen (float w) { return { w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }; }
inline void line (Gr& g, P a, P b, float w) { Path p; p.startNewSubPath (a); p.lineTo (b); g.strokePath (p, pen (w)); }
inline void dot (Gr& g, P c, float d) { g.fillEllipse (R (d, d).withCentre (c)); }
inline void label (Gr& g, int number, const juce::String& name, R r)
{
    g.setColour (quiet (0.95f)); g.setFont (stitch::body (30.0f, true)); g.drawText (juce::String (number), r.removeFromTop (34.0f), juce::Justification::centred, false);
    g.setColour (quiet (0.5f)); g.setFont (stitch::body (19.0f)); g.drawText (name, r.removeFromTop (26.0f), juce::Justification::centred, false);
}

// ---- Dice ------------------------------------------------------------------------------------------------------------
struct V { float x, y, z; };
struct M { float m[9]; };
inline M times (const M& a, const M& b) { M r {}; for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) for (int k = 0; k < 3; ++k) r.m[i * 3 + j] += a.m[i * 3 + k] * b.m[k * 3 + j]; return r; }
inline M rx (float a) { const float c = std::cos (a), s = std::sin (a); return { { 1, 0, 0, 0, c, -s, 0, s, c } }; }
inline M ry (float a) { const float c = std::cos (a), s = std::sin (a); return { { c, 0, s, 0, 1, 0, -s, 0, c } }; }
inline V operator* (const M& a, V v) { return { a.m[0] * v.x + a.m[1] * v.y + a.m[2] * v.z, a.m[3] * v.x + a.m[4] * v.y + a.m[5] * v.z, a.m[6] * v.x + a.m[7] * v.y + a.m[8] * v.z }; }
inline M front (int n) { const float q = pi * 0.5f; return n == 1 ? rx (0) : n == 6 ? ry (pi) : n == 2 ? ry (-q) : n == 5 ? ry (q) : n == 3 ? rx (q) : rx (-q); }
inline const std::vector<P>& dots (int n)
{
    static constexpr float a = 0.47f;
    static const std::vector<P> all[7] { {}, { { 0, 0 } }, { { -a, a }, { a, -a } }, { { -a, a }, { 0, 0 }, { a, -a } }, { { -a, a }, { a, a }, { -a, -a }, { a, -a } }, { { -a, a }, { a, a }, { 0, 0 }, { -a, -a }, { a, -a } }, { { -a, a }, { a, a }, { -a, 0 }, { a, 0 }, { -a, -a }, { a, -a } } };
    return all[n];
}
inline V onFace (int axis, float s, float u, float v) { return axis == 2 ? V { u, v, s } : axis == 0 ? V { s, u, v } : V { v, s, u }; }
// ---- Dice in the knobs' metal: a dark cap, a thin lit edge at the upper left, a ridged side, only a little depth ----------------
struct Metal
{
    const char* name; float down, side;      // how far it is seen from above (its lower side shows) and from the side
    float round, tone;                       // corners; the metal's grey
    float tint;                              // how much of the accent is in the metal
    int pips;                                // 0 lit in the accent, 1 white, 2 dark, 3 holes with light inside
    float ribs, lines;                       // ridges on its sides; lines of light along its edges
    int light;                               // 0 none, 1 the knobs' crescent, 2 all round
    float rim;                               // the lit edge
};
constexpr int numDice = 10;
inline const Metal& metal (int i)
{
    static const Metal all[numDice] {
        { "As the knobs",            -0.25f, 0.0f,   0.34f, 0.150f, 0.0f,  0, 1.0f, 0.0f, 0, 1.0f },
        { "With the knobs' light",   -0.25f, 0.0f,   0.34f, 0.150f, 0.0f,  0, 1.0f, 0.0f, 1, 1.0f },
        { "White dots",              -0.25f, 0.0f,   0.34f, 0.150f, 0.0f,  1, 1.0f, 0.0f, 0, 1.0f },
        { "Your lines, on metal",     0.22f, -0.25f, 0.24f, 0.150f, 0.0f,  1, 0.0f, 1.0f, 0, 0.8f },
        { "One lit line, metal",     -0.20f, 0.0f,   0.30f, 0.140f, 0.0f,  1, 0.8f, 1.0f, 0, 0.9f },
        { "Light all round",         -0.22f, 0.0f,   0.34f, 0.145f, 0.0f,  1, 0.8f, 0.0f, 2, 1.0f },
        { "Purple metal",            -0.25f, 0.0f,   0.34f, 0.300f, 0.80f, 1, 0.9f, 0.0f, 0, 0.9f },
        { "Light inside",            -0.25f, 0.0f,   0.34f, 0.125f, 0.0f,  3, 1.0f, 0.0f, 0, 1.0f },
        { "Silver, as the faders",   -0.25f, 0.0f,   0.32f, 0.440f, 0.0f,  2, 1.0f, 0.0f, 0, 1.0f },
        { "Flattest",                -0.07f, 0.0f,   0.38f, 0.150f, 0.0f,  0, 0.0f, 0.0f, 0, 1.2f } };
    return all[i];
}
inline V unit (V a) { const float l = std::sqrt (a.x * a.x + a.y * a.y + a.z * a.z); return { a.x / l, a.y / l, a.z / l }; }
inline float dotp (V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V back (const M& m, V v) { return { m.m[0] * v.x + m.m[3] * v.y + m.m[6] * v.z, m.m[1] * v.x + m.m[4] * v.y + m.m[7] * v.z, m.m[2] * v.x + m.m[5] * v.y + m.m[8] * v.z }; }
// The knobs' crescent: a bright thin line that swells in the middle, its glow outwards (angles from the top, clockwise).
inline float crescent (float x, float y, float radius, float from, float to, float thick, float glow, float& haze)
{
    float a = std::atan2 (x, y); while (a < from) a += tau; const float s = (a - from) / (to - from); haze = 0; if (s >= 1) return 0;
    const float swell = std::pow (std::sin (pi * s), 0.8f), r = std::sqrt (x * x + y * y), d = r - radius; haze = std::exp (-(d * d) / (glow * glow)) * swell * (d > 0 ? 0.55f : 0.32f);
    const float half = thick * swell; return cl ((half - std::abs (d)) / (thick * 0.55f) + 0.35f) * cl (swell * 2.2f);
}
inline juce::Image metalDice (int px, const Metal& k, const M& m, C accent, float lit)
{
    constexpr float reach = 1.9f; juce::Image im (juce::Image::ARGB, px, px, true); juce::Image::BitmapData data (im, juce::Image::BitmapData::writeOnly);
    const float step = 2 * reach / (float) px, r = k.round, b = 1 - r; const V ray = back (m, { 0, 0, -1 }); const V key = unit ({ -0.50f, 0.62f, 0.60f }), edge = unit ({ -0.62f, 0.72f, 0.42f }), other = unit ({ 0.75f, -0.10f, 0.40f });
    const auto dist = [&] (V p) { const float x = std::abs (p.x) - b, y = std::abs (p.y) - b, z = std::abs (p.z) - b, X = juce::jmax (x, 0.0f), Y = juce::jmax (y, 0.0f), Z = juce::jmax (z, 0.0f); return std::sqrt (X * X + Y * Y + Z * Z) + juce::jmin (juce::jmax (x, y, z), 0.0f) - r; };
    const float ar = accent.getFloatRed(), ag = accent.getFloatGreen(), ab = accent.getFloatBlue();
    for (int j = 0; j < px; ++j)
    {
        auto* out = (juce::PixelARGB*) data.getLinePointer (j);
        for (int i = 0; i < px; ++i)
        {
            const float sx = ((float) i + 0.5f) * step - reach, sy = reach - ((float) j + 0.5f) * step; float R_ = 0, G_ = 0, B_ = 0, A = 0;
            if (k.light > 0)
            {
                float haze = 0; const float core = k.light == 1 ? crescent (sx, sy, 1.50f, -0.55f, 1.95f, 0.075f, 0.26f, haze) : 0; if (k.light == 2) { const float d = std::sqrt (sx * sx + (sy + 0.06f) * (sy + 0.06f)) - 1.28f; haze = std::exp (-(d * d) / 0.10f) * 0.50f; }
                const float v = cl (core * 0.95f + haze * (0.85f + 0.4f * lit)); R_ = v * juce::jmin (1.0f, ar + 0.12f * core); G_ = v * juce::jmin (1.0f, ag + 0.12f * core); B_ = v * juce::jmin (1.0f, ab + 0.12f * core); A = v;
            }
            const V from = back (m, { sx, sy, 2.4f }); float t = 0.4f, nearest = 9; bool hit = false;
            for (int n = 0; n < 40; ++n) { const float d = dist ({ from.x + ray.x * t, from.y + ray.y * t, from.z + ray.z * t }); nearest = juce::jmin (nearest, d); if (d < 0.0012f) { hit = true; break; } t += d; if (t > 4.6f) break; }
            const float cover = hit ? 1.0f : 0.0f; const float soft = hit ? 1.0f : cl (1 - nearest / step);
            if (soft > 0.004f)
            {
                juce::ignoreUnused (cover); if (! hit) { float best = 9; for (float u = 0.4f; u < 4.4f; u += 0.05f) { const float d = dist ({ from.x + ray.x * u, from.y + ray.y * u, from.z + ray.z * u }); if (d < best) { best = d; t = u; } } }
                const V p { from.x + ray.x * t, from.y + ray.y * t, from.z + ray.z * t }; const float x = std::abs (p.x), y = std::abs (p.y), z = std::abs (p.z);
                V n { std::copysign (juce::jmax (x - b, 0.0f), p.x), std::copysign (juce::jmax (y - b, 0.0f), p.y), std::copysign (juce::jmax (z - b, 0.0f), p.z) };
                int axis = z >= x && z >= y ? 2 : x >= y ? 0 : 1; const float sign = axis == 2 ? std::copysign (1.0f, p.z) : axis == 0 ? std::copysign (1.0f, p.x) : std::copysign (1.0f, p.y);
                if (n.x * n.x + n.y * n.y + n.z * n.z < 1.0e-9f) n = onFace (axis, sign, 0, 0); n = unit (n);
                const V w = m * n, f = m * onFace (axis, sign, 0, 0); const float u = axis == 2 ? p.x : axis == 0 ? p.y : p.z, v = axis == 2 ? p.y : axis == 0 ? p.z : p.x;
                // the metal: dark, a soft fall of light over it, the thin lit edge
                float tone = k.tone * (0.62f + 0.55f * juce::jmax (0.0f, dotp (w, key)) + 0.20f * (sy - sx) * 0.5f);
                const float aside = sm (0.62f, 0.30f, f.z);   // a face turned away: a side
                tone *= 1 - 0.38f * aside;
                if (k.ribs > 0 && aside > 0) { const V a = m * V (onFace (axis, sign, 1, 0)), c = m * V (onFace (axis, sign, 0, 1)); const float along = std::abs (a.x - f.x) > std::abs (c.x - f.x) ? u : v; const float rib = 0.5f + 0.5f * std::sin (along * 19.0f); const float flat = sm (0.10f, 0.02f, 1 - juce::jmax (std::abs (n.x), std::abs (n.y), std::abs (n.z))); tone *= 1 + k.ribs * aside * flat * (rib * 1.7f - 0.80f); }
                const float bevel = sm (0.01f, 0.12f, 1 - juce::jmax (std::abs (n.x), std::abs (n.y), std::abs (n.z)));   // only the rounded edge catches the lamp
                float shine = bevel * k.rim * ((0.80f + 0.2f * lit) * std::pow (juce::jmax (0.0f, dotp (w, edge)), 9.0f) + 0.22f * std::pow (juce::jmax (0.0f, dotp (w, other)), 6.0f));
                float cr = tone * (1 - k.tint) + tone * 2.1f * ar * k.tint + shine * (1 - 0.35f * k.tint), cg = tone * (1 - k.tint) + tone * 2.1f * ag * k.tint + shine * (1 - 0.5f * k.tint), cb = tone * 1.05f * (1 - k.tint) + tone * 2.1f * ab * k.tint + shine * 1.03f;
                if (k.lines > 0)
                {
                    const float q = 0.86f, rr = 0.24f, X = juce::jmax (std::abs (u) - (q - rr), 0.0f), Y = juce::jmax (std::abs (v) - (q - rr), 0.0f), d = std::sqrt (X * X + Y * Y) + juce::jmin (juce::jmax (std::abs (u) - (q - rr), std::abs (v) - (q - rr)), 0.0f) - rr;
                    const float l = cl ((0.050f - std::abs (d)) / step + 0.5f), h = std::exp (-(d * d) / 0.012f) * 0.30f, a = cl (l * 0.95f + h) * k.lines; cr += (ar * (1.0f + 0.2f * lit) - cr) * a; cg += (ag * (1.0f + 0.2f * lit) - cg) * a; cb += (ab * (1.0f + 0.2f * lit) - cb) * a;
                }
                const int number = axis == 2 ? (sign > 0 ? 1 : 6) : axis == 0 ? (sign > 0 ? 2 : 5) : (sign > 0 ? 3 : 4); const float rad = number == 1 ? 0.24f : 0.170f, spread = k.lines > 0 ? 0.88f : 1.0f; float near = 9; P away;
                for (const auto& q : dots (number)) { const P e (u - q.x * spread, v - q.y * spread); const float d = e.getDistanceFromOrigin(); if (d < near) { near = d; away = e; } }
                const float in = cl ((rad - near) / step + 0.5f), halo = near > rad ? std::exp (-(near - rad) * (near - rad) / 0.018f) : 1.0f, see = cl (f.z * 2.2f) * (1 - (k.ribs > 0 ? 0.92f : 0.0f) * aside);
                const auto put = [&] (float pr, float pg, float pb, float a) { cr += (pr - cr) * a; cg += (pg - cg) * a; cb += (pb - cb) * a; };
                if (k.pips == 0) { const float up = 1.08f + 0.25f * lit; cr += ar * halo * 0.26f * see; cg += ag * halo * 0.26f * see; cb += ab * halo * 0.26f * see; put (juce::jmin (1.0f, ar * up + 0.10f), juce::jmin (1.0f, ag * up + 0.10f), juce::jmin (1.0f, ab * up + 0.10f), in * (k.ribs > 0 ? see : 0.35f + 0.65f * see)); }
                else if (k.pips == 1) { const float g = 0.80f + 0.14f * lit + 0.10f * (away.y - away.x); put (g, g, g * 1.01f, in * (k.ribs > 0 ? see : 0.35f + 0.65f * see)); }
                else if (k.pips == 2) { const float g = 0.05f + 0.20f * cl (-(away.y - away.x) / rad * 0.5f); put (g, g, g, in * see); }
                else { const float wall = cl (near / rad), deep = 0.55f + 0.75f * (1 - wall) + 0.35f * lit; cr += ar * halo * 0.40f * see; cg += ag * halo * 0.40f * see; cb += ab * halo * 0.40f * see; put (juce::jmin (1.0f, ar * deep + 0.45f * (1 - wall)), juce::jmin (1.0f, ag * deep + 0.45f * (1 - wall)), juce::jmin (1.0f, ab * deep + 0.45f * (1 - wall)), in * see); }
                R_ += (cr - R_) * soft; G_ += (cg - G_) * soft; B_ += (cb - B_) * soft; A += (1 - A) * soft;
            }
            const auto one = [A] (float v_) { return (juce::uint8) (255 * juce::jlimit (0.0f, juce::jmax (A, 0.001f), v_) + 0.5f); }; out[i].setARGB ((juce::uint8) (255 * cl (A) + 0.5f), one (R_), one (G_), one (B_));
        }
    }
    return im;
}
inline void dice (Gr& g, R area, int style, int from, int to, double seconds, C accent, float lit)
{
    const auto& k = metal (style); const float size = juce::jmin (area.getWidth(), area.getHeight()), t = seconds < 0 ? 1.0f : cl ((float) seconds / 0.95f), a = 1 - outBack (t, 0.55f); const bool moving = t < 1;
    const float up = moving ? (t < 0.55f ? std::sin (t / 0.55f * pi) : 0.2f * std::sin (cl ((t - 0.55f) / 0.28f) * pi)) : 0; juce::ignoreUnused (from);
    const M m = times (times (rx (k.down), ry (k.side)), times (rx (-a * tau * 0.75f), times (ry (a * tau), front (to)))); const auto box = R (size * 1.60f, size * 1.60f).withCentre (area.getCentre().translated (0, -up * size * 0.08f));
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); g.setOpacity (1); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (metalDice (juce::roundToInt (box.getWidth() * scale * 1.5f), k, m, accent, lit), box);
}

// ---- The LFO page's side menu: Trigger (what starts the LFO) and Routing (which knobs it moves) -----------------------------
constexpr int numRoutes = 10;
inline juce::String routeName (int i) { static const char* n[] { "Squiggles, pushes right", "Pushes a door open", "Panel slides out", "Uncoils to the right", "Wave to three knobs", "Three waves fan out", "Pages open", "Pulls a drawer", "Turns a knob", "Ripples through" }; return n[i]; }
inline P along (P a, P b, float t) { const float k = t * t * (3 - 2 * t); return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * k }; }
// a wave from a, `w` wide, its ends on the line
inline Path wave (P a, float w, float h, float cycles, float phase) { Path p; for (int i = 0; i <= 48; ++i) { const float u = (float) i / 48, ends = sm (0, 0.14f, u) * sm (1, 0.86f, u); const P q (a.x + w * u, a.y - std::sin (phase + u * tau * cycles) * h * (ends * 0.85f + 0.15f * (phase == 0 ? 1.0f : ends))); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } return p; }
inline void arrowHead (Gr& g, P tip, float s, float w) { Path p; p.startNewSubPath (tip.x - s, tip.y - s); p.lineTo (tip); p.lineTo (tip.x - s, tip.y + s); g.strokePath (p, pen (w)); }
inline void route (Gr& g, R area, int style, double seconds, C accent, float lit)
{
    const float h = juce::jmin (area.getHeight(), area.getWidth() / 1.5f), w = juce::jmax (1.2f, h * 0.075f); const bool on = seconds >= 0; const float t = (float) juce::jmax (0.0, seconds); const auto r = area.withSizeKeepingCentre (h * 1.5f, h).reduced (w * 0.6f); const auto c = r.getCentre();
    // one push every 1.6 s: out with a little spring, held, back
    const float beat = std::fmod (t, 1.6f), go = on ? outBack (beat / 0.45f, 1.6f) * (1 - sm (1.15f, 1.5f, beat)) : 0.0f, run = on ? t * tau / 0.8f * sm (0, 0.3f, t) : 0.0f, squirm = on ? std::exp (-beat * 2.2f) * std::sin (beat * 26) : 0.0f;
    const C ink = quiet (0.72f + 0.25f * lit), hot = accent.brighter (0.15f + 0.2f * lit); const float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), W = r.getWidth(), H = r.getHeight();
    switch (style)
    {
        case 0:   // as it is now, alive: the wave squiggles, the arrow is pushed out
        {
            const float push = W * 0.13f * go, end = x0 + W * 0.56f + push * 0.6f; g.setColour (hot); g.strokePath (wave ({ x0, c.y }, end - x0, H * (0.36f + 0.10f * squirm), 1, -run), pen (w * 1.2f));
            const P tip (x0 + W * 0.86f + push, c.y); g.setColour (ink); line (g, { end, c.y }, tip, w * 1.1f); arrowHead (g, tip, h * 0.16f, w * 1.1f); return;
        }
        case 1:   // the wave pushes a door aside
        {
            const float door = x0 + W * (0.60f + 0.34f * go); g.setColour (hot); g.strokePath (wave ({ x0, c.y }, door - x0 - w * 2.2f, H * (0.30f + 0.08f * squirm), 1.0f + 0.5f * cl (go), -run), pen (w * 1.2f)); g.setColour (ink); line (g, { door, y0 + w }, { door, y1 - w }, w * 1.3f); if (door < x1 - w * 3) { g.setColour (ink.withMultipliedAlpha (0.45f)); arrowHead (g, { x1 - w * 0.4f, c.y }, h * 0.12f, w); } return;
        }
        case 2:   // a window whose side panel slides out
        {
            const float body = W * 0.56f, out = W * 0.36f * cl (go) + W * 0.04f * juce::jmax (0.0f, go - 1); { const R p (x0 + body - W * 0.10f + out * 0.72f, y0 + H * 0.12f, W * 0.34f, H * 0.76f); g.setColour (hot); Path q; q.addRoundedRectangle (p, h * 0.10f); g.strokePath (q, pen (w * 1.1f)); for (int i = 0; i < 3; ++i) { g.setColour (hot.withMultipliedAlpha (cl (go * 1.6f - 0.35f * (float) i))); line (g, { p.getX() + W * 0.16f, p.getY() + p.getHeight() * (0.28f + 0.22f * (float) i) }, { p.getRight() - W * 0.07f, p.getY() + p.getHeight() * (0.28f + 0.22f * (float) i) }, w * 0.9f); } }
            const R a (x0, y0 + h * 0.03f, body, H - h * 0.06f); Path q; q.addRoundedRectangle (a, h * 0.12f); g.setColour (stitch::page()); g.fillPath (q); g.setColour (ink); g.strokePath (q, pen (w * 1.1f)); g.setColour (hot); g.strokePath (wave ({ a.getX() + W * 0.09f, c.y }, body - W * 0.18f, H * (0.20f + 0.05f * squirm), 1, -run), pen (w * 1.05f)); return;
        }
        case 3:   // a coil that springs out
        {
            const float len = W * (0.55f + 0.36f * go); Path p; for (int i = 0; i <= 90; ++i) { const float u = (float) i / 90, a = u * tau * 3.0f - run * 0.25f; const P q (x0 + h * 0.12f + (len - h * 0.24f) * u + std::cos (a) * h * 0.10f, c.y - std::sin (a) * H * 0.33f * (1 - 0.22f * cl (go))); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } g.setColour (hot); g.strokePath (p, pen (w * 1.1f)); const P tip (x0 + len + h * 0.10f, c.y); g.setColour (ink); arrowHead (g, tip, h * 0.15f, w * 1.15f); return;
        }
        case 4:   // the wave runs into lines that reach their knobs
        {
            const P s (x0 + W * 0.42f, c.y); g.setColour (ink); for (int i = 0; i < 3; ++i) { const float reach = on ? 0.62f + 0.38f * cl (go * 1.2f - 0.12f * (float) i) : 0.86f; const P e (x0 + W * 0.42f + (W * 0.58f - w * 1.8f) * reach, y0 + w * 1.6f + (H - w * 3.2f) * (float) i / 2); Path p; p.startNewSubPath (s); for (int k = 1; k <= 20; ++k) p.lineTo (along (s, e, (float) k / 20)); g.strokePath (p, pen (w)); dot (g, e, w * 3.1f); }
            g.setColour (hot); g.strokePath (wave ({ x0, c.y }, W * 0.42f, H * (0.27f + 0.08f * squirm), 1, -run), pen (w * 1.2f)); return;
        }
        case 5:   // three waves that spread like a fan
        {
            for (int i = 0; i < 3; ++i) { const float s = (float) (i - 1), open = 0.20f + 0.20f * go; Gr::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::rotation (s * open, x0 + w, c.y)); g.setColour (i == 1 ? hot : ink); g.strokePath (wave ({ x0 + w, c.y }, W * (0.80f + 0.10f * go), H * (0.11f + 0.04f * squirm), 2, -run + s * 0.7f), pen (w * 1.05f)); } g.setColour (hot); dot (g, { x0 + w, c.y }, w * 3.0f); return;
        }
        case 6:   // pages that spread to the right
        {
            for (int i = 2; i >= 0; --i) { const float x = x0 + W * (0.02f + 0.085f * (float) i + 0.17f * (float) i * go); Path q; q.addRoundedRectangle (x, y0 + h * (0.04f + 0.05f * (float) i), W * 0.42f, H - h * (0.08f + 0.10f * (float) i), h * 0.11f); g.setColour (stitch::page()); g.fillPath (q); g.setColour (i == 0 ? ink : hot.withMultipliedAlpha (i == 1 ? 0.95f : 0.6f)); g.strokePath (q, pen (w * 1.05f)); }
            g.setColour (hot); g.strokePath (wave ({ x0 + W * 0.09f, c.y }, W * 0.28f, H * (0.17f + 0.05f * squirm), 1, -run), pen (w)); return;
        }
        case 7:   // the wave hooks a drawer and pulls it out
        {
            const float out = W * 0.30f * go, bx = x0 + W * 0.30f; g.setColour (ink); { Path q; q.startNewSubPath (bx + W * 0.10f, y0 + w); q.lineTo (bx, y0 + w); q.lineTo (bx, y1 - w); q.lineTo (bx + W * 0.10f, y1 - w); g.strokePath (q.createPathWithRoundedCorners (h * 0.12f), pen (w * 1.15f)); } { Path q; q.addRoundedRectangle (bx + W * 0.10f + out, y0 + H * 0.24f, W * 0.26f, H * 0.52f, h * 0.09f); g.setColour (hot); g.strokePath (q, pen (w * 1.15f)); dot (g, { bx + W * 0.23f + out, c.y }, w * 2.0f); }
            g.setColour (hot); g.strokePath (wave ({ x0, c.y }, W * 0.36f + out, H * (0.13f + 0.05f * squirm), 1.5f, -run), pen (w)); return;
        }
        case 8:   // the wave turns a knob
        {
            const float rad = h * 0.36f; const P k (x1 - rad - w * 0.3f, c.y); const float a = 0.55f + (on ? std::sin (run) * 1.0f * sm (0, 0.3f, t) : 0); g.setColour (ink); g.drawEllipse (R (rad * 2, rad * 2).withCentre (k), w * 1.1f); line (g, { k.x + std::sin (a) * rad * 0.25f, k.y - std::cos (a) * rad * 0.25f }, { k.x + std::sin (a) * rad * 0.72f, k.y - std::cos (a) * rad * 0.72f }, w * 1.25f); g.setColour (hot); g.strokePath (wave ({ x0, c.y }, W * 0.38f, H * (0.29f + 0.07f * squirm), 1, -run), pen (w * 1.2f)); return;
        }
        default:  // chevrons that a wave runs through, one after the other
        {
            g.setColour (hot); g.strokePath (wave ({ x0, c.y }, W * 0.44f, H * (0.32f + 0.08f * squirm), 1, -run), pen (w * 1.2f)); for (int i = 0; i < 3; ++i) { const float k = on ? std::pow (0.5f + 0.5f * std::cos (tau * (beat / 0.8f - 0.16f * (float) i - 0.25f)), 2.0f) : 0.35f; g.setColour (ink.withMultipliedAlpha (0.35f + 0.65f * k)); arrowHead (g, { x0 + W * (0.64f + 0.15f * (float) i) + h * 0.05f * k, c.y }, h * (0.15f + 0.05f * k), w * 1.15f); } return;
        }
    }
}

// ---- The light that says an effect is on: softer ------------------------------------------------------------------------------
constexpr int numLights = 20;
inline juce::String lightName (int i) { static const char* n[] { "Soft point", "Warm centre", "Small, wide haze", "Calm, no glow", "Glass bead", "Knob light", "Knob light, all round", "Knob light, from above", "Knob light, from below", "Crescent alone", "Eclipse", "Eclipse, lit on one side", "Soft ring", "Ring that fades", "The knob's pointer", "Lit centre in a cap", "A small knob, full", "Light under a cap", "Ring of dots", "Line of light" }; return n[i]; }
// x, y: in the window's pixels from the dot's middle (y up); on: lit. Drawn over the page.
inline C lightAt (int style, float x, float y, C colour, bool on)
{
    const float r = std::sqrt (x * x + y * y); float I = 0, white = 0, cap = 0, capTone = 0, haze = 0; const auto G = [] (float d, float s) { return std::exp (-(d * d) / (2 * s * s)); }; const auto disc = [] (float d, float rad, float soft) { return cl ((rad - d) / soft + 0.5f); };
    const auto metalCap = [&] (float rad, float cx, float cy) { const float X = x - cx, Y = y - cy, d = std::sqrt (X * X + Y * Y); cap = disc (d, rad, 0.7f); const float e = std::exp (-(d - rad + 0.45f) * (d - rad + 0.45f) / 0.45f) * cl ((Y - X) / (rad * 1.7f) + 0.30f); capTone = 0.105f + 0.035f * (Y - X) / rad + 0.55f * e; const float below = disc (std::sqrt (X * X + (Y + 1.5f) * (Y + 1.5f)), rad, 0.7f); if (below > cap) { capTone = capTone * cap + 0.075f * (0.75f + 0.5f * std::sin (X * 4.2f)) * (1 - cap); cap = below; } };
    switch (style)
    {
        case 0: I = 0.96f * G (r, 3.1f); break;
        case 1: I = 0.85f * G (r, 3.2f); white = 0.62f * G (r, 1.35f); break;
        case 2: I = 0.95f * disc (r, 2.5f, 1.6f) + 0.34f * G (r, 4.2f); break;
        case 3: I = 0.62f * disc (r, 5.0f, 2.2f); break;
        case 4: I = disc (r, 5.0f, 0.9f) * (0.42f + 0.50f * cl (0.5f - y / 9.0f + x / 16.0f)) + 0.14f * G (juce::jmax (0.0f, r - 4), 2.4f); white = 0.50f * G (std::sqrt ((x + 1.7f) * (x + 1.7f) + (y - 2.0f) * (y - 2.0f)), 0.95f); break;
        case 5: metalCap (4.3f, 0, 0); I = crescent (x, y, 7.0f, -0.50f, 2.05f, 0.62f, 1.9f, haze) * 0.95f; I += haze * 0.95f; break;
        case 6: metalCap (4.2f, 0, 0); { const float d = r - 6.3f; I = 0.60f * std::exp (-(d * d) / 0.55f) + 0.30f * std::exp (-(d * d) / (d > 0 ? 7.0f : 1.6f)); } break;
        case 7: metalCap (4.4f, 0, -0.8f); I = crescent (x, y + 0.6f, 6.7f, -1.30f, 1.30f, 0.62f, 1.9f, haze) * 0.95f; I += haze; break;
        case 8: metalCap (4.4f, 0, 1.0f); I = crescent (x, y - 0.4f, 6.9f, pi - 1.25f, pi + 1.25f, 0.62f, 2.0f, haze) * 0.95f; I += haze; break;
        case 9: I = crescent (x + 1.4f, y + 1.2f, 6.0f, -0.65f, 2.15f, 0.72f, 2.2f, haze) * 0.95f; I += haze; break;
        case 10: cap = disc (r, 4.9f, 0.8f); capTone = 0.03f; I = r > 4.4f ? 0.85f * std::exp (-(r - 4.9f) / 1.7f) * cl ((r - 4.3f) / 0.7f) : 0; break;
        case 11: { cap = disc (r, 4.9f, 0.8f); capTone = 0.035f; const float s = std::pow (0.5f + 0.5f * (x * 0.62f + y * 0.78f) / juce::jmax (r, 0.1f), 1.8f); I = r > 4.4f ? (0.10f + 0.95f * s) * std::exp (-(r - 4.9f) / (0.9f + 1.5f * s)) * cl ((r - 4.3f) / 0.7f) : 0; } break;
        case 12: { const float d = r - 4.3f; I = 0.80f * std::exp (-(d * d) / 0.95f) + 0.20f * std::exp (-(d * d) / 8.0f); } break;
        case 13: { float a = std::atan2 (x, y) + 0.5f; if (a < 0) a += tau; const float s = (1 - a / tau) * sm (0.0f, 0.13f, a / tau), d = r - 4.6f;   // it begins softly, too
            I = (0.95f * std::exp (-(d * d) / 0.60f) + 0.26f * std::exp (-(d * d) / 5.0f)) * (0.08f + 0.92f * s * s); } break;
        case 14: { const float X = std::abs (x), Y = juce::jmax (std::abs (y) - 3.4f, 0.0f), d = std::sqrt (X * X + Y * Y); I = 0.95f * disc (d, 1.15f, 0.9f) + 0.34f * G (d, 2.6f); } break;
        case 15: metalCap (5.6f, 0, 0.4f); I = 0.95f * G (std::sqrt (x * x + (y - 0.4f) * (y - 0.4f)), 1.45f) + 0.30f * G (r, 3.0f); break;
        case 16: { metalCap (4.6f, -0.4f, -0.6f); I = crescent (x, y, 7.0f, 0.55f, 2.75f, 0.62f, 1.9f, haze) * 0.95f; I += haze; const float a = 2.2f, u = (x + 0.4f) * std::sin (a) + (y + 0.6f) * std::cos (a), v = (x + 0.4f) * std::cos (a) - (y + 0.6f) * std::sin (a); I += u > 1.0f && u < 3.7f ? 0.95f * disc (std::abs (v), 0.55f, 0.6f) : 0; } break;
        case 17: { const float Y = (y + 4.1f) * 1.9f, d = std::sqrt (x * x + Y * Y); I = 0.95f * G (d, 4.2f); metalCap (4.7f, 0, 1.5f); I *= 1 - cap; } break;
        case 18: for (int i = 0; i < 9; ++i) { const float a = tau * (float) i / 9 + 0.15f, k = std::pow (0.5f + 0.5f * std::cos (a - 0.9f), 1.6f), d = std::sqrt ((x - std::sin (a) * 5.0f) * (x - std::sin (a) * 5.0f) + (y - std::cos (a) * 5.0f) * (y - std::cos (a) * 5.0f)); I += (0.22f + 0.75f * k) * disc (d, 0.60f + 0.55f * k, 0.8f) + 0.22f * k * G (d, 1.8f); } break;
        default: { const float X = std::abs (x), Y = juce::jmax (std::abs (y) - 6.0f, 0.0f), d = std::sqrt (X * X + Y * Y * 0.35f); I = 0.90f * std::exp (-d * d / 0.85f) * cl (1.15f - std::abs (y) / 9.5f) + 0.22f * std::exp (-d * d / 12.0f) * cl (1.1f - std::abs (y) / 9); } break;
    }
    const auto page = stitch::page(); I = cl (I * sm (12.6f, 7.8f, juce::jmax (std::abs (x), std::abs (y))) );   // nothing is left of the light at the edge of its piece
    white = on ? cl (white) : 0; float k = I; C ink = colour; if (! on) { ink = quiet (0.55f); k = I * I * 0.42f; }
    const auto one = [&] (float p, float l) { float v = p + (capTone - p) * cap; if (cap > 0 && (style == 15 || style == 16)) return juce::jmin (1.0f, v + l * k + white); v = v + (l - v) * k * (cap > 0.02f && style != 15 && style != 16 ? 1 - cap * 0.92f : 1.0f); return juce::jmin (1.0f, v + (1 - v) * white); };
    return C::fromFloatRGBA (one (page.getFloatRed(), ink.getFloatRed()), one (page.getFloatGreen(), ink.getFloatGreen()), one (page.getFloatBlue(), ink.getFloatBlue()), 1.0f);
}
inline void light (Gr& g, P centre, float zoom, int style, C colour, bool on)   // a 26 x 26 piece of the window, enlarged
{
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), side = 26 * zoom; const int px = juce::roundToInt (side * scale); juce::Image im (juce::Image::ARGB, px, px, true);
    { juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < px; ++j) for (int i = 0; i < px; ++i) { float R_ = 0, G_ = 0, B_ = 0; for (int s = 0; s < 4; ++s) { const auto c = lightAt (style, (((float) i + 0.25f + 0.5f * (float) (s & 1)) / (float) px - 0.5f) * 26, (0.5f - ((float) j + 0.25f + 0.5f * (float) (s >> 1)) / (float) px) * 26, colour, on); R_ += c.getFloatRed(); G_ += c.getFloatGreen(); B_ += c.getFloatBlue(); } d.setPixelColour (i, j, C::fromFloatRGBA (R_ / 4, G_ / 4, B_ / 4, 1)); } }
    g.setOpacity (1); g.drawImage (im, R (side, side).withCentre (centre));
}

// ---- 30 dice at the angle of the one in the Generate menu (25 Dec, 18:42) -----------------------------------------------------
// "a white outline with black inside and pink inside for the dots"; "a mixture of your lines on metal, flattest, light inside, as the
// knobs, and silver as the faders ... at that angle"; "silver, until you click it ... lights up pink".
struct Die
{
    const char* name; bool metal;            // the body: metal (lit, its edges rounded) or flat colour
    float tone, round, rim, sheen;           // its grey; metal: its corners, its lit edge, how much the light falls over it
    C line; float width, lineWakes;          // the outline (transparent: none); under the mouse it turns pink
    C pip; bool deep;                        // the dots at rest; deep: holes with the light inside
    float rest, awake, spill;                // how lit the dots are at rest and under the mouse; how much of it falls on the face
};
constexpr int numDies = 30;
inline C pink() { return C (0xffff74cc); }
inline const Die& die (int i)
{
    const C none (0x00000000), white (0xfff4f4f6), silver (0xffb9bbc2), black (0xff08080a), hot (0xffff74cc), purple = violet.brighter (0.2f), dark (0xff121215), grey (0xff5a5a62);
    static const Die all[numDies] {
        // lines, as in the picture he sent
        { "White lines, pink dots",        false, 0.030f, 0, 0, 0,          white, 0.095f, 0,      hot, false, 1, 1, 0 },
        { "Finer white lines",             false, 0.030f, 0, 0, 0,          white, 0.058f, 0,      hot, false, 1, 1, 0 },
        { "Bolder white lines",            false, 0.030f, 0, 0, 0,          white, 0.135f, 0,      hot, false, 1, 1, 0 },
        { "White lines, light inside",     false, 0.030f, 0, 0, 0,          white, 0.095f, 0,      hot, true,  1, 1, 0.8f },
        { "Silver lines, pink dots",       false, 0.030f, 0, 0, 0,          silver, 0.095f, 0,     hot, false, 1, 1, 0 },
        { "White lines, soft pink light",  false, 0.030f, 0, 0, 0,          white, 0.095f, 0,      hot, false, 1, 1, 1.0f },
        { "White lines, purple dots",      false, 0.030f, 0, 0, 0,          white, 0.095f, 0,      purple, false, 0, 0, 0 },
        { "Pink lines, white dots",        false, 0.030f, 0, 0, 0,          hot, 0.095f, 0,        white, false, 0, 0, 0 },
        { "White lines, dark grey inside", false, 0.115f, 0, 0, 0.5f,       white, 0.095f, 0,      hot, false, 1, 1, 0.5f },
        { "White, dots turn pink",         false, 0.030f, 0, 0, 0,          white, 0.095f, 0,      white, false, 0, 1, 0.8f },
        // the mix
        { "Knob metal, purple lines",      true, 0.150f, 0.15f, 0.7f, 0.5f, purple, 0.085f, 0,     hot, true, 1, 1, 0.8f },
        { "Knob metal, white lines",       true, 0.150f, 0.15f, 0.7f, 0.5f, white, 0.085f, 0,      hot, true, 1, 1, 0.8f },
        { "Knob metal, silver lines",      true, 0.150f, 0.15f, 0.7f, 0.5f, silver, 0.075f, 0,     hot, true, 1, 1, 0.8f },
        { "Knob metal, no lines",          true, 0.150f, 0.24f, 1.1f, 0.5f, none, 0, 0,            hot, true, 1, 1, 0.8f },
        { "Silver, purple lines",          true, 0.640f, 0.15f, 0.5f, 1.0f, purple, 0.085f, 0,     hot, true, 1, 1, 0.5f },
        { "Silver, no lines",              true, 0.640f, 0.24f, 0.9f, 1.25f, none, 0, 0,            hot, true, 1, 1, 0.5f },
        { "Silver, black lines",           true, 0.640f, 0.15f, 0.4f, 1.0f, black, 0.085f, 0,      hot, true, 1, 1, 0.5f },
        { "Graphite, purple lines",        true, 0.290f, 0.15f, 0.7f, 0.8f, purple, 0.085f, 0,     hot, true, 1, 1, 0.7f },
        { "Graphite, white lines",         true, 0.290f, 0.15f, 0.7f, 0.8f, white, 0.085f, 0,      hot, true, 1, 1, 0.7f },
        { "Purple metal, white lines",     true, -0.42f, 0.15f, 0.6f, 0.8f, white, 0.085f, 0,      hot, true, 1, 1, 0.6f },
        // dark until the mouse comes: then lit inside
        { "Silver",                        true, 0.640f, 0.24f, 0.9f, 1.25f, none, 0, 0,            black, true, 0, 1, 1.0f },
        { "Silver, black lines",           true, 0.640f, 0.15f, 0.4f, 1.0f, black, 0.085f, 0,      black, true, 0, 1, 1.0f },
        { "Silver, white lines",           true, 0.520f, 0.15f, 0.4f, 1.25f, white, 0.085f, 0,      black, true, 0, 1, 1.0f },
        { "Silver, the lines light too",   true, 0.640f, 0.15f, 0.4f, 1.0f, black, 0.085f, 1,      black, true, 0, 1, 1.0f },
        { "Black, white lines",            false, 0.030f, 0, 0, 0,          white, 0.095f, 0,      grey, true, 0, 1, 1.0f },
        { "White, black lines",            false, 0.930f, 0, 0, 0.35f,      black, 0.095f, 0,      black, true, 0, 1, 0.9f },
        { "Black, silver lines",           true, 0.110f, 0.15f, 0.6f, 0.4f, silver, 0.085f, 0,     grey, true, 0, 1, 1.0f },
        { "White, no lines",               true, 0.860f, 0.24f, 0.4f, 0.5f, none, 0, 0,            black, true, 0, 1, 0.9f },
        { "Flat silver, black lines",      false, 0.660f, 0, 0, 0.7f,       black, 0.095f, 0,      black, true, 0, 1, 0.9f },
        { "Black, the lines light too",    true, 0.110f, 0.15f, 0.6f, 0.4f, white, 0.085f, 1,      grey, true, 0, 1, 1.0f } };
    juce::ignoreUnused (dark); return all[i];
}
struct Facing { int number, axis; float sign, z; };
inline std::vector<Facing> facing (const M& m)
{
    std::vector<Facing> f; for (int axis = 0; axis < 3; ++axis) for (float sign : { -1.0f, 1.0f }) { const V n = m * onFace (axis, sign, 0, 0); if (n.z > 0.02f) f.push_back ({ axis == 2 ? (sign > 0 ? 1 : 6) : axis == 0 ? (sign > 0 ? 2 : 5) : (sign > 0 ? 3 : 4), axis, sign, n.z }); }
    std::sort (f.begin(), f.end(), [] (const Facing& a, const Facing& b) { return a.z < b.z; }); return f;
}
inline Path square (const M& m, const Facing& f, P c, float unit, float corner, float h, float size = 1.0f)
{
    Path p; const float in = size - corner; for (int k = 0; k < 4; ++k) for (int j = 0; j <= 8; ++j) { const float a = (float) k * pi * 0.5f + (float) j / 8 * pi * 0.5f; const V w = m * onFace (f.axis, f.sign * h, (k == 0 || k == 3 ? in : -in) + std::cos (a) * corner, (k < 2 ? in : -in) + std::sin (a) * corner); const P q (c.x + w.x * unit, c.y - w.y * unit); if (k == 0 && j == 0) p.startNewSubPath (q); else p.lineTo (q); } p.closeSubPath(); return p;
}
// onFace takes the height as its sign: 0.985 of the way out keeps the two outlines that share an edge on each other
inline C mix (C a, C b, float t) { return a.interpolatedWith (b, cl (t)); }
inline juce::Image metalBody (int px, const Die& k, const M& m, float light, float lit)
{
    constexpr float reach = 1.9f; juce::Image im (juce::Image::ARGB, px, px, true); juce::Image::BitmapData data (im, juce::Image::BitmapData::writeOnly);
    const float step = 2 * reach / (float) px, r = k.round, b = 1 - r, grey = std::abs (k.tone); const bool purple = k.tone < 0; const V ray = back (m, { 0, 0, -1 }), key = unit ({ -0.42f, 0.66f, 0.62f }), edge = unit ({ -0.62f, 0.72f, 0.42f }), other = unit ({ 0.75f, -0.10f, 0.40f }); const C hot = pink();
    const auto dist = [&] (V p) { const float x = std::abs (p.x) - b, y = std::abs (p.y) - b, z = std::abs (p.z) - b, X = juce::jmax (x, 0.0f), Y = juce::jmax (y, 0.0f), Z = juce::jmax (z, 0.0f); return std::sqrt (X * X + Y * Y + Z * Z) + juce::jmin (juce::jmax (x, y, z), 0.0f) - r; };
    for (int j = 0; j < px; ++j)
    {
        auto* out = (juce::PixelARGB*) data.getLinePointer (j);
        for (int i = 0; i < px; ++i)
        {
            const float sx = ((float) i + 0.5f) * step - reach, sy = reach - ((float) j + 0.5f) * step; if (sx * sx + sy * sy > 3.1f) { out[i].setARGB (0, 0, 0, 0); continue; }
            const V from = back (m, { sx, sy, 2.4f }); float t = 0.4f, nearest = 9, best = 0; bool hit = false;
            for (int n = 0; n < 40; ++n) { const float d = dist ({ from.x + ray.x * t, from.y + ray.y * t, from.z + ray.z * t }); if (d < nearest) { nearest = d; best = t; } if (d < 0.0012f) { hit = true; break; } t += d; if (t > 4.6f) break; }
            const float soft = hit ? 1.0f : cl (1 - nearest / step); if (soft < 0.004f) { out[i].setARGB (0, 0, 0, 0); continue; } if (! hit) t = best;
            const V p { from.x + ray.x * t, from.y + ray.y * t, from.z + ray.z * t }; const float x = std::abs (p.x), y = std::abs (p.y), z = std::abs (p.z);
            V n { std::copysign (juce::jmax (x - b, 0.0f), p.x), std::copysign (juce::jmax (y - b, 0.0f), p.y), std::copysign (juce::jmax (z - b, 0.0f), p.z) };
            const int axis = z >= x && z >= y ? 2 : x >= y ? 0 : 1; const float sign = axis == 2 ? std::copysign (1.0f, p.z) : axis == 0 ? std::copysign (1.0f, p.x) : std::copysign (1.0f, p.y);
            if (n.x * n.x + n.y * n.y + n.z * n.z < 1.0e-9f) n = onFace (axis, sign, 0, 0); n = unit (n); const V w = m * n, f = m * onFace (axis, sign, 0, 0); const float u = axis == 2 ? p.x : axis == 0 ? p.y : p.z, v = axis == 2 ? p.y : axis == 0 ? p.z : p.x;
            // the light falls from the upper left, with a soft band over it as on brushed metal
            const float fall = (sy - sx) * 0.5f, band = std::exp (-(fall - 0.30f) * (fall - 0.30f) / 0.10f);
            const float tone = grey * (0.50f + 0.62f * juce::jmax (0.0f, dotp (w, key)) + k.sheen * (0.26f * fall + 0.15f * band));
            const float bevel = sm (0.01f, 0.12f, 1 - juce::jmax (std::abs (n.x), std::abs (n.y), std::abs (n.z))), shine = bevel * k.rim * ((0.75f + 0.2f * lit) * std::pow (juce::jmax (0.0f, dotp (w, edge)), 9.0f) + 0.20f * std::pow (juce::jmax (0.0f, dotp (w, other)), 6.0f));
            float cr = tone * (purple ? 1.10f : 1.0f) + shine, cg = tone * (purple ? 0.62f : 1.0f) + shine, cb = tone * (purple ? 1.42f : 1.03f) + shine;
            const int number = axis == 2 ? (sign > 0 ? 1 : 6) : axis == 0 ? (sign > 0 ? 2 : 5) : (sign > 0 ? 3 : 4); const float rad = number == 1 ? 0.235f : 0.168f; float near = 9; P away;
            for (const auto& q : dots (number)) { const P e (u - q.x * 0.92f, v - q.y * 0.92f); const float d = e.getDistanceFromOrigin(); if (d < near) { near = d; away = e; } }
            const float in = cl ((rad - near) / step + 0.5f), see = cl (f.z * 3.0f), over = near - rad, halo = over > 0 ? std::exp (-over * over / 0.020f) * 0.42f + std::exp (-over * over / 0.12f) * 0.16f : 0.5f, wall = cl (near / rad), glow = light * k.spill * halo * see;
            // on dark metal the light adds up; on bright metal it colours what it falls on
            const float bright = sm (0.18f, 0.42f, grey), add = glow * (1 - bright), tintBy = cl (glow * 1.75f) * bright;
            cr += hot.getFloatRed() * add; cg += hot.getFloatGreen() * add; cb += hot.getFloatBlue() * add; cr += (juce::jmin (1.0f, 0.35f + cr) * 1.0f - cr) * tintBy; cg += (cg * 0.52f + 0.02f - cg) * tintBy; cb += (juce::jmin (1.0f, 0.12f + cb * 0.95f) - cb) * tintBy;
            // a hole: its upper left wall in shade, its lower right lip lit; the light sits at its bottom
            const float shade = cl (0.5f + 0.5f * (away.y - away.x) / rad); const C rest = k.pip.brighter (0.0f); const float deep = 0.80f - 0.16f * bright + (0.35f + 0.20f * bright) * (1 - wall) + 0.10f * lit, white = 0.55f * (1 - wall) * (1 - wall);
            const auto one = [&] (float restC, float hotC) { const float at = restC * (1.15f - 0.5f * shade) + (1 - shade) * 0.05f, on = juce::jmin (1.0f, hotC * deep + white); return at + (on - at) * light; };
            cr += (one (rest.getFloatRed(), hot.getFloatRed()) - cr) * in * see; cg += (one (rest.getFloatGreen(), hot.getFloatGreen()) - cg) * in * see; cb += (one (rest.getFloatBlue(), hot.getFloatBlue()) - cb) * in * see;
            const auto byte = [soft] (float c) { return (juce::uint8) (255 * cl (c) * soft + 0.5f); }; out[i].setARGB ((juce::uint8) (255 * soft + 0.5f), byte (cr), byte (cg), byte (cb));
        }
    }
    return im;
}
inline void drawDie (Gr& g, R area, int style, int to, double seconds, float awake)
{
    const auto& k = die (style); const float size = juce::jmin (area.getWidth(), area.getHeight()), t = seconds < 0 ? 1.0f : cl ((float) seconds / 0.95f), a = 1 - outBack (t, 0.55f); const float up = t < 1 ? (t < 0.55f ? std::sin (t / 0.55f * pi) : 0.2f * std::sin (cl ((t - 0.55f) / 0.28f) * pi)) : 0;
    const M m = times (times (rx (0.24f), ry (-0.26f)), times (rx (-a * tau * 0.75f), times (ry (a * tau), front (to)))); const auto box = R (size * 1.60f, size * 1.60f).withCentre (area.getCentre().translated (0, -up * size * 0.08f)); const P c = box.getCentre(); const float unit_ = size * 1.60f / 3.8f, light = k.rest + (k.awake - k.rest) * awake; const auto faces = facing (m); const V key = unit ({ -0.42f, 0.66f, 0.62f }); const C hot = pink();
    if (k.metal) { const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); g.setOpacity (1); g.setImageResamplingQuality (Gr::highResamplingQuality); g.drawImage (metalBody (juce::roundToInt (box.getWidth() * scale * 1.5f), k, m, light, awake), box); }
    else
    {
        for (const auto& f : faces) { g.setColour (k.line.withAlpha (1.0f).interpolatedWith (C::greyLevel (k.tone), k.tone > 0.3f ? 0.0f : 1.0f)); g.fillPath (square (m, f, c, unit_, 0.16f, 0.985f)); }   // behind the corners
        for (const auto& f : faces)
        {
            const auto body = square (m, f, c, unit_, 0.24f, 0.985f); const V n = m * onFace (f.axis, f.sign, 0, 0); const float tone = k.tone * (k.tone > 0.3f ? 0.62f + 0.42f * juce::jmax (0.0f, dotp (n, key)) : 0.75f + 0.35f * juce::jmax (0.0f, dotp (n, key))); const auto bounds = body.getBounds();
            g.setGradientFill (juce::ColourGradient (C::greyLevel (cl (tone * (1 + 0.45f * k.sheen))), bounds.getTopLeft(), C::greyLevel (cl (tone * (1 - 0.40f * k.sheen))), bounds.getBottomRight(), false)); g.fillPath (body);
        }
    }
    for (const auto& f : faces)
    {
        if (! k.line.isTransparent()) { g.setColour (mix (k.line, hot, k.lineWakes * awake)); g.strokePath (square (m, f, c, unit_, 0.24f, 0.985f), pen (juce::jmax (1.0f, unit_ * k.width))); }
        if (k.metal) continue;
        const float rad = (f.number == 1 ? 0.27f : 0.195f) * 0.9f, see = cl (f.z * 3); const V U = m * onFace (f.axis, 0, 1, 0), W = m * onFace (f.axis, 0, 0, 1);
        const auto face = square (m, f, c, unit_, 0.24f, 0.985f);
        for (const auto& q : dots (f.number))
        {
            const V o = m * onFace (f.axis, f.sign, q.x, q.y); const auto onto = juce::AffineTransform (U.x * unit_, W.x * unit_, c.x + o.x * unit_, -U.y * unit_, -W.y * unit_, c.y - o.y * unit_); Gr::ScopedSaveState keep (g);
            if (k.spill > 0 && light > 0.01f) { g.reduceClipRegion (face); g.addTransform (onto); juce::ColourGradient haze (hot.withAlpha (0.55f * light * k.spill * see), 0, 0, hot.withAlpha (0.0f), rad * 3.0f, 0, true); haze.addColour (0.33, hot.withAlpha (0.42f * light * k.spill * see)); haze.addColour (0.62, hot.withAlpha (0.12f * light * k.spill * see)); g.setGradientFill (haze); g.fillEllipse (R (rad * 6, rad * 6).withCentre ({})); }
            else g.addTransform (onto);
            const C plain = mix (k.pip, hot.brighter (0.12f * awake), light); if (k.deep && light > 0.01f) { juce::ColourGradient hole (mix (k.pip, C (0xffffe3f4), light), 0, 0, mix (k.pip, hot.darker (0.25f), light), rad, 0, true); hole.addColour (0.45, mix (k.pip, hot.brighter (0.15f), light)); hole.multiplyOpacity (see); g.setGradientFill (hole); } else g.setColour (plain.withMultipliedAlpha (see));
            g.fillEllipse (R (rad * 2, rad * 2).withCentre ({}));
        }
    }
}
inline void pointer (Gr& g, P at, float alpha)
{
    if (alpha <= 0.01f) return; Path a; a.startNewSubPath (0, 0); a.lineTo (0, 17); a.lineTo (4.2f, 13.2f); a.lineTo (7, 19.5f); a.lineTo (9.6f, 18.4f); a.lineTo (6.8f, 12.2f); a.lineTo (12.2f, 12.2f); a.closeSubPath(); a.applyTransform (juce::AffineTransform::scale (2.0f).translated (at));
    g.setColour (C (0xffffffff).withAlpha (alpha)); g.fillPath (a); g.setColour (C (0xff000000).withAlpha (alpha)); g.strokePath (a, juce::PathStrokeType (2.0f));
}

// ---- The side menu icon he picked (wave to three knobs), mixed with the panel that slides out (18:42) ------------------------------
// hover: the wave squiggles; the click: the panel slides out to the right and the three prongs move over with their knobs.
constexpr int numMixed = 6;
inline juce::String mixedName (int i) { static const char* n[] { "Knobs move into the panel", "Knobs open into a list", "Knobs become sliders", "Prongs push the panel out", "Window with a panel", "Number 5, as you approved it" }; return n[i]; }
inline void prongs (Gr& g, P from, float toX, float top, float bottom, float w, C ink, float knob, float late = 0, float open = 0)
{
    g.setColour (ink); for (int i = 0; i < 3; ++i) { const P e (toX - late * (1 - open) * (float) i, top + (bottom - top) * (float) i / 2); Path p; p.startNewSubPath (from); for (int k = 1; k <= 20; ++k) p.lineTo (along (from, e, (float) k / 20)); g.strokePath (p, pen (w)); if (knob > 0) dot (g, e, knob); }
}
inline void mixed (Gr& g, R area, int style, double hoverFor, double openFor, double closeFor, C accent, float lit)   // seconds since the mouse came, the click, the second click (< 0: not yet)
{
    const float h = juce::jmin (area.getHeight(), area.getWidth() / 1.5f), w = juce::jmax (1.2f, h * 0.075f), t = (float) juce::jmax (0.0, hoverFor); const auto r = area.withSizeKeepingCentre (h * 1.5f, h).reduced (w * 0.6f); const auto c = r.getCentre();
    const float o = openFor < 0 ? 0.0f : closeFor < 0 ? outBack ((float) openFor / 0.42f, 1.3f) : 1 - sm (0, 0.26f, (float) closeFor), run = t * tau / 0.85f * sm (0, 0.3f, t), kick = openFor < 0 ? std::exp (-t * 3.0f) * std::sin (t * 20) : std::exp (-(float) openFor * 4.0f) * std::sin ((float) openFor * 24);
    const C ink = quiet (0.72f + 0.25f * lit), hot = accent.brighter (0.15f + 0.2f * lit); const float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), W = r.getWidth(), H = r.getHeight(), q = cl (o);
    const auto to = [&] (float a, float b) { return a + (b - a) * o; }; const float top = y0 + w * 1.6f, bottom = y1 - w * 1.6f, waveH = H * (0.27f + 0.08f * kick);
    const auto theWave = [&] (float width) { g.setColour (hot); g.strokePath (wave ({ x0, c.y }, width, waveH, 1, -run), pen (w * 1.2f)); };
    const auto rounded = [&] (R b, float corner) { Path p; p.addRoundedRectangle (b, corner); return p; };
    switch (style)
    {
        case 0:   // the panel slides out from behind, the knobs move into it
        {
            const float split = x0 + W * to (0.42f, 0.27f), knob = x0 + W * to (0.955f, 0.70f), left = x0 + W * 0.48f, right = left + (x1 - left) * juce::jmin (1.04f, o);
            if (q > 0.02f) { const R b (left, y0, juce::jmax (w * 2, right - left), H); const auto p = rounded (b, h * 0.13f); g.setColour (hot.withMultipliedAlpha (0.16f * q)); g.fillPath (p); g.setColour (hot.withMultipliedAlpha (cl (q * 2))); g.strokePath (p, pen (w)); }
            prongs (g, { split, c.y }, knob, top + H * 0.13f * q, bottom - H * 0.13f * q, w, ink, w * (3.1f - 0.3f * q)); theWave (split - x0); return;
        }
        case 1:   // the knobs move over and each leaves its row behind it
        {
            const float split = x0 + W * to (0.42f, 0.27f), knob = x0 + W * to (0.955f, 0.52f);
            for (int i = 0; i < 3; ++i) { const float y = top + (bottom - top) * (float) i / 2, reach = cl (o * 1.5f - 0.20f * (float) i); if (reach > 0.02f) { g.setColour (hot); line (g, { knob + w * 2.6f, y }, { knob + w * 2.6f + (x1 - w * 0.6f - knob - w * 2.6f) * reach * (i == 1 ? 0.72f : 1.0f), y }, w * 1.05f); } }
            prongs (g, { split, c.y }, knob, top, bottom, w, ink, w * 3.1f); theWave (split - x0); return;
        }
        case 2:   // three sliders slide out; the knobs are their caps
        {
            const float split = x0 + W * to (0.42f, 0.26f), start = x0 + W * 0.46f; static constexpr float at[] { 0.72f, 0.36f, 0.88f };
            for (int i = 0; i < 3; ++i) { const float y = top + (bottom - top) * (float) i / 2, reach = cl (o * 1.4f - 0.14f * (float) i), wobble = openFor > 0.45 && closeFor < 0 ? 0.05f * std::sin ((float) openFor * 4 + (float) i * 2) * sm (0.45f, 0.9f, (float) openFor) : 0; const P s (split, c.y); const float knobX = x0 + W * 0.955f + (start + (x1 - start) * (at[i] + wobble) - x0 - W * 0.955f) * o, end = x0 + W * 0.955f + (start - x0 - W * 0.955f) * o;
                g.setColour (ink); Path p; p.startNewSubPath (s); for (int k = 1; k <= 20; ++k) p.lineTo (along (s, { end, y }, (float) k / 20)); g.strokePath (p, pen (w)); if (reach > 0.02f) { g.setColour (ink.withMultipliedAlpha (0.45f)); line (g, { start, y }, { start + (x1 - w * 0.5f - start) * reach, y }, w); g.setColour (hot); line (g, { start, y }, { juce::jmin (knobX, start + (x1 - w * 0.5f - start) * reach), y }, w); } g.setColour (ink); dot (g, { knobX, y }, w * 3.1f); }
            theWave (split - x0); return;
        }
        case 3:   // the prongs push the panel's edge to the right
        {
            const float split = x0 + W * to (0.32f, 0.36f), knob = x0 + W * to (0.68f, 0.86f), edgeX = knob + w * 3.0f; prongs (g, { split, c.y }, knob, top + w, bottom - w, w, ink, w * 2.9f);
            Path p; p.startNewSubPath (edgeX - w * 1.2f * q, y0 + w * 0.4f); p.lineTo (edgeX + w * 0.4f, y0 + w * 0.4f); p.lineTo (edgeX + w * 0.4f, y1 - w * 0.4f); p.lineTo (edgeX - w * 1.2f * q, y1 - w * 0.4f); g.setColour (hot); g.strokePath (p.createPathWithRoundedCorners (w * 0.8f), pen (w * 1.25f));
            theWave (split - x0); return;
        }
        case 4:   // the wave in its window; the panel slides out and the prongs reach over to it
        {
            const float body = W * 0.50f, bx = x0 + W * to (0.25f, 0.0f), px = bx + body; if (q > 0.02f) { const R b (px - W * 0.10f, y0 + H * 0.06f, (x1 - px + W * 0.10f) * juce::jmin (1.03f, o), H * 0.88f); const auto p = rounded (b, h * 0.10f); g.setColour (hot.withMultipliedAlpha (0.16f * q)); g.fillPath (p); g.setColour (hot); g.strokePath (p, pen (w)); }
            const R a (bx, y0, body, H); const auto p = rounded (a, h * 0.13f); g.setColour (stitch::page()); g.fillPath (p); g.setColour (ink); g.strokePath (p, pen (w * 1.05f)); g.setColour (hot); g.strokePath (wave ({ bx + W * 0.08f, c.y }, body - W * 0.16f, H * (0.20f + 0.06f * kick), 1, -run), pen (w * 1.1f));
            if (q > 0.05f) { Gr::ScopedSaveState keep (g); g.reduceClipRegion (R (px + w * 0.4f, y0 - w, x1 - px, H + w * 2).getSmallestIntegerContainer()); prongs (g, { px, c.y }, px + (x1 - px) * 0.60f * q, y0 + H * 0.26f, y1 - H * 0.26f, w * 0.95f, ink, w * 2.6f); } return;
        }
        default: route (g, area, 4, hoverFor, accent, lit); return;
    }
}

struct Sheet { const char* name; int height; double seconds; std::function<void (juce::Graphics&, double)> draw; };
inline std::vector<Sheet> sheets()
{
    const auto diceSheet = [] (juce::Graphics& g, double t)
    {
        static const int numbers[] { 5, 3, 6, 2, 4, 1 }; const double every = 2.2, start = 0.7;
        for (int i = 0; i < numDice; ++i)
        {
            const double mine = start + 0.06 * (i % 3) + 0.10 * (i / 3); const int k = (int) std::floor ((t - mine) / every); const double since = k < 0 ? -1.0 : t - mine - k * every;
            const int from = numbers[((k < 0 ? 0 : k) + i) % 6], to = k < 0 ? from : numbers[(k + 1 + i) % 6]; const float lit = k < 0 ? 0 : (float) juce::jlimit (0.0, 1.0, juce::jmin (since / 0.12, (1.4 - since) / 0.25));
            const float x = 360.0f * (float) (i % 3) + (i == 9 ? 360.0f : 0.0f), y = 24.0f + 270.0f * (float) (i / 3);
            dice (g, R (112, 112).withCentre ({ x + 150, y + 92 }), i, from, to, since, violet, lit); dice (g, R (48, 48).withCentre ({ x + 290, y + 128 }), i, from, to, since, violet, lit);
            label (g, i + 1, metal (i).name, { x, y + 180, 300, 60 });
        }
    };
    const auto routes = [] (juce::Graphics& g, double t)
    {
        const double loop = std::fmod (t, 5.4), since = loop - 0.6; const bool on = since >= 0 && since < 4.75; const float lit = (float) juce::jlimit (0.0, 1.0, juce::jmin (since / 0.12, (4.8 - since) / 0.2));
        for (int i = 0; i < numRoutes; ++i)
        {
            const float x = 540.0f * (float) (i % 2), y = 24.0f + 258.0f * (float) (i / 2);
            route (g, R (210, 140).withCentre ({ x + 200, y + 88 }), i, on ? since : -1.0, violet, lit); route (g, R (87, 58).withCentre ({ x + 420, y + 118 }), i, on ? since : -1.0, violet, lit);
            label (g, i + 1, routeName (i), { x, y + 172, 400, 60 });
        }
    };
    const auto lights = [] (juce::Graphics& g, double)
    {
        static const char* names[] { "Reverb", "Delay", "Chorus", "Filter" }; const C bands[] { C (0xffa3d96c), C (0xff66c7b4), C (0xffa79be8) };
        for (int i = 0; i < numLights; ++i)
        {
            const float x = 270.0f * (float) (i % 4), y = 20.0f + 292.0f * (float) (i / 4); const C band = bands[(i / 4) % 3];
            light (g, { x + 92, y + 72 }, 5.4f, i, band, true); light (g, { x + 206, y + 84 }, 3.0f, i, band, false);
            // the row as it would be, twice the size
            light (g, { x + 38, y + 176 }, 2.0f, i, band, true); g.setColour (quiet (0.9f)); g.setFont (stitch::body (28.0f)); g.drawText (names[i % 4], R (x + 68, y + 156, 130, 40), juce::Justification::centredLeft, false);
            { Gr::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (2.0f).translated (x + 226, y + 174)); stitch::drawKnob (g, {}, 9.5f, 0.6f, band, 0); }
            label (g, i + 1, lightName (i), { x, y + 210, 270, 60 });
        }
    };
    // ten of the thirty: the mouse comes, it rolls and lights up; the mouse leaves
    const auto dies = [] (int first) { return [first] (juce::Graphics& g, double t)
    {
        static const int numbers[] { 2, 5, 3, 6, 4, 1 }; const double every = 3.4;
        for (int i = 0; i < 10; ++i)
        {
            const double mine = t - 0.06 * (i % 3) - 0.10 * (i / 3); const int k = juce::jmax (0, (int) std::floor (mine / every)); const double in = mine - k * every, since = in - 1.0; const bool rolled = since >= 0;
            const float awake = (float) juce::jlimit (0.0, 1.0, juce::jmin ((in - 0.85) / 0.15, (3.0 - in) / 0.25)); const int number = numbers[(k + (rolled ? 1 : 0) + i) % 6];
            const float x = 360.0f * (float) (i % 3) + (i == 9 ? 360.0f : 0.0f), y = 24.0f + 270.0f * (float) (i / 3); const P c (x + 150, y + 92);
            drawDie (g, R (118, 118).withCentre (c), first + i, number, rolled ? since : -1.0, awake); drawDie (g, R (50, 50).withCentre ({ x + 292, y + 126 }), first + i, number, rolled ? since : -1.0, awake);
            const float come = sm (0.35f, 0.9f, (float) in), go = sm (2.95f, 3.35f, (float) in); pointer (g, { c.x + 22 + 70 * (1 - come) + 70 * go, c.y + 26 + 60 * (1 - come) + 60 * go }, come * (1 - go));
            label (g, first + i + 1, die (first + i).name, { x, y + 180, 300, 60 });
        }
    }; };
    // the mouse comes (0.7), clicks (1.9), clicks again (4.3), leaves
    const auto mixes = [] (juce::Graphics& g, double t)
    {
        const double loop = std::fmod (t, 5.6), hover = loop - 0.7, open = loop - 1.9, close = loop - 4.3; const float lit = (float) juce::jlimit (0.0, 1.0, juce::jmin (hover / 0.12, (5.1 - loop) / 0.2)); const bool over = hover >= 0 && loop < 5.1;
        for (int i = 0; i < numMixed; ++i)
        {
            const float x = 540.0f * (float) (i % 2), y = 30.0f + 290.0f * (float) (i / 2); const P c (x + 196, y + 96);
            mixed (g, R (240, 160).withCentre (c), i, over ? hover : -1.0, open >= 0 ? open : -1.0, close >= 0 ? close : -1.0, violet, lit); mixed (g, R (87, 58).withCentre ({ x + 432, y + 128 }), i, over ? hover : -1.0, open >= 0 ? open : -1.0, close >= 0 ? close : -1.0, violet, lit);
            const float come = sm (0.15f, 0.75f, (float) loop), go = sm (5.0f, 5.45f, (float) loop), press = juce::jmax (sm (0.12f, 0, (float) std::abs (open)), sm (0.12f, 0, (float) std::abs (close))); pointer (g, { c.x + 30 + 80 * (1 - come) + 80 * go, c.y + 62 + 40 * (1 - come) + 40 * go + press * 4 }, come * (1 - go));
            label (g, i + 1, mixedName (i), { x, y + 196, 392, 60 });
        }
    };
    return { { "mixes", 900, 11.2, mixes }, { "dies1", 1110, 10.2, dies (0) }, { "dies2", 1110, 10.2, dies (10) }, { "dies3", 1110, 10.2, dies (20) },
             { "metal", 1110, 8.8, diceSheet }, { "routes", 1330, 10.8, routes }, { "lights", 1480, 0.1, lights } };
}
inline juce::Image frame (const Sheet& s, double t) { juce::Image im (juce::Image::ARGB, width, s.height, true); juce::Graphics g (im); g.fillAll (stitch::page()); s.draw (g, t); return im; }
}
