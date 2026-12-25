// Mockups (25 Dec, 03:12): twenty kinds of quiet light under the Filter's line. Darker than before, only there to tell what is under the line from what is over it. Sharp: worked out for every pixel
#include "v12.h"
#include "../../Source/Ui.h"
#include "../../Source/FxLive.h"
#include <thread>
namespace v12
{
namespace
{
const juce::Colour ink { 0xff08080a }; std::vector<float> resp; d t = 0, cut = .5; int pxW = 520;
d at (d u) { const d x = cl (u) * (resp.size() - 1); const size_t i = (size_t) mn (x, (d) resp.size() - 2); return mix (resp[i], resp[i + 1], x - (d) i); }
d top (d u) { const d y = mn (76, -6 - 20 * log10 (at (u) + 1e-5) * 2.15); return y > -38 ? y : -38 - 22 * tanh ((-38 - y) / 22); }
d let (d u) { return pow (cl (at (u) * .95, 0, 1.1), .4); }
d nz (d x, d y) { const d ix = floor (x), iy = floor (y), u = sm (x - ix), v = sm (y - iy); auto h = [] (d m, d n) { return hs (m * 1.17 + n * 57.31); }; return mix (mix (h (ix, iy), h (ix + 1, iy), u), mix (h (ix, iy + 1), h (ix + 1, iy + 1), u), v); }
d fb (d x, d y) { return .50 * nz (x, y) + .28 * nz (x * 2.03 + 7, y * 2.03 + 3) + .14 * nz (x * 4.1 + 1, y * 4.1 + 9) + .08 * nz (x * 8.2 + 4, y * 8.2 + 2); }
d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
d net (d x, d y, d q0) { const d px = fr (x) * TAU - 250, py = fr (y) * TAU - 250; d i = px, j = py, c = 1; static const d ph[] { 0, 1.9, 4.1, 2.6, 5.3 }; for (int k = 0; k < 5; ++k) { const d q = q0 * (k % 2 ? 1 : -1) + ph[k]; const d ni = px + cos (q - i) + sin (q + j), nj = py + sin (q - j) + cos (q + i); i = ni; j = nj; c += 1 / hypot (px / (sin (i + q) / .005), py / (cos (j + q) / .005)); } c = abs (1.17 - pow (c / 5, 1.4)); return pow (c, 7); }
// f (u 0..1, x, y, h 0 at the floor .. 1 at the line, q how far under the line) -> how bright; one value for every pixel of the box
template <class Fn> void under (Fn f)
{
    const int nx = pxW, ny = juce::roundToInt (nx * 138 / 246.0); std::vector<float> tp ((size_t) nx), v ((size_t) (nx * ny)); for (int i = 0; i < nx; ++i) tp[(size_t) i] = (float) top ((i + .5) / nx);
    auto part = [&] (int o) { for (int j = o; j < ny; j += 2) { const d y = -69 + 138 * (j + .5) / ny; for (int i = 0; i < nx; ++i) { const d y0 = tp[(size_t) i], q = y - y0; if (q < -1.5) continue; const d u = (i + .5) / nx; v[(size_t) (j * nx + i)] = (float) (cl (f (u, -124 + 248 * u, y, cl ((69 - y) / mx (6, 69 - y0)), mx (0, q))) * cl (q + 1)); } } }; std::thread a (part, 0); part (1); a.join();
    juce::Image im (juce::Image::RGB, nx, ny, false); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) b.setPixelColour (i, j, ink.interpolatedWith (col, v[(size_t) (j * nx + i)])); }
    juce::Graphics::ScopedSaveState k (*G); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->setOpacity (1); G->drawImage (im, R (-124, -69, 248, 138));
}
void theLine() { juce::Path l; for (int i = 0; i <= 480; ++i) { const P z = pt (-124 + 248 * (i / 480.0), top (i / 480.0)); i ? l.lineTo (z) : l.startNewSubPath (z); } for (int i = 9; i > 0; --i) { G->setColour (juce::Colours::white.withAlpha (.014f + .003f * (float) (9 - i))); G->strokePath (l, juce::PathStrokeType (1.5f + .62f * (float) i, juce::PathStrokeType::curved)); } stk (l, .88, 1.5, 1, false); }
juce::Path areaPath (d down = 0) { juce::Path l; l.startNewSubPath (pt (-125, 80)); for (int i = 0; i <= 480; ++i) l.lineTo (pt (-124 + 248 * (i / 480.0), top (i / 480.0) + down)); l.lineTo (pt (125, 80)); l.closeSubPath(); return l; }
template <class Fn> void inside (Fn f) { juce::Graphics::ScopedSaveState k (*G); G->reduceClipRegion (areaPath()); f(); }
void tint (d a0, d a1) { under ([=] (d, d, d, d h, d) { return mix (a0, a1, h); }); }

