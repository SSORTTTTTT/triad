// How each effect's picture follows each of its knobs (Thomas's notes, 24 Dec evening). v: the knobs 0..1, T: how far time has come for this effect
#include "v12.h"
namespace v12
{
namespace
{
d n1 (d x, d s = 0) { const d i = floor (x), u = sm (x - i); return mix (hs (i * 1.31 + s * 17.7), hs ((i + 1) * 1.31 + s * 17.7), u) * 2 - 1; }
d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
// ---- Saturation: MIX brings the spots in, one for every 20 %. WARMTH makes them larger and brighter, so they melt together. DRIVE bends them out of round: from circles to lumpy, stretched blobs ----
void saturation (const std::vector<d>& v, d T, int way = 0)
{
    const d drive = v[0], warm = v[1], m = v[2]; static const d X[] { -68, 6, 64, -22, 86 }, Y[] { -16, 24, -24, -34, 30 };
    for (int i = -30; i <= 30; ++i) for (int j = -17; j <= 17; ++j)
    {
        const d x = i * 4.1, y = j * 4.1; d h = 0; for (int k = 0; k < 5; ++k)
        {
            const d on = sm (cl ((m - .20 * k) / .10)); if (on <= 0) continue; const d r0 = 13 + 17 * warm, px = X[k] + 8 * sin (TAU * (T * .14 + hs (k))), py = Y[k] + 7 * sin (TAU * (T * .14 + hs (k + 7))); d dx = x - px, dy = y - py;
            if (way == 1) { const d q = drive * r0 * .85; dx += q * sin (dy / (r0 * .62) + TAU * (T * .22 + hs (k + 2))); dy += q * .8 * sin (dx / (r0 * .75) - TAU * (T * .17 + hs (k + 4))); }   // pulled into waves
            const d th = atan2 (dy, dx), c = k * 2.1; d shape = 1; if (way == 0) shape += drive * (.42 * sin (2 * th + c + TAU * T * .10) + .30 * sin (3 * th - c * 1.7 - TAU * T * .15) + .20 * sin (5 * th + c * .6 + TAU * T * .21)); if (way == 2) { const d p1 = pow (.5 + .5 * sin (7 * th + c + TAU * T * .12), 2.5); shape += drive * (1.05 * p1 - .30); }   // lumps; spikes
            const d r = r0 * mx (.22, shape); h += on * exp (-(dx * dx + dy * dy) / (r * r));
        }
        h = cl (h * mix (.50, 1.30, warm)); if (h > .5) hal (x, y, 5, .40 * (h - .35)); const d R0 = 1.5 * (.5 + .65 * h); dt (x, y, R0, .13 + .87 * h); if (h > .74) dt (x, y, R0, (h - .74) / .26, 1);
    }
}
// ---- Compressor: at 0 dB the two lines stand at the very top and bottom. THRESHOLD brings them in, RATIO how hard what is over them is pulled back, GAIN makes what comes out larger ----
void compressor (const std::vector<d>& v, d T)
{
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.6 * v[2]; const int n = 118; const d s = T * 26; const int fl = (int) floor (s);
    for (int i = 0; i <= n; ++i)
    {
        const d x = -124 + 248.0 * (i - fr (s)) / (n - 1); const int id = i + fl; const d beat = id / 29.5, e = 60 * (floor (beat) == floor (beat / 2) * 2 ? 1 : .72) * exp (-2.6 * fr (beat)) * (.72 + .28 * hs (id)); const d o = e > Th ? Th + (e - Th) / rt : e, big = mn (66, o * g); const bool over = e > Th;
        ln (x, -big, x, big, over ? 1 : .55, 1.55); if (over) for (int q = -1; q <= 1; q += 2) { ln (x, q * mx (big, o), x, q * e, .22, 1.2, 1); ln (x, q * (big - 4), x, q * big, 1, 1.7, 1); }
    }
    for (int q = -1; q <= 1; q += 2) ln (-124, q * Th, 124, q * Th, 1, 1.5, 1);
}
// ---- Hyper / Dimension: DETUNE adds lines, SIZE makes the room larger, MIX opens the lines out ----
void hyper (const std::vector<d>& v, d T)
{
    const d cnt = 3 + 17 * v[0], sz = mix (.46, 1.12, v[1]), m = v[2];
    for (int s = -1; s <= 1; s += 2)
    {
        for (int i = -20; i <= 20; ++i) { const d on = cl (cnt - abs (i)); if (on <= 0) continue; const d gap = 9.0 / mx (3, cnt); ln (i * gap * (3 + 9 * m) * sz * 1.3, s * 9 * sz, i * gap * (10 + 46 * m) * sz, s * 62 * sz, on * (.30 + .60 * m) * (i % 3 == 0 ? 1 : .62), 1.25, i == 0 && m > .15); }
        for (int k = 0; k < 9; ++k) { const d f = pow (fr (k / 9.0 + T * .22), 2.2), y = (9 + 53 * f) * sz, W2 = mn (122, 9 * mix (3 + 9 * m, 10 + 46 * m, f) * sz * 1.08); ln (-W2, s * y, W2, s * y, (.16 + .74 * f) * (.45 + .55 * m), 1.4, k % 3 == 0 && m > .15); }
    }
}
// ---- Chorus: all one colour. RATE at the plugin's own speed, DEPTH how far the waves swing, MIX brings in more lines and brightens them ----
void chorus (const std::vector<d>& v, d T)
{
    const d dep = v[1], m = v[2], cnt = 4 + 12 * m, sp = 112 / (cnt - 1);
    for (int j = 0; j < 17; ++j) { const d k = j - 8, idx = k + 0.0, on = cl ((cnt / 2 - abs (idx)) * 1.6 + .2); if (on <= 0) continue; plt (-124, 124, [=] (d u) { return idx * sp + (.8 + 11 * dep) * sin (TAU * (1.7 * u + T) + j * .6) * sin (TAU * (.8 * u - T * .5) + j * .3); }, on * mix (.28, 1, m) * (.62 + .38 * abs (sin (j * .6 + 1))), 1.1 + .9 * m, 0, 130, m > .6); }
}
// ---- Flanger: brighter plates. RATE the speed, FEEDBACK squeezes the ribbons, MIX the brightness ----
void flanger (const std::vector<d>& v, d T)
{
    const d B = .25 + .85 * v[1], m = v[2]; auto at = [&] (d i, d w) { return i * 15 * (1 + .5 * B * sin (TAU * (w * .8 - T))) + 12 * B * sin (TAU * (w - T * .5)); }; const int rows = 48;
    for (int i = -21; i <= 21; ++i) for (int j = 0; j < rows; ++j)
    {
        const d w0 = (d) j / rows, w1 = (j + 1.05) / rows, gl = floor (pow (.5 + .5 * cos (TAU * ((w0 + .02) * 1.2 - T * 1.5 + i * .06)), 2) * 5 + .5) / 5, sc = j % 2 ? .88 : 1; auto y = [] (d w) { return -69 + 138 * w; }; juce::Path q; q.addQuadrilateral ((float) at (i, w0), (float) y (w0), (float) at (i + .64, w0), (float) y (w0), (float) at (i + .64, w1), (float) y (w1), (float) at (i, w1), (float) y (w1));
        const d al = (.16 + .84 * gl) * mix (.30, 1.0, m) * sc + .10 * m; G->setColour (i % 4 == 0 && gl > .5 ? col.interpolatedWith (juce::Colours::white, (float) (.85 * m + .1)).withAlpha ((float) cl (al)) : col.brighter ((float) (.35 * m * gl)).withAlpha ((float) cl (al))); G->fillPath (q);
    }
}
// ---- Convolve: SIZE the spots the sound starts from (and how far it reaches), TONE dulls the colour, MIX how much of it there is. Fine grain ----
void convolve (const std::vector<d>& v, d T, d grain)
{
    const d sz = v[0], tone = v[1], m = v[2]; const auto keep = col; col = keep.withMultipliedSaturation ((float) mix (.10, 1.05, pow (tone, .8))).withMultipliedBrightness ((float) mix (.50, 1, tone)); static const d sx[] { -66, 40, 78, -8 }, sy[] { -24, 32, -36, 4 };
    const int nx = (int) (123 / grain), ny = (int) (69 / grain); const d core = 3 + 27 * sz, reach = mix (16, 95, sz);
    for (int i = -nx; i <= nx; ++i) for (int j = -ny; j <= ny; ++j)
    {
        const d x = i * grain, y = j * grain; d c = 0, w = 0; for (int k = 0; k < 4; ++k) { const d r = hypot (x - sx[k], y - sy[k]); c = mx (c, 1 / (1 + exp ((r - core * (k == 3 ? .8 : 1)) / 1.6))); w += sin (r * .27 - TAU * T * .8 + k) * exp (-mx (0, r - core) / reach); }
        const d h = cl (mx (c * (.35 + .65 * m), cl (abs (w) * .85) * m)); dt (x, y, grain * (.13 + .33 * h), .10 + .90 * h, h > .93 && tone > .3);
    }
    col = keep;
}
// ---- Phaser: the beams of light, with their dark gaps from the start. RATE moves the gaps, MIX brightens the colour, 8 stages open the fan wider with more lines. FEEDBACK changes what is behind: eight ways ----
void phaser (const std::vector<d>& v, d T, int look)
{
    const d fb = v[1], m = v[2], st = v[3], open = mix (.76, 1.34, st), ox = 0, oy = -60; const int n = 24 + (int) (22 * st); const int notches = 2 + (int) (2.01 * st); const d bri = mix (.30, 1, m);
    auto fan = [&] (d th, d r) { return pt (ox + r * sin (th), oy + r * cos (th)); };
    switch (look)
    {
        case 0: for (int k = 0; k < 7; ++k) hal (ox, oy + 30 + k * 8, 60 + 26 * k, .13 * fb * bri); { juce::ColourGradient g (C (.55 * fb * bri, 0), pt (0, 69), C (0, 0), pt (0, 0), false); G->setGradientFill (g); G->fillRect (R (-124, 0, 248, 70)); } break;                  // a haze that fills
        case 1: for (int k = 0; k < 9; ++k) { const d r = 18 + 17 * fr (T * .5) + 17 * k; ov (ox, oy, r, r, fb * bri * pow (.86, k), 1 + 1.4 * fb); } break;                                                                                                               // rings from the light
        case 2: for (int s = -1; s <= 1; s += 2) for (int k = 1; k < 4; ++k) for (int i = -n; i <= n; i += 2) { const d th = i * open / n; const P z = fan (th + s * k * .20 * open, 190); ln (ox + s * k * 22, oy, z.x, z.y, fb * bri * .24 * pow (.72, k), 1.2); } break;       // the fan repeats beside itself
        case 3: for (int i = 0; i < 17; ++i) { const d y = -69 + 138 * pow (i / 16.0, 1.0); plt (-124, 124, [=] (d u) { return y + 6 * fb * sin (TAU * (u * 3 + T * .5) + i * .5); }, fb * bri * .5, .9, 0, 90, false); } break;                                        // waves behind it
        case 4: for (int j = 0; j < 8; ++j) for (int i = -9; i <= 9; ++i) { const d y = 22 + 47 * j / 7.0, w = 6 + 9 * j / 7.0; const d th = atan2 (i * w * 1.02, y - oy), l = pow (.5 + .5 * sin (th * 14 - TAU * T * .8), 2); rc (i * w * 1.05, y, w * .9, 5.4, fb * bri * (.10 + .75 * l), 0, true, 1); } break;   // a tiled floor catches the light
        case 5: for (int i = 0; i < 190; ++i) { const d x = -124 + 248 * hs (i), y = -69 + 138 * fr (hs (i + 5) - T * .03 * (1 + hs (i + 2))), tw = .5 + .5 * sin (TAU * (T * .7 + hs (i + 3))); dt (x, y, .5 + 1.5 * hs (i + 8), fb * bri * tw, i % 7 == 0); } break;       // dust lights up
        case 6: for (int i = -11; i <= 11; ++i) { const d th = i * .14 + .10 * sin (TAU * T * .12); juce::Path q; q.startNewSubPath (pt (ox, oy)); q.lineTo (fan (th - .035, 330)); q.lineTo (fan (th + .035, 330)); q.closeSubPath(); G->setColour (C (fb * bri * (i & 1 ? .62 : .30), 0)); G->fillPath (q); } break;   // the beams become solid
        default: G->setColour (C (.36 * fb * bri, 0)); G->fillRect (R (-124, -70, 248, 140)); for (int k = 0; k < 3; ++k) { const d th = .62 * open * sin (TAU * (T * .25 + k * .33)); juce::Path q; q.startNewSubPath (pt (ox, oy)); q.lineTo (fan (th - .10, 220)); q.lineTo (fan (th + .10, 220)); q.closeSubPath(); G->setColour (C (fb * .9, 2)); G->fillPath (q); } break;   // the wall itself takes the colour, the gaps cut through
    }
    for (int i = -n; i <= n; ++i)
    {
        const d th = i * open / n; d w = 1; for (int k = 0; k < notches; ++k) w *= 1 - .93 * exp (-pow ((th - open * .82 * sin (TAU * (T * .25 + k * .5 / notches * 1.7 + k * .21))) / (.075 + .02 * (1 - st)), 2)); const P z = fan (th, 330); ln (ox, oy, z.x, z.y, (.07 + .93 * w) * bri, 1.5 + .9 * m, m > .7 && i % 9 == 0);
    }
    hal (ox, oy, 15, .5 + .5 * m, 1); dt (ox, oy, 4.6, 1, 1);
}
// ---- Bode: a stream of small particles. What each knob really does: SHIFT lifts (or lowers) every one by the same amount, SPREAD sends the two sides apart, BLUR smears them, FEEDBACK: every repeat is shifted again,
// MIX how many of them are the shifted ones (the rest stay grey and straight). Twenty paths to run along: u along the way, l which lane (0..1), s how far it is shifted (-1..1) ----
using Way = P (*) (d u, d l, d s, d t); struct Path_ { const char* n; Way f; d speed; };
const Path_ ways[] {
{ "River", [] (d u, d l, d s, d) { return pt (-130 + 260 * u, (l - .5) * 116 - s * 46 * sm (u)); }, 1 },
{ "Through the gate", [] (d u, d l, d s, d) { return pt (-130 + 260 * u, (l - .5) * 74 - s * 44 * sm (cl ((u - .44) / .12))); }, 1 },
{ "Climbing lanes", [] (d u, d l, d s, d) { const d k = u * 5, st = floor (k) + sm (cl ((fr (k) - .7) / .3)); return pt (-130 + 260 * u, (l - .5) * 100 - s * 13 * (st - 2.2)); }, 1 },
{ "Fan from one point", [] (d u, d l, d s, d) { const d r = 18 + 246 * u, th = (l - .5) * 1.0 - s * .62 * u; return pt (-134 + r * cos (th), r * sin (th)); }, 1 },
{ "Spiral", [] (d u, d l, d s, d) { const d r = 8 + 118 * pow (u, .85), th = TAU * l + 3.4 * s * u + .6 * u; return pt (r * cos (th) * 1.12, r * sin (th) * .72); }, .8 },
{ "Orbit", [] (d u, d l, d s, d) { const d r = 30 + 46 * l + 24 * s, th = TAU * u; return pt (r * cos (th) * 1.45, r * sin (th) * .80); }, .7 },
{ "Helix", [] (d u, d l, d s, d t) { const d th = TAU * (u * (1.1 + 1.5 * s) + floor (l * 3) / 3 + t * .05), R0 = 34 + 12 * fr (l * 3); return pt (-130 + 260 * u, R0 * sin (th)); }, .9 },
{ "Rising", [] (d u, d l, d s, d) { return pt (-124 + 248 * l + 52 * s * u, 76 - 152 * u); }, .9 },
{ "Hour glass", [] (d u, d l, d s, d) { const d w = .16 + .84 * pow (abs (2 * u - 1), 1.4); return pt (-130 + 260 * u, (l - .5) * 126 * w - s * 34 * (u > .5 ? sm ((u - .5) * 2) : 0)); }, 1 },
{ "Wave", [] (d u, d l, d s, d t) { return pt (-130 + 260 * u, (l - .5) * 52 + (16 + 16 * abs (s)) * sin (TAU * (u * (1.2 + 1.1 * s) - t * .06))); }, 1 },
{ "Tunnel", [] (d u, d l, d s, d) { const d r = 5 + 150 * pow (u, 2.0), th = TAU * l + s * 1.6 * (1 - u); return pt (r * cos (th) * 1.1, r * sin (th) * .8 - 26 * s * (1 - u)); }, .8 },
{ "Whirl round a stone", [] (d u, d l, d s, d) { const d x = -130 + 260 * u, y = (l - .5) * 122, r2 = x * x + y * y * 1.4 + 300; return pt (x, y + y * 1500 / r2 - s * 5200 / (r2 / 24 + 120)); }, 1 },
{ "Folding fan", [] (d u, d l, d s, d) { const d th = (l - .5) * (1.9 + .9 * s) - 0.0, r = 20 + 128 * u; return pt (r * sin (th), 66 - r * cos (th) - 10 * s); }, .9 },
{ "Two rivers", [] (d u, d l, d s, d) { const d side = l < .5 ? -1 : 1, q = fr (l * 2) - .5; return pt (-130 + 260 * u, side * 34 + q * 40 - s * 26 * side * sm (u)); }, 1 },
{ "Ladder", [] (d u, d l, d s, d) { const d row = floor (l * 9), q = fr (l * 9); return pt (-130 + 260 * u, -56 + 14 * row + 3 * (q - .5) - s * 7 * (row - 4) * .5 - s * 22); }, 1 },
{ "Diagonal", [] (d u, d l, d s, d) { const d a1 = -s * .72, c = -150 + 300 * u, e = (l - .5) * 210; return pt (c * cos (a1) - e * sin (a1), c * sin (a1) + e * cos (a1)); }, 1 },
{ "Drain", [] (d u, d l, d s, d) { const d w = 1 - u, r = 10 + 130 * pow (w, .8), th = TAU * l + (1.2 + 2.6 * abs (s)) * (s < 0 ? -1 : 1) * (1 - w) * 2; return pt (r * cos (th) * 1.1, r * sin (th) * .55 + 20 * (1 - w)); }, .7 },
{ "Curtain", [] (d u, d l, d s, d t) { return pt (-126 + 252 * l + 15 * sin (TAU * (u * .8 + l * 2 - t * .05)) * (1 + abs (s)), -76 + 152 * (s < 0 ? u : 1 - u)); }, .8 },
{ "Knot", [] (d u, d l, d s, d) { const d th = TAU * u, k = 2 + s * .5, r = 1 + (l - .5) * .28; return pt (96 * r * sin (th), 50 * r * sin (k * th + .4 * s)); }, .5 },
{ "Breath", [] (d u, d l, d s, d t) { const d th = TAU * (l + u * .12), r = 40 + 30 * s + 13 * sin (TAU * (l * 3 + t * .08)) + 34 * (u - .5); return pt (r * cos (th) * 1.45, r * sin (th) * .92); }, .6 },
};
void bode (int k, const std::vector<d>& v, d T)
{
    const auto& w = ways[k]; const d sh = (v[0] - .5) * 2, sp = v[1], bl = v[2], fb = v[3] * .82, m = v[4], gap = mix (.022, .15, v[5]), dr = v[6], opp = v[7], L0 = mix (.018, .20, bl); const int n = 150;
    for (int i = 0; i < n; ++i)
    {
        const d l = hs (i * 1.7 + 3), u0 = fr (hs (i + 40) + T * .16 * w.speed * (.75 + .5 * hs (i + 9))), wet = cl ((m - hs (i + 77)) * 9 + .5 * (m > .02)), side = l < .5 ? 1 : -1, s0 = cl (mix (sh, side * abs (sh) * 1.25, opp) + side * sp * .85 + dr * .55 * sin (TAU * (T * .45 + 2 * u0 + .35 * l)), -1.6, 1.6), size = .8 + 1.1 * hs (i + 5);
        auto trail = [&] (d u1, d s, d len, d al, d wd, int white) { const int q = 7; P a1; for (int j = 0; j <= q; ++j) { const d u = u1 - len * (1 - (d) j / q); const P z = w.f (cl (u, -.05, 1.05), l, s, T); if (j && u > 0 && u < 1) ln (a1.x, a1.y, z.x, z.y, al * (.12 + .88 * j / q) * sin (PI * cl (u * 1.02)) * 1.25, wd, white); a1 = z; } if (u1 < 1) dt (a1.x, a1.y, wd * .62, al * sin (PI * cl (u1)) * (1 - .55 * bl), white); };
        if (wet < 1) trail (u0, 0, .03, .34 * (1 - wet), size * .9, 1);
        if (wet > 0)
        {
            const int soft = 1 + (int) (3.99 * bl); for (int b = 0; b < soft; ++b) { const d off = soft == 1 ? 0 : (b - (soft - 1) / 2.0) * .055 * bl; trail (u0 + off * .5, s0 + off * 1.6, L0, wet * (b ? .42 : .95) * (1 - .25 * bl), size * (1 + .5 * bl), i % 9 == 0 && b == 0); }
            for (int r = 1; r < 6; ++r) { const d al = pow (fb, r); if (al < .05) break; trail (u0 - gap * r, s0 * (1 + .55 * r), L0 * .8, wet * al * .8, size * .85, 0); }
        }
    }
}
// ---- Bode, "Opposite": the left side goes down, the right side goes up, and they never run into one thing. u along the way, l the place in its own side, sd -1 left / +1 right, s how much, sp the spread ----
struct Opp { const char* n; P (*f) (d u, d l, d sd, d s, d sp, d t); d speed; };
d ud (d u, d sd) { return sd * (78 - 156 * u); }   // left falls, right rises
const Opp opps[] {
{ "Two curtains", [] (d u, d l, d sd, d s, d sp, d t) { return pt (sd * (7 + 20 * sp + (110 - 14 * sp) * l) + (4 + 8 * s) * sin (TAU * (l * 2.2 + u * .55 - t * .06)), ud (u, sd)); }, 1 },
{ "Woven curtain", [] (d u, d l, d sd, d s, d sp, d t) { const d k = floor (l * 6) * 2 + (sd > 0 ? 1 : 0), q = .14 + .72 * fr (l * 6) * (1 - .45 * sp); return pt (-125 + (k + q) * 20.9 + (2 + 5 * s) * sin (TAU * (u * .7 + k * .11 - t * .06)), ud (u, sd)); }, 1 },
{ "Escalators", [] (d u, d l, d sd, d s, d sp, d) { const d y = ud (u, sd); return pt (sd * (13 + 16 * sp + 96 * l) - (.22 + .42 * s) * y, y); }, 1 },
{ "Waterfall and fountain", [] (d u, d l, d sd, d s, d sp, d t) { const d w = 1 + (.6 + 2.2 * s) * pow (cl ((u - .48) / .52), 1.7); return pt (sd * (60 + 8 * sp) + (l - .5) * 52 * w + 2 * sin (TAU * (u * 2 + l * 3 - t * .1)), ud (u, sd)); }, 1 },
{ "The belt", [] (d u, d l, d sd, d s, d sp, d) { const d th = TAU * (u + (sd > 0 ? .5 : 0)), c = sin (th), q = cos (th), k = (.56 + .20 * sp) + (.48 - .16 * sp) * l; return pt (-116 * k * sg (c) * pow (abs (c), .62), -64 * k * sg (q) * pow (abs (q), .62 + .2 * s)); }, .55 },
{ "Two lanes", [] (d u, d l, d sd, d s, d sp, d) { const d x = sd * (-130 + 260 * u); return pt (x, -sd * (7 + 9 * sp + 44 * l) - (.04 + .17 * s) * x); }, 1 },
{ "Drapes", [] (d u, d l, d sd, d s, d sp, d t) { const d k = floor (l * 7), q = fr (l * 7), x = (k + .5 + .44 * sin (TAU * (q + .02 * t)) * (.55 + .45 * u)) / 7; return pt (sd * (8 + 34 * sp + (112 - 26 * sp) * x) + 3 * s * sin (TAU * (u * .8 - t * .07 + k * .2)), ud (u, sd)); }, 1 },
{ "Drain and spring", [] (d u, d l, d sd, d s, d sp, d) { const d r = sd < 0 ? 4 + 60 * (1 - u) : 4 + 60 * u, th = TAU * l + sd * (1.4 + 4.2 * s) * (sd < 0 ? u : 1 - u); return pt (sd * (62 + 8 * sp) + r * cos (th) * .98, r * sin (th) * 1.02); }, .8 },
{ "Rain and sparks", [] (d u, d l, d sd, d s, d sp, d t) { const d e = sd < 0 ? pow (u, 1.5) : 1 - pow (1 - u, 1.7), x = sd * (9 + 14 * sp + 104 * l); return pt (x + (sd > 0 ? (4 + 9 * s) * sin (u * 9 + l * 40 + t * .8) * u : 0), ud (e, sd)); }, 1 },
{ "Steps", [] (d u, d l, d sd, d s, d sp, d) { const d k = u * 6, e = (floor (k) + sm (cl ((fr (k) - .55) / .45))) / 6; return pt (sd * (12 + 14 * sp + 76 * l) + sd * (u * 6 - 3) * (3 + 4.5 * s), ud (e, sd)); }, .8 },
};
void bodeOpp (int k, const std::vector<d>& v, d T)
{
    const auto& w = opps[k]; const d s0 = abs (v[0] - .5) * 2, sp = v[1], bl = v[2], fb = v[3] * .82, m = v[4], gap = mix (.022, .15, v[5]), dr = v[6]; const d L0 = mix (.012 + .045 * s0, .20, bl); const int n = 170;
    for (int i = 0; i < n; ++i)
    {
        const d sd = i & 1 ? 1 : -1, l = hs (i * 1.7 + 3), u0 = fr (hs (i + 40) + T * .16 * w.speed * (.75 + .5 * hs (i + 9))), wet = cl ((m - hs (i + 77)) * 9 + .5 * (m > .02)), size = .8 + 1.1 * hs (i + 5), s = cl (s0 + dr * .7 * sin (TAU * (T * .35 + u0 + l)), 0, 1.5);
        auto trail = [&] (d u1, d ss_, d len, d al, d wd, int white) { const int q = 7; P a1; for (int j = 0; j <= q; ++j) { const d u = u1 - len * (1 - (d) j / q); const P z = w.f (cl (u, -.05, 1.05), l, sd, ss_, sp, T); if (j && u > 0 && u < 1) ln (a1.x, a1.y, z.x, z.y, al * (.12 + .88 * j / q) * sin (PI * cl (u * 1.02)) * 1.25, wd, white); a1 = z; } dt (a1.x, a1.y, wd * .62, al * sin (PI * cl (u1)) * (1 - .55 * bl), white); };
        if (wet < 1) { const P z = w.f (hs (i + 40), l, sd, 0, 0, 0); dt (z.x, z.y, .9 * size, .38 * (1 - wet), 1); }   // the sound as it was: it stands still
        if (wet > 0) { const int soft = 1 + (int) (3.99 * bl); for (int b = 0; b < soft; ++b) { const d off = soft == 1 ? 0 : (b - (soft - 1) / 2.0) * .055 * bl; trail (u0 + off * .5, s + off, L0, wet * (b ? .42 : .95) * (1 - .25 * bl), size * (1 + .5 * bl), i % 9 == 0 && b == 0); } for (int r = 1; r < 6; ++r) { const d al = pow (fb, r); if (al < .05) break; trail (u0 - gap * r, s * (1 + .5 * r), L0 * .8, wet * al * .8, size * .85, 0); } }
    }
}
// ---------------------------------------------------------------------------------------------------------------------------------------------------------------
struct Kn { const char* n; std::function<juce::String (d)> t; d rest; const char* says; d lo = 0, hi = 1; }; juce::String pc (d x) { return juce::String (juce::roundToInt (x * 100)) + "%"; }
auto hz (d lo, d hi) { return [=] (d x) { return juce::String (lo * pow (hi / lo, x), 2) + " Hz"; }; }
d sweep (d u) { return u < .45 ? sm (u / .45) : u < .62 ? 1 : 1 - sm ((u - .62) / .38); }
// one effect: one knob after the other
void film (const juce::File& out, const juce::String& dir, const juce::String& title, juce::Colour c, const std::vector<Kn>& ks, const std::function<d (const std::vector<d>&)>& speed, const std::function<void (const std::vector<d>&, d)>& draw, int per = 80, const juce::String& word2 = {})
{
    Frames f { out.getChildFile (dir) }; d T = .4; const int w = 1120, h = 420;
    for (size_t k = 0; k < ks.size(); ++k) for (int i = 0; i < per; ++i)
    {
        std::vector<d> v; for (auto& q : ks) v.push_back (q.rest); const d e = sweep ((d) i / per), in = sm (cl (i / 8.0)) , o = sm (cl ((per - i) / 8.0)); v[k] = mix (ks[k].rest, mix (ks[k].lo, ks[k].hi, e), mn (in, o)); T += speed (v) / 25;
        auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); word (g, title, R (28, 20, 360, 34), hf (26), lit (c)); word (g, ks[k].says, R (28, 56, 380, 22), bf (14), W (.7)); inBox (g, R (404, 14, 700, 392), c, [&] { draw (v, T); });
        const int n = (int) ks.size(), pr = n > 3 ? (n + 1) / 2 : n; for (int q = 0; q < n; ++q) knob (g, 78 + (q % pr) * (n > 4 ? 118 : 122), n > 3 ? 178 + (q / pr) * 150 : 236, n > 3 ? 23 : 27, ks[(size_t) q].n, ks[(size_t) q].t (v[(size_t) q]), v[(size_t) q], c, q == (int) k); juce::ignoreUnused (word2); f.add (im);
    }
}
}
int reacts (const juce::File& out, const juce::String& what)
{
    if (what == "react-saturation")
    {
        Frames f { out.getChildFile ("r_sat") }; const char* nm[] { "Drive", "Warmth", "Mix" }; const char* say[] { "Drive: the round spots bend into other shapes", "Warmth: larger and brighter, until they melt together", "Mix: one more spot every 20%" }; const char* wy[] { "1   Lumps", "2   Pulled into waves", "3   Spikes" }; d T = .4;
        for (int k = 0; k < 3; ++k) for (int i = 0; i < 90; ++i)
        {
            std::vector<d> v { k == 2 ? .55 : 0, .42, 1 }; const d rest = v[(size_t) k], e = sweep (i / 90.0), io = mn (sm (cl (i / 8.0)), sm (cl ((90 - i) / 8.0))); v[(size_t) k] = mix (rest, e, io); if (k == 1) v[0] = .55 * io; T += 1 / 25.0;
            auto im = canvas (1200, 420, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); for (int q = 0; q < 3; ++q) { const float x = 10 + q * 397.0f; inBox (g, R (x, 10, 386, 216), cA, [&] { saturation (v, T, q); }); word (g, wy[q], R (x + 6, 230, 340, 26), bf (16, true), W (.94)); }
            word (g, say[k], R (40, 318, 520, 28), bf (18, true), lit (cA)); for (int q = 0; q < 3; ++q) knob (g, 700 + q * 150, 332, 23, nm[q], pc (v[(size_t) q]), v[(size_t) q], cA, q == k); f.add (im);
        }
    }
    if (what == "react-compressor") film (out, "r_comp", "Compressor", cC, { { "Threshold", [] (d x) { return juce::String (-60 + 60 * x, 1) + " dB"; }, .55, "Threshold: the lines come in from the edges", 1, .12 }, { "Ratio", [] (d x) { return juce::String (1 + 19 * x * x, 1) + ":1"; }, .45, "Ratio: how hard it's pulled back" }, { "Gain", [] (d x) { return "+" + juce::String (24 * x, 1) + " dB"; }, .0, "Gain: what comes out gets larger" } }, [] (auto&) { return 1.0; }, compressor, 90);
    if (what == "react-hyper") film (out, "r_hyper", "Hyper / Dimension", cC, { { "Detune", pc, .35, "Detune: more and more lines" }, { "Size", pc, .75, "Size: the room gets larger" }, { "Mix", pc, .6, "Mix: the lines open out" } }, [] (auto&) { return 1.0; }, hyper, 85);
    if (what == "react-chorus") film (out, "r_chorus", "Chorus", cB, { { "Rate", hz (.05, 5), .42, "Rate: moves at the real speed", .1, .85 }, { "Depth", pc, .45, "Depth: how far the waves swing" }, { "Mix", pc, .65, "Mix: more lines, and brighter" } }, [] (const std::vector<d>& v) { return .05 * pow (100, v[0]); }, chorus, 95);
    if (what == "react-flanger") film (out, "r_flanger", "Flanger", cC, { { "Rate", hz (.02, 4), .55, "Rate: slower or faster", .1, .92 }, { "Feedback", pc, .45, "Feedback: squeezes the ribbons" }, { "Mix", pc, .75, "Mix: brighter colours" } }, [] (const std::vector<d>& v) { return .02 * pow (200, v[0]) * .8 + .08; }, flanger, 90);
    if (what == "react-convolve")
    {
        Frames f { out.getChildFile ("r_conv") }; const char* nm[] { "Size", "Tone", "Mix" }; const char* say[] { "Size: the spots it starts from grow", "Tone down: the colour goes dull", "Mix: the ripples come in" }; const d rest[] { .35, 1, .75 }; d T = .3;
        for (int k = 0; k < 3; ++k) for (int i = 0; i < 80; ++i)
        {
            std::vector<d> v { rest[0], rest[1], rest[2] }; const d e = sweep (i / 80.0), io = mn (sm (cl (i / 8.0)), sm (cl ((80 - i) / 8.0))); v[(size_t) k] = mix (rest[k], k == 1 ? 1 - e : e, io); T += 1 / 25.0; auto im = canvas (1200, 470, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            for (int q = 0; q < 2; ++q) { const float x = 12 + q * 594.0f; inBox (g, R (x, 12, 582, 300), cC, [&] { convolve (v, T, q ? 2.0 : 3.3); }); word (g, q ? "2   Finest grain" : "1   Fine grain", R (x + 6, 318, 300, 26), bf (16, true), W (.92)); } word (g, say[k], R (30, 388, 460, 28), bf (18, true), lit (cC)); for (int q = 0; q < 3; ++q) knob (g, 700 + q * 140, 398, 23, nm[q], pc (v[(size_t) q]), v[(size_t) q], cC, q == k); f.add (im);
        }
    }
    if (what == "react-phaser")
    {
        Frames f { out.getChildFile ("r_phaser") }; const char* nl[] { "Haze", "Rings from the light", "The fan repeats", "Waves behind", "Tiled floor", "Dust", "Solid beams", "The wall takes the colour" }; const char* nm[] { "Rate", "Feedback", "Mix", "Stages" }; const char* say[] { "Rate: the dark gaps move faster", "Feedback: the background changes", "Mix: the colour gets brighter", "8 stages: a wider fan, more lines" }; const d rest[] { .45, .0, .75, 0 }; d T = .2;
        for (int k = 0; k < 4; ++k) for (int i = 0; i < 70; ++i)
        {
            std::vector<d> v { rest[0], k > 1 ? .55 : rest[1], rest[2], rest[3] }; const d e = sweep (i / 70.0), io = mn (sm (cl (i / 8.0)), sm (cl ((70 - i) / 8.0))); if (k == 1) v[1] = i < 36 ? sm (i / 32.0) : mix (1, .55, sm ((i - 44) / 24.0)); else v[(size_t) k] = mix (rest[k], k == 0 ? mix (.2, .95, e) : e, io); T += (.02 * pow (250, v[0])) * .9 / 25;
            auto im = canvas (1200, 640, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); for (int q = 0; q < 8; ++q) { const float x = 10 + (q % 3) * 397.0f, y = 8 + (q / 3) * 211.0f; inBox (g, R (x, y, 386, 178), cC, [&] { phaser (v, T, q); }); word (g, juce::String (q + 1) + "   " + nl[q], R (x + 6, y + 181, 340, 24), bf (15, true), W (.94)); }
            word (g, say[k], R (804, 432, 386, 24), bf (15, true), lit (cC), M); for (int q = 0; q < 4; ++q) knob (g, 852 + q * 97, 530, 18, nm[q], q == 0 ? hz (.02, 5) (v[0]) : q == 3 ? (v[3] > .5 ? "8" : "4") : pc (v[(size_t) q]), v[(size_t) q], cC, q == k); f.add (im);
        }
    }
    if (what == "react-modes")
    {   // what the three modes do to left and right: the partials of one note, before (grey) and after
        Frames f { out.getChildFile ("r_modes") }; const char* nm[] { "Shift", "Stereo spread", "Opposite (Left down, right up)" }; const char* sub_[] { "Both sides move the same way", "Both follow Shift, Spread pulls them apart", "Left goes down, right goes up" }; const int per = 90;
        for (int i = 0; i < 2 * per; i += 2)
        {
            const bool sp = i >= per; const d u = (i % per) / (d) per, e = u < .42 ? sm (u / .42) : u < .62 ? 1 : 1 - sm ((u - .62) / .38); const d shift = sp ? 100 : 100 * e, spread = sp ? e : 0; auto im = canvas (1200, 470, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            for (int q = 0; q < 3; ++q)
            {
                const float x = 10 + q * 397.0f; g.setColour (boxC); g.fillRoundedRectangle (R (x, 10, 386, 270), 14); const d wide = spread * (q == 1 ? 40 : 8), hz2[] { q == 2 ? -shift - wide : shift - wide, shift + wide };
                for (int c = 0; c < 2; ++c) { const auto cc = c ? cA : cB; const float X = x + 34 + c * 176, w = 142; word (g, c ? "Right" : "Left", R (X, 20, w, 22), bf (14, true), lit (cc)); word (g, (hz2[c] > .5 ? "+" : "") + juce::String (juce::roundToInt (hz2[c])) + " Hz", R (X, 20, w, 22), bf (14, true), W (.92), Rt); for (int k = 0; k < 6; ++k) { const float y0 = 246 - k * 31.0f - 12, y1 = y0 - (float) hz2[c] * .155f; g.setColour (W (.20)); for (float z = X; z < X + w; z += 8) g.fillRect (z, y0 - .6f, 4.0f, 1.2f); g.setColour (lit (cc).withAlpha ((float) (1 - .11 * k))); g.fillRoundedRectangle (X, y1 - 1.6f, w, 3.2f, 1.6f); } }
                word (g, nm[q], R (x + 6, 288, 380, 26), bf (17, true), W (.95)); word (g, sub_[q], R (x + 6, 314, 380, 22), bf (13.5), W (.6));
            }
            word (g, sp ? "Now the Spread knob" : "The Shift knob", R (40, 392, 300, 28), bf (18, true), lit (cC)); knob (g, 560, 406, 21, "Shift", juce::String (juce::roundToInt (shift)) + " Hz", .5 + shift / 1000, cC, ! sp); knob (g, 700, 406, 21, "Spread", pc (spread), spread, cC, sp); word (g, "grey: the note as it was", R (820, 392, 340, 28), bf (13.5), W (.5), Rt); f.add (im);
        }
    }
    if (what.startsWith ("react-opp"))
    {
        const int pg = what.getTrailingIntValue(); Frames f { out.getChildFile ("r_opp" + juce::String (pg)) }; const char* nm[] { "Shift", "Spread", "Blur", "Feedback", "Mix", "Delay", "Drift" }; const char* say[] { "Shift: left falls, right rises, faster and faster", "Spread: the two sides move apart", "Blur: everything smears", "Feedback: repeats, shifted again", "Mix: grey is the sound as it was", "Delay: the repeats fall further behind", "Drift: it wanders" }; const d rest[] { .78, 0, .15, 0, 1, .25, 0 }; const int seq[] { 0, 1, 2, 3, 5, 6, 4 }; d T = .5;
        for (int s = 0; s < 7; ++s) for (int i = 0; i < 56; ++i)
        {
            const int k = seq[s]; std::vector<d> v (rest, rest + 7); const d u = i / 56.0, io = mn (sm (cl (i / 7.0)), sm (cl ((56 - i) / 7.0))); if (k == 5) v[3] = mix (0, .85, io); v[(size_t) k] = mix (rest[k], k == 0 ? .5 + .5 * sweep (u) : k == 4 ? 1 - sweep (u) : sweep (u), io); T += (.10 + 1.5 * abs (v[0] - .5) * 2) / 25.0; if (i & 1) continue;
            auto im = canvas (1200, 560, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); for (int q = 0; q < 5; ++q) { const int id = (pg - 1) * 5 + q; const float x = 10 + (q % 3) * 397.0f, y = 12 + (q / 3) * 276.0f; inBox (g, R (x, y, 386, 216), cC, [&] { bodeOpp (id, v, T); }); word (g, juce::String (id + 21) + "   " + opps[id].n, R (x + 6, y + 223, 340, 26), bf (17, true), W (.94)); }
            const int at[] { 0, 1, 2, 3, 6, 4, 5 }; for (int q = 0; q < 7; ++q) { const int c = at[q]; knob (g, c < 4 ? 852 + c * 97 : 900 + (c - 4) * 97, c < 4 ? 354 : 458, 15, nm[q], q == 0 ? juce::String (juce::roundToInt ((v[0] - .5) * 1000)) + " Hz" : q == 5 ? juce::String (juce::roundToInt (500 * v[5])) + " ms" : pc (v[(size_t) q]), v[(size_t) q], cC, q == k); } word (g, say[k], R (804, 516, 386, 26), bf (15, true), lit (cC), M); f.add (im);
        }
    }
    if (what.startsWith ("react-bode"))
    {
        const int pg = what.getTrailingIntValue(); Frames f { out.getChildFile ("r_bode" + juce::String (pg)) }; const char* nm[] { "Shift", "Spread", "Blur", "Feedback", "Mix", "Delay", "Drift" }; const char* say[] { "Shift: left goes down, right goes up", "Spread: the two sides part", "Blur: everything smears", "Feedback: each repeat shifts again", "Mix: from the dry ones to the shifted ones", "Delay: the repeats fall further behind", "Drift: the shift wanders", "Left down, right up" }; const d rest[] { .72, 0, .15, 0, 1, .25, 0, 0 }; const int seq[] { 0, 1, 2, 3, 5, 6, 4, 7 }; d T = .5;
        for (int s = 0; s < 8; ++s) for (int i = 0; i < 46; ++i)
        {
            const int k = seq[s]; std::vector<d> v (rest, rest + 8); const d u = i / 46.0, io = mn (sm (cl (i / 7.0)), sm (cl ((46 - i) / 7.0))); if (k == 5) v[3] = mix (0, .85, io); v[(size_t) k] = mix (rest[k], k == 0 ? .5 - .5 * sin (TAU * u) : k == 4 ? 1 - sweep (u) : sweep (u), io); T += 1 / 25.0;
            auto im = canvas (1200, 560, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); for (int q = 0; q < 5; ++q) { const int id = (pg - 1) * 5 + q; const float x = 10 + (q % 3) * 397.0f, y = 12 + (q / 3) * 276.0f; inBox (g, R (x, y, 386, 216), cC, [&] { bode (id, v, T); }); word (g, juce::String (id + 1) + "   " + ways[id].n, R (x + 6, y + 223, 340, 26), bf (17, true), W (.94)); }
            const int at[] { 0, 1, 2, 3, 6, 4, 5 }; for (int q = 0; q < 7; ++q) { const int c = at[q]; knob (g, c < 4 ? 852 + c * 97 : 900 + (c - 4) * 97, c < 4 ? 354 : 458, 15, nm[q], q == 0 ? juce::String (juce::roundToInt ((v[0] - .5) * 1000)) + " Hz" : q == 5 ? juce::String (juce::roundToInt (500 * v[5])) + " ms" : pc (v[(size_t) q]), v[(size_t) q], cC, q == k); } word (g, say[k], R (804, 516, 386, 26), bf (15, true), lit (cC), M); f.add (im);
        }
    }
    return 0;
}
void drawReact (const juce::String& t, const std::vector<d>& v, d T) { if (t == "Saturation") saturation (v, T); else if (t == "Compressor") compressor (v, T); else if (t == "Hyper / Dimension") hyper (v, T); else if (t == "Chorus") chorus (v, T); else if (t == "Flanger") flanger (v, T); else if (t == "Convolve") convolve (v, T, 3.3); }
}
