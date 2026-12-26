// V13, next round (26 Dec, 00:33): the left and right arrows in metal, simple shapes, 271's light running through. 351 to 370. Every point worked out: how far inside the shape it is, which way the metal faces there, what it reflects
#include "v12.h"
namespace v12
{
namespace
{
d easeO (d x) { x = cl (x); return 1 - pow (1 - x, 3); } float bump (float x, float w) { return std::exp (-(x * x) / (w * w)); } d kick (d t, d len) { return t < 0 || t > 5 ? 0 : exp (-t / len); } d knock (d t, d len) { return t < 0 || t > len ? 0 : sin (PI * t / len); }
const juce::Colour ground (0xff050506);
struct V { float x, y; };
using Poly = std::vector<V>;
float inside (const Poly& p, float x, float y)   // the distance to its edge, below 0 inside
{
    float m = 1e9f, sgn = 1; const size_t n = p.size(); for (size_t i = 0, j = n - 1; i < n; j = i++) { const float ex = p[j].x - p[i].x, ey = p[j].y - p[i].y, wx = x - p[i].x, wy = y - p[i].y, u = juce::jlimit (0.0f, 1.0f, (wx * ex + wy * ey) / (ex * ex + ey * ey)), bx = wx - ex * u, by = wy - ey * u; m = juce::jmin (m, bx * bx + by * by); const bool c0 = y >= p[i].y, c1 = y < p[j].y, c2 = ex * wy > ey * wx; if ((c0 && c1 && c2) || (! c0 && ! c1 && ! c2)) sgn = -sgn; }
    return sgn * std::sqrt (m);
}
enum Finish { steel, dark, chrome }; enum Form { flat, fold, rod };
struct Part { Poly p; float round, x0, x1; Form form; Finish fin; float bevel; float ridge = 0; /* fold: where the arm's middle line is (its tip); 99: along the middle of the page */ float lean = .6f; float hole = 0; float level = 1; };
struct Sign { const char* name; std::vector<Part> parts; };
// every side pulled in by r: let out again by r, the corners are round
Poly pulledIn (const Poly& p, float r)
{
    float area = 0; const size_t n = p.size(); for (size_t i = 0; i < n; ++i) { const auto& a = p[i]; const auto& b = p[(i + 1) % n]; area += a.x * b.y - b.x * a.y; } const float w = area > 0 ? 1.0f : -1.0f; Poly o;
    for (size_t i = 0; i < n; ++i) { const auto& a = p[(i + n - 1) % n]; const auto& b = p[i]; const auto& c = p[(i + 1) % n]; auto nrm = [w] (V u, V v) { const float x = v.x - u.x, y = v.y - u.y, l = std::hypot (x, y); return V { -y / l * w, x / l * w }; }; const V m = nrm (a, b), k = nrm (b, c); const float den = 1 + m.x * k.x + m.y * k.y; o.push_back ({ b.x + (m.x + k.x) * r / den, b.y + (m.y + k.y) * r / den }); }
    return o;
}
Poly chevP (float tip, float H, float q, float lean, float qe = -1) { const float a = tip - H * lean, e = qe < 0 ? q : qe; return { { a - e, -H }, { a + e, -H }, { tip + q, 0 }, { a + e, H }, { a - e, H }, { tip - q, 0 } }; }
Part chevron (float tip, float H, float q, float lean, Form f, Finish k, float bevel = .9f, float round = .7f, float qe = -1, float level = 1) { return { pulledIn (chevP (tip, H, q, lean, qe), round), round, tip - H * lean - q, tip + q, f, k, bevel, tip, lean, 0, level }; }
Part tri (float x0, float x1, float H, Form f, Finish k, float bevel = 1.2f, float round = 1.6f, float hole = 0, float notch = 0) { Poly p { { x0, -H }, { x1, 0 }, { x0, H } }; if (notch > 0) p.push_back ({ x0 + notch, 0 }); return { pulledIn (p, round), round, x0, x1, f, k, bevel, 99, .6f, hole }; }
Part rods (float tip, float H, float r, float lean, Finish k, float level = 1) { return { { { tip - H * lean, H }, { tip, 0 } }, r, tip - H * lean - r, tip + r, rod, k, r, tip, lean, 0, level }; }
const std::vector<Sign>& signs()
{
    static const std::vector<Sign> s {
        { "One, brushed", { chevron (4, 11, 2.5f, .62f, flat, steel) } },
        { "Two, brushed", { chevron (-1.5f, 10, 2.1f, .6f, flat, steel, .8f, .6f, -1, .82f), chevron (8, 10, 2.1f, .6f, flat, steel, .8f, .6f) } },
        { "Triangle, brushed", { tri (-9, 11, 11, flat, steel, 1.3f, 2.6f) } },
        { "One, folded", { chevron (4, 11, 2.9f, .62f, fold, steel) } },
        { "Two, folded", { chevron (-1.8f, 10, 2.4f, .6f, fold, steel, .8f, .5f, -1, .85f), chevron (8.4f, 10, 2.4f, .6f, fold, steel, .8f, .5f) } },
        { "Triangle, folded", { tri (-9, 11, 11, fold, steel, 1.0f, 1.8f) } },
        { "One, a bent rod", { rods (6, 10, 2.1f, .62f, steel) } },
        { "Two, bent rods", { rods (0, 9.4f, 1.8f, .6f, steel, .85f), rods (9.4f, 9.4f, 1.8f, .6f, steel) } },
        { "One, chrome", { chevron (4, 11, 2.6f, .62f, flat, chrome) } },
        { "Two, chrome", { chevron (-1.5f, 10, 2.2f, .6f, flat, chrome, .8f, .6f, -1, .85f), chevron (8.2f, 10, 2.2f, .6f, flat, chrome, .8f, .6f) } },
        { "Triangle, chrome", { tri (-9, 11, 11, flat, chrome, 1.3f, 2.6f) } },
        { "One, dark with a bright edge", { chevron (4, 11, 2.7f, .62f, flat, dark, .9f) } },
        { "Two, dark with a bright edge", { chevron (-1.6f, 10, 2.3f, .6f, flat, dark, .8f, .6f), chevron (8.4f, 10, 2.3f, .6f, flat, dark, .8f, .6f) } },
        { "Triangle, dark with a bright edge", { tri (-9, 11, 11, flat, dark, 1.1f, 2.6f) } },
        { "Two blades", { chevron (5, 12, 3.2f, .66f, fold, steel, .6f, .2f, .35f) } },
        { "Frame", { tri (-9, 11.5f, 11.5f, flat, steel, .8f, 2.6f, 2.7f) } },
        { "Slim triangle", { tri (-12, 13, 7, fold, steel, .8f, 1.2f) } },
        { "Double triangle", { tri (-12.5f, 1, 9.5f, flat, steel, 1.0f, 1.6f), tri (.5f, 14, 9.5f, flat, steel, 1.0f, 1.6f) } },
        { "Arrow head", { tri (-10, 12, 11, fold, steel, .9f, 1.2f, 0, 5.5f) } },
        { "One dark, one bright", { chevron (-1.6f, 10, 2.3f, .6f, flat, dark, .8f, .6f), chevron (8.4f, 10, 2.3f, .6f, flat, steel, .8f, .6f) } } };
    return s;
}
float grainAt (int i, int j) { unsigned h = (unsigned) (i * 374761393 + j * 668265263); h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f - .5f; }
float sky (float ry) { return ry < -.04f ? .62f + .42f * juce::jlimit (0.0f, 1.0f, (-ry - .04f) * 1.3f) : ry < .10f ? .62f - .55f * (ry + .04f) / .14f : .07f + .52f * juce::jlimit (0.0f, 1.0f, (ry - .10f) * 1.35f); }
struct Now { d hov, th, tc; };
void draw (juce::Graphics& g, const Sign& s, P at, d dir, float scale, const Now& n)
{
    constexpr float half = 19; const float over = 2.0f, k = scale * over; const int N = (int) (half * 2 * k); juce::Image im (juce::Image::ARGB, N, N, true); const float run = (float) (fr (n.th / 1.15) * 1.7 - .35), c = n.tc < .45 ? (float) (n.tc / .45 * 1.7 - .35) : 9.0f, pur = (float) kick (n.tc, .35), hv = (float) n.hov; const auto L = lit (cC); const float pr = mix (1, L.getFloatRed() * 1.06, pur), pg = mix (1, L.getFloatGreen() * 1.06, pur), pb = mix (1, L.getFloatBlue() * 1.06, pur);
    float X0 = 99, X1 = -99; for (auto& q : s.parts) { X0 = juce::jmin (X0, q.x0); X1 = juce::jmax (X1, q.x1); }
    { juce::Image::BitmapData dd (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i)
    {
        const float y = ((float) j + .5f) / k - half, x = (((float) i + .5f) / k - half) * (float) dir; float r = 0, gg = 0, b = 0, A = 0;
        for (auto& q : s.parts)
        {
            auto D = [&] (float px, float py) { if (q.form == rod) { const float ax = q.p[0].x, ay = q.p[0].y, bx = q.p[1].x, by = q.p[1].y, wy = std::abs (py), u = juce::jlimit (0.0f, 1.0f, ((px - ax) * (bx - ax) + (wy - ay) * (by - ay)) / ((bx - ax) * (bx - ax) + (by - ay) * (by - ay))); return std::hypot (px - ax - (bx - ax) * u, wy - ay - (by - ay) * u) - q.round; } float v = inside (q.p, px, py) - q.round; if (q.hole > 0) v = juce::jmax (v, -(v + q.hole)); return v; };
            const float e = D (x, y), cov = juce::jlimit (0.0f, 1.0f, .5f - e * k); if (cov <= 0) continue; const float h = .12f; float nx = (D (x + h, y) - D (x - h, y)) / (2 * h), ny = (D (x, y + h) - D (x, y - h)) / (2 * h); const float len = juce::jmax (.001f, std::hypot (nx, ny)); nx /= len; ny /= len;
            // which way it faces (z: towards the eye)
            float ex, ey; const float in = -e; if (q.form == rod) { const float t = juce::jlimit (0.0f, 1.0f, 1 - in / q.round); ex = nx * t; ey = ny * t; }
            else { const float t = juce::jlimit (0.0f, 1.0f, 1 - in / q.bevel), tt = t * t * (3 - 2 * t); ex = nx * .80f * tt; ey = ny * .80f * tt; if (q.form == fold) { const float fl = 1 - tt; float side, ox, oy; if (q.ridge > 90) { side = juce::jlimit (-1.0f, 1.0f, y / .35f); ox = .10f; oy = .55f; } else { const float mid = q.ridge - std::abs (y) * q.lean, dist = x - mid; side = juce::jlimit (-1.0f, 1.0f, dist / .35f); const float w = 1 / std::sqrt (1 + q.lean * q.lean); ox = .55f * w; oy = .55f * w * q.lean * (y < 0 ? -1.0f : 1.0f); } if (q.ridge > 90) { ex += .12f * fl; ey += side * oy * fl; } else { ex += side * ox * fl; ey += side * oy * fl; } } }
            const float ez = std::sqrt (juce::jmax (.05f, 1 - ex * ex - ey * ey)), sx = -ex /* the light mirrored with the sign: both of them look alike */, u = (x - X0) / (X1 - X0), s_ = u + y * .012f, band = bump (s_ - run, .20f), cb = bump (s_ - c, .20f), face = juce::jmax (0.0f, sx * -.30f + ey * -.72f + ez * .62f);
            float v; if (q.fin == chrome) { const float ry = 2 * ez * ey + (q.form == flat ? y / 15.0f * .85f : 0) + sx * .15f; v = sky (ry); }
            else { const float line = q.form == rod || q.ridge < 90 ? (x + std::abs (y) * q.lean) * 2.6f : y * 2.6f; const int q0 = (int) std::floor (line); const float f0 = line - (float) q0, gr = mix (grainAt (q0, 3), grainAt (q0 + 1, 3), f0) + .35f * grainAt (i / 2, j); v = .21f + .66f * face * face + .10f * std::pow (face, 14.0f) + (q.form == flat ? .10f * (1 - u) - .06f + .12f * bump (y * .07f + u - .45f, .28f) : 0) + .10f * gr * (ez > .8f ? 1.0f : .3f);
                if (q.fin == dark) { const float edge = juce::jlimit (0.0f, 1.0f, 1 - in / (q.bevel * .95f)); v = .13f + .05f * gr + .06f * (1 - (y + 11) / 22) + edge * (.30f + .62f * face * face); } }
            v *= q.level * mix (.88f, 1.0f, hv); const float shine = hv * band * 1.0f + cb * 1.0f; v = v * (1 - .20f * hv + .85f * shine) + shine * (.11f + .27f * face * (q.fin == dark ? .8f : 1.0f)); v = juce::jlimit (0.0f, 1.0f, v);
            const float cool = q.fin == dark ? .02f : .012f; r = r * (1 - cov) + cov * juce::jmin (1.0f, v * pr * (1 - cool)); gg = gg * (1 - cov) + cov * juce::jmin (1.0f, v * pg); b = b * (1 - cov) + cov * juce::jmin (1.0f, v * pb * (1 + cool * 1.5f)); A = A + cov * (1 - A);
        }
        if (A > 0) dd.setPixelColour (i, j, juce::Colour::fromFloatRGBA (juce::jmin (1.0f, r / A), juce::jmin (1.0f, gg / A), juce::jmin (1.0f, b / A), A));
    } }
    const float ox = (float) (dir * 2.6 * knock (n.tc, .28)) * scale; juce::Graphics::ScopedSaveState ks (g); g.setOpacity (1); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (im, R (half * 2 * scale, half * 2 * scale).withCentre (at.translated (ox, 0)));
}
}
int metal14 (const juce::File& out, const juce::String& what)   // metal|film or still time
{
    const auto args = juce::StringArray::fromTokens (what, "|", ""); const bool film = args[1] == "film"; const int fps = 25, cw = 650, chh = 118, W0 = 2 * cw + 20, H0 = 10 * chh + 34; const d len = 4.8;
    struct Go { bool right; d in, click, out_; }; const Go first { true, .7, 1.5, 2.2 }, second { false, 2.6, 3.4, 4.1 }; Frames f { out.getChildFile ("metal") }; f.dir.deleteRecursively();
    for (int n = 0; n < (film ? (int) (len * fps) : 1); ++n)
    {
        const d t = film ? n / (d) fps : args[1].getDoubleValue(); auto im = canvas (W0, H0, args.size() > 2 ? args[2].getIntValue() : 1); juce::Graphics g (im); if (args.size() > 2) g.addTransform (juce::AffineTransform::scale ((float) args[2].getIntValue())); g.fillAll (ground);
        for (int i = 0; i < 20; ++i)
        {
            const d x0 = 18 + (i % 2) * cw, y0 = 10 + (i / 2) * chh, y = y0 + 70, xl = x0 + 180, xr = x0 + 460, c = (xl + xr) / 2; word (g, juce::String (351 + i), R ((float) x0, (float) y0 + 2, 44, 22), bf (14, true), W (.95)); word (g, signs()[(size_t) i].name, R ((float) x0 + 40, (float) y0 + 2, 300, 22), bf (14), W (.5));
            for (auto& q : { first, second }) { const d hov = sm ((t - q.in) / .16) * (1 - sm ((t - q.out_) / .22)), tc = t >= q.click ? t - q.click : 99; draw (g, signs()[(size_t) i], pt (q.right ? xr : xl, y), q.right ? 1.0 : -1.0, 2.0f, { hov, mx (0, t - q.in), tc }); }
            const bool later = t >= second.click; const d u = later ? t - second.click : t - first.click, dir = later ? -1 : 1, e = easeO (u / .42); const char* was = later ? "Soft Punch" : "Init"; const char* is = later ? "Init" : "Soft Punch"; const auto fnt = bf (18, true); if (u < 0) word (g, was, R ((float) c - 100, (float) y - 20, 200, 28), fnt, W (.96), M); else { word (g, was, R ((float) (c - 100 - dir * 34 * e), (float) y - 20, 200, 28), fnt, W (.96 * (1 - sm (u / .15))), M); word (g, is, R ((float) (c - 100 + dir * 34 * (1 - e)), (float) y - 20, 200, 28), fnt, W (.96 * sm ((u - .13) / .2)), M); }
            const d pos = later ? 1 - easeO ((t - second.click) / .4) : easeO ((t - first.click) / .4); for (int k = 0; k < 5; ++k) { g.setColour (W (.22)); g.fillEllipse (R (3.8f, 3.8f).withCentre (pt (c + (k - 2) * 11, y + 21))); } g.setColour (lit (cC)); g.fillRoundedRectangle (R ((float) (7 + 6 * sin (PI * fr (mn (.999, pos)))), 4.2f).withCentre (pt (c + (pos - 2) * 11, y + 21)), 2.1f);
            const d fx = xr, sx = xl; d cx = c, cy = 46; auto go = [&] (d a0, d b0, d x, d yy) { const d v = sm ((t - a0) / (b0 - a0)); cx = mix (cx, x, v); cy = mix (cy, yy, v); }; go (.25, .7, fx, 22); go (2.2, 2.6, sx, 22); go (4.1, 4.6, c, 46); cursor (g, cx + 3, y + cy, .95);
        }
        if (film) f.add (im); else savePng (im, out.getChildFile ("metal.png"));
    }
    return 0;
}
}
