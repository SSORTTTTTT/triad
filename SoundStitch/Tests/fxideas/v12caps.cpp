// Mockups (25 Dec, 01:22-01:24): slider caps like on a mixing board, lying along the line; and more of the knobs he liked (turned metal, metal edge, from above, long shadow) with a shorter, dimmer light
#include "v12.h"
#include "../../Source/Solid.h"
#include <map>
namespace v12
{
namespace
{
const juce::Colour page { 0xff050506 }; const d A0 = PI * 1.25, A1 = PI * 2.75;
P on (P c, d r, d a) { return pt (c.x + r * sin (a), c.y - r * cos (a)); } d ang (d f) { return A0 + (A1 - A0) * f; }
juce::Colour glowC (juce::Colour c, d v) { return v <= 1 ? page.interpolatedWith (c, (float) cl (v)) : c.interpolatedWith (juce::Colours::white, (float) cl (v - 1)); }
juce::Image toImage (const solid::Pic& p) { juce::Image im (juce::Image::ARGB, p.w, p.h, true); juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) { const float v = p.px[(size_t) ((y * p.w + x) * 2)], a = p.px[(size_t) ((y * p.w + x) * 2 + 1)]; const auto q = [] (float z) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (z * 255)); }; b.setPixelColour (x, y, juce::Colour (q (v), q (v), q (juce::jmin (1.0f, v * 1.04f)), q (a))); } return im; }
struct Shot { juce::Image im; float ox = 0, oy = 0, px = 1; };
float gScale = 1;     // pixels per point of the picture being drawn
void put (juce::Graphics& g, const Shot& s, P c) { g.setOpacity (1); g.drawImageTransformed (s.im, juce::AffineTransform::translation (-s.ox, -s.oy).scaled (1 / s.px).translated ((float) c.x, (float) c.y)); }
d bell (d f, d v, d s) { const d q = (f - v) / s; return exp (-q * q); }

