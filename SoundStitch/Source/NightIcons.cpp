#include "NightIcons.h"
#include "SignPen.h"

// Ported from the mockup renderer (Tests.cpp, icon rounds 5-12): the same drawing, so the plugin matches the PNGs and GIFs.
namespace ss::ui::nightui
{
namespace
{
constexpr float PI = juce::MathConstants<float>::pi, PI2 = juce::MathConstants<float>::twoPi;
double ease (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); }
juce::PathStrokeType strk (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); }
juce::Colour colA() { return lookColour (soundColours().a); }
juce::Colour colB() { return lookColour (soundColours().b); }
juce::Colour colC() { return lookColour (soundColours().c); }
float hash01 (int i, int seed) { unsigned h = (unsigned) (i * 2654435761u) ^ (unsigned) (seed * 40503u); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return (float) (h % 10000u) / 10000.0f; }

void neonStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w, float glow)
{
    if (glow > 0.0f)
    {
        g.setColour (c.withAlpha (0.08f * glow)); g.strokePath (p, strk (juce::jmin (w * 5.0f, w + 9.0f)));
        g.setColour (c.withAlpha (0.16f * glow)); g.strokePath (p, strk (juce::jmin (w * 2.8f, w + 4.5f)));
    }
    g.setColour (c); g.strokePath (p, strk (w));
}
juce::Path fnPath (float x0, float x1, float y, float amp, const std::function<float (float)>& fn, int n = 120)
{
    juce::Path p;
    for (int i = 0; i <= n; ++i) { const float u = (float) i / (float) n; const juce::Point<float> pt (x0 + (x1 - x0) * u, y - fn (u) * amp); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
    return p;
}
juce::Path waveP (float x0, float x1, float y, float amp, float cycles, float fade = 0.0f, float phase = 0.0f)
{
    juce::Path p; p.startNewSubPath (x0, y - std::sin (phase) * amp);
    for (int i = 1; i <= 72; ++i) { const float t = (float) i / 72.0f; p.lineTo (x0 + (x1 - x0) * t, y - std::sin (phase + t * PI2 * cycles) * amp * (1.0f - fade * t)); }
    return p;
}
float morphShape (float u, float m)   // m cycles 0..3: sine -> square -> saw -> sine; u in cycles
{
    auto sh = [&] (int k) -> float
    {
        const float s = std::sin (u * PI2);
        switch (((k % 3) + 3) % 3)
        {
            case 0: return s;
            case 1: return std::tanh (s * 7.0f) * 0.82f;
            default: { float f = u + 0.5f; f -= std::floor (f); return (2.0f * f - 1.0f) * 0.92f; }
        }
    };
    m = std::fmod (m, 3.0f); if (m < 0) m += 3.0f;
    const int k = (int) std::floor (m); float f = m - (float) k; f = f * f * (3.0f - 2.0f * f);
    return sh (k) * (1.0f - f) + sh (k + 1) * f;
}
juce::Path morphP (float x0, float x1, float y, float amp, float cycles, float m, float phase = 0.0f)
{
    juce::Path p;
    for (int i = 0; i <= 120; ++i)
    {
        const float t = (float) i / 120.0f;
        const juce::Point<float> pt (x0 + (x1 - x0) * t, y - morphShape (phase + t * cycles, m) * amp);
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    return p;
}

// ---- Stitch: a kick into an 808, the X drawn as the two fades, both sounds glowing; hovered, the seam slides ----
// V15 (1052): a kick and an 808, white, come together, a dot of light joins them, a zap: the ripple and the sparks throw red and blue over them, slowly they turn into the combined sound's colour. That stays six seconds,
// then they go white and part again
double stitchShape (double x) { const bool front = x < 0; const double u = front ? x + 1 : x, tau = 2 * juce::MathConstants<double>::pi; return front ? (1 - 0.12 * u) * std::sin (tau * 3.0 * std::pow (juce::jmax (0.0, u), 0.62)) : 0.92 * std::exp (-0.55 * x) * std::sin (tau * 0.98 * x); }
void stitchIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    using namespace sign; const d s = juce::jmin (r.getWidth() / 82.0f, r.getHeight() / 48.0f), W = 30, H = 15; const P m = r.getCentre(); const float al = c.getFloatAlpha(); const auto red = colA().brighter (0.25f).withMultipliedAlpha (al), blue = colB().brighter (0.25f).withMultipliedAlpha (al), both = colC().brighter (0.25f).withMultipliedAlpha (al), white = juce::Colours::white.withMultipliedAlpha (al), pale = juce::Colours::white.withMultipliedAlpha (0.90f * al);
    constexpr d start = .30, touch = .85, hold = 9.4, per = hold + .9; const bool still = t <= 0, opening = ! still && t < start; const d q = still || opening ? .25 : std::fmod (t - start + .25, per), T = still || opening ? -1 : q - touch;
    const d away = T < 0 ? 0 : sm (cl ((q - hold) / .55)), come = T >= 0 ? 1 : cl ((q - .25) / (touch - .25)), gap = still ? 0 : opening ? 11 * sm (t / start) : T < 0 ? 11 * (1 - come * come) : 11 * away - 1.6 * std::exp (-T / .10) * std::sin (TAU * 3.2 * T), front = T < 0 ? 0 : T * 1.75, y0 = -H * stitchShape (.0001); const P seam = m + pt (0, y0 * s);
    auto put = [&] (int side, juce::Colour own)
    {
        juce::Path o, f; const auto at = [&] (d u) { const d x = side * mx (u, .0001), kick = T > 0 ? 1 + .55 * std::exp (-std::pow ((u - front) / .16, 2.0)) * std::exp (-T * 1.5) : 1; return m + pt ((x * W + side * gap) * s, -H * stitchShape (x) * kick * s); }; f.startNewSubPath (m + pt (side * gap * s, 0)); for (int i = 0; i <= 80; ++i) { const P z = at (i / 80.0); i ? o.lineTo (z) : o.startNewSubPath (z); f.lineTo (z); } const P end = m + pt (side * (W + gap) * s, 0); f.lineTo (end); f.closeSubPath();
        const float h = (float) (H * s); juce::ColourGradient z (own.withMultipliedAlpha (0.62f), 0, m.y - h, own.withMultipliedAlpha (0.62f), 0, m.y + h, false); z.addColour (0.5, own.withMultipliedAlpha (0.20f)); g.setGradientFill (z); g.fillPath (f); g.setColour (own.withMultipliedAlpha (0.85f)); g.drawLine (juce::Line<float> (m + pt (side * gap * s, 0), end), (float) (1.5 * s)); g.setColour (own); g.strokePath (o, strk ((float) (1.9 * s)));
    };
    for (int side = -1; side <= 1; side += 2)
    {
        const auto before = pale, after = (side < 0 ? red : blue).interpolatedWith (both, (float) sm (cl ((T - .9) / 1.7))).interpolatedWith (pale, (float) away); if (T < 0) { put (side, before); continue; } if (front >= 1.05) { put (side, after); continue; }
        const float edge = m.x + (float) (side * front * (W + 1) * s), far = m.x + (float) (side * 200 * s), top = m.y - 200.0f; { juce::Graphics::ScopedSaveState z (g); juce::Path k; k.addRectangle (juce::jmin (edge, far), top, std::abs (far - edge), 400.0f); g.reduceClipRegion (k); put (side, before); } { juce::Graphics::ScopedSaveState z (g); juce::Path k; k.addRectangle (juce::jmin (edge, m.x), top, std::abs (edge - m.x), 400.0f); g.reduceClipRegion (k); put (side, after); }
        if (front < 1) { const P e = m + pt (side * front * W * s, -H * stitchShape (side * mx (front, .0001)) * (1 + .55 * std::exp (-T * 1.5)) * s); const float rr = (float) (6.5 * s); juce::ColourGradient z (white.withMultipliedAlpha ((float) (.75 * std::exp (-T * 2.2))), e, white.withAlpha (0.0f), e + P (rr, 0), true); g.setGradientFill (z); g.fillEllipse (R (2 * rr, 2 * rr).withCentre (e)); }
    }
    const d k = still || opening ? 0 : T < 0 ? 2.6 * come * come : away > 0 ? 0 : 2.6 * std::exp (-T / .22) + 3.4 * std::exp (-std::pow ((T - .03) / .07, 2.0)); if (k > .15) { const float rr = (float) (k * 2.0 * s), dot = (float) (1.9 * mn (k, 4) * s); juce::ColourGradient z (white.withMultipliedAlpha ((float) cl (.45 * k / 4)), seam, white.withAlpha (0.0f), seam + P (rr, 0), true); g.setGradientFill (z); g.fillEllipse (R (2 * rr, 2 * rr).withCentre (seam)); g.setColour (white); g.fillEllipse (R (dot, dot).withCentre (seam)); }
    if (T > 0 && T < .20) for (int i = 0; i < 5; ++i) { const int seed = (int) std::floor (q * 25) * 9 + i * 17; const d an = TAU * i / 5 + 1.0 * (hash01 (seed, 1) - .5), len = (6 + 9 * hash01 (seed, 2)) * (1 - .5 * T / .20); juce::Path p; for (int n = 0; n <= 4; ++n) { const d v = n / 4.0, off = n == 0 || n == 4 ? 0 : 3.4 * (hash01 (seed + n * 5, 3) - .5); const P e = seam + pt ((std::cos (an) * len * v - std::sin (an) * off) * s, (std::sin (an) * len * v + std::cos (an) * off) * s); n ? p.lineTo (e) : p.startNewSubPath (e); } g.setColour (white.withMultipliedAlpha ((float) (.9 * (1 - T / .26)))); g.strokePath (p, strk ((float) juce::jmax (0.6, .75 * s))); }
    if (T > 0 && T < .85) for (int i = 0; i < 22; ++i) { const bool l = i % 2 == 0; const d life = .45 + .40 * hash01 (i, 5), v = T / life; if (v >= 1) continue; const d an = (l ? PI : 0) + 2.5 * (hash01 (i, 6) - .5), sp = (15 + 24 * hash01 (i, 7)) * (1 - .45 * v) * v, len = 3.0 * (1 - v); const P e = seam + pt (std::cos (an) * sp * s, (std::sin (an) * sp + 9 * v * v) * s); g.setColour (white.interpolatedWith (l ? red : blue, (float) mn (1, v * 2.2)).withMultipliedAlpha ((float) (1 - v))); g.drawLine (juce::Line<float> (e, e - pt (std::cos (an) * len * s, std::sin (an) * len * s)), (float) (1.5 * s)); }   // the sparks, red to the left, blue to the right
}

// ---- Blend: a wavetable scan, the frames slowly reshaping, neon fading back ----
void blendIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    const int nf = 6;
    const float s = t > 0 ? (float) std::fmod (t * (double) nf / 4.0, (double) nf) : 0.0f;
    for (int f = nf - 1; f >= 0; --f)
    {
        float d = s - (float) f; if (d < 0) d += (float) nf;
        const float lit = t > 0 ? (d < 1.0f ? 1.0f - 0.3f * d : juce::jmax (0.0f, 0.7f * (1.0f - (d - 1.0f) / 2.2f))) : (f == 0 ? 1.0f : 0.0f);
        const float o = (float) f * r.getWidth() * 0.055f;
        const float m = (float) f * 0.6f + (float) t * 0.25f;
        const auto p = morphP (r.getX() + r.getWidth() * 0.02f + o, r.getRight() - r.getWidth() * 0.24f + o, r.getCentreY() + r.getHeight() * 0.14f - o, r.getHeight() * 0.2f, 1.0f, m);
        const auto col = c.withAlpha (c.getFloatAlpha() * (0.18f + 0.82f * lit)).interpolatedWith (colC().brighter (0.3f), 0.45f * lit);
        neonStroke (g, p, col, r.getWidth() * (0.024f + 0.014f * lit), lit);
    }
}

