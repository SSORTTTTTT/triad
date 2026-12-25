// what the modes' pictures are drawn with (included inside a namespace)
d D = 0, T = 0;
d node (d i, d t, d s, int wrap = 0) { if (wrap) i = i - wrap * floor (i / wrap); const d it = floor (t), f = sm (cl ((t - it - .15) / .7)); return mix (hs (i * 1.31 + it * 7.77 + s * 17.7), hs (i * 1.31 + (it + 1) * 7.77 + s * 17.7), f) * 2 - 1; }
d J (d x, d t, d s = 0, int wrap = 0) { const d i = floor (x); return mix (node (i, t, s, wrap), node (i + 1, t, s, wrap), x - i); } d Sm (d x, d t, d s = 0, int wrap = 0) { const d i = floor (x); return mix (node (i, t, s, wrap), node (i + 1, t, s, wrap), sm (x - i)); }
d rough (d x, d t, d s) { return mix (Sm (x * .8, t, s) * .85, J (x * 1.1, t, s) * .55 + J (x * 3.1, t, s + 3) * .42 + J (x * 7.3, t, s + 5) * .24, D) * (1 + .35 * D); }
d tongue (d x, d t, d s, int wrap = 0) { return mix (.5 + .5 * Sm (x, t, s, wrap), .78 * pow (abs (J (x * 2, t, s, wrap * 2)), .75) + .30 * abs (J (x * 5, t * 1.3, s + 2, wrap * 5)), .9 * D) * .75 + .25 * (.5 + .5 * sin (t * 1.4 + (wrap ? 0 : x))); }
d spike (d x, d t, d s, int wrap = 0) { return mix (.35 + .35 * Sm (x * .5, t, s, wrap / 2), pow (.5 + .5 * J (x * 1.4, t, s, wrap ? (int) (wrap * 1.4) : 0), 4.5) * 2.1 + .05, D); }
d hump (d u) { return pow (sin (PI * cl (u, .001, .999)), .55); } d sig (d v) { return 1 / (1 + exp (-cl (v, -40, 40))); }
juce::Colour shade (d v) { return v < 1 ? juce::Colour (0xff08080a).interpolatedWith (col, (float) cl (v)) : col.interpolatedWith (juce::Colours::white, (float) cl (v - 1)); }
template <class Fn> void full (Fn f, d base, juce::Colour c, int n = 260) { juce::Path q; q.startNewSubPath (pt (-124, base)); for (int i = 0; i <= n; ++i) q.lineTo (pt (-124 + 248.0 * i / n, f ((d) i / n))); q.lineTo (pt (124, base)); q.closeSubPath(); G->setColour (c); G->fillPath (q); }
// one layer: solid (what is behind it is hidden) or glass
template <class Fn> void solid (Fn f, d base, d fill, d al, d w, bool wh, int n = 420) { full (f, base, juce::Colours::black, n); full (f, base, C (fill, 0), n); plt (-124, 124, f, al, w, wh, n, false); }
template <class Fn> void glass (Fn f, d base, d fill, d al, d w, bool wh, int n = 420) { full (f, base, C (fill, 0), n); plt (-124, 124, f, al, w, wh, n, false); }
// ranges passing by: h (x, k, u), 0 = the ground, 1 = high
template <class Fn> void ranges (Fn h, int n = 5, d top = -14, d span = 74, int res = 420) { for (int k = 0; k < n; ++k) { const d z = k / (n - 1.0), y0 = top + span * z, sp = .35 + 1.5 * z; solid ([=] (d u) { return y0 - (13 + 25 * z) * h (u * (5 - 2.2 * z) + T * sp, k, u); }, 72, .10 + .24 * z, .3 + .7 * z, .9 + 1.2 * z, k == n - 2, res); } }
// rows rolling in: h (x, id, u, v)
template <class Fn> void roll (Fn h, int nr = 13, d spd = .6, d H0 = 7, d H1 = 52, d w0 = 38, d w1 = 19, int res = 420) { const d q0 = T * spd; for (int j = 0; j <= nr; ++j) { const d v = (j + fr (q0)) / nr, id = j - floor (q0), y0 = -36 + 118 * pow (v, 1.7), on = cl (v * 7), H = H0 + H1 * pow (v, 1.4); auto f = [=] (d u) { return y0 - H * h ((u - .5) * mix (w0, w1, v) + 60, id, u, v); }; full (f, y0 + 26 * v + 8, juce::Colours::black, res); plt (-124, 124, f, on * (.25 + .75 * v), .7 + 1.4 * v, (int) abs (id) % 5 == 2, res, false); } }
// flames, one in front of the other: h (u, k)
template <class Fn> void fire (Fn h, int n = 4, d H0 = 104, d dH = 22, bool down = false, int res = 420) { for (int k = 0; k < n; ++k) { const d H = H0 - dH * k; glass ([=] (d u) { return down ? -72 + H * h (u, k) : 72 - H * h (u, k); }, down ? -72 : 72, .13 + .14 * k, .5 + .16 * k, 1.1 + .3 * k, k == n - 1, res); } }
// a closed line round the middle: r (turn 0..1)
template <class Fn> void ring (Fn r, d al, d w, bool wh, d fill = 0, d cy = 0, int n = 480, d sx = 1.35, d sy = .95) { juce::Path q; for (int i = 0; i <= n; ++i) { const d u = (d) i / n; const P z = pol (r (u), TAU * u, sx, sy); const P e = pt (z.x, z.y + cy); i ? q.lineTo (e) : q.startNewSubPath (e); } q.closeSubPath(); if (fill > 0) { G->setColour (C (fill, 0)); G->fillPath (q); } if (al > .01) stk (q, al, w, wh, false); }
// every point worked out: 0 = black, 1 = the colour, 2 = white
template <class Fn> void field (Fn f, int nx = 205)
{
    const int ny = nx * 138 / 246; juce::Image im (juce::Image::ARGB, nx, ny, true); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const d v = cl (f (-123 + 246.0 * i / (nx - 1), -69 + 138.0 * j / (ny - 1)), 0, 2); b.setPixelColour (i, j, col.interpolatedWith (juce::Colours::white, (float) cl (v - 1)).withAlpha ((float) cl (v))); } }
    juce::Graphics::ScopedSaveState k (*G); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->drawImage (im, R (-123, -69, 246, 138));
}
d nz (d x, d y) { const d iy = floor (y), ix = floor (x), u = sm (x - ix), v = sm (y - iy); return .5 + .5 * mix (mix (node (ix, 0, iy), node (ix + 1, 0, iy), u), mix (node (ix, 0, iy + 1), node (ix + 1, 0, iy + 1), u), v); }
d fb2 (d x, d y) { return .62 * nz (x, y) + .38 * nz (x * 2.1 + 7, y * 2.1 + 3); }
void tri3 (P a1, P b1, P c1, juce::Colour c) { juce::Path q; q.addTriangle (a1, b1, c1); G->setColour (c); G->fillPath (q); } void quad (P a1, P b1, P c1, P e1, juce::Colour c) { juce::Path q; q.addQuadrilateral (a1.x, a1.y, b1.x, b1.y, c1.x, c1.y, e1.x, e1.y); G->setColour (c); G->fillPath (q); }
// ---- what the modes do to a height ----
d sf (d v) { return sin (v * (1.25 + 6.3 * D)); }                                                      // Sin Fold: over the top it rolls back down, round
d zq (d v) { const d e = mix (.55, .022, pow (D, .55)), th = .27; return sg (v) * sm ((abs (v) - th + e) / (2 * e)); }   // Zero-Square: quiet = nothing, loud = all the way
d thorn (d x, d t, d s, d th, d sharp) { d m = 0; for (int e = -1; e <= 1; ++e) { const d i = floor (x) + e, v = .5 + .5 * node (i, t, s), c = i + .5 + .3 * (hs (i * 3 + s) - .5); if (v > th) m = mx (m, (v - th) / (1 - th) * pow (cl (1 - abs (x - c) / .72), sharp)); } return m; }   // only what is over the edge, as a point
d hold (d u, d n) { return (floor ((u - .5) * n) + .5) / n + .5; } d pts (d lo = 6) { return mix (110, lo, pow (D, .42)); }   // Downsample: fewer and fewer points
d flip (d v) { return v < 0 ? v * mix (1, -1, sm (D)) : v; }                                          // Rectify: what is below swings up
d wrapS (d x, d t, d s, int w) { return Sm (x, t, s, w); }