// ================= sliders =================
struct SCap { const char* name; solid::Cap c; float tilt; bool trail; };
const std::vector<SCap>& scaps()
{
    static const std::vector<SCap> v = [] { std::vector<SCap> o; auto add = [&] (const char* n, solid::Cap c, float t, bool tr) { o.push_back ({ n, c, t, tr }); }; solid::Cap c;
        add ("Mixing board", c, 0, false); c = {}; c.ribs = 0; c.dip = .62f; c.ends = .14f; c.gloss = 1.3f; add ("Smooth, scooped", c, .40f, false); c = {}; c.flare = .36f; add ("Wider at the ends", c, 0, false);
        c = {}; c.flare = .30f; c.ribs = 15; c.lineW = 0; c.groove = .03f; add ("Wider at the ends, fine ridges, no line", c, .40f, false); c = {}; c.high = .72f; add ("Seen from the front", c, .72f, false);
        c = {}; c.ends = .20f; c.edge = true; add ("Mixing board, metal ends", c, .40f, true); c = {}; c.ribs = 0; c.flare = .34f; c.dip = .6f; c.ends = .16f; c.gloss = 1.3f; add ("Smooth, wider at the ends", c, .40f, true); c = {}; c.flare = .36f; c.high = .70f; add ("Wider at the ends, from the front", c, .68f, true);
        c = {}; c.ribs = 19; c.lineW = 0; c.groove = .03f; c.ends = .16f; add ("Ridges all along, no line", c, 0, true); c = {}; c.dip = .72f; c.ends = .20f; c.high = .80f; add ("Deep scoop", c, .55f, true); return o; }(); return v;
}
const Shot& scap (int k, d size) { static std::map<std::pair<int, int>, Shot> m; auto& s = m[{ k, juce::roundToInt (size * gScale * 100) }]; if (s.im.isNull()) { const auto& c = scaps()[(size_t) k]; solid::View v; v.tilt = c.tilt; v.scale = (float) (size * gScale); v.left = 1.35f; v.right = 1.75f; v.top = 1.15f; v.bottom = 1.35f; v.ss = size * gScale > 40 ? 3 : 5; v.shadow = .92f; const auto p = solid::render (c.c, v); s = { toImage (p), p.ox, p.oy, gScale }; } return s; }
// the line: a slot in the panel; with a quiet light behind the cap, or none
void slider (juce::Graphics& g, int k, d x, d y, d w, d v, juce::Colour ca, juce::Colour cb, d hv, d size)
{
    const auto& s = scaps()[(size_t) k]; const bool two = ca != cb; const d px = x + w * v, th = size / 20; const float hh = (float) (3.6 * th);
    if (size > 30) { put (g, scap (k, size), pt (px, y + size * s.c.high * sin (s.tilt) * .32)); return; } g.setColour (W (.15)); g.fillRoundedRectangle (R ((float) x - hh / 2, (float) y - hh / 2 + .5f, (float) w + hh, hh), hh / 2); g.setColour (juce::Colour (0xff000001)); g.fillRoundedRectangle (R ((float) x - hh / 2, (float) y - hh / 2 - .25f, (float) w + hh, hh - .1f), hh / 2);
    if (s.trail) { const int n = (int) (w * 2); for (int i = 0; i < n; ++i) { const d f = (i + .5) / n, q = (f - v) * w / (150 * th), l = (two ? .14 + .80 * exp (-abs (q) / .28) : f <= v ? .14 + .86 * exp (q / .32) : 0) * (1 + .22 * hv); if (l < .012) continue; g.setColour (glowC (two ? (f < v ? ca : cb) : ca, l)); g.fillRect (R ((float) (x + i * .5), (float) (y - 1.1 * th), .55f, (float) (2.2 * th))); } }
    if (two) { g.setColour (W (.30)); g.fillRect (R ((float) (x + w / 2) - .5f, (float) (y + 11 * th), 1, (float) (4 * th))); }
    put (g, scap (k, size), pt (px, y + size * s.c.high * sin (s.tilt) * .32));
}
void sliderPage (juce::Graphics& g, const d* v, int hot)
{
    for (int k = 0; k < 10; ++k)
    {
        const d x = 26 + 612 * (k / 5), y = 44 + 116 * (k % 5); word (g, juce::String (k + 11) + "   " + scaps()[(size_t) k].name, R ((float) x, (float) y, 420, 20), bf (12.5, true), W (.60));
        slider (g, k, x + 46, y + 68, 0, 0, cC, cC, 0, 42);
        const char* n[] { "Crossfade", "Low end", "Output" }; const juce::String t[] { juce::String (13.4 * v[0], 1) + " ms", juce::String (100 - juce::roundToInt (v[1] * 100)) + " / " + juce::String (juce::roundToInt (v[1] * 100)), juce::String (-24 + 28 * v[2], 1) + " dB" };
        for (int i = 0; i < 3; ++i) { const d X = x + 158 + 142 * i, Y = y + 72; const bool h = i == hot; const auto a = i == 1 ? cA : cC, b = i == 1 ? cB : cC; word (g, n[i], R ((float) X, (float) Y - 38, 90, 18), bf (12.5, h), W (h ? .95 : .55)); word (g, t[i], R ((float) X, (float) Y - 38, 118, 18), bf (12.5, true), h ? lit (a.interpolatedWith (b, (float) v[1])) : W (.92), Rt); slider (g, k, X + 4, Y, 110, v[i], a, b, h ? 1 : 0, 17.5); }
    }
    word (g, "No light", R (26, 14, 300, 20), bf (12.5), W (.42)); word (g, "A quiet light behind", R (638, 14, 300, 20), bf (12.5), W (.42));
}