// ---- FX: a rack of three units; moving, they fade in one after the other, top to bottom, hold, and go again ----
void fxIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    const int n = 3;
    const double cyc = std::fmod (juce::jmax (0.0, t), 3.0), each = 0.32, gap = 0.1;
    const auto box = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()) * 1.06f, r.getHeight() * 0.92f);
    for (int i = 0; i < n; ++i)
    {
        float a = 1.0f;
        if (t > 0.0) a = (float) (ease ((cyc - i * (each + gap)) / each) * (1.0 - ease ((cyc - 2.4) / 0.4)));
        const float uh = box.getHeight() / (float) n * 0.76f;
        const auto u = juce::Rectangle<float> (box.getX(), box.getY() + box.getHeight() / (float) n * ((float) i + 0.5f) - uh * 0.5f, box.getWidth(), uh);
        const float in = 0.14f + 0.86f * a;   // (never quite gone, so the icon is always there)
        g.setColour (c.withMultipliedAlpha (0.95f * in)); g.drawRoundedRectangle (u, 2.4f, 1.35f);
        g.setColour ((t > 0.0 ? colC().brighter (0.4f).withAlpha (c.getFloatAlpha()) : c).withMultipliedAlpha (in)); g.fillEllipse (juce::Rectangle<float> (uh * 0.36f, uh * 0.36f).withCentre ({ u.getX() + u.getWidth() * 0.16f, u.getCentreY() }));
        g.setColour (c.withMultipliedAlpha (0.65f * in)); g.drawLine (u.getX() + u.getWidth() * 0.32f, u.getCentreY(), u.getRight() - u.getWidth() * 0.12f, u.getCentreY(), 1.15f);
    }
}

