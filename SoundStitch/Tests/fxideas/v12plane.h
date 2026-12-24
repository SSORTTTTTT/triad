// The kit of the planes: a plane whose points each have their own heat, a camera, boxes, the hills and the lava (used by v12modes5 and 6)
struct V3 { d x, y, z; }; V3 operator+ (V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; } V3 operator* (V3 a, d k) { return { a.x * k, a.y * k, a.z * k }; }
struct Cam { d yaw = .6, pitch = .42, s = 1, cx = 0, cy = 0; d toward (d x, d z) const { return x * sin (yaw) + z * cos (yaw); } d deep (V3 v) const { return toward (v.x, v.z) * cos (pitch) - v.y * sin (pitch); } P at (V3 v) const { const d x = v.x * cos (yaw) - v.z * sin (yaw), z = toward (v.x, v.z), y2 = v.y * cos (pitch) + z * sin (pitch), f = s / (1 - deep (v) * .0026); return pt (cx + x * f, cy + y2 * f); } };
d fat (d s) { return tanh ((.35 + 3.2 * D) * pow (cl (s), 1.4)) * mix (.72, 1, D); }        // the tube's way: up quickly, then pressed round
juce::Path poly (const std::vector<P>& v, bool closed = true) { juce::Path q; for (size_t i = 0; i < v.size(); ++i) i ? q.lineTo (v[i]) : q.startNewSubPath (v[i]); if (closed) q.closeSubPath(); return q; }
void solidPath (const juce::Path& q, juce::Colour c) { G->setColour (c); G->fillPath (q); }
const juce::Colour ink { 0xff08080a };
template <class H, class B> void plane (H h, int nr, B between, d y0_ = -30, d dy = 86, d A0 = 20, d A1 = 18, bool net = false, d w0 = 86, d w1 = 46, int nc = 260)
{
    std::vector<P> last; for (int j = 0; j <= nr; ++j)
    {
        const d v = j / (d) nr, y0 = y0_ + dy * pow (v, 1.15), w = w0 + w1 * v; std::vector<P> l; l.reserve ((size_t) nc + 1); for (int i = 0; i <= nc; ++i) { const d x = -1 + 2.0 * i / nc; l.push_back (pt (x * w, y0 - h (x, v) * (A0 + A1 * v))); }
        auto f = l; f.push_back (pt (w, y0 + 60)); f.push_back (pt (-w, y0 + 60)); solidPath (poly (f), ink); stk (poly (l, false), .24 + .70 * v, .8 + .8 * v, j == nr - 5, false);
        if (net && ! last.empty()) for (int i = 0; i <= nc; i += 10) ln (last[(size_t) i].x, last[(size_t) i].y, l[(size_t) i].x, l[(size_t) i].y, .14 + .34 * v, .7 + .4 * v); last = l; between (v, y0, w, A0 + A1 * v);
    }
}
auto none = [] (d, d, d, d) {};
struct Idea { const char* n; void (*f)(); }; struct Mode { const char* n; const char* say; Idea i[5]; };
d dome (d r) { return r < 1 ? sqrt (1 - r * r) : 0; }      // half a ball
// one line whose colour follows the heat (0 = dark, 1 = the colour, 2 = white)
void heatLine (const std::vector<P>& v, const std::vector<d>& q, d w) { const int nb = 9; juce::Path b[nb + 1]; for (size_t i = 1; i < v.size(); ++i) { const int k = juce::jlimit (0, nb, (int) (nb * .25 * (q[i] + q[i - 1]) + .5)); b[k].startNewSubPath (v[i - 1]); b[k].lineTo (v[i]); } for (int k = 0; k <= nb; ++k) { if (b[k].isEmpty()) continue; const d h = 2.0 * k / nb; if (h > 1.1) { G->setColour (C (.10 * (h - .8), 0)); G->strokePath (b[k], juce::PathStrokeType ((float) (w * 5), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } G->setColour (shade (h)); G->strokePath (b[k], juce::PathStrokeType ((float) (w * (1 + .25 * mx (0, h - 1))), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
// the plane again, but every point of it has its own heat
template <class H, class Q, class B> void hotPlane (H h, Q heat, int nr, B between, d y0_ = -26, d dy = 84, d A0 = 20, d A1 = 18, bool net = false, d w0 = 86, d w1 = 46, int nc = 200)
{
    std::vector<P> last; for (int j = 0; j <= nr; ++j)
    {
        const d v = j / (d) nr, y0 = y0_ + dy * pow (v, 1.15), w = w0 + w1 * v; std::vector<P> l; std::vector<d> q; for (int i = 0; i <= nc; ++i) { const d x = -1 + 2.0 * i / nc; l.push_back (pt (x * w, y0 - h (x, v) * (A0 + A1 * v))); q.push_back (cl (heat (x, v), 0, 2)); }
        auto f = l; f.push_back (pt (w, y0 + 60)); f.push_back (pt (-w, y0 + 60)); solidPath (poly (f), ink); if (net && ! last.empty()) for (int i = 0; i <= nc; i += 8) { G->setColour (shade (q[(size_t) i] * .62)); G->drawLine (juce::Line<float> (last[(size_t) i], l[(size_t) i]), (float) (.7 + .4 * v)); } heatLine (l, q, .8 + .8 * v); last = l; between (v, y0, w, A0 + A1 * v);
    }
}
// heat rising: wavy threads over (x, y), a = how much
void haze (d x, d y, d hgt, d a, d sd, d wide = 5) { if (a < .02) return; juce::Path p; for (int i = 0; i <= 30; ++i) { const d u = i / 30.0; const P z = pt (x + wide * u * sin (u * 7 - T * 2.6 + sd) + wide * .5 * u * sin (u * 13 - T * 3.4 + sd * 2), y - hgt * u); i ? p.lineTo (z) : p.startNewSubPath (z); } juce::ColourGradient g (C (a, 0), pt (x, y), C (0, 0), pt (x, y - hgt), false); G->setGradientFill (g); G->strokePath (p, juce::PathStrokeType (1.3f)); }
void ball (d x, d y, d r, d lum) { if (r < .3) return; juce::ColourGradient g (shade (lum), pt (x - r * .35, y - r * .45), shade (lum * .10), pt (x + r * .55, y + r * .95), true); G->setGradientFill (g); G->fillEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (pt (x, y))); }
// a box or a slice of a ring standing up: the corners of its floor, its top and its bottom (up = minus)
void prism (const Cam& c, const std::vector<V3>& f, d top, d bot, d lum, d edge, bool wh)
{
    const size_t n = f.size(); d mx0 = 0, mz0 = 0; for (auto& e : f) { mx0 += e.x / (d) n; mz0 += e.z / (d) n; }
    for (size_t i = 0; i < n; ++i) { const V3 a = f[i], b = f[(i + 1) % n]; d nx = b.z - a.z, nz = a.x - b.x; if (nx * ((a.x + b.x) / 2 - mx0) + nz * ((a.z + b.z) / 2 - mz0) < 0) { nx = -nx; nz = -nz; } const d q = c.toward (nx, nz) / (hypot (nx, nz) + 1e-9); if (q < .01) continue; const auto g = poly ({ c.at ({ a.x, top, a.z }), c.at ({ b.x, top, b.z }), c.at ({ b.x, bot, b.z }), c.at ({ a.x, bot, a.z }) }); solidPath (g, shade (.05 + lum * (.12 + .30 * q))); stk (g, edge * .35, .7, false, false); }
    std::vector<P> t; for (auto& e : f) t.push_back (c.at ({ e.x, top, e.z })); const auto g = poly (t); solidPath (g, shade (lum)); stk (g, edge, 1.0, wh, false);
}
std::vector<V3> square (d x, d z, d h) { return { { x - h, 0, z - h }, { x + h, 0, z - h }, { x + h, 0, z + h }, { x - h, 0, z + h } }; }
d together (d x, d z) { return .5 + .30 * sin (x * 2.1 + T * .9) + .20 * sin (z * 2.7 - T * .7 + x); }        // all the boxes move at once, slowly
d pull() { return sm (cl ((mixNow - .2) / .8)); }                                                       // what Mix does
// one peak and one bowl
struct Pair { d px, pz, bx, bz; }; Pair pair() { const d a0 = T * .45; return { -.42 + .05 * cos (a0), .50 + .09 * sin (a0), .42 + .05 * cos (a0 + 2), .52 + .08 * sin (a0 * .8 + 1) }; }
d peak (d r) { return mix (.8 * exp (-r * r * 10), 3.1 * exp (-r * 5.0), D); } d belly (d r, d R0) { return dome (r / R0); }
// the hills of the Tube
struct Hill { d x, z, r, a; }; Hill hl[9]; int nh = 7; void hills (int n = 7, d rate = .9) { nh = n; for (int i = 0; i < n; ++i) hl[i] = { -.82 + 1.64 * i / (n - 1.0) + .04 * sin (T * .3 + i), .5 + .36 * sin (i * 2.3 + .6), .25 + .10 * hs (i + 3), fat (.5 + .5 * sin (T * rate + i * 1.7)) }; }
d hill (d x, d z, d* in = nullptr) { d s = 0, q = 0; for (int i = 0; i < nh; ++i) { const auto& e = hl[i]; const d r = hypot ((x - e.x) * 1.5, (z - e.z) * 1.35) / (e.r * mix (.85, 1.25, D)); if (r < 1) { s = mx (s, e.a * mix (.9, 1.75, D) * pow (1 - r * r, mix (1.0, .42, D))); q = mx (q, e.a * (1 - r * r)); } } if (in) *in = q; return s; }
// the blobs of the lava lamps, over the whole picture
struct Blob { d x, y, r; }; std::vector<Blob> lava (int n = 12, d big = 1) { std::vector<Blob> v; for (int i = 0; i < n; ++i) v.push_back ({ -108 + 216 * (i + .5) / n + 12 * sin (T * .28 + i * 2.1), 88 * (1 - 4 * abs (fr (T * (.045 + .030 * hs (i + 2)) + (i * 7 % n + .5) / n) - .5)), (10 + 10 * hs (i + 8)) * (.80 + .55 * D) * big }); return v; }
struct Sum { d s, gx, gy; }; Sum sum (const std::vector<Blob>& b, d x, d y) { Sum o { 0, 0, 0 }; for (auto& q : b) { const d dx = x - q.x, dy = y - q.y, n = dx * dx + dy * dy + 8, s = q.r * q.r / n; o.s += s; o.gx -= 2 * dx * s / n; o.gy -= 2 * dy * s / n; } const d e1 = (.55 + .85 * D) * exp ((y - 72 + 5 * sin (x / 27 + T * .5)) / 9), e2 = (.35 + .75 * D) * exp (-(y + 72 + 5 * sin (x / 31 - T * .4)) / 9); o.s += e1 + e2; o.gy += (e1 - e2) / 9; return o; }