// ================= knobs =================
struct KCap { const char* name; solid::Knob k; float tilt; float shadowLen; int light; };
const std::vector<KCap>& kcaps()
{
    static const std::vector<KCap> v = [] { std::vector<KCap> o; auto add = [&] (const char* n, solid::Knob k, float t, float sh = 1, int l = 0) { o.push_back ({ n, k, t, sh, l }); }; solid::Knob k; const float T = .46f;
        // turned metal
        k = {}; k.turned = true; k.metal = 0; k.foot = .9f; k.top = .98f; k.cut = .03f; add ("Turned metal", k, 0); const auto plain = k; k.metal = 1; k.cut = .05f; add ("Turned metal, metal edge", k, 0); k = {}; k.turned = true; k.cuts = 60; k.kind = 2; k.deep = .06f; k.top = .86f; add ("Turned metal, fine teeth", k, 0); k = {}; k.turned = true; k.foot = .9f; k.top = 1; k.cut = .05f; k.step2 = .66f; k.step2H = .10f; add ("Turned metal, two steps", k, 0); k = {}; k.turned = true; k.foot = .9f; k.footH = .4f; k.top = 1; k.cut = .06f; k.dish = .16f; add ("Turned metal, dished", k, 0);
        // from above, metal edge
        k = {}; k.cuts = 28; k.top = .92f; k.high = .60f; k.footH = .56f; k.cut = .035f; add ("From above, thin metal edge", k, T); k.cut = .11f; k.high = .66f; add ("From above, wide metal edge", k, T); k.cut = .06f; k.turned = true; add ("From above, turned metal and edge", k, T); k = {}; k.cuts = 44; k.deep = .05f; k.high = .92f; k.footH = .86f; k.top = .93f; k.cut = .06f; add ("From above, tall, fine ribs", k, T); k = {}; k.foot = .98f; k.top = .98f; k.high = .7f; k.footH = .5f; k.cut = .06f; k.metal = 2; k.taper = .06f; add ("From above, smooth, metal edge", k, T);
        // from above, a long shadow
        k = {}; k.cuts = 28; k.top = .92f; k.high = .8f; k.footH = .78f; k.cut = .02f; k.metal = 0; add ("Long shadow", k, T, 2); k.cut = .06f; k.high = .84f; k.metal = 1; add ("Long shadow, metal edge", k, T, 2); k.turned = true; add ("Long shadow, turned metal", k, T, 2); k = {}; k.cuts = 10; k.kind = 4; k.deep = .13f; k.high = .8f; k.footH = .76f; k.top = .8f; k.cut = .05f; add ("Long shadow, ten grooves", k, T, 2); k = {}; k.cuts = 9; k.kind = 3; k.deep = .10f; k.high = .82f; k.footH = .76f; k.top = .84f; k.cut = .05f; add ("Long shadow, soft waves", k, T, 2);
        // metal edge
        k = {}; k.cuts = 28; k.top = .88f; k.cut = .035f; add ("Thin metal edge", k, 0); k.cut = .10f; add ("Wide metal edge", k, 0); k = {}; k.cuts = 28; k.top = .88f; k.cut = .05f; k.dish = .05f; k.turned = true; add ("Metal edge, turned metal", k, 0); k = {}; k.top = .98f; k.cut = .07f; add ("Metal edge, no notches", k, 0); k = {}; k.cuts = 10; k.kind = 4; k.deep = .14f; k.top = .82f; k.cut = .05f; add ("Metal edge, ten grooves", k, 0);
        // five lights, on the same knob
        for (int l = 0; l < 5; ++l) { static const char* n[] { "Light: short", "Light: shorter", "Light: short and faint", "Light: short, a faint trail behind", "Light: short, no line round it" }; k = {}; k.cuts = 28; k.top = .92f; k.high = .60f; k.footH = .56f; k.cut = .05f; add (n[l], k, T, 1, l); }
        return o; }(); return v;
}
const Shot& kcap (int i, d rr, d turn)
{
    const auto& c = kcaps()[(size_t) i]; const int ph = c.k.cuts > 0 ? juce::roundToInt (fr (turn * c.k.cuts / TAU) * 6) % 6 : 0; static std::map<std::tuple<int, int, int>, Shot> m; auto& s = m[{ i, juce::roundToInt (rr * gScale * 100), ph }];
    if (s.im.isNull()) { auto k = c.k; k.turn = (float) (ph / 6.0 * TAU / juce::jmax (1, k.cuts)); solid::View v; v.tilt = c.tilt; v.scale = (float) (rr * .66 * gScale); v.shadowLen = c.shadowLen; v.left = 1.35f; v.top = 1.6f; v.right = c.shadowLen > 1.5f ? 2.9f : 1.9f; v.bottom = c.shadowLen > 1.5f ? 3.0f : 1.9f; v.ss = v.scale > 40 ? 2 : 4; v.shadow = .9f; const auto p = solid::render (k, v); s = { toImage (p), p.ox, p.oy, gScale }; }
    return s;
}
void line (juce::Graphics& g, P c, d r, const std::function<d (d)>& lev, const std::function<d (d)>& wid, juce::Colour col, bool overBlack)
{
    const int n = 170; for (int i = 0; i < n; ++i) { const d a = i / (d) n, b = (i + 1.15) / n, m = (a + b) / 2, l = lev (m); if (l < .008) continue; const d wa = wid (a) / 2, wb = wid (b) / 2; juce::Path p; p.startNewSubPath (on (c, r - wa, ang (a))); p.lineTo (on (c, r + wa, ang (a))); p.lineTo (on (c, r + wb, ang (b))); p.lineTo (on (c, r - wb, ang (b))); p.closeSubPath(); g.setColour (overBlack ? col.withAlpha ((float) cl (l)) : glowC (col, l)); g.fillPath (p); }
}
void knob3 (juce::Graphics& g, int i, P c, d rr, d v, juce::Colour col, d hv)
{
    rr *= 1 + .05 * (hv > .5 ? 1 : 0); const auto& q = kcaps()[(size_t) i]; const d u = rr / 23, a = ang (v), up = 1 + .2 * hv, R0 = rr * .66;
    if (q.shadowLen > 1.5f) { juce::ColourGradient fl (juce::Colour (0xff1d1d20), pt (c.x - rr * .25, c.y - rr * .3), juce::Colour (0x00050506), pt (c.x - rr * .25 + rr * 1.85, c.y - rr * .3), true); fl.addColour (.35, juce::Colour (0xff17171a)); g.setGradientFill (fl); g.fillEllipse (R ((float) (3.7 * rr), (float) (3.7 * rr)).withCentre (pt (c.x - rr * .25, c.y - rr * .3))); }
    if (q.light != 4) line (g, c, rr, [] (d) { return .11; }, [=] (d) { return 1.3 * u; }, juce::Colours::white, true);
    const d drop = R0 * q.k.high * sin (q.tilt) * .5; put (g, kcap (i, rr, a), pt (c.x, c.y + drop));
    // the light: brightest at the value, gone a little way to each side
    const d sig = q.light == 1 ? .040 : .066, pk = (q.light == 2 ? .52 : .88) * up; for (int k = 1; k <= 14; ++k) { const d z = k / 14.0, s = sig * 1.5 * (1.02 - z), w = 6.5 * u * (.3 + z * .9); juce::Path p; p.addCentredArc ((float) c.x, (float) c.y, (float) rr, (float) rr, 0, (float) ang (juce::jmax (0.0, v - s)), (float) ang (juce::jmin (1.0, v + s)), true); g.setColour (col.withAlpha ((float) (.016 * pk))); g.strokePath (p, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    line (g, c, rr, [=] (d f) { const d b = pk * bell (f, v, sig); return q.light == 3 && f < v ? juce::jmax (b, .26 * up * exp ((f - v) / .30)) : b; }, [=] (d f) { return (1.3 + 1.1 * bell (f, v, sig * 1.1)) * u; }, col.brighter (.12f), true);
    // the slit, exactly the plugin's, lying on the top
    const P t = pt (c.x, c.y + drop - R0 * (q.k.high + q.k.step2H - q.k.dish * .8) * sin (q.tilt)); juce::Graphics::ScopedSaveState z (g); g.addTransform (juce::AffineTransform::scale (1, (float) cos (q.tilt), (float) t.x, (float) t.y)); const juce::Line<float> l (on (t, rr * .62 * .2, a), on (t, rr * .62 * .9, a)); g.setColour (col.withAlpha ((float) (.16 + .08 * hv))); g.drawLine (l, (float) (rr * .32)); g.setColour (col.withAlpha ((float) (.34 + .1 * hv))); g.drawLine (l, (float) (rr * .17)); g.setColour (col.brighter (.55f)); g.drawLine (l, (float) (rr * .075));
}
void cell (juce::Graphics& g, int k, d x, d y, const d* v, int hot)
{
    knob3 (g, k, pt (x + 118, y + 96), 54, v[0], cC, 0); const char* n[] { "Drive", "Tone", "Mix" }; for (int i = 0; i < 3; ++i) { const P c = pt (x + 40 + 78 * i, y + 236); const bool h = i == hot; const juce::String t = i == 1 ? (v[1] > .5 ? juce::String (.5 * pow (36.0, v[1]), 2) + " kHz" : juce::String (juce::roundToInt (500 * pow (36.0, v[1]))) + " Hz") : juce::String (juce::roundToInt (v[i] * 100)) + "%"; knob3 (g, k, c, 23, v[i], cC, h ? 1 : 0); word (g, n[i], R (90, 18).withCentre (pt (c.x, c.y - 46)), bf (h ? 13.5 : 12.5, h), W (h ? .95 : .6), M); word (g, t, R (90, 18).withCentre (pt (c.x, c.y + 46)), bf (13, true), h ? lit (cC) : W (.92), M); }
    word (g, juce::String (k + 21) + "   " + kcaps()[(size_t) k].name, R ((float) x - 6, (float) y + 308, 248, 20), bf (12.5, true), W (.8), M);
}
}
int caps (const juce::File& out, const juce::String& what)
{
    auto moves = [] (int f, d* v, int& hot, d a0, d a1, d a2) { const d t = f / 12.5; v[0] = a0; v[1] = a1; v[2] = a2; hot = -1; auto go = [&] (int i, d a, d b, d from, d to) { if (t >= a && t < b) { hot = i; const d u = (t - a) / (b - a); v[i] = u < .42 ? mix (v[i], from, sm (u / .42)) : u < .8 ? mix (from, to, sm ((u - .42) / .38)) : mix (to, v[i], sm ((u - .8) / .2)); } }; go (0, .3, 3.6, .02, 1.0); go (1, 3.9, 6.2, .05, .95); go (2, 6.5, 8.8, .1, 1.0); };
    if (what.startsWith ("caps-sliders"))
    {
        const int W0 = 1240, H0 = 624; if (what != "caps-sliders-still") { gScale = 1; Frames f { out.getChildFile ("caps-sliders") }; f.dir.deleteRecursively(); for (int i = 0; i < 114; ++i) { auto im = canvas (W0, H0, 1); juce::Graphics g (im); g.fillAll (page); d v[3]; int hot; moves (i, v, hot, .40, .5, .80); sliderPage (g, v, hot); f.add (im); } }
        gScale = 2; auto im = canvas (W0, H0, 2); juce::Graphics g (im); g.fillAll (page); g.addTransform (juce::AffineTransform::scale (2)); const d v[] { .46, .62, .80 }; sliderPage (g, v, 0); savePng (im, out.getChildFile ("Sliders 11-20.png")); return 0;
    }
    const int w = 1240, h = 346, rows = 5;
    if (what != "caps-knobs-still") { gScale = 1; for (int s = 0; s < rows; ++s) { Frames f { out.getChildFile ("caps-knobs" + juce::String (s + 1)) }; f.dir.deleteRecursively(); for (int i = 0; i < 114; ++i) { auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (page); d v[3]; int hot; moves (i, v, hot, .66, .55, .72); for (int q = 0; q < 5; ++q) cell (g, s * 5 + q, 14 + 246 * q, 8, v, hot); f.add (im); } } }
    gScale = 2; auto im = canvas (w, h * rows, 2); juce::Graphics g (im); g.fillAll (page); g.addTransform (juce::AffineTransform::scale (2)); const d v[] { .66, .55, .72 }; for (int k = 0; k < 5 * rows; ++k) cell (g, k, 14 + 246 * (k % 5), 8 + h * (k / 5), v, 0); savePng (im, out.getChildFile ("Knobs 21-45.png")); return 0;
}
}
