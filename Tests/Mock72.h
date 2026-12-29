#pragma once
// 929 to 933 (30 December 2026, 00:15): the glow of the bars, "a little more expensive", and light that comes out of the little knob. What makes it finer: the light is worked out for every point, as real light falls off; where it is strongest it goes to
// white instead of to more color; it comes and goes slowly; a hairline on the edge, no flat color over the bar.
#include "Mock71.h"
namespace mock72
{
using namespace mock71;
enum Fine { glass = 60, eclipse, pearl, fromKnob, fromDot, endOfFine };
inline const char* const fineNames[] { "Glass bars", "Eclipse", "Light under glass", "Light out of the knob", "Light out of the dot" };
inline void plan72 (Scene69& s, int kind) { if (kind < glass) { plan71 (s, kind); return; } plan71 (s, barGlow); for (auto& q : s.goals) q.when = .12 + (q.when - .12) * .85; for (auto& b : s.bands) if (b.when < 1.0e5) b.when = .12 + (b.when - .12) * .85; }
// Light of a strength given for each point (from the area's top left, in the window's points): color where it is faint, nearly white where it is strong.
template <typename F> inline void light (G& g, R area, C k, float white_, const F& how)
{
    const float scale = 2.0f; const int w = juce::roundToInt (area.getWidth() * scale), h = juce::roundToInt (area.getHeight() * scale); if (w < 2 || h < 2) return; juce::Image im (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); { const juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly); const float r0 = k.getFloatRed(), g0 = k.getFloatGreen(), b0 = k.getFloatBlue();
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const float v = how (((float) x + .5f) / scale, ((float) y + .5f) / scale); if (v < .003f) continue; const auto noise = (float) (((juce::uint32) (x * 1973 + y * 9277) * 2654435761u) >> 24) / 255.0f - .5f; const float a = juce::jlimit (0.0f, 1.0f, v + noise * .010f), to = white_ * juce::jlimit (0.0f, 1.0f, v * v * 1.5f); const auto put = [&] (float c) { return (juce::uint8) juce::jlimit (0.0f, 255.0f, (c + (1 - c) * to) * a * 255.0f + .5f); }; reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y))->setARGB ((juce::uint8) (a * 255.0f + .5f), put (r0), put (g0), put (b0)); } }
    g.setOpacity (1.0f); g.drawImage (im, area, juce::RectanglePlacement::stretchToFit);
}
inline float bell (float x) { return std::exp (-x * x); }
inline float edgeOf (float x, float s) { return .5f * (1 + std::erf (x / (s * 1.4142f))); }   // a straight edge, blurred
inline float slow (double a, double in, double stay, double out) { const auto s = [] (float x) { return x * x * x * (x * (6 * x - 15) + 10); }; return s (unit (a / in)) * (1 - s (unit ((a - in - stay) / out))); }
// A hairline along the top (and, fainter, the bottom) of a bar: brightest at `at`, gone at the ends.
inline bool& withLine() { static bool on = true; return on; }   // (30 December, 02:36: "no more of that thin line")
inline void hairline (G& g, R r, C k, float at, float wide, float al, float K, bool top) { if (al < .01f || ! withLine()) return; const float y = top ? r.getY() : r.getBottom(); juce::ColourGradient z (k.withAlpha (0.0f), r.getX() + 7 * K, 0, k.withAlpha (0.0f), r.getRight() - 7 * K, 0, false); for (int i = 1; i < 16; ++i) { const float u = (float) i / 16, v = bell ((u - at) / wide); z.addColour (u, whiter (k, .25f + .60f * v).withAlpha (juce::jlimit (0.0f, 1.0f, al * v))); } g.setGradientFill (z); g.fillRect (r.getX() + 7 * K, y - .45f * K, r.getWidth() - 14 * K, .9f * K); }
inline void lights72 (G& g, const Scene69& s, int kind, double t)
{
    if (kind < glass) { lights71 (g, s, kind, t); return; } if (t < 0 || t > 6) return; const float K = s.k; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    for (const auto& q : s.goals)
    {
        const double a = t - q.when; if (a < 0) continue; const R r = q.r.reduced (2 * K, 3 * K); const float c = 8 * K, w = r.getWidth(), h = r.getHeight(); const C k = triad::ui::bandColour (q.band), soft_ = whiter (k, .55f); const auto clip = [&] { Path p; p.addRoundedRectangle (r, c); g.reduceClipRegion (p); };
        switch (kind)
        {
            case glass:   // dark glass, lit from its lower edge; the upper edge catches a hairline
            {
                const float e = slow (a, .80, .35, 1.35), at = .30f + .16f * unit (a / 2.5); { G::ScopedSaveState o (g); clip(); light (g, r, k, .55f, [=] (float x, float y) { const float u = (x / w - at) / .42f, up = (h - y) / h; return e * (.40f * bell (u) * std::exp (-up * 2.6f) + .035f * (1 - y / h)); }); }
                { const R under (r.getX(), r.getBottom(), w, 13 * K); light (g, under, k, .3f, [=] (float x, float y) { return e * .20f * bell ((x / w - at) / .30f) * std::exp (-y / (3.6f * K)); }); }
                hairline (g, r, k, at, .30f, .95f * e, K, false); hairline (g, r, k, at + .10f, .34f, .42f * e, K, true); letters (g, q, soft_, .55f * e); break;
            }
            case eclipse:   // the light is behind the bar: one sees it only round its edge
            {
                const float e = slow (a, .85, .30, 1.35), m = 22 * K; const R wide_ = r.expanded (m); { G::ScopedSaveState o (g); Path p; p.addRectangle (wide_.expanded (2)); p.addRoundedRectangle (r, c); p.setUsingNonZeroWinding (false); g.reduceClipRegion (p); const float drift = .36f + .22f * unit (a / 2.6); light (g, wide_, k, .80f, [=] (float x, float y) { const float X = x - m, Y = y - m; const auto box = [&] (float sg) { return (edgeOf (X, sg) - edgeOf (X - w, sg)) * (edgeOf (Y, sg) - edgeOf (Y - h, sg)); }; const float side = .42f + .58f * bell ((X / w - drift) / .42f); return e * side * (.95f * box (1.7f * K) + .55f * box (6.5f * K)); }); }
                letters (g, q, soft_, .45f * e); break;
            }
            case pearl:   // a small light under the glass that wanders slowly along the bar
            {
                const float e = slow (a, .55, .75, 1.10), at = -.02f + .92f * smooth (unit (a / 2.3)); { G::ScopedSaveState o (g); clip(); light (g, r, k, .70f, [=] (float x, float y) { const float dx = (x - at * w) / (54 * K), dy = (y / h - .62f); const float d2 = dx * dx + dy * dy * .9f; return e * (.44f / (1 + 3.2f * d2) * bell (dx * .52f) + .05f * bell (dx * .22f)); }); }
                hairline (g, r, k, at, .15f, .90f * e, K, true); hairline (g, r, k, at, .20f, .55f * e, K, false); lettersSwept (g, q, k, at, .22f, .95f * e); letters (g, q, soft_, .30f * e); break;
            }
            case fromKnob: case fromDot:
            {
                const bool knob = kind == fromKnob; const float cx = q.r.getX() - r.getX() + (knob ? q.r.getWidth() * .873f : 14.5f * K), cy = h * .5f, e = slow (a, .30, .75, 1.25), reach = (knob ? cx : w - cx) * (.10f + .90f * easeOut (a / 1.05)); { G::ScopedSaveState o (g); clip(); light (g, r, k, .75f, [=] (float x, float y) { const float dx = x - cx, dy = y - cy, along = knob ? -dx : dx, d_ = std::sqrt (dx * dx + dy * dy); const float cone = bell (dy / (h * .30f + juce::jmax (0.0f, along) * .20f)) * std::exp (-juce::jmax (0.0f, along) / (reach * .55f + 6 * K)) * smooth (unit ((along + 7 * K) / (16 * K))), core = std::exp (-d_ / (7.5f * K)); return e * (.40f * cone * unit ((reach - along) / (22 * K)) + .42f * core); }); }
                hairline (g, r, k, knob ? juce::jmax (.05f, (cx - reach * .45f) / w) : juce::jmin (.95f, (cx + reach * .45f) / w), .26f, .50f * e, K, true); const P z (r.getX() + cx, r.getCentreY());
                if (knob) { g.setColour (k.withAlpha (.22f * e)); g.drawEllipse (R (20 * K, 20 * K).withCentre (z), 3.4f * K); g.setColour (whiter (k, .60f).withAlpha (.95f * e)); g.drawEllipse (R (19.4f * K, 19.4f * K).withCentre (z), 1.1f * K); } else { soft69 (g, z, 12 * K, whiter (k, .3f), .60f * e); dot67 (g, z, 3.2f * K, whiter (k, .80f), e); }
                const float go = unit (a / 1.05); if (go < 1) lettersSwept (g, q, k, knob ? .87f - .87f * go : .06f + .94f * go, .20f, .9f); letters (g, q, soft_, .55f * at61 (a, .3, .9) * e); break;
            }
            default: break;
        }
    }
}
inline const std::vector<int>& kept72() { static const std::vector<int> v { flying, sparks, stars, stardust, fireflies, pixels, cells, underglow, glowLights, embers, constellation, glimmer, streaks, underline, reading, roundOnce, openLine, edgeLight, halo, glowWave, toKnob }; return v; }
inline void films72 (const juce::File& dir, Home67& home, const S& only)
{
    for (int kind = glass; kind < endOfFine; ++kind)
    {
        const int number = 929 + kind - glass; if (only.isNotEmpty() && ! only.contains (S (number))) continue; const S name = fineNames[kind - glass];
        filmDither = "bayer:bayer_scale=4"; Stage69 s (home); s.kind = kind; s.show = lights72; s.times = plan72; const R was = s.view; s.view = was.withTop (-288); Film m (dir, S (number) + " " + name, s.view, 900, { 700, 420 }); s.attach (m); const R full = s.view; const float asp = full.getHeight() / full.getWidth(); const R close_ (0, full.getBottom() - 520 * asp - 6, 520, 520 * asp);
        m.over = [&] (G& g, d t)
        {
            s.draw (g, t); const R head (full.getX(), full.getY(), full.getWidth(), -full.getY() - 1); g.setColour (juce::Colours::black); g.fillRect (head); const float w = (head.getWidth() - 36 - 6 * 8) / 7;
            for (int i = 0; i < (int) kept72().size(); ++i) { const int j = kept72()[(size_t) i]; const R c (head.getX() + 18 + (float) (i % 7) * (w + 8), head.getY() + 8 + (float) (i / 7) * 83, w, 62); { G::ScopedSaveState o (g); miniature71 (g, c, j, std::fmod (t + .41 * i, 3.0) - .1, s.lamp); } g.setFont (stitch::body (11.0f, true)); g.setColour (W (.62f)); g.drawText (S (numberOf (j)) + " " + nameOf (j) + (j == toKnob ? "?" : ""), c.withY (c.getBottom() + 2).withHeight (16), juce::Justification::centred, false); }
            g.setColour (W (.14f)); g.fillRect (head.getX(), head.getBottom() - 28, head.getWidth(), 1.0f); g.setFont (stitch::body (13.0f, true)); g.setColour (W (.55f)); g.drawText ("In contention", R (head.getX() + 18, head.getBottom() - 26, 160, 24), juce::Justification::centredLeft, false); g.setColour (s.lamp); g.drawText ("New: " + S (number) + " " + name, R (head.getRight() - 460, head.getBottom() - 26, 442, 24), juce::Justification::centredRight, false);
        };
        const auto look = [&] (R r) { m.view = r; m.k = (float) m.w / r.getWidth(); }; m.hold (.30); m.to (s.me.translated (3, 5), .5); m.hold (.2); s.tap (m, [&] { s.go (m); }); m.hold (2.9);
        for (int i = 1; i <= 9; ++i) { const float u = smooth ((float) i / 9); look ({ full.getX() + (close_.getX() - full.getX()) * u, full.getY() + (close_.getY() - full.getY()) * u, full.getWidth() + (close_.getWidth() - full.getWidth()) * u, full.getHeight() + (close_.getHeight() - full.getHeight()) * u }); m.frame(); }
        m.hold (.25); s.go (m); m.hold (3.2); look (full); m.hold (.05);
    }
}
inline void gifs (const juce::File& dir, const S& only) { Home67 home; films72 (dir, home, only); }
}
