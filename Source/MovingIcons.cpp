#include "MovingIcons.h"
#include "Stitch/StitchBridge.h"
#include <cmath>
#include <vector>

// Thomas's picks of 25 Dec 2026 (dice 30 of the last thirty, "Black, the lines light too"; check 9 "Echoes up"; X 4 "Turns,
// solid"; Time and Volume "Two lenses", since 0.26.0 six rings each (526); the LFO page's side menu 3 "Knobs become sliders"); the others he chose from are in
// Tests/IconSheets.h and in this file's history.
namespace triad::moving
{
namespace
{
constexpr float pi = juce::MathConstants<float>::pi, tau = juce::MathConstants<float>::twoPi;
using P = juce::Point<float>;
using R = juce::Rectangle<float>;
float clamp01 (float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
float smooth (float a, float b, float v) { const float t = clamp01 ((v - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
float easeOutBack (float t, float over) { t = clamp01 (t) - 1.0f; return 1.0f + t * t * ((over + 1.0f) * t + over); }
juce::PathStrokeType pen (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); }

struct V { float x = 0, y = 0, z = 0; };
V operator+ (V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
V operator* (V a, float s) { return { a.x * s, a.y * s, a.z * s }; }
float dot (V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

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

constexpr float unitShare = 0.40f;   // half the cube's side, as a share of the dice's size
constexpr float cornerSize = 0.24f, at = 0.47f;
const std::vector<P>& dotsOf (int number)
{
    static const std::vector<P> all[7] { {}, { { 0, 0 } }, { { -at, at }, { at, -at } }, { { -at, at }, { 0, 0 }, { at, -at } },
                                         { { -at, at }, { at, at }, { -at, -at }, { at, -at } }, { { -at, at }, { at, at }, { 0, 0 }, { -at, -at }, { at, -at } },
                                         { { -at, at }, { at, at }, { -at, 0 }, { at, 0 }, { -at, -at }, { at, -at } } };
    return all[number];
}
V onFace (int axis, float sign, float u, float v, float height = 1.0f) { return axis == 2 ? V { u, v, sign * height } : axis == 0 ? V { sign * height, u, v } : V { v, sign * height, u }; }
const juce::Colour pink { 0xffff74cc }, whiteLine { 0xfff4f4f6 }, dotAtRest { 0xff5a5a62 };

// The body: black metal as the knobs', its edges a little round with a thin light on the upper left one; the dots are holes, dark
// until `light` (0..1) comes on at their bottom and falls on the face round them. Worked out pixel by pixel (the picture is
// `px` wide, `unit` pixels to half a side, the dice's middle at `middle`): where a face is flat, which is nearly everywhere, the
// point is known at once; only the round edges are searched for.
juce::Image body (int px, float unit, P middle, const M& m, float light)
{
    static constexpr float round = 0.15f, flat = 1.0f - round, grey = 0.110f;
    juce::Image image (juce::Image::ARGB, px, px, true);
    juce::Image::BitmapData data (image, juce::Image::BitmapData::writeOnly);
    const V alongX = m.in ({ 1, 0, 0 }), alongY = m.in ({ 0, 1, 0 }), towards = m.in ({ 0, 0, 1 });
    const V key { -0.421f, 0.661f, 0.621f }, edge { -0.596f, 0.692f, 0.404f }, other { 0.876f, -0.117f, 0.467f };   // where light comes from
    const auto part = [] (const V& v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; };
    // The three faces that look this way: how bright, and how their own u and v run over the picture.
    struct Side { bool seen = false; float sign = 1, shade = 0, facing = 0, ux = 0, uy = 0, vx = 0, vy = 0; int number = 1; };
    Side sides[3];
    for (int axis = 0; axis < 3; ++axis)
    {
        const float t = part (towards, axis);
        auto& s = sides[axis];
        s.seen = std::abs (t) > 0.004f; s.sign = t < 0.0f ? -1.0f : 1.0f; s.facing = std::abs (t);
        s.number = axis == 2 ? (s.sign > 0 ? 1 : 6) : axis == 0 ? (s.sign > 0 ? 2 : 5) : (s.sign > 0 ? 3 : 4);
        s.shade = 0.50f + 0.62f * juce::jmax (0.0f, dot (m.out (onFace (axis, s.sign, 0, 0)), key));
        if (! s.seen) continue;
        const int u = axis == 2 ? 0 : axis == 0 ? 1 : 2, v = axis == 2 ? 1 : axis == 0 ? 2 : 0;
        s.ux = part (alongX, u) - part (towards, u) * part (alongX, axis) / t; s.uy = part (alongY, u) - part (towards, u) * part (alongY, axis) / t;
        s.vx = part (alongX, v) - part (towards, v) * part (alongX, axis) / t; s.vy = part (alongY, v) - part (towards, v) * part (alongY, axis) / t;
    }
    const auto away = [] (const V& p)   // how far outside the body
    {
        const float x = std::abs (p.x) - flat, y = std::abs (p.y) - flat, z = std::abs (p.z) - flat, X = juce::jmax (x, 0.0f), Y = juce::jmax (y, 0.0f), Z = juce::jmax (z, 0.0f);
        return std::sqrt (X * X + Y * Y + Z * Z) + juce::jmin (juce::jmax (x, y, z), 0.0f) - round;
    };
    const float step = 1.0f / unit, hr = pink.getFloatRed(), hg = pink.getFloatGreen(), hb = pink.getFloatBlue();
    for (int j = 0; j < px; ++j)
    {
        auto* out = (juce::PixelARGB*) data.getLinePointer (j);
        const float sy = (middle.y - (float) j - 0.5f) * step;
        for (int i = 0; i < px; ++i)
        {
            const float sx = ((float) i + 0.5f - middle.x) * step;
            if (sx * sx + sy * sy > 3.0f) continue;
            const V from = alongX * sx + alongY * sy;
            float t = 9.0f; int axis = 2;
            for (int a = 0; a < 3; ++a) if (sides[a].seen) if (const float at_ = (sides[a].sign - part (from, a)) / part (towards, a); at_ < t) { t = at_; axis = a; }
            V p = from + towards * t;
            const float reach = juce::jmax (std::abs (p.x), std::abs (p.y), std::abs (p.z));
            if (reach > 1.0f + 2.0f * step) continue;
            float u = axis == 2 ? p.x : axis == 0 ? p.y : p.z, v = axis == 2 ? p.y : axis == 0 ? p.z : p.x, cover = 1.0f, shine = 0.0f, shade = sides[axis].shade;
            if (std::abs (u) > flat || std::abs (v) > flat)
            {
                // the round edge: inwards from the sharp one until it is met
                float nearest = 9.0f, best = t; bool met = false;
                for (int n = 0; n < 14 && t > -1.8f; ++n)
                {
                    const float d = away (from + towards * t);
                    if (d < nearest) { nearest = d; best = t; }
                    if (d < 0.004f) { met = true; break; }
                    t -= d;
                }
                cover = met ? 1.0f : clamp01 (1.0f - nearest * unit);
                if (cover < 0.004f) continue;
                p = from + towards * best;
                const float x = std::abs (p.x), y = std::abs (p.y), z = std::abs (p.z);
                V n { std::copysign (juce::jmax (x - flat, 0.0f), p.x), std::copysign (juce::jmax (y - flat, 0.0f), p.y), std::copysign (juce::jmax (z - flat, 0.0f), p.z) };
                if (const float l = std::sqrt (dot (n, n)); l > 1.0e-4f)
                {
                    n = n * (1.0f / l);
                    axis = z >= x && z >= y ? 2 : x >= y ? 0 : 1;
                    u = axis == 2 ? p.x : axis == 0 ? p.y : p.z; v = axis == 2 ? p.y : axis == 0 ? p.z : p.x;
                    const V w = m.out (n); const float bevel = smooth (0.01f, 0.12f, 1.0f - juce::jmax (std::abs (n.x), std::abs (n.y), std::abs (n.z)));
                    shade = 0.50f + 0.62f * juce::jmax (0.0f, dot (w, key));
                    shine = bevel * 0.6f * ((0.75f + 0.2f * light) * std::pow (juce::jmax (0.0f, dot (w, edge)), 9.0f) + 0.20f * std::pow (juce::jmax (0.0f, dot (w, other)), 6.0f));
                }
            }
            const auto& side = sides[axis];
            const float fall = (sy - sx) * 0.5f, band = std::exp (-(fall - 0.30f) * (fall - 0.30f) * 10.0f);
            const float tone = grey * (shade + 0.4f * (0.26f * fall + 0.15f * band)) + shine;
            float red = tone, green = tone, blue = tone * 1.03f;
            const float radius = side.number == 1 ? 0.235f : 0.168f, see = clamp01 (side.facing * 3.0f);
            float near = 9.0f; P to;
            for (const auto& c : dotsOf (side.number)) { const P e (u - c.x * 0.92f, v - c.y * 0.92f); if (const float d = e.getDistanceFromOrigin(); d < near) { near = d; to = e; } }
            const float over = near - radius;
            if (light > 0.003f && over < 0.8f)
            {
                const float glow = light * see * (over > 0.0f ? std::exp (-over * over * 50.0f) * 0.42f + std::exp (-over * over * 8.33f) * 0.16f : 0.5f);
                red += hr * glow; green += hg * glow; blue += hb * glow;
            }
            if (over < 3.0f * step)
            {
                // (as soft at its rim as a pixel is wide, however the face is turned)
                const float inv = 1.0f / juce::jmax (near, 1.0e-4f), gx = (to.x * side.ux + to.y * side.vx) * inv, gy = (to.x * side.uy + to.y * side.vy) * inv;
                const float inside = clamp01 (0.5f - over / (step * juce::jmax (1.0f, std::sqrt (gx * gx + gy * gy)))) * see;
                const float low = clamp01 (near / radius), upper = clamp01 (0.5f + 0.5f * (to.y - to.x) / radius), deep = 0.80f + 0.35f * (1.0f - low) + 0.10f * light, white = 0.55f * (1.0f - low) * (1.0f - low);
                const auto hole = [&] (float rest, float hot) { const float dark = rest * (1.15f - 0.5f * upper) + (1.0f - upper) * 0.05f; return dark + (juce::jmin (1.0f, hot * deep + white) - dark) * light; };
                red += (hole (dotAtRest.getFloatRed(), hr) - red) * inside; green += (hole (dotAtRest.getFloatGreen(), hg) - green) * inside; blue += (hole (dotAtRest.getFloatBlue(), hb) - blue) * inside;
            }
            const auto byte = [cover] (float c) { return (juce::uint8) (255.0f * clamp01 (c) * cover + 0.5f); };
            out[i].setARGB ((juce::uint8) (255.0f * cover + 0.5f), byte (red), byte (green), byte (blue));
        }
    }
    return image;
}
// The outlines of the faces that look this way: white, pink when lit.
void drawOutlines (juce::Graphics& g, P centre, float unitSize, const M& m, float lit)
{
    juce::Path lines;
    for (int axis = 0; axis < 3; ++axis) for (float sign : { -1.0f, 1.0f })
    {
        if (m.out (onFace (axis, sign, 0, 0)).z <= 0.02f) continue;
        const float in = 1.0f - cornerSize, h = 0.985f;
        for (int corner = 0; corner < 4; ++corner) for (int k = 0; k <= 6; ++k)
        {
            const float a = (float) corner * pi * 0.5f + (float) k / 6.0f * pi * 0.5f, cu = (corner == 0 || corner == 3) ? in : -in, cv = corner < 2 ? in : -in;
            const V w = m.out (onFace (axis, sign, cu + std::cos (a) * cornerSize, cv + std::sin (a) * cornerSize, h));
            const P p (centre.x + w.x * unitSize, centre.y - w.y * unitSize);
            if (corner == 0 && k == 0) lines.startNewSubPath (p); else lines.lineTo (p);
        }
        lines.closeSubPath();
    }
    g.setColour (whiteLine.interpolatedWith (pink, clamp01 (lit)));
    g.strokePath (lines, pen (juce::jmax (1.1f, unitSize * 0.085f)));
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
    return times (times (about (1, 0, 0, 0.24f), about (0, 1, 0, -0.26f)), times (about (0, 0, 1, (float) quarter * q), front));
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
void drawDice (juce::Graphics& g, R area, const DiceRoll& roll, double now, float lit)
{
    // (turning, its corners reach a fifth further than at rest)
    const float size = juce::jmin (area.getWidth(), area.getHeight()), unitSize = size * unitShare, scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const P centre = area.getCentre().translated (0.0f, -roll.hop (now) * size * 0.09f);
    const M m (roll.turn (now));
    // The body's picture sits on whole pixels of the screen, so it stays sharp; the dice moves inside it.
    const float half = unitSize * 1.76f, left = std::floor ((centre.x - half) * scale) / scale, top = std::floor ((centre.y - half) * scale) / scale;
    const int px = (int) std::ceil (2.0f * half * scale) + 1;
    g.setOpacity (1.0f);
    g.drawImageTransformed (body (px, unitSize * scale, { (centre.x - left) * scale, (centre.y - top) * scale }, m, clamp01 (lit)), juce::AffineTransform::scale (1.0f / scale).translated (left, top));
    drawOutlines (g, centre, unitSize, m, lit);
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
}
void drawCheck (juce::Graphics& g, R area, double seconds, juce::Colour colour, float lit)
{
    // Echoes rise from it, each quieter; at rest three of them stand behind it, faint.
    const float size = juce::jmin (area.getWidth(), area.getHeight()), t = (float) juce::jmax (0.0, seconds), w = size * 0.115f;
    const auto line = markLines (area.withSizeKeepingCentre (size, size).reduced (size * 0.1f), true).front();
    const auto ink = colour.interpolatedWith (juce::Colours::white, 0.18f * lit);
    const bool moving = seconds >= 0.0 && t < 0.9f;
    for (int k = 3; k >= 1; --k)
    {
        const float back = seconds >= 0.0 ? smooth (0.9f, 1.4f, t) : 1.0f, wave = clamp01 ((t - 0.09f * (float) k) / 0.7f), s = moving ? wave : 0.55f;
        const float a = moving ? std::sqrt (1.0f - s) * (0.80f - 0.16f * (float) k) * smooth (0.0f, 0.12f, s) : back * (0.40f - 0.10f * (float) k);
        if (a <= 0.01f) continue;
        auto echo = part (line, 0, 1);
        echo.applyTransform (juce::AffineTransform::translation (s * size * 0.05f * (float) k, -s * size * 0.24f * (float) k));
        g.setColour (ink.withMultipliedAlpha (a)); g.strokePath (echo, pen (w * (0.85f - 0.16f * (float) k)));
    }
    g.setColour (ink); g.strokePath (part (line, 0, 1), pen (w));
}
void drawCross (juce::Graphics& g, R area, double seconds, juce::Colour colour, float lit)
{
    // Cut out of a thick plate, it turns once.
    const float size = juce::jmin (area.getWidth(), area.getHeight()), t = (float) juce::jmax (0.0, seconds), w = size * 0.115f;
    const auto r = area.withSizeKeepingCentre (size, size).reduced (size * 0.1f);
    const auto lines = markLines (r, false);
    const auto ink = colour.interpolatedWith (juce::Colours::white, 0.18f * lit);
    const float turn = -0.42f + (seconds >= 0.0 ? tau * easeOutBack (t / 0.95f, 0.8f) : 0.0f), co = std::cos (turn), si = std::sin (turn), thick = size * 0.17f, cx = r.getCentreX();
    constexpr int slices = 14;
    for (int k = 0; k < slices; ++k)   // far to near
    {
        const float f = (float) k / (float) (slices - 1), z = (f - 0.5f) * thick * (co >= 0.0f ? 1.0f : -1.0f);
        juce::Path p;
        for (const auto& l : lines) { p.startNewSubPath (cx + (l.front().x - cx) * co + z * si, l.front().y); p.lineTo (cx + (l.back().x - cx) * co + z * si, l.back().y); }
        g.setColour (k == slices - 1 ? ink.brighter (0.15f + 0.25f * std::abs (co)) : ink.darker (1.1f - 0.5f * f));
        g.strokePath (p, pen (w));
    }
}

// ---- Time and Volume (526) -----------------------------------------------------------------------------------------------------
void drawRings (juce::Graphics& g, R area, double seconds, juce::Colour colour, bool volume, float lit, float alpha, float wide)
{
    // The corner at Time's right (Volume's left) end; between two rings a gap of the same width all along, through which one sees what is behind.
    constexpr int count = 6, steps = 40;
    const float high = juce::jmin (area.getHeight(), area.getWidth() / wide), side = volume ? 1.0f : -1.0f, pitch = high / ((float) count + 0.5f), gap = pitch * 0.26f;
    const P corner (area.getCentreX() - side * high * wide * 0.5f, area.getCentreY() + high * 0.5f);
    const auto ink = colour.brighter (0.10f * lit), white = juce::Colours::white.withAlpha (0.95f);
    const float along = 0.24f + (float) (juce::jmax (0.0, seconds) / ringsPeriod);   // at rest the light stands in the middle
    const auto arc = [&] (juce::Path& p, float r, float out, bool back)
    {
        for (int k = 0; k <= steps; ++k)
        {
            const float a = pi * 0.5f * (float) (back ? steps - k : k) / (float) steps, x = std::sin (a), y = std::cos (a), nx = x, ny = y * wide, n = std::sqrt (nx * nx + ny * ny);   // (from the top down; the way out of an ellipse)
            const P q (corner.x + side * (r * wide * x + out * nx / n), corner.y - (r * y + out * ny / n));
            if (k == 0 && ! back) p.startNewSubPath (q); else p.lineTo (q);
        }
    };
    for (int i = 0; i < count; ++i)
    {
        const float r = pitch * ((float) i + 1.5f), late = 0.48f * (float) (volume ? i : count - 1 - i) / (float) (count - 1), hit = std::pow (0.5f + 0.5f * std::cos (tau * (along - late)), 3.0f);
        juce::Path ring; arc (ring, r, 0.0f, false); if (i > 0) arc (ring, r - pitch, gap, true); else ring.lineTo (corner); ring.closeSubPath();
        const auto light = ink.interpolatedWith (white, 0.62f * hit);
        g.setGradientFill ({ light.withMultipliedAlpha ((0.40f + 0.60f * hit) * alpha), 0.0f, corner.y - r, light.withMultipliedAlpha ((0.08f + 0.16f * hit) * alpha), 0.0f, corner.y, false }); g.fillPath (ring);
    }
}
void drawTimeAndVolume (juce::Graphics& g, R area, double seconds, juce::Colour time, juce::Colour volume, float lit, float wide, float apart)
{
    const float share = (2.0f + apart) * wide, high = juce::jmin (area.getHeight(), area.getWidth() / share); auto r = area.withSizeKeepingCentre (high * share, high);
    drawRings (g, r.removeFromLeft (high * wide), seconds, time, false, lit, 1.0f, wide); drawRings (g, r.removeFromRight (high * wide), seconds, volume, true, lit, 1.0f, wide);
}

// ---- Trigger and routing: the LFO's wave runs into lines that end at the knobs it moves -----------------------------------------
void drawRouting (juce::Graphics& g, R area, const RoutingIcon& now, juce::Colour ink, juce::Colour accent)
{
    // Under the mouse the wave runs. Open: the three lines move over to the left and slide out into three sliders, whose caps are
    // the knobs.
    const float t = (float) juce::jmax (0.0, now.hovered), h = juce::jmin (area.getHeight(), area.getWidth() / 1.5f), w = juce::jmax (1.2f, h * 0.075f), open = now.open;
    const auto r = area.withSizeKeepingCentre (h * 1.5f, h).reduced (w * 0.6f);
    const float x0 = r.getX(), x1 = r.getRight(), W = r.getWidth(), middle = r.getCentreY(), first = r.getY() + w * 1.6f, last = r.getBottom() - w * 1.6f;
    const float split = x0 + W * (0.42f - 0.16f * open), start = x0 + W * 0.46f, rest = x0 + W * 0.955f, foot = x1 - w * 1.6f;
    for (int i = 0; i < 3; ++i)
    {
        static constexpr float set[] { 0.72f, 0.36f, 0.88f };
        const float y = first + (last - first) * (float) i * 0.5f, reach = clamp01 (open * 1.4f - 0.14f * (float) i), end = rest + (start - rest) * open;
        const float sway = 0.05f * std::sin (t * 4.0f + (float) i * 2.0f) * now.lit * clamp01 (open);   // (the mouse over it: the caps move a little)
        const float cap = juce::jmin (foot, rest + (start + (x1 - start) * (set[i] + sway) - rest) * open), track = start + (x1 - w * 0.5f - start) * reach;
        juce::Path p; p.startNewSubPath (split, middle);
        for (int k = 1; k <= 20; ++k) { const float u = (float) k / 20.0f; p.lineTo (split + (end - split) * u, middle + (y - middle) * u * u * (3.0f - 2.0f * u)); }
        g.setColour (ink); g.strokePath (p, pen (w));
        if (reach > 0.02f)
        {
            g.setColour (ink.withMultipliedAlpha (0.45f)); { juce::Path l; l.startNewSubPath (start, y); l.lineTo (track, y); g.strokePath (l, pen (w)); }
            g.setColour (accent); { juce::Path l; l.startNewSubPath (start, y); l.lineTo (juce::jmin (cap, track), y); g.strokePath (l, pen (w)); }
        }
        g.setColour (ink); g.fillEllipse (R (w * 3.1f, w * 3.1f).withCentre ({ cap, y }));
    }
    // The wave: it runs, and squirms for a moment when the mouse comes and at the click; its ends stay where they are.
    const float c = (float) juce::jmax (0.0, now.clicked), squirm = std::exp (-3.0f * t) * std::sin (20.0f * t) * smooth ((float) routingPeriod, 0.5f, t) + (now.clicked >= 0.0 ? std::exp (-4.0f * c) * std::sin (24.0f * c) * smooth (0.9f, 0.6f, c) : 0.0f);
    const float phase = t * tau / (float) routingPeriod * smooth (0.0f, 0.3f, t), tall = r.getHeight() * (0.27f + 0.08f * squirm);
    juce::Path wave;
    for (int k = 0; k <= 48; ++k) { const float u = (float) k / 48.0f; const P q (x0 + (split - x0) * u, middle - std::sin (u * tau - phase) * tall * smooth (0.0f, 0.14f, u) * smooth (1.0f, 0.86f, u)); if (k == 0) wave.startNewSubPath (q); else wave.lineTo (q); }
    g.setColour (accent); g.strokePath (wave, pen (w * 1.2f));
}
}

namespace triad::moving
{
void MovingButton::frame (double time)
{
    const double dt = juce::jlimit (0.0, 0.1, time - now);
    now = time;
    if (! isShowing()) return;
    step();
    const bool over = isEnabled() && (isOver() || isDown()), working = busy();
    const float target = over || working ? 1.0f : 0.0f, before = lit;   // (lit until it has done what it was asked)
    lit = target > lit ? juce::jmin (target, lit + (float) dt / 0.10f) : juce::jmax (target, lit - (float) dt / 0.20f);
    bool moving = working || ! juce::exactlyEqual (before, lit);
    if (begun >= 0.0)
    {
        moving = true;
        // The mouse has left: on to the next moment at which it looks as it does at rest.
        if (! over && std::floor ((now - begun) / period()) > std::floor ((now - dt - begun) / period())) begun = -1.0;
    }
    if (moving || wasMoving) repaint();   // (once more when it stops: as it stays)
    wasMoving = moving;
}
void DiceButton::paintDice (juce::Graphics& g, juce::Rectangle<float> r)
{
    drawDice (g, r, roll, now, lit);
}
}
