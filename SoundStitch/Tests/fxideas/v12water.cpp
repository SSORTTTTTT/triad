// Mockups (25 Dec, 02:19-02:22): Convolve as a pool on the floor of a dark room, light coming down through a hole in the ceiling; the Filter with ambient light under its line, on every kind of shape
#include "v12.h"
#include "../../Source/Ui.h"
#include "../../Source/NightIcons.h"
#include "../../Source/FxLive.h"
#include <thread>
namespace v12
{
namespace
{
const juce::Colour page { 0xff050506 }, ink { 0xff08080a }; d vS, vT, vM, TT;
juce::Colour shade (juce::Colour c, d v) { return v < 1 ? ink.interpolatedWith (c, (float) cl (v)) : c.interpolatedWith (juce::Colours::white, (float) cl (v - 1)); }
template <class Fn> void fld (Fn f, int nx = 250)
{
    const int ny = nx * 138 / 246; std::vector<float> v ((size_t) (nx * ny)); auto part = [&] (int o) { for (int j = o; j < ny; j += 2) for (int i = 0; i < nx; ++i) v[(size_t) (j * nx + i)] = (float) f (-123 + 246 * (i + .5) / nx, -69 + 138 * (j + .5) / ny); }; std::thread a (part, 0); part (1); a.join();
    juce::Image im (juce::Image::RGB, nx, ny, false); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) b.setPixelColour (i, j, shade (col, v[(size_t) (j * nx + i)])); } juce::Graphics::ScopedSaveState k (*G); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->setOpacity (1); G->drawImage (im, R (-123, -69, 246, 138));
}
d nz (d x, d y) { const d ix = floor (x), iy = floor (y), u = sm (x - ix), v = sm (y - iy); auto h = [] (d m, d n) { return hs (m * 1.17 + n * 57.31); }; return mix (mix (h (ix, iy), h (ix + 1, iy), u), mix (h (ix, iy + 1), h (ix + 1, iy + 1), u), v); }
d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
d net (d x, d y, d t, int n = 5) { const d px = fr (x) * TAU - 250, py = fr (y) * TAU - 250; d i = px, j = py, c = 1; static const d ph[] { 0, 1.9, 4.1, 2.6, 5.3 }; for (int k = 0; k < n; ++k) { const d q = t * (k % 2 ? 1 : -1) + ph[k]; const d ni = px + cos (q - i) + sin (q + j), nj = py + sin (q - j) + cos (q + i); i = ni; j = nj; c += 1 / hypot (px / (sin (i + q) / .005), py / (cos (j + q) / .005)); } c = abs (1.17 - pow (c / n, 1.4)); return pow (cl (c, 0, 1.2), 7); }
// ---- the room: the floor is water, z = 1 at the front edge, the light falls on it round z0 ----
const d HY = -42, K = 111, Z0 = 1.72, WALL = 3.3;
struct Bub { d x, z, age, a; };
std::vector<Bub> bubbles() { std::vector<Bub> b; const d every = .85; const int now = (int) floor (TT / every); for (int q = 0; q < 6; ++q) { const int k = now - q; const d age = TT - k * every - .4 * hs (k + 9); if (age < 0) continue; const d th = TAU * hs (k * 3 + 1), r = sqrt (hs (k * 5 + 2)); b.push_back ({ r * cos (th), r * sin (th), age, exp (-age * .62) * (.6 + .4 * hs (k)) }); } return b; }
d radius() { return mix (.13, 1.12, pow (vS, .85)); }
d rings (d X, d Z, const std::vector<Bub>& bs, d R) { d v = 0; for (auto& b : bs) { const d r = hypot (X - b.x * R * .8, (Z - Z0) - b.z * R * .8), f = r - .34 * b.age; if (f > .2) continue; v += b.a * sin (f * 34) * exp (-f * f / (.012 + .010 * b.age)); } return v; }
d swell (d X, d Z) { return .5 * sin (X * 2.1 + TT * .7) * cos (Z * 1.7 - TT * .5) + .32 * sin (X * 4.3 - TT * .9 + 1.7 * sin (Z * 1.9 + TT * .3)) + .24 * sin (Z * 5.2 + TT * 1.1 + X * 1.3); }
d inBeam (d r, d R) { return 1 / (1 + exp ((r - R) / (.03 + .05 * R))); }
// the light in the air between the hole and the water, on the plane through the middle of the beam
d beam (d x, d y, d R) { const d h = 1 - (y - HY) * Z0 / K; if (h < 0) return 0; const d w = R * (1 - .16 * h) + .02, q = (x * Z0 / 124) / w; const d edge = sqrt (mx (0, 1 - q * q)), str = .62 + .38 * sin (q * 9 + 1.6 * sin (TT * .35) + 2 * nz (q * 5 + TT * .1, 3)); return (edge * str * (.30 + .24 * cl (h)) + .16 * exp (-pow (q / 1.5, 2) * 1.6)) * sm (h / .22); }
d toned (d v) { return v; }
struct Pt { d x, y, z; bool ok; }; Pt onFloor (d X, d Z, d up) { const d z = Z; return { X * 124 / z, HY + (K - up) / z, z, z > .92 }; }
d caustic (d X, d Z, const std::vector<Bub>& bs, d R, d sc = .62) { const d w = rings (X, Z, bs, R); return net (X * sc + .5 + .05 * w, Z * sc * 1.05 + .05 * w, TT * .62) + .55 * mx (0, w); }

