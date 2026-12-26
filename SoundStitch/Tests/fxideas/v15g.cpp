// V15 mockups, second round: the light under the Filter's line follows the sound, and the Ping-pong
#include "v15.h"
#include "../../Source/FxLive.h"
namespace v15
{
namespace
{
const juce::Colour ground (0xff050506);
// ---- five hits, each one louder: 20, 40, 60, 80 and 100 % ----
constexpr d filterSecs = 5.0; const d hits5[] { .30, 1.20, 2.10, 3.00, 3.90 };
d env (d t, d in, d out) { d s = 0; for (int c = -1; c <= 0; ++c) for (int h = 0; h < 5; ++h) { const d a0 = t - hits5[h] - c * filterSecs; if (a0 > 0) s = mx (s, .2 * (h + 1) * (1 - exp (-a0 / in)) * exp (-a0 / out)); } return s; }
d loud (d t) { return env (t, .010, .34); } d swell (d t) { return env (t, .045, .52); }
d cloud (d x, d y) { return .50 * vn (x, y) + .28 * vn (x * 2.03 + 7, y * 2.03 + 3) + .14 * vn (x * 4.1 + 1, y * 4.1 + 9) + .08 * vn (x * 8.2 + 4, y * 8.2 + 2); }
const char* const plumeNames[] { "Rises, the louder the higher", "Plumes from below", "Low notes left, high notes right", "A wave of light goes up with every hit", "A dome of light from below", "Runs in from the corner, along the line", "Fills up with light", "Billows", "The line lights up when the light reaches it", "Gathers under the bend", "Three plumes, each its own height", "A slow tide" };
d topAt (d u) { const d c = .70, x = (u - c) / .055, db = -10 * std::log10 (1 + exp (x * 2.6)) * 1.7 + 3.4 * gau (u - c + .01, .035); return mn (80, -14 - db * 2.1); }
void plume (int k, d t)
{
    const int n = 300; juce::Path line, area; area.startNewSubPath (pt (-125, 80)); for (int i = 0; i <= n; ++i) { const d u = i / (d) n; const P z = pt (-124 + 248 * u, topAt (u)); i ? line.lineTo (z) : line.startNewSubPath (z); area.lineTo (z); } area.lineTo (pt (125, 80)); area.closeSubPath();
    const d S = swell (t), L = loud (t); d gone = 0; for (int h = 0; h < 5; ++h) if (t > hits5[h]) gone += .2 * (h + 1) * (1 - exp (-(t - hits5[h]) / .35)); const d m = sm (t / filterSecs), bri = .16 + 1.35 * S;   // gone: how far the sound has pushed the clouds up
    d tide = 0; for (int c = -1; c <= 0; ++c) for (int h = 0; h < 5; ++h) { const d a0 = t - hits5[h] - c * filterSecs; if (a0 > 0) tide += .30 * (h + 1) * (1 - exp (-a0 / .16)) * exp (-a0 / 1.15) * .62; }
    auto light = [&] (d x, d y, d q) -> d   // x -1..1, y 0 at the bottom .. 1 at the line, q: the clouds' own time
    {
        const d up = .9 * q + 2.6 * gone; auto fill = [&] (d h, d soft) { return sm (cl ((h - y) / soft + .5)); };
        switch (k)
        {
            case 1: { const d h = .02 + 1.12 * S + .10 * (cloud (x * 2.2 + 3, q * .5) - .5); return .07 + bri * fill (h, .42) * (.62 + .38 * (1 - y)) * (.72 + .5 * cloud (x * 2 + 5, y * 1.2 - up * .3)); }
            case 2: { const d c = cloud (x * 3.0 + .8 * cloud (x * 2 + 9, y * 2 - up * .6), y * 1.5 - up * .85), c2 = cloud (x * 5.5 + 4, y * 2.4 - up * 1.2), h = .02 + 1.18 * S + (.10 + 1.05 * S) * (c - .5) + .45 * S * (c2 - .5); return .07 + bri * fill (h, .26 + .16 * S) * (.45 + 1.05 * c); }
            case 3: { const d lo = swell (t), mi = env (t, .02, .26), hi = env (t, .008, .13), h = 1.10 * lo * gau (x + .72, .42) + .92 * mi * gau (x + .02, .40) + .95 * hi * gau (x - .52, .30); return .07 + (.16 + 1.5 * h) * fill (.02 + h, .36) * (.70 + .5 * cloud (x * 2.6 + 2, y * 1.4 - up * .5)); }
            case 4: { d s = 0; for (int c = -1; c <= 0; ++c) for (int h = 0; h < 5; ++h) { const d a0 = t - hits5[h] - c * filterSecs; if (a0 > 0) s += .2 * (h + 1) * gau (y - 1.75 * a0 + .12 + .10 * cloud (x * 2.2 + h * 3, 1), .20) * exp (-a0 * .9); } return .07 + 1.25 * s + .75 * S * pow (1 - y, 2) ; }
            case 5: { const d r = hypot (x * .95, y * .95), h = .10 + 1.25 * S; return .07 + bri * sm (cl ((h - r) / .50 + .35)) * (.78 + .4 * cloud (x * 2 + 1, y * 1.3 - up * .4)); }
            case 6: { const d s = env (t - .34 * (x + 1), .030, .46), h = .02 + 1.15 * s; return .07 + (.14 + 1.35 * s) * fill (h, .40) * (.72 + .5 * cloud (x * 2.4 - up * .3, y * 1.3 - up * .3)); }
            case 7: { const d h = .05 + .93 * S + .022 * sin (x * 9 + t * TAU * .8) * (1 + 2 * L) + .014 * sin (x * 17 - t * TAU * 1.2); const d in = sm (cl ((h - y) / .05 + .5)); return .06 + in * ((.20 + .95 * S) * (.55 + .45 * y / mx (.05, h)) + .70 * exp (-abs (h - y) / .06) * (.35 + S)) + (1 - in) * .40 * S * exp (-(y - h) / .08); }
            case 8: { const d wx = x * 1.9 + .55 * cloud (x * 2 + 3, y * 1.5 - up * .5) * 2, wy = y * 1.3 - up * .75, c = cloud (wx + cloud (wx * 1.4, wy * 1.6) * 1.5, wy); return .06 + (.15 + 2.9 * S) * pow (cl (c * 1.65 - .24), 1.5) * fill (.03 + 1.25 * S + .7 * S * (c - .5), .45); }
            case 9: { const d h = .02 + 1.12 * S; return .07 + bri * fill (h, .55) * (.55 + .45 * (1 - y)) + .85 * cl ((S - .45) * 1.9) * exp (-(1 - y) / .22); }
            case 10: { const d w = .10 + .85 * S, px = .36 - .10 * (1 - y); return .07 + bri * gau (x - px, w * (.45 + .75 * y)) * fill (.05 + 1.3 * S, .5) * (.75 + .45 * cloud (x * 3, y * 1.5 - up * .7)); }
            case 11: { d s = 0; const d X0[] { -.68, -.08, .46 }, wd[] { .22, .19, .16 }, amt[] { 1.0, 1.0, 1.0 }; const d v_[] { swell (t), env (t - .06, .04, .42), env (t - .12, .03, .34) }; for (int b = 0; b < 3; ++b) { const d h = .03 + 1.25 * v_[b], lean = .10 * sin (y * 3 + t * TAU / filterSecs * 2 + b * 2); s += amt[b] * (.12 + 1.45 * v_[b]) * gau (x - X0[b] - lean * y, wd[b] * (.7 + .9 * y)) * fill (h, .36) * (.65 + .6 * cloud (x * 4 + b * 7, y * 2 - up * .8)); } return .07 + s; }
            default: { const d q1 = mn (1.15, tide), h = .02 + .98 * q1 + .10 * (cloud (x * 2.2 + 3, q * .4) - .5); return .07 + (.14 + 1.15 * q1) * fill (h, .45) * (.62 + .38 * (1 - y)) * (.75 + .45 * cloud (x * 2 + 5, y * 1.2 - q * .3)) + .35 * L * pow (1 - y, 2); }
        }
    };
    const int nx = 150, ny = 84; juce::Image im (juce::Image::ARGB, nx, ny, true); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const d u = (i + .5) / nx, x = 2 * u - 1, y1 = -69 + 138 * (j + .5) / ny, tp = topAt (u), y = cl ((69 - y1) / mx (12, 69 - tp)); const d v = mix (light (x, y, t), light (x, y, t - filterSecs), m); b.setPixelColour (i, j, col.interpolatedWith (juce::Colours::white, (float) cl ((v - .72) * .80)).withAlpha ((float) cl (.70 * v))); } }
    { juce::Graphics::ScopedSaveState s (*G); G->reduceClipRegion (area); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->setOpacity (1); G->drawImage (im, R (-124, -69, 248, 138)); }
    const d glow = k == 9 ? cl ((S - .40) * 1.8) : 0; for (int i = 9; i > 0; --i) { G->setColour (juce::Colours::white.withAlpha ((float) ((.014 + .003 * (9 - i)) * (1 + 1.6 * glow)))); G->strokePath (line, juce::PathStrokeType (1.5f + (.62f + 1.1f * (float) glow) * (float) i, juce::PathStrokeType::curved)); } stk (line, .88, 1.5 + .8 * glow, 1, false);
    // the sound itself, coming in at the corner
    { const d secs = 1.20, x0 = -124, w = 112, y0 = -48; juce::Path q, e; q.startNewSubPath (pt (x0, y0)); for (int i = 0; i <= 260; ++i) { const d u = i / 260.0, ago = u * secs, v = loud (t - ago) * sin (TAU * 13 * (t - ago)); const P z = pt (x0 + w * u, y0 - 18 * v); q.lineTo (z); i ? e.lineTo (z) : e.startNewSubPath (z); } q.lineTo (pt (x0 + w, y0)); q.closeSubPath(); const auto c0 = C (1, 0), c1 = C (0, 0); G->setGradientFill (juce::ColourGradient (c0.withMultipliedAlpha (.45f), pt (x0, 0), c1, pt (x0 + w, 0), false)); G->fillPath (q); G->setGradientFill (juce::ColourGradient (C (1, 1), pt (x0, 0), c1, pt (x0 + w, 0), false)); G->strokePath (e, juce::PathStrokeType (1.0f)); }
}
// ---- Ping-pong: the note in the middle, then left, right, left ... ----
void ping (int k, d)
{
    if (k == 1) { auto* g = G; const auto c = col; ss::ui::fxart::Live l; l.v = { .2857, .70, 1.0, 1.0 }; l.age[0] = now.age[0]; ss::ui::fxart::drawLive (*g, R (-123, -69, 246, 138), "Delay", c, l); G = g; col = c; return; }
    const d per = .2857, fb = .70, hit = now.count; auto side = [] (int e) { return e == 0 ? 0 : e % 2 ? -1 : 1; };
    auto lit = [&] (auto shape) { d v = 0; for (int h = 0; h < 2; ++h) { if (now.age[h] > 2.6) break; for (int e = 0; e < 9; ++e) { const d am = pow (fb, e), on = now.age[h] - e * per; if (on < 0 || am < .03) break; v = mx (v, am * shape (e, on, h)); } } return cl (v); };
    auto front = [] (d r, d on, d v = 44, d tail = 5.0) { const d q = on - r / v; return q < 0 ? 0.0 : exp (-tail * q); };
    for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j)
    {
        d x = (i - 12) * 10.0, y = (j - 6) * 10.6, v = 0, w = 8.4, h = 8.8; const d dx = i - 12, dy = (j - 6) * 1.06; int style = 0;
        switch (k)
        {
            case 2: v = lit ([&] (int e, d on, int) { const int s = side (e); return s == 0 ? (abs (dx) <= 2 ? front (abs (dy), on, 60) : 0.0) : dx * s > .5 ? front (12 - abs (dx), on, 60, 5) : 0.0; }); break;
            case 3: v = lit ([&] (int e, d on, int) { d u; if (e == 0) { if (dx > 0) return 0.0; u = -dx / 12; } else u = (side (e) < 0 ? dx + 12 : 12 - dx) / 24; const d q = on - per * u; return q < 0 ? 0.0 : exp (-13 * q) + .35 * exp (-5 * q); }); break;
            case 4: v = lit ([&] (int e, d on, int) { const d s = 5.6 - .62 * e, ox = side (e) * 6.5; return abs (dx - ox) <= s && abs (dy) <= s ? exp (-3.6 * on) * pow (fb, -e * .35) : 0.0; }); break;
            case 5: v = lit ([&] (int e, d on, int) { const int row = 1 + (int) (1.45 * e); if (abs (j - row) > (e < 2 ? 1 : 0)) return 0.0; const int s = side (e); return s == 0 ? (abs (dx) < 4 ? front (abs (dx), on, 60) : 0.0) : dx * s >= 0 ? front (abs (dx), on, 62, 5) * pow (fb, -e * .4) : 0.0; }); break;
            case 6: v = lit ([&] (int e, d on, int) { const int s = side (e); return s == 0 ? front (abs (dx), on, 60, 7) : front (12 - s * dx, on, 74, 9); }); break;
            case 7: { for (int hh = 0; hh < 2; ++hh) for (int q = 0; q < 9; ++q) { const d on = now.age[hh] - q * .012; if (on < 0 || on > 2.5) continue; const int e = (int) floor (on / per); const d u = on / per - e, x0 = side (e) * 11.5, x1 = side (e + 1) * 11.5, bx = mix (x0, x1, u), hop = (e == 0 ? 6 : 10.5) * pow (.90, e), by = 5.6 - hop * 4 * u * (1 - u) * .98; v = mx (v, pow (fb, on / per * .8) * (1 - q / 9.0) * gau (hypot (dx - bx, dy - by), 1.35)); } v = mx (v, .75 * lit ([&] (int e, d on, int) { return e == 0 ? 0.0 : front (hypot (dx - side (e) * 12, dy - 5.6), on, 30, 9) * (hypot (dx - side (e) * 12, dy - 5.6) < 5.5 ? 1 : 0); })); break; }
            case 8: v = lit ([&] (int e, d on, int) { if (e == 0) return hypot (dx, dy) < 5 ? front (hypot (dx, dy), on) : 0.0; const d cx = side (e) * 12, cy = ((e - 1) / 2 + (e - 1)) % 2 ? 6.4 : -6.4, r = hypot (dx - cx, dy - cy); return r < 12 ? front (r, on, 38, 6) : 0.0; }); break;
            case 9: v = lit ([&] (int e, d on, int) { const d tall = 12.6 * pow (fb, e * .75) * mn (1, on / .04) * exp (-.7 * on); return abs (dx - side (e) * 7) <= 2.5 && 12 - j < tall ? exp (-2.4 * on) * pow (fb, -e * .7) : 0.0; }); break;
            case 10: v = lit ([&] (int e, d on, int) { return front (hypot (dx - side (e) * 7.5, dy), on, 36, 6.5); }); break;
            case 11: v = lit ([&] (int e, d on, int) { return front (abs (dx - side (e) * 7.5) + abs (dy), on, 42, 6.5); }); break;
            case 12: v = lit ([&] (int e, d on, int) { const int s = side (e); return ((i + j + e) & 1) == 0 && (s == 0 || dx * s > -1) ? front (abs (dx - s * 7), on, 90, 5) : 0.0; }); break;
            case 13: { d push = 0; for (int hh = 0; hh < 2; ++hh) for (int e = 1; e < 9; ++e) { const d on = now.age[hh] - e * per; if (on > 0 && on < 1) push += side (e) * pow (fb, e) * (1 - exp (-on / .02)) * exp (-on / .11); } x += 26 * push * (1 - .35 * abs (dy) / 6); v = lit ([&] (int e, d on, int) { return front (abs (dx - side (e) * 12) * .5 + abs (dy) * .2, on, 44, 6); }); break; }
            case 14: v = lit ([&] (int e, d on, int) { return front (hypot (dx - side (e) * 7.5, dy), on, 34, 5.5); }); style = 1; break;
            case 15: v = lit ([&] (int e, d on, int) { const int s = side (e); const d len = 12.6 * pow (fb, mx (0, e - 1) * .55) * mn (1, on / .06); return abs (dy) < (e == 0 ? 3.4 : 2.4 - .2 * e) && (s == 0 ? abs (dx) < 2.6 : dx * s > 0 && dx * s < len) ? exp (-3.4 * on) * pow (fb, -e * .5) : 0.0; }); break;
            case 16: v = lit ([&] (int e, d on, int) { return front (mx (abs (dx - side (e) * mx (0, 11.5 - 1.5 * e)), abs (dy) * 1.5), on, 42, 7); }); break;
            case 17: v = lit ([&] (int e, d on, int) { return front (mx (abs (dx - side (e) * 7.5), abs (dy) * 1.5), on, 34, 6); }); style = 2; break;
            case 18: v = lit ([&] (int e, d on, int hh) { const int s = side (e); return (s == 0 ? abs (dx) < 4 : dx * s > 1) && hs (i * 5.3 + j * 17.1 + e * 7.7 + (hit - hh) * 3) < .90 * pow (fb, e * .55) ? exp (-4.6 * on) * pow (fb, -e * .5) : 0.0; }); break;
            case 19: v = lit ([&] (int e, d on, int) { const d s = 2.4, cx = side (e) * mx (0, 9.5 - .2 * e), cy = -5 + 1.35 * e; return abs (dx - cx) <= s && abs (dy - cy) <= 1.6 ? exp (-2.6 * on) * pow (fb, -e * .55) : 0.0; }); break;
            case 20: v = lit ([&] (int e, d on, int) { const int s = side (e); if (s == 0) return front (hypot (dx, dy), on, 60, 8) * (hypot (dx, dy) < 4 ? 1 : 0); const d q = dx * s + abs (dy) * .9; return dx * s < -.5 ? 0.0 : front (q, on, 62, 9); }); break;
            default: break;
        }
        if (style == 1) { rc (x, y, 1.6 + 7.6 * v, 1.6 + 7.6 * v, .16 + .84 * v, v > .72, true, 4.6); continue; }
        if (style == 2) { const d up = 15 * v; rc (x, y, 8.4, 8.8, .05, 0, true, 1.5); if (v > .04) { juce::Path q; q.addQuadrilateral ((float) (x - 4.2), (float) (y + 4.4), (float) (x + 4.2), (float) (y + 4.4), (float) (x + 4.2), (float) (y + 4.4 - up), (float) (x - 4.2), (float) (y + 4.4 - up)); G->setColour (C (.40 * mn (1, v * 2), 0)); G->fillPath (q); G->setColour (juce::Colour (0xff08080a)); G->fillRect (R ((float) (x - 4.2), (float) (y - 4.4 - up), 8.4f, 8.8f)); } rc (x, y - up, 8.4, 8.8, .06 + .94 * v, v > .8, true, 1.5); continue; }
        rc (x, y, w, h, .05 + .95 * v, v > .78, true, 1.5);
    }
}
// ---- Chorus, Wide: the picture of Classic (462, the waves swell), pulled wider ----
void wideChorus (int k, d T)
{
    const d A = A1 (.02, .24), dep = .45 + 1.0 * A; const int N0 = k == 9 ? 7 : 13; const d sp = (k == 9 ? 108.0 : 112.0) / (N0 - 1);
    for (int j = 0; j < N0; ++j)
    {
        const d idx = j - (N0 - 1) / 2, base = .55 + .38 * abs (sin (j * .6 + 1)), al = mn (1, base + .35 * A), y0 = idx * sp; auto wave = [=] (d u, d amt = 1, d far = 0) { return amt * (.8 + 11 * dep) * sin (TAU * (1.7 * u + T) + j * .6 + far) * sin (TAU * (.8 * u - T * .5) + j * .3 + far * .5); };
        auto parts = [&] (auto f, auto light, d w, int wh = 0) { for (int i = 0; i < 62; ++i) { const d u0 = i / 62.0, u1 = (i + 1.06) / 62, x = 2 * (u0 + .008) - 1; const d q = light (x); if (q > .02) ln (-124 + 248 * u0, f (u0), -124 + 248 * u1, f (u1), cl (q), w, wh); } };
        switch (k)
        {
            case 1: plt (-124, 124, [=] (d u) { return y0 + wave (u); }, al, 1.9, 0, 150, false); break;
            case 2: { const d z = .40 - .14 * A; plt (-124, 124, [=] (d u) { return y0 + wave (.5 + (u - .5) * z, 1.25); }, al, 2.1, 0, 150, false); break; }
            case 3: { const d open = .30 + .22 * A; plt (-124, 124, [=] (d u) { const d x = abs (2 * u - 1); return y0 * (open * .55 + 1.25 * pow (x, 1.25)) + wave (u, .30 + 1.05 * x); }, al, 1.9, 0, 170, false); break; }
            case 4: { const d out = 13 + 34 * A; for (int c = -1; c <= 1; ++c) { const d dx = c * out / 248; plt (-124, 124, [=] (d u) { return y0 + c * 2.2 + wave (u - dx, 1, c * .55); }, al * (c ? .42 + .25 * A : 1), c ? 1.4 : 2.0, 0, 150, false); } break; }
            case 5: { const d gap = 9 + 40 * A; for (int q = -1; q <= 1; q += 2) { juce::Path z; bool on = false; for (int i = 0; i <= 90; ++i) { const d x = q * mix (gap, 124.0, i / 90.0), u = abs (x) / 248 + .5; const P e = pt (x, y0 + wave (q < 0 ? u : u + .23, 1.1)); on ? z.lineTo (e) : z.startNewSubPath (e); on = true; } stk (z, al, 1.9, 0, false); } break; }
            case 6: { const d b = .55 + .35 * A; plt (-124, 124, [=] (d u) { const d x = 2 * u - 1; return y0 * (1 + b * (1 - 1.55 * x * x)) + wave (.5 + .5 * asin (x * .98) / 1.57 * .9, 1.0); }, al, 1.9, 0, 170, false); break; }
            case 7: { auto f = [=] (d u) { const d x = abs (2 * u - 1); return y0 + (.8 + 11 * dep) * sin (TAU * (.95 * x - T) + j * .6) * sin (TAU * (.45 * x - T * .5) + j * .3) * (.55 + .6 * x); }; plt (-124, 124, f, al * .75, 1.9, 0, 170, false); parts (f, [&] (d x) { d q = 0; for (d t : now.age) q += gau (abs (x) - 1.9 * t + .06, .13); return .9 * q; }, 2.4, 1); break; }
            case 8: { auto f = [=] (d u) { const d x = abs (2 * u - 1); return y0 * (.86 + .22 * x * x) + wave (u, .10 + 1.75 * pow (x, 1.6)); }; parts (f, [&] (d x) { return al * (.22 + .95 * pow (abs (x), 1.3)); }, 1.9); break; }
            case 9: { const d w = 4.6 + 11 * A; juce::Path q; for (int i = 0; i <= 150; ++i) { const d u = i / 150.0; const P e = pt (-124 + 248 * u, y0 + wave (u, 1.1) - w * (.45 + .55 * sin (TAU * (.5 * u + T * .3) + j))); i ? q.lineTo (e) : q.startNewSubPath (e); } for (int i = 150; i >= 0; --i) { const d u = i / 150.0; q.lineTo (pt (-124 + 248 * u, y0 + wave (u, 1.1) + w * (.45 + .55 * sin (TAU * (.5 * u + T * .3) + j)))); } q.closeSubPath(); G->setColour (C (.34 * al, 0)); G->fillPath (q); stk (q, al, 1.3, 0, false); break; }
            default: { const d tilt = 26 * Spr (1.1, .34); plt (-124, 124, [=] (d u) { const d x = 2 * u - 1; return y0 + wave (u, 1.25) * tanh (x * 3.2) + tilt * x * (j % 2 ? 1 : -1) * .55; }, al, 1.9, 0, 170, false); break; }
        }
    }
}
}
Look wideLook() { return { "Chorus Wide", 771, { "Classic, to compare", "Long, stretched waves", "Opens out to both sides", "Three copies pushed apart", "Parts in the middle", "Wraps round you", "Runs outward from the middle", "Calm in the middle, wild at the sides", "Wide ribbons", "Left goes up while right goes down" }, wideChorus, .45, 246.0 / 138 }; }
Look pingLook() { return { "Delay Ping-pong", 751, { "Ping-pong, as it is now", "The left half, the right half", "Runs from wall to wall and back", "A big square left, right, smaller every time", "Left, right, one step down every time", "Comes in from the wall, left, right", "A ball jumps left and right", "From corner to corner", "A tower left, a tower right, lower every time", "Circles left, right", "Diamonds left, right", "Chessboard left, right", "Everything pushed left, right", "Dots swell left, right", "A beam left, a beam right, shorter every time", "Every echo closer to the middle", "Tiles rise up left, right", "Scattered left, right, fewer every time", "Steps down, left and right", "An arrow of light left, right" }, ping, 1, 246.0 / 138 }; }
int plumes (const juce::File& out, const juce::StringArray& args)   // v15filter|film or times|hundredths|width|colours
{
    const bool film = args[1] == "film"; const int delay = args.size() > 2 ? args[2].getIntValue() : 7, cw = args.size() > 3 ? args[3].getIntValue() : 444, ch = juce::roundToInt (cw * 138.0 / 246), rowH = ch + 36, W0 = 2 * cw + 42, H0 = 74 + 6 * rowH + 6; Out o (out, "Filter light follows the sound 731 to 742", W0, H0, delay, film); const juce::Colour c = v12::cC; std::vector<d> at; if (film) for (int i = 0; i < juce::roundToInt (filterSecs * 100 / delay); ++i) at.push_back (i * delay / 100.0); else for (auto& s : juce::StringArray::fromTokens (args[1], ",", "")) at.push_back (s.getDoubleValue());
    for (const d t : at)
    {
        { juce::Graphics g (o.im); g.fillAll (ground); v12::word (g, "Filter", R (16, 12, 200, 42), v12::hf (28), v12::lit (c)); const float x0 = (float) W0 - 470, w = 440; const d l = loud (t); v12::word (g, "how loud", R (x0 - 96, 16, 84, 24), v12::bf (14), v12::W (.6), v12::Rt); g.setColour (v12::W (.12)); g.fillRoundedRectangle (x0, 25, w, 6, 3); g.setColour (c.interpolatedWith (juce::Colours::white, (float) (.7 * l))); g.fillRoundedRectangle (x0, 25, (float) mx (3, w * l), 6, 3);
          for (int i = 1; i <= 5; ++i) v12::word (g, juce::String (i * 20) + " %", R (56, 18).withCentre ({ x0 + w * (float) i / 5 - 12, 48 }), v12::bf (13), v12::W (l > .2 * i - .06 ? .95 : .42), v12::M);
          for (int i = 0; i < 12; ++i) { const R b ((float) (14 + (i % 2) * (cw + 14)), (float) (74 + i / 2 * rowH), (float) cw, (float) ch); g.setColour (v12::boxC); g.fillRoundedRectangle (b, 14); { juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, 14); g.reduceClipRegion (clip); G = &g; col = c.brighter (.12f); g.addTransform (juce::AffineTransform::scale (cw / 246.0f).translated (b.getCentreX(), b.getCentreY())); plume (i + 1, t); }
            v12::word (g, juce::String (731 + i), R (b.getX() + 4, b.getBottom() + 5, 44, 24), v12::bf (17, true), v12::W (.97)); v12::word (g, plumeNames[i], R (b.getX() + 46, b.getBottom() + 5, 390, 24), v12::bf (16), v12::W (.66)); } } o.add();
    }
    return 0;
}
}
