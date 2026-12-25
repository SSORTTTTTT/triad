#include "MovingIcons.h"
#include "Stitch/StitchBridge.h"
#include <cmath>
#include <vector>

namespace triad::moving
{
namespace
{
constexpr float pi = juce::MathConstants<float>::pi, tau = juce::MathConstants<float>::twoPi;
using P = juce::Point<float>;
using R = juce::Rectangle<float>;
float clamp01 (float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
float smooth (float a, float b, float v) { const float t = clamp01 ((v - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
float easeOut (float t) { t = clamp01 (t); return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t); }
float easeOutBack (float t, float over) { t = clamp01 (t) - 1.0f; return 1.0f + t * t * ((over + 1.0f) * t + over); }
float fraction (float v) { return v - std::floor (v); }
juce::PathStrokeType pen (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); }

struct V { float x = 0, y = 0, z = 0; };
V operator+ (V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
V operator- (V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
V operator* (V a, float s) { return { a.x * s, a.y * s, a.z * s }; }
float dot (V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V unit (V a) { const float l = std::sqrt (dot (a, a)); return l > 1.0e-6f ? a * (1.0f / l) : V { 0, 0, 1 }; }

Turn times (Turn a, Turn b)
{
    return { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
             a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w };
}
Turn about (float x, float y, float z, float radians) { const float s = std::sin (radians * 0.5f); return { std::cos (radians * 0.5f), x * s, y * s, z * s }; }
struct M
{
    V c[3];   // columns: where the dice's own x, y and z point
    explicit M (Turn q)
    {
        c[0] = { 1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.w * q.z), 2 * (q.x * q.z - q.w * q.y) };
        c[1] = { 2 * (q.x * q.y - q.w * q.z), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z + q.w * q.x) };
        c[2] = { 2 * (q.x * q.z + q.w * q.y), 2 * (q.y * q.z - q.w * q.x), 1 - 2 * (q.x * q.x + q.y * q.y) };
    }
    V out (V v) const { return c[0] * v.x + c[1] * v.y + c[2] * v.z; }
    V in (V v) const { return { dot (c[0], v), dot (c[1], v), dot (c[2], v) }; }
};

// ---- What a dice is made of -----------------------------------------------------------------------------------------------
enum class Made { solid, metal, glass, glow, blend, lines, tinted, dots, pair, facets };
struct Look
{
    const char* name;
    Made made;
    juce::uint32 body, pip;         // 0: the accent
    float round;                    // the corners, 0.05 .. 0.6
    float shine;                    // the light it throws back
    float glowing;                  // the dots' own light
    float edge;                     // light along its edges
    float dip;                      // how deep the dots are
};
const Look looks[numDice] {
    { "Graphite",        Made::solid,  0xff34343b, 0xfff4f2f8, 0.26f, 0.85f, 0.15f, 0.0f, 0.9f },
    { "Graphite, lit",   Made::solid,  0xff2a2a31, 0,          0.26f, 0.80f, 1.00f, 0.0f, 0.5f },
    { "Ivory",           Made::solid,  0xffe9e4da, 0xff1c1a20, 0.28f, 0.45f, 0.00f, 0.0f, 0.9f },
    { "Accent",          Made::solid,  0,          0xffffffff, 0.27f, 0.60f, 0.10f, 0.0f, 0.8f },
    { "Tinted glass",    Made::glass,  0,          0xffffffff, 0.24f, 1.00f, 0.60f, 0.0f, 0.4f },
    { "Clear glass",     Made::glass,  0xffdfe6f2, 0,          0.22f, 1.10f, 1.00f, 0.0f, 0.4f },
    { "Lit edges",       Made::glow,   0xff101014, 0,          0.20f, 0.60f, 1.00f, 1.0f, 0.3f },
    { "Two colours",     Made::blend,  0,          0xffffffff, 0.27f, 0.65f, 0.15f, 0.0f, 0.8f },
    { "Steel",           Made::metal,  0xffc9ccd4, 0xff15151a, 0.24f, 1.00f, 0.00f, 0.0f, 1.0f },
    { "Pebble",          Made::solid,  0xffd8d8de, 0xff26262c, 0.58f, 0.70f, 0.00f, 0.0f, 0.8f },
    { "Sharp",           Made::solid,  0xff3a3a42, 0xffffffff, 0.07f, 0.55f, 0.10f, 0.0f, 0.6f },
    { "Black gloss",     Made::solid,  0xff0b0b0e, 0xfff2f2f6, 0.25f, 1.60f, 0.10f, 0.35f, 0.7f },
    { "Lines",           Made::lines,  0,          0xffffffff, 0.22f, 0.00f, 0.00f, 0.0f, 0.0f },
    { "Tinted lines",    Made::tinted, 0,          0xffffffff, 0.22f, 0.00f, 0.00f, 0.0f, 0.0f },
    { "Folded paper",    Made::facets, 0,          0xffffffff, 0.05f, 0.00f, 0.10f, 0.0f, 0.0f },
    { "A pair",          Made::pair,   0xff34343b, 0xfff4f2f8, 0.26f, 0.85f, 0.15f, 0.0f, 0.9f },
    { "Brass",           Made::metal,  0xffd9a95a, 0xff201506, 0.24f, 1.00f, 0.00f, 0.0f, 1.0f },
    { "Light inside",    Made::glow,   0xff17171c, 0,          0.27f, 0.60f, 1.60f, 0.0f, 0.0f },
    { "Matt, soft",      Made::solid,  0xff5a5a64, 0xffffffff, 0.40f, 0.08f, 0.20f, 0.0f, 0.5f },
    { "Dots of light",   Made::dots,   0,          0,          0.25f, 0.00f, 1.00f, 0.0f, 0.0f } };

const float at = 0.47f;
const std::vector<P>& dotsOf (int number)
{
    static const std::vector<P> all[7] { {}, { { 0, 0 } }, { { -at, at }, { at, -at } }, { { -at, at }, { 0, 0 }, { at, -at } },
                                         { { -at, at }, { at, at }, { -at, -at }, { at, -at } }, { { -at, at }, { at, at }, { 0, 0 }, { -at, -at }, { at, -at } },
                                         { { -at, at }, { at, at }, { -at, 0 }, { at, 0 }, { -at, -at }, { at, -at } } };
    return all[number];
}
// The face a point is on: its number, the point across it, and the axes across.
struct Face { int number, axis; float sign; P p; };
Face faceAt (V o)
{
    const float ax = std::abs (o.x), ay = std::abs (o.y), az = std::abs (o.z);
    if (az >= ax && az >= ay) return { o.z > 0 ? 1 : 6, 2, o.z > 0 ? 1.0f : -1.0f, { o.x, o.y } };
    if (ax >= ay) return { o.x > 0 ? 2 : 5, 0, o.x > 0 ? 1.0f : -1.0f, { o.y, o.z } };
    return { o.y > 0 ? 3 : 4, 1, o.y > 0 ? 1.0f : -1.0f, { o.z, o.x } };
}
float dotSize (int number) { return number == 1 ? 0.27f : 0.195f; }

struct Colour3 { float r, g, b; };
Colour3 of (juce::Colour c) { return { c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue() }; }
Colour3 mix (Colour3 a, Colour3 b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }

// What a shiny side sees: a dark room with a wide soft lamp above on the left, a narrow one on the right, a little floor.
float room (V d)
{
    const float lamp = smooth (0.80f, 0.95f, dot (d, V { -0.48f, 0.72f, 0.50f }));
    const float strip = smooth (0.16f, 0.05f, std::abs (d.x - 0.74f)) * smooth (-0.45f, 0.1f, d.y) * smooth (0.95f, 0.5f, d.y);
    return 0.05f + 0.10f * smooth (-0.2f, 0.9f, d.y) + 1.5f * lamp + 0.55f * strip;
}

constexpr float eye = 6.0f, reach = 1.62f;   // the camera's distance; how much of the table the picture shows (a dice on its corner fits)
juce::Image render (int size, const Look& look, Turn turn, juce::Colour accent, juce::Colour second, float lit)
{
    juce::Image image (juce::Image::ARGB, size, size, true);
    const M m (turn);
    const float r = look.round, b = 1.0f - r, step = 2.0f * reach / (float) size;
    const auto base = of (look.body == 0 ? accent : juce::Colour (look.body)), other = of (second), ink = of (look.pip == 0 ? accent.brighter (0.25f) : juce::Colour (look.pip)), light = of (accent.brighter (0.2f));
    const V eyeAt = m.in ({ 0, 0, eye });
    const V key = unit ({ -0.45f, 0.75f, 0.65f }), fill = unit ({ 0.8f, -0.1f, 0.5f });
    const auto distance = [b, r] (V p)
    {
        const V q { std::abs (p.x) - b, std::abs (p.y) - b, std::abs (p.z) - b };
        const V o { juce::jmax (q.x, 0.0f), juce::jmax (q.y, 0.0f), juce::jmax (q.z, 0.0f) };
        return std::sqrt (dot (o, o)) + juce::jmin (juce::jmax (q.x, q.y, q.z), 0.0f) - r;
    };
    const auto normal = [b] (V p)
    {
        const V q { std::abs (p.x) - b, std::abs (p.y) - b, std::abs (p.z) - b };
        const V o { juce::jmax (q.x, 0.0f), juce::jmax (q.y, 0.0f), juce::jmax (q.z, 0.0f) };
        V n { std::copysign (o.x, p.x), std::copysign (o.y, p.y), std::copysign (o.z, p.z) };
        if (dot (n, n) < 1.0e-8f) { const auto f = faceAt (p); n = { f.axis == 0 ? f.sign : 0.0f, f.axis == 1 ? f.sign : 0.0f, f.axis == 2 ? f.sign : 0.0f }; }
        return unit (n);
    };
    // How much of a dot is here, and which way it dips.
    const auto dotAt = [&] (V p, V* dip)
    {
        const auto f = faceAt (p);
        const float radius = dotSize (f.number);
        float most = 0.0f;
        for (const auto& c : dotsOf (f.number))
        {
            const float dx = f.p.x - c.x * (look.round > 0.5f ? 0.86f : 1.0f), dy = f.p.y - c.y * (look.round > 0.5f ? 0.86f : 1.0f), d = std::sqrt (dx * dx + dy * dy);
            const float share = clamp01 ((radius - d) / (step * 1.2f) + 0.5f);
            if (share <= most) continue;
            most = share;
            if (dip != nullptr) { const float k = -d / radius * look.dip / juce::jmax (d, 1.0e-4f); const float u = dx * k, v = dy * k; *dip = f.axis == 2 ? V { u, v, 0 } : f.axis == 0 ? V { 0, u, v } : V { v, 0, u }; }
        }
        return most;
    };
    juce::Image::BitmapData pixels (image, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < size; ++y)
    {
        auto* line = (juce::PixelARGB*) pixels.getLinePointer (y);
        for (int x = 0; x < size; ++x)
        {
            const float sx = ((float) x + 0.5f) * step - reach, sy = reach - ((float) y + 0.5f) * step;
            if (sx * sx + sy * sy > reach * reach) continue;
            const V view = unit ({ sx, sy, -eye }), ray = m.in (view);
            float t = eye - 2.1f, nearest = 10.0f, nearestAt = t;
            bool hit = false;
            for (int k = 0; k < 40; ++k)
            {
                const float d = distance (eyeAt + ray * t);
                if (d < nearest) { nearest = d; nearestAt = t; }
                if (d < 0.0015f) { hit = true; break; }
                t += d;
                if (t > eye + 2.1f) break;
            }
            const float cover = hit ? 1.0f : clamp01 (1.0f - nearest / (step * 1.1f));
            if (cover <= 0.004f) continue;
            if (! hit) t = nearestAt;
            const V p = eyeAt + ray * t, no = normal (p);
            V dip {};
            const float pip = dotAt (p, &dip);
            const V n = m.out (unit (no + dip * pip));
            const V plain = m.out (no);
            const float facing = clamp01 (-dot (view, n)), graze = 1.0f - clamp01 (-dot (view, plain));
            const V back = view - n * (2.0f * dot (view, n));
            const float seen = room (back);
            const float lightHere = 0.20f + 0.08f * n.y + 0.92f * juce::jmax (0.0f, dot (n, key)) + 0.16f * juce::jmax (0.0f, dot (n, fill));
            const float fresnel = 0.05f + 0.95f * std::pow (1.0f - facing, 5.0f);
            auto skin = base;
            if (look.made == Made::blend) { const V w = m.out (p); skin = mix (base, other, smooth (-0.85f, 0.85f, w.x * 0.9f - w.y * 0.25f)); }
            Colour3 c { 0, 0, 0 };
            float alpha = 1.0f;
            const auto add = [&c] (Colour3 k, float a) { c.r += k.r * a; c.g += k.g * a; c.b += k.b * a; };
            const Colour3 white { 1, 1, 1 };
            if (look.made == Made::metal)
            {
                const float brushed = 0.97f + 0.03f * std::sin ((p.x * 1.3f + p.y * 2.1f + p.z * 1.7f) * 19.0f);
                add (skin, (0.16f + 0.42f * lightHere + 0.75f * seen) * brushed);
            }
            else if (look.made == Made::glass)
            {
                // The way through it: the far side's dots show, dimmed; the thicker, the more of its colour.
                float u = t + 0.02f;
                for (int k = 0; k < 24; ++k) { const float d = -distance (eyeAt + ray * u); if (d < 0.003f && k > 2) break; u += juce::jmax (d, 0.02f); }
                const V far = eyeAt + ray * u;
                const float thick = clamp01 ((u - t) / 2.2f), behind = dotAt (far, nullptr);
                add (skin, 0.16f + 0.34f * thick + 0.30f * graze);
                add (ink, behind * 0.42f);
                alpha = 0.34f + 0.34f * thick + 0.32f * graze + behind * 0.25f;
            }
            else if (look.made == Made::facets)
            {
                const auto f = faceAt (p);
                const V flat = m.out ({ f.axis == 0 ? f.sign : 0.0f, f.axis == 1 ? f.sign : 0.0f, f.axis == 2 ? f.sign : 0.0f });
                add (skin, 0.34f + 0.95f * clamp01 (dot (flat, key)));
            }
            else add (skin, lightHere);
            add (white, seen * fresnel * look.shine * 1.6f + 0.055f * look.shine * seen);
            // Light along its edges and a rim against the dark page.
            if (look.edge > 0.0f && look.made == Made::glow)
            {
                const float a[3] { std::abs (p.x), std::abs (p.y), std::abs (p.z) };
                const float middle = juce::jmax (juce::jmin (a[0], a[1]), juce::jmin (juce::jmax (a[0], a[1]), a[2]));
                add (light, smooth (0.80f, 0.95f, middle) * look.edge * (0.8f + 0.5f * lit));
            }
            else add (look.edge > 0.0f ? white : skin, std::pow (graze, 3.0f) * (0.22f + look.edge));
            if (look.made == Made::glow && look.edge <= 0.0f)
            {
                // Light from inside: it spills over the face round every dot.
                const auto f = faceAt (p);
                float spill = 0.0f;
                for (const auto& q : dotsOf (f.number)) { const float dx = f.p.x - q.x, dy = f.p.y - q.y; spill += 0.030f / (0.05f + dx * dx + dy * dy); }
                add (light, juce::jmin (0.55f, spill * 0.42f) * (0.8f + 0.6f * lit));
            }
            if (pip > 0.0f)
            {
                const float shade = (0.30f + 0.80f * juce::jmax (0.0f, dot (n, key)) + 0.10f) * (1.0f - look.glowing * 0.7f) + look.glowing * (0.95f + 0.25f * lit);
                const float gloss = look.made == Made::metal ? 0.0f : 0.08f * seen * look.shine;
                const Colour3 d { ink.r * shade + gloss, ink.g * shade + gloss, ink.b * shade + gloss };
                c = mix (c, d, pip);
                alpha += (1.0f - alpha) * pip;
            }
            const float up = 1.0f + 0.22f * lit, a = clamp01 (alpha) * cover;
            const auto one = [a, up] (float v) { v *= up; if (v > 0.8f) v = 0.8f + 0.2f * (1.0f - std::exp (-(v - 0.8f) * 5.0f)); return (juce::uint8) juce::jlimit (0.0f, 255.0f, 255.0f * v * a + 0.5f); };
            line[x].setARGB ((juce::uint8) (255.0f * a + 0.5f), one (c.r), one (c.g), one (c.b));
        }
    }
    return image;
}
// Where a point of the dice is in the picture (for the ones drawn with lines).
struct Seen
{
    Seen (R a, Turn q) : m (q), centre (a.getCentre()), scale (a.getWidth() * 0.5f / reach) {}
    P operator() (V p) const { const V w = m.out (p); const float k = eye / (eye - w.z); return { centre.x + w.x * k * scale, centre.y - w.y * k * scale }; }
    M m; P centre; float scale;
};
V onFace (int axis, float sign, float u, float v, float height = 1.0f) { return axis == 2 ? V { u, v, sign * height } : axis == 0 ? V { sign * height, u, v } : V { v, sign * height, u }; }
void drawLined (juce::Graphics& g, R area, const Look& look, Turn turn, juce::Colour accent, float lit)
{
    const Seen see (area, turn);
    struct Side { int number, axis; float sign, towards; };
    std::vector<Side> sides;
    for (int axis = 0; axis < 3; ++axis) for (float sign : { -1.0f, 1.0f })
    {
        const int number = axis == 2 ? (sign > 0 ? 1 : 6) : axis == 0 ? (sign > 0 ? 2 : 5) : (sign > 0 ? 3 : 4);
        const V n = see.m.out (onFace (axis, sign, 0, 0));
        sides.push_back ({ number, axis, sign, dot (n, unit (V { 0, 0, eye } - n)) });
    }
    std::sort (sides.begin(), sides.end(), [] (const Side& a, const Side& b) { return a.towards < b.towards; });
    const float unitSize = area.getWidth() * 0.5f / reach, w = juce::jmax (1.0f, unitSize * 0.085f);
    const auto colour = accent.brighter (0.15f + 0.3f * lit);
    for (const auto& s : sides)
    {
        const bool front = s.towards > 0.02f;
        if (look.made == Made::lines && ! front) continue;
        juce::Path outline;
        const float in = 1.0f - look.round, h = 0.985f;
        for (int corner = 0; corner < 4; ++corner) for (int k = 0; k <= 6; ++k)
        {
            const float a = (float) corner * pi * 0.5f + (float) k / 6.0f * pi * 0.5f, cu = (corner == 0 || corner == 3) ? in : -in, cv = corner < 2 ? in : -in;
            const auto p = see (onFace (s.axis, s.sign, cu + std::cos (a) * look.round, cv + std::sin (a) * look.round, h));
            if (corner == 0 && k == 0) outline.startNewSubPath (p); else outline.lineTo (p);
        }
        outline.closeSubPath();
        const float show = clamp01 (std::abs (s.towards) * 3.0f);
        if (look.made == Made::tinted) { g.setColour (accent.withAlpha (front ? 0.16f + 0.26f * s.towards : 0.05f)); g.fillPath (outline); }
        if (look.made != Made::dots) { g.setColour (colour.withAlpha (front ? 0.95f : 0.22f)); g.strokePath (outline, pen (front ? w : w * 0.7f)); }
        for (const auto& c : dotsOf (s.number))
        {
            juce::Path dot;
            const float size = dotSize (s.number) * (look.made == Made::dots ? 1.12f : 0.9f);
            for (int k = 0; k < 20; ++k) { const float a = tau * (float) k / 20.0f; const auto p = see (onFace (s.axis, s.sign, c.x + std::cos (a) * size, c.y + std::sin (a) * size)); if (k == 0) dot.startNewSubPath (p); else dot.lineTo (p); }
            dot.closeSubPath();
            g.setColour (look.made == Made::dots ? colour.withAlpha (front ? 0.45f + 0.55f * show : 0.16f) : juce::Colours::white.withAlpha (front ? 0.95f * show : 0.18f));
            g.fillPath (dot);
        }
    }
}
}

DiceRoll::DiceRoll (int startNumber, juce::int64 seed) : number (juce::jlimit (1, 6, startNumber)), random (seed != 0 ? seed : juce::Random::getSystemRandom().nextInt64())
{
    from = to = facing (number, 0);
}
Turn DiceRoll::facing (int n, int quarter)
{
    // The number to the front, then turned so its top and its right side show too.
    const float q = pi * 0.5f;
    const auto front = n == 1 ? Turn {} : n == 6 ? about (0, 1, 0, pi) : n == 2 ? about (0, 1, 0, -q) : n == 5 ? about (0, 1, 0, q) : n == 3 ? about (1, 0, 0, q) : about (1, 0, 0, -q);
    return times (times (about (1, 0, 0, 0.42f), about (0, 1, 0, -0.52f)), times (about (0, 0, 1, (float) quarter * q), front));
}
void DiceRoll::roll (double now)
{
    from = turn (now);
    int next = 1 + random.nextInt (5);
    if (next >= number) ++next;
    number = next;
    to = facing (number, random.nextInt (2));
    auto way = times (to, Turn { from.w, -from.x, -from.y, -from.z });
    if (way.w < 0.0f) way = { -way.w, -way.x, -way.y, -way.z };
    const float s = std::sqrt (juce::jmax (0.0f, 1.0f - way.w * way.w));
    if (s > 0.02f) { axis[0] = way.x / s; axis[1] = way.y / s; axis[2] = way.z / s; }
    else { axis[0] = 0.55f; axis[1] = 0.80f; axis[2] = 0.24f; }
    angle = 2.0f * std::acos (juce::jlimit (-1.0f, 1.0f, way.w)) + tau;   // once more round on the way
    started = now;
}
Turn DiceRoll::turn (double now) const
{
    if (! isRolling (now)) return to;
    const float t = (float) ((now - started) / length);
    return times (about (axis[0], axis[1], axis[2], angle * easeOutBack (t, 0.55f)), from);
}
float DiceRoll::hop (double now) const
{
    if (! isRolling (now)) return 0.0f;
    const float t = (float) ((now - started) / length);
    return t < 0.55f ? std::sin (t / 0.55f * pi) : 0.22f * std::sin (clamp01 ((t - 0.55f) / 0.28f) * pi);
}
juce::String diceName (int look) { return looks[juce::jlimit (0, numDice - 1, look)].name; }
void drawDice (juce::Graphics& g, R area, int index, const DiceRoll& roll, double now, juce::Colour accent, juce::Colour second, float lit)
{
    const auto& look = looks[juce::jlimit (0, numDice - 1, index)];
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    const auto one = [&] (const Look& l, P centre, float edge, Turn turn, float up, juce::Colour main)
    {
        // The picture is larger than the dice at rest: turning, its corners reach further.
        const auto box = R (edge * 1.26f, edge * 1.26f).withCentre (centre.translated (0.0f, -up * edge * 0.13f));
        if (l.made == Made::lines || l.made == Made::tinted || l.made == Made::dots) { drawLined (g, box, l, turn, main, lit); return; }
        const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        const int pixels = juce::jlimit (8, 1024, juce::roundToInt (box.getWidth() * scale));
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (render (l.round < 0.1f ? pixels * 2 : pixels, l, turn, main, second, lit), box);
    };
    if (look.made == Made::pair)
    {
        const auto turnA = roll.turn (now);
        const auto c = area.getCentre();
        one (looks[3], c.translated (size * 0.20f, -size * 0.16f), size * 0.62f, times (about (0, 1, 0, 0.35f), times (turnA, about (1, 0, 0, pi * 0.5f))), roll.hop (now - 0.07), accent);
        one (looks[0], c.translated (-size * 0.18f, size * 0.16f), size * 0.62f, turnA, roll.hop (now), accent);
        return;
    }
    one (look, area.getCentre(), size, roll.turn (now), roll.hop (now), accent);
}

// ---- The check and the X -------------------------------------------------------------------------------------------------
namespace
{
using Line = std::vector<P>;
std::vector<Line> markLines (R r, bool yes)
{
    // Many points along each stroke, so any part of it can be drawn, bent or lit.
    const auto between = [&r] (std::initializer_list<P> corners)
    {
        Line out; std::vector<P> c (corners);
        for (auto& p : c) p = { r.getX() + r.getWidth() * p.x, r.getY() + r.getHeight() * p.y };
        float total = 0; for (size_t i = 1; i < c.size(); ++i) total += c[i].getDistanceFrom (c[i - 1]);
        for (size_t i = 1; i < c.size(); ++i) { const int n = juce::jmax (4, juce::roundToInt (48.0f * c[i].getDistanceFrom (c[i - 1]) / total)); for (int k = i == 1 ? 0 : 1; k <= n; ++k) out.push_back (c[i - 1] + (c[i] - c[i - 1]) * ((float) k / (float) n)); }
        return out;
    };
    if (yes) return { between ({ { 0.06f, 0.55f }, { 0.36f, 0.84f }, { 0.94f, 0.18f } }) };
    return { between ({ { 0.14f, 0.14f }, { 0.86f, 0.86f } }), between ({ { 0.86f, 0.14f }, { 0.14f, 0.86f } }) };
}
juce::Path part (const Line& l, float from, float to)
{
    juce::Path p;
    const float n = (float) (l.size() - 1), a = clamp01 (from) * n, b = clamp01 (to) * n;
    if (b - a < 0.01f) return p;
    const auto pointAt = [&l] (float i) { const auto k = (size_t) juce::jlimit (0.0f, (float) l.size() - 2.0f, std::floor (i)); return l[k] + (l[k + 1] - l[k]) * (i - (float) k); };
    p.startNewSubPath (pointAt (a));
    for (float i = std::floor (a) + 1.0f; i < b; i += 1.0f) p.lineTo (l[(size_t) i]);
    p.lineTo (pointAt (b));
    return p;
}
void neon (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w, float glow)
{
    // The line itself lights up, with a breath of light at its edge (no light behind it).
    if (glow > 0.01f)
    {
        g.setColour (c.withMultipliedAlpha (0.13f * glow)); g.strokePath (p, pen (w * 1.7f));
    }
    g.setColour (c); g.strokePath (p, pen (w));
}
}
juce::String markName (int style, bool yes)
{
    static const char* names[numMarks][2] { { "Drawn", "Slashed" }, { "Light runs along", "Light runs along" }, { "Springs", "Shakes its head" }, { "Turns, solid", "Turns, solid" }, { "Dots", "Dots" },
                                            { "Metal", "Metal" }, { "Two parts click", "Two parts cross" }, { "Plucked string", "Plucked strings" }, { "Echoes up", "Echoes away" }, { "Ring", "Ring" } };
    return names[juce::jlimit (0, numMarks - 1, style)][yes ? 0 : 1];
}
void drawMark (juce::Graphics& g, R area, bool yes, int style, double seconds, juce::Colour colour, float lit, juce::Colour page)
{
    const float size = juce::jmin (area.getWidth(), area.getHeight()), t = (float) juce::jmax (0.0, seconds);
    const bool moving = seconds >= 0.0;
    auto r = area.withSizeKeepingCentre (size, size).reduced (size * 0.1f);
    const auto c = r.getCentre();
    const float w = size * 0.115f, glow = lit;
    const auto ink = colour.interpolatedWith (juce::Colours::white, 0.18f * lit);
    auto lines = markLines (r, yes);
    juce::Graphics::ScopedSaveState state (g);
    const auto whole = [&] (juce::Colour k, float width, float light) { for (const auto& l : lines) neon (g, part (l, 0, 1), k, width, light); };
    switch (style)
    {
        case 0:   // drawn again by a point of light; the X in two quick slashes
        {
            // (a pen's line: thin where it starts, full where it lands)
            const auto penned = [&] (const Line& l, float to, juce::Colour k)
            {
                juce::Path p; const int n = juce::roundToInt (to * (float) (l.size() - 1));
                std::vector<P> left, right;
                for (int i = 0; i <= n; ++i)
                {
                    const float s = (float) i / (float) (l.size() - 1), half = w * (0.22f + 0.52f * smooth (0.0f, 0.8f, s));
                    const auto way = l[(size_t) juce::jmin (i + 1, (int) l.size() - 1)] - l[(size_t) juce::jmax (i - 1, 0)]; const float d = juce::jmax (0.001f, way.getDistanceFromOrigin());
                    left.push_back ({ l[(size_t) i].x - way.y / d * half, l[(size_t) i].y + way.x / d * half }); right.push_back ({ l[(size_t) i].x + way.y / d * half, l[(size_t) i].y - way.x / d * half });
                }
                if (left.size() < 2) return;
                p.startNewSubPath (left.front()); for (const auto& q : left) p.lineTo (q); for (auto q = right.rbegin(); q != right.rend(); ++q) p.lineTo (*q); p.closeSubPath();
                g.setColour (k); g.fillPath (p); g.strokePath (p, pen (w * 0.18f));
                g.fillEllipse (R (w * 1.5f * to, w * 1.5f * to).withCentre (l[(size_t) n]));
            };
            const bool drawing = moving && t < 0.75f;
            for (const auto& l : lines) penned (l, 1.0f, ink.interpolatedWith (page, drawing ? 0.80f : 0.0f));
            if (drawing)
                for (size_t i = 0; i < lines.size(); ++i)
                {
                    const float s = easeOut (yes ? t / 0.55f : (t - 0.20f * (float) i) / 0.32f);
                    if (s <= 0.0f) continue;
                    penned (lines[i], s, ink);
                    const auto tip = lines[i][(size_t) juce::roundToInt (s * (float) (lines[i].size() - 1))];
                    g.setColour (juce::Colours::white.withAlpha (1.0f - smooth (0.85f, 1.0f, s))); g.fillEllipse (R (w * 1.5f, w * 1.5f).withCentre (tip));
                }
            return;
        }
        case 1:   // a light runs along it
        {
            // (a glass tube with a thread of light in it)
            for (const auto& l : lines) { g.setColour (colour.withAlpha (0.26f + 0.10f * lit)); g.strokePath (part (l, 0, 1), pen (w * 1.55f)); }
            for (const auto& l : lines) { g.setColour (ink); g.strokePath (part (l, 0, 1), pen (w * 0.46f)); }
            if (moving)
                for (const auto& l : lines)
                {
                    const float s = fraction (t / 1.05f) * 1.5f - 0.25f;
                    for (int k = 0; k < 5; ++k) { const float a = 0.04f + 0.05f * (float) k; g.setColour (juce::Colours::white.withAlpha (0.24f)); g.strokePath (part (l, s - a, s + a * 0.6f), pen (w * (1.0f - 0.09f * (float) k))); }
                }
            return;
        }
        case 2:   // a spring; the X shakes its head
        {
            const float ring = moving ? std::exp (-4.2f * t) : 0.0f;
            if (yes) g.addTransform (juce::AffineTransform::rotation (-0.30f * ring * std::sin (t * 13.0f), c.x, c.y).scaled (1.0f + 0.34f * ring * std::sin (t * 15.0f) + 0.08f * lit, 1.0f + 0.34f * ring * std::sin (t * 15.0f) + 0.08f * lit, c.x, c.y));
            else g.addTransform (juce::AffineTransform::translation (size * 0.20f * ring * std::sin (t * 24.0f), 0.0f).rotated (0.14f * ring * std::sin (t * 24.0f), c.x, r.getBottom()));
            // (round and full, a shine on it)
            for (const auto& l : lines) { g.setColour (ink); g.strokePath (part (l, 0, 1), pen (w * 1.75f)); }
            g.setColour (juce::Colours::white.withAlpha (0.50f)); g.strokePath (part (lines[0], yes ? 0.50f : 0.03f, yes ? 0.93f : 0.24f), pen (w * 0.30f)); 
            return;
        }
        case 3:   // cut out of a thick plate, it turns once
        {
            const float turn = -0.42f + (moving ? tau * easeOutBack (t / 0.95f, 0.8f) : 0.0f), co = std::cos (turn), si = std::sin (turn), thick = size * 0.17f;
            const auto at3 = [&] (P p, float z) { return P { c.x + (p.x - c.x) * co + z * si, p.y }; };
            const int slices = 14;
            for (int k = 0; k < slices; ++k)
            {
                // far to near
                const float f = (float) k / (float) (slices - 1), z = (f - 0.5f) * thick * (co >= 0.0f ? 1.0f : -1.0f);
                const bool face = k == slices - 1;
                juce::Path p;
                for (const auto& l : lines) { p.startNewSubPath (at3 (l.front(), z)); for (size_t i = 1; i < l.size(); ++i) p.lineTo (at3 (l[i], z)); }
                g.setColour (face ? ink.brighter (0.15f + 0.25f * std::abs (co)) : ink.darker (1.1f - 0.5f * f));
                g.strokePath (p, pen (w));
            }
            return;
        }
        case 4:   // a row of dots, a swell running through them
        {
            for (const auto& l : lines)
            {
                const int n = yes ? 9 : 7;
                for (int i = 0; i < n; ++i)
                {
                    const float s = (float) i / (float) (n - 1), way = yes ? s : std::abs (s - 0.5f) * 2.0f;
                    const float swell = moving ? std::pow (0.5f + 0.5f * std::cos (tau * (way - t / 0.95f)), 3.0f) : 0.35f;
                    const float d = w * (0.75f + 0.75f * swell);
                    const auto p = l[(size_t) juce::roundToInt (s * (float) (l.size() - 1))];
                    g.setColour (ink.interpolatedWith (juce::Colours::white, 0.45f * swell * (moving ? 1.0f : 0.0f))); g.fillEllipse (R (d, d).withCentre (p));
                }
            }
            return;
        }
        case 5:   // metal, a lamp passing over it
        {
            for (const auto& l : lines)
            {
                const auto p = part (l, 0, 1);
                g.setColour (colour.darker (1.6f)); g.strokePath (p, pen (w * 1.38f));
                juce::ColourGradient metal (ink.brighter (0.7f), c.x, r.getY(), colour.darker (0.55f), c.x, r.getBottom(), false);
                metal.addColour (0.48, ink); metal.addColour (0.54, colour.darker (0.35f));
                g.setGradientFill (metal); g.strokePath (p, pen (w * 1.06f));
                const float x = r.getX() + r.getWidth() * (moving ? fraction (t / 1.2f) * 2.0f - 0.5f : 0.30f);
                juce::ColourGradient shine (juce::Colours::white.withAlpha (0.0f), x - size * 0.17f, r.getY(), juce::Colours::white.withAlpha (0.0f), x + size * 0.17f, r.getY() + size * 0.10f, false);
                shine.addColour (0.5, juce::Colours::white.withAlpha (moving ? 0.95f : 0.35f));
                g.setGradientFill (shine); g.strokePath (p, pen (w * 0.72f));
            }
            return;
        }
        case 6:   // two parts fly in and click together, a spark where they meet
        {
            const float s = moving ? easeOutBack (t / 0.42f, 1.2f) : 1.0f, away = (1.0f - s) * size * 0.55f, flash = moving ? std::exp (-std::abs (t - 0.33f) * 9.0f) : 0.0f;
            if (yes)
            {
                const float joint = 0.325f, gap = (moving ? 1.0f - smooth (0.28f, 0.36f, t) * (1.0f - smooth (1.2f, 1.6f, t)) : 1.0f) * size * 0.045f;   // (at rest they stand a little apart)
                neon (g, [&] { auto p = part (lines[0], 0, joint - 0.05f); p.applyTransform (juce::AffineTransform::translation (-away - gap, -away * 0.8f - gap)); return p; }(), ink.withMultipliedAlpha (0.62f + 0.38f * lit), w, glow);
                neon (g, [&] { auto p = part (lines[0], joint, 1); p.applyTransform (juce::AffineTransform::translation (away + gap, -away)); return p; }(), ink, w, glow);
            }
            else for (int i = 0; i < 2; ++i) { auto p = part (lines[(size_t) i], 0, 1); p.applyTransform (juce::AffineTransform::translation (i == 0 ? -away : away, -away)); g.setColour (page); g.strokePath (p, pen (w * (i == 1 ? 1.9f : 0.1f))); neon (g, p, i == 0 ? ink.withMultipliedAlpha (0.62f + 0.38f * lit) : ink, w, glow); }
            if (flash > 0.02f)
            {
                const auto spark = yes ? lines[0][16] : c;
                for (int k = 0; k < 6; ++k) { const float a = tau * (float) k / 6.0f + 0.4f, d = size * (0.12f + 0.26f * clamp01 ((t - 0.30f) * 3.4f)); g.setColour (juce::Colours::white.withAlpha (0.8f * flash)); g.drawLine (juce::Line<float> (spark.x + std::cos (a) * d * 0.62f, spark.y + std::sin (a) * d * 0.62f, spark.x + std::cos (a) * d, spark.y + std::sin (a) * d), w * 0.32f); }
            }
            return;
        }
        case 7:   // a string, plucked: it swings and comes to rest
        {
            const float swing = moving ? size * 0.15f * std::exp (-2.6f * t) : 0.0f;
            for (size_t i = 0; i < lines.size(); ++i)
            {
                auto l = lines[i];
                for (size_t k = 0; k < l.size(); ++k)
                {
                    const float s = (float) k / (float) (l.size() - 1), bend = std::sin (pi * s) * std::sin (tau * 2.0f * s) * swing * std::cos (t * 27.0f + (float) i);
                    const auto way = lines[i][juce::jmin (k + 1, l.size() - 1)] - lines[i][k > 0 ? k - 1 : 0];
                    const float n = juce::jmax (0.001f, way.getDistanceFromOrigin());
                    l[k] = { l[k].x - way.y / n * bend, l[k].y + way.x / n * bend };
                }
                neon (g, part (l, 0, 1), ink, w * 0.52f, glow);
                // (its pegs)
                const size_t bend = yes ? (size_t) juce::roundToInt (0.325f * (float) (l.size() - 1)) : 0;
                for (const auto& q : { lines[i].front(), lines[i][bend], lines[i].back() }) g.fillEllipse (R (w * 1.25f, w * 1.25f).withCentre (q));
            }
            return;
        }
        case 8:   // echoes: up for the check, outwards for the X, each quieter
        {
            for (int k = 3; k >= 1; --k)
                {
                    // (at rest two of them stand behind it, faint)
                    const float back = moving ? smooth (0.9f, 1.4f, t) : 1.0f, wave = clamp01 ((t - 0.09f * (float) k) / 0.7f);
                    const float s = moving && t < 0.9f ? wave : 0.55f, a = moving && t < 0.9f ? std::sqrt (1.0f - s) * (0.80f - 0.16f * (float) k) * smooth (0.0f, 0.12f, s) : back * (0.40f - 0.10f * (float) k);
                    if (a <= 0.01f) continue;
                    juce::Graphics::ScopedSaveState echo (g);
                    if (yes) g.addTransform (juce::AffineTransform::translation (s * size * 0.05f * (float) k, -s * size * 0.24f * (float) k));
                    else g.addTransform (juce::AffineTransform::scale (1.0f + s * 0.30f * (float) k, 1.0f + s * 0.30f * (float) k, c.x, c.y));
                    for (const auto& l : lines) { g.setColour (ink.withAlpha (a)); g.strokePath (part (l, 0, 1), pen (w * (0.85f - 0.16f * (float) k))); }
                }
            whole (ink, w, glow);
            return;
        }
        default:  // a ring closes round it; the X turns a quarter
        {
            const float s = moving ? easeOut (t / 0.7f) : 0.0f;
            {
                juce::Graphics::ScopedSaveState inner (g);
                const float k = 0.66f;
                g.addTransform ((yes ? juce::AffineTransform() : juce::AffineTransform::rotation (pi * 0.5f * s, c.x, c.y)).scaled (k, k, c.x, c.y));
                whole (ink, w * 1.35f, glow);
            }
            const float ring = size * 0.46f;
            g.setColour (ink.withAlpha (0.25f)); g.drawEllipse (R (ring * 2, ring * 2).withCentre (c), w * 0.55f);
            if (moving || lit > 0.01f) { juce::Path p; p.addCentredArc (c.x, c.y, ring, ring, 0.0f, 0.0f, tau * (moving ? s : lit), true); neon (g, p, ink.withMultipliedAlpha (moving ? 1.0f : lit), w * 0.6f, glow * 0.6f); }
            return;
        }
    }
}

// ---- Two colours mixing ----------------------------------------------------------------------------------------------------
namespace
{
// Balls and drops: a height at every point, lit as the dice is.
void drops (juce::Graphics& g, R area, const std::function<bool (float x, float y, float& height, V& normal, float& blend)>& shape, juce::Colour a, juce::Colour b, float lit)
{
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int w = juce::jlimit (8, 1200, juce::roundToInt (area.getWidth() * scale)), h = juce::jlimit (8, 1200, juce::roundToInt (area.getHeight() * scale));
    juce::Image im (juce::Image::ARGB, w, h, true);
    {
        juce::Image::BitmapData px (im, juce::Image::BitmapData::writeOnly);
        const auto ca = of (a), cb = of (b);
        const V key = unit ({ -0.45f, 0.75f, 0.65f });
        for (int y = 0; y < h; ++y)
        {
            auto* line = (juce::PixelARGB*) px.getLinePointer (y);
            for (int x = 0; x < w; ++x)
            {
                const float u = ((float) x + 0.5f - (float) w * 0.5f) / ((float) h * 0.5f), v = ((float) h * 0.5f - (float) y - 0.5f) / ((float) h * 0.5f);
                float cover = 0, blend = 0; V n;
                if (! shape (u, v, cover, n, blend)) continue;
                const auto skin = mix (ca, cb, clamp01 (blend));
                const V back { 2 * n.z * n.x, 2 * n.z * n.y, 2 * n.z * n.z - 1 };
                const float light = (0.34f + 0.10f * n.y + 0.85f * juce::jmax (0.0f, dot (n, key))) * (1.0f + 0.22f * lit), seen = room (back) * (0.05f + 0.95f * std::pow (1.0f - clamp01 (n.z), 4.0f)) * 1.1f + 0.16f * room (back);
                // where they meet, a little brighter: the two lights add up
                const float both = 1.0f + 0.35f * (1.0f - std::abs (clamp01 (blend) * 2.0f - 1.0f));
                const auto one = [&] (float c) { return (juce::uint8) juce::jlimit (0.0f, 255.0f, 255.0f * juce::jmin (1.0f, c * light * both + seen) * cover + 0.5f); };
                line[x].setARGB ((juce::uint8) (255.0f * cover + 0.5f), one (skin.r), one (skin.g), one (skin.b));
            }
        }
    }
    g.setOpacity (1.0f);
    g.drawImage (im, area);
}
}
juce::String mixName (int style)
{
    static const char* names[numMixes] { "Two balls", "Two drops", "Swirl", "Two waves", "Two rings", "Crossfade", "Two lenses", "Two knobs" };
    return names[juce::jlimit (0, numMixes - 1, style)];
}
void drawMix (juce::Graphics& g, R area, int style, double seconds, juce::Colour a, juce::Colour b, float lit)
{
    const bool moving = seconds >= 0.0;
    const float t = (float) juce::jmax (0.0, seconds), h = juce::jmin (area.getHeight(), area.getWidth() / 1.6f);
    const auto r = area.withSizeKeepingCentre (h * 1.6f, h);
    const auto c = r.getCentre();
    const auto A = a.brighter (0.10f * lit), B = b.brighter (0.10f * lit);
    const float wind = moving ? smooth (0.0f, 0.35f, t) : 0.0f;   // it starts gently
    switch (style)
    {
        case 0:   // two balls, the light of each on the other; they circle each other
        {
            const float turn = moving ? easeOutBack (t / 1.25f, 0.5f) * pi * 2.0f : 0.0f, apart = 0.60f;
            const float x1 = -apart * std::cos (turn), z1 = std::sin (turn), size = 0.80f;
            const float s1 = size * (1.0f + 0.16f * z1), s2 = size * (1.0f - 0.16f * z1);
            const float px = 2.0f / (h * juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()));
            drops (g, r, [&] (float u, float v, float& cover, V& n, float& blend)
            {
                const auto ball = [&] (float cx, float radius, float& k, V& m) { const float dx = u - cx, d = std::sqrt (dx * dx + v * v); k = clamp01 ((radius - d) / px + 0.5f); if (k <= 0) return; const float q = juce::jmin (0.999f, d / radius); m = { dx / radius, v / radius, std::sqrt (1.0f - q * q) }; };
                float k1 = 0, k2 = 0; V n1, n2;
                ball (x1, s1, k1, n1); ball (-x1, s2, k2, n2);
                if (k1 <= 0 && k2 <= 0) return false;
                const bool firstNear = z1 > 0.0f || (std::abs (z1) < 1.0e-3f && n1.z * s1 >= n2.z * s2);
                const float d1 = n1.z * s1 * k1 + z1 * 0.9f, d2 = n2.z * s2 * k2 - z1 * 0.9f;
                const bool first = k2 <= 0 || (k1 > 0 && (std::abs (z1) < 0.02f ? d1 >= d2 : firstNear ? k1 > 0.5f || k2 <= 0 : k2 < 0.5f));
                n = first ? n1 : n2; cover = juce::jmax (k1, k2);
                const float glow = k1 > 0 && k2 > 0 ? 0.42f * smooth (0.5f, 0.0f, std::abs (d1 - d2)) : 0.0f;
                blend = first ? glow : 1.0f - glow;
                return true;
            }, A, B, lit);
            return;
        }
        case 1:   // two drops of colour, melting into one and parting again
        {
            const float swing = moving ? std::cos (t * tau / 1.6f) : 1.0f, apart = 0.24f + 0.44f * (0.5f + 0.5f * swing), turn = moving ? 0.5f * std::sin (t * tau / 1.6f) * wind : 0.0f;
            const P one (-apart * std::cos (turn), apart * std::sin (turn)), two (-one.x, -one.y);
            const float px = 2.0f / (h * juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()));
            drops (g, r, [&] (float u, float v, float& cover, V& n, float& blend)
            {
                const float q = 0.40f, ax = u - one.x, ay = v - one.y, bx = u - two.x, by = v - two.y, fa = q / (ax * ax + ay * ay + 0.05f), fb = q / (bx * bx + by * by + 0.05f), f = fa + fb;
                if (f < 0.75f) return false;
                const float gx = -2.0f * (fa * fa * ax + fb * fb * bx) / q, gy = -2.0f * (fa * fa * ay + fb * fb * by) / q, slope = std::sqrt (gx * gx + gy * gy) + 1.0e-4f;
                cover = clamp01 ((f - 1.0f) / (slope * px) + 0.5f);
                if (cover <= 0) return false;
                const float edge = std::pow (clamp01 ((1.0f - 1.0f / f) / 0.90f), 1.25f), up = std::sqrt (1.0f - (1.0f - edge) * (1.0f - edge) * 0.98f), flat = std::sqrt (juce::jmax (0.0f, 1.0f - up * up)) * clamp01 (slope * 0.8f);
                n = unit ({ -gx / slope * flat, -gy / slope * flat, up });
                blend = smooth (0.12f, 0.88f, fb / f);
                return true;
            }, A, B, lit);
            return;
        }
        case 2:   // a swirl of the two, turning
        {
            const float turn = -0.35f + (moving ? t * 2.6f * wind : 0.0f), px = 2.0f / (h * juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()));
            drops (g, r, [&] (float u, float v, float& cover, V& n, float& blend)
            {
                const float d = std::sqrt (u * u + v * v), radius = 0.94f;
                cover = clamp01 ((radius - d) / px + 0.5f);
                if (cover <= 0) return false;
                const float q = juce::jmin (0.995f, d / radius), angle = std::atan2 (v, u) + turn + 2.6f * (1.0f - q);
                n = unit ({ u / radius, v / radius, std::sqrt (1.0f - q * q) });
                blend = smooth (-0.32f, 0.32f, std::sin (angle)) * smooth (0.0f, 0.16f, q) + 0.5f * (1.0f - smooth (0.0f, 0.16f, q));
                return true;
            }, A, B, lit);
            return;
        }
        case 3:   // a wave from the left and one from the right, plaited
        {
            const float w = h * 0.13f, x0 = r.getX() + w, x1 = r.getRight() - w, phase = moving ? t * 5.0f * wind : 0.0f;
            const auto strand = [&] (float side, float s) { return P (x0 + (x1 - x0) * s, c.y - side * h * 0.33f * std::sin (s * tau * 1.0f - phase) * (0.55f + 0.45f * std::sin (pi * s))); };
            const auto draw = [&] (float side, float from, float to) { juce::Path p; for (int k = 0; k <= 24; ++k) { const auto q = strand (side, from + (to - from) * (float) k / 24.0f); if (k == 0) p.startNewSubPath (q); else p.lineTo (q); }
                juce::ColourGradient tint (side > 0 ? A : A.interpolatedWith (B, 0.75f), x0, c.y, side > 0 ? A.interpolatedWith (B, 0.45f) : B, x1, c.y, false); if (side > 0) { tint = juce::ColourGradient (A, x0, c.y, A.interpolatedWith (B, 0.55f), x1, c.y, false); } else { tint = juce::ColourGradient (B.interpolatedWith (A, 0.55f), x0, c.y, B, x1, c.y, false); }
                g.setGradientFill (tint); g.strokePath (p, pen (w)); };
            draw (-1.0f, 0, 1); draw (1.0f, 0, 1);
            // over and under: the back one again over every other crossing
            for (int k = 0; k <= 3; ++k)
            {
                const float s = (phase / tau) - std::floor (phase / tau) + (float) k * 0.5f - 0.5f;
                if (((int) std::floor (phase / pi) + k) % 2 == 0 || s < 0.06f || s > 0.94f) continue;
                draw (-1.0f, s - 0.07f, s + 0.07f);
            }
            return;
        }
        case 4:   // two rings, one through the other
        {
            const float turn = moving ? tau * easeOutBack (t / 1.3f, 0.4f) : 0.0f, radius = h * 0.36f, w = h * 0.125f, apart = h * 0.24f;
            const auto ring = [&] (float side, float from, float to, juce::Colour k)
            {
                juce::Path p; const float squash = 1.0f - 0.45f * (0.5f - 0.5f * std::cos (turn));
                for (int i = 0; i <= 40; ++i) { const float q = from + (to - from) * (float) i / 40.0f; const P e (c.x + side * apart + std::cos (q) * radius * squash, c.y + std::sin (q) * radius); if (i == 0) p.startNewSubPath (e); else p.lineTo (e); }
                if (to - from > 6.2f) p.closeSubPath();
                g.setGradientFill (juce::ColourGradient (k.brighter (0.45f), c.x, c.y - radius, k.darker (0.25f), c.x, c.y + radius, false));
                g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
            };
            ring (-1.0f, 0, tau, A); ring (1.0f, 0, tau, B); ring (-1.0f, -1.35f, 0.05f, A);
            return;
        }
        case 5:   // a line of each colour, one cap between them: it slides across
        {
            const float s = 0.5f + (moving ? 0.34f * std::sin (t * tau / 1.7f) * wind : 0.0f), w = h * 0.17f, x0 = r.getX() + w * 0.5f, x1 = r.getRight() - w * 0.5f, x = x0 + (x1 - x0) * s;
            juce::ColourGradient tint (A, x0, c.y, B, x1, c.y, false);
            tint.addColour (juce::jlimit (0.02, 0.96, (double) s - 0.18), A); tint.addColour (juce::jlimit (0.04, 0.98, (double) s + 0.18), B);
            juce::Path p; p.startNewSubPath (x0, c.y); p.lineTo (x1, c.y);
            g.setGradientFill (tint); g.strokePath (p, pen (w));
            const auto cap = R (h * 0.30f, h * 0.86f).withCentre ({ x, c.y });
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff1f1f5), cap.getX(), cap.getY(), juce::Colour (0xff6d6d78), cap.getRight(), cap.getBottom(), false));
            g.fillRoundedRectangle (cap, h * 0.09f);
            g.setColour (juce::Colour (0xff202026)); g.fillRoundedRectangle (cap.withSizeKeepingCentre (h * 0.07f, h * 0.52f), h * 0.03f);
            return;
        }
        case 6:   // two lenses, the overlap where both lights add up
        {
            const float apart = h * (0.30f - 0.20f * (moving ? 0.5f - 0.5f * std::cos (t * tau / 1.7f) : 0.0f)), radius = h * 0.46f;
            juce::Path left, right;
            left.addEllipse (R (radius * 2, radius * 2).withCentre ({ c.x - apart, c.y })); right.addEllipse (R (radius * 2, radius * 2).withCentre ({ c.x + apart, c.y }));
            g.setColour (A.withAlpha (0.92f)); g.fillPath (left);
            g.setColour (B.withAlpha (0.92f)); g.fillPath (right);
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (left);
            const auto both = juce::Colour::fromFloatRGBA (1.0f - (1.0f - A.getFloatRed()) * (1.0f - B.getFloatRed()) * 0.8f, 1.0f - (1.0f - A.getFloatGreen()) * (1.0f - B.getFloatGreen()) * 0.8f, 1.0f - (1.0f - A.getFloatBlue()) * (1.0f - B.getFloatBlue()) * 0.8f, 1.0f);
            g.setColour (both); g.fillPath (right);
            return;
        }
        default:  // two small knobs, one turned up as the other goes down
        {
            const float swing = moving ? 0.26f * std::sin (t * tau / 1.6f) * wind : 0.0f, radius = h * 0.30f;
            for (int i = 0; i < 2; ++i)
            {
                const float value = 0.68f + (i == 0 ? swing : -swing), start = -2.35f, end = 2.35f, angle = start + (end - start) * value;
                const P k (c.x + (i == 0 ? -1.0f : 1.0f) * h * 0.415f, c.y);
                juce::Path back, arc; back.addCentredArc (k.x, k.y, radius * 1.32f, radius * 1.32f, 0, start, end, true); arc.addCentredArc (k.x, k.y, radius * 1.32f, radius * 1.32f, 0, start, angle, true);
                g.setColour (juce::Colours::white.withAlpha (0.10f)); g.strokePath (back, pen (h * 0.075f));
                g.setColour (i == 0 ? A : B); g.strokePath (arc, pen (h * 0.095f));
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff74747e), k.x - radius * 0.5f, k.y - radius, juce::Colour (0xff17171b), k.x + radius * 0.5f, k.y + radius, false));
                g.fillEllipse (R (radius * 1.9f, radius * 1.9f).withCentre (k));
                g.setColour (juce::Colours::white); const P d (std::sin (angle), -std::cos (angle));
                g.drawLine (juce::Line<float> (k + d * radius * 0.35f, k + d * radius * 0.78f), h * 0.065f);
            }
            return;
        }
    }
}
}

namespace triad::moving
{
void MovingButton::frame (double time)
{
    const double dt = juce::jlimit (0.0, 0.1, time - now);
    now = time;
    if (! isShowing()) return;
    const bool over = isEnabled() && (isOver() || isDown());
    const float target = over ? 1.0f : 0.0f, before = lit;
    lit = target > lit ? juce::jmin (target, lit + (float) dt / 0.10f) : juce::jmax (target, lit - (float) dt / 0.20f);
    bool moving = busy() || ! juce::exactlyEqual (before, lit);
    if (begun >= 0.0)
    {
        moving = true;
        // The mouse has left: on to the next moment at which it looks as it does at rest.
        if (! over && std::floor ((now - begun) / period()) > std::floor ((now - dt - begun) / period())) begun = -1.0;
    }
    if (moving) repaint();
}
void DiceButton::paintDice (juce::Graphics& g, juce::Rectangle<float> r)
{
    drawDice (g, r, chosenDice, roll, now, stitch::accent(), juce::Colour (0xffe9794f), lit);
}
}
