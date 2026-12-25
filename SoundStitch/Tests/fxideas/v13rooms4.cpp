// V13 mockups, fourth round (25 Dec, 05:33): the cabinet that stacks out into a wall of speakers with SIZE, a kaleidoscope in the patch of light for Weird, and the reflection (140) for the Spring
#define ROOMS13_LIB3
#include "v13rooms3.cpp"
// ============ CABS: four speakers in a cabinet. SIZE: the next cabinets slide out from behind it, to the side and on top, while the eye walks to the end of the row and looks along it ============
d cabFace (d u, d v, d lag, d id, d far_)     // u, v: -.5 .. .5 over the front of one cabinet
{
    const d X = u * 104, Y = v * 104, e = box (X, Y, 52, 52, 5); if (e <= 0) return -1; d w = .035 + .10 * bright() * cl (.6 - Y * .008); if (e < 4) w += .24 * bright() * gau (e - 3.2, .8 + far_); if (e > 5) { for (int k = 0; k < 4; ++k) { const d cx = (k % 2 ? 1 : -1) * 22.8, cy = (k / 2 ? 1 : -1) * 22.8, grown = mix (15.5, 23.4, sm (K.gain)) * (1 + .035 * push_ (lag + .05 * k)), a1 = (X - cx) / grown, b1 = (Y - cy) / grown; if (a1 * a1 + b1 * b1 < 1) w = .03 + 1.02 * lit (lag + .03 * k) * coneFace (a1, b1, push_ (lag + .05 * k), t * .5 + k + id * 1.7); } w *= 1.18 * mix (weave (X * 1.4, Y * 1.4), 1, cl (.45 + far_ * 2.4 + 1.3 * sm (cl ((K.size - .30) / .4)))); } return w + .34 * bright() * gau (e, .7 + far_);
}
void c221()
{
    const d s = sm (cl ((K.size - .14) / .84)), s1 = sm (cl (s * 1.5)), s2 = sm (cl ((s - .14) / .80)), reach = 26 * pow (s, 2.1), gap = 1.035, rise = 1.035 * sm (cl ((s - .34) / .42)), yaw = 1.02 * s2, away = 1.9 * sm (K.decay) * mix (1, .62, s2), D_ = mix (1.72, .92, s2) + away, cu = mix (0, -.62, s2) - .55 * away * s2, cv = mix (-.02, -.42, s2) - .10 * away + .01 * sin (t * .4), F_ = 124 * 1.35; const d ca = cos (yaw), sa = sin (yaw); const int nc = 26;
    auto hitCab = [=] (d U, d V, d far_) { for (int j = 0; j < 2; ++j) for (int i = 0; i < nc; ++i) { if (reach < .004 && i > 0) break; if (i > reach + 1) break; if (rise < .002 && j > 0) break; const d u = U - mn (i, reach) * gap, v = V + j * rise; if (abs (u) < .5 && abs (v) < .5) { const d r = cabFace (u, v, .055 * i + .04 * j, i + 7 * j, far_); if (r >= 0) return r * (1 - .20 * j * (1 - s1)); } } return -1.0; };
    pix ([=] (d x, d y)
    {
        const d rx = x / F_, ry = y / F_, dx = ca * rx + sa, dz = -sa * rx + ca, tp = dz > .02 ? D_ / dz : 99, tf = ry > 0 ? (.5 - cv) / ry : 99, far_ = cl ((tp - 2.6) / 9); d v = .02 + (1 - s2) * (room (x, mn (y, FLOOR - .1), .65 * bright()) - .02) * (tf > tp ? 1 : .5); const d fade_ = exp (-mx (0, tp - 1.3) * .13);
        if (tp < tf) { const d r = hitCab (cu + dx * tp, cv + ry * tp, far_); if (r >= 0) return mix (.02, r, mix (1, fade_, s2)); return v + .10 * bright() * s2 * exp (-mx (0, -(cv + ry * tp) - 1.55) * 2.2) * fade_ * (cu + dx * tp > -.6 ? 1 : 0); }
        // the floor in front: it shows the row again, and the light of the speakers lies on it
        const d U = cu + dx * tf, Zf = D_ - dz * tf; d m = .02 + .26 * bright() * exp (-mx (0, Zf) * mix (5.0, 3.0, s2)) * (U > .56 + reach * gap ? exp (-(U - .56 - reach * gap) * 5) : U > -.56 ? 1 : exp (-(-.56 - U) * 5)) * (.55 + mix (.2, 1.1, K.gain) * hit (.05 * mx (0, U))) * exp (-mx (0, tf - 1.3) * .13); if (tp < 90) { const d mr = hitCab (cu + dx * tp, 1 - (cv + ry * tp), far_ + .15); if (mr >= 0) m += .34 * mr * exp (-mx (0, Zf) * 2.6) * mix (1, fade_, s2); } return m + (1 - s2) * .22 * bright() * gau (x, 52) * exp (-mx (0, y - 45) / 12);
    });
}