// 53: everything smooth
void room (bool walls)
{
    const d R = radius(); const auto bs = bubbles(); const d br = mix (.10, 1.25, vM), yb = HY + K / WALL; fld ([=] (d x, d y)
    {
        d v = .018; const d bm = beam (x, y, R) * br; if (y > yb)
        {
            const d z = K / (y - HY), X = x * z / 124, r = hypot (X, z - Z0), L = inBeam (r, R), w = swell (X * 1.7, z * 1.7) + 1.4 * rings (X, z, bs, R); const d c = caustic (X, z, bs, R); v += L * br * (.16 + 1.05 * c + .10 * w) + .10 * br * exp (-mx (0, r - R) * 2.6) * (.6 + .5 * w);
            const d y0 = HY + K / Z0; if (z < Z0) v += .62 * sm ((Z0 - z) / .30) * br * beam (x + 7 * w, 2 * y0 - y - 3 * w, R) * exp (-(Z0 - z) * 1.3) * (1 - .7 * L); const d spk = pow (nz (x * .9 + 40 * sin (floor (TT * 7)), y * .9), 14); v += vM * vM * L * spk * 9 * cl (c * 2);
        }
        else { const d g = exp (-abs (x) / mix (30, 95, vS)); v += walls ? br * .55 * (.25 + .75 * vS) * net (x / 90 + .5 + .05 * sin (TT), y / 60 + .3, -TT * .5, 4) * g * cl ((y + 69) / 60) + .05 * br * g : .045 * br * g; }
        return v + bm; });
}
// dots on the water, in the room
void dots (d step, bool onlyRings, bool calm)
{
    const d R = radius(), br = mix (.12, 1.2, vM), yb = HY + K / WALL; const auto bs = bubbles(); fld ([=] (d x, d y) { return .012 + .85 * br * beam (x, y, R) + .03 * br * exp (-abs (x) / 60) * sm ((yb + 10 - y) / 20); }, 170);
    for (d Z = WALL; Z > .93; Z -= step * (.5 + .28 * Z)) { const d sp = step * 1.05; const int n = (int) (1.05 * Z / sp) + 1; for (int i = -n; i <= n; ++i) { const d X = i * sp; const d r = hypot (X, Z - Z0), L = inBeam (r, R), w = swell (X * 1.7, Z * 1.7), g = rings (X, Z, bs, R); const Pt q = onFloor (X, Z, (onlyRings ? 2.5 : 6) * w + 15 * g); if (abs (q.x) > 126 || q.y > 72) continue; const d c = calm ? 0 : caustic (X, Z, bs, R); const d v = cl (L * br * (onlyRings ? .10 + 1.15 * cl (abs (g) * 1.35) : .12 + .95 * c + .16 * w + .55 * cl (abs (g)))), tw = vM * vM * L * (hs (i * 7 + floor (Z * 97) * 13 + floor (TT * 6)) > .965 ? 1 : 0) * cl (.3 + c * 2); const d s = step * 124 / Z * .5; dt (q.x, q.y, s * (.16 + .36 * v + .22 * tw), .10 + .05 * br + .9 * v + tw, v > .82 || tw > .4); } }
}
// from straight above, through the hole
void above (d gr)
{
    const d R0 = mix (13, 118, pow (vS, .8)), br = mix (.12, 1.2, vM); const auto bs = bubbles(); const int nx = (int) (123 / gr), ny = (int) (69 / gr);
    for (int i = -nx; i <= nx; ++i) for (int j = -ny; j <= ny; ++j) { const d x = i * gr, y = j * gr, X = x / 60, Z = y / 60, r = hypot (x, y * 1.06) + 2.2 * sin (atan2 (y, x) * 5 + TT); const d L = 1 / (1 + exp ((r - R0) / 3.4)); d w = 0; for (auto& b : bs) { const d q = hypot (x - b.x * R0 * .72, y - b.z * mn (R0, 60) * .72), f = q - 21 * b.age; if (f < 14) w += b.a * sin (f * .52) * exp (-f * f / (46 + 34 * b.age)); } const d c = net (X * .52 + .5 + .02 * w, Z * .52 + .5 + .02 * w, TT * .62), v = cl (L * br * (.10 + .95 * c + .6 * cl (abs (w)) + .10 * swell (X * 2, Z * 2)));
        const d tw = vM * vM * L * (hs (i * 31 + j * 17 + floor (TT * 6)) > .975 ? 1 : 0) * cl (.25 + 2 * c); dt (x, y, gr * (.13 + .34 * v + .16 * tw), .07 + .93 * v + tw, v > .85 || tw > .4); }
}
// the surface in lines
void linesOn()
{
    const d R = radius(), br = mix (.12, 1.2, vM), yb = HY + K / WALL; const auto bs = bubbles(); fld ([=] (d x, d y) { return .012 + .85 * br * beam (x, y, R); }, 170);
    for (d Z = WALL; Z > .92; Z -= .055 * (.4 + .35 * Z)) { P last; const int n = 170; for (int i = 0; i <= n; ++i) { const d sx = -124 + 248.0 * i / n, X = sx * Z / 124, r = hypot (X, Z - Z0), L = inBeam (r, R), w = swell (X * 1.7, Z * 1.7), g = rings (X, Z, bs, R); const Pt q = onFloor (X, Z, 7 * w + 17 * g); const P z = pt (q.x, q.y); if (i) { const d c = caustic (X, Z, bs, R), v = L * br * (.22 + 1.0 * c + .5 * cl (abs (g))); ln (last.x, last.y, z.x, z.y, .06 + .06 * br + cl (v), .6 + .9 / Z, v > .95); } last = z; } }
}
void w1() { room (false); } void w2() { room (true); } void w3() { dots (.052, false, false); } void w4() { dots (.034, false, false); } void w5() { dots (.040, true, true); } void w6() { above (4.4); } void w7() { above (2.9); } void w8() { linesOn(); }
struct Item { const char* name; void (*draw)(); };
const Item water[] { { "The pool in the room", w1 }, { "Its light dances on the wall", w2 }, { "In dots, like 41", w3 }, { "Finer dots, like 42", w4 }, { "Calm, rings bubble up, like 43", w5 }, { "From above, through the hole", w6 }, { "From above, finer", w7 }, { "In lines", w8 } };

