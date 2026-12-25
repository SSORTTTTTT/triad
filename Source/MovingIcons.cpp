#include "MovingIcons.h"
#include "Stitch/StitchBridge.h"
#include <cmath>
#include <vector>

// Thomas's picks of 25 Dec 2026 (dice 13 "Lines", made flatter; check 9 "Echoes up"; X 4 "Turns, solid"; icon 7 "Two lenses");
// the others he chose from are in the history of this file and of Tests/IconSheets.h.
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
// Where a point of the dice is in the picture .
struct Seen   // (parallel lines, no perspective: flatter)
{
    Seen (P c, float u, Turn q) : m (q), centre (c), unitSize (u) {}
    P operator() (V p) const { const V w = m.out (p); return { centre.x + w.x * unitSize, centre.y - w.y * unitSize }; }
    M m; P centre; float unitSize;
};
V onFace (int axis, float sign, float u, float v, float height = 1.0f) { return axis == 2 ? V { u, v, sign * height } : axis == 0 ? V { sign * height, u, v } : V { v, sign * height, u }; }
// The outlines and the dots of the faces that look this way.
void drawLined (juce::Graphics& g, P centre, float unitSize, Turn turn, juce::Colour accent, float lit)
{
    const Seen see (centre, unitSize, turn);
    struct Side { int number, axis; float sign, towards; };
    std::vector<Side> sides;
    for (int axis = 0; axis < 3; ++axis) for (float sign : { -1.0f, 1.0f })
    {
        const int number = axis == 2 ? (sign > 0 ? 1 : 6) : axis == 0 ? (sign > 0 ? 2 : 5) : (sign > 0 ? 3 : 4);
        const V n = see.m.out (onFace (axis, sign, 0, 0));
        sides.push_back ({ number, axis, sign, n.z });
    }
    std::sort (sides.begin(), sides.end(), [] (const Side& a, const Side& b) { return a.towards < b.towards; });
    const float w = juce::jmax (1.1f, unitSize * 0.095f);
    const auto colour = accent.brighter (0.15f + 0.3f * lit);
    for (const auto& s : sides)
    {
        if (s.towards <= 0.02f) continue;
        juce::Path outline;
        const float in = 1.0f - cornerSize, h = 0.985f;
        for (int corner = 0; corner < 4; ++corner) for (int k = 0; k <= 6; ++k)
        {
            const float a = (float) corner * pi * 0.5f + (float) k / 6.0f * pi * 0.5f, cu = (corner == 0 || corner == 3) ? in : -in, cv = corner < 2 ? in : -in;
            const auto p = see (onFace (s.axis, s.sign, cu + std::cos (a) * cornerSize, cv + std::sin (a) * cornerSize, h));
            if (corner == 0 && k == 0) outline.startNewSubPath (p); else outline.lineTo (p);
        }
        outline.closeSubPath();
        g.setColour (colour); g.strokePath (outline, pen (w));
        g.setColour (juce::Colours::white.withAlpha (0.95f * clamp01 (s.towards * 3.0f)));
        const float size = (s.number == 1 ? 0.27f : 0.195f) * 0.9f;
        for (const auto& c : dotsOf (s.number))
        {
            juce::Path dot;
            for (int k = 0; k < 20; ++k) { const float a = tau * (float) k / 20.0f; const auto p = see (onFace (s.axis, s.sign, c.x + std::cos (a) * size, c.y + std::sin (a) * size)); if (k == 0) dot.startNewSubPath (p); else dot.lineTo (p); }
            dot.closeSubPath();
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
void drawDice (juce::Graphics& g, R area, const DiceRoll& roll, double now, juce::Colour accent, float lit)
{
    // (turning, its corners reach a fifth further than at rest)
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    drawLined (g, area.getCentre().translated (0.0f, -roll.hop (now) * size * 0.09f), size * unitShare, roll.turn (now), accent, lit);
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

// ---- Two colours mixing ----------------------------------------------------------------------------------------------------
void drawLenses (juce::Graphics& g, R area, double seconds, juce::Colour a, juce::Colour b, float lit)
{
    // Two lenses, and where they overlap both lights add up; they slide into each other and apart.
    const float t = (float) juce::jmax (0.0, seconds), h = juce::jmin (area.getHeight(), area.getWidth() / 1.6f), radius = h * 0.46f;
    const float apart = h * (0.30f - 0.20f * (0.5f - 0.5f * std::cos (t * tau / (float) lensPeriod)));
    const auto c = area.getCentre();
    const auto A = a.brighter (0.10f * lit), B = b.brighter (0.10f * lit);
    juce::Path left, right;
    left.addEllipse (R (radius * 2, radius * 2).withCentre ({ c.x - apart, c.y })); right.addEllipse (R (radius * 2, radius * 2).withCentre ({ c.x + apart, c.y }));
    g.setColour (A.withMultipliedAlpha (0.92f)); g.fillPath (left);
    g.setColour (B.withMultipliedAlpha (0.92f)); g.fillPath (right);
    // (the overlap: two arcs that meet at the crossings)
    const float half = std::acos (juce::jlimit (0.0f, 1.0f, apart / radius));
    juce::Path both;
    both.addCentredArc (c.x - apart, c.y, radius, radius, 0.0f, pi * 0.5f - half, pi * 0.5f + half, true);
    both.addCentredArc (c.x + apart, c.y, radius, radius, 0.0f, pi * 1.5f - half, pi * 1.5f + half, false);
    both.closeSubPath();
    const auto sum = [] (float x, float y) { return 1.0f - (1.0f - x) * (1.0f - y) * 0.8f; };
    g.setColour (juce::Colour::fromFloatRGBA (sum (A.getFloatRed(), B.getFloatRed()), sum (A.getFloatGreen(), B.getFloatGreen()), sum (A.getFloatBlue(), B.getFloatBlue()), 1.0f));
    g.fillPath (both);
}

// ---- Trigger and routing: the LFO's wave runs into lines that end at the knobs it moves -----------------------------------------
void drawRouting (juce::Graphics& g, R area, double seconds, juce::Colour ink, juce::Colour accent)
{
    const bool on = seconds >= 0.0;
    const float t = (float) juce::jmax (0.0, seconds), h = juce::jmin (area.getHeight(), area.getWidth() / 1.5f), w = juce::jmax (1.2f, h * 0.075f);
    const auto r = area.withSizeKeepingCentre (h * 1.5f, h).reduced (w * 0.6f);
    const P start (r.getX() + r.getWidth() * 0.44f, r.getCentreY());
    const auto knob = [&] (int i) { return P (r.getRight() - w * 1.6f, r.getY() + w * 1.6f + (r.getHeight() - w * 3.2f) * (float) i * 0.5f); };
    const auto along = [&] (P to, float u) { return P (start.x + (to.x - start.x) * u, start.y + (to.y - start.y) * u * u * (3.0f - 2.0f * u)); };
    g.setColour (ink);
    for (int i = 0; i < 3; ++i)
    {
        juce::Path p; p.startNewSubPath (start);
        for (int k = 1; k <= 20; ++k) p.lineTo (along (knob (i), (float) k / 20.0f));
        g.strokePath (p, pen (w)); g.fillEllipse (R (w * 3.0f, w * 3.0f).withCentre (knob (i)));
    }
    {
        // the wave: running, its end stays where the lines begin
        const float phase = on ? -t * tau / (float) routingPeriod * smooth (0.0f, 0.3f, t) : 0.0f;
        juce::Path p;
        for (int k = 0; k <= 40; ++k) { const float u = (float) k / 40.0f; const P q (r.getX() + (start.x - r.getX()) * u, start.y - std::sin (phase + u * tau) * h * 0.24f * smooth (1.0f, 0.72f, u)); if (k == 0) p.startNewSubPath (q); else p.lineTo (q); }
        g.setColour (accent); g.strokePath (p, pen (w * 1.15f));
    }
    if (! on) return;
    for (int i = 0; i < 3; ++i)   // what it sends, on its way
    {
        const float u = (std::fmod (t, (float) routingPeriod) - 0.13f * (float) i) / 0.75f;
        if (u <= 0.0f || u >= 1.0f) continue;
        g.setColour (juce::Colours::white.withAlpha (juce::jmin (1.0f, 3.0f * std::sin (pi * u)))); g.fillEllipse (R (w * 1.9f, w * 1.9f).withCentre (along (knob (i), u)));
    }
}
}

namespace triad::moving
{
juce::TooltipWindow* MovingButton::hoverText() const
{
    // The plug-in's window holds it; in a DAW that window lies in another one, so not simply the outermost.
    for (auto* window = getParentComponent(); window != nullptr; window = window->getParentComponent())
        for (auto* c : window->getChildren()) if (auto* tips = dynamic_cast<juce::TooltipWindow*> (c)) return tips;
    return nullptr;
}
void MovingButton::frame (double time)
{
    const double dt = juce::jlimit (0.0, 0.1, time - now);
    now = time;
    if (! isShowing()) return;
    // Under the mouse for a moment: what it does (sooner than the other hover texts).
    overFor = isOver() && ! isDown() ? overFor + dt : 0.0;
    if (overFor > 0.35 && ! told)
    {
        told = true;
        if (auto* tips = hoverText(); tips != nullptr && getTooltip().isNotEmpty()) tips->displayTip (localPointToGlobal (getLocalBounds().getCentre()), getTooltip());   // (TriadLook puts it beside the icon)
    }
    if (told && ! isOver()) { told = false; if (auto* tips = hoverText()) tips->hideTip(); }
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
    drawDice (g, r, roll, now, stitch::accent(), lit);
}
}