// ---- Instrument (V12, his pick 3): four bars that keep moving, and three echoes of them that light up behind, one after the other ----
void instrumentIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    const float s = r.getHeight() * 0.98f, x0 = r.getCentreX() - s * 0.56f, y0 = r.getY() + r.getHeight() * 0.02f, hv = (float) ease (t / 0.4); const double T = t / 4.0;
    auto high = [] (int b, double tt) { return 0.34f + 0.30f * (0.5f + 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * (2.0 * tt + b * 0.23))) + 0.26f * hash01 (b + 3, 1); };
    auto bar = [&] (float x, float h, float up, float al) { g.setColour (c.withMultipliedAlpha (juce::jlimit (0.0f, 1.0f, al))); g.fillRoundedRectangle (x0 + x * s, y0 + (0.98f - h - up) * s, 0.18f * s, h * s, 0.045f * s); };
    auto fade = [&] (int k) { double u = 2.0 * T - k * 0.16; u -= std::floor (u); return (float) (ease (u / 0.18) * (1.0 - ease ((u - 0.55) / 0.3))); };
    for (int k = 3; k >= 1; --k) for (int b = 0; b < 4; ++b) bar (0.02f + (float) b * 0.26f + (float) k * 0.045f, high (b, T - k * 0.035), (float) k * 0.07f, (0.34f * fade (3 - k) * hv + 0.13f * (1.0f - hv)) * (1.1f - 0.25f * (float) k));
    for (int b = 0; b < 4; ++b) bar (0.02f + (float) b * 0.26f, high (b, T), 0.0f, 1.0f);
}

// ---- Advanced: a 5 x 5 grid; hovered, it fills in random order over about 3.4 s, twinkling, then breathes ----
void advancedIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    const int n = 5, a = 0; const auto b = r.reduced (r.getWidth() * 0.16f);
    const float fillT = 3.4f, tt = (float) juce::jmax (0.0, t - 0.3);
    const float f = t > 0 ? juce::jlimit (0.0f, 1.0f, tt / fillT) : 0.0f;
    const float full = t > 0 ? (float) ease ((tt - fillT) / 0.6) : 0.0f;
    const float breathe = full * (0.75f + 0.25f * std::sin ((tt - fillT) * PI2 / 2.4f + PI * 0.5f));
    const int seedA = (int) (hash01 (a, 7) * (float) (n * n));
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x)
    {
        const int i = x + y * n;
        const float at = juce::jlimit (0.0f, 0.97f, hash01 (i, a + 3));
        const float on = juce::jlimit (0.0f, 1.0f, (f - at) / 0.12f);
        const float fresh = juce::jmax (0.0f, 1.0f - std::abs (f - at - 0.06f) * 14.0f);
        const float twinkle = t > 0 ? 0.75f + 0.25f * std::sin ((float) t * 4.2f + (float) i * 2.1f) : 1.0f;
        float lv;
        if (t <= 0) lv = (i == seedA || i == (seedA + 7) % (n * n)) ? 0.85f : 0.16f;
        else lv = 0.16f + 0.84f * on * (full > 0 ? (0.55f + 0.45f * breathe) : twinkle) + 0.35f * fresh;
        lv = juce::jlimit (0.0f, 1.0f, lv);
        const float size = (1.0f + 0.3f * fresh) * (full > 0 ? 0.95f + 0.1f * breathe : 1.0f);
        const auto p = juce::Point<float> (b.getX() + b.getWidth() * ((float) x + 0.5f) / (float) n, b.getY() + b.getHeight() * ((float) y + 0.5f) / (float) n);
        const float d = b.getWidth() / (float) n * 0.38f * size;
        if (lv > 0.4f) drawGlow (g, p, d * 2.3f, colC(), 0.42f * (lv - 0.25f));
        g.setColour (c.withAlpha (0.18f).interpolatedWith (colC().brighter (0.5f), lv)); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
    }
}