// ============ WEIRD: a kaleidoscope in the patch of light on the wall ============
// what lies in the kaleidoscope: bits of light that drift about
d bitsOf (d X, d Y) { const d A = amp(); const d a1 = mn (1.15, net (X * .0135 + .5 + .10 * A * sin (t * .11), Y * .0175 + .5 + .08 * A * cos (t * .13), t * .34)), b1 = strips (X * .085 - Y * .12 + t * .32 * A + 1.6 * sin (Y * .05 + t * .21)), c1 = strips (X * .05 + Y * .15 - t * .24 * A + 2.0); return .10 + .85 * a1 + .42 * b1 * (.35 + a1) + .22 * c1; }
// folded: n mirrors round the middle; it turns, and a note gives it a push
d turnOf (d k = 1) { return k * (t * .10 * amp() + .85 * boing (2.6, 1.2)); }
d folded (d X, d Y, d n, d turn) { const d r = hypot (X, Y), a1 = TAU / n; d th = atan2 (Y, X) + turn; th = abs (fr (th / a1) - .5) * a1; return bitsOf (r * cos (th) + 9 * sin (t * .17), r * sin (th) + 5 * cos (t * .14)); }
// the number of mirrors changes from note to note, one picture melts into the next
d changing (d X, d Y, const d* ns, int nn, d turn) { const d q = (t - K.pre * 1.1) / EVERY; const int k = (int) floor (q); const d f = sm (cl ((q - k) * EVERY / (.35 + 1.4 * K.attack))); const d a1 = ns[((k - 1) % nn + nn) % nn], b1 = ns[(k % nn + nn) % nn]; if (f >= 1) return folded (X, Y, b1, turn); return mix (folded (X, Y, a1, turn), folded (X, Y, b1, turn), f); }
const d six[] { 6, 4, 8, 5, 10, 3 };
void source (d x, d y, d s0, d& v) { const d z = (y - 44) / 25, w = 40 * s0, q = x + 34 - 14 * z; v += edgeOf (q, y, 46, w) + (abs (q) < w + 8 * z ? bright() * (.09 + .5 * strips (q * .05 + 1.8 * amp() * bend (q, y) + t * .3)) * (1 - .6 * z) : 0); }
d leanEdge (d sk, d Y, d w, d h) { return mn (w - abs (sk), h + .10 * sk - abs (Y)); }
d glowPatch (d e, d in) { return in * sm ((e + soft() * .5) / soft()) + .13 * bright() * exp (mn (0, e) / mix (4, 28, K.decay)); }
d shown (d v, d X, d Y) { return lit (.05 + hypot (X, Y) / 500) * v * mix (.62, 1.0, K.decay); }
void x222() { const d s0 = big (.62, 1.28); pix ([=] (d x, d y) { const d X = (x - 14 - 3 * sin (t * .3)) / s0, Y = (y + 16) / s0, sk = X + .30 * Y; d v = .02; if (y < 44) v += glowPatch (leanEdge (sk, Y, 58, 34), shown (changing (sk, Y * 1.15, six, 6, turnOf()), sk, Y)); else source (x, y, s0, v); return v; }); }
void x223()   // the patch itself is cut like a crystal, and cut anew with every note
{
    const d s0 = big (.62, 1.28), q = (t - K.pre * 1.1) / EVERY; const int k = (int) floor (q); const d f = sm (cl ((q - k) * EVERY / (.35 + 1.4 * K.attack))); auto cut = [=] (int kk, d th, d r) { const d n = six[(kk % 6 + 6) % 6], a1 = TAU / n, h = abs (fr (th / a1) - .5) * 2, R1 = 25 + 9 * hs (kk + 3.0), R2 = 41 + 7 * hs (kk + 7.0), R3 = 30 + 12 * hs (kk + 5.0); const d R_ = h < .5 ? mix (R1, R3, h * 2) : mix (R3, R2, h * 2 - 1); return R_ - r; };
    pix ([=] (d x, d y) { const d X = (x - 12) / s0, Y = (y + 15) / s0, sk = (X + .28 * Y) * .84; d v = .02; if (y < 44) { const d r = hypot (sk, Y), th = atan2 (Y, sk) + turnOf (.6); v += glowPatch (mix (cut (k - 1, th, r), cut (k, th, r), f) * .9, shown (changing (sk, Y, six, 6, turnOf (.6)), sk, Y)); } else source (x, y, s0, v); return v; });
}
void x224()   // three mirrors: the picture repeats in triangles all over the patch
{
    const d s0 = big (.62, 1.28), side = 25 + 5 * sin (t * .19) * amp() + 7 * boing (3.0, 1.2), h = side * sqrt (3.0) / 2, a1 = turnOf (.35); pix ([=] (d x, d y) { const d X = (x - 14 - 3 * sin (t * .3)) / s0, Y = (y + 16) / s0, sk = X + .30 * Y; d v = .02; if (y < 44) { const d e = leanEdge (sk, Y, 58, 34); if (e > -14) { d px = sk * cos (a1) - Y * 1.1 * sin (a1), py = sk * sin (a1) + Y * 1.1 * cos (a1); for (int i = 0; i < 9; ++i) { if (py < 0) py = -py; const d n1x = sqrt (3.0) / 2, n1y = .5, c1 = side * sqrt (3.0) / 4, d1 = px * n1x + py * n1y - c1, d2 = -px * n1x + py * n1y - c1; if (d1 <= 0 && d2 <= 0) break; if (d1 > 0) { px -= 2 * d1 * n1x; py -= 2 * d1 * n1y; } else { px += 2 * d2 * n1x; py -= 2 * d2 * n1y; } } juce::ignoreUnused (h); const d edge_ = mn (py, mn (side * sqrt (3.0) / 4 - (px * sqrt (3.0) / 2 + py * .5), side * sqrt (3.0) / 4 - (-px * sqrt (3.0) / 2 + py * .5))); v += glowPatch (e, shown (bitsOf (px * 1.5 + 12 * sin (t * .13), py * 1.7 + 10 * cos (t * .11)) + .22 * gau (edge_, .7), sk, Y)); } else v += glowPatch (e, 0); } else source (x, y, s0, v); return v; });
}
void x225()   // it leans in the corner: half on the wall, half on the floor
{
    const d s0 = big (.62, 1.22), Y0 = 24; pix ([=] (d x, d y) { d v = .02; d X, Y; const d swing = 4 * amp() * sin (t * .28); if (y < Y0) { X = (x - 4 + swing) / s0 + .36 * (y - Y0) / s0; Y = (y - Y0) / s0; v += .75 * beam (x, y, 30) * bright() * .5; } else { const d z = (y - Y0) / 45, pers = 1 + .42 * z; X = (x - 4 + swing - 26 * z) / s0 / pers; Y = (y - Y0) / s0 * 1.7; } const d yc = 4, sk = X, Yy = Y - yc; const d e = mn (52 - abs (sk), 46 - abs (Yy)); v += glowPatch (e, shown (changing (sk, Yy * .92, six, 6, turnOf (.8)), sk, Yy) * (y < Y0 ? 1 : .78)); return v - .10 * bright() * gau (y - Y0, .8) * sm ((e + 2) / 4) + (e < 0 ? .10 * bright() * gau (y - Y0, 1.0) * gau (x, 100) : 0); });
}
void x226()   // the patch and its copies, mirrored round one point; they drift out and fold back
{
    const d s0 = big (.60, 1.20), open = 9 + 9 * (.5 + .5 * sin (t * .32)) * amp() + 20 * mx (0, boing (2.4, 1.3)); const d n = 6, a1 = TAU / n, turn = turnOf (.8); pix ([=] (d x, d y) { const d X0 = (x - 2) / s0, Y0_ = (y + 12) / s0 * 1.06, r = hypot (X0, Y0_); d v = .02; if (y < 47) { d th = atan2 (Y0_, X0) + turn; th = abs (fr (th / a1) - .5) * a1; const d X = r * cos (th), Y = r * sin (th), Xx = X - 20 - open, Yy = Y + 1 + .30 * Xx; const d e = mn (17 - abs (Xx), 13 - abs (Yy)); v += glowPatch (e, shown (bitsOf (X * 1.25, Y * 1.5 + 3 * sin (t * .2)), X, Y)); } else { const d z = (y - 47) / 22; v += .10 * bright() * gau (x, 70 * s0) * (1 - z) + edgeOf (x, y, 49, 52 * s0) + (abs (x) < 52 * s0 + 8 * z ? bright() * (.08 + .45 * strips (x * .05 + 1.8 * amp() * bend (x, y) + t * .3)) * (1 - .6 * z) : 0); } return v; });
}
void x227()   // the pattern grows out of the patch and over the wall: DECAY lets its arms reach further and further, up to the whole wall
{
    const d s0 = big (.62, 1.28), q = q0(), dc = pow (K.decay, 1.15), come = (1 - exp (-q * 1.9)) * exp (-q / (.7 + 7 * dc)), reach_ = 5 + (30 + 210 * dc) * come * mix (.6, 1.25, K.gain), strong = mix (.40, 1.25, dc) * mix (.55, 1, come); const d turn = turnOf(); const int kk = (int) floor ((t - K.pre * 1.1) / EVERY); const d n = six[(kk % 6 + 6) % 6];
    pix ([=] (d x, d y) { const d X = (x - 14 - 3 * sin (t * .3)) / s0, Y = (y + 16) / s0, sk = X + .30 * Y; d v = .02; if (y < 44) { const d e = leanEdge (sk, Y, 40, 26), pic = shown (changing (sk, Y * 1.15, six, 6, turn), sk, Y); v += glowPatch (e, pic); const d out = 1 - sm ((e + soft() * .5) / soft()); if (out > 0) { const d th = atan2 (Y * 1.15, sk) + turn, arm = pow (.5 + .5 * cos (n * th), 1.6), r = mx (0, -e), len = reach_ * (.42 + .75 * arm); v += out * strong * pow (pic, 1.55) * exp (-pow (r / len, 1.35)); } } else { source (x, y, s0, v); v += .10 * bright() * come * dc * mn (1, net (x * .010 + .5, y * .03, t * .4)); } return v; });
}

