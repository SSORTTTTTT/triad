#include "NightIcons.h"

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
void stitchIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
{
    auto tA = [&] (juce::Colour x) { return x.interpolatedWith (colA(), 0.45f); };
    auto tB = [&] (juce::Colour x) { return x.interpolatedWith (colB(), 0.45f); };
    auto kickV = [] (float u) { const float cyc = 3.6f; const float ph = cyc * (0.55f * u + 0.45f * (1.0f - std::exp (-u * 4.0f)) / (1.0f - std::exp (-4.0f)));
                                return std::sin (ph * PI2) * (1.0f - 0.45f * u) + (u < 0.04f ? 0.25f * (1.0f - u / 0.04f) : 0.0f); };
    auto e808 = [] (float u, float cyc, float ph) { return std::sin ((u * cyc + ph) * PI2) * 0.55f * (1.0f - 0.55f * u); };
    const double hv = ease (t / 0.3);
    const float seam = 0.42f + (float) (hv * 0.12 * std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 2.6));
    const float x0 = r.getX() + r.getWidth() * 0.04f, xs = r.getX() + r.getWidth() * seam, x1 = r.getRight() - r.getWidth() * 0.04f, y = r.getCentreY(), amp = r.getHeight() * 0.42f;
    const float w = r.getWidth() * 0.04f;
    neonStroke (g, fnPath (x0, xs, y, amp, kickV), tA (c), w, 0.7f);
    const float bw = (x1 - xs) / (x1 - x0);
    neonStroke (g, fnPath (xs, x1, y, amp, [&] (float u) { return e808 (u, 2.2f * bw, (float) (t * 0.15)); }), tB (c), w, 1.0f);
    const float h = r.getWidth() * 0.08f, top = r.getY() + r.getHeight() * 0.08f, bot = r.getBottom() - r.getHeight() * 0.08f;
    juce::Path out; out.startNewSubPath (xs - h, top); out.quadraticTo (xs + h * 0.2f, top, xs + h, bot);
    juce::Path in; in.startNewSubPath (xs - h, bot); in.quadraticTo (xs + h * 0.2f, bot, xs + h, top);
    g.setColour (tA (c).brighter (0.2f)); g.strokePath (out, strk (1.5f));
    g.setColour (tB (c).brighter (0.2f)); g.strokePath (in, strk (1.5f));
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
        g.setColour (c); g.drawLine (x0, y, x1, y, w);
        const float d = x1 > x0 ? 1.0f : -1.0f; juce::Path ch; ch.startNewSubPath (x1 - d * h, y - h); ch.lineTo (x1, y); ch.lineTo (x1 - d * h, y + h); g.strokePath (ch, strk (w));
    };
    const float hv = (float) ease (t / 0.3), o = r.getWidth() * 0.1f * hv * (0.6f + 0.4f * (float) std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 1.6));
    const auto b = r.reduced (r.getWidth() * 0.14f);
    const float w = juce::jmax (1.5f, r.getWidth() * 0.05f);
    arrowLine (b.getX() + o * 0.3f, b.getRight() + o, b.getY() + b.getHeight() * 0.32f, b.getHeight() * 0.16f, w);
    arrowLine (b.getRight() - o * 0.3f, b.getX() - o, b.getY() + b.getHeight() * 0.68f, b.getHeight() * 0.16f, w);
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
    for (int i = 0; i < n; ++i) { g.setColour (juce::Colours::white.withAlpha (0.28f)); g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ x0 + gap * (float) i, y })); }
    if (pos < 0) return;
    drawGlow (g, { cx, y }, 12.0f, colC(), 0.3f); g.setColour (colC().brighter (0.5f)); g.fillRoundedRectangle (juce::Rectangle<float> (7.0f + stretch, 5.0f).withCentre ({ cx, y }), 2.5f);
}

void drawKnob (juce::Graphics& g, juce::Point<float> c2, float rr, float v, juce::Colour col, float hv, float a0, float a1)
{
    // the approved knob (round 5, #5): knob 10's one row of dots swelling and glowing near the value, a short swelling strip
    // of light riding at the value, and the pointer a glowing strip
    auto kang = [&] (float f) { return a0 + (a1 - a0) * f; };
    auto kring = [] (juce::Point<float> c, float r, float a) { return juce::Point<float> (c.x + std::sin (a) * r, c.y - std::cos (a) * r); };
    const float av = kang (v); const juce::Colour off = juce::Colours::white.withAlpha (0.1f);
    const int n = 18;
    for (int i = 0; i <= n; ++i)
    {
        const float f = (float) i / (float) n, near = juce::jmax (0.0f, 1.0f - std::abs (f - v) * 6.0f);
        const float d = rr * (0.08f + 0.12f * near); const auto p = kring (c2, rr, kang (f)); const bool on = f <= v + 0.001f;
        if (on) drawGlow (g, p, d * 2.6f, col, 0.22f * (0.4f + near));
        g.setColour (on ? col.withAlpha (0.5f + 0.5f * near).brighter (0.2f * hv) : off); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
    }
    for (int i = 0; i < 14; ++i)
    {
        const float f0 = v - 0.12f + 0.24f * (float) i / 14.0f, f1 = f0 + 0.24f / 14.0f + 0.002f;
        if (f1 < 0.0f || f0 > 1.0f) continue;
        const float near = 1.0f - std::abs ((f0 + f1) * 0.5f - v) / 0.12f;
        juce::Path p; p.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, kang (juce::jmax (0.0f, f0)), kang (juce::jmin (1.0f, f1)), true);
        g.setColour (col.withAlpha (0.12f * near)); g.strokePath (p, juce::PathStrokeType (rr * 0.4f * near));
        g.setColour (col.withAlpha (0.5f * near)); g.strokePath (p, juce::PathStrokeType (rr * 0.12f * near));
    }
    const float bk = 0.62f;
    const auto bodyR = juce::Rectangle<float> (rr * 2 * bk, rr * 2 * bk).withCentre (c2);
    { juce::ColourGradient b2 (control().brighter (0.12f), c2.x, c2.y - rr, control().darker (0.4f), c2.x, c2.y + rr, false); g.setGradientFill (b2); g.fillEllipse (bodyR); }
    const juce::Line<float> l (kring (c2, rr * bk * 0.2f, av), kring (c2, rr * bk * 0.9f, av));
    g.setColour (col.withAlpha (0.16f + 0.08f * hv)); g.drawLine (l, rr * 0.32f);
    g.setColour (col.withAlpha (0.34f + 0.1f * hv)); g.drawLine (l, rr * 0.17f);
    g.setColour (col.brighter (0.55f)); g.drawLine (l, rr * 0.075f);
}

float choiceWidth (const juce::String& word, float fontSize)
{
    return juce::GlyphArrangement::getStringWidth (body (fontSize, true), word) + 30.0f;
}
void drawChoice (juce::Graphics& g, juce::Rectangle<float> seg, const juce::String& word, bool on, juce::Colour col, float fontSize, float hover)
{
    // no box, no light behind it: hovered the word turns white, chosen it lights in its colour
    g.setColour (on ? col.brighter (0.35f) : juce::Colours::white.withAlpha (0.5f + 0.48f * hover));
    g.setFont (body (fontSize, true));
    g.drawText (word, seg, juce::Justification::centred);
}
}