// ================= the Filter, with light under its line =================
std::vector<float> resp; d yAt (d g) { return mn (76, -6 - 20 * log10 (g + 1e-5) * 2.15); } d rAt (d u) { const d x = cl (u) * (resp.size() - 1); const size_t i = (size_t) mn (x, (d) resp.size() - 2); return mix (resp[i], resp[i + 1], x - i); } d yR (d u) { const d y = yAt (rAt (u)); return y > -38 ? y : -38 - 22 * tanh ((-38 - y) / 22); } d thru (d u) { return cl (rAt (u) * .95, 0, 1.25); }
d lineW = 1.8; void theLine() { juce::Path l; for (int i = 0; i <= 480; ++i) { const P z = pt (-124 + 248 * (i / 480.0), yR (i / 480.0)); i ? l.lineTo (z) : l.startNewSubPath (z); } stk (l, .88, lineW, 1, true); }
void under (const std::function<void()>& f) { juce::Graphics::ScopedSaveState k (*G); juce::Path l; l.startNewSubPath (pt (-125, 80)); for (int i = 0; i <= 480; ++i) l.lineTo (pt (-124 + 248 * (i / 480.0), yR (i / 480.0))); l.lineTo (pt (125, 80)); l.closeSubPath(); G->reduceClipRegion (l); f(); }
d breath (d ph) { return .5 + .5 * sin (TT * .8 + ph); }
template <class Fn> void glowField (Fn f, int nx = 250) { under ([&] { fld ([&] (d x, d y) { const d u = (x + 124) / 248, top = yR (u), h = cl ((69 - y) / mx (6, 69 - top)); return f (u, x, y, h) * (.35 + .65 * thru (u)); }, nx); }); theLine(); }
d ray (d x, d s, d ph) { return nz (x / s + ph, ph * 3.1); }
// curtains: folds of light that sway; h: 0 at the floor, 1 under the line
void q1() { glowField ([] (d, d x, d, d h) { d v = 0; for (int k = 0; k < 3; ++k) { const d s = x + 16 * sin (x / 41 + TT * .45 + k * 2) + 9 * sin (h * 2.4 + TT * .6 + k) + k * 37; v += pow (.5 + .5 * sin (s / (13.0 + 6 * k) + TT * (.3 - .12 * k)), 2.6) * (.62 - .12 * k); } v *= (.55 + .45 * ray (x, 3.2, TT * .35)); return .10 + v * mix (1.15, .35, h) + .55 * exp (-h * 5) * v; }); }
void q2() { glowField ([] (d, d x, d y, d h) { d v = 0; for (int k = 0; k < 4; ++k) { const d b = 58 - 21 * k + 13 * sin (x / 47 + TT * .5 + k * 1.8) + 7 * sin (x / 21 - TT * .7 + k), H = 40 + 26 * nz (x / 19 + k * 9 + TT * .25, k), u = (b - y) / H; v += u > 0 ? exp (-u * 2.3) * (.38 + .8 * nz (x / 5.0 + k * 4 + TT * .5, k * 3.0)) : exp (u * 14) * .7; } juce::ignoreUnused (h); return .06 + .80 * v; }); }
void q3() { under ([] { fld ([] (d x, d y) { const d u = (x + 124) / 248; return (.10 + .16 * breath (u * 5)) * thru (u) * cl ((y + 40) / 90); }, 120); for (int k = 0; k < 21; ++k) { const d lv = (k + .6) / 21.0; P last; for (int i = 0; i <= 200; ++i) { const d u = i / 200.0; const d y0 = mix (74, yR (u), pow (lv, .9)), w = 9 * sin (PI * lv) * sin (u * 9 + TT * .9 + k * .42) + 5 * sin (PI * lv) * sin (u * 21 - TT * 1.3 + k * .7); const P z = pt (-124 + 248 * u, y0 - w * thru (u)); if (i) { const d gl = pow (.5 + .5 * sin (u * 13 - TT * 1.6 + k * 1.9), 9); ln (last.x, last.y, z.x, z.y, (.16 + .34 * lv + .85 * gl) * (.35 + .65 * thru (u)), .8 + 1.3 * gl, gl > .72); } last = z; } } }); theLine(); }
void q4() { glowField ([] (d u, d x, d y, d h) { const d X = x + 14 * sin (y / 23 + TT * .5), n = net (X / 130 + .5, y / 105 + .4 + .25 * sin (u * 4 + TT * .3), TT * .55); return .07 + 1.15 * n + .20 * (1 - h) * breath (u * 7); }); }
void q5() { glowField ([] (d, d x, d y, d h) { const d a1 = x / 26 + 1.4 * sin (y / 25 + TT * .5) + .9 * sin (x / 44 - TT * .35), f = sin (a1 * 1.7) + .6 * sin (a1 * 3.1 + y / 31 + TT * .4); const d sl = 1 - abs (f) / 1.6; return .06 + .85 * pow (cl (sl), 3.2) + .35 * pow (cl (.5 + .5 * f), 3) * (1 - .5 * h); }); }
void q6() { q1(); under ([] { for (int i = 0; i < 260; ++i) { const d u = hs (i), sp = .03 + .05 * hs (i + 3), h = fr (hs (i + 7) + TT * sp), x = -124 + 248 * u + 7 * sin (TT * .8 + i), y = mix (72, yR (u), h), tw = pow (.5 + .5 * sin (TT * (2 + 3 * hs (i + 1)) + i), 6) * sin (PI * h); dt (x, y, .5 + 1.1 * tw, tw * (.3 + .7 * thru (u)), tw > .45); } }); theLine(); }
// his pick (02:29): number 8, but the lights go on and off at random, and slower. 02:53: lower, less bright, slower still, more ambient: every light swells and sinks, none snaps on
d lamps (d u, d t) { d v = 0; for (int k = 0; k < 15; ++k) { const d per = 4.2 + 3.6 * hs (k * 5 + 1), q = t / per + hs (k * 7 + 2); const int n = (int) floor (q); const d f = q - n, on = pow (sin (PI * sm (f / .92)), 1.6) * (f < .92), x = (k + .1 + .8 * hs (n * 13 + k * 3)) / 15, w = .030 + .075 * hs (n * 7 + k * 11); v += (.30 + .70 * hs (n * 3 + k)) * on * exp (-pow ((u - x - .014 * sin (t * .7 + k)) / w, 2)); } return v / (1 + .45 * v); }
void real (juce::Graphics& g, R b) { ss::ui::fxart::Live l; l.v = { 1.0 }; l.T = TT; l.resp = resp; g.setColour (ink); g.fillRoundedRectangle (b, 14); ss::ui::fxart::drawLive (g, b, "Filter", juce::Colour (0xffb466e0).brighter (0.12f), l); }   // as the plugin draws it
const d DIM = .80;
void blink (d slow = 1)
{
    under ([&] { const int n = 124; for (int i = 0; i < n; ++i) { const d u = (i + .5) / n, x = -124 + 248 * u, t = TT * slow; const d e = DIM * cl (1.25 * lamps (u, t) * mn (1.12, thru (u)) * (.80 + .20 * sin (u * 41 + t * .8) * sin (u * 17 - t * .5))), amb = DIM * (.11 + .06 * sin (u * 9 + t * .35) * sin (u * 4 - t * .25)), top = yR (u); juce::ColourGradient gr (C (amb + e, 0), pt (x, 69), C (.04 + .42 * e, 0), pt (x, top), false); gr.addColour (.45, C (amb * .8 + .78 * e, 0)); G->setGradientFill (gr); G->fillRect (R ((float) (x - 1.05), (float) top, 2.15f, (float) (71 - top))); if (e > .52) { juce::ColourGradient wh (C ((e - .52) * .9, 1), pt (x, 69), C (0, 1), pt (x, 69 - 40 * e), false); G->setGradientFill (wh); G->fillRect (R ((float) (x - 1.05), (float) (69 - 40 * e), 2.15f, (float) (40 * e + 2))); } } }); theLine();
}
const Item light[] { { "Curtains of light", q1 }, { "Northern lights", q2 }, { "Waves with glints", q3 }, { "Light through water", q4 }, { "Silk", q5 }, { "Curtains with sparks", q6 } };

