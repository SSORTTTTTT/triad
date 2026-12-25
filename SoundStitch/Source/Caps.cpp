// V12: the knob he picked (17: seen a little from above, ribbed, a metal edge, a short light on the ring) and the slider's cap (16: a mixing
// board's, scooped, with metal ends). What doesn't change is drawn once and kept as a picture; the light, the line and the slit are drawn live
#include "NightIcons.h"
#include "Solid.h"
#include "Ui.h"
#include <map>

namespace ss::ui
{
FaderLook& faderLook() { static FaderLook l; return l; }
namespace
{
using d = double; using P = juce::Point<float>; using R = juce::Rectangle<float>;
constexpr d TAU = 6.283185307179586, LX = -0.58, LY = -0.81;     // the light comes from the upper left
P pt (d x, d y) { return { (float) x, (float) y }; }
d mixd (d a, d b, d t) { return a + (b - a) * t; }
d fract (d v) { return v - std::floor (v); }
d clp (d v, d a = 0, d b = 1) { return v < a ? a : v > b ? b : v; }
juce::Colour grey (d v) { v = clp (v); return juce::Colour ((juce::uint8) (255 * v), (juce::uint8) (255 * v), (juce::uint8) (juce::jmin (255.0, 255 * v * 1.05 + 1))); }
P on (P c, d r, d a) { return pt (c.x + r * std::sin (a), c.y - r * std::cos (a)); }
struct Shot { juce::Image im; float ox = 0, oy = 0, px = 1; };
void put (juce::Graphics& g, const Shot& s, P c, float zoom = 1.0f) { g.setOpacity (1.0f); g.drawImageTransformed (s.im, juce::AffineTransform::translation (-s.ox, -s.oy).scaled (zoom / s.px).translated (c.x, c.y)); }
// "Knobs and sliders" in the settings: the greys take that colour
void tint (juce::Image& im, float middle)
{
    const auto c = nightColours()[NightColours::knobs]; if (c == standardNight()[NightColours::knobs]) return; const float k[] { c.getFloatRed() / middle, c.getFloatGreen() / middle, c.getFloatBlue() / middle };
    for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) { const auto p = im.getPixelAt (x, y); if (p.getAlpha() == 0) continue; const float v = p.getFloatRed(), hi = v * v; auto f = [&] (int i) { return juce::jlimit (0.0f, 1.0f, v * k[i] * (1.0f - hi) + v * hi); }; im.setPixelAt (x, y, juce::Colour::fromFloatRGBA (f (0), f (1), f (2), p.getFloatAlpha())); }
}
juce::uint32 tintKey() { return nightColours()[NightColours::knobs].getARGB(); }

// ---- the knob ----
constexpr int ribs = 26, phases = 6; constexpr d squash = 0.93;
d outline (d a) { const d t = std::abs (fract (a * ribs / TAU) - 0.5) * 2; return 1 - 0.10 * (t < 0.34 ? std::pow (std::cos (TAU / 4 * t / 0.34), 0.7) : 0); }
Shot makeKnob (float rr, float px, int phase)
{
    const float half = rr * 1.15f; Shot s { juce::Image (juce::Image::ARGB, juce::jmax (2, (int) std::ceil (half * 2 * px)), juce::jmax (2, (int) std::ceil (half * 2.1f * px)), true), 0, 0, px }; s.ox = s.oy = half * px; juce::Graphics g (s.im); g.addTransform (juce::AffineTransform::scale (px)); const P c (half, half);
    const d Rc = rr * 0.64, h = rr * 0.27, up = h * 0.55, turn = TAU / ribs * phase / phases; const P t = pt (c.x, c.y - up); auto disc = [] (P m, d r, d q) { return R ((float) (2 * r), (float) (2 * r * q)).withCentre (m); };
    for (int q = 0; q < 3; ++q) for (int k = 7; k >= 0; --k) { g.setColour (juce::Colours::black.withAlpha (0.068f)); g.fillEllipse (disc (pt (c.x + rr * 0.35 * q * 0.22, c.y + rr * (0.12 + 0.35 * q * 0.26)), Rc * (1 - 0.03 * q) * (1 + 0.075 * k), 0.96)); }
    g.setColour (grey (0.03)); g.fillEllipse (disc (pt (t.x, t.y + h), Rc * 1.08, squash));
    // the ribbed wall, every little face as bright as it looks towards the light
    const int n = ribs * 12; auto at = [&] (d a, d k, d y) { const d r = Rc * outline (a - turn) * k; return pt (t.x + r * std::sin (a), t.y - r * std::cos (a) * squash + y); }; std::vector<std::pair<d, int>> o; for (int i = 0; i < n; ++i) o.push_back ({ -std::cos (TAU * (i + 0.5) / n), i }); std::sort (o.begin(), o.end());
    for (auto& w : o)
    {
        const d a = TAU * w.second / n, b = TAU * (w.second + 1.12) / n, my = -std::cos ((a + b) / 2), mx = std::sin ((a + b) / 2); if (my < -0.35) continue; const P p = at (a, 1, 0), q = at (b, 1, 0); d nx = q.y - p.y, ny = -(q.x - p.x); const d l = std::hypot (nx, ny) + 1e-9; nx /= l; ny /= l; if (nx * mx + ny * my < 0) { nx = -nx; ny = -ny; }
        const P p2 = at (a, 1.08, h), q2 = at (b, 1.08, h); juce::Path f; f.startNewSubPath (p); f.lineTo (q); f.lineTo (q2); f.lineTo (p2); f.closeSubPath(); const d side = juce::jmax (0.0, nx * -0.75 + ny * 0.25); g.setGradientFill (juce::ColourGradient (grey (0.105 + 0.30 * side * 1.2), pt (t.x, p.y), grey (0.105 * 0.35), pt (t.x, p2.y), false)); g.fillPath (f);
    }
    { juce::Path p; for (int i = 0; i <= 360; ++i) { const P z = at (TAU * i / 360, 1, 0); if (i) p.lineTo (z); else p.startNewSubPath (z); } p.closeSubPath(); g.setGradientFill (juce::ColourGradient (grey (0.27), pt (t.x + Rc * LX, t.y + Rc * LY), grey (0.085), pt (t.x - Rc * LX, t.y - Rc * LY), false)); g.fillPath (p); g.setColour (grey (0.40).withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (rr * 0.02f)); }
    for (int i = 0; i < 120; ++i) { const d a = TAU * i / 120, b = TAU * (i + 1.1) / 120, m = (a + b) / 2, li = std::sin (m) * LX - std::cos (m) * LY, v = 0.10 + 0.75 * std::pow (juce::jmax (0.0, li), 2.2) + 0.75 * 0.45 * std::pow (juce::jmax (0.0, -li), 5), r = Rc * 0.93; juce::Path f; f.startNewSubPath (pt (t.x + r * std::sin (a), t.y - r * std::cos (a) * squash)); f.lineTo (pt (t.x + r * std::sin (b), t.y - r * std::cos (b) * squash)); g.setColour (grey (v)); g.strokePath (f, juce::PathStrokeType (rr * 0.075f)); }
    { const d r = Rc * 0.88; g.setGradientFill (juce::ColourGradient (grey (0.17), pt (t.x + r * LX, t.y + r * LY * squash), grey (0.07), pt (t.x - r * LX, t.y - r * LY * squash), false)); g.fillEllipse (disc (t, r, squash)); }
    tint (s.im, 0.115f); return s;
}
const Shot& knobShot (float rr, float px, int phase)
{
    using Key = std::tuple<int, int, int, juce::uint32>; static std::map<Key, Shot> all; if (all.size() > 400) all.clear(); auto& s = all[Key { juce::roundToInt (rr * 4), juce::roundToInt (px * 100), phase, tintKey() }]; if (s.im.isNull()) s = makeKnob (rr, px, phase); return s;
}
// ---- the slider's cap ----
const Shot& capShot (float half, float px)
{
    using Key = std::tuple<int, int, juce::uint32>; static std::map<Key, Shot> all; if (all.size() > 60) all.clear(); auto& s = all[Key { juce::roundToInt (half * 8), juce::roundToInt (px * 100), tintKey() }]; if (! s.im.isNull()) return s;
    solid::Cap c; c.ends = 0.20f; c.edge = true; solid::View v; v.tilt = 0.40f; v.scale = half * px; v.left = 1.35f; v.right = 1.75f; v.top = 1.15f; v.bottom = 1.35f; v.ss = v.scale > 40 ? 3 : 5; v.shadow = 0.92f; const auto p = solid::render (c, v);
    s = { juce::Image (juce::Image::ARGB, p.w, p.h, true), p.ox, p.oy, px }; { juce::Image::BitmapData b (s.im, juce::Image::BitmapData::writeOnly); auto q = [] (float z) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (z * 255)); }; for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) { const float g = p.px[(size_t) ((y * p.w + x) * 2)], a = p.px[(size_t) ((y * p.w + x) * 2 + 1)]; b.setPixelColour (x, y, juce::Colour (q (g), q (g), q (juce::jmin (1.0f, g * 1.04f)), q (a))); } }
    tint (s.im, 0.17f); return s;
}
}
void drawFaderCap (juce::Graphics& g, juce::Point<float> c, juce::Colour, float scale, float grow)
{
    const float px = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), half = faderLook().cap * scale; put (g, capShot (half, px), { c.x, c.y + half * 0.62f * std::sin (0.40f) * 0.32f }, 1.0f + capGrow * grow);
}
// the slot, with a quiet light behind the cap (to: from A to B, the light on both sides)
void drawFaderLine (juce::Graphics& g, juce::Rectangle<float> t, float v, juce::Colour from, juce::Colour to, bool two, float hover, float scale)
{
    const float th = faderLook().line * scale, y = t.getCentreY(), slot = th * 2.0f; g.setColour (gridInk().withAlpha (0.15f)); g.fillRoundedRectangle (R (t.getX() - slot * 0.5f, y - slot * 0.5f + 0.5f, t.getWidth() + slot, slot), slot * 0.5f); g.setColour (page().darker (0.8f)); g.fillRoundedRectangle (R (t.getX() - slot * 0.5f, y - slot * 0.5f - 0.25f, t.getWidth() + slot, slot - 0.1f), slot * 0.5f);
    const float reach = juce::jmax (60.0f, faderLook().cap * scale * 2.75f); const auto glow = [&] (juce::Colour c, float l) { return l <= 1 ? c.withAlpha (juce::jlimit (0.0f, 1.0f, l)) : c.interpolatedWith (juce::Colours::white, l - 1); }; auto run = [&] (float x0, float x1, juce::Colour c, float lo, float hi)     // brightest at x1
    { if (std::abs (x1 - x0) < 0.5f) return; juce::ColourGradient gr (glow (c, lo + hi), x1, y, glow (c, lo + hi * std::exp (-std::abs (x1 - x0) / reach)), x0, y, false); for (int i = 1; i < 8; ++i) gr.addColour (i / 8.0, glow (c, lo + hi * std::exp (-std::abs (x1 - x0) * (float) i / 8.0f / reach))); g.setGradientFill (gr); g.fillRoundedRectangle (R (juce::jmin (x0, x1), y - th * 0.5f, std::abs (x1 - x0), th), th * 0.5f); };
    const float X = t.getX() + t.getWidth() * v, up = 1.0f + 0.08f * hover; if (two) { run (t.getX(), X, from, 0.14f, 0.80f * up); run (t.getRight(), X, to, 0.14f, 0.80f * up); } else run (t.getX(), X, from, 0.14f, 0.86f * up);
}
}
namespace ss::ui::nightui
{
void drawKnob (juce::Graphics& g, juce::Point<float> c, float rr, float v, juce::Colour col, float hv, float a0, float a1)
{
    using namespace ss::ui; auto ang = [&] (d f) { return a0 + (a1 - a0) * f; }; const d a = ang (v), u = rr / 23.0, upp = 1 + 0.10 * hv; auto bell = [] (d f, d m, d s) { const d q = (f - m) / s; return std::exp (-q * q); };
    // a faint pool of light on the panel
    { const float r = rr * 1.75f; const auto top = page().interpolatedWith (paper(), 0.062f); juce::ColourGradient q (top, c.x - rr * 0.26f, c.y - rr * 0.35f, top.withAlpha (0.0f), c.x - rr * 0.26f + r, c.y - rr * 0.35f, true); g.setGradientFill (q); g.fillEllipse (R (2 * r, 2 * r).withCentre ({ c.x - rr * 0.26f, c.y - rr * 0.35f })); }
    // the light: a soft halo along the ring, and a line that swells at the value and is gone a little way to each side
    for (int k = 1; k <= 18; ++k) { const d q = k / 18.0, s = 0.08 * 1.9 * (1.02 - q * 0.98), w = 10 * u * (0.25 + q) * (1.15 - 0.15 * q); juce::Path p; p.addCentredArc (c.x, c.y, rr, rr, 0, (float) ang (clp (v - s)), (float) ang (clp (v + s) + 0.0005), true); g.setColour (col.withAlpha ((float) (0.34 * upp * 1.5 / 18 * (1.1 - 0.6 * q)))); g.strokePath (p, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    const int n = 150; for (int i = juce::jmax (0, (int) ((v - 0.29) * n)); i < juce::jmin (n, (int) ((v + 0.29) * n) + 1); ++i)
    {
        const d f0 = i / (d) n, f1 = juce::jmin (1.0, (i + 1.15) / n), m = (f0 + f1) / 2, l = 1.2 * upp * bell (m, v, 0.13); if (l < 0.012) continue; auto wd = [&] (d f) { return (1.0 + 1.5 * bell (f, v, 0.13)) * u / 2; }; const d wa = wd (f0), wb = wd (f1); juce::Path p; p.startNewSubPath (on (c, rr - wa, ang (f0))); p.lineTo (on (c, rr + wa, ang (f0))); p.lineTo (on (c, rr + wb, ang (f1))); p.lineTo (on (c, rr - wb, ang (f1))); p.closeSubPath();
        g.setColour (l <= 1 ? page().interpolatedWith (col, (float) l) : col.interpolatedWith (juce::Colours::white, (float) (l - 1))); g.fillPath (p);
    }
    const float px = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), still = (float) juce::roundToInt (rr / (1.0f + knobGrow * hv) * 4.0f) / 4.0f; const int phase = (int) (fract (a * ribs / TAU) * phases) % phases; put (g, knobShot (still, px, phase), c, rr / still);
    // the slit, lying on the top
    const P t (c.x, c.y - rr * 0.27f * 0.55f); juce::Graphics::ScopedSaveState z (g); g.addTransform (juce::AffineTransform::scale (1, (float) squash, t.x, t.y)); const juce::Line<float> l (on (t, rr * 0.62 * 0.2, a), on (t, rr * 0.62 * 0.9, a)); g.setColour (col.withAlpha (0.16f + 0.03f * hv)); g.drawLine (l, rr * 0.32f); g.setColour (col.withAlpha (0.34f + 0.04f * hv)); g.drawLine (l, rr * 0.17f); g.setColour (col.brighter (0.55f)); g.drawLine (l, rr * 0.075f);
}
}
