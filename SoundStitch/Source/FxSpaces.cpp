#include "FxSpaces.h"
#include "FxKit.h"
// V13: the Convolve's pictures (his picks, 25 Dec): Spring 140 (a plate's reflection on the wall, plucked by every note), Plate 190 (a sheet of steel over water; SIZE pulls the eye back until it hangs there), Metal 171 (inside a steel pipe),
// Cabs 221 (four speakers; SIZE stacks more of them out into a wall), Weird 227 (a kaleidoscope in a patch of light; DECAY lets its arms grow over the wall). The Room is the pool in FxLive.cpp.
// All of them read the knobs the same way: DECAY how far light and waves get, MIX how bright, TONE grey to full colour, DAMP polished to matt, ATTACK how the light swells, PRE-DELAY the answer comes later, GAIN how far things move
namespace ss::ui::live::spaces
{
namespace
{
using d = float; constexpr float PI = 3.14159265f, TAU = 6.28318531f; using std::floor; using std::abs; using std::hypot;
inline float sin (float x) { x = x * .159154943f; x -= floor (x + .5f); const float y = 8.0f * x - 16.0f * x * abs (x); return .225f * (y * abs (y) - y) + y; }
inline float cos (float x) { return sin (x + 1.57079633f); }
inline float exp (float x) { return std::exp (x); }  inline float pow (float x, float y) { return std::pow (x, y); }  inline float atan2 (float y, float x) { return std::atan2 (y, x); }  inline float sqrt (float x) { return std::sqrt (x); }
inline float mix (float x, float y, float t_) { return x + (y - x) * t_; }  inline float mx (float x, float y) { return x > y ? x : y; }  inline float mn (float x, float y) { return x < y ? x : y; }
inline float cl (float x, float lo = 0, float hi = 1) { return x < lo ? lo : x > hi ? hi : x; }  inline float fr (float x) { return x - floor (x); }  inline float sm (float x) { x = cl (x); return x * x * (3 - 2 * x); }
inline float hs (float n) { const int q = juce::roundToInt (n * 64.0f); juce::uint32 h = (juce::uint32) q * 374761393u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (float) (h & 0xffffff) / 16777216.0f; }
inline float cell (int x, int y) { juce::uint32 h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (float) (h & 0xffffff) / 16777216.0f; }
inline d nz (d x, d y) { const d ix = floor (x), iy = floor (y), u = sm (x - ix), v = sm (y - iy); const int a = (int) ix, b = (int) iy; return mix (mix (cell (a, b), cell (a + 1, b), u), mix (cell (a, b + 1), cell (a + 1, b + 1), u), v); }
Values K; d t = 0; int pxW = 234, hits = 0; d wideX = 1; const double* ages = nullptr;
d sq (d v) { return v * v; }
d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
d fb (d x, d y) { return .56f * nz (x, y) + .29f * nz (x * 2.03f + 7, y * 2.03f + 3) + .15f * nz (x * 4.1f + 1, y * 4.1f + 9); }
// one value for every point of the box. (An RGB picture is kept as ARGB on the Mac, so it is an ARGB one from the start, every point solid: V13 as it first came out had pink, torn pictures there)
template <class Fn> void pix (Fn f)
{
    const int nx = pxW, ny = juce::roundToInt ((float) nx * 138.0f / (246.0f * wideX)); juce::Image im (juce::Image::ARGB, nx, ny, true);
    {
        juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); const auto dark = ss::ui::display(); const float r0 = dark.getFloatRed(), g0 = dark.getFloatGreen(), b0 = dark.getFloatBlue(), r1 = col.getFloatRed(), g1 = col.getFloatGreen(), b1 = col.getFloatBlue(); const float w = wideX, up1 = (float) ::ss::ui::live::shine;
        together ([&] (int o, int of) { for (int j = o; j < ny; j += of) { auto* px = (juce::PixelARGB*) b.getLinePointer (j); for (int i = 0; i < nx; ++i) { const float v = cl (up1 * f ((-124 + 248 * ((float) i + .5f) / (float) nx) * w, -69 + 138 * ((float) j + .5f) / (float) ny), 0, 2), k = cl (v), u = cl (v - 1) * .92f; auto one = [&] (float lo, float hi) { const float c = lo + (hi - lo) * k; return (juce::uint8) (255 * (c + (1 - c) * u) + .5f); }; px[i].setARGB (255, one (r0, r1), one (g0, g1), one (b0, b1)); } } });
    }
    juce::Graphics::ScopedSaveState k (*G); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->setOpacity (1); G->drawImage (im, juce::Rectangle<float> (-124 * wideX, -69, 248 * wideX, 138));
}
const d FLOOR = 22;
d beam (d x, d y, d w = 40) { const d h = (y + 69) / 138, ww = w * (.62f + .5f * h), q = x / ww; const d e = sqrt (mx (0, 1 - q * q)); return e * (.55f + .45f * sin (q * 8 + 1.4f * sin (t * .3f) + 2 * nz (q * 4 + t * .08f, 3))) * (.20f + .08f * h) + .07f * exp (-q * q * .8f); }
d room (d x, d y, d lit = 1) { d v = .02f + lit * beam (x, y); if (y > FLOOR) { const d z = (y - FLOOR) / (69 - FLOOR); v = .025f + lit * (.30f * gau (x, 50 + 26 * z) * gau (z - .42f, .55f) * (.75f + .5f * fb (x / 26 / (.4f + z) + t * .05f, z * 5 - t * .06f)) + .25f * beam (x, y)); } else v += lit * .035f * gau (x, 90) * (1 - (y + 69) / 220); return v; }
d big (d lo, d hi) { return mix (lo, hi, K.size); } d bright() { return mix (.07f, 1.62f, pow (K.mix, .85f)); } d amp() { return mix (.12f, 1.9f, K.gain); } d far (d lo, d hi) { return mix (lo, hi, K.decay); }
// every note sends light in. lag: how much later it gets here
template <class Fn> d notes (d lag, Fn f) { d s = 0; for (int i = 0; i < 4; ++i) { const d q = (d) ages[i] - K.pre * 1.1f - lag; if (q > 0 && q < 8) s += f (q); } return s; }
d hit (d lag = 0) { return mn (1.35f, notes (lag, [] (d q) { return (1 - exp (-q / (.03f + 1.1f * K.attack))) * exp (-q / (.35f + 1.5f * K.decay)); })); }
d flash() { return exp (-(d) ages[0] / .16f); }
d lit (d lag = 0) { return bright() * (.62f + .62f * hit (lag)); }
d shine (d q, d n = 6) { const d e = mix (n * 1.7f, 1.15f, pow (K.damp, .7f)); return pow (.5f + .5f * sin (q), e) * mix (1, .55f, K.damp); }
d strips (d q) { return .85f * shine (q) + .30f * shine (q * .5f + 1.3f, 3); }
d bend (d x, d y) { return sin (x * .031f + t * .55f) * cos (y * .040f - t * .35f) + .55f * sin (x * .058f - y * .036f + t * .8f) + .32f * sin (x * .105f + y * .062f - t * 1.15f); }
d net (d x, d y, d q0) { const d px = fr (x) * TAU - 250, py = fr (y) * TAU - 250; d i = px, j = py, c = 1; static const d ph[] { 0, 1.9f, 4.1f, 2.6f, 5.3f }; for (int k = 0; k < 5; ++k) { const d q = q0 * (k % 2 ? 1 : -1) + ph[k]; const d ni = px + cos (q - i) + sin (q + j), nj = py + sin (q - j) + cos (q + i); i = ni; j = nj; c += 1 / hypot (px / (sin (i + q) / .005f), py / (cos (j + q) / .005f)); } c = abs (1.17f - pow (c / 5, 1.4f)); return pow (c, mix (8.5f, 3.2f, K.damp)) * mix (1, .7f, K.damp); }
d steel (d X, d Y, d a1 = 1) { const d h = 1.4f, A = amp() * a1; const d nx_ = A * (bend (X + h, Y) - bend (X - h, Y)) / (2 * h), ny_ = A * (bend (X, Y + h) - bend (X, Y - h)) / (2 * h); return .08f + .66f * strips (X * .020f + nx_ * 26 + ny_ * 13 + 1.0f) * mix (.78f + .22f * nz (X * .12f, Y * 2.6f), 1, K.damp * .5f); }
d thrown (d x, d q, d xc, d w, d seed = 0, d lean = 0) { const d A = amp(), X = x - xc - lean * q * 70, sx = X / (1 + .55f * q) + 9 * A * bend (X * .5f + seed, q * 98 + t * 4); const d c = pow (.5f + .5f * sin (sx * .17f + seed + 2.2f * nz (sx * .05f + t * .12f, q * 1.3f + seed) * PI), mix (8, 2.0f, K.damp)), c2 = pow (nz (sx * .11f - t * .1f + seed, q * 2.2f + t * .06f), mix (4, 1.8f, K.damp)); return (.62f * c + .55f * c2) * mix (1, .62f, K.damp) * gau (X, w * (1 + .3f * q)) * exp (-q * mix (6.0f, .05f, pow (K.decay, .5f))) * lit (q * .5f) * 1.1f; }
d edgeOf (d x, d y, d y0, d w) { return (.45f + .55f * flash()) * bright() * gau (y - y0, 1.2f) * sm ((w - abs (x)) / 8); }
d boing (d w, d fade = .9f, d lag = 0) { return amp() * notes (lag, [w, fade] (d q) { return (1 - exp (-q / (.02f + .4f * K.attack))) * exp (-q / far (.25f * fade, 2.0f * fade)) * cos (w * q); }); }
d push_ (d lag = 0) { return amp() * (.12f * sin (t * 1.1f + lag * 5) + .85f * notes (lag, [] (d q) { return exp (-q / far (.15f, .9f)) * cos (q * 13); })); }
d soft() { return mix (2.2f, 13, K.damp); }
// ---- Spring: every note plucks the edge of the plate, and its light on the wall swings with it ----
void spring()
{
    const d w = big (46, 108), b1 = boing (6.2f, 1.1f), b2 = boing (13.5f, .7f), b3 = boing (4.3f, 1.4f); auto lift = [=] (d x) { const d u = (x + w) / (2 * w); return u < 0 || u > 1 ? 0.0f : 5.0f * (b1 * sin (PI * u) + .55f * b2 * sin (2 * PI * u + .3f)); };
    pix ([=] (d x, d y) { const d y0 = 40 - lift (x) * .8f; if (y < y0) { const d q = (y0 - y) / 109; const d sway = 26 * b3 * sin (PI * mn (1, q * 1.1f)) + 13 * b1 * sin (2.6f * PI * q) + 8 * b2 * sin (4.4f * PI * q); return .025f + thrown (x - sway * (1 - .25f * q), q * (1 - .30f * b3), 0, w * .84f * (1 + .16f * b1)) * (1 - .75f * exp (-(y0 - y) / 6)); } const d z = (y - y0) / 29; return .03f + edgeOf (x, y, y0 + 2, w) + (abs (x) < w + 12 * z ? bright() * (.10f + .42f * strips (x * .03f + 1.8f * amp() * bend (x, y) + 1.6f * b1 + t * .2f)) * (1 - .5f * z) : 0); });
}
// ---- Plate: flat over the water, close; SIZE pulls the eye back and the sheet swings down until it hangs there ----
void plate()
{
    const d s = sm ((K.size - .18f) / .80f), a1 = mix (.10f, PI / 2, sm (s)) + .035f * amp() * sin (t * .5f) * mix (.4f, 1, s), Ty = mix (-.33f, -1.02f, s), Tz = mix (.60f, 2.30f, pow (s, .85f)), Ln = 1.18f, Wd = 1.22f, h = .56f, WALLZ = 4.4f; const d sa = sin (a1), ca = cos (a1), A = amp(), F_ = 124;
    auto face = [=] (d u, d v) { const d e = mn (Wd - abs (u), mn (v, Ln - v)) * 66; const d st = steel (u * 64 + 78, v * 62), wt = mn (1.1f, net (u * .55f + .5f + .012f * A * bend (u * 60, v * 60), v * .85f + .5f, t * .38f)); return lit (.15f) * (st * mix (.45f, 1.05f, s) + .85f * wt * mix (1.0f, .32f, s) * mix (.6f, 1.15f, K.decay)) + .5f * bright() * gau (e, .9f); };
    auto sheet = [=] (d dx, d dy, d& v0) { const d den = sa - dy * ca; if (abs (den) < 1e-6) return false; const d v = (dy * Tz - Ty) / den, z = Tz + v * ca, u = dx * z; if (z <= .02f || v < 0 || v > Ln || abs (u) > Wd) return false; v0 = face (u, v); return true; };
    auto mirrored = [=] (d dx, d dy, d& v0) { const d den = sa + dy * ca; if (abs (den) < 1e-6) return false; const d v = (2 * h - dy * Tz - Ty) / den, z = Tz + v * ca, u = dx * z; if (z <= .02f || v < 0 || v > Ln || abs (u) > Wd) return false; const d e = mn (Wd - abs (u), mn (v, Ln - v)); v0 = lit (.25f) * (steel (u * 64 + 78, v * 62) * mix (.6f, 1, s) + .7f * mn (1.1f, net (u * .55f + .5f, v * .85f + .5f, t * .38f)) * mix (1, .3f, s)) * sm (e * 9); return true; };
    pix ([=] (d x, d y)
    {
        const d dx = x / F_, dy = y / F_; d v = 0; if (sheet (dx, dy, v)) return v; const d zw = dy > 0 ? h / dy : 99;
        if (zw > WALLZ) return .02f + bright() * (.95f * beam (x, y, mix (62, 34, s)) + .03f * gau (x, 90)) + (dy > 0 ? 0 : 0);
        const d X = dx * zw, rp = A * (.5f * sin (X * 7 + 2.4f * sin (zw * 2.6f + t * .5f) + t * .9f) + .6f * sin (zw * 9 - t * 1.5f + X) + .4f * sin (X * 13 - t * 1.3f + zw * 5)), k = 1 / (1 + zw * .5f); d m = .02f; const d dx2 = dx + .030f * rp * sin (y * .9f + t) * (1.2f - k), dy2 = dy + .020f * rp * k; if (mirrored (dx2, dy2, v)) m += v * mix (.25f, 1.0f, K.decay); else m += .45f * bright() * beam (x + 5 * rp, -y * .8f, 44);
        m += bright() * .42f * mn (1.1f, net (X * .42f + .5f, zw * .42f, t * .38f)) * exp (-sq (X / 1.7f)) * exp (-mx (0, zw - 1.2f) * .45f) * mix (1, .55f, s); const d r = hypot (X, zw - (Tz + .5f * Ln * ca)); m += .45f * bright() * notes (0, [r] (d q) { const d f = r - .62f * q; if (abs (f) > .22f + .2f * q) return 0.0f; return exp (-sq (f / (.06f + .07f * q))) * sq (cl (.5f + .5f * sin (f * 46))) * exp (-q / far (.5f, 2.0f)); }); return m + .22f * bright() * gau ((zw - WALLZ) * 14, 1) * gau (x, 80);
    });
    if (s > .10f) for (int k = -1; k <= 1; k += 2) { const d x = k * .84f * Wd / Tz * F_, y = Ty / Tz * F_; ln (x, -72, x, y, sm ((s - .1f) / .25f) * (.15f + .3f * bright()), .7f); }
}
// ---- Metal: inside a steel pipe; the light of every note runs down it ----
struct Tun { d bx = 0, by = 0, breathe = 0, twist = 0; bool square = false; };
const int STEPS = 220; const d ZEND = 12; d tabX[STEPS + 1], tabY[STEPS + 1], tabR[STEPS + 1], tabZ[STEPS + 1]; void look (const Tun& T) { const d K0 = big (34, 74), wob = amp(); for (int i = 0; i <= STEPS; ++i) { const d z = .22f * pow (ZEND / .22f, i / (d) STEPS); tabZ[i] = z; tabX[i] = 6 * wob * sin (t * .25f + z * .30f) + T.bx * z * z; tabY[i] = 3.6f * wob * cos (t * .2f + z * .24f) + T.by * z * z; tabR[i] = K0 / z * (1 + T.breathe * wob * sin (z * 2.0f - t * 1.4f)); } }
bool where (d x, d y, const Tun& T, d& r, d& th, d& z, d& dx, d& dy)
{
    auto off = [&] (d f) { const int i = (int) mn (f, STEPS - 1.0f); const d u = f - i; dx = x - mix (tabX[i], tabX[i + 1], u); dy = (y - mix (tabY[i], tabY[i + 1], u)) * 1.10f; r = T.square ? mx (abs (dx) * .78f, abs (dy) * 1.25f) : hypot (dx, dy); return r - mix (tabR[i], tabR[i + 1], u); };
    d a1 = 0, b1 = STEPS; if (off (0) >= 0) b1 = 0; else { bool found = false; for (d f = 10; f <= STEPS; f += 10) if (off (f) >= 0) { a1 = f - 10; b1 = f; found = true; break; } if (! found) { off (STEPS); z = ZEND; th = atan2 (dy, dx); return false; } } for (int k = 0; k < 9; ++k) { const d m = (a1 + b1) / 2; if (off (m) >= 0) b1 = m; else a1 = m; } off (b1); const int i = (int) mn (b1, STEPS - 1.0f); z = mix (tabZ[i], tabZ[i + 1], b1 - i); th = atan2 (dy, dx) + T.twist * z; return true;
}
d runs (d z) { const d v = notes (0, [z] (d q) { const d zp = .5f + 3.6f * q; if (abs (z - zp) > .4f + .4f * zp) return 0.0f; return 1.3f * gau (z - zp, .16f + .16f * zp) * exp (-q / far (.5f, 2.4f)) * (1 - exp (-q / (.03f + .8f * K.attack))); }), s = 9 * (1 - fr (t * .10f)) + .3f; return v + .45f * gau (z - s, .12f + .10f * s) * mix (.5f, 1, K.decay); }
d walls (d th, d z) { return .60f * shine (th * 3 + .6f * amp() * sin (z + t * .3f), 5) + .38f * shine (th * 7 + 1.7f, 9); }
d depth (d z) { return exp (-mx (0, z - 1) * mix (1.1f, .06f, pow (K.decay, .5f))); }
template <class Fn> void pipe (const Tun& T, Fn f, d endGlow = 1, bool waterEnd = false) { look (T); pix ([=] (d x, d y) { d r, th, z, dx, dy; const bool wall = where (x, y, T, r, th, z, dx, dy); const d rx = hypot (x - tabX[STEPS], (y - tabY[STEPS]) * 1.1f); const d near = T.bx != 0 ? 0 : 1, spill = near * endGlow * (.62f * exp (-rx / 5.5f) + .26f * exp (-rx / 20)) * (.8f + .5f * flash()); if (! wall) return .03f + bright() * (endGlow * (waterEnd ? .30f + .8f * mn (1.2f, net (x * .05f + .5f, y * .05f, t * .6f)) : .62f) * (.85f + .4f * flash()) + spill); return .025f + bright() * (f (th, z, dx, dy, r) + spill); }); }
d seams (d z, d w = .03f, d every = .75f) { return gau (fr (z * every + .5f) - .5f, w); }
void metal() { pipe ({}, [] (d th, d z, d, d, d) { const d w = walls (th, z), br = mix (.66f + .5f * nz (z * 26, 3 + 1.5f * sin (th)), 1, K.damp); return (.07f + .62f * w) * br * depth (z) + .40f * runs (z) * (.3f + .7f * w) * br + (.50f * seams (z, .014f) - .20f * seams (z + .03f, .02f)) * depth (z); }); }
// ---- Cabs: four speakers in a cabinet. SIZE: the next ones slide out from behind it, to the side and on top, while the eye walks to the end of the row ----
d runLike (d th, d turn) { const d q = abs (fr ((th - turn) / TAU + .5f) - .5f); return gau (q, .09f); }
d coneFace (d X, d Y, d push, d turn)
{
    const d r = hypot (X, Y); if (r > 1) return 0; const d th = atan2 (Y, X), sun = cos (th - (-2.2f)); if (r > .965f) return .10f + .30f * cl (.5f + .5f * sun);
    if (r > .84f) { const d u = (r - .84f) / .125f, c = cos (PI * u); return .05f + .50f * pow (cl (.5f + .5f * sun * -c), mix (2.6f, 1.2f, K.damp)) + .10f * runLike (th, turn); }
    const d cap = .30f * (1 + .10f * push); if (r > cap) { const d u = (r - cap) / (.84f - cap); return .05f + (.10f + .46f * pow (cl (.5f - .5f * sun), mix (2.4f, 1.1f, K.damp))) * (.55f + .45f * u) * (1 + .5f * push * (1 - u)) + .05f * sin (r * 90) * (1 - K.damp) + .20f * runLike (th, turn) * u; }
    const d nx_ = X / cap, ny_ = Y / cap, dome = sqrt (mx (0, 1 - sq (r / cap))); return .07f + .30f * cl (.5f + .5f * sun) * (1 - dome * .4f) + .85f * exp (-(sq (nx_ + .34f) + sq (ny_ + .40f)) / mix (.05f, .24f, K.damp)) * (1 + .4f * push);
}
d box (d x, d y, d w, d h, d rad) { const d qx = abs (x) - w + rad, qy = abs (y) - h + rad; return -(hypot (mx (qx, 0), mx (qy, 0)) + mn (mx (qx, qy), 0) - rad); }
d weave (d x, d y) { return .62f + .38f * sin (x * 2.6f) * sin (y * 2.6f); }
d cabFace (d u, d v, d lag, d id, d far_)     // u, v: -.5f .. .5f over the front of one cabinet
{
    const d X = u * 104, Y = v * 104, e = box (X, Y, 52, 52, 5); if (e <= 0) return -1; d w = .035f + .10f * bright() * cl (.6f - Y * .008f); if (e < 4) w += .24f * bright() * gau (e - 3.2f, .8f + far_); if (e > 5) { for (int k = 0; k < 4; ++k) { const d cx = (k % 2 ? 1 : -1) * 22.8f, cy = (k / 2 ? 1 : -1) * 22.8f, grown = mix (15.5f, 23.4f, sm (K.gain)) * (1 + .035f * push_ (lag + .05f * k)), a1 = (X - cx) / grown, b1 = (Y - cy) / grown; if (a1 * a1 + b1 * b1 < 1) w = .03f + 1.02f * lit (lag + .03f * k) * coneFace (a1, b1, push_ (lag + .05f * k), t * .5f + k + id * 1.7f); } w *= 1.18f * mix (weave (X * 1.4f, Y * 1.4f), 1, cl (.45f + far_ * 2.4f + 1.3f * sm (cl ((K.size - .30f) / .4f)))); } return w + .34f * bright() * gau (e, .7f + far_);
}
void cabs()
{
    const d s = sm (cl ((K.size - .14f) / .84f)), s1 = sm (cl (s * 1.5f)), s2 = sm (cl ((s - .14f) / .80f)), reach = 26 * pow (s, 2.1f), gap = 1.035f, rise = 1.035f * sm (cl ((s - .34f) / .42f)), yaw = 1.02f * s2, away = 1.9f * sm (K.decay) * mix (1, .62f, s2), D_ = mix (1.72f, .92f, s2) + away, cu = mix (0, -.62f, s2) - .55f * away * s2, cv = mix (-.02f, -.42f, s2) - .10f * away + .01f * sin (t * .4f), F_ = 124 * 1.35f; const d ca = cos (yaw), sa = sin (yaw); const int nc = 26;
    auto hitCab = [=] (d U, d V, d far_) { for (int j = 0; j < 2; ++j) for (int i = 0; i < nc; ++i) { if (reach < .004f && i > 0) break; if (i > reach + 1) break; if (rise < .002f && j > 0) break; const d u = U - mn (i, reach) * gap, v = V + j * rise; if (abs (u) < .5f && abs (v) < .5f) { const d r = cabFace (u, v, .055f * i + .04f * j, i + 7 * j, far_); if (r >= 0) return r * (1 - .20f * j * (1 - s1)); } } return -1.0f; };
    pix ([=] (d x, d y)
    {
        const d rx = x / F_, ry = y / F_, dx = ca * rx + sa, dz = -sa * rx + ca, tp = dz > .02f ? D_ / dz : 99, tf = ry > 0 ? (.5f - cv) / ry : 99, far_ = cl ((tp - 2.6f) / 9); d v = .02f + (1 - s2) * (room (x, mn (y, FLOOR - .1f), .65f * bright()) - .02f) * (tf > tp ? 1 : .5f); const d fade_ = exp (-mx (0, tp - 1.3f) * .13f);
        if (tp < tf) { const d r = hitCab (cu + dx * tp, cv + ry * tp, far_); if (r >= 0) return mix (.02f, r, mix (1, fade_, s2)); return v + .10f * bright() * s2 * exp (-mx (0, -(cv + ry * tp) - 1.55f) * 2.2f) * fade_ * (cu + dx * tp > -.6f ? 1 : 0); }
        // the floor in front: it shows the row again, and the light of the speakers lies on it
        const d U = cu + dx * tf, Zf = D_ - dz * tf; d m = .02f + .26f * bright() * exp (-mx (0, Zf) * mix (5.0f, 3.0f, s2)) * (U > .56f + reach * gap ? exp (-(U - .56f - reach * gap) * 5) : U > -.56f ? 1 : exp (-(-.56f - U) * 5)) * (.55f + mix (.2f, 1.1f, K.gain) * hit (.05f * mx (0, U))) * exp (-mx (0, tf - 1.3f) * .13f); if (tp < 90) { const d mr = hitCab (cu + dx * tp, 1 - (cv + ry * tp), far_ + .15f); if (mr >= 0) m += .34f * mr * exp (-mx (0, Zf) * 2.6f) * mix (1, fade_, s2); } return m + (1 - s2) * .22f * bright() * gau (x, 52) * exp (-mx (0, y - 45) / 12);
    });
}
// ---- Weird: a kaleidoscope in the patch of light on the wall. Another number of mirrors with every note; DECAY lets its arms and the small pieces at their ends grow over the whole wall ----
d bitsOf (d X, d Y) { const d A = amp(); const d a1 = mn (1.15f, net (X * .0135f + .5f + .10f * A * sin (t * .11f), Y * .0175f + .5f + .08f * A * cos (t * .13f), t * .34f)), b1 = strips (X * .085f - Y * .12f + t * .32f * A + 1.6f * sin (Y * .05f + t * .21f)), c1 = strips (X * .05f + Y * .15f - t * .24f * A + 2.0f); return .10f + .85f * a1 + .42f * b1 * (.35f + a1) + .22f * c1; }
d turnOf (d k = 1) { return k * (t * .10f * amp() + .85f * boing (2.6f, 1.2f)); }
d folded (d X, d Y, d n, d turn) { const d r = hypot (X, Y), a1 = TAU / n; d th = atan2 (Y, X) + turn; th = abs (fr (th / a1) - .5f) * a1; return bitsOf (r * cos (th) + 9 * sin (t * .17f), r * sin (th) + 5 * cos (t * .14f)); }
const d six[] { 6, 4, 8, 5, 10, 3 }; d mirrors (int k) { return six[((hits + k) % 6 + 6) % 6]; }
d since() { return (d) ages[0] - K.pre * 1.1f; }   // the last note; below 0: it is not here yet
d changing (d X, d Y, d turn) { const d q = since(), f = q < 0 ? 0 : sm (cl (q / (.35f + 1.4f * K.attack))); if (f >= 1) return folded (X, Y, mirrors (0), turn); if (f <= 0) return folded (X, Y, mirrors (-1), turn); return mix (folded (X, Y, mirrors (-1), turn), folded (X, Y, mirrors (0), turn), f); }
void source (d x, d y, d s0, d& v) { const d z = (y - 44) / 25, w = 40 * s0, q = x + 34 - 14 * z; v += edgeOf (q, y, 46, w) + (abs (q) < w + 8 * z ? bright() * (.09f + .5f * strips (q * .05f + 1.8f * amp() * bend (q, y) + t * .3f)) * (1 - .6f * z) : 0); }
d leanEdge (d sk, d Y, d w, d h) { return mn (w - abs (sk), h + .10f * sk - abs (Y)); }
d glowPatch (d e, d in) { return in * sm ((e + soft() * .5f) / soft()) + .13f * bright() * exp (mn (0, e) / mix (4, 28, K.decay)); }
d shown (d v, d X, d Y) { return lit (.05f + hypot (X, Y) / 500) * v * mix (.62f, 1.0f, K.decay); }
void weird()   // the pattern grows out of the patch and over the wall: DECAY lets its arms reach further and further, up to the whole wall
{
    const d s0 = big (.62f, 1.28f), dc = pow (K.decay, 1.15f), come = mn (1.2f, notes (0, [dc] (d q) { return (1 - exp (-q * 1.9f)) * exp (-q / (.7f + 7 * dc)); })), reach_ = 5 + (30 + 210 * dc) * come * mix (.6f, 1.25f, K.gain), strong = mix (.40f, 1.25f, dc) * mix (.55f, 1, come); const d turn = turnOf(); const d n = mirrors (since() < 0 ? -1 : 0);
    pix ([=] (d x, d y) { const d X = (x - 14 - 3 * sin (t * .3f)) / s0, Y = (y + 16) / s0, sk = X + .30f * Y; d v = .02f; if (y < 44) { const d e = leanEdge (sk, Y, 40, 26), pic = shown (changing (sk, Y * 1.15f, turn), sk, Y); v += glowPatch (e, pic); const d out = 1 - sm ((e + soft() * .5f) / soft()); if (out > 0) { const d th = atan2 (Y * 1.15f, sk) + turn, arm = pow (.5f + .5f * cos (n * th), 1.6f), r = mx (0, -e), len = reach_ * (.42f + .75f * arm); v += out * strong * pow (pic, 1.55f) * exp (-pow (r / len, 1.35f)); } } else { source (x, y, s0, v); v += .10f * bright() * come * dc * mn (1, net (x * .010f + .5f, y * .03f, t * .4f)); } return v; });
}
}
void draw (Look look, const Values& v, double time, const double* age, int hits_, int nx, float wide)
{
    K = v; K.mix = pow (K.mix, .6f); K.damp = .12f + .88f * K.damp; t = (float) std::fmod (time, 900.0); ages = age; hits = hits_; if (look == Look::cabs) K.size = pow (K.size, 2.3f); pxW = nx; wideX = wide; const auto keep = col; const d lo = sm (mn (1, K.tone * 2)), hi = mx (0, K.tone * 2 - 1); col = keep.withMultipliedSaturation (mix (.10f, 1, lo) + .10f * hi).withMultipliedBrightness (mix (.60f, 1, lo) + .28f * hi);
    switch (look) { case Look::spring: spring(); break; case Look::plate: plate(); break; case Look::metal: metal(); break; case Look::cabs: cabs(); break; default: weird(); break; }
    col = keep;
}
}