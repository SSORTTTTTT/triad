// Saturation, Clipper, and the light under the Filter's line
#include "v15.h"
namespace v15
{
d lev (d ago, d decay); int satField = 0;
namespace
{
// ---- Saturation: the long tape folded to and fro (the plugin's own picture of its first type), drive 0.4, warmth 0.55 ----
d wob (d drive, d T, d x, d y, d ph = 0) { return drive * (.55 * sin (x * .055 + y * .031 + T * .9 + ph) + .45 * sin (y * .083 - x * .024 - T * .7 + ph * 1.7)); }
d edge (d e, d s = 2.2) { return sm ((e + s * .5) / s); }
d tape (d drive, d warm, d T, d x, d y)
{
    const d swing = sin (TAU * T * .2) + .25 * sin (TAU * T * .46 + 1), u0 = T * .16 + .10 * swing, s = mix (.82, 1.14, warm), Y = y + 12 * wob (drive, T, x, y), row = (Y + 62) / 15.5, k = floor (row), f = (row - k) - .5, dir = (int) (k + 40) % 2 ? 1 : -1, X = x + 5 * wob (drive, T, y, x, 1); d h = 0;
    if (k >= 0 && k < 8) h = gau (f, .30 * s) * edge (92 + 5 * sin (T + k) - abs (X), 5) * (.38 + .62 * pow (.5 + .5 * sin (dir * X * .042 + k * 2.6 - u0 * 12), 2));
    for (int e = 0; e < 7; ++e) { const d yc = -62 + 15.5 * (e + 1); if (abs (Y - yc) > 18) continue; const int sd = e % 2 ? -1 : 1; const d xs = sd * (92 + 5 * sin (T + k)); if ((X - xs) * sd > 0) h = mx (h, .75 * gau (hypot (X - xs, Y - yc) - 7.7, 3.4 * s)); }
    return h;
}
// Tube: five warm spots. Transformer: the field between two coils. The plugin's own pictures, with what a hit can do to them
struct Hit { d one = 0, big = 0, burst = 0, after = 0, gap = 0, reach = 0, thick = 0; };
d tubeField (d drive, d warm, d T, d x, d y, const Hit& q)
{
    static const d X0[] { -68, 6, 64, -22, 86 }, Y0[] { -16, 24, -24, -34, 30 }; d h = 0;
    for (int k = 0; k < 5; ++k)
    {
        const d px = (X0[k] + 8 * sin (TAU * (T * .14 + hs (k)))) * (1 - .86 * q.one), py = (Y0[k] + 7 * sin (TAU * (T * .14 + hs (k + 7)))) * (1 - .86 * q.one), dx = x - px, dy = y - py, r0 = (13 + 17 * warm) * (1 + 1.0 * q.big), th = atan2 (dy, dx), c = k * 2.1, rr = hypot (dx, dy);
        const d shape = 1 + drive * (.42 * sin (2 * th + c + TAU * T * .10) + .30 * sin (3 * th - c * 1.7 - TAU * T * .15) + .20 * sin (5 * th + c * .6 + TAU * T * .21)), r = r0 * mx (.22, shape); d on = 1; if (q.after > 0) { on = .55; for (d t : now.age) { const d s = t - .075 * k; if (s > 0) on += 1.5 * (1 - exp (-s / .012)) * exp (-s / .22); } }
        h += on * exp (-rr * rr / (r * r)); if (q.burst > 0) for (d t : now.age) h += 1.1 * gau (rr - r0 * .5 - 105 * t, 7) * exp (-t * 3.4) * sm (cl (t / .03));
    }
    return h * mix (.50, 1.30, warm);
}
d coilsField (d drive, d warm, d T, d x, d y, const Hit& q)
{
    const d half = 24 + 30 * q.gap, away = mn (1, hypot (x, y) / 40), s = mix (.82, 1.14, warm), X = x + 17 * away * wob (drive, T, x, y), Y = y + 17 * away * wob (drive, T, y, x, 1); d h = 0; for (int k = -1; k <= 1; k += 2) h = mx (h, .95 * edge (9 * s * (1 + .5 * q.big) - hypot (X - k * half, Y * .55)));
    const d r1 = hypot (X - half, Y), r2 = hypot (X + half, Y), u = (atan2 (Y, X - half) - atan2 (Y, X + half)) / TAU * 14 - T * .5; h = mx (h, mix (.70, 1.05, drive) * (1 + .5 * q.reach) * pow (.5 + .5 * cos (TAU * u), mix (mix (3.6, 2.2, drive), .22, cl (1.3 * q.thick))) * exp (-mn (r1, r2) / (mix (55, 100, warm) * (1 + 2.2 * q.reach))));
    if (q.burst > 0) for (d t : now.age) h += 1.0 * gau (mn (r1, r2) - 8 - 120 * t, 7) * exp (-t * 3.0) * sm (cl (t / .03)); return h;
}
void saturation (int k, d T)
{
    Hit q; if (satField == 1) { if (k == 12) q.one = A1 (.03, .26); if (k == 13) q.burst = 1; if (k == 16) q.after = 1; if (k == 20) q.big = A1 (.012, .22); } if (satField == 2) { if (k == 12) q.gap = 1.1 * A1 (.02, .24); if (k == 13) q.burst = 1; if (k == 16) q.reach = A1 (.012, .28); if (k == 20) { q.thick = A1 (.012, .24); q.big = .5 * q.thick; } } const int way = k; if (satField > 0 && (k == 12 || k == 13 || k == 16 || k == 20)) k = 0; juce::ignoreUnused (way);
    const d A = A1(), L = now.level, hit = now.count, warm = .55; d drive = .40; if (k == 4) T += now.rush * 1.5; if (k == 5) drive += 1.7 * A1 (.02, .26); const d step = k == 16 ? 4.1 : 4.1;
    std::unique_ptr<Mv> mv; if (k == 18) mv = std::make_unique<Mv> (0, 0, .07 * Spr (1.6, .3), 1 + .62 * A1 (.02, .20));
    for (int i = -30; i <= 30; ++i) for (int j = -17; j <= 17; ++j)
    {
        d x = i * step, y = j * step; const d r = hypot (x / 124, y / 80); d sx = x, sy = y; if (k == 19) { const d th = 2.4 * Spr (.95, .36) * gau (r, .70), c = cos (th), s = sin (th); sx = x * c - y * s; sy = x * s + y * c; }
        if (k == 15) { sx = x + 17 * Spr (2.1, .30) * sin (y / 13); sy = y + 7 * Spr (2.1, .30) * sin (x / 21); }
        d h = (satField == 1 ? tubeField (drive, warm, T, sx, sy, q) : satField == 2 ? coilsField (drive, warm, T, sx, sy, q) : tape (drive, warm, T, sx, sy)) * 1.02, R0 = 1.5, white = 0; const d h1 = hs (i * 3.7 + j * 11.3 + hit), h2 = hs (i * 7.1 + j * 5.9 + hit * 3);
        switch (k)
        {
            case 1: { const d q = Ring (r, 1.7, .15, .8); h = h * (1 + 1.3 * q) + .34 * q; white = q * h; break; }
            case 2: h *= .18 + 1.25 * L; R0 *= .7 + .95 * L; break;
            case 3: { const d q = 17 * Ring (r, 1.7, .20, .8) / mx (.15, r); x += q * x / 124; y += q * y / 80; h += .30 * Ring (r, 1.7, .16, .8); break; }
            case 4: h = cl (h * (1 + .5 * A)); break; case 5: h *= 1 + .4 * A; break;
            case 8: { const d q = A1 (.012, .20); h = h * (1 + .9 * q); white = 1.3 * q * h; R0 *= 1 + .6 * q; break; }
            case 9: { d q = 0; for (d t : now.age) { const d s = t - .05 * h2; if (s > 0) q += exp (-s / .30) * abs (sin (PI * 2.0 * s)); } y += (66 - y) * mn (1, .95 * q) * h1 * (h > .25 ? 1 : 0); break; }
            case 10: { const d q = Two (r, 1.7, .12, .8); h = h * (1 + 1.3 * q) + .34 * q; white = q * h; break; }
            case 11: { d q = 0; for (d t : now.age) q += gau (x / 248 + .5 - 1.7 * t + .10, .11); h = h * (1 + 1.5 * q) + .34 * q; white = q * h; break; }
            case 12: { const d q = E (.004, .17), n1 = hs (i * 3.3 + j * 37.1 + floor (now.t * 22) * 7.7); h = h * (1 + 1.6 * q * (n1 - .45)) + q * .95 * pow (hs (i * 9.1 + j * 13.7 + floor (now.t * 22) * 3.1), 7); white = q * pow (n1, 5); break; }
            case 13: { const d v = (j + 17) / 34.0, z = .42 + .75 * v; const d up = 34 * Ring (hypot (x / 124, (v - .5) * 1.5), 1.6, .20, .8) + 9 * h * z; y = -44 + 112 * pow (v, 1.3) - up * z; x *= z * 1.05; R0 *= .62 + .75 * v; h = cl (h * 1.1 + .12 + .012 * up); break; }
            case 14: { d q = 0; for (d t : now.age) q += gau ((69 - y) / 138 - 1.5 * t + .10, .20) * exp (-t * 1.1); h = h * (1 + 1.7 * q) + .26 * q; white = q * h; break; }
            case 17: { d q = 1; const d t = now.age[0]; if (t < .7) q = sm (cl ((t * 2.7 - r) / .30)); h *= q; if (t < .7) { const d e = gau (t * 2.7 - r - .1, .12); h += .4 * e; white = e; } break; }
            case 18: h *= 1 + .5 * A; break; case 20: break; default: break;
        }
        h = cl (h); if (std::abs (y) > 72) continue;
        if (k == 6) { const d q = A1 (.012, .24), len = 1.5 * (.5 + .65 * h) + 26 * q * h * (.4 + .6 * h1); rc (x - len * .5, y, 2 * 1.5 * (.5 + .65 * h) + len, 2.0 * (.5 + .65 * h), .13 + .87 * h, h > .74, true, 1); continue; }
        if (k == 7) { const d q = A1 (.012, .22), len = 2.2 + 30 * q * h; ln (x, y + 1, x, y + 1 - len, .13 + .87 * h, 1.8 * (.6 + .6 * h)); if (h > .3) dt (x, y + 1 - len, 1.5 * (.5 + .65 * h), h, 1); else dt (x, y, 1.0, .13 + .5 * h); continue; }
        if (k == 16) { const d q = A1 (.02, .24); if (h > .10) { hal (x, y, 5 + 7 * q, .5 * q * h); } const d R1 = R0 * (.5 + .65 * h) * (1 + 2.6 * q * h); dt (x, y, R1, .13 + .87 * h); if (h * (1 + .4 * q) > .78) dt (x, y, R1 * .75, .9, 1); continue; }
        if (k == 20) { const d q = A1 (.008, .22); if (h > .42 && h1 > .45 && q > .05) { const d s = 2 + 11 * q * h * h2; ln (x - s, y, x + s, y, .3 + .7 * q, .9, 1); ln (x, y - s, x, y + s, .3 + .7 * q, .9, 1); } }
        if (h > .5 && k != 13) hal (x, y, 5, .40 * (h - .35)); const d R1 = R0 * (.5 + .65 * h); dt (x, y, R1, .13 + .87 * h); if (h > .74 || white > .25) dt (x, y, R1, mx ((h - .74) / .26, cl (white)), 1);
    }
}
// ---- Clipper: the sound itself, on its way through. The kick's tone falls, then the 808 rings ----
d tone (d ago) { for (d a0 : now.age) if (a0 >= ago) { const d q = a0 - ago; return (1 - exp (-q / .002)) * 1.35 * exp (-q / .42) * sin (TAU * (7.5 * q + 1.25 * (1 - exp (-q / .055)))); } return 0; }
void clipper (int k, d)
{
    const d A = A1(), L = now.level, hit = now.count, secs = 1.7, S0 = 50; d Ce = .64; auto soft = [&] (d v, d c) { const d a0 = abs (v), kn = .80 * c; return sg (v) * (a0 < kn ? a0 : c - (c - kn) * exp (-(a0 - kn) / (c - kn))); }; auto then = [&] (d u) { return secs * (1 - u); }; auto X = [] (d u) { return -124 + 248 * u; };
    if (k == 15) Ce = mix (1.36, .52, cl (1.1 * A1 (.02, .28)));
    auto wave = [&] (auto f, d al, d w, int wh, int n = 420) { plt (-124, 124, f, al, w, wh, n, false); };
    auto body = [&] (auto f, d al) { juce::Path q; q.startNewSubPath (pt (-124, 0)); for (int i = 0; i <= 420; ++i) q.lineTo (pt (X (i / 420.0), f (i / 420.0))); q.lineTo (pt (124, 0)); q.closeSubPath(); G->setColour (C (al, 0)); G->fillPath (q); };
    auto flat = [&] (auto raw, d w = 2.3) { for (int i = 0; i < 420; ++i) { const d u = i / 420.0, v = raw (u); if (abs (v) > Ce) { const d y = -S0 * soft (v, Ce); ln (X (u), y, X (u + 1.6 / 420), y, 1, w, 1); } } };
    auto raw = [&] (d u) { return tone (then (u)); }; auto ceil_ = [&] (d al, d w) { for (int s = -1; s <= 1; s += 2) ln (-124, s * S0 * Ce, 124, s * S0 * Ce, al, w, 1); };
    switch (k)
    {
        case 1: body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .20); wave ([&] (d u) { return -S0 * raw (u); }, .22, .9, 1); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.7, 0); flat (raw); ceil_ (.55, 1); break;
        case 2: for (int i = 0; i <= 104; ++i) { const d u = i / 104.0, e = 1.25 * lev (then (u), .36), o = mn (e, Ce), x = X (u); ln (x, -S0 * o, x, S0 * o, e > Ce ? 1 : .6, 1.7, e > Ce); } ceil_ (.95, 1.5); break;
        case 3: { auto r2 = [&] (d u) { return tone (.95 * abs (2 * u - 1)) ; }; body ([&] (d u) { return -S0 * soft (r2 (u), Ce); }, .20); wave ([&] (d u) { return -S0 * r2 (u); }, .22, .9, 1); wave ([&] (d u) { return -S0 * soft (r2 (u), Ce); }, 1, 1.7, 0); flat (r2); ceil_ (.55, 1); break; }
        case 4: body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .26); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.7, 0); flat (raw); ceil_ (.55, 1); for (int i = 0; i < 210; ++i) { const d u = i / 210.0, v = raw (u), g = then (u); if (abs (v) <= Ce || g > .75) continue; const int id = (int) floor ((now.t - g) * 60 + 500); const d h1 = hs (id * 3.1), h2 = hs (id * 7.7), go = (26 + 95 * h1) * g; ln (X (u) + 30 * (h2 - .5) * g, -sg (v) * (S0 * Ce + go), X (u) + 30 * (h2 - .5) * g, -sg (v) * (S0 * Ce + go + 9 * (abs (v) - Ce) * 4), exp (-g * 3.6), 1.7, h1 > .4); } break;
        case 5: body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .20); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.7, 0); ceil_ (.30, 1); for (int i = 0; i < 124; ++i) { const d u = i / 124.0; d q = 0, w = 0; for (int z = -8; z <= 8; ++z) { const d v = raw (cl (u + z * .008)); const d g = gau (z, 4); w += g; q += g * mx (0, abs (v) - Ce); } q = cl (q / w * 7); if (q < .03) continue; for (int s = -1; s <= 1; s += 2) { ln (X (u), s * S0 * Ce, X (u + 1.1 / 124), s * S0 * Ce, .25 * q, 9 * q + 2, 0); ln (X (u), s * S0 * Ce, X (u + 1.1 / 124), s * S0 * Ce, q, 1.2 + 2.2 * q, 1); } } break;
        case 6: { auto give = [&] (d u) { d q = 0, w = 0; for (int z = -12; z <= 12; ++z) { const d g = gau (z, 6); w += g; q += g * mx (0, abs (raw (cl (u + z * .007))) - Ce); } return Ce + 1.25 * q / w; }; body ([&] (d u) { return -S0 * soft (raw (u), give (u)); }, .24); wave ([&] (d u) { return -S0 * soft (raw (u), give (u)); }, 1, 1.7, 0); for (int s = -1; s <= 1; s += 2) wave ([&] (d u) { return s * S0 * (give (u) + .03); }, 1, 1.9, 1, 160); break; }
        case 7: { auto c = [&] (d u) { return u < .46 ? 9.0 : Ce; }; auto f = [&] (d u) { return -S0 * (u < .46 ? tone (secs * u) : soft (tone (secs * u), Ce)); }; juce::ignoreUnused (c); wave ([&] (d u) { return u < .49 ? f (u) : f (.49); }, 0, 1, 0); juce::Path a1, b1; for (int i = 0; i <= 230; ++i) { const d u = .48 * i / 230; i ? a1.lineTo (pt (X (u), -S0 * raw (1 - u))) : a1.startNewSubPath (pt (X (u), -S0 * raw (1 - u))); } G->setColour (C (.45, 1)); G->strokePath (a1, juce::PathStrokeType (1.2f)); for (int i = 0; i <= 250; ++i) { const d u = .48 + .52 * i / 250; const d y = -S0 * soft (raw (1 - u), Ce); i ? b1.lineTo (pt (X (u), y)) : b1.startNewSubPath (pt (X (u), y)); } juce::Path fill (b1); fill.lineTo (pt (124, 0)); fill.lineTo (pt (X (.48), 0)); fill.closeSubPath(); G->setColour (C (.26, 0)); G->fillPath (fill); stk (b1, 1, 1.9, 0, false); for (int i = 0; i < 250; ++i) { const d u = .48 + .52 * i / 250, v = raw (1 - u); if (abs (v) > Ce) ln (X (u), -S0 * soft (v, Ce), X (u + .0036), -S0 * soft (v, Ce), 1, 2.4, 1); }
                  for (int s = -1; s <= 1; s += 2) { ln (X (.48), s * 70, X (.48), s * S0 * Ce, 1, 2.2 + 1.5 * A, 1); ln (X (.48), s * S0 * Ce, 124, s * S0 * Ce, .55, 1, 1); } break; }
        case 8: for (int z = 6; z >= 0; --z) { auto f = [&, z] (d u) { return -S0 * (1 - .06 * z) * soft (tone (then (u) + z * .030), Ce) - 0 * z; }; if (z == 0) body (f, .30); wave (f, z ? .55 * pow (.74, z) : 1, z ? 1.0 : 1.9, 0); } flat (raw); ceil_ (.55, 1); break;
        case 9: { const d amp = .10 + 1.55 * L; auto f = [&] (d u) { return amp * sin (TAU * (2.5 * u - .35 * now.t)); }; body ([&] (d u) { return -S0 * soft (f (u), Ce); }, .24); wave ([&] (d u) { return -S0 * mx (-1.38, mn (1.38, f (u))); }, .24, .9, 1); wave ([&] (d u) { return -S0 * soft (f (u), Ce); }, 1, 2.0, 0); flat (f, 2.8); ceil_ (.55, 1); break; }
        case 10: { const int rows = 11; const d q0 = now.t * 2.2; for (int j = 0; j <= rows; ++j) { const d v = (j + fr (q0)) / rows, id = j - floor (q0), y0 = -30 + 100 * pow (v, 1.5), W = 80 + 48 * v, H = 10 + 34 * v, e = .25 + 1.25 * lev ((1 - v) * 1.3, .36); auto f = [&] (d u) { const d w = e * pow (sin (PI * u), .9) * (.5 + .5 * sin (TAU * (3.4 * u + id * .37) + sin (u * 9 + id))) * (.75 + .5 * vn (u * 7, id)); return y0 - H * mn (w * 1.5, .80 + .02 * w); }; juce::Path q; q.startNewSubPath (pt (-W, y0 + 13)); for (int i = 0; i <= 190; ++i) q.lineTo (pt (-W + 2 * W * i / 190, f (i / 190.0))); q.lineTo (pt (W, y0 + 13)); q.closeSubPath(); G->setColour (juce::Colour (0xff08080a)); G->fillPath (q); G->setColour (C (.08 + .20 * v, 0)); G->fillPath (q); plt (-W, W, f, cl (v * 5) * (.25 + .75 * v), .8 + 1.2 * v, (int) abs (id) % 4 == 1, 190, false); } break; }
        case 11: for (int i = 0; i <= 62; ++i) for (int j = -13; j <= 13; ++j) { const d u = i / 62.0, y = j * 4.6, v = raw (u) * S0, o = S0 * soft (raw (u), Ce); const bool in = (v >= 0 ? (-y >= -1 && -y <= o + 1.5) : (-y <= 1 && -y >= o - 1.5)), cut = ! in && (v >= 0 ? -y > 0 && -y <= v : -y < 0 && -y >= v), top = in && abs (raw (u)) > Ce && abs (abs (y) - S0 * Ce) < 4.2; dt (X (u), y, in ? 1.7 : cut ? 1.1 : .75, in ? .95 : cut ? .40 : .10, top || cut); } break;
        case 12: for (int i = 0; i < 48; ++i) { const d u = (i + .5) / 48, e = S0 * 1.25 * lev (then (u), .36); for (d y = 3; y < 66; y += 6.0) for (int s = -1; s <= 1; s += 2) { const bool on = y < e, cut = y > S0 * Ce; rc (X (u), s * y, 4.2, 4.8, on ? (cut ? .30 : .85) : .045, cut || y > S0 * Ce - 6, true, .8); } } ceil_ (.95, 1.4); break;
        case 13: { body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .20); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.7, 0); flat (raw); ceil_ (.55, 1); for (int b = 0; b < 60; ++b) { const int id = (int) floor (now.t * 60) - b; const d g = now.t - id / 60.0, v = tone (g); if (abs (v) < Ce + .05 || g > .9) continue; for (int e = 0; e < 5; ++e) { const d h1 = hs (id * 3.1 + e * 7.7), h2 = hs (id * 5.3 + e * 11.9), x = 124 - 248 * g / secs * .2 - (40 + 150 * h1) * g * 1.1, y = -sg (v) * (S0 * Ce - (50 * h2 - 8) * g * 1.6 - 90 * g * g); const d al = exp (-g * 4.0); ln (x, y, x + 5 * h1 + 2, y - sg (v) * (3 - 10 * g), al, 1.1, h2 > .35); } } hal (124, -S0 * Ce, 34 * A, A, 1); hal (124, S0 * Ce, 34 * A, .8 * A, 1); break; }
        case 14: { const int m = 420; const d r0 = 34, amp = 26; juce::Path q, g; for (int i = 0; i <= m; ++i) { const d u = i / (d) m, th = -PI / 2 + TAU * u, v = tone (.62 * abs (2 * u - 1)); const P z = pol (r0 + amp * soft (v, Ce), th), y = pol (r0 + amp * v, th); i ? q.lineTo (z) : q.startNewSubPath (z); i ? g.lineTo (y) : g.startNewSubPath (y); } q.closeSubPath(); g.closeSubPath(); G->setColour (C (.22, 1)); G->strokePath (g, juce::PathStrokeType (.9f)); G->setColour (C (.24, 0)); G->fillPath (q); stk (q, 1, 1.9, 0, false); ov (0, 0, r0 + amp * Ce, r0 + amp * Ce, .9, 1.2 + 1.4 * A, 1); ov (0, 0, r0 - amp * Ce, r0 - amp * Ce, .45, 1, 1); break; }
        case 15: { body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .26); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.8, 0); flat (raw, 2.6); for (int s = -1; s <= 1; s += 2) { const d y = mn (69, S0 * Ce + 1); G->setGradientFill (juce::ColourGradient (C (.55, 0), pt (0, s * y), C (.10, 0), pt (0, s * 74), false)); G->fillRect (R (-124, (float) (s > 0 ? y : -74), 248, (float) (74 - y))); ln (-124, s * y, 124, s * y, 1, 2, 1); } break; }
        case 16: { body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .26); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.7, 0); flat (raw); ceil_ (.55, 1); for (int i = 0; i < 66; ++i) { const d u = i / 66.0, v = raw (u), g = then (u); if (abs (v) <= Ce + .04 || g > 1.0) continue; const int id = (int) floor ((now.t - g) * 39 + 500); const d h1 = hs (id * 3.1), h2 = hs (id * 7.7), s = 3 + 9 * h1, th = TAU * h2 + 5 * g * (h1 - .5), y = -sg (v) * (S0 * Ce + 4 + 80 * g * (.4 + h2) - 0) , x = X (u) + 60 * (h2 - .5) * g; juce::Path q; q.addTriangle (pt (x + s * cos (th), y + s * sin (th)), pt (x + s * .8 * cos (th + 2.3), y + s * .8 * sin (th + 2.3)), pt (x + s * .5 * cos (th + 4), y + s * .5 * sin (th + 4))); const d al = exp (-g * 3.0); G->setColour (C (al * (.35 + .6 * h1), h1 > .6)); G->fillPath (q); G->setColour (C (al, 1)); G->strokePath (q, juce::PathStrokeType (.7f)); } break; }
        case 17: { body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .26); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.7, 0); flat (raw); ceil_ (.95, 1.4); for (int q = 0; q < 3; ++q) { const d t = now.age[q]; if (t > secs) continue; const d x0 = 124 - 248 * t / secs, gr = cl (t / .10), al = exp (-t * 1.5); for (int s = -1; s <= 1; s += 2) for (int b = 0; b < 6; ++b) { const d id = (hit - q) * 7 + b * 3.3 + s; d x = x0, y = s * S0 * Ce, th = s * PI / 2 + (b - 2.5) * .42; juce::Path c; c.startNewSubPath (pt (x, y)); for (int e = 0; e < 6; ++e) { const d le = (6 + 9 * hs (id + e * 5.1)) * gr; th += (hs (id * 1.7 + e * 2.9) - .5) * 1.1; x += le * cos (th); y += le * sin (th); c.lineTo (pt (x, y)); } G->setColour (C (al * .95, b % 2 == 0)); G->strokePath (c, juce::PathStrokeType (1.0f)); } } break; }
        case 18: for (int i = 0; i <= 72; ++i) { const d u = i / 72.0, w = pow (sin (PI * u), .8) * (.30 + .85 * vn (i * .55, floor (now.t * 10))), e = 1.75 * L * w, o = mn (e, Ce), x = X (u); ln (x, -S0 * o, x, S0 * o, e > Ce ? 1 : .6, 2.4, e > Ce); if (e > Ce) for (int s = -1; s <= 1; s += 2) ln (x, s * S0 * Ce, x, s * S0 * mn (1.35, e), .18, 1.4, 1); } ceil_ (.95, 1.5); break;
        case 19: { juce::Path q; for (int s = -1; s <= 1; s += 2) { q.clear(); q.startNewSubPath (pt (-124, 0)); for (int i = 0; i <= 124; ++i) { const d u = i / 124.0, e = 1.35 * lev (then (u), .36); const int id = (int) floor ((now.t - then (u)) * 72 + 500); d v = i % 2 ? e * (.55 + .75 * hs (id * 3.1 + s)) : e * .16; const d v2 = mn (v, Ce); if (i % 2 && v > Ce) { const d half = .5 * (1 - Ce / v); q.lineTo (pt (X (u - half / 124), s * S0 * v2)); q.lineTo (pt (X (u + half / 124), s * S0 * v2)); } else q.lineTo (pt (X (u), s * S0 * v2)); } q.lineTo (pt (124, 0)); q.closeSubPath(); G->setColour (C (.34, 0)); G->fillPath (q); stk (q, 1, 1.0, 0, false); } ceil_ (.95, 1.5); break; }
        case 20: body ([&] (d u) { return -S0 * raw (u); }, 0); { juce::Path q; q.startNewSubPath (pt (-124, 0)); for (int i = 0; i <= 420; ++i) q.lineTo (pt (X (i / 420.0), -S0 * raw (i / 420.0))); q.lineTo (pt (124, 0)); q.closeSubPath(); G->setColour (C (.16, 1)); G->fillPath (q); G->setColour (C (.60, 1)); G->strokePath (q, juce::PathStrokeType (.8f)); } body ([&] (d u) { return -S0 * soft (raw (u), Ce); }, .80); wave ([&] (d u) { return -S0 * soft (raw (u), Ce); }, 1, 1.4, 0); ceil_ (.55, 1); break;
        default: break;
    }
}
// ---- the light under the Filter's line: always moving, never with the beat. It comes round again after six seconds ----
void filterLight (int k, d)
{
    const d t0 = now.t, W = 6; auto cloud = [] (d x, d y) { return .50 * vn (x, y) + .28 * vn (x * 2.03 + 7, y * 2.03 + 3) + .14 * vn (x * 4.1 + 1, y * 4.1 + 9) + .08 * vn (x * 8.2 + 4, y * 8.2 + 2); };
    auto top = [] (d u) { const d c = .70, x = (u - c) / .055; const d db = -10 * std::log10 (1 + exp (x * 2.6)) * 1.7 + 3.4 * gau (u - c + .01, .035); const d y = -14 - db * 2.1; return mn (80, y); };
    const int n = 300; juce::Path line, area; area.startNewSubPath (pt (-125, 80)); for (int i = 0; i <= n; ++i) { const d u = i / (d) n; const P z = pt (-124 + 248 * u, top (u)); i ? line.lineTo (z) : line.startNewSubPath (z); area.lineTo (z); } area.lineTo (pt (125, 80)); area.closeSubPath();
    auto light = [&] (d x, d y, d t) -> d   // 0..1; x -1..1, y 0 at the bottom .. 1 at the line
    {
        switch (k)
        {
            case 1: return .30 + .34 * cloud (x * 2 + t * .05 + 9, y * 1.1 + t * .03);
            case 2: { const d c = cloud (x * 1.7 + t * .10 + 9, y * 1.0 - t * .06 + cloud (x * 1.3 - t * .05, y * 1.4) * 1.3); return .10 + 1.05 * pow (cl (c * 1.5 - .28), 1.5); }
            case 3: return .10 + .85 * pow (1 - y, 1.5) * (.62 + .38 * sin (TAU * t / W + x * 1.6)) + .10 * cloud (x * 2 + t * .06, y);
            case 4: { d s = 0; for (int b = 0; b < 5; ++b) { const d px = -.85 + .42 * b + .16 * sin (TAU * (t / W + hs (b * 3))), py = .42 + .30 * sin (TAU * (t / W + hs (b * 5 + 1))), rr = .30 + .10 * hs (b * 7); s += (.55 + .45 * sin (TAU * (t / W + hs (b * 11)))) * exp (-(pow (x - px, 2) + pow ((y - py) * .62, 2)) / (rr * rr)); } return .12 + .72 * s; }
            case 5: { const d r = hypot (x - .34, (y - .92) * .55), b = .82 + .18 * sin (TAU * t / W); return .12 + .95 * b * exp (-r * 2.3) + .10 * cloud (x * 2 + t * .05, y); }
            case 6: { const d q = fr ((x + 1) * .5 * .75 - t / W + 4); return .13 + .62 * pow (.5 + .5 * cos (TAU * q), 2.2) * (.75 + .25 * y); }
            case 7: { const d px = (x * 1.35 + 3) * PI, py = (y * .95 + 1) * PI; d i = px, j = py, c = 1; const d ph = TAU * t / W; for (int q = 0; q < 4; ++q) { const d w = ph * (q % 2 ? 1 : -1) + q * 1.9; const d ni = px + cos (w - i) + sin (w + j), nj = py + sin (w - j) + cos (w + i); i = ni; j = nj; c += 200 * abs (sin (i + w) * cos (j + w)) / sqrt (px * px * pow (cos (j + w), 2) + py * py * pow (sin (i + w), 2) + 1e-6); } return .16 + .75 * pow (cl (1.17 - pow (c / 4, 1.4) * .012 - .55), 2) + .10 * cloud (x * 2, y); }
            case 8: { const d dep = .32 + .16 * cloud (x * 2.4 + t * .08, t * .05) + .08 * sin (TAU * t / W + x * 2); return .08 + .85 * exp (-(1 - y) / dep); }
            case 9: { d s = 0; for (int b = 0; b < 5; ++b) { const d c = .12 + .19 * b + .035 * sin (TAU * t / W + x * (2.4 + b * .6) + b * 1.7); s += (.45 + .55 * cloud (x * 1.6 + (b % 2 ? 1 : -1) * t * .10 + b * 7, b * 3.0)) * gau (y - c, .075); } return .11 + .66 * s; }
            default: return .20 + .14 * cloud (x * 2 + t * .05 + 9, y * 1.1 + t * .03) + .12 * y;
        }
    };
    {
        const int nx = 150, ny = 84; juce::Image im (juce::Image::ARGB, nx, ny, true); const d m = sm (t0 / W); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const d u = (i + .5) / nx, x = 2 * u - 1, y1 = -69 + 138 * (j + .5) / ny, tp = top (u), y = cl ((69 - y1) / mx (12, 69 - tp)); const d v = mix (light (x, y, t0), light (x, y, t0 - W), k == 3 || k == 4 || k == 5 || k == 6 || k == 7 ? 0 : m); b.setPixelColour (i, j, col.withAlpha ((float) cl (.62 * v))); } }
        juce::Graphics::ScopedSaveState s (*G); G->reduceClipRegion (area); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->setOpacity (1); G->drawImage (im, R (-124, -69, 248, 138));
        if (k == 10) for (int i = 0; i < 90; ++i) { const d per = floor (1 + 2 * hs (i * 3)), q = fr (t0 / W * per + hs (i * 5)), x = -124 + 248 * hs (i * 7) + 9 * sin (TAU * (t0 / W + hs (i * 11))), y = 74 - 110 * (.15 + .85 * hs (i * 13)) * 1.0 - 26 * q; dt (x, y, .55 + 1.0 * hs (i * 17), .85 * sin (PI * q) * (.3 + .7 * hs (i * 19)), i % 4 == 0); }
    }
    for (int i = 9; i > 0; --i) { G->setColour (juce::Colours::white.withAlpha (.014f + .003f * (float) (9 - i))); G->strokePath (line, juce::PathStrokeType (1.5f + .62f * (float) i, juce::PathStrokeType::curved)); } stk (line, .88, 1.5, 1, false);
}
}
Look saturationLook() { return { "Saturation", 601, { "A ring of light", "Swells with the loudness", "Pushed apart", "The tape rushes on", "Bends out of shape", "Dots become streaks", "Every dot shoots up", "Flares white", "Falls and bounces", "Two rings", "Light from left to right", "Crackles", "A sheet with a ring in it", "Heat from below", "Wobbles like jelly", "Melts together", "Dark, comes back from the middle", "Punches in", "Whirled round", "Sparks" }, saturation, .55, 246.0 / 138 }; }
Look tubeLook() { return { "Saturation Tube", 651, { "A ring of light", "Swells with the loudness", "Pushed apart", "The spots churn on", "Bends out of shape", "Dots become streaks", "Every dot shoots up", "Flares white", "Falls and bounces", "Two rings", "Light from left to right", "The spots flow into one", "A ring out of every spot", "Heat from below", "Wobbles like jelly", "One spot after the other", "Dark, comes back from the middle", "Punches in", "Whirled round", "The spots bulge" }, saturation, .55, 246.0 / 138 }; }
Look transformerLook() { return { "Saturation Transformer", 671, { "A ring of light", "Swells with the loudness", "Pushed apart", "The field runs on", "Bends out of shape", "Dots become streaks", "Every dot shoots up", "Flares white", "Falls and bounces", "Two rings", "Light from left to right", "The coils spring apart", "A ring out of each coil", "Heat from below", "Wobbles like jelly", "The field reaches further", "Dark, comes back from the middle", "Punches in", "Whirled round", "The lines grow thick" }, saturation, .55, 246.0 / 138 }; }
Look clipperLook() { return { "Clipper", 621, { "The sound runs through, cut flat", "Bars, white where they are cut", "Out from the middle", "What is cut off flies away", "The ceiling lights up where it hits", "The ceiling gives way", "Through a gate", "Its older selves behind it", "One wave, pressed flat", "Rows, cut flat", "Dots", "Little blocks", "Sparks from the ceiling", "Round", "Ceiling and floor come down", "Splinters", "The ceiling cracks", "Follows the loudness", "Sharp thorns, cut flat", "Before and after in one" }, clipper, 1, 246.0 / 138 }; }
Look filterLook() { return { "Filter", 641, { "Slow clouds, as it is now", "Deeper clouds", "Light from below, breathing", "Soft pools of light drift", "Light gathers at the bend", "A slow swell from left to right", "Light through water", "Light hangs under the line", "Layers of fog", "Dust in the light" }, filterLight, 1, 246.0 / 138 }; }
}