void knobs (juce::Graphics& g, d mid, const char* const* n, const juce::String* t, const d* v, int hot_) { for (int i = 0; i < 3; ++i) { const d x = mid - 130 + 130 * i; const bool h = i == hot_; word (g, n[i], R (110, 18).withCentre (pt (x, 14)), bf (13, h), W (h ? .95 : .55), M); ss::ui::nightui::drawKnob (g, pt (x, 58), 25, (float) v[i], cC, h ? 1.0f : 0.0f, (float) (PI * 1.25), (float) (PI * 2.75)); word (g, t[i], R (110, 18).withCentre (pt (x, 101)), bf (13, true), h ? lit (cC) : W (.9), M); } }
int turn (d t, d* v, const d* a0) { int hot_ = -1; for (int i = 0; i < 3; ++i) v[i] = a0[i]; auto go = [&] (int i, d a, d b, d from, d to) { if (t >= a && t < b) { hot_ = i; const d u = (t - a) / (b - a); v[i] = u < .3 ? mix (a0[i], from, sm (u / .3)) : u < .75 ? mix (from, to, sm ((u - .3) / .45)) : mix (to, a0[i], sm ((u - .75) / .25)); } }; go (0, 1.0, 4.8, .02, 1); go (1, 5.0, 6.7, .02, 1); go (2, 6.9, 9.6, 0, 1); return hot_; }
int typeNo (const char* n) { const auto& t = ss::filters::types(); for (int i = 0; i < (int) t.size(); ++i) if (t[(size_t) i].name == n) return i; std::cerr << "no type " << n << std::endl; return 0; }
}
int waters (const juce::File& out, const juce::String& what)
{
    const bool still = what.contains ("still"); auto render = [&] (const juce::String& name, int w, int h, int frames, const std::function<void (juce::Graphics&, d)>& draw, d stillAt) { if (still) { auto im = canvas (w, h, 1.5); juce::Graphics g (im); g.fillAll (page); g.addTransform (juce::AffineTransform::scale (1.5f)); draw (g, stillAt); savePng (im, out.getChildFile (name + ".png")); return; } Frames f { out.getChildFile (name) }; f.dir.deleteRecursively(); for (int i = 0; i < frames; ++i) { auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (page); draw (g, i / 12.5); f.add (im); } };
    if (what.contains ("pool")) for (int part = 0; part < 4; ++part)
    {   // two at a time, large
        const int bw = 500, bh = 281; render ("pool" + juce::String (part + 1), 2 * bw + 48, 122 + bh + 40, 125, [=] (juce::Graphics& g, d t) { d v[3]; const d a0[] { .5, .85, .7 }; const int hot_ = turn (t, v, a0); const char* n[] { "Size", "Tone", "Mix" }; juce::String s[3]; for (int i = 0; i < 3; ++i) s[i] = juce::String (juce::roundToInt (v[i] * 100)) + "%"; knobs (g, bw + 24, n, s, v, hot_); vS = v[0]; vT = v[1]; vM = v[2]; TT = 6 + t; const auto c = cC.withMultipliedSaturation ((float) mix (.15, 1.05, pow (vT, .8))).withMultipliedBrightness ((float) mix (.55, 1, vT));
            for (int i = 0; i < 2; ++i) { const R b ((float) (16 + i * (bw + 16)), 122, (float) bw, (float) bh); inBox (g, b, c, [&] { water[part * 2 + i].draw(); }, 14); word (g, juce::String (53 + part * 2 + i) + "   " + water[part * 2 + i].name, R (b.getX() + 4, b.getBottom() + 6, 420, 22), bf (13, true), W (.75)); } }, 0);
    }
    static const char* shapes[] { "Low pass", "High pass", "Band 12", "Peak 24", "Notch 24", "Comb +", "Phaser 48 +", "Formant 1", "Band > Peak > Notch 24" };
    if (what.contains ("shapes"))
    {   // curtains of light under nine kinds of filter
        const int bw = 380, bh = 214; render ("shapes", 3 * bw + 64, 122 + 3 * (bh + 36), 125, [=] (juce::Graphics& g, d t) { d v[3]; const d a0[] { .55, .45, 1 }; const int hot_ = turn (mn (t, 6.75), v, a0); const d f = 20 * pow (1000, mix (.16, .92, v[0])); const char* n[] { "Cutoff", "Res", "Mix" }; juce::String s[] { f > 999 ? juce::String (f / 1000, 2) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz", juce::String (juce::roundToInt (v[1] * 100)) + "%", juce::String (juce::roundToInt (v[2] * 100)) + "%" }; knobs (g, (3 * bw + 64) / 2.0, n, s, v, hot_); TT = 6 + t;
            for (int i = 0; i < 9; ++i) { const int ty = typeNo (shapes[i]); resp = ss::filters::response (ty, (float) f, (float) v[1], ss::filters::types()[(size_t) ty].shapeDefault, 1.0f, 301); const R b ((float) (16 + (i % 3) * (bw + 16)), (float) (122 + (i / 3) * (bh + 36)), (float) bw, (float) bh); real (g, b); word (g, shapes[i], R (b.getX() + 4, b.getBottom() + 5, 360, 22), bf (13, true), W (.75)); } }, 0);
    }
    if (what.contains ("types"))
    {   // one large picture: the types one after the other
        static const char* seq[] { "Low pass", "High pass", "Band 24", "Notch 24", "Comb +", "Phaser 48 +", "Formant 1", "Low pass" }; const int bw = 720, bh = 405; render ("types", bw + 40, bh + 96, 200, [=] (juce::Graphics& g, d t) { const d q = t / 2.0; const int k = mn (7, floor (q)); const d into = sm (cl ((t - 2.0 * k) / .5)), cut = mix (.34, .78, .5 - .5 * cos (t * .7)); auto rs = [&] (int z) { const int ty = typeNo (seq[z]); return ss::filters::response (ty, (float) (20 * pow (1000, cut)), .45f, ss::filters::types()[(size_t) ty].shapeDefault, 1.0f, 301); }; resp = rs (k); if (k > 0 && into < 1) { const auto o = rs (k - 1); for (size_t i = 0; i < resp.size(); ++i) resp[i] = (float) mix (o[i], resp[i], into); } TT = 6 + t; word (g, "Filter", R (22, 18, 200, 40), hf (28), lit (cC)); word (g, seq[k], R ((float) bw - 180, 20, 196, 36), bf (16, true), lit (cC), Rt); real (g, R (20, 72, (float) bw, (float) bh)); }, 5.0);
    }
    if (what.contains ("light")) for (int part = 0; part < 2; ++part)
    {   // six kinds of light; the filter's shape changes while it moves
        const int bw = 380, bh = 214; static const char* seq[] { "Low pass", "High pass", "Band 12", "Comb +", "Phaser 48 +", "Low pass" }; render ("light" + juce::String (part + 1), 3 * bw + 64, 122 + bh + 40, 144, [=] (juce::Graphics& g, d t) { const d q = t / 2.0; const int k = mn (5, floor (q)); const d into = sm (cl ((t - 2.0 * k) / .45)); auto rs = [&] (int z) { const int ty = typeNo (seq[z]); const d cut = mix (.30, .80, .5 - .5 * cos (t * .9)); return ss::filters::response (ty, (float) (20 * pow (1000, cut)), .45f, ss::filters::types()[(size_t) ty].shapeDefault, 1.0f, 301); }; resp = rs (k); if (k > 0 && into < 1) { const auto o = rs (k - 1); for (size_t i = 0; i < resp.size(); ++i) resp[i] = (float) mix (o[i], resp[i], into); } word (g, seq[k], R (0, 40, 3 * bw + 64, 44), hf (28), lit (cC), M); TT = 6 + t;
            for (int i = 0; i < 3; ++i) { const R b ((float) (16 + i * (bw + 16)), 122, (float) bw, (float) bh); inBox (g, b, cC, [&] { light[part * 3 + i].draw(); }, 14); word (g, juce::String (11 + part * 3 + i) + "   " + light[part * 3 + i].name, R (b.getX() + 4, b.getBottom() + 5, 360, 22), bf (13, true), W (.75)); } }, 0.8);
    }
    return 0;
}
}