// ---- Swap: two arrows; hovered, they move apart ----
void swapIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    auto arrowLine = [&] (float x0, float x1, float y, float h, float w)
    {
        g.setColour (c.withAlpha (1.0f)); g.drawLine (x0, y, x1, y, w);
        const float d = x1 > x0 ? 1.0f : -1.0f; juce::Path ch; ch.startNewSubPath (x1 - d * h, y - h); ch.lineTo (x1, y); ch.lineTo (x1 - d * h, y + h); g.strokePath (ch, strk (w));
    };
    const float hv = (float) ease (t / 0.3), o = r.getWidth() * 0.1f * hv * (0.6f + 0.4f * (float) std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 1.6));
    const auto b = r.reduced (r.getWidth() * 0.14f);
    const float w = juce::jmax (1.5f, r.getWidth() * 0.05f);
    g.beginTransparencyLayer (c.getFloatAlpha());   // (V20, 30 Dec, 23:33: one solid arrow, its line does not show through its head)
    arrowLine (b.getX() + o * 0.3f, b.getRight() + o, b.getY() + b.getHeight() * 0.32f, b.getHeight() * 0.16f, w);
    arrowLine (b.getRight() - o * 0.3f, b.getX() - o, b.getY() + b.getHeight() * 0.68f, b.getHeight() * 0.16f, w);
    g.endTransparencyLayer();
}

// ---- Undo / redo: a thin bowed line with a chevron head; clicked, it nudges ----
void undoRedoIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool redo, double t)
{
    juce::Graphics::ScopedSaveState s (g);
    if (redo) g.addTransform (juce::AffineTransform::scale (-1.0f, 1.0f, r.getCentreX(), r.getCentreY()));
    const float nud = t > 0 ? -3.0f * (float) std::sin (juce::jlimit (0.0, 1.0, t / 0.2) * juce::MathConstants<double>::pi) : 0.0f;
    const auto b = r.reduced (r.getWidth() * 0.16f).translated (nud, 0);
    const float w = 1.6f, h = b.getHeight() * 0.22f;
    g.setColour (c);
    juce::Path curve; curve.startNewSubPath (b.getX() + b.getWidth() * 0.12f, b.getY() + b.getHeight() * 0.4f);
    curve.cubicTo (b.getX() + b.getWidth() * 0.55f, b.getY() + b.getHeight() * 0.4f, b.getRight(), b.getY() + b.getHeight() * 0.5f, b.getRight() - b.getWidth() * 0.12f, b.getBottom() - b.getHeight() * 0.1f);
    const auto head = juce::Point<float> (b.getX() + b.getWidth() * 0.12f, b.getY() + b.getHeight() * 0.4f);
    g.strokePath (curve, strk (w));
    juce::Path ch; ch.startNewSubPath (head.x + h * 0.7f, head.y - h); ch.lineTo (head.x, head.y); ch.lineTo (head.x + h * 0.7f, head.y + h);
    g.strokePath (ch, strk (w));
}

// ---- Export: bars scrolling like a waveform, the arrow glowing ----
void exportIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    const float baseH[] { 0.9f, 0.62f, 0.78f, 0.45f, 0.58f, 0.3f };
    const float s = r.getWidth(), w = juce::jmax (1.5f, s * 0.045f), hv = (float) ease (t / 0.3), tt = (float) juce::jmax (0.0, t - 0.3);
    const auto bb = juce::Rectangle<float> (r.getX() + s * 0.06f, r.getCentreY() - s * 0.24f, s * 0.48f, s * 0.48f);
    g.setColour (c);
    for (int i = 0; i < 6; ++i)
    {
        const float hgt = t > 0 ? 0.25f + 0.7f * std::abs (std::sin ((float) i * 0.9f + tt * 3.0f)) : baseH[i];
        g.fillRoundedRectangle (juce::Rectangle<float> (w, juce::jmax (w, bb.getHeight() * hgt)).withCentre ({ bb.getX() + bb.getWidth() * ((float) i + 0.5f) / 6.0f, bb.getCentreY() }), w * 0.5f);
    }
    if (hv > 0) drawGlow (g, { r.getRight() - s * 0.2f, r.getCentreY() }, s * 0.22f, colC(), 0.35f * hv);
    const auto ac = c.interpolatedWith (colC().brighter (0.4f), hv);
    const float x0 = bb.getRight() + s * 0.08f, x1 = r.getRight() - s * 0.06f, y = r.getCentreY(), hh = s * 0.1f;
    g.setColour (ac); g.drawLine (x0, y, x1, y, w);
    juce::Path ch; ch.startNewSubPath (x1 - hh, y - hh); ch.lineTo (x1, y); ch.lineTo (x1 - hh, y + hh); g.strokePath (ch, strk (w));
}

// ---- Export, longer: big, small, not-quite-as-big, smaller ... stepping down like a waveform dying away; hovered it dances; the arrow glows ----
void exportLongIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    const int n = 9;
    static const float steps[n] { 0.98f, 0.60f, 0.82f, 0.46f, 0.67f, 0.35f, 0.51f, 0.24f, 0.36f };
    const float s = r.getWidth(), w = juce::jmax (1.4f, s * 0.036f), hv = (float) ease (t / 0.3), tt = (float) juce::jmax (0.0, t - 0.3);
    const auto bb = juce::Rectangle<float> (r.getX() + s * 0.04f, r.getCentreY() - s * 0.25f, s * 0.6f, s * 0.5f);
    g.setColour (c);
    for (int i = 0; i < n; ++i)
    {
        const float slope = steps[i];
        const float hgt = t > 0 ? slope * (0.55f + 0.45f * std::abs (std::sin ((float) i * 0.9f - tt * 3.0f))) : slope;
        g.fillRoundedRectangle (juce::Rectangle<float> (w, juce::jmax (w, bb.getHeight() * hgt)).withCentre ({ bb.getX() + bb.getWidth() * ((float) i + 0.5f) / (float) n, bb.getCentreY() }), w * 0.5f);
    }
    if (hv > 0) drawGlow (g, { r.getRight() - s * 0.14f, r.getCentreY() }, s * 0.2f, colC(), 0.35f * hv);
    const auto ac = c.interpolatedWith (colC().brighter (0.4f), hv);
    const float x0 = bb.getRight() + s * 0.07f, x1 = r.getRight() - s * 0.04f, y = r.getCentreY(), hh = s * 0.085f, aw = juce::jmax (1.5f, s * 0.042f);
    g.setColour (ac); g.drawLine (x0, y, x1, y, aw);
    juce::Path ch; ch.startNewSubPath (x1 - hh, y - hh); ch.lineTo (x1, y); ch.lineTo (x1 - hh, y + hh); g.strokePath (ch, strk (aw));
}