// ============ SPRING: the reflection on the wall (140). A note plucks the plate's edge, and its light swings with it ============
void g228()
{
    const d w = big (46, 108), b1 = boing (6.2, 1.1), b2 = boing (13.5, .7), b3 = boing (4.3, 1.4); auto lift = [=] (d x) { const d u = (x + w) / (2 * w); return u < 0 || u > 1 ? 0.0 : 5.0 * (b1 * sin (PI * u) + .55 * b2 * sin (2 * PI * u + .3)); };
    pix ([=] (d x, d y) { const d y0 = 40 - lift (x) * .8; if (y < y0) { const d q = (y0 - y) / 109; const d sway = 26 * b3 * sin (PI * mn (1, q * 1.1)) + 13 * b1 * sin (2.6 * PI * q) + 8 * b2 * sin (4.4 * PI * q); return .025 + thrown (x - sway * (1 - .25 * q), q * (1 - .30 * b3), 0, w * .84 * (1 + .16 * b1)) * (1 - .75 * exp (-(y0 - y) / 6)); } const d z = (y - y0) / 29; return .03 + edgeOf (x, y, y0 + 2, w) + (abs (x) < w + 12 * z ? bright() * (.10 + .42 * strips (x * .03 + 1.8 * amp() * bend (x, y) + 1.6 * b1 + t * .2)) * (1 - .5 * z) : 0); });
}
struct Look4 { int no; const char* name; void (*f)(); };
const Look4 all4[] { { 221, "Cabs: Size stacks them out", c221 }, { 222, "Weird: a kaleidoscope in the patch of light", x222 }, { 223, "The patch is cut like a crystal", x223 }, { 224, "Three mirrors, triangles all over", x224 }, { 225, "It leans in the corner, half on the floor", x225 }, { 226, "The patch and its copies", x226 }, { 227, "It grows over the wall with every note", x227 }, { 228, "Spring: the reflection, plucked", g228 } };
void inTone4 (juce::Graphics& g, R b, void (*f)()) { const d lo = sm (mn (1, K.tone * 2)), hi = mx (0, K.tone * 2 - 1); const auto c = cC.withMultipliedSaturation ((float) (mix (.10, 1, lo) + .10 * hi)).withMultipliedBrightness ((float) (mix (.60, 1, lo) + .28 * hi)); inBox (g, b, c, [&] { f(); }, 14); }
void tile4 (juce::Graphics& g, R b, const Look4& k) { inTone4 (g, b, k.f); word (g, juce::String (k.no), R (b.getX() + 4, b.getBottom() + 6, 40, 22), bf (14, true), W (.95)); word (g, k.name, R (b.getX() + 40, b.getBottom() + 6, 420, 22), bf (14), W (.62)); }
}
int rooms13d (const juce::File& out, const juce::String& what)
{
    const Knobs start; K = start;
    if (what.contains ("still"))
    {
        { const int bw = 500, bh = 280; auto im = canvas (2 * bw + 48, 3 * (bh + 38) + 74, 2); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colour (0xff050506)); word (g, "Weird", R (18, 10, 400, 44), hf (32), lit (cC)); pxW = bw * 2; t = EVERY * 2 + 1.3; for (int i = 0; i < 6; ++i) tile4 (g, R ((float) (16 + (i % 2) * (bw + 16)), (float) (64 + (i / 2) * (bh + 38)), (float) bw, (float) bh), all4[1 + i]); savePng (im, out.getChildFile ("Convolve Weird 2.png")); }
        { auto im = canvas (4 * 500 + 80, 280 + 60, 1.5); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (1.5f)); g.fillAll (juce::Colour (0xff050506)); pxW = 750; t = 7.6; int k = 0; for (d z : { .12, .38, .60, 1.0 }) { K = start; K.decay = .12; K.size = z; inTone4 (g, R ((float) (16 + k * 516), 16, 500, 280), c221); word (g, "Size " + juce::String (juce::roundToInt (z * 100)) + "%", R ((float) (20 + k * 516), 302, 300, 24), bf (15, true), W (.85)); ++k; } savePng (im, out.getChildFile ("Cabs stack out.png")); }
    }
    if (what.contains ("film")) { K = start; const int cw = 352, ch = 197; pxW = cw; Frames f { out.getChildFile ("weird4") }; f.dir.deleteRecursively(); for (int n = 0; n < 136; ++n) { auto im = canvas (2 * cw + 48, 3 * (ch + 36) + 14, 1); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506)); t = EVERY * 2 + n * .1; for (int i = 0; i < 6; ++i) tile4 (g, R ((float) (16 + (i % 2) * (cw + 16)), (float) (12 + (i / 2) * (ch + 36)), (float) cw, (float) ch), all4[1 + i]); f.add (im); } }
    if (what.contains ("pull"))
    {
        const int bw = 700, bh = 393; pxW = bw; Frames f { out.getChildFile ("pullcabs") }; f.dir.deleteRecursively(); for (int n = 0; n < 130; ++n) { const d q = n * .1; K = start; K.decay = .12; K.size = q < 2 ? .12 : q < 6 ? mix (.12, 1, sm ((q - 2) / 4)) : q < 8.4 ? 1 : mix (1, .12, sm ((q - 8.4) / 4)); t = 6.8 + q; auto im = canvas (bw + 40, bh + 110, 1); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506)); inTone4 (g, R (20, 90, (float) bw, (float) bh), c221); const bool on = (q > 1.9 && q < 6.1) || (q > 8.3 && q < 12.5); word (g, "Size", R (100, 18).withCentre (pt (bw / 2 + 20, 13)), bf (13, on), W (on ? .95 : .6), M); ss::ui::nightui::drawKnob (g, pt (bw / 2 + 20, 47), 18, (float) K.size, cC, on ? 1.0f : 0.0f, (float) (PI * 1.25), (float) (PI * 2.75)); word (g, juce::String (juce::roundToInt (K.size * 100)) + "%", R (100, 18).withCentre (pt (bw / 2 + 20, 79)), bf (13, true), on ? lit (cC) : W (.9), M); f.add (im); }
    }
    if (what.contains ("grid")) for (auto& k : all4)
    {
        if (! what.contains ("-" + juce::String (k.no))) continue; const int cw = 372, ch = 208, H1 = ch + 50; pxW = cw; Frames f { out.getChildFile ("grid" + juce::String (k.no)) }; f.dir.deleteRecursively(); static const char* names[] { "Size", "Decay", "Mix", "Tone", "Damp", "Gain", "Attack", "Pre-delay" };
        for (int n = 0; n < 102; ++n)
        {
            auto im = canvas (2 * cw + 44, 4 * H1 + 52, 1); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506)); word (g, juce::String (k.no), R (18, 10, 60, 28), hf (22), lit (cC)); word (g, k.name, R (66, 10, 640, 28), hf (22), W (.9)); const d q = n * .1; t = EVERY * 2 + q;
            for (int m = 0; m < 8; ++m) { K = start; if (k.no == 221) { K.size = .12; K.decay = .12; } d* v[] { &K.size, &K.decay, &K.mix, &K.tone, &K.damp, &K.gain, &K.attack, &K.pre }; const d u = q < .6 ? 0 : q < 5.8 ? (q - .6) / 5.2 : q < 7.4 ? 1 : 1 - sm ((q - 7.4) / 2.6); *v[m] = u; const R b ((float) (14 + (m % 2) * (cw + 16)), (float) (48 + (m / 2) * H1), (float) cw, (float) ch); inTone4 (g, b, k.f); ss::ui::nightui::drawKnob (g, pt (b.getX() + 20, b.getBottom() + 21), 11, (float) u, cC, .6f, (float) (PI * 1.25), (float) (PI * 2.75)); word (g, names[m], R (b.getX() + 44, b.getBottom() + 11, 120, 20), bf (14.5, true), W (.92)); word (g, juce::String (juce::roundToInt (u * 100)) + "%", R (b.getX() + 130, b.getBottom() + 11, 80, 20), bf (13), u > .02 ? lit (cC) : W (.45)); }
            f.add (im);
        }
    }
    return 0;
}
}
