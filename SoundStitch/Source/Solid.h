// A tiny studio for knobs and slider caps: a solid shape, a panel under it, a big soft light up on the left, a thin one low on the right.
// It draws one picture (with the shadow on the panel as see-through black), which can be kept and reused: only the slit turns.
#pragma once
#include <cmath>
#include <vector>
#include <thread>
#include <algorithm>
namespace solid
{
using f = float;
struct V { f x, y, z; };
inline V operator+ (V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; } inline V operator- (V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; } inline V operator* (V a, f k) { return { a.x * k, a.y * k, a.z * k }; }
inline f dot (V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; } inline f len (V a) { return std::sqrt (dot (a, a)); } inline V nrm (V a) { return a * (1 / (len (a) + 1e-9f)); } inline V cross (V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline f cl (f v, f a = 0, f b = 1) { return v < a ? a : v > b ? b : v; } inline f mx (f a, f b, f t) { return a + (b - a) * t; } inline f ss (f a, f b, f v) { v = cl ((v - a) / (b - a)); return v * v * (3 - 2 * v); }
inline f fr (f v) { return v - std::floor (v); } inline f hs (int i) { unsigned x = (unsigned) i * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (x & 0xffffff) / 16777216.0f; }
const f PI = 3.14159265f, TAU = 2 * PI;
struct Mat { f diffuse = .03f, gloss = .5f, rough = .35f; bool turned = false; f metal = 0; f line = 0; };   // turned: brushed in circles
// what a mirror would see: the soft box, the strip, a little sky. rough widens and dims them
inline f room (V r, f rough)
{
    const V box = nrm ({ -.62f, -.62f, .72f }), strip = nrm ({ .80f, .42f, .36f }); const f a = std::acos (cl (dot (r, box), -1, 1)), b = std::acos (cl (dot (r, strip), -1, 1));
    const f wa = .34f + rough * .75f, wb = .16f + rough * .55f, ka = 1.0f / (1 + 5 * rough * rough), kb = .42f / (1 + 6 * rough * rough);
    return 1.55f * ka * std::exp (-std::pow (a / wa, 2.6f)) + kb * std::exp (-(b / wb) * (b / wb)) + .10f * cl (r.z * .5f + .5f) * cl (.6f - r.y * .5f) + .17f * std::exp (-std::pow (std::acos (cl (dot (r, nrm ({ -.35f, .80f, .30f })), -1, 1)) / .62f, 2.0f));
}
struct Pic { int w = 0, h = 0; f ox = 0, oy = 0; std::vector<f> px; };    // grey + alpha per pixel; ox, oy: where the shape's middle on the panel is
struct View { f tilt = .5f, scale = 23, left = 1.7f, right = 2.4f, top = 1.8f, bottom = 2.3f, shadow = 1, shadowLen = 1; int ss = 3; };
template <typename Shape> Pic render (const Shape& s, const View& v)
{
    Pic p; p.w = (int) std::ceil ((v.left + v.right) * v.scale); p.h = (int) std::ceil ((v.top + v.bottom) * v.scale); p.ox = v.left * v.scale; p.oy = v.top * v.scale; p.px.assign ((size_t) (p.w * p.h * 2), 0.0f);
    const f st = std::sin (v.tilt), ct = std::cos (v.tilt); const V dir { 0, -st, -ct }, down { 0, ct, -st }; const V key = nrm ({ -.55f, -.60f, .82f / v.shadowLen }), lit = nrm ({ -.55f, -.60f, .82f });
    auto row = [&] (int y0, int step) { for (int y = y0; y < p.h; y += step) for (int x = 0; x < p.w; ++x)
    {
        f sum = 0, al = 0; for (int q = 0; q < v.ss * v.ss; ++q)
        {
            const f sx = (x + (q % v.ss + .5f) / v.ss - p.ox) / v.scale, sy = (y + (q / v.ss + .5f) / v.ss - p.oy) / v.scale; const V o = V { sx, 0, 0 } + down * sy; f t = -(s.height() * 1.3f) / ct; const f tg = -o.z / dir.z; bool hit = false; V c {};
            for (int i = 0; i < 110 && t < tg; ++i) { c = o + dir * t; const f d = s.d (c); if (d < .0016f) { hit = true; break; } t += d * s.step(); }
            if (! hit)
            {   // the panel: only its shadow
                c = o + dir * tg; f sh = 1, u = .02f; for (int i = 0; i < 46 && u < 6; ++i) { const f d = s.d (c + key * u); sh = std::min (sh, 7.0f * d / u + .02f); if (sh < .02f) break; u += std::max (.025f, d * s.step()); } sh = ss (0, 1, cl (sh)); const f ao = cl (.35f + s.d ({ c.x, c.y, .02f }) * 2.6f); al += (1 - sh * ao) * v.shadow; continue;
            }
            const f e = .004f; const V n = nrm ({ s.d ({ c.x + e, c.y, c.z }) - s.d ({ c.x - e, c.y, c.z }), s.d ({ c.x, c.y + e, c.z }) - s.d ({ c.x, c.y - e, c.z }), s.d ({ c.x, c.y, c.z + e }) - s.d ({ c.x, c.y, c.z - e }) });
            const Mat m = s.mat (c, n); f ao = 0, k = 1; for (int i = 1; i <= 4; ++i) { const f h = .045f * i; ao += (h - s.d (c + n * h)) * k; k *= .7f; } ao = cl (1 - 2.4f * ao);
            f sh = 1, u = .03f; for (int i = 0; i < 26 && u < 3; ++i) { const f d = s.d (c + lit * u); sh = std::min (sh, 9.0f * d / u + .02f); if (sh < .03f) break; u += std::max (.03f, d * s.step()); } sh = ss (0, 1, cl (sh));
            const V near_ = nrm (dir + V { c.x * .30f, c.y * .30f, 0 }); const V r = nrm (near_ - n * (2 * dot (near_, n))); const f fres = m.metal + (1 - m.metal) * (.13f + .87f * std::pow (1 - cl (-dot (dir, n)), 4.0f)); f col = m.diffuse * (1.5f * cl (dot (n, lit)) * sh + .30f * (.5f + .5f * n.z)) * ao;
            if (m.turned)
            {   // brushed in circles: two bright bow ties that stay with the light, however the knob turns
                const V tan = nrm ({ -c.y, c.x, 0 }); const V eye = dir * -1; auto tie = [&] (V l, f pw) { const V h = nrm (l + eye); const f th = dot (tan, h); return std::pow (std::sqrt (std::max (0.0f, 1 - th * th)), pw); }; const f rr = std::sqrt (c.x * c.x + c.y * c.y); const f grain = .90f + .20f * hs ((int) (rr * 90));
                col += m.gloss * grain * (.46f * tie (nrm ({ -.95f, -.95f, .55f }), 60) + .16f * tie (nrm ({ .95f, -.55f, .50f }), 70) + .055f) * (1.15f - .35f * dot (c, nrm ({ .6f, .7f, 0 }))) * ao * mx (.55f, 1, sh);
            }
            else col += m.gloss * fres * (1 + 1.6f * m.metal) * room (r, m.rough) * mx (.35f, 1, ao) * mx (.45f, 1, sh);
            col += (.052f * cl (dot (n, nrm ({ -.62f, .72f, .30f }))) + .018f * cl (dot (n, nrm ({ .8f, .5f, .3f })))) * (1 - .85f * cl (n.z)) * ao * (1 - m.metal);      // a little light from the front, so the walls are seen
            if (m.metal > 0 && ! m.turned) { const f q = std::acos (cl (dot (nrm ({ n.x, n.y, 0 }), nrm ({ -.72f, -.70f, 0 })), -1, 1)); col += m.metal * (.85f * std::exp (-(q / .75f) * (q / .75f)) + .16f * std::exp (-std::pow ((PI - q) / .55f, 2.0f))) * cl (1.4f * std::sqrt (std::max (0.0f, 1 - n.z * n.z))) * mx (.4f, 1, sh); }
            col = mx (col, .80f * (.35f + .65f * cl (dot (n, lit)) * mx (.5f, 1, sh)), m.line); sum += std::sqrt (cl (col)); al += 1;       // sqrt: to screen brightness
        }
        const f n = (f) (v.ss * v.ss); p.px[(size_t) ((y * p.w + x) * 2)] = al > 0 ? sum / al : 0; p.px[(size_t) ((y * p.w + x) * 2 + 1)] = al / n;
    } };
    std::thread a (row, 0, 2); row (1, 2); a.join(); return p;
}
// ---- a slider cap lying along its line, scooped in the middle like on a mixing board. Length 2, the finger pushes along x ----
struct Cap
{
    f wide = .52f, high = .62f, dip = .55f, ends = .30f, flare = 0, round = .07f; int ribs = 9; f groove = .035f; f gloss = 1.0f, rough = .24f, dark = .016f; f lineW = .035f; f steel = 0, shoulder = .10f; bool edge = false;
    f height() const { return high; } f step() const { return .55f; }
    f top (f x) const { const f a = std::abs (x), in = 1 - ends; f t = high; if (a < in) { const f q = a / in; t = high * (1 - dip * (1 - q * q)); } else { const f q = (a - in) / ends; t = high - shoulder * q * q; } if (ribs > 0 && a < in * .94f && a > lineW * 1.6f) { const f q = fr ((a - lineW) / (in - lineW) * ribs * .5f); t -= groove * (ss (.60f, .80f, q) * (1 - ss (.84f, 1.0f, q))); } return t; }
    f half (f x) const { const f q = cl (std::abs (x)); return wide * (1 + flare * (q * q * (3 - 2 * q)) - flare * .35f); }
    f d (V p) const { const f qx = std::abs (p.x) - 1 + round, qy = std::abs (p.y) - half (p.x) + round, qz = p.z - top (p.x) + round; const f a = std::max (qx, 0.0f), b = std::max (qy, 0.0f), c = std::max (qz, 0.0f); return std::sqrt (a * a + b * b + c * c) + std::min (std::max (qx, std::max (qy, qz)), 0.0f) - round; }
    Mat mat (V p, V n) const { Mat m; m.diffuse = dark; m.gloss = gloss; m.rough = rough; m.metal = steel; if (n.z > .55f && std::abs (p.x) < lineW) m.line = 1; if (edge && std::abs (p.x) > 1 - ends * .9f && n.z > .2f) { m.metal = .30f; m.gloss = .8f; m.rough = .34f; m.diffuse = .03f; } return m; }
};
// ---- a round knob: a foot (smooth or cut), a top standing on it, a metal edge if it has one ----
struct Knob
{
    f foot = 1.0f, footH = .55f; int cuts = 0; f deep = .07f; int kind = 1; f turn = 0;      // kind 1: ribs with narrow gaps, 2: fine teeth, 3: soft waves, 4: a few wide grooves
    f top = .88f, high = .62f, cut = .05f, round = .02f; bool turned = false; f dish = 0; f step2 = 0, step2H = 0; int metal = 1; f gloss = 1.0f, dark = .016f, rough = .24f; f edgeRough = .22f; f taper = 0; bool ringsIn = false;   // metal: 0 none, 1 the cut edge, 2 the edge and its wall
    f height() const { return std::max (high, footH) + .02f; } f step() const { return cuts > 0 ? .62f : .85f; }
    f edge (f a) const { if (cuts == 0) return 1; const f q = fr ((a - turn) * cuts / TAU), t = std::abs (q - .5f) * 2; if (kind == 1) return 1 - deep * (1 - ss (.10f, .42f, t)); if (kind == 2) return 1 - deep * t; if (kind == 3) return 1 - deep * (.5f + .5f * std::cos (TAU * q)); return 1 - deep * (t < .30f ? std::sqrt (std::max (0.0f, 1 - (t / .30f) * (t / .30f))) : 0); }
    static f box (f r, f z, f R, f h, f rd) { const f x = r - R + rd, y = z - h + rd; return std::sqrt (std::max (x, 0.0f) * std::max (x, 0.0f) + std::max (y, 0.0f) * std::max (y, 0.0f)) + std::min (std::max (x, y), 0.0f) - rd; }
    f d (V p) const
    {
        const f r = std::sqrt (p.x * p.x + p.y * p.y); f a = r > foot + .2f ? r - foot * .97f : 0; if (r > foot + .2f && cuts > 0) { const f z = std::max (0.0f, p.z - footH); a = std::sqrt ((r - foot) * (r - foot) + z * z); } else a = box (r, p.z, foot * (cuts ? edge (std::atan2 (p.x, -p.y)) : 1) * (1 + taper * (1 - p.z / footH)), footH, .035f);
        const f R = top; f h = high; if (dish > 0 && r < R - cut) h -= dish * (1 - (r / (R - cut)) * (r / (R - cut))); f b = box (r, p.z, R, h, round); if (cut > 0) b = std::max (b, (r - R + p.z - high + cut) * .7071f); if (step2 > 0) b = std::min (b, box (r, p.z, step2, high + step2H, .015f)); return std::min (a, b);
    }
    Mat mat (V p, V n) const
    {
        const f r = std::sqrt (p.x * p.x + p.y * p.y); Mat m; m.diffuse = dark; m.gloss = gloss; m.rough = rough; const bool onTop = r < top + .012f && p.z > footH + .004f;
        if (onTop && metal && n.z < .985f && r > top - cut - .02f && (metal == 2 || n.z > .3f)) { m.metal = .8f; m.gloss = 1.05f; m.rough = edgeRough; m.diffuse = .04f; return m; }
        if (onTop && turned && n.z > .8f) { m.turned = true; m.gloss = .42f; m.diffuse = .010f; } return m;
    }
};
}