void a1() {}     // (the plugin's own, see tile)
void a2() { under ([] (d u, d, d, d, d q) { return .46 * exp (-q / 24) * (.75 + .35 * fb (u * 5 + t * .10, t * .12)) + .05; }); }
void a3() { under ([] (d u, d, d y, d, d) { const d H = 30 + 26 * fb (u * 3.2 - t * .06, t * .10); return .05 + .46 * exp (-(69 - y) / H) * (.65 + .5 * let (u)); }); }
void a4() { under ([] (d u, d, d y, d, d) { return .13 + .13 * fb (u * 4 + t * .05, y / 60 + t * .03); }); }
void a5() { under ([] (d u, d, d y, d h, d) { const d X = u * 4.4, Y = y / 42, w = fb (X + t * .07, Y - t * .05), z = fb (X + 2.2 * w - t * .04, Y + 2.0 * w + 4); return .06 + .62 * pow (z, 2.2) * (1 - .35 * h); }); }
void a6() { under ([] (d, d x, d y, d h, d) { const d s = x + .62 * y; const d r = pow (nz (s / 11 + t * .10, 3), 2.2) * .8 + pow (nz (s / 27 - t * .06, 9), 2) * .8; return .05 + .40 * r * (.35 + .65 * h); }); }
void a7() { under ([] (d, d x, d y, d, d) { const d px = -124 + 248 * cut, py = top (cut) - 8, a = atan2 (x - px, mx (.5, y - py)), r = hypot (x - px, y - py); const d ray = .55 * pow (nz (a * 9 + t * .10, 2), 2) + .45 * pow (nz (a * 21 - t * .13, 6), 2.4); return .05 + (.60 * ray + .10) * exp (-r / 92) + .16 * exp (-r / 18); }); }
void a8() { tint (.05, .05); inside ([] { for (int i = 0; i < 156; ++i) { const d u = (i + .5) / 156, x = -124 + 248 * u, y0 = top (u); if (y0 > 68) continue; const d v = pow (.5 + .5 * sin (u * 23 + t * .5 + 2.3 * sin (u * 9 - t * .3)), 2.0) * .42 + .07; juce::ColourGradient g (C (v * .9, 0), pt (x, 69), C (v * .28, 0), pt (x, y0), false); G->setGradientFill (g); G->fillRect (R ((float) (x - .36), (float) y0, .72f, (float) (70 - y0))); } }); }
void a9() { under ([] (d, d x, d y, d h, d) { const d s = (x + .85 * y + 150 + 14 * sin (t * .22)) / 58, f = fr (s), e = sm (f / .10) * sm ((.62 - f) / .16); return .05 + .30 * e * (.45 + .55 * h) * (.8 + .25 * hs (floor (s) + 4)); }); }
void a10() { tint (.03, .10); inside ([] { for (int k = 1; k <= 13; ++k) { const d w = fr (t * .11), z = k - 1 + w, dn = 5 * z + .32 * z * z; juce::Path l; for (int i = 0; i <= 480; ++i) { const P q = pt (-124 + 248 * (i / 480.0), top (i / 480.0) + dn); i ? l.lineTo (q) : l.startNewSubPath (q); } stk (l, .52 * exp (-z / 5.2) * sm (z / .8), .8, 0, false); } }); }
void a11() { under ([] (d u, d, d y, d, d) { return .09 + .09 * fb (u * 3 + t * .03, y / 70); }); inside ([] { for (int i = 0; i < 300; ++i) { const d sp = .006 + .012 * hs (i + 3), u = fr (hs (i) + .02 * sin (t * .3 + i)), y = 72 - 150 * fr (hs (i + 7) + t * sp), q = y - top (u); if (q < 2) continue; const d tw = pow (.5 + .5 * sin (t * (.5 + 1.0 * hs (i + 1)) + i * 2.4), 3); dt (-124 + 248 * u, y, .32 + .55 * hs (i + 5), (.10 + .55 * tw) * cl (q / 14)); } }); }
void a12() { under ([] (d u, d, d y, d h, d) { const d p1 = u * 24 + 1.6 * sin (u * 7 + t * .20) + .7 * sin (y / 26 + u * 9 - t * .25), f = .5 + .5 * sin (p1); return .04 + .34 * pow (f, 1.7) * (.55 + .45 * h) + .07 * pow (f, 14); }); }
void a13() { under ([] (d u, d, d y, d h, d) { return .06 + .55 * mn (1, net (u * 1.55, y / 160 + .4, t * .32)) * (1 - .55 * h); }); }
void a14() { tint (.10, .04); inside ([] { for (int k = 0; k < 22; ++k) { const d v = (k + .5) / 22, y0 = -52 + 122 * pow (v, 1.35); juce::Path l; for (int i = 0; i <= 260; ++i) { const d u = i / 260.0; const P q = pt (-124 + 248 * u, y0 + (1 + 3.4 * v) * (sin (u * (30 - 17 * v) + t * .55 + k * 1.7) * .6 + sin (u * (13 - 6 * v) - t * .38 + k * .9))); i ? l.lineTo (q) : l.startNewSubPath (q); } stk (l, .10 + .26 * v, .55 + .45 * v, 0, false); } }); }
void a15() { under ([] (d u, d, d, d, d q) { return .055 + .55 * exp (-q / 5.5) * (.85 + .15 * sin (u * 8 + t * .5)) + .10 * exp (-q / 30); }); }
void a16() { under ([] (d, d x, d y, d, d) { const d cx = 78 * sin (t * .28) + 14 * sin (t * .61), r = hypot ((x - cx) * .62, y - 58); return .06 + .42 * gau (r, 46) + .10 * gau (r, 95); }); }
void a17() { tint (.03, .03); inside ([] { const d s = 3.5; for (int j = 0; j < 40; ++j) for (int i = -36; i <= 36; ++i) { const d x = i * s + (j % 2) * s / 2, y = 68 - j * s * .866, u = (x + 124) / 248; if (u < 0 || u > 1) continue; const d q = y - top (u); if (q < 1) continue; const d v = exp (-q / 40) * (.55 + .65 * fb (u * 5 + t * .09, y / 45 - t * .07)); dt (x, y, .28 + .95 * v, .16 + .34 * v); } }); }
void a18() { tint (.09, .03); inside ([] { for (int i = 0; i < 118; ++i) { const d u = (i + hs (i)) / 118, H = (.35 + .60 * hs (i + 9)) * mx (0, 69 - top (u)), x = -124 + 248 * u, sw = 7 * sin (t * .55 + u * 7 + hs (i + 2)) * H / 90; if (H < 3) continue; juce::Path l; l.startNewSubPath (pt (x, 70)); l.quadraticTo (pt (x + .15 * sw, 69 - H * .55), pt (x + sw, 69 - H)); const d v = .16 + .34 * hs (i + 4); juce::ColourGradient g (C (v, 0), pt (x, 69), C (0, 0), pt (x, 69 - H), false); G->setGradientFill (g); G->strokePath (l, juce::PathStrokeType (.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }); }
void a19() { under ([] (d u, d, d y, d, d) { d v = .05; for (int k = 0; k < 4; ++k) { const d top_ = top (cl (u)) * (1 - .24 * k) + 10 + 17 * k + (9 - k) * (fb (u * (3 + 1.7 * k) + k * 5 + t * (.035 + .02 * k), 2 + k) * 2 - 1); const d q = y - top_; if (q > 0) v = mix (v, .30 - .055 * k, cl (q * 2)) * (1 - .0 * k) + .10 * exp (-q / 7) * (1 - .18 * k); } return v * (1 - .25 * cl ((y - 30) / 40)); }); }
void a20() { under ([] (d, d x, d y, d, d) { const d v = cl ((y + 45) / 114), w = 9 + 44 * v, px = -124 + 248 * cut, row = pow (nz (y * mix (.9, .28, v) , t * .55 + 3), 1.3), off = 13 * v * (nz (y * mix (.7, .25, v) + 40, t * .4) * 2 - 1); return .05 + .62 * gau (x - px - off, w * (.35 + .75 * row)) * pow (row, 1.6); }); }
struct Look { const char* name; void (*f)(); }; const Look looks[] { { "Curtains, softer and darker", a1 }, { "Light hanging from the line", a2 }, { "Light rising from the floor", a3 }, { "An even tint", a4 }, { "Mist", a5 }, { "Slanted rays", a6 }, { "Rays out of the peak", a7 }, { "Silk threads", a8 }, { "Window light", a9 }, { "Echoes of the line", a10 }, { "Dust in the light", a11 }, { "Velvet", a12 }, { "Quiet water", a13 }, { "A lake at night", a14 }, { "Only a rim of light", a15 }, { "One light, wandering", a16 }, { "Fine dots", a17 }, { "Grass", a18 }, { "Hills in the mist", a19 }, { "Moonlight on water", a20 } };
void shapeAt (d q) { static const char* seq[] { "Low pass", "Phaser 48 +", "Peak 24", "Low pass" }; auto no = [] (const char* n) { int k = 0; for (auto& z : ss::filters::types()) { if (juce::String (z.name) == n) return k; ++k; } return 0; }; cut = .56 + .13 * sin (TAU * q / 9); auto rs = [&] (int z) { const int ty = no (seq[z]); return ss::filters::response (ty, (float) (20 * pow (1000, cut)), .45f, ss::filters::types()[(size_t) ty].shapeDefault, 1.0f, 301); }; const int k = mn (3, floor (q / 3)); const d into = sm (cl ((q - 3 * k) / .7)); resp = rs (k); if (k > 0 && into < 1) { const auto o = rs (k - 1); for (size_t i = 0; i < resp.size(); ++i) resp[i] = (float) mix (o[i], resp[i], into); } }
void tile (juce::Graphics& g, R b, int i) { const auto look = looks[i]; if (i == 0) { ss::ui::fxart::Live l; l.v = { 1.0 }; l.T = 6 + t; l.resp = resp; g.setColour (ink); g.fillRoundedRectangle (b, 14); ss::ui::fxart::drawLive (g, b, "Filter", cC.brighter (0.12f), l); } else inBox (g, b, cC.brighter (0.12f), [&] { look.f(); theLine(); }, 14); word (g, juce::String (61 + i), R (b.getX() + 4, b.getBottom() + 6, 30, 22), bf (14, true), W (.95)); word (g, look.name, R (b.getX() + 34, b.getBottom() + 6, 420, 22), bf (14), W (.62)); }
}
int ambients (const juce::File& out, const juce::String& what)
{
    if (what.contains ("still")) for (int part = 0; part < 2; ++part)   // ten on a sheet, sharp
    {
        const int bw = 500, bh = 280, W0 = 2 * bw + 48, H0 = 5 * (bh + 38) + 20; auto im = canvas (W0, H0, 2); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colour (0xff050506)); pxW = bw * 2; t = 5.2; shapeAt (part ? 7.8 : 1.2); for (int i = 0; i < 10; ++i) tile (g, R ((float) (16 + (i % 2) * (bw + 16)), (float) (14 + (i / 2) * (bh + 38)), (float) bw, (float) bh), part * 10 + i); savePng (im, out.getChildFile ("ambient" + juce::String (part + 1) + ".png"));
    }
    else for (int part = 0; part < 5; ++part)   // four in a film
    {
        const int bw = 500, bh = 280; pxW = bw; Frames f { out.getChildFile ("ambient" + juce::String (part + 1)) }; f.dir.deleteRecursively(); for (int n = 0; n < 90; ++n) { auto im = canvas (2 * bw + 48, 2 * (bh + 38) + 20, 1); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506)); t = 4 + n * .1; shapeAt (n * .1); for (int i = 0; i < 4; ++i) tile (g, R ((float) (16 + (i % 2) * (bw + 16)), (float) (14 + (i / 2) * (bh + 38)), (float) bw, (float) bh), part * 4 + i); f.add (im); }
    }
    return 0;
}
}
