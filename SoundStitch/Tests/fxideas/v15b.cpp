// Hyper / Dimension, Bode, Delay
#include "v15.h"
namespace v15
{
namespace
{
void hyper (int k, d T)
{
    const d A = A1(), L = now.level, hit = now.count, m = .78; if (k == 2) T += now.rush * 1.15; d sz = .98, bri = 1; if (k == 10) { sz = .42 + .78 * L; bri = .35 + .75 * L; } const int half = 13; const d gap = 9.0 / 13 * 1.35;
    std::unique_ptr<Mv> mv; if (k == 14) mv = std::make_unique<Mv> (0, 0, .10 * Spr (1.6, .3), 1 + .55 * A1 (.02, .20));
    auto height = [&] (d x, d f, int s) -> d   // how far the floor (or the ceiling) stands towards the middle
    {
        const d r = hypot (x / 120, (f - .42) * 1.25);
        switch (k)
        {
            case 1: return 34 * Ring (r, 1.7, .20, .9);
            case 12: return A1 (.02, .24) * 58 * pow (mn (1, abs (x) / 120), 2) * (.3 + .7 * f);
            case 16: return 30 * Two (r, 1.7, .16, .9);
            case 17: return 15 * A1 (.02, .30) * (sin (x * .060 + 9 * now.t + s) + sin (f * 9 - 11 * now.t)) + 4 * A;
            case 20: return A1 (.02, .24) * 9.0 * (f * 6 - floor (f * 6)) * (f > .02 ? 1 : 0);
            default: return 0;
        }
    };
    auto at = [&] (int s, d i, d f) -> P
    {
        d wide = k == 6 ? 1 + 1.5 * A1 (.02, .22) : 1; d x = i * gap * mix (3 + 9 * m, 10 + 46 * m, f) * sz * wide * 1.0, y = (9 + 53 * f) * sz; if (k == 3) y += 26 * A1 (.02, .22); if (k == 4) y *= 1 - .96 * Dip (.05, .05) + .42 * Dip (.20, .08);
        y -= height (x, f, s) * (.25 + .75 * f); if (k == 5) { const d th = s * .42 * Spr (1.3, .36), c = cos (th), q = sin (th); const d x1 = x * c - y * q * s; y = s * (y * c * 1.0 + x * q * s * .55) * s; x = x1; }
        return pt (x, s * y);
    };
    auto grid = [&] (d dx, d dy, d al0, int wh)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            for (int i = -half; i <= half; ++i)
            {
                const d base = al0 * bri * (.30 + .60 * m) * (i % 3 == 0 ? 1 : .62); if (k == 9) { for (int j = 0; j < 14; ++j) { const d f0 = j / 14.0, f1 = (j + 1.0) / 14; const d q = Ring (f0, 1.6, .13, .5); const P a1 = at (s, i, f0), b1 = at (s, i, f1); ln (a1.x, a1.y, b1.x, b1.y, base * .5 + 1.1 * q, 1.4, q > .4); } continue; }
                juce::Path q; const int n = k == 1 || k == 12 || k == 16 || k == 17 || k == 20 ? 26 : 2; for (int j = 0; j <= n; ++j) { const P z = at (s, i, j / (d) n) + pt (dx, dy * s); j ? q.lineTo (z) : q.startNewSubPath (z); } G->setColour (C (mn (1, base + (k == 1 || k == 16 || k == 2 || k == 6 ? .35 * A : 0)), wh ? 1 : i == 0)); G->strokePath (q, juce::PathStrokeType (1.4f));
            }
            for (int j = 0; j < 9; ++j)
            {
                const d f = pow (fr (j / 9.0 + T * .22), 2.2); d al = al0 * bri * (.16 + .74 * f) * (.45 + .55 * m), q9 = k == 9 ? Ring (f, 1.6, .13, .5) : 0; const int white = wh || j % 3 == 0 || q9 > .4; const int n = k == 1 || k == 12 || k == 16 || k == 17 || k == 5 ? 44 : 2; const d W = mn (half, 126 / mx (.1, gap * mix (3 + 9 * m, 10 + 46 * m, f) * sz * (k == 6 ? 1 + 1.5 * A : 1)));
                juce::Path q; for (int i = 0; i <= n; ++i) { const P z = at (s, W * (2.0 * i / n - 1), f) + pt (dx, dy * s); i ? q.lineTo (z) : q.startNewSubPath (z); } G->setColour (C (mn (1, al + q9), white)); G->strokePath (q, juce::PathStrokeType ((float) (1.4 + q9)));
            }
        }
    };
    if (k == 15 || k == 18) for (int s = -1; s <= 1; s += 2) for (int j = 0; j < 7; ++j) for (int i = -half + 1; i < half; ++i)
    {
        const d f0 = pow (j / 7.0, 1.7), f1 = pow ((j + 1) / 7.0, 1.7), h1 = hs (i * 3.7 + j * 11.3 + s * 5 + hit * 1.9); const d on = k == 15 ? (h1 > .62 ? 1 : 0) * A1 (.01, .24) : A1 (.012, .24) * (h1 > .35 ? 1 : .0); if (on < .02) continue;
        P a1 = at (s, i, f0), b1 = at (s, i + 1, f0), c1 = at (s, i + 1, f1), d1 = at (s, i, f1); d fill = k == 15 ? (.35 + .65 * h1) * on : .55 * on; int white = h1 > .88; if (k == 18) { const float lift = (float) (-s * on * (8 + 44 * h1) * (.35 + .65 * f1)); const P up (0, lift); const P sh = a1 + b1 + c1 + d1; juce::ignoreUnused (sh); for (auto* z : { &a1, &b1, &c1, &d1 }) *z += up; white = h1 > .8; }
        juce::Path q; q.addQuadrilateral (a1.x, a1.y, b1.x, b1.y, c1.x, c1.y, d1.x, d1.y); G->setColour (C (fill, white ? 1 : 0)); G->fillPath (q); if (k == 18) { G->setColour (C (on, 1)); G->strokePath (q, juce::PathStrokeType (.9f)); }
    }
    grid (0, 0, k == 18 ? 1 - .5 * A : 1, 0);
    if (k == 13) { const d q = A1 (.02, .28); if (q > .02) for (int e = -1; e <= 1; e += 2) grid (e * 17 * q, 6 * q * e, .55 * q, e > 0); }
    if (k == 7) for (int j = 1; j < 5; ++j) for (int i = -half; i <= half; ++i) { const d f = pow (j / 5.0, 1.5), h1 = hs (i * 5.1 + j * 13.7 + hit * 3.3); if (h1 < .55) continue; const P a1 = at (1, i, f), b1 = at (-1, i, f); const d q = A1 (.03, .22), up = mn (1, 1.25 * q); if (q < .03) continue; ln (a1.x, a1.y, a1.x, mix (a1.y, b1.y, up), .35 + .65 * h1 * q, 1.0 + 1.6 * f, h1 > .85); if (up < .98) dt (a1.x, mix (a1.y, b1.y, up), 1.5 + f, q, 1); }
    if (k == 8) for (int s = -1; s <= 1; s += 2) for (int j = 1; j < 6; ++j) for (int i = -half; i <= half; ++i) { const d f = pow (j / 5.5, 1.5), h1 = hs (i * 4.3 + j * 9.7 + s * 3 + hit * 2.1), h = (14 + 46 * h1 * h1) * (.35 + .65 * f) * A1 (.015, .22); if (h1 < .35 || h < .8) continue; const P a1 = at (s, i - .34, f), b1 = at (s, i + .34, f), c1 = at (s, i, f) + pt (0, -s * h); juce::Path q; q.addTriangle (a1, b1, c1); G->setColour (C (.40 + .5 * h1, h1 > .86)); G->fillPath (q); ln (a1.x, a1.y, c1.x, c1.y, .9, .8, 1); }
    if (k == 11) for (int z = 2; z >= 0; --z) for (int s = -1; s <= 1; s += 2) { auto f = [=] (d u) { const d g = u * (17 + 6 * z), c = floor (g), p1 = g - c, h1 = hs (c * 3.1 + z * 17 + hit * 5), h2 = hs ((c + 1) * 3.1 + z * 17 + hit * 5); return s * (9 * sz - (.0 + 1) * (s > 0 ? 1 : 1) * 0) - s * 0 + -s * 0 + s * -1 * (mix (h1, h2, p1) * (18 + 16 * (2 - z)) * A1 (.015, .24) * pow (sin (PI * u), .6)) ; }; juce::Path q; q.startNewSubPath (pt (-124, s * 9 * sz)); for (int i = 0; i <= 240; ++i) q.lineTo (pt (-124 + 248 * i / 240.0, f (i / 240.0))); q.lineTo (pt (124, s * 9 * sz)); q.closeSubPath(); G->setColour (juce::Colour (0xff08080a).withAlpha ((float) A)); G->fillPath (q); G->setColour (C ((.25 + .2 * (2 - z)) * A, 0)); G->fillPath (q); G->setColour (C ((.5 + .25 * (2 - z)) * A, z == 0)); G->strokePath (q, juce::PathStrokeType (1.1f)); }
    if (k == 19) { const d q = A1 (.02, .26); for (int s = -1; s <= 1; s += 2) for (int j = 0; j < 9; ++j) { const d f = pow (fr (j / 9.0 + T * .22), 2.2), x = s * mix (30, 122, f) + s * 70 * (1 - mn (1, q * 1.3)), y = (9 + 53 * f) * sz; ln (x, -y, x, y, q * (.3 + .7 * f), 1.6, j % 3 == 0); } for (int s = -1; s <= 1; s += 2) for (int i = -4; i <= 4; ++i) { const d o = s * 70 * (1 - mn (1, q * 1.3)); ln (s * 30 + o, i * 2.2, s * 122 + o, i * 15.2, q * .7, 1.2); } }
}
void bode (int k, d T)
{
    const d A = A1(), L = now.level, hit = now.count; const int n = 170; d L0 = .06, rot = 0; if (k == 2) { T += now.rush * 1.9; L0 *= 1 + 1.6 * A; } if (k == 3) for (d t : now.age) T += (t < 3 ? -1.2 * gau (t - .05, .05) : 0) + 0; if (k == 3) T += now.rush * 1.5; if (k == 7) L0 *= 1 + 7 * A1 (.01, .22);
    std::unique_ptr<Mv> mv; if (k == 15) { rot = 1.25 * Spr (.95, .40); mv = std::make_unique<Mv> (0, 0, rot, 1 + .55 * mn (1, abs (rot))); }
    if (k == 8) for (int q = 0; q < 4; ++q) { const d t = now.age[q]; if (t > 1.1) continue; for (int i = 0; i < 74; ++i) { const d th = TAU * hs (i * 3.1 + q * 0 + hit - q), v = 90 + 190 * hs (i * 7.7 + hit - q), r = v * (1 - exp (-t * 3.2)) / 1.6, r0 = v * (1 - exp (-mx (0, t - .05) * 3.2)) / 1.6, al = exp (-t * 3.0); ln (r0 * cos (th) * 1.3, r0 * sin (th), r * cos (th) * 1.3, r * sin (th), al, 1.0 + 1.3 * hs (i), i % 3 == 0); } }
    for (int i = 0; i < n; ++i)
    {
        const d l = hs (i * 1.7 + 3), u0 = fr (hs (i + 40) + T * .16 * (.75 + .5 * hs (i + 9))), h1 = hs (i * 5.3 + hit), h2 = hs (i * 9.1 + hit), size = .9 + 1.2 * hs (i + 5); const int white = i % 9 == 0;
        auto at = [&] (d u) -> P
        {
            const d x0 = -130 + 260 * u; d x = x0, y = (l - .5) * 122 - 12 * sm (u); const d r = hypot (x / 124, y / 85);
            switch (k)
            {
                case 1: { const d q = 38 * Ring (r, 1.8, .20, .9) / mx (.12, r); x += q * x / 124; y += q * y / 85; break; }
                case 4: y -= 58 * A1 (.02, .20) * (.55 + .45 * h1); break;
                case 5: y += sg (l - .5) * 40 * A1 (.02, .22) * exp (-abs (l - .5) * 2.2); break;
                case 6: { const d th = 2.6 * Spr (.95, .38) * gau (r, .75), c = cos (th), s = sin (th), y1 = y * 1.4; x = x0 * c - y1 * s; y = (x0 * s + y1 * c) / 1.4; break; }
                case 9: { d q = 0; for (d t : now.age) { const d s = t - .12 * h1; if (s > 0) q += exp (-s / .34) * abs (sin (PI * 1.9 * s)); } y += (62 - y) * mn (1, .9 * q) * (.3 + .7 * h2); break; }
                case 10: y = (l - .5) * 122 * (.06 + 1.05 * L); break;
                case 11: y *= 1 - .97 * A1 (.02, .20); break;
                case 12: y += 26 * A1 (.012, .24) * tw (x0 / 62 + l * .8); break;
                case 14: if (i & 1) y = mix (y, -y, sm (cl (1.15 * A1 (.05, .34)))); break;
                case 16: { const d st = 21.0, to = (floor (y / st) + .5) * st; y = mix (y, to, cl (1.3 * A1 (.012, .26))); break; }
                case 18: { const d q = 32 * Two (r, 1.8, .15, .9) / mx (.12, r); x += q * x / 124; y += q * y / 85; break; }
                case 19: { const d q = E (.01, .24); x += (h1 - .5) * 90 * q; y += (h2 - .5) * 76 * q; break; }
                case 20: y += 36 * A1 (.03, .30) * sin (TAU * (u * 1.5 - 1.3 * now.t)); break;
                default: break;
            }
            return pt (x, y);
        };
        const P head = at (u0); const d r = hypot (head.x / 124, head.y / 85); d more = 0; if (k == 1) more = Ring (r, 1.8, .20); if (k == 18) more = Two (r, 1.8, .15); if (k == 17) for (d t : now.age) more += 1.2 * gau (head.x / 248 + .5 - 1.6 * t + .1, .14); if (k == 2 || k == 3 || k == 4 || k == 7 || k == 12 || k == 16 || k == 11) more = .6 * A; if (k == 5) more = A * exp (-abs (l - .5) * 8);
        if (k == 8 || k == 17) more *= 1; const d dim = k == 17 ? .55 : k == 10 ? .35 + .8 * L : 1, al = dim * (.92 + more); const int wh = white || more > .75;
        P a1; const int q = 7; for (int j = 0; j <= q; ++j) { const d u = u0 - L0 * (1 - (d) j / q); const P z = at (cl (u, -.05, 1.05)); if (j && u > 0 && u < 1) ln (a1.x, a1.y, z.x, z.y, al * (.12 + .88 * j / q) * sin (PI * cl (u * 1.02)) * 1.25, size * (1 + .5 * more), wh); a1 = z; }
        d rad = size * .62; if (k == 13) rad += (2.2 + 7.5 * h1 * h1) * A1 (.02, .22); if (k == 19) rad += 1.2 * A; dt (a1.x, a1.y, rad * (1 + .5 * more), al * sin (PI * cl (u0)), k == 13 && h1 > .8 ? 1 : wh);
    }
}
void delay15 (int k, d)
{
    const d per = .2143, fb = .60, hit = now.count; const d inner[] { now.age[0], now.age[1], now.age[2] };
    // how bright a tile is: every hit, and its echoes
    auto lit = [&] (int i, int j, auto shape) { d v = 0; for (int h = 0; h < 3; ++h) { if (inner[h] > 1.6) break; for (int e = 0; e < 8; ++e) { const d am = pow (fb, e), on = inner[h] - e * per; if (on < 0 || am < .03) break; v = mx (v, am * shape (i - 12, j - 6, e, on, h)); } } return cl (v); };
    auto front = [] (d r, d on, d v = 46, d tail = 5.0) { const d q = on - r / v; return q < 0 ? 0.0 : exp (-tail * q); };
    for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j)
    {
        d x = (i - 12) * 10.0, y = (j - 6) * 10.6, v = 0, w = 8.4, h = 8.8; const d dx = i - 12, dy = (j - 6) * 1.06; int style = 0;
        switch (k)
        {
            case 1: v = lit (i, j, [&] (int a1, int b1, int, d on, int) { return front (mx (abs (a1), abs (b1) * 1.7), on); }); break;
            case 2: v = lit (i, j, [&] (int, int, int, d on, int) { return front (hypot (dx, dy), on, 40, 6); }); break;
            case 3: v = lit (i, j, [&] (int, int, int, d on, int) { return front (abs (dx) + abs (dy), on, 46, 6); }); break;
            case 4: v = lit (i, j, [&] (int a1, int, int e, d on, int) { const int c = 2 + 3 * e; const d tall = 12.5 * pow (fb, e * .7) * exp (-2.6 * on); return abs (a1 + 12 - c) <= 1 && 12 - j < tall ? pow (fb, -e * .75) : 0.0; }); break;
            case 5: v = lit (i, j, [&] (int, int, int e, d on, int) { const int a0 = 1 + 3 * e, b0 = 1 + (int) (1.45 * e); return i >= a0 && i < a0 + 4 && j >= b0 && j < b0 + 3 ? exp (-3.2 * on) * pow (fb, -e * .55) : 0.0; }); break;
            case 6: v = lit (i, j, [&] (int, int, int e, d on, int) { const d ox = e == 0 ? 0 : e % 2 ? -7.5 : 7.5; return front (mx (abs (dx - ox), abs (dy) * 1.6), on, 40, 6) * (abs (dx - ox) < 6.5 || e == 0 ? 1 : 0); }); break;
            case 7: v = lit (i, j, [&] (int a1, int b1, int e, d on, int) { return a1 == 0 || b1 == 0 || (e > 0 && abs (a1) == abs (b1)) ? front (mx (abs (a1), abs (b1)), on, 44, 5) : 0.0; }); break;
            case 8: { const d r = mx (abs (dx), abs (j - 6) * 1.9), th = fr (atan2 (dy, dx) / TAU + 1); v = lit (i, j, [&] (int, int, int, d on, int) { return front (r + 3.2 * th, on, 34, 6); }); break; }
            case 9: v = lit (i, j, [&] (int, int, int e, d on, int h) { const d h1 = hs (i * 3.7 + e * 11 + (hit - h) * 5), q = on - .16 * h1 - j / 44.0; return h1 < .60 && q > 0 ? exp (-9 * q) : 0.0; }); break;
            case 10: v = lit (i, j, [&] (int, int, int, d on, int) { return front (hypot (dx, dy), on, 40, 5); }); style = 1; break;
            case 11: v = lit (i, j, [&] (int, int, int, d on, int) { return front (hypot (dx, dy), on, 34, 5); }); w *= abs (cos (PI * mn (1, v * 1.02))); w = mx (w, .8); break;
            case 12: v = lit (i, j, [&] (int, int, int, d on, int) { return front (hypot (dx, dy), on, 32, 6); }); style = 2; break;
            case 13: v = lit (i, j, [&] (int, int, int e, d on, int) { return ((i + j + e) & 1) == 0 ? front (mx (abs (dx), abs (dy)), on, 90, 5) : 0.0; }); break;
            case 14: v = lit (i, j, [&] (int, int, int e, d on, int h) { return hs (i * 5.3 + j * 17.1 + e * 7.7 + (hit - h) * 3) < .85 * pow (fb, e * .8) ? front (0, on, 1, 5.5) * pow (fb, -e * .55) : 0.0; }); break;
            case 15: v = lit (i, j, [&] (int, int, int, d on, int) { return front (12.5 - mx (abs (dx), abs (dy) * 1.8), on, 50, 6); }); break;
            case 16: v = lit (i, j, [&] (int, int, int e, d on, int) { const d tall = 7 * pow (fb, e * .7); return abs (j - 6) < tall ? front (i, on, 62, 8) * pow (fb, -e * .3) : 0.0; }); break;
            case 17: v = lit (i, j, [&] (int, int, int e, d on, int h) { const int b0 = juce::jmax (1, 6 - e); return hs (floor (i / (d) b0) * 3.3 + floor (j / (d) b0) * 7.9 + e * 5 + (hit - h)) > .42 ? exp (-5 * on) * pow (fb, -e * .45) : 0.0; }); break;
            case 18: { v = lit (i, j, [&] (int, int, int, d on, int) { return front (hypot (dx, dy), on, 40, 5); }); const d r = mx (.5, hypot (x, y)); x += 15 * v * x / r; y += 15 * v * y / r; w *= 1 - .25 * v; h *= 1 - .25 * v; break; }
            case 19: v = lit (i, j, [&] (int, int, int e, d on, int) { const d len = 12.6 * pow (fb, e * .75) * mn (1, on / .05); const int row = e == 0 ? 6 : 6 + (e % 2 ? 1 : -1) * ((e + 1) / 2 * 2); return j == row && abs (dx) < len ? exp (-2.4 * on) * pow (fb, -e * .6) : 0.0; }); break;
            case 20: v = lit (i, j, [&] (int, int, int, d on, int) { const d r = hypot (12 - abs (dx), 6.4 - abs (dy)); return front (r, on, 38, 6); }); break;
            default: break;
        }
        if (style == 1) { rc (x, y, 1.6 + 7.6 * v, 1.6 + 7.6 * v, .16 + .84 * v, v > .72, true, 4.6); continue; }
        if (style == 2) { const d up = 15 * v; rc (x, y, 8.4, 8.8, .05, 0, true, 1.5); if (v > .04) { juce::Path q; q.addQuadrilateral ((float) (x - 4.2), (float) (y + 4.4), (float) (x + 4.2), (float) (y + 4.4), (float) (x + 4.2), (float) (y + 4.4 - up), (float) (x - 4.2), (float) (y + 4.4 - up)); G->setColour (C (.40 * mn (1, v * 2), 0)); G->fillPath (q); G->setColour (juce::Colour (0xff08080a)); G->fillRect (R ((float) (x - 4.2), (float) (y - 4.4 - up), 8.4f, 8.8f)); } rc (x, y - up, 8.4, 8.8, .06 + .94 * v, v > .8, true, 1.5); continue; }
        rc (x, y, w, h, .05 + .95 * v, v > .78, true, 1.5);
    }
}
}
Look hyperLook() { return { "Hyper / Dimension", 481, { "A ring through floor and ceiling", "Rushes towards you", "The room opens", "Floor and ceiling clap", "Floor and ceiling twist", "Fans out", "Pillars shoot up", "Spikes from floor and ceiling", "Light comes towards you", "Follows the loudness", "Mountains on the horizon", "Bends into a tunnel", "Every line splits into three", "Punches in", "Squares light up", "Two rings", "Waves like water", "Tiles lift off", "Walls slide in", "The floor turns into stairs" }, hyper, 1.0, 246.0 / 138 }; }
Look bodeLook() { return { "Bode", 501, { "A ring pushes them away", "Rushes on", "Pulled back, shoots on", "Everything jumps up", "Splits in the middle", "Whirled round", "Long streaks", "A burst from the middle", "Falls and bounces", "Follows the loudness", "Pressed into one line", "Zigzag", "Swells into drops", "Every other one crosses over", "The whole stream swings", "Falls into lanes", "Light from left to right", "Two rings", "Blown apart, comes back", "A big wave" }, bode, 1.0, 246.0 / 138 }; }
Look delayLook15() { return { "Delay", 521, { "Squares, as it is now", "Circles", "Diamonds", "Every echo a lower tower", "Every echo a step down the stairs", "Left, right, left", "A star", "A spiral", "Rain", "Dots swell", "Tiles turn over", "Tiles rise up", "Chessboard", "Scattered, fewer every time", "Closes in from outside", "Runs from left to right", "Big blocks, then smaller", "Pushed apart", "Every echo a shorter line", "From the four corners" }, delay15, 1, 246.0 / 138 }; }
}
