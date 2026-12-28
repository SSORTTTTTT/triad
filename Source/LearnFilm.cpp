#include "LearnFilm.h"
#include "Stitch/StitchWidgets.h"
#include <cmath>

namespace triad::learnFilm
{
namespace
{
using G = juce::Graphics; using P = juce::Point<float>; using R = juce::Rectangle<float>; using C = juce::Colour; using Path = juce::Path; using Stroke = juce::PathStrokeType;
constexpr float pi = juce::MathConstants<float>::pi, tau = 2.0f * pi, spark = 2.75f, take = 5.3f, onePass = 3.5f;
const R win { 18, 18, 264, 240 }, plugScreen { 34, 60, 232, 88 }, lfoScreen { 34, 56, 232, 122 }; const P hotKnob { 18 + 264 * (0.145f + 0.2367f * 2), 18 + 240 * 0.755f }; constexpr float knobSize = 264 * 0.083f;
C white (float a) { return C (0xffffffff).withAlpha (juce::jlimit (0.0f, 1.0f, a)); }
float ease (double t, double a, double b) { const double q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (q * q * (3 - 2 * q)); }
float mix (float a, float b, float t) { return a + (b - a) * t; } P mix (P a, P b, float t) { return a + (b - a) * t; }
float random (int i) { const double v = std::sin (i * 12.9898 + 4.1) * 43758.5453; return (float) (v - std::floor (v)); }
// The LFO's wave.
float wave (double u) { u -= std::floor (u); static const P p[] { { 0, .1f }, { .25f, 1 }, { .25f, .25f }, { .5f, .85f }, { .5f, 0 }, { .625f, .6f }, { .625f, .2f }, { .75f, .9f }, { .75f, .35f }, { 1, .1f } }; for (int i = 1; i < 10; ++i) if (u <= p[i].x && p[i].x > p[i - 1].x) return mix (p[i - 1].y, p[i].y, (float) (u - p[i - 1].x) / (p[i].x - p[i - 1].x)); return p[9].y; }
P onWave (R in, double u) { return { in.getX() + in.getWidth() * (float) u, in.getBottom() - in.getHeight() * wave (juce::jmin (.9999, u)) }; }
// A window turned a little, as a screen that faces us.
struct Camera
{
    float yaw = 0, pitch = 0, s = 1, ox = 0, oy = 0, z0 = 0, px = 150, py = 138, ps = 1; double m[9] {};   // px, py, ps: where in the turning space the window stands, and how large
    void set()
    {
        constexpr double f = 760, cx = 150, c2 = 138; const double cy = std::cos (yaw), sy = std::sin (yaw), cp = std::cos (pitch), sp = std::sin (pitch); const double a0 = -cy * cx + sy * z0, bx = sp * sy, b0 = -bx * cx - cp * c2 - sp * cy * z0, wx = cp * sy / f, wy = -sp / f, w0 = 1 - (cp * sy * cx - sp * c2 + cp * cy * z0) / f;
        m[6] = wx; m[7] = wy; m[8] = w0; m[0] = s * cy + (150 + ox) * wx; m[1] = (150 + ox) * wy; m[2] = s * a0 + (150 + ox) * w0; m[3] = s * bx + (138 + oy) * wx; m[4] = s * cp + (138 + oy) * wy; m[5] = s * b0 + (138 + oy) * w0;
        for (int r = 0; r < 3; ++r) { const double u = m[r * 3], v = m[r * 3 + 1]; m[r * 3 + 2] += u * (px - 150 * ps) + v * (py - 138 * ps); m[r * 3] = u * ps; m[r * 3 + 1] = v * ps; }
    }
    P to (P q) const { const double w = m[6] * q.x + m[7] * q.y + m[8]; return { (float) ((m[0] * q.x + m[1] * q.y + m[2]) / w), (float) ((m[3] * q.x + m[4] * q.y + m[5]) / w) }; }
    Camera at (float z) const { Camera c (*this); c.z0 += z; c.set(); return c; }
    void centre (P k, float in) { ox = oy = 0; set(); const P a = to (k); ox = (150 - a.x) * in; oy = (138 - a.y) * in; set(); }   // moved so that this place comes to the middle
};
// Draws flat shapes as they lie in that window.
struct Pen
{
    G& g; const Camera& c;
    void fill (const Path& flat, C colour) const
    {
        if (colour.getAlpha() == 0) return; Path p; Path::Iterator i (flat); while (i.next()) switch (i.elementType) { case Path::Iterator::startNewSubPath: p.startNewSubPath (c.to ({ i.x1, i.y1 })); break; case Path::Iterator::lineTo: p.lineTo (c.to ({ i.x1, i.y1 })); break; case Path::Iterator::quadraticTo: p.quadraticTo (c.to ({ i.x1, i.y1 }), c.to ({ i.x2, i.y2 })); break; case Path::Iterator::cubicTo: p.cubicTo (c.to ({ i.x1, i.y1 }), c.to ({ i.x2, i.y2 }), c.to ({ i.x3, i.y3 })); break; case Path::Iterator::closePath: p.closeSubPath(); break; }
        p.setUsingNonZeroWinding (flat.isUsingNonZeroWinding()); g.setColour (colour); g.fillPath (p);
    }
    void stroke (const Path& flat, C colour, float w) const { Path s; Stroke (w, Stroke::curved, Stroke::rounded).createStrokedPath (s, flat, {}, 3.0f); fill (s, colour); }
    void rect (R r, C colour, float corner = 0) const { Path p; if (corner > 0) p.addRoundedRectangle (r, corner); else p.addRectangle (r); fill (p, colour); }
    void frame (R r, float corner, C colour, float w) const { Path p; p.addRoundedRectangle (r, corner); stroke (p, colour, w); }
    void dot (P at, float size, C colour) const { Path p; p.addEllipse (R (size, size).withCentre (at)); fill (p, colour); }
    void ring (P at, float size, C colour, float w) const { Path p; p.addEllipse (R (size, size).withCentre (at)); stroke (p, colour, w); }
    void line (P a, P b, C colour, float w) const { Path p; p.startNewSubPath (a); p.lineTo (b); stroke (p, colour, w); }
    void text (const juce::String& t, P left, float size, C colour, bool right = false) const { const auto f = stitch::body (size, true); juce::GlyphArrangement a; a.addLineOfText (f, t, left.x - (right ? juce::GlyphArrangement::getStringWidth (f, t) : 0.0f), left.y + (f.getAscent() - f.getDescent()) * 0.5f); Path p; a.createPath (p); fill (p, colour); }
};
void window (const Pen& p, float a)
{
    p.rect (win, C (0xff0b0b0d).withMultipliedAlpha (a), 13); p.frame (win, 13, white (.62f * a), 2); p.rect ({ win.getX() + 1, win.getY() + 27, win.getWidth() - 2, 1.2f }, white (.13f * a)); for (int i = 0; i < 3; ++i) p.dot ({ win.getX() + 16 + 12 * (float) i, win.getY() + 14 }, 6.6f, white ((i == 0 ? .5f : .26f) * a)); p.rect (R (58, 4.6f).withCentre ({ win.getCentreX(), win.getY() + 14 }), white (.22f * a), 2.3f);
}
void knob (const Pen& p, P c, float r, float v, float lit, C lamp, float a)
{
    if (a <= .004f) return; const float a0 = -2.35f, a1 = 2.35f, th = a0 + (a1 - a0) * juce::jlimit (0.0f, 1.0f, v), w = juce::jmax (1.6f, r * .15f), b = r * .70f; const C on = white (.92f).interpolatedWith (lamp, lit).withMultipliedAlpha (a); const P d (std::sin (th), -std::cos (th));
    { Path t; t.addCentredArc (c.x, c.y, r, r, 0, a0, a1, true); p.stroke (t, white (.20f * a), w); } { Path t; t.addCentredArc (c.x, c.y, r, r, 0, a0, th, true); p.stroke (t, on, w); } p.dot (c, 2 * b, C (0xff1b1b1f).withMultipliedAlpha (a)); p.ring (c, 2 * b, white (.34f * a), 1.2f); p.line (c + d * (b * .30f), c + d * (b * .82f), on, w * 1.15f);
}
// The plug-in's: a curve that bends with the knob, and four knobs.
void plugFace (const Pen& p, float v, float litBy, float others, double t, C lamp, float a)
{
    window (p, a); p.rect (plugScreen, white (.055f * a), 7); const float o = a * others; const R r = plugScreen; const P m = r.getCentre(); p.rect ({ m.x - .6f, r.getY() + 6, 1.2f, r.getHeight() - 12 }, white (.10f * o)); p.rect ({ r.getX() + 8, m.y - .6f, r.getWidth() - 16, 1.2f }, white (.10f * o)); p.line ({ r.getX() + 12, r.getBottom() - 8 }, { r.getRight() - 12, r.getY() + 8 }, white (.16f * o), 1.2f);
    const auto on = [&] (float u) { return P (m.x + (r.getWidth() * .5f - 12) * u, m.y - r.getHeight() * .40f * std::tanh (u * (1 + 8 * v))); }; Path c; for (int i = 0; i <= 90; ++i) { const P q = on ((float) i / 45 - 1); if (i) c.lineTo (q); else c.startNewSubPath (q); } p.stroke (c, white (.85f * o), 2.2f); p.dot (on (std::sin (tau * (float) t * .9f)), 7, white (o));
    for (int i = 0; i < 4; ++i) if (i != 2) knob (p, { win.getX() + win.getWidth() * (.145f + .2367f * (float) i), win.getY() + win.getHeight() * .755f }, knobSize, .25f + .17f * (float) i, 0, lamp, o * .85f); knob (p, hotKnob, knobSize, v, litBy, lamp, a);
}
// The LFO's own: its wave, and under it the knob it moves.
void lfoFace (const Pen& p, double phase, float v, C lamp, float a, const juce::String& name)
{
    window (p, a); const R r = lfoScreen, in = r.reduced (9, 11); p.rect (r, white (.055f * a), 7); for (int i = 0; i <= 8; ++i) p.rect ({ in.getX() + in.getWidth() * (float) i / 8 - .5f, r.getY() + 4, 1, r.getHeight() - 8 }, white ((i % 4 == 0 ? .13f : .06f) * a));
    Path w; for (int i = 0; i <= 240; ++i) { const P q = onWave (in, i / 240.0); if (i) w.lineTo (q); else w.startNewSubPath (q); } Path f (w); f.lineTo (in.getRight(), r.getBottom() - 3); f.lineTo (in.getX(), r.getBottom() - 3); f.closeSubPath(); p.fill (f, lamp.withMultipliedAlpha (.17f * a)); p.stroke (w, lamp.withMultipliedAlpha (a), 2.3f);
    const double u = phase - std::floor (phase); const P z = onWave (in, u); p.rect ({ z.x - .6f, r.getY() + 4, 1.2f, r.getHeight() - 8 }, white (.20f * a)); p.line ({ 150, 181 }, { 150, 193 }, lamp.withMultipliedAlpha (.7f * a), 1.8f); knob (p, { 150, 217 }, 19, v, 1, lamp, a); p.text (name, { 36, 217 }, 14, white (.8f * a)); p.text (juce::String (juce::roundToInt (v * 100)) + "%", { 264, 217 }, 14, lamp.withMultipliedAlpha (a), true);
}
// Its wave stands up out of the screen.
void standing (G& g, const Camera& c, float h, double phase, C lamp, float a)
{
    if (h < .4f || a <= 0) return; const R in = lfoScreen.reduced (9, 11); const Camera top = c.at (h); constexpr int n = 120; P low[n + 1], up[n + 1]; float y[n + 1]; for (int i = 0; i <= n; ++i) { const P q = onWave (in, (double) i / n); y[i] = q.y; low[i] = c.to (q); up[i] = top.to (q); }
    for (int k = 0; k < n; ++k) { const int i = c.yaw > 0 ? n - 1 - k : k; Path p; p.startNewSubPath (low[i]); p.lineTo (low[i + 1]); p.lineTo (up[i + 1]); p.lineTo (up[i]); p.closeSubPath(); g.setColour (lamp.interpolatedWith (juce::Colours::black, .42f + .26f * juce::jlimit (-1.0f, 1.0f, (y[i + 1] - y[i]) * .225f)).withMultipliedAlpha (.88f * a)); g.fillPath (p); g.strokePath (p, Stroke (.5f)); }
    Path e; e.startNewSubPath (up[0]); for (int i = 1; i <= n; ++i) e.lineTo (up[i]); g.setColour (lamp.brighter (.35f).withMultipliedAlpha (a)); g.strokePath (e, Stroke (2.3f, Stroke::curved, Stroke::rounded)); if (phase < 0) return; const P z = top.to (onWave (in, phase - std::floor (phase))); g.setColour (lamp.withMultipliedAlpha (.35f * a)); g.fillEllipse (R (19, 19).withCentre (z)); g.setColour (white (a)); g.fillEllipse (R (9.5f, 9.5f).withCentre (z));
}
Path outline (const Camera& c, R r, float corner) { Path flat; flat.addRoundedRectangle (r, corner); Path p; juce::PathFlatteningIterator i (flat, {}, .4f); bool on = false; while (i.next()) { if (! on) { p.startNewSubPath (c.to ({ i.x1, i.y1 })); on = true; } p.lineTo (c.to ({ i.x2, i.y2 })); } p.closeSubPath(); return p; }
void slab (G& g, const Camera& c, float a) { constexpr float deep = 9; for (float z = -deep; z < 0; z += 1.5f) { g.setColour (C (0xff101013).interpolatedWith (C (0xff3a3a42), 1 + z / deep).withMultipliedAlpha (a)); g.fillPath (outline (c.at (z), win, 13)); } g.setColour (white (.30f * a)); g.strokePath (outline (c.at (-deep), win, 13), Stroke (1.1f)); }
}
void draw (G& g, P topLeft, double t, C lamp, float opacity, const juce::String& name)
{
    G::ScopedSaveState all (g); g.addTransform (juce::AffineTransform::translation (topLeft.x, topLeft.y)); t = std::fmod (juce::jmax (0.0, t), length);
    const float open = ease (t, 0, .5), in = ease (t, 1.15, 1.85) * (1 - ease (t, 3.05, 3.85)), out = (1 - ease (t, length - .45, length - .05)) * opacity, apart = ease (t, 3.95, 5.1), zoom = 1 + 1.2f * in, birth = mix (.55f, 1, open) + .03f * std::sin (open * pi), a = juce::jmin (1.0f, open * 1.5f) * out;
    const double phase = juce::jmax (0.0, t - take) / onePass; const float turned = .16f + .64f * ease (t, 2.05, 2.75), v = t < take - .5 ? turned : mix (turned, .10f + .80f * wave (phase), ease (t, take - .5, take));
    Camera c; c.yaw = mix (-.44f, .44f, ease (t, .2, length - .3)); c.pitch = .15f; c.s = zoom * birth * .97f; c.ps = mix (1, .70f, apart); c.px = mix (150, 108, apart); c.py = mix (138, 94, apart); c.z0 = -34 * apart; c.centre (hotKnob, in);
    Path box; if (in > .001f) box.addRoundedRectangle (-4, -4, 308, 284, 16); else box.addRectangle (-24, -12, 352, 300); g.reduceClipRegion (box);
    slab (g, c, a); plugFace ({ g, c }, v, ease (t, spark - .08, spark + .08), 1 - .4f * ease (t, spark + .1, spark + .5), t, lamp, a); const P spot = c.to (hotKnob); const float r = knobSize * zoom;
    if (apart > 0) { const float la = ease (t, 4.0, 4.6) * out; Camera n (c); n.ox = n.oy = 0; n.ps = mix (.86f, .74f, apart); n.px = mix (140, 184, apart); n.py = mix (150, 176, apart); n.z0 = mix (-30, 74, apart); n.s = birth * .97f; n.set(); g.setColour (juce::Colours::black.withAlpha (.45f * la)); g.fillPath (outline (n.at (-12), win.expanded (3), 14)); slab (g, n, la); lfoFace ({ g, n }, phase, v, lamp, la, name); standing (g, n, 34 * ease (t, 4.95, 5.55), t > take ? phase : -1.0, lamp, la); }
    if (const double since = t - spark; since >= 0 && since <= .8)   // the spark
    {
        const float q = (float) (since / .8), e = 1 - (1 - q) * (1 - q), far = juce::jmin (r * 2.1f, 128.0f); g.setGradientFill ({ lamp.withMultipliedAlpha (.42f * (1 - q) * (1 - q) * opacity), spot.x, spot.y, lamp.withAlpha (0.0f), spot.x + far, spot.y, true }); g.fillEllipse (R (2 * far, 2 * far).withCentre (spot)); g.setColour (lamp.withMultipliedAlpha (.9f * (1 - q) * opacity)); const float big = juce::jmin (r * (1 + 1.3f * e), r + 46 * e); g.drawEllipse (R (2 * big, 2 * big).withCentre (spot), 2.2f * (1 - q) + .4f);
        for (int i = 0; i < 10; ++i) { const float th = (float) i * pi / 5, s0 = juce::jmin (r, 40.0f), at0 = r - s0; const P d (std::sin (th), -std::cos (th)); g.setColour (white (.9f * (1 - q) * opacity)); Path p; p.startNewSubPath (spot + d * (at0 + s0 * (1.45f + .9f * e))); p.lineTo (spot + d * (at0 + s0 * (1.62f + 1.25f * e))); g.strokePath (p, Stroke (1.8f, Stroke::curved, Stroke::rounded)); }
        if (since < .6) { const float k = (float) (since / .6); for (int i = 0; i < 22; ++i) { const float th = tau * (random (i) + (float) i) / 22, d = r * (1.2f + (1.1f + 1.9f * random (i + 40)) * (1 - (1 - k) * (1 - k))), s = (3.4f + 2.4f * random (i + 80)) * (1 - .6f * k); g.setColour ((i % 3 ? lamp.brighter (.3f) : white (1)).withMultipliedAlpha ((1 - k) * opacity)); g.fillEllipse (R (s, s).withCentre (spot + P (std::cos (th), std::sin (th)) * d)); } }
    }
    if (t < 3.4)   // the mouse: to the knob, holds and turns it, and away
    {
        const P aim = spot + P (5, 6), held = spot + P (std::sin (-2.35f + 4.7f * v), -std::cos (-2.35f + 4.7f * v)) * (r * .55f), at = t < 1.15 ? mix (P (262, 262), aim, ease (t, .5, 1.1)) : t < 2.0 ? mix (aim, held, ease (t, 1.6, 2.0)) : t < 2.9 ? held : mix (held, P (292, 270), ease (t, 2.9, 3.4)); Path p; p.startNewSubPath (at); for (auto q : { P (0, 17), P (4.2f, 13.4f), P (6.8f, 19.2f), P (9.7f, 17.9f), P (7.1f, 12.2f), P (12.4f, 11.8f) }) p.lineTo (at + q); p.closeSubPath(); const float m = juce::jmin (1.0f, open * 2) * (1 - ease (t, 3.2, 3.4)) * opacity; g.setColour (white (m)); g.fillPath (p); g.setColour (juce::Colours::black.withAlpha (m)); g.strokePath (p, Stroke (1.1f, Stroke::curved));
        if (t >= 2.0 && t < 2.45) { const float q = (float) ((t - 2.0) / .45); g.setColour (white (.55f * (1 - q) * opacity)); g.drawEllipse (R (10 + 26 * q, 10 + 26 * q).withCentre (at), 1.6f); }
    }
}
}
