// The Reverb's picture for each type, and what each knob does to it: Room (sunrise in a room), Hall (candle in a hall), Plate (looking up from below), Space (the deep pool).
// Space: the reverb sits inside the pre-delay's loop, so every repeat comes back softer and wider
#include "v12.h"
namespace v12
{
namespace
{
struct RV { d mix = .7, decay = .45, size = .45, pre = 0, diff = .4, move = .35, lo = 0, hi = 1, fb = .45, rate = .35; bool freeze = false; d T = 0; d age[4] { 9, 9, 9, 9 }; };
int fine = 246;
template <class Fn> void field (Fn f, int nx = 0)
{
    if (nx == 0) nx = fine; const int ny = nx * 138 / 246; juce::Image im (juce::Image::ARGB, nx, ny, true); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); const float cr = col.getFloatRed(), cg = col.getFloatGreen(), cb = col.getFloatBlue(); for (int j = 0; j < ny; ++j) { auto* px = (juce::PixelARGB*) b.getLinePointer (j); for (int i = 0; i < nx; ++i) { const d v = cl (f (-123 + 246.0 * i / (nx - 1), -69 + 138.0 * j / (ny - 1)), 0, 2); const float al = (float) cl (v), w = (float) cl (v - 1), k = al * 255; px[i].setARGB ((juce::uint8) k, (juce::uint8) (k * (cr + (1 - cr) * w)), (juce::uint8) (k * (cg + (1 - cg) * w)), (juce::uint8) (k * (cb + (1 - cb) * w))); } } }
    juce::Graphics::ScopedSaveState k (*G); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->drawImage (im, R (-123, -69, 246, 138));
}
d netc (d x, d y, d t, int n = 5) { const d px = fr (x) * TAU - 250, py = fr (y) * TAU - 250; d i = px, j = py, c = 1; static const d ph[] { 0, 1.9, 4.1, 2.6, 5.3 }; for (int k = 0; k < n; ++k) { const d q = t * (k % 2 ? 1 : -1) + ph[k]; const d ni = px + cos (q - i) + sin (q + j), nj = py + sin (q - j) + cos (q + i); i = ni; j = nj; c += 1 / hypot (px / (sin (i + q) / .005), py / (cos (j + q) / .005)); } return cl (abs (1.17 - pow (c / n, 1.4)), 0, 1.2); }
d sig (d v) { return 1 / (1 + exp (-cl (v, -40, 40))); } d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
// the light in the room after every hit; late: how much later it gets here
d after (const RV& v, d late = 0) { if (v.freeze) return 1.25; d s = 0; for (d a0 : v.age) { const d t = a0 - v.pre * .42 - late; if (t > 0) s += (1 - exp (-t / (.012 + .16 * v.diff * v.diff))) * exp (-t / (.10 + 1.9 * v.decay * v.decay)); } return .54 + mn (s, 1.3) * .78; }
d flash (const RV& v) { return v.freeze ? .4 : exp (-v.age[0] / .11); }
d cuts (const RV& v, d x, d y, d q) { juce::ignoreUnused (x); if (v.lo > .005) q *= sig (-(y - (92 - 98 * v.lo)) / 11); if (v.hi < .995) { q *= sig ((y + (92 - 98 * (1 - v.hi))) / 11); q = mn (q, mix (.62, 2, v.hi * v.hi)); } return q; }
d much (const RV& v) { return mix (.0, 1.18, pow (v.mix, .8)); }
// ---- Room: SIZE pushes the far wall away, DECAY lets the light run further along the walls, DIFFUSION turns the rays into one soft light, MOVEMENT the ripples on the floor ----
d room (const RV& v, d x, d y)
{
    const d Bw = mix (82, 22, pow (v.size, .85)), Bh = .56 * Bw, sc = Bw / 50, ax = abs (x) / Bw, ay = abs (y) / Bh, z = mx (ax, ay), m = much (v), T = v.T;
    const d r = hypot (x, (y - .71 * Bh) * 1.3); const d sun = (1.75 * exp (-r / (13 * sc)) + .55 * exp (-r / (40 * sc)) * mix (.25, 1, m)) * (.72 + .5 * flash (v) + .25 * after (v) * m);
    const d far = 1 / mx (z, 1), ang = atan2 (y, x), reach = pow (far, mix (3.2, .55, v.decay) * mix (1.1, .72, v.size)); d w = m * after (v, (1 - far) * .30 * v.size) * reach * .82;
    const d floorish = sig ((ay - ax) * Bw / z / .8), rays = pow (.5 + .5 * sin (ang * 23 + 2.4 * v.move * sin (T)), 2); d fl = mix (.62 + .85 * rays, .95, sm (v.diff)); if (y > 0 && floorish > .01) fl += mix (.15, 1.1, v.move) * pow (netc (x / z / 60 + .5, 1.6 / z + .01, T, 4), mix (7, 3, v.diff));
    w *= mix (.70, fl, floorish); const d zf = 123 / Bw, rib = fr (zf / z / .8); w *= 1 - .20 * v.size * exp (-pow ((rib - .5) / .07, 2)) * (z > 1.02 ? 1 : 0);
    return mix (cuts (v, x, y, w), sun, sig ((1 - z) * Bw / .55));
}
// ---- Hall: SIZE brings in more columns and takes the candle further away, the light travels out from column to column, DIFFUSION softens their edges, MOVEMENT makes the flame flicker ----
d hall (const RV& v, d x, d y)
{
    const d T = v.T, m = much (v), sway = v.move * (7 * sin (T * 1.3) + 3 * sin (T * 3.1)), fk = 1 + v.move * (.16 * sin (T * 5.3) + .10 * sin (T * 9.1 + 1)), fs = mix (9.5, 4.2, v.size), r = hypot (x - sway * .3, (y - 8) * 1.1), core = 1.95 * exp (-pow (r / fs, 2)) * (.75 + .55 * flash (v));
    d q = fk * m * after (v) * exp (-r / mix (17, 82, v.decay)) * .95; const d rr = mix (.50, .855, v.size), e = mix (.5, 5.5, v.diff * v.diff);
    for (int s = -1; s <= 1; s += 2) for (int k = 13; k >= 0; --k)
    {
        const d px0 = 112 * pow (rr, k); if (px0 < 13) continue; const d on = cl ((px0 - 13) / 9), px = s * px0, w = 1.0 + .088 * px0, dx = x - px; if (abs (dx) > w + 6 * e) continue; const d ee = mn (e, w * .42), cover = sig ((w - abs (dx)) / ee) * on, face = .16 + .84 * pow (cl (.5 - s * (dx - sway * .05) / w * .5), 1.4);
        const d lit = fk * m * after (v, px0 / 123 * .42 * (.3 + v.size)) * exp (-px0 / mix (34, 190, v.decay)) * face * 1.25; q = mix (q, q * .10 + lit, cover);
    }
    if (y > 30) { const d fy = y - 36; q += fk * m * after (v) * .60 * sig (fy / 2.5) * gau (x - sway * .3, (fs * .75 + mx (0, fy) * .24) * (1 + .35 * sin (y * 1.55 - T * 1.7) * (.3 + v.move))) * (.70 + .30 * sin (y * 1.55 - T * 1.7)) * exp (-mx (0, fy) / mix (12, 48, v.decay)); }
    q = cuts (v, x, y, q); return mx (core, q) + .25 * mn (core, q);
}
// ---- Plate: SIZE opens the circle, DECAY makes the rays longer, DIFFUSION melts the rays into a glow, MOVEMENT how much the edge and the water move ----
d plate (const RV& v, d x, d y)
{
    const d T = v.T, m = much (v), th = atan2 (y, x), w = mix (.6, 15, v.move) * (sin (th * 5 + T) * .5 + sin (th * 9 - 2 * T) * .35 + sin (th * 3 + 2 * T) * .4), R0 = mix (19, 72, v.size), r = hypot (x, y * 1.12) + w * R0 / 45; const d in = sig ((R0 - r) / mix (1.1, 7, v.diff));
    const d wetIn = m * after (v) * (.42 + .85 * pow (netc ((x + 123) / 90, (y + 69) / 90, T, 4), mix (8, 2.6, v.diff))), src = in * 1.35 * exp (-hypot (x - 6, y + 5) / (7 + 6 * R0 / 45)) * (.55 + .7 * flash (v)); const d ray = pow (.5 + .5 * sin (th * 17 + 3 * sin (th * 4 + T)), 3);
    return src + cuts (v, x, y, in * wetIn + (1 - in) * mix (ray, .42, sm (v.diff)) * m * after (v, mx (0, r - R0) / 120 * .34) * .92 * exp (-mx (0, r - R0) / mix (7, 85, v.decay)));
}
// ---- Space: the loop. Every repeat is another net of light behind the last one: later (PRE-DELAY), weaker (FEEDBACK), larger and softer ----
d space (const RV& v, d x, d y)
{
    const d m = much (v), T = v.T, base = mix (46, 215, v.size); d s = 0, w = 1; for (int k = 0; k < 4; ++k)
    {
        const d tile = base * (1 + .62 * k), wob = v.move * v.move * 30, X = x + wob * sin (y / 34 + T * .9 + k * 1.7) + wob * .5 * sin (y / 13 - T * 1.3), Y = y + wob * .7 * sin (x / 41 - T * .8 + k * 2.3); const d soft = mix (8, 2.5, cl (v.diff * .7 + .22 * k)); const d on = .50 + .85 * [&] { if (v.freeze) return 1.0; d e = 0; for (d a0 : v.age) { const d t = a0 - (.02 + v.pre * .42) * k; if (t > 0) e += (1 - exp (-t / (.012 + .10 * v.diff))) * exp (-t / (.16 + .55 * v.fb)); } return mn (e, 1.3); }();
        s += w * on * pow (netc ((X + 123) / tile + .23 * k, (Y + 69) / tile + .41 * k, (k % 2 ? -1 : 1) * T * .8, 5), soft); w *= mix (.10, .86, v.fb); if (w < .03) break;
    }
    return cuts (v, x, y, m * (s * .88 + .04 * after (v)) + .10 * flash (v) * m);
}
// ---- Plate, SIZE carries you: up to about half the opening grows; past that you are pushed back and to the side, until (from 85 % on) you look at it from the side and the light falls down in shafts.
// The light is followed into the depth z: every place in the picture gathers what comes from the opening on its way
d stepBack (d size) { return sm (cl ((size - .52) / .34)); }
d plateFar (const RV& v, d x, d y)
{
    const d cam = stepBack (v.size); const d straight = cam < .30 ? plate (v, x, y) : 0; if (cam <= .001) return straight;
    const d T = v.T, m = much (v), R0 = mix (19, 72, v.size), Rx = mix (R0, 88, cam), k = mix (.90, .27, cam), cy = -41 * cam, g = 92 * cam, s = mix (1.15, .42, cam), dec = mix (.22, 1.5, v.decay);
    const d th0 = atan2 ((y - cy) / k, x), wob = mix (.6, 15, v.move) * (sin (th0 * 5 + T) * .5 + sin (th0 * 9 - 2 * T) * .35 + sin (th0 * 3 + 2 * T) * .4) * (1 - .62 * cam) / 45, e = hypot (x / Rx, (y - cy) / (k * Rx)) + wob, in = sig ((1 - e) * Rx * mix (1, k, .7) / mix (1.0, 6, v.diff));
    const d wetIn = m * after (v) * (.42 + .85 * pow (netc (mix ((x + 123) / 90, x / 70 + .5, cam), mix ((y + 69) / 90, (y - cy) / (70 * k) + .5, cam), T, 4), mix (8, 2.6, v.diff))), src = in * 1.35 * exp (-hypot (x - 6 * (1 - cam), (y - cy + 5 * (1 - cam)) / k) / (7 + 6 * R0 / 45)) * (.55 + .7 * flash (v));
    d beams = 0; const int N = 26; for (int i = 0; i < N; ++i)
    {
        const d z = pow ((i + .5) / N, 1.35) * 2.1, w = 1 + s * z, qx = x / (Rx * w), qy = (y - cy - g * z) / (k * Rx * w), q = hypot (qx, qy); if (q > 1.05) continue; const d th = atan2 (qy, qx);
        const d rim = sm (cl ((q - .50) / .32)) * sig ((1 - q) * 22) * mix (pow (.5 + .5 * sin (th * 17 + 3 * sin (th * 4 + T)), 3), .42, sm (v.diff));   // from below: rays round the edge
        const d wave1 = .5 + .5 * sin (qx * 8.5 + .9 * sin (T * .45) + 1.1), wave2 = .5 + .5 * sin (qx * 19 - T * .5), shaft = mix (pow (wave1, 5) * 1.25 + .55 * pow (wave2, 6), .55, sm (v.diff)) * sig ((.93 - q) * 9);                                  // from the side: shafts
        beams += mix (rim, shaft, sm (cl (cam * 1.25))) * exp (-z / dec) * after (v, z * .22) * pow ((i + .5) / N, .35);
    }
    beams *= m * mix (.30, .26, cam); const d far = src + cuts (v, x, y, in * wetIn + (1 - in * .82) * beams); return mix (straight, far, sm (cl (cam / .28)));
}
// ---- other ways to see the two pictures, and three mixtures of them ----
d deep2 (const RV& v, d x, d y)       // falling into it: net after net comes towards you
{
    const d m = much (v), T = v.T * .10; d s = 0; for (int k = 0; k < 4; ++k) { const d z = fr (T + k * .25), sc = mix (30, 90, v.size) * exp (1.7 * z), ro = .5 * z + k * 1.3, X = x * cos (ro) - y * sin (ro), Y = x * sin (ro) + y * cos (ro); s += pow (sin (PI * z), 1.2) * pow (netc (X / sc + .5 + .37 * k, Y / sc + .5 + .21 * k, v.T * .5), mix (8, 3, v.diff)); } const d r = hypot (x, y); return cuts (v, x, y, m * after (v, r / 130 * .3) * (s * .9 + .55 * exp (-r / mix (12, 40, v.decay))));
}
d look2 (const RV& v, d x, d y)       // the opening from the side, the light falls down in shafts
{
    const d m = much (v), T = v.T, y0 = -38, Rx = mix (34, 96, v.size), Ry = Rx * .30, ww = mix (.3, 4, v.move) * (sin (x / 13 + T) + .6 * sin (x / 7 - 2 * T)), e = hypot (x / Rx, (y - y0 + ww) / Ry), in = sig ((1 - e) * Ry / mix (.7, 3, v.diff)); const d dn = mx (0, y - y0), spread = 1 + dn / 78, X = x / spread; d sh = 0; for (int k = 0; k < 7; ++k) sh += gau (X - Rx * .82 * sin (k * 1.9 + .35 * sin (T * .5 + k)), mix (2.2, 9, v.diff)) * (.55 + .45 * sin (T * .8 + k * 2.4));
    return cuts (v, x, y, in * (m * after (v) * (.45 + .9 * pow (netc (x / 70 + .5, (y - y0) / 24 + .5, T, 4), 5)) + .8 * exp (-e * 2.4) * (.6 + .6 * flash (v))) + (1 - in) * m * after (v, dn / 120 * .3) * sh * .80 * exp (-dn / mix (24, 130, v.decay)) * sig ((y - y0) / 3) * sig ((Rx * 1.05 - abs (X)) / 4));
}
d mixA (const RV& v, d x, d y)       // the pool goes on all round the opening
{
    const d m = much (v), T = v.T, th = atan2 (y, x), w = mix (.4, 9, v.move) * (sin (th * 5 + T) * .5 + sin (th * 9 - 2 * T) * .35), R0 = mix (18, 66, v.size), r = hypot (x, y) + w * R0 / 45, in = sig ((R0 - r) / mix (1, 6, v.diff)), k = 1 + 1.6 * exp (-abs (r - R0) / 16); const d q = mix (7.5, 2.8, v.diff);
    return cuts (v, x, y, in * (m * after (v) * (.40 + .85 * pow (netc (x * k / 74 + .5, y * k / 74 + .5, T, 5), q)) + 1.25 * exp (-hypot (x - 5, y + 4) / (6 + 6 * R0 / 45)) * (.55 + .6 * flash (v))) + (1 - in) * m * after (v, mx (0, r - R0) / 120 * .34) * (.95 * pow (netc (x / (118 * (.7 + .3 * r / 60)) + .5, y / (118 * (.7 + .3 * r / 60)) + .5, -T, 5), q * .85) * exp (-mx (0, r - R0) / mix (22, 150, v.decay)) + .55 * exp (-mx (0, r - R0) / 5)));
}
d mixB (const RV& v, d x, d y)       // the pool bends round the light
{
    const d m = much (v), T = v.T, r = hypot (x, y * 1.05) + .01, th = atan2 (y, x) + (.5 + v.move) * .5 * sin (T * .4 + r / 46), R0 = mix (9, 40, v.size), u = th / TAU * 5, l = std::log (r / R0) * .85; const d n = pow (netc (u + .5, fr (l - T * .07), T * .7, 5), mix (6.5, 2.4, v.diff));
    return cuts (v, x, y, sig ((r - R0) / 2.5) * m * after (v, r / 130 * .34) * n * 1.05 * exp (-mx (0, r - R0) / mix (26, 190, v.decay)) + 1.5 * exp (-r / (R0 * .55)) * (.55 + .5 * flash (v)) + .5 * m * after (v) * gau (r - R0, 5));
}
d mixC (const RV& v, d x, d y)       // the opening's rays, cut by the net of the pool
{
    const d m = much (v), T = v.T, th = atan2 (y, x), R0 = mix (16, 60, v.size), r = hypot (x, y * 1.1) + mix (.4, 9, v.move) * sin (th * 5 + T) * .5, in = sig ((R0 - r) / mix (1, 6, v.diff)), ray = pow (.5 + .5 * sin (th * 17 + 3 * sin (th * 4 + T)), 2), n = pow (netc ((x + 123) / 104, (y + 69) / 104, T, 5), mix (6, 2.6, v.diff)); return cuts (v, x, y, in * (m * after (v) * (.35 + 1.0 * n) + 1.2 * exp (-hypot (x - 5, y + 4) / (6 + 6 * R0 / 45)) * (.55 + .6 * flash (v))) + (1 - in) * m * after (v, mx (0, r - R0) / 120 * .34) * mix (ray, .5, sm (v.diff)) * (.30 + 1.5 * n) * exp (-mx (0, r - R0) / mix (12, 110, v.decay)));
}
// ---- Space with star dust: the same net of light, and small stars in it. MIX more of them, FEEDBACK they leave copies behind, SIZE further apart and deeper, DIFFUSION soft instead of sharp, DEPTH and RATE sway them with the light,
// every hit runs through them from the middle outwards ----
void stars (const RV& v, int kind)
{
    // SIZE zooms out: what is there draws together and gets smaller, more and more comes in from the edges. kind 3: far out you begin to see that it is a galaxy
    const d m = much (v), T = v.T, base = mix (46, 215, v.size), wob = v.move * v.move * 30 + 1.5, zoom = 1.45 * pow (.215, v.size), soft = v.diff; const int n = (int) ((kind == 3 ? 2100 : 3000) * (.12 + .88 * v.mix)); int seen = 0;
    const d turn = T * (kind == 3 ? .035 : .010) , ct = cos (turn), st = sin (turn);
    for (int i = 0; i < n; ++i)
    {
        const d z = hs (i * 1.3 + 7), near_ = .35 + .65 * z * z, zz = zoom * (kind == 2 ? .80 + .55 * z : .94 + .12 * z); d wx, wy;
        if (kind == 3)
        {   // two arms, a bright middle, and loose stars everywhere
            const d q = hs (i + 3), h = hs (i + 11); if (i % 10 < 6) { const d R0 = 10 + 330 * pow (q, .75), th = 1.9 * log (R0 / 14) + (i & 1) * PI, off = (hs (i + 31) + hs (i + 37) + hs (i + 41) - 1.5) * (.16 * R0 + 12); wx = R0 * cos (th) - off * sin (th); wy = R0 * sin (th) + off * cos (th); } else if (i % 10 == 6) { const d R0 = 58 * q * h; wx = R0 * cos (TAU * hs (i + 5)); wy = R0 * sin (TAU * hs (i + 5)); if (hs (i + 61) > .35 + .65 * v.size) continue; } else { wx = (q - .5) * 860; wy = (h - .5) * 860; }
            const d a0 = wx * ct - wy * st, b0 = wx * st + wy * ct; wx = a0; wy = b0 * .62; const d tl = -.32, ca = cos (tl), sa = sin (tl); const d a1 = wx * ca - wy * sa; wy = wx * sa + wy * ca; wx = a1;
        }
        else { wx = (fr (hs (i) + T * .0012 * near_) - .5) * 860; wy = (fr (hs (i + 50) - T * .0008 * near_) - .5) * 482; }
        d x = wx * zz, y = wy * zz; if (abs (x) > 126 || abs (y) > 72) continue; ++seen;
        const d sz = pow (zoom, .45); d al = (.35 + .65 * near_) * mix (1, .82, v.size), r0 = (.34 + .85 * z * z * z * (.5 + hs (i + 9))) * sz;
        x += wob * .55 * sin (y / 34 + T * .9 + z * 2); y += wob * .40 * sin (x / 41 - T * .8 + z * 3); const d tw = .55 + .45 * sin (T * (1.1 + 2.2 * hs (i + 21)) + TAU * hs (i + 22)), far_ = hypot (x, y) / 130;
        d lit = .40; for (d a0 : v.age) { const d t = a0 - far_ * .28; if (t > 0) lit += 1.1 * exp (-t / (.18 + .55 * v.fb)); } if (v.freeze) lit = 1.2;
        if (kind == 1) { const d q = pow (netc ((x + 123) / base, (y + 69) / base, T * .8, 5), 2.2); al *= .06 + 1.8 * q; r0 *= .75 + .7 * q; }
        al = cuts (v, x, y, cl (al * tw * mn (lit, 1.5) * (.35 + .75 * m))); if (al < .02) continue; const int white = i % 5 != 0 ? 1 : 0;
        for (int c = 0; c < 3; ++c) { const d ga = c ? pow (v.fb * .8, c) * .55 : 1; if (ga < .05 || (c && r0 < .42)) break; const d k = 1 + .055 * c * (1 + v.pre), X = x * k, Y = y * k; if (r0 > .34) hal (X, Y, r0 * (2.6 + 3.4 * soft) + .6, al * ga * mix (.16, .34, soft), white); dt (X, Y, r0 * (.78 + .5 * soft), al * ga * (1 - .62 * soft), white); }
        if (z > .93 && al > .3 && soft < .7) { const d L0 = r0 * 4.5 * al * (1 - soft); ln (x - L0, y, x + L0, y, al * .5, .45, white); ln (x, y - L0, x, y + L0, al * .5, .45, white); }
    }
    juce::ignoreUnused (seen);
}
using Look = d (*) (const RV&, d, d); void draw (Look f, const RV& v) { field ([&] (d x, d y) { return f (v, x, y); }); }
juce::String pc (d x) { return juce::String (juce::roundToInt (x * 100)) + "%"; } juce::String hzs (d f) { return f < 1000 ? juce::String (juce::roundToInt (f)) + " Hz" : juce::String (f / 1000, 1) + " kHz"; }
struct Kk { const char* n; const char* say; d RV::* at; d lo, hi; juce::String (*t) (d); };
void tick (RV& v, d dt, d& clock, d every) { clock += dt; if (clock >= every) { clock -= every; for (int k = 3; k > 0; --k) v.age[k] = v.age[k - 1]; v.age[0] = clock; } for (int k = 0; k < 4; ++k) v.age[k] += k ? dt : 0; v.age[0] = clock; }
}
int rooms (const juce::File& out, const juce::String& what)
{
    auto size = [] (d x) { return pc (x); }; auto dec = [] (d x) { return juce::String (.2 * pow (100, x), 1) + " s"; }; auto pre = [] (d x) { return juce::String (juce::roundToInt (500 * x)) + " ms"; }; auto lo = [] (d x) { return x < .01 ? juce::String ("Off") : hzs (20 * pow (50, x)); }; auto hi = [] (d x) { return x > .99 ? juce::String ("Off") : hzs (1000 * pow (20, x)); }; auto rt = [] (d x) { return juce::String (.05 * pow (200, x), 2) + " Hz"; };
    if (what == "rooms-six")
    {   // the two pictures and their other versions, together through the same knobs
        const char* nm[] { "A   Deep pool", "B   Deep pool, falling into it", "C   Looking up from below", "D   Looking up from the side", "E   Mix: the pool all round the opening", "F   Mix: the pool bends round the light", "G   Mix: the rays cut by the pool" }; const Look f7[] { space, deep2, plate, look2, mixA, mixB, mixC };
        const Kk ks[] { { "Mix", "Mix: from nothing to all of it", &RV::mix, 0, 1, +size }, { "Size", "Size", &RV::size, .05, 1, +size }, { "Decay", "Decay: the light stays longer", &RV::decay, .05, 1, +dec }, { "Diffusion", "Diffusion: sharp to soft", &RV::diff, 0, 1, +size }, { "Movement", "Movement", &RV::move, 0, 1, +size } }; Frames f { out.getChildFile ("rooms_six") }; RV v; v.mix = .8; const RV rest = v; d ck = 0; const int per = 52;
        for (int k = 0; k < 5; ++k) for (int i = 0; i < per; ++i)
        {
            const d u = (d) i / per, e = u < .45 ? sm (u / .45) : u < .6 ? 1 : 1 - sm ((u - .6) / .4), io = mn (sm (cl (i / 7.0)), sm (cl ((per - i) / 7.0))); for (auto& q : ks) v.*(q.at) = rest.*(q.at); v.*(ks[k].at) = mix (rest.*(ks[k].at), mix (ks[k].lo, ks[k].hi, e), io); tick (v, .04, ck, 1.04); v.T += (.4 + 3.2 * v.move * v.move) * .04; if (i & 1) continue; fine = 186;
            auto im = canvas (1200, 800, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); for (int q = 0; q < 7; ++q) { const float x = 10 + (q % 3) * 397.0f, y = 10 + (q / 3) * 264.0f; inBox (g, R (x, y, 386, 216), cC, [&] { draw (f7[q], v); }); word (g, nm[q], R (x + 6, y + 220, 370, 26), bf (16, true), W (.94)); }
            for (int q = 0; q < 5; ++q) knob (g, 480 + q * 140, 636, 22, ks[q].n, ks[q].t (v.*(ks[q].at)), v.*(ks[q].at), cC, q == k); word (g, ks[k].say, R (420, 722, 760, 26), bf (16, true), lit (cC), M); f.add (im);
        }
        return 0;
    }
    if (what == "rooms-stars")
    {
        Frames f { out.getChildFile ("rooms_stars") }; const char* nm[] { "1   Star dust in the light", "2   Stars along the threads", "3   A galaxy, far out" }; const std::vector<Kk> ks { { "Size", "Size: you zoom out, more and more stars come in", &RV::size, 0, 1, +size }, { "Mix", "Mix: more light, more stars", &RV::mix, 0, 1, +size }, { "Feedback", "Feedback: more repeats, the stars leave copies", &RV::fb, 0, 1, +size }, { "Pre-delay", "Pre-delay: the time between the repeats", &RV::pre, 0, 1, +pre }, { "Diffusion", "Diffusion: light and stars go soft", &RV::diff, 0, 1, +size }, { "Depth", "Depth: how far everything sways", &RV::move, 0, 1, +size }, { "Rate", "Rate: how fast", &RV::rate, .05, 1, +rt } };
        RV v; v.size = .4; v.pre = .3; v.move = .3; v.mix = .75; const RV rest = v; d ck = 0; for (int k = 0; k < (int) ks.size(); ++k) for (int i = 0, per = k == 0 ? 150 : 34; i < per; ++i)
        {
            const d u = (d) i / per, e = u < .42 ? sm (u / .42) : u < .62 ? 1 : 1 - sm ((u - .62) / .38), io = mn (sm (cl (i / 7.0)), sm (cl ((per - i) / 7.0))); for (auto& q : ks) v.*(q.at) = rest.*(q.at); v.*(ks[(size_t) k].at) = mix (rest.*(ks[(size_t) k].at), mix (ks[(size_t) k].lo, ks[(size_t) k].hi, e), io); tick (v, .04, ck, 1.0); v.T += (.15 + 4.5 * v.rate * v.rate) * .04; if (i & 1) continue; fine = 186;
            auto im = canvas (1100, 690, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); for (int q = 0; q < 3; ++q) { const float x = 10 + (q % 2) * 546.0f, y = 10 + (q / 2) * 338.0f; inBox (g, R (x, y, 534, 300), cC, [&] { RV w = v; w.mix *= .80; draw (space, w); stars (v, q == 2 ? 3 : q); }); word (g, nm[q], R (x + 6, y + 303, 370, 26), bf (16, true), W (.94)); } word (g, ks[(size_t) k].say, R (572, 352, 510, 28), bf (17, true), lit (cC)); for (int q = 0; q < (int) ks.size(); ++q) knob (g, 632 + (q % 4) * 128, 452 + (q / 4) * 130, 21, ks[(size_t) q].n, ks[(size_t) q].t (v.*(ks[(size_t) q].at)), v.*(ks[(size_t) q].at), cC, q == k); f.add (im);
        }
        return 0;
    }
    if (what == "rooms-far")
    {   // Size all the way and back, then the other knobs from the side
        Frames f { out.getChildFile ("rooms_far") }; RV v; v.mix = .8; v.size = .12; d ck = 0; struct Leg { const char* say; d RV::* at; d from, to, back; int n; }; const Leg legs[] { { "Size: the opening grows ...", &RV::size, .12, 1, 1, 150 }, { "Decay, seen from the side", &RV::decay, .45, 1, .45, 60 }, { "Diffusion, seen from the side", &RV::diff, .4, 1, .4, 60 }, { "Movement, seen from the side", &RV::move, .35, 1, .35, 60 }, { "Size down: back underneath it", &RV::size, 1, .12, .12, 110 } }; const Kk ks[] { { "Mix", "", &RV::mix, 0, 1, +size }, { "Decay", "", &RV::decay, 0, 1, +dec }, { "Size", "", &RV::size, 0, 1, +size }, { "Pre-delay", "", &RV::pre, 0, 1, +pre }, { "Diffusion", "", &RV::diff, 0, 1, +size }, { "Movement", "", &RV::move, 0, 1, +size } };
        for (auto& l : legs) for (int i = 0; i < l.n; ++i)
        {
            const d u = (d) i / l.n; const bool there = l.to == l.back; v.*(l.at) = there ? mix (l.from, l.to, sm (cl (u / .86))) : u < .5 ? mix (l.from, l.to, sm (u / .42)) : mix (l.to, l.back, sm ((u - .58) / .4)); tick (v, .04, ck, 1.2); v.T += (.4 + 3.2 * v.move * v.move) * .04; if (i & 1) continue;
            const d c = stepBack (v.size); const juce::String say = l.at == &RV::size && there && l.to > .5 ? (c < .02 ? juce::String ("Size: the opening grows") : c < .98 ? juce::String ("Size past half: you are pushed back, to the side") : juce::String ("Size at the top: you see it from the side")) : juce::String (l.say);
            auto im = canvas (1200, 460, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); inBox (g, R (12, 12, 760, 426), cC, [&] { draw (plateFar, v); }); word (g, "Plate", R (806, 14, 200, 40), hf (28), lit (cC)); word (g, say, R (806, 54, 390, 24), bf (14, true), W (.92)); for (int q = 0; q < 6; ++q) knob (g, 860 + (q % 3) * 128, 160 + (q / 3) * 140, ks[q].at == l.at ? 24 : 19, ks[q].n, ks[q].t (v.*(ks[q].at)), v.*(ks[q].at), cC, ks[q].at == l.at); f.add (im);
        }
        return 0;
    }
    struct Film { const char* id; const char* title; Look f; std::vector<Kk> ks; }; const Kk mixK { "Mix", "Mix: 0 is only the source, 100 the whole space", &RV::mix, 0, 1, +size }, preK { "Pre-delay", "Pre-delay: the flash first, its light later", &RV::pre, 0, 1, +pre }, loK { "Low cut", "Low cut: it goes dark from the bottom", &RV::lo, 0, .85, +lo }, hiK { "High cut", "High cut: it goes dark from the top, and loses its shine", &RV::hi, 1, .1, +hi };
    const std::vector<Film> films {
        { "room", "Room", room, { mixK, { "Decay", "Decay: the light runs further, and stays", &RV::decay, .05, 1, +dec }, { "Size", "Size: the far wall moves away", &RV::size, .05, 1, +size }, preK, { "Diffusion", "Diffusion: rays turn into soft light", &RV::diff, 0, 1, +size }, { "Movement", "Movement: ripples on the floor", &RV::move, 0, 1, +size }, loK, hiK } },
        { "hall", "Hall", hall, { mixK, { "Decay", "Decay: the light reaches further, and stays", &RV::decay, .05, 1, +dec }, { "Size", "Size: more columns, the candle further away", &RV::size, .02, 1, +size }, preK, { "Diffusion", "Diffusion: sharp columns turn soft", &RV::diff, 0, 1, +size }, { "Movement", "Movement: the flame flickers", &RV::move, 0, 1, +size }, loK, hiK } },
        { "plate", "Plate", plate, { mixK, { "Decay", "Decay: longer rays, and they stay", &RV::decay, .05, 1, +dec }, { "Size", "Size: the opening grows", &RV::size, .05, 1, +size }, preK, { "Diffusion", "Diffusion: the rays melt into a glow", &RV::diff, 0, 1, +size }, { "Movement", "Movement: the water moves", &RV::move, 0, 1, +size }, loK, hiK } },
        { "space", "Space", space, { mixK, { "Feedback", "Feedback: more repeats, each softer and wider", &RV::fb, 0, 1, +size }, { "Size", "Size: a small net or a huge one", &RV::size, 0, 1, +size }, { "Pre-delay", "Pre-delay: the time between the repeats", &RV::pre, 0, 1, +pre }, { "Diffusion", "Diffusion: threads of light melt together", &RV::diff, 0, 1, +size }, { "Depth", "Depth: how far it bends", &RV::move, 0, 1, +size }, { "Rate", "Rate: how fast it bends", &RV::rate, .05, 1, +rt }, loK, hiK } } };
    for (auto& fm : films) if (what == juce::String ("rooms-") + fm.id)
    {
        Frames f { out.getChildFile ("rooms_" + juce::String (fm.id)) }; RV v; if (juce::String (fm.id) == "space") { v.size = .4; v.pre = .35; v.move = .3; } if (juce::String (fm.id) == "hall") v.size = .35; const RV rest = v; d ck = 0; const int per = 50, nk = (int) fm.ks.size(); const bool sp = juce::String (fm.id) == "space";
        for (int k = 0; k <= nk; ++k) for (int i = 0; i < per; ++i)
        {
            const bool fz = k == nk; if (fz && sp) break; const d u = (d) i / per, e = u < .42 ? sm (u / .42) : u < .62 ? 1 : 1 - sm ((u - .62) / .38), io = mn (sm (cl (i / 7.0)), sm (cl ((per - i) / 7.0))); for (auto& q : fm.ks) v.*(q.at) = rest.*(q.at); if (! fz) v.*(fm.ks[(size_t) k].at) = mix (rest.*(fm.ks[(size_t) k].at), mix (fm.ks[(size_t) k].lo, fm.ks[(size_t) k].hi, e), io); v.freeze = fz && i > 8 && i < 44;
            if (k == 3) v.decay = sp ? v.decay : .30; tick (v, .04, ck, 1.0); if (! v.freeze) v.T += (sp ? .15 + 4.5 * v.rate * v.rate : .4 + 3.2 * v.move * v.move) * .04; if (i & 1) continue;
            auto im = canvas (1200, 460, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); inBox (g, R (12, 12, 760, 426), cC, [&] { draw (fm.f, v); }); word (g, fm.title, R (806, 14, 200, 40), hf (28), lit (cC)); { const float al = (float) exp (-v.age[0] / .16); g.setColour (W (.18 + .82 * al)); g.fillEllipse (R (9, 9).withCentre (pt (1170, 35))); word (g, "Hit", R (1100, 24, 58, 22), bf (13), W (.35 + .6 * al), Rt); }
            const juce::String say = fz ? "Freeze: everything stands still" : fm.ks[(size_t) k].say; word (g, say, R (806, 54, 390, 24), bf (14, true), W (.92)); for (int q = 0; q < nk; ++q) knob (g, 860 + (q % 3) * 128, 144 + (q / 3) * 122, 19, fm.ks[(size_t) q].n, fm.ks[(size_t) q].t (v.*(fm.ks[(size_t) q].at)), v.*(fm.ks[(size_t) q].at), cC, q == k); if (! sp) word (g, "Freeze", R (1066, 376, 100, 24), bf (15, true), v.freeze ? lit (cC) : W (.5), M); f.add (im);
        }
        return 0;
    }
    return 0;
}
}