// ---- Drag to DAW: a cursor drops a clip into the lanes; the lane lights ----
void dragIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    const float s = r.getWidth(), w = juce::jmax (1.2f, s * 0.032f), tt = (float) juce::jmax (0.0, t - 0.3);
    const float u = t > 0 ? (float) ease (std::fmod (tt, 2.0f) / 1.4f) : 0.0f;
    const auto ln = juce::Rectangle<float> (s * 0.5f, s * 0.42f).withPosition (r.getRight() - s * 0.54f, r.getBottom() - s * 0.5f);
    const auto clipStart = juce::Rectangle<float> (s * 0.36f, s * 0.2f).withPosition (r.getX() + s * 0.04f, r.getY() + s * 0.1f);
    const auto clipEnd = juce::Rectangle<float> (s * 0.3f, ln.getHeight() / 3.0f - 3.0f).withPosition (ln.getX() + s * 0.06f, ln.getY() + ln.getHeight() / 3.0f + 1.5f);
    auto lerpR = [] (juce::Rectangle<float> a, juce::Rectangle<float> b, float f) { return juce::Rectangle<float> (a.getX() + (b.getX() - a.getX()) * f, a.getY() + (b.getY() - a.getY()) * f, a.getWidth() + (b.getWidth() - a.getWidth()) * f, a.getHeight() + (b.getHeight() - a.getHeight()) * f); };
    const auto cr = lerpR (clipStart, clipEnd, u);
    const float landed = juce::jlimit (0.0f, 1.0f, (u - 0.85f) * 6.6f);
    for (int i = 0; i < 3; ++i)
    {
        const auto lane = juce::Rectangle<float> (ln.getX(), ln.getY() + ln.getHeight() * (float) i / 3.0f, ln.getWidth(), ln.getHeight() / 3.0f).reduced (0, 1.5f);
        g.setColour (c.withAlpha (0.12f).interpolatedWith (colC(), i == 1 ? 0.4f * landed : 0.0f)); g.fillRoundedRectangle (lane, 2.0f);
    }
    if (landed > 0) drawGlow (g, clipEnd.getCentre(), s * 0.3f, colC(), 0.3f * landed);
    {   // the clip: a rounded box with little bars in it
        const auto cc = c.interpolatedWith (colC().brighter (0.4f), landed);
        g.setColour (page()); g.fillRoundedRectangle (cr, cr.getHeight() * 0.25f);
        g.setColour (cc); g.drawRoundedRectangle (cr, cr.getHeight() * 0.25f, w);
        const auto in = cr.reduced (cr.getWidth() * 0.12f, cr.getHeight() * 0.24f);
        for (int i = 0; i < 7; ++i) g.fillRoundedRectangle (juce::Rectangle<float> (w * 0.8f, juce::jmax (w * 0.8f, in.getHeight() * (0.95f - 0.11f * (float) i))).withCentre ({ in.getX() + in.getWidth() * ((float) i + 0.5f) / 7.0f, in.getCentreY() }), w * 0.4f);
    }
    {   // the cursor
        const auto tip = cr.getCentre().translated (s * 0.04f, s * 0.02f); const float h = s * 0.3f;
        juce::Path p; p.startNewSubPath (tip); p.lineTo (tip.x, tip.y + h); p.lineTo (tip.x + h * 0.24f, tip.y + h * 0.78f);
        p.lineTo (tip.x + h * 0.4f, tip.y + h * 1.1f); p.lineTo (tip.x + h * 0.55f, tip.y + h * 1.03f); p.lineTo (tip.x + h * 0.4f, tip.y + h * 0.72f); p.lineTo (tip.x + h * 0.7f, tip.y + h * 0.72f); p.closeSubPath();
        g.setColour (page()); g.fillPath (p); g.setColour (c); g.strokePath (p, strk (w));
    }
}
}

void drawIcon (juce::Graphics& g, juce::Rectangle<float> r, int icon, juce::Colour c, double t)
{
    switch (icon)
    {
        case stitch:      stitchIcon (g, r, c, t); break;
        case blend:       blendIcon (g, r, c, t); break;
        case fx:          fxIcon (g, r, c, t); break;
        case instrument:  instrumentIcon (g, r, c, t); break;
        case advanced:    advancedIcon (g, r, c, t); break;
        case swap:        swapIcon (g, r, c, t); break;
        case undo:        undoRedoIcon (g, r, c, false, t); break;
        case redo:        undoRedoIcon (g, r, c, true, t); break;
        case exportSound: exportIcon (g, r, c, t); break;
        case dragDaw:     dragIcon (g, r, c, t); break;
        case exportLong:  exportLongIcon (g, r, c, t); break;
        default: break;
    }
}

void drawLogo (juce::Graphics& g, juce::Rectangle<float> r)
{
    const float s = r.getWidth(); const auto c2 = r.getCentre(); const juce::Colour a (0xffe8e8ee), b = colC();
    juce::ColourGradient g1 (a.withAlpha (0.0f), r.getX(), r.getY(), a, c2.x, c2.y, false); g.setGradientFill (g1);
    juce::Path t1; t1.addTriangle (r.getX() + s * 0.06f, r.getY() + s * 0.12f, r.getX() + s * 0.06f, r.getY() + s * 0.34f, c2.x, c2.y); g.fillPath (t1);
    juce::ColourGradient g2 (b.withAlpha (0.0f), r.getX(), r.getBottom(), b, c2.x, c2.y, false); g.setGradientFill (g2);
    juce::Path t2; t2.addTriangle (r.getX() + s * 0.06f, r.getBottom() - s * 0.12f, r.getX() + s * 0.06f, r.getBottom() - s * 0.34f, c2.x, c2.y); g.fillPath (t2);
    drawGlow (g, c2, s * 0.3f, a.interpolatedWith (b, 0.5f), 0.7f);
    g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre (c2));
    g.setColour (a.interpolatedWith (b, 0.5f)); g.drawLine (c2.x, c2.y, r.getRight() - s * 0.06f, c2.y, s * 0.06f);
}

// The logo (27 December, his pick: 1477 and 1475 in one). Two beams meet in a ring of bars; the light runs in, a star bursts out of the empty ring like an explosion and glows on for long,
// the light goes on as one beam with fine rays in it. The next one only starts when it has left. Always purple. Places are in units round the ring's middle; k: pixels a unit.
namespace ringmark
{
constexpr float left = -40.0f, right = 76.0f, run = 400.0f;                  // where its beams begin and end; how far the light goes in a turn (50 units a second)
const juce::Colour A (0xffdcb2fb), B (0xff8240c2), C (0xffbd73ea);            // above, below, what they are together
float c01 (float x) { return juce::jlimit (0.0f, 1.0f, x); }
juce::Colour mixed (juce::Colour a, juce::Colour b, float t) { return a.interpolatedWith (b, c01 (t)); }
juce::Colour tint (float a) { const float t = 0.5f + 0.5f * std::sin (a); return t < 0.5f ? mixed (A, C, t * 2.0f) : mixed (C, B, t * 2.0f - 1.0f); }
struct Ray { float a, len, wide, shine; };                                   // its angle, how long it is at its largest, how wide, how bright
struct Rays { std::vector<Ray> v; float longest = 0.0f; };
const Rays& rays (bool few)                                                   // very many thin ones; some long ones among them
{
    static const auto make = [] (bool f) { Rays r; juce::Random q (f ? 700 : 5); const int n = f ? 74 : 440; const float lens[] { 1.0f, .72f, .90f, .66f, .96f, .78f, .86f, .70f }; for (int i = 0; i < n; ++i) { const float a = juce::MathConstants<float>::twoPi * ((float) i + 0.5f + 0.6f * (q.nextFloat() - 0.5f)) / (float) n - juce::MathConstants<float>::halfPi, k = f ? lens[i % 8] : 0.52f + 0.50f * std::pow (q.nextFloat(), 1.3f); r.v.push_back ({ a, (f ? 59.0f : 42.0f) * k * (1.0f + 0.10f * std::pow (std::abs (std::sin (a)), 1.5f)), (f ? 0.40f : 0.25f) * (0.7f + 0.7f * q.nextFloat()) * 1.4f, q.nextFloat() }); r.longest = juce::jmax (r.longest, r.v.back().len); } return r; };
    static const Rays many = make (false), some = make (true); return few ? some : many;
}
}
float markWidth (float k) { return (ringmark::right - ringmark::left) * k; }
double markPeriod() { return 8.0; }     // (his wish: by itself, every eight seconds)
double markStar() { return markPeriod() * (0.0 - (ringmark::left - 14.0)) / ringmark::run; }     // when the light is in the middle
void drawMark (juce::Graphics& g, juce::Point<float> c, float k, double t, float alpha, float room)
{
    using namespace ringmark; if (alpha < 0.02f) return; const bool layer = alpha < 0.995f; if (layer) g.beginTransparencyLayer (alpha);
    const float pi = juce::MathConstants<float>::pi, tau = 2.0f * pi, turn = (float) (std::fmod (juce::jmax (0.0, t), markPeriod()) / markPeriod()), head = left - 14.0f + turn * run; const auto white = juce::Colours::white;
    auto lit = [head] (float x, float before, float after) { const float d = (x - head) / (x > head ? before : after); return std::exp (-d * d); }; auto at = [c, k] (float x, float y) { return c + juce::Point<float> (x * k, y * k); }; auto po = [at] (float r, float a) { return at (r * std::cos (a), r * std::sin (a)); };
    // colour along x, the light on top of it
    auto shade = [&] (float x0, float x1, juce::Colour own, float hot, const std::function<float (float)>& strong) { juce::ColourGradient z (own, at (x0, 0), own, at (x1, 0), false); z.clearColours(); for (int i = 0; i <= 24; ++i) { const float q = (float) i / 24.0f, l = lit (x0 + (x1 - x0) * q, 6.0f, 13.0f); z.addColour (q, mixed (own, white, hot * l).withAlpha (c01 (strong (q) + 0.5f * l))); } g.setGradientFill (z); };
    auto quad = [&] (juce::Point<float> p0, juce::Point<float> p1, juce::Point<float> p2, juce::Point<float> p3) { juce::Path p; p.addQuadrilateral (p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y); g.fillPath (p); };
    auto glow = [&] (float r, juce::Colour own, float a) { if (a < 0.004f) return; juce::ColourGradient z (own.withAlpha (c01 (a)), c, own.withAlpha (0.0f), c + juce::Point<float> (r * k, 0), true); for (auto q : { std::pair<double, float> { .25, .62f }, { .5, .26f }, { .75, .07f } }) z.addColour (q.first, own.withAlpha (c01 (a * q.second))); g.setGradientFill (z); g.fillEllipse (juce::Rectangle<float> (2 * r * k, 2 * r * k).withCentre (c)); };
    const float swell = 1.0f + 0.32f * lit (0, 9.0f, 19.0f);
    // the two beams
    for (int s = -1; s <= 1; s += 2) { shade (left, -2.5f, s < 0 ? A : B, 0.50f, [] (float q) { return 0.10f + 0.70f * std::pow (q, 1.15f); }); const float d = (float) s; quad (at (left, d * 28.4f), at (left, d * 11.6f), at (-2.5f, d * -1.3f), at (-2.5f, d * 1.3f)); }
    // the star: it shoots out, runs over a little, glows on, fades
    const float since = head + 5.0f, out = 1.0f - std::pow (1.0f - c01 (since / 13.0f), 3.0f), fade = std::exp (-std::pow (juce::jmax (0.0f, since - 14.0f) / 112.0f, 1.7f));
    if (since > 0.0f && fade > 0.02f)
    {
        const float over = 1.0f + 0.15f * std::exp (-std::pow ((since - 13.0f) / 9.0f, 2.0f)), flash = 1.6f * std::exp (-since / 11.0f) * c01 (since / 2.0f), e = c01 (out * 1.2f) * fade, hot = 0.62f * (0.35f + 0.65f * fade), top = room / k; glow (44.0f * (0.4f + 0.6f * out), mixed (C, white, 0.45f), 0.62f * flash);
        // rays of one direction and one brightness are one path: twelve directions, two brightnesses, and the few long ones by themselves
        for (int few = 0; few < 2; ++few)
        {
            const auto& all = rays (few == 1); constexpr int dirs = 12; std::array<juce::Path, dirs * 2> paths; std::array<float, dirs * 2> far {};
            for (const auto& r : all.v)
            {
                float len = r.len * out * over * (0.80f + 0.20f * fade) * (1.0f + 0.06f * std::sin (tau * (13.0f * turn + r.shine))); const float up = juce::jmax (0.02f, std::abs (std::sin (r.a))), lim = top / up; len = len / std::pow (1.0f + std::pow (len / lim, 6.0f), 1.0f / 6.0f);      // (as high as the bar is, no higher)
                const float west = std::abs (std::remainder (r.a - pi, tau)) * 180.0f / pi, east = std::abs (std::remainder (r.a, tau)) * 180.0f / pi; if (west < 36.0f) len = juce::jmin (len, 8.4f * swell); if (east < 11.0f) len = juce::jmin (len, 9.8f * swell); if (len < 0.5f) continue;
                const int dir = juce::jlimit (0, dirs - 1, (int) std::floor ((r.a + pi * 0.5f) / tau * (float) dirs)), slot = dir * 2 + (r.shine > 0.5f ? 1 : 0); const float n = r.wide * 0.62f / (len * 0.68f); auto& p = paths[(size_t) slot]; far[(size_t) slot] = juce::jmax (far[(size_t) slot], len);
                p.startNewSubPath (po (r.wide, r.a + pi * 0.5f)); p.lineTo (po (len * 0.68f, r.a + n)); p.lineTo (po (len, r.a)); p.lineTo (po (len * 0.68f, r.a - n)); p.lineTo (po (r.wide, r.a - pi * 0.5f)); p.closeSubPath();
            }
            for (int i = 0; i < dirs * 2; ++i) if (! paths[(size_t) i].isEmpty())
            {
                const float a = ((float) (i / 2) + 0.5f) / (float) dirs * tau - pi * 0.5f, al = e * (i % 2 ? 0.905f : 0.715f), r = far[(size_t) i]; const auto own = tint (a); juce::ColourGradient z (own, c, own, c + juce::Point<float> (r * k, 0), true); z.clearColours();
                for (auto q : { std::pair<double, float> { 0, 1.0f }, { .3, .95f }, { .6, .88f }, { .8, .66f }, { 1, .08f } }) z.addColour (q.first, mixed (own, white, hot * (1.0f - 0.40f * (float) q.first)).withAlpha (c01 (al * q.second))); g.setGradientFill (z); g.fillPath (paths[(size_t) i]);
            }
        }
    }
    // the ring of bars; each one lights up as the light passes it, all of it grows
    { constexpr float H[] { 9, 14, 6, 12, 8 }; const float w = 3.6f * (1.0f + 0.45f * (swell - 1.0f)) * 1.0f; for (int i = 0; i < 20; ++i) { const float a = tau * (float) i / 20.0f - pi * 0.5f; if (std::abs (std::remainder (a - pi, tau)) < 44.0f * pi / 180.0f) continue; const float r0 = 8.8f * swell, l = lit (r0 * std::cos (a) * 1.4f, 5.0f, 15.0f), h = (i % 10 == 0 ? 15.0f : H[i % 5]) * 0.58f * swell * (1.0f + 0.04f * l + 0.05f * std::sin (tau * 3.0f * turn - 3.0f * a)); const auto own = std::sin (a) < -0.09f ? A : std::sin (a) > 0.09f ? B : C; juce::Path p; p.startNewSubPath (po (r0, a)); p.lineTo (po (r0 + h, a)); g.setColour (mixed (own, white, 0.42f * l)); g.strokePath (p, juce::PathStrokeType (w * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
    // out as one beam, fine rays in it
    { const float x0 = 18.5f * swell; shade (x0, right, C, 0.60f, [] (float q) { return 0.86f * std::pow (1.0f - q, 0.95f) + 0.06f; }); quad (at (x0, -1.7f), at (right, -12.5f), at (right, 12.5f), at (x0, 1.7f));
      const int n = k > 1.4f ? 32 : 14; juce::Path p; for (int i = 0; i < n; ++i) { const float s = ((float) i + 0.5f) / (float) n * 2.0f - 1.0f; p.startNewSubPath (at (x0 + 0.5f, s * 1.49f)); p.lineTo (at (right, s * 11.6f)); } juce::ColourGradient z (C, at (x0, 0), C, at (right, 0), false); z.clearColours(); const auto pale = mixed (C, white, 0.35f); for (int j = 0; j <= 24; ++j) { const float q = (float) j / 24.0f, l = lit (x0 + (right - x0) * q, 4.0f, 16.0f); z.addColour (q, mixed (pale, white, 0.6f * l).withAlpha (c01 ((0.15f * (1.6f - q) + 0.80f * l) * (1.0f - std::pow (q, 5.0f))))); } g.setGradientFill (z); g.strokePath (p, juce::PathStrokeType (juce::jmax (0.35f, 0.34f * k))); }
    // the middle: empty until the light is there
    if (since > 0.0f) { const float e = (1.0f - std::pow (1.0f - c01 (since / 10.0f), 2.0f)) * fade; if (e > 0.02f) { glow (14.0f * (0.5f + 0.5f * e), mixed (C, white, 0.35f * e), 0.90f * e); glow (7.7f * (0.5f + 0.5f * e), mixed (C, white, e), 0.85f * e); const float r = 3.5f * (0.3f + 0.7f * e); g.setColour (mixed (C, white, 0.92f * e).withAlpha (c01 (e))); g.fillEllipse (juce::Rectangle<float> (2 * r * k, 2 * r * k).withCentre (c)); } }
    if (layer) g.endTransparencyLayer();
}
// Thomas's own logo, drawn after his picture (IMG_7963): three points, white and grey lines
void drawFigure (juce::Graphics& g, juce::Rectangle<float> r, float thick)
{
    using P = juce::Point<float>; const float s = juce::jmin (r.getWidth() / 372.0f, r.getHeight() / 358.0f); const auto m = juce::AffineTransform::translation (-267.0f, -331.0f).scaled (s).translated (r.getCentreX(), r.getCentreY()); const juce::Colour w (0xfff2f2f2), q (0xff9b9b9d);
    auto put = [&] (std::vector<P> z, juce::Colour c) { juce::Path p; p.startNewSubPath (z[0]); for (size_t i = 0; i + 1 < z.size(); ++i) { const P a = i ? z[i - 1] : z[i], b = z[i], n = z[i + 1], e = i + 2 < z.size() ? z[i + 2] : n; p.cubicTo (b + (n - a) / 6.0f, n - (e - b) / 6.0f, n); } p.applyTransform (m); g.setColour (c); g.strokePath (p, strk (6.6f * thick * s)); };
    put ({ { 274, 160 }, { 279, 190 }, { 290, 220 }, { 312, 246 }, { 345, 264 }, { 390, 271 }, { 446, 271 } }, q); put ({ { 312, 246 }, { 322, 290 }, { 340, 330 }, { 362, 365 }, { 398, 402 }, { 440, 431 } }, q); put ({ { 210, 246 }, { 206, 336 }, { 200, 426 } }, q); put ({ { 203, 350 }, { 270, 353 }, { 339, 350 } }, q);
    put ({ { 90, 239 }, { 118, 247 }, { 150, 250 }, { 185, 245 }, { 211, 234 }, { 240, 208 }, { 260, 183 }, { 274, 160 } }, w); put ({ { 93, 465 }, { 130, 447 }, { 165, 437 }, { 200, 434 }, { 232, 446 }, { 250, 472 }, { 259, 502 } }, w);
    const float dots[3][3] { { 211, 246, 25 }, { 339, 349, 29.5f }, { 200, 426, 25 } }; g.setColour (w); for (auto& z : dots) { P c (z[0], z[1]); m.transformPoint (c.x, c.y); g.fillEllipse (juce::Rectangle<float> (2 * z[2] * s, 2 * z[2] * s).withCentre (c)); }
}
void drawChevrons (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float hovL, float hovR, double tL, double tR)
{
    const double period = 2.6;   // all three breathe together (pick D)
    const float h = r.getHeight() * 0.2f, y = r.getCentreY() - 4.0f;
    auto chev = [&] (float x, float yy, float hh, float d, float w) { juce::Path p; p.startNewSubPath (x - d * hh * 0.35f, yy - hh * 0.7f); p.lineTo (x + d * hh * 0.35f, yy); p.lineTo (x - d * hh * 0.35f, yy + hh * 0.7f); g.strokePath (p, strk (w)); };
    for (int side = 0; side < 2; ++side)
    {
        const float d = side == 0 ? -1.0f : 1.0f, hv = side == 0 ? hovL : hovR;
        const double th = side == 0 ? tL : tR;
        const float x = side == 0 ? r.getX() + r.getWidth() * 0.1f : r.getRight() - r.getWidth() * 0.1f;
        if (hv > 0) drawGlow (g, { x, y }, h * 3.2f * (1.0f + 0.15f * hv), juce::Colours::white, 0.14f * hv);
        const float sz = 1.0f + 0.12f * hv;
        for (int i = 0; i < 3; ++i)
        {
            float a = 0.35f + 0.65f * (float) (i + 1) / 3.0f;
            if (hv > 0 && th > 0)
            {
                const float lit = 0.5f + 0.5f * std::sin ((float) (th / period) * PI2 - PI * 0.5f);
                a = juce::jmax (a * (1.0f - 0.45f * hv), lit * hv);
            }
            g.setColour (c.brighter (0.3f * hv).withAlpha (juce::jlimit (0.0f, 1.0f, a)));
            chev (x + d * (float) (i - 2) * h * 0.45f * sz, y, h * 0.8f * sz, d, 1.4f);
        }
    }
}

void drawPresetDots (juce::Graphics& g, juce::Rectangle<float> r, int n, float pos)
{
    n = juce::jlimit (1, 9, n);
    const float y = r.getBottom() - 7.0f, gap = 10.0f, x0 = r.getCentreX() - gap * (float) (n - 1) * 0.5f, cx = x0 + gap * pos;
    const float frac = pos - std::floor (pos), stretch = 4.0f * std::sin (frac * PI);
    for (int i = 0; i < n; ++i) { g.setColour (paper().withAlpha (0.28f)); g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ x0 + gap * (float) i, y })); }
    if (pos < 0) return;
    g.setColour (colC().brighter (0.5f)); g.fillRoundedRectangle (juce::Rectangle<float> (7.0f + stretch, 5.0f).withCentre ({ cx, y }), 2.5f);
}

float choiceWidth (const juce::String& word, float fontSize)
{
    return juce::GlyphArrangement::getStringWidth (body (fontSize, true), word) + 30.0f;
}
void drawChoice (juce::Graphics& g, juce::Rectangle<float> seg, const juce::String& word, bool on, juce::Colour col, float fontSize, float hover)
{
    // no box, no light behind it: hovered the word turns white, chosen it lights in its colour
    g.setColour (on ? col.brighter (0.35f) : paper().withAlpha (0.5f + 0.48f * hover));
    g.setFont (body (fontSize, true));
    g.drawText (word, seg, juce::Justification::centred);
}
}
