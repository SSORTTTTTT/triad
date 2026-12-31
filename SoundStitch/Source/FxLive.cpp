#include "FxLive.h"
#include "FxKit.h"
#include "Filters.h"
#include "FxSpaces.h"
#include <complex>
// The effects' pictures as Thomas chose them (24 Dec, V12): every knob does its own thing to them. See FxLive.h
namespace ss::ui::live
{
thread_local juce::Colour col;   // (FxKit.h)
namespace
{
using R = juce::Rectangle<float>;
// ---- V15: how a note moves the pictures (his picks from twenty ways each, 26 Dec): seconds since the last four, how loud it is, how far the knobs let it move ----
struct Beat { d age[4] { 9, 9, 9, 9 }, level = 0, rush = 0, much = 0, play = -1, loud = 0; int count = 0; const std::vector<float>* past = nullptr; d pastAt = 0; }; thread_local Beat beat;
d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
d struck (d in = .012, d out = .20) { d s = 0; for (d t : beat.age) if (t > 0) s += (1 - exp (-t / in)) * exp (-t / out); return beat.much * tanh (1.25 * s); }   // up at once, then away: 0..1
void solid2 (const juce::Path& q, juce::Colour c) { G->setColour (c); G->fillPath (q); }
// the Chorus (1746, his 30 Dec, 00:07: "honestly perfect"): the louder the sound, the higher the waves and the brighter their light; a note makes them jump. The height goes by how loud it is against the last seconds, the light by how loud it really is. high: how high the waves are (1: as DEPTH has them), light: how bright. Nothing plays: as DEPTH and MIX have them, a little calmer
struct Swell { d high = 1, light = 1, extra = 0; }; Swell swell() { if (beat.play < 0) return {}; d hit = 0; for (d a : beat.age) if (a > 0) hit += (1 - exp (-a / .010)) * exp (-a / .17); const d l = cl (.50 * pow (cl (beat.level), 1.4) + .62 * hit), k = cl (beat.much * 2.2), p = beat.play, b = cl (.45 * l + .55 * beat.loud); return { mix (1, mix (1 + .30 * l, .49 + 1.38 * l, p), k), mix (.84 + .24 * b, .58 + .51 * b, p), k * l }; }
d loudBefore (d ago) { if (beat.past == nullptr || beat.past->size() < 2) return 0; const auto& q = *beat.past; const d x = (d) q.size() - 1 - (ago * 60 - beat.pastAt) - 1; if (x < 0) return 0; const size_t i = (size_t) mn (x, (d) q.size() - 2); return mix (q[i], q[i + 1], cl (x - (d) i)); }
// ---- Saturation, in a field of dots: how bright and how large each of them is says h (x, y). V13: every type has its own picture (his picks, 25 Dec). Tube: spots, MIX brings in one for every 20 %. Tape (235): a long
// tape folded to and fro. Transformer (241): the field between two coils. WARMTH makes all of it larger and brighter, DRIVE bends it out of shape, COLOR lifts one side (left the lows, right the highs), FUZZ makes the
// dots crackle where it is bright, STEREO pulls it into a left and a right one ----
struct Satur { d drive, warm, m, color, fuzz, stereo, T; };
d wobble (const Satur& q, d x, d y, d ph = 0) { return q.drive * (.55 * sin (x * .055 + y * .031 + q.T * .9 + ph) + .45 * sin (y * .083 - x * .024 - q.T * .7 + ph * 1.7)); }
d onEdge (d e, d s = 2.2) { return sm ((e + s * .5) / s); } d bump (d x, d w) { return exp (-(x * x) / (w * w)); }
struct Spots { d X[5], Y[5], on[5]; };
d spots (const Satur& q, const Spots& s, d x, d y)
{
    d h = 0; for (int k = 0; k < 5; ++k)
    {
        if (s.on[k] <= 0) continue; const d r0 = 13 + 17 * q.warm, dx = x - s.X[k], dy = y - s.Y[k]; if (dx * dx + dy * dy > r0 * r0 * mx (22, 5.4 * pow (1 + .92 * q.drive, 2))) continue; const d th = atan2 (dy, dx), c = k * 2.1;
        const d shape = 1 + q.drive * (.42 * sin (2 * th + c + TAU * q.T * .10) + .30 * sin (3 * th - c * 1.7 - TAU * q.T * .15) + .20 * sin (5 * th + c * .6 + TAU * q.T * .21)), r = r0 * mx (.22, shape); h += s.on[k] * exp (-(dx * dx + dy * dy) / (r * r));
    }
    return h * mix (.50, 1.30, q.warm);
}
d foldedTape (const Satur& q, d x, d y)
{
    const d swing = sin (TAU * q.T * .2) + .25 * sin (TAU * q.T * .46 + 1), u0 = q.T * .16 + .10 * swing, s = mix (.82, 1.14, q.warm), Y = y + 12 * wobble (q, x, y), row = (Y + 62) / 15.5, k = floor (row), f = (row - k) - .5, dir = (int) (k + 40) % 2 ? 1 : -1, X = x + 5 * wobble (q, y, x, 1); d h = 0;
    if (k >= 0 && k < 8) h = bump (f, .30 * s) * onEdge (92 + 5 * sin (q.T + k) - abs (X), 5) * (.38 + .62 * pow (.5 + .5 * sin (dir * X * .042 + k * 2.6 - u0 * 12), 2));
    for (int e = 0; e < 7; ++e) { const d yc = -62 + 15.5 * (e + 1); if (abs (Y - yc) > 18) continue; const int sd = e % 2 ? -1 : 1; const d xs = sd * (92 + 5 * sin (q.T + k)); if ((X - xs) * sd > 0) h = mx (h, .75 * bump (hypot (X - xs, Y - yc) - 7.7, 3.4 * s)); }
    return h;
}
d coilField (const Satur& q, d x, d y)
{
    const d away = mn (1, hypot (x, y) / 40), s = mix (.82, 1.14, q.warm), X = x + 17 * away * wobble (q, x, y), Y = y + 17 * away * wobble (q, y, x, 1); d h = 0; for (int k = -1; k <= 1; k += 2) h = mx (h, .95 * onEdge (9 * s - hypot (X - k * 24, Y * .55)));
    const d r1 = hypot (X - 24, Y), r2 = hypot (X + 24, Y), u = (atan2 (Y, X - 24) - atan2 (Y, X + 24)) / TAU * 14 - q.T * .5; return mx (h, mix (.70, 1.05, q.drive) * pow (.5 + .5 * cos (TAU * u), mix (3.6, 2.2, q.drive)) * exp (-mn (r1, r2) / mix (55, 100, q.warm)));
}
void saturation (const std::vector<d>& v, d T, int mode)
{
    const d flare = mode == 0 ? .5 * struck() : mode == 1 ? .4 * struck() : .5 * struck(); const d bend = mode == 1 ? struck (.02, .26) : 0; if (mode != 1) T += 1.4 * beat.rush;   // Tape: it rushes on (604). Tube: its spots bend out of shape (655). Transformer: the field runs on (674)
    const Satur q { mn (2.3, v[0] + 1.7 * bend), v[1], v[2], v[3], v[4], v[5], std::fmod (T, 6283.18530718) }; static const d X0[] { -68, 6, 64, -22, 86 }, Y0[] { -16, 24, -24, -34, 30 }; Spots s; for (int k = 0; k < 5; ++k) { s.on[k] = sm (cl ((q.m - .20 * k) / .10)); s.X[k] = X0[k] + 8 * sin (TAU * (q.T * .14 + hs (k))); s.Y[k] = Y0[k] + 7 * sin (TAU * (q.T * .14 + hs (k + 7))); }
    const d much = mode == 1 ? 1 : mix (.60, 1.32, q.warm) * pow (q.m, .55), off = 26 * (q.stereo - .5), wide = abs (q.stereo - .5) * 2; auto at = [&] (d x, d y) { return mode == 0 ? foldedTape (q, x, y) : mode == 1 ? spots (q, s, x, y) : coilField (q, x, y); };
    for (int i = -30; i <= 30; ++i) for (int j = -17; j <= 17; ++j)
    {
        const d x = i * 4.1, y = j * 4.1; d h = at (x + off, y); if (wide > .01) h = mx (h * mix (1, .92, wide), .72 * at (x - off, y) * cl (wide * 5)); h *= much * (1 + 1.5 * (q.color - .5) * mx (-1, mn (1, x / 95)));
        if (q.fuzz > .005) { const d r1 = hs (floor (x * 3.1) * 1.7 + floor (y * 3.1) * 91.3 + floor (q.T * 11) * 7.7), r2 = hs (floor (x * 2.7) * 3.3 + floor (y * 2.9) * 37.1 + floor (q.T * 13) * 5.1); h = h * (1 + 1.5 * q.fuzz * (r1 - .5)) + q.fuzz * .85 * pow (r2, 9) * (.25 + 1.2 * cl (h * 1.6)); }
        h = cl (h * (1 + flare)); if (h > .5) hal (x, y, 5, .40 * (h - .35)); const d R0 = 1.5 * (.5 + .65 * h); dt (x, y, R0, .13 + .87 * h); if (h > .74) dt (x, y, R0, (h - .74) / .26, 1);
    }
}
// ---- Compressor (565, a press comes down): the sound runs through it. With every note two plates come in from above and below, as far as THRESHOLD lets them, and what stands over them is pushed back: RATIO how hard.
// GAIN makes what comes out larger. V16: Punchy and Glue have pictures of their own ----
void punchy (const std::vector<d>&, d), glue (const std::vector<d>&, d), cushions (const std::vector<d>&, d), roundTubes (const std::vector<d>&, d), sparks (const std::vector<d>&, d);
void compressor (const std::vector<d>& v, d T, int mode)
{
    if (mode == 1) { punchy (v, T); return; } if (mode == 2) { glue (v, T); return; } if (mode == 3) { cushions (v, T); return; } if (mode == 4) { roundTubes (v, T); return; } if (mode == 5) { sparks (v, T); return; }
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.1 * v[2], secs = 1.9, press = cl (1.1 * struck (.018, .26)), plate = mix (66, Th + 1, press); const int n = 104;
    for (int i = 0; i <= n; ++i)
    {
        const d u = i / (d) n, x = -124 + 248 * u, ago = secs * (1 - u), e = 64 * pow (loudBefore (ago), .9) * (.80 + .20 * hs (floor ((T - ago) * 54) + 400)); const bool over = e > plate; const d o = mn (66, (over ? plate + (e - plate) / rt : e) * g);
        if (e < .6) { ln (x, -.6, x, .6, .4, 1.4); continue; } ln (x, -o, x, o, over ? 1 : .55, 1.7); if (over) for (int q = -1; q <= 1; q += 2) ln (x, q * mx (0, o - 3), x, q * o, 1, 1.9, 1);
    }
    for (int q = -1; q <= 1; q += 2) { G->setGradientFill (juce::ColourGradient (C (.50, 0), pt (0, q * plate), C (.12, 0), pt (0, q * 72), false)); G->fillRect (R (-124, (float) (q > 0 ? plate : -72), 248, (float) (72 - plate))); ln (-124, q * plate, 124, q * plate, 1, 2.0, 1); }
}
void plates (d plate, d al = 1) { for (int q = -1; q <= 1; q += 2) { G->setGradientFill (juce::ColourGradient (C (.50 * al, 0), pt (0, q * plate), C (.12 * al, 0), pt (0, q * 72), false)); G->fillRect (R (-124, (float) (q > 0 ? plate : -72), 248, (float) mx (0, 72 - plate))); ln (-124, q * plate, 124, q * plate, al, 2.0, 1); } }
// Punchy (659, from the Triad chat's three, his pick): columns. The first moment of every hit gets through, white and tall; then the plates slam in and hold the rest of it down
void punchy (const std::vector<d>& v, d)
{
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.1 * v[2], secs = 2.0, top = 62.4, soft = pow (1 / rt, 1.6), bite = 1 - 1 / rt; const int n = 69;
    // where the hits are is read from how loud it was, so every one of them keeps its white columns as long as it can be seen: seconds since the last one, for every moment
    std::vector<d> since; if (beat.past != nullptr) { const auto& q = *beat.past; d t = 9; for (size_t i = 0; i < q.size(); ++i) { const d was = i > 2 ? mn (q[i - 1], mn (q[i - 2], q[i - 3])) : i > 0 ? q[i - 1] : q[i]; t += 1 / 60.0; if (q[i] > .14 && q[i] > was * 1.3 + .06 && t > .085) t = 0; since.push_back (t); } }
    auto sinceHit = [&] (d ago) { if (since.empty()) return 9.0; const d x = (d) since.size() - 1 - (ago * 60 - beat.pastAt); const int i = (int) mn (floor (x), (d) since.size() - 1); return i < 0 ? 9.0 : since[(size_t) i] + (x - i) / 60; };
    auto high = [&] (d ago) { return 4 + 60 * pow (loudBefore (mx (0, ago)), .9); }; auto column = [&] (d x, d h, d w, const juce::Colour& c) { G->setColour (c); G->fillRoundedRectangle (R ((float) w, (float) (2 * h)).withCentre (pt (x, 0)), .8f); };
    for (int i = 0; i <= n; ++i)
    {
        const d u = i / (d) n, x = -123 + 246 * u, ago = secs * (1 - u), e = high (ago), t = sinceHit (ago);
        if (const d most = mx (e, mx (high (ago - .017), high (ago - .034))); t < .055 && most > .8 * Th) { column (x, mn (top, mn (top + 6, most * 1.12 * g) - 90 * t), 2.25, C (1, 1)); continue; }
        const bool over = e > Th; column (x, mn (top, (over ? mix (Th * (.92 + .10 * hs (i)), e, soft) : e) * g), 1.75, C (over ? .95 : .55, 0));
    }
    // the plates: open while a hit gets through, in at once behind it, then slowly out again; under a long loud sound they stay in
    d least = 99; for (int k = 0; k < 14; ++k) least = mn (least, high (k / 60.0)); const d s0 = sinceHit (0), hit = s0 < .055 ? 0 : exp (-(s0 - .055) / .20) * (1 - exp (-(s0 - .055) / .010)), loud = [&] { d m = 0; for (int k = 0; k < 24; ++k) m = mx (m, high (k / 60.0)); return m; }(), hold = mx (hit * cl ((loud - .8 * Th) / 6), s0 < .055 ? 0 : .83 * cl ((least - Th) / 8)) * mn (1, 1.13 * bite), plate = mix (top, mn (top, Th), hold);
    for (int q = -1; q <= 1; q += 2) { G->setGradientFill (juce::ColourGradient (C (.42, 0), pt (0, q * plate), C (.06, 0), pt (0, q * 69), false)); G->fillRect (R (-124, (float) (q > 0 ? plate : -70), 248, (float) (70 - plate))); ln (-124, q * plate, 124, q * plate, 1, 1.7, 1); }
}
// Glue (1506, bars like hills): the plates come down slowly and stay a while, the bars rise and fall like hills; everything moves together
void glue (const std::vector<d>& v, d T)
{
    const d Th = mix (9, 61, v[0]), rt = 1 + 19 * v[1] * v[1], g = 1 + 1.1 * v[2], secs = 1.9; const int n = 104; d env = 0; if (beat.past != nullptr) for (float q : *beat.past) env += (q - env) * (1 - exp (-1 / (60 * (q > env ? .14 : .75))));
    const d hold = cl ((env - .08) / .33) * (1 - 1 / rt) * 1.1, plate = mix (66, Th + 2, sm (hold)); auto soft = [] (d ago) { d a = 0, w = 0; for (int k = -24; k <= 24; ++k) { const d q = gau (k, 11); a += q * loudBefore (cl (ago + k * .0125, 0, 2.1)); w += q; } return a / w; };
    for (int i = 0; i <= n; ++i)
    {
        const d u = i / (d) n, x = -124 + 248 * u, ago = secs * (1 - u), o = mn (plate - 1.5, 62 * tanh (1.71 * g * soft (ago)) * (.94 + .06 * hs (floor ((T - ago) * 54) + 400)) * (1 - .25 * hold) + 4); auto c = juce::ColourGradient (C (1, 0), pt (x, -o), C (1, 0), pt (x, o), false); c.addColour (.5, C (.22, 0)); G->setGradientFill (c); G->drawLine ((float) x, (float) -o, (float) x, (float) o, 1.7f);
        if (o > plate - 7) for (int q = -1; q <= 1; q += 2) ln (x, q * (o - 3), x, q * o, 1, 1.9, 1);
    }
    plates (plate);
}
// V18: Smooth, Tube and Fast share one waveform (his 30 Dec, 03:43, from Fast's 1783): fine needles, white at the tip where they are held down. What holds them is each type's own
struct Needles
{
    static constexpr int many = 150; static constexpr d secs = 1.9; d T, Th, rt, g; Needles (const std::vector<d>& v, d t) : T (t), Th (mix (9, 61, v[0])), rt (1 + 19 * v[1] * v[1]), g (1 + 1.1 * v[2]) {}
    struct One { d x, ago, no, e; }; One at (int i) const { const d ago = secs * (1 - (i + .5) / many), no = floor ((T - ago) * many / secs + 4000); return { -124 + 248 * (i + .5) / many, ago, no, 70 * pow (loudBefore (ago), .84) * (.62 + .42 * hs (std::fmod (no, 9973) * 1.37)) }; }
    d high (d ago) const { return 70 * pow (loudBefore (mx (0, ago)), .84); }
    void draw (const One& q, d o, bool cut) const { if (o < .7) { ln (q.x, -.6, q.x, .6, .4, 1); return; } juce::ColourGradient f (C (cut ? 1 : .8, 0), pt (0, -o), C (cut ? 1 : .8, 0), pt (0, o), false); f.addColour (.5, C (.30, 0)); G->setGradientFill (f); G->fillRect (R (1.0f, (float) (2 * o)).withCentre (pt (q.x, 0))); if (cut) for (int s = -1; s <= 1; s += 2) ln (q.x, s * (o - 2.6), q.x, s * o, 1, 1.25, 1); }
};
// how loud it was, followed at a speed of its own (seconds up, seconds down): one value for each that is kept, and read like loudBefore
std::vector<d> followed (d up, d down, d from = 0) { std::vector<d> v; if (beat.past == nullptr) return v; d e = 0; for (float q : *beat.past) { const d w = cl ((q - from) / (1 - from)); e += (w - e) * (1 - exp (-1 / (60 * (w > e ? up : down)))); v.push_back (e); } return v; }
d readBefore (const std::vector<d>& q, d ago) { if (q.size() < 2) return 0; const d x = (d) q.size() - 1 - (ago * 60 - beat.pastAt) - 1; if (x < 0) return q.front(); const size_t i = (size_t) mn (x, (d) q.size() - 2); return mix (q[i], q[i + 1], cl (x - (d) i)); }
// Fast (1783): cut off at once; what is cut off flies away as sparks
void sparks (const std::vector<d>& v, d T)
{
    const Needles w (v, T); const d top = mn (66, w.Th * w.g); for (int i = 0; i < Needles::many; ++i)
    {
        const auto q = w.at (i); const bool cut = q.e > w.Th; w.draw (q, mn (66, (cut ? w.Th + (q.e - w.Th) / (w.rt * w.rt) : q.e) * w.g), cut); if (! cut) continue;
        if (const d fly = q.ago / .34; fly < 1 && hs (std::fmod (q.no, 9973) * 2.9) > .35) for (int s = -1; s <= 1; s += 2) { const d y = top + 3 + 38 * (1 - pow (1 - fly, 2)) * (.45 + .55 * hs (std::fmod (q.no, 9973) * 5.3 + s)); if (y < 68) ln (q.x, s * y, q.x, s * (y + (q.e - w.Th) * .20 * (1 - fly) + 1), .95 * (1 - fly), 1.1, 1 - fly); }
    }
    for (int s = -1; s <= 1; s += 2) ln (-124, s * top, 124, s * top, .55 + .45 * loudBefore (0), 1.0);
}
// Smooth (1786): between two cushions that lie on the sound and give way where it is loud
void cushions (const std::vector<d>& v, d T)
{
    const Needles w (v, T); constexpr int n = 124; const d much = .10 + .55 / w.rt; const auto env = followed (.06, .55, .22); const d hold = readBefore (env, 0); auto lim = [&] (d e) { return mn (64, (e < w.Th ? e : w.Th + (e - w.Th) * much) * w.g); };
    std::vector<d> y ((size_t) n + 1), c ((size_t) n + 1); for (int i = 0; i <= n; ++i) { d s = 0, m = 0; for (int k = -7; k <= 7; ++k) { const d q = gau (k, 3.5); s += q * loudBefore (cl (w.secs * (1 - i / (d) n) + k * .010, 0, 2.1)); m += q; } y[(size_t) i] = lim (73 * pow (s / m, .84)); }
    const d edge0 = mn (62, w.Th * w.g); for (int i = 0; i <= n; ++i) { d s = 0, m = 0; for (int k = -16; k <= 16; ++k) { const d q = gau (k, 9); s += q * y[(size_t) juce::jlimit (0, n, i + k)]; m += q; } c[(size_t) i] = mx (y[(size_t) i] + 3.5, mix (mx (58, edge0 + 4), mx (s / m + 6, edge0 + 2), .35 + .65 * hold)); }
    auto edge = [&] (int side, bool out) { juce::Path q; for (int i = 0; i <= n; ++i) { const auto z = pt (-124 + 248.0 * i / n, side * c[(size_t) i]); i ? q.lineTo (z) : q.startNewSubPath (z); } if (out) { q.lineTo (pt (124, side * 74)); q.lineTo (pt (-124, side * 74)); q.closeSubPath(); } return q; };
    for (int s = -1; s <= 1; s += 2) { G->setGradientFill (juce::ColourGradient (C (.42 + .16 * hold, 0), pt (0, s * 28), C (.06, 0), pt (0, s * 74), false)); G->fillPath (edge (s, true)); G->setColour (C (.95, .10 + .5 * hold)); G->strokePath (edge (s, false), juce::PathStrokeType (1.5f, juce::PathStrokeType::curved)); }
    for (int i = 0; i < Needles::many; ++i) { const auto q = w.at (i); const d u = (i + .5) / Needles::many * n; const size_t j = (size_t) mn (floor (u), n - 1); w.draw (q, mn (lim (q.e), mix (c[j], c[j + 1], u - (d) j) - 2.2), q.e > w.Th); }
}
// Tube (1790): the waveform runs through a row of round tubes. They glow where it is loud, and get shorter and hold it down when it stays loud; they are in no hurry to let go
void roundTubes (const std::vector<d>& v, d T)
{
    const Needles w (v, T); constexpr int n = 21, inside = 5; constexpr d step = 11.9, wide = 9.4; const auto env = followed (.05, 1.1, .20), slow = followed (.012, .16); const d hold = readBefore (env, 0), low = mn (60, w.Th * w.g + 2), top = mix (66, juce::jlimit (12.0, 60.0, mix (66, low, .35 + .65 * (1 - 1 / w.rt))), sm (cl (hold * 1.15)));
    for (int i = 0; i < n; ++i)
    {
        const d x = (i - (n - 1) / 2.0) * step, ago = w.secs * (1 - (i + .5) / n), l = cl (readBefore (slow, ago)); const auto b = R ((float) wide, (float) (2 * top)).withCentre (pt (x, 0)); G->setColour (C (.10 + .22 * l, 0)); G->fillRoundedRectangle (b, (float) (wide / 2));
        for (int k = 0; k < inside; ++k)   // (they end where the round end of the tube begins: the ones at the sides a little earlier)
        {
            const d off = (k - 2) * 1.75, a = ago - (k - 2) * w.secs / n / inside, no = floor ((T - a) * Needles::many / w.secs + 4000), e = w.high (a) * (.62 + .42 * hs (std::fmod (no, 9973) * 1.37)) * w.g, r = wide / 2 - 1.2, end = top - wide / 2 + sqrt (mx (0, r * r - off * off)) - 1.0; w.draw ({ x + off, a, no, e }, mn (e, end), e > end);
        }
        G->setColour (C (.42 + .5 * l, 0)); G->drawRoundedRectangle (b, (float) (wide / 2), .9f);
    }
}
// ---- Hyper / Dimension: DETUNE adds lines, SIZE makes the room larger, MIX opens the lines out ----
// V18 (1669, 1679): thin lying lines with dark slits between them, as on an old screen. row (v, at): the light along one of them: glow (the colour) and core (white), 0..1, at stops + 1 places. Every point of the screen is worked out
struct Two { float glow, core; };
Two lit (const Swell& s, d glow, d core) { return { (float) cl (cl (glow) * mn (1.10, s.light)), (float) cl (cl (core) * mn (1.12, s.light * s.light)) }; }
template <class Row> void slits (int rows, int stops, d A, Row row, float cream = 0)
{
    const int W = juce::jlimit (8, 1800, juce::roundToInt (246 * realX)), H = juce::jlimit (8, 1200, juce::roundToInt (138 * realY)); rows = juce::jlimit (12, rows, (int) (H / 4.6)); const float pitch = (float) H / (float) rows; auto im = sheet (W, H);
    std::vector<Two> all ((size_t) (rows * (stops + 1))); together ([&] (int o, int of) { for (int q = o; q < rows; q += of) row ((q + .5) / rows, all.data() + (size_t) (q * (stops + 1))); });
    const float cr = col.getFloatRed(), cg = col.getFloatGreen(), cb = col.getFloatBlue(), sh = (float) shine, wh = (float) (1 - .85 * pale), flare = (float) (.12 * A), wg = 1 - .114f * cream, wb = 1 - .294f * cream;   // (cream: the white a little warmer)
    { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); together ([&] (int o, int of)
    {
        struct Dot { float a, r, g, b, s; }; std::vector<Dot> line ((size_t) W); auto one = [] (float x) { return x < 0 ? 0.0f : x > 1 ? 1.0f : x; };
        for (int q = o; q < rows; q += of)
        {
            const Two* at = all.data() + (size_t) (q * (stops + 1)); for (int x = 0; x < W; ++x) { const float u = ((float) x + .5f) / (float) W * (float) stops; const int i = juce::jmin (stops - 1, (int) u); const float f = u - (float) i, g = at[i].glow + (at[i + 1].glow - at[i].glow) * f, c = at[i].core + (at[i + 1].core - at[i].core) * f, w = one ((.85f * c * c + flare * g) * wh), a = one ((.055f + .62f * g + .95f * c) * sh); line[(size_t) x] = { a, cr + (1 - cr) * w, cg + (wg - cg) * w, cb + (wb - cb) * w, .16f * one ((g + c) * sh) }; }
            const float mid = ((float) q + .5f) * pitch, thick = pitch * .26f, soft_ = pitch * .43f; const int y0 = (int) std::floor (mid - soft_), y1 = (int) std::ceil (mid + soft_); juce::PixelARGB* same = nullptr; float sameA = -1, sameB = -1; auto cover = [mid] (int y, float h) { return juce::jlimit (0.0f, 1.0f, juce::jmin ((float) y + 1, mid + h) - juce::jmax ((float) y, mid - h)); };
            for (int y = juce::jmax (0, y0); y < juce::jmin (H, y1); ++y)
            {
                const float in = cover (y, thick), out = cover (y, soft_); if (out <= 0) continue; auto* px = (juce::PixelARGB*) b.getLinePointer (y); if (same != nullptr && std::abs (in - sameA) < .004f && std::abs (out - sameB) < .004f) { std::memcpy (px, same, sizeof (juce::PixelARGB) * (size_t) W); continue; } same = px; sameA = in; sameB = out;
                for (int x = 0; x < W; ++x) { const auto& d_ = line[(size_t) x]; const float a = d_.a * in, z = d_.s * out * (1 - a), k = a + z; px[x].setARGB ((juce::uint8) (k * 255.0f + .5f), (juce::uint8) ((d_.r * a + cr * z) * 255.0f + .5f), (juce::uint8) ((d_.g * a + cg * z) * 255.0f + .5f), (juce::uint8) ((d_.b * a + cb * z) * 255.0f + .5f)); }
            }
        }
    }); }
    juce::Graphics::ScopedSaveState keep (*G); G->setOpacity (1); G->drawImage (im, R (-123, -69, 246, 138));
}
// a soft shine round what is bright: along each line, then over the lines beside it. halo: how strong
void softened (std::vector<Two>& all, int lines, int each, d halo)
{
    if (halo < .01) return; auto soft = all; together ([&] (int o, int n) { const float k = (float) exp (-1.0 / (each * .028)); for (int q = o; q < lines; q += n) { const Two* a = all.data() + q * each; Two* z = soft.data() + q * each; float run = 0; for (int i = 0; i < each; ++i) z[i].glow = run = run * k + (1 - k) * (a[i].glow + a[i].core); run = 0; for (int i = each; --i >= 0;) { run = run * k + (1 - k) * (a[i].glow + a[i].core); z[i].glow = .5f * (z[i].glow + run); } } });
    const int far = juce::jmax (1, juce::roundToInt (lines * .07)); std::vector<float> weigh; for (int e = -far; e <= far; ++e) weigh.push_back ((float) gau (e, far * .6));
    together ([&] (int o, int n) { for (int q = o; q < lines; q += n) { float total = 0; for (int e = -far; e <= far; ++e) if (q + e >= 0 && q + e < lines) total += weigh[(size_t) (e + far)]; Two* out = all.data() + q * each; for (int e = -far; e <= far; ++e) if (q + e >= 0 && q + e < lines) { const float k = (float) halo * weigh[(size_t) (e + far)] / total; const Two* z = soft.data() + (q + e) * each; for (int i = 0; i < each; ++i) out[i].glow += k * z[i].glow; } } });
}
// the slits, but with upright lines: column (u, at): the light along one of them, from the top down. fat: how thick they are (a part of the way from one to the next)
template <class Column> void bars (int columns, int stops, d A, float fat, float cream, Column column)
{
    const int W = juce::jlimit (8, 1800, juce::roundToInt (246 * realX)), H = juce::jlimit (8, 1200, juce::roundToInt (138 * realY)); columns = juce::jlimit (21, columns, (int) (W / 4.6)) | 1; const float pitch = (float) W / (float) columns; auto im = sheet (W, H);
    std::vector<Two> all ((size_t) (columns * (stops + 1))); together ([&] (int o, int of) { for (int q = o; q < columns; q += of) column ((q + .5) / columns, all.data() + (size_t) (q * (stops + 1))); });
    const float cr = col.getFloatRed(), cg = col.getFloatGreen(), cb = col.getFloatBlue(), sh = (float) shine, wh = (float) (1 - .85 * pale), flare = (float) (.12 * A), wg = 1 - .114f * cream, wb = 1 - .294f * cream;   // (cream: the white a little warmer)
    { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); together ([&] (int o, int of)
    {
        auto one = [] (float x) { return x < 0 ? 0.0f : x > 1 ? 1.0f : x; };
        for (int q = o; q < columns; q += of)
        {
            const Two* at = all.data() + (size_t) (q * (stops + 1)); const float mid = ((float) q + .5f) * pitch, thick = pitch * fat, soft_ = pitch * juce::jmin (.45f, fat * 1.9f); const int x0 = juce::jmax (0, (int) std::floor (mid - soft_)), x1 = juce::jmin (W, (int) std::ceil (mid + soft_)); std::array<float, 48> in {}, out {}; const int n = juce::jmin (48, x1 - x0); for (int k = 0; k < n; ++k) { auto cover = [&] (float h) { return juce::jlimit (0.0f, 1.0f, juce::jmin ((float) (x0 + k) + 1, mid + h) - juce::jmax ((float) (x0 + k), mid - h)); }; in[(size_t) k] = cover (thick); out[(size_t) k] = cover (soft_); }
            for (int y = 0; y < H; ++y)
            {
                const float u = ((float) y + .5f) / (float) H * (float) stops; const int i = juce::jmin (stops - 1, (int) u); const float f = u - (float) i, g = at[i].glow + (at[i + 1].glow - at[i].glow) * f, c = at[i].core + (at[i + 1].core - at[i].core) * f, w = one ((.85f * c * c + flare * g) * wh), a0 = one ((.055f + .62f * g + .95f * c) * sh), s0 = .20f * one ((g + c) * sh), R_ = cr + (1 - cr) * w, G_ = cg + (wg - cg) * w, B_ = cb + (wb - cb) * w;
                auto* px = (juce::PixelARGB*) b.getLinePointer (y) + x0; for (int k = 0; k < n; ++k) { const float a = a0 * in[(size_t) k], z = s0 * out[(size_t) k] * (1 - a), al = a + z; px[k].setARGB ((juce::uint8) (al * 255.0f + .5f), (juce::uint8) ((R_ * a + cr * z) * 255.0f + .5f), (juce::uint8) ((G_ * a + cg * z) * 255.0f + .5f), (juce::uint8) ((B_ * a + cb * z) * 255.0f + .5f)); }
            }
        }
    }); }
    juce::Graphics::ScopedSaveState keep (*G); G->setOpacity (1); G->drawImage (im, R (-123, -69, 246, 138));
}
// a light with a sharp front and a long tail; x: how far behind the front (0 to 1, round again)
d comet (d x, d tail, d front) { x = fr (x); return exp (-x / tail) * (1 - exp (-x / front)); }
// Vintage Classic and Vintage Wide (1679): a room of light on the thin lines. UNISON: how many lines run out of the middle; DETUNE: how far they spread; HYPER MIX: how bright they are; RATE: how fast the light shoots along them; SIZE: how far floor and ceiling open;
// DIMENSION MIX: the lines across that come towards you and fade away behind themselves. Wide: five of these rooms opened like a fan (DIMENSION MIX opens it). The white line in the middle is the sound itself; a note makes everything flare. DRIFT: the middle wanders; WOBBLE: the thin
// lines slide to the side, as on an old tape; WARMTH: a warmer white and a soft shine round it
void hyper (const std::vector<d>& v, d T, bool five)
{
    const auto of = [&] (size_t i, d or_) { return i < v.size() ? v[i] : or_; }; const d many = 11.5 * v[0], sz = mix (.46, 1.12, v[1]), det = of (3, .3), hyp = cl (.08 + 1.84 * of (4, v[2]), 0, 1.5), dim = cl (3.2 * of (5, .6 * v[2]), 0, 1.7), A = struck (.02, .30), t = T / 5, drift = of (6, .45), wob = of (7, .35), warm = of (8, .5); const d wide = five ? 1.12 : 1, thick = 1.7;
    const d far1 = (9 + 31 * det) * sz / .79 * wide, far0 = far1 * .295, room_ = 20.2 * sz / .79 * wide; struct Across { d y, h, tail, much; bool white; }; std::array<Across, 9> lines; for (int k = 0; k < 9; ++k) { const d f = pow (fr (k / 9.0 + t), 2.2); lines[(size_t) k] = { (9 + 53 * f) * sz, .6 + 1.6 * f, 1.6 * (.6 + 9 * f), (.16 + .74 * f) * cl ((1.02 - f) * 14) * dim, k % 3 == 0 }; }
    auto room = [&] (d x, d ay, bool side) -> Two
    {
        const d f = (ay / sz - 9) / 53; if (f < -.10) return { 0, 0 }; const d g = mx (0, f), sp = mix (far0, far1, g), at = x / sp, n = floor (at + .5), an = abs (n), x0 = (at - n) * sp, on = (an < .5 ? 1 : cl (many - an + 1) * hyp) * cl ((f + .10) * 12), lean = an * (far1 - far0) / (53 * sz) * 3, w1 = thick * (.35 + .9 * g), w = mx (w1, .55 * lean), dimmer = (w > w1 ? pow (w1 / w, .35) : 1) * cl (1.9 - .9 * lean / sp), run = .35 + 1.1 * comet (2 * t + .13 * an - f * .8, .45, .06); const bool third = (int) n % 3 == 0; d glow = 0, core = 0;
        if (on > .003) { const d l = on * dimmer * run; glow = gau (x0, w * 1.7) * l * (third ? .80 : .46); if (! side) core = gau (x0, w) * l * (an < .5 ? 1 : third ? .50 : .10); }
        if (dim > .01) { const d rsp = room_ * mix (.295, 1, g), inside = cl ((9.9 * rsp - x) / (rsp * .5)); if (inside > 0) for (auto& q : lines) { const d b = q.y - ay; if (b < -3 * q.h || b > (side ? 1.3 : 5) * q.tail + 3 * q.h) continue; const d l = b < 0 ? gau (b, q.h) : mx (gau (b, q.h), .62 * exp (-b / (side ? .22 * q.tail : q.tail))); glow += l * inside * q.much * (q.white ? .95 : .60); if (q.white && ! side) core += gau (b, q.h * .8) * inside * q.much * .85; } }
        return { (float) glow, (float) core };
    };
    std::array<d, 5> cs {}, sn {}; const d step = (.12 + .30 * of (5, .3)) * (1 + .55 * A); for (int e = 0; e < 5; ++e) { cs[(size_t) e] = cos ((e - 2) * step); sn[(size_t) e] = sin ((e - 2) * step); }
    auto light = [&] (d x, d y) -> Two
    {
            d glow = 0, core = 0; if (! five) { const auto q = room (x, abs (y), false); glow = q.glow; core = q.core; }
            else for (int e = 0; e < 5; ++e) { const d X = cs[(size_t) e] * x + sn[(size_t) e] * y, Y = abs (cs[(size_t) e] * y - sn[(size_t) e] * x); const bool mid = e == 2; const auto q = room (abs (X), Y, ! mid); const d al = mid ? .95 : abs (e - 2) == 1 ? .40 : .24; glow += al * q.glow; if (mid) core += .9 * q.core; else { const d f = (Y / sz - 9) / 53; core += (.80 - .12 * abs (e - 2)) * gau (X, thick * (.5 + .8 * cl (f))) * cl ((Y / sz - 7) / 4) * (.35 + 1.1 * comet (2 * t + .17 * abs (e - 2) - f * .8, .45, .06)); } }
            return { (float) cl (glow * (1 + .35 * A)), (float) cl (core * (1 + .2 * A)) };
    };
    constexpr int stops = 190, half = stops / 2, over_ = 14; const int rows = juce::jlimit (12, 46, (int) (juce::jlimit (8, 1200, juce::roundToInt (138 * realY)) / 4.6)), each = stops + 1; std::vector<Two> all ((size_t) (rows * each)); const d middle = drift * (6.5 * sin (TAU * .43 * t) + 3.5 * sin (TAU * 1.13 * t + 1.3));
    together ([&] (int o, int n) { std::array<Two, half + over_ + 2> side {}; for (int q = o; q < rows; q += n)   // (left and right are the same: one side is enough, then the line is put where it belongs)
    {
        const d z = (q + .5) / rows, y = -69 + 138 * z, slide = middle + wob * (3.4 * sin (TAU * (1.3 * z + 1.25 * t)) + 1.8 * sin (TAU * (3.1 * z - 2.75 * t)) + .7 * sin (q * 2.4 + TAU * 9 * t)); for (int i = 0; i < (int) side.size(); ++i) side[(size_t) i] = light (123.0 * i / half, y);
        for (int i = 0; i <= stops; ++i) { const d at = mn (half + over_, abs (i - half - slide * half / 123)); const int k = (int) at; const float f = (float) (at - k); const auto &a = side[(size_t) k], &b = side[(size_t) k + 1]; all[(size_t) (q * each + i)] = { a.glow + (b.glow - a.glow) * f, a.core + (b.core - a.core) * f }; }
    } });
    softened (all, rows, each, .55 * warm); slits (rows, stops, A, [&] (d z, Two* out) { std::copy_n (all.data() + juce::jlimit (0, rows - 1, (int) (z * rows)) * each, each, out); }, (float) warm);
}
// Classic and Wide (1705, his 29 Dec, 22:50): two giant walls of light that stream out of an upright slit and past us on both sides, hundreds of lights drawn out long by the speed. Wide: two slits. UNISON: how many streaks; DETUNE: how
// far they fan out; HYPER MIX: how bright they are; RATE: the speed; SIZE: how deep the walls go; DIMENSION MIX: the walls themselves and the broad beams on them
float dice (int a, int b) { auto h = (juce::uint32) a * 374761393u + (juce::uint32) b * 668265263u + 1274126177u; h = (h ^ (h >> 13)) * 1103515245u; h ^= h >> 16; return (float) (h & 0xffffff) / 16777215.0f; }
void standingRoom (const std::vector<d>& v, d T, bool wide)
{
    const auto of = [&] (size_t i, d or_) { return i < v.size() ? v[i] : or_; }; const d A = struck (.02, .30), t = T / 5, many = .30 + 1.22 * v[0], deep = mix (1.45, .55, v[1]), fan = mix (88, 20, cl (of (3, .3) * 1.15 + .36)), hyp = cl (.08 + 1.84 * of (4, v[2]), 0, 1.6), dim = cl (3.2 * of (5, .6 * v[2]), 0, 1.7);
    constexpr int stops = 160; const int W = juce::jlimit (8, 1800, juce::roundToInt (246 * realX)), cols = juce::jlimit (21, 75, (int) (W / 4.6)) | 1, each = stops + 1; const d gap = wide ? 61.5 : 0, reach = 123 - gap; std::vector<Two> all ((size_t) (cols * each));
    struct Layer { int rows, speed; d dens, some; int seed; d thick, glow, core; }; const Layer layers[] { { 4, 3, .26, .95, 11, .80, 1.10 * dim, .80 * dim }, { 9, 4, .34, .80 * many, 37, .62, 1.35 * hyp, 1.6 * hyp }, { 17, 5, .46, .55 * many, 91, .60, 1.0 * hyp, 1.3 * hyp } };
    together ([&] (int o, int n) { for (int q = o; q < cols; q += n)
    {
        const d u = (q + .5) / cols, x = -123 + 246 * u, s = wide ? abs (abs (x) - gap) : abs (x), z = reach / (s + 5.0), tall = (123 + fan) / (s + fan) / 69, calm = cl ((s - 3) / 12), slide = (.42 * sin (TAU * (u * 1.3 + t)) + .22 * sin (TAU * (u * 3.1 - 2 * t)) + .10 * sin (q * 2.4 + TAU * 7 * t)), lampG = .80 * gau (s, 6) + .26 * gau (s, 26), lampC = gau (s, 1.9), flick = .85 + .15 * sin (TAU * 3 * t) + .5 * A, wall = .6 * dim * (.10 + .16 * pow (.5 + .5 * cos (TAU * (z * .22 + t)), 2)), hum = 1 - .17 * gau (fr (u + t + .5) - .5, .16), flare = 1 + .4 * A;
        for (int i = 0; i <= stops; ++i)
        {
            const d y = -69 + 138.0 * i / stops, h = (y + slide) * tall; d g = 0, c = 0; if (calm > 0 && abs (h) < 2.4)
            {
                for (const auto& w : layers)
                {
                    if (w.glow < .004) continue; const d at = h * w.rows + (w.rows % 2 ? 0 : .5), i0 = floor (at + .5); const int k = (int) i0; const d fat = w.thick * (.45 + .55 * dice (k, w.seed + 9)), across = gau ((at - i0) * 2, fat); if (across < .01) continue;
                    const d own = dice (k, w.seed), p = z * deep * w.dens * (.75 + .5 * dice (k, w.seed + 5)) + t * w.speed + own * 7; const int j = (int) floor (p); const d f = p - j; if (dice (j, k * 7 + w.seed) > w.some) continue;
                    const d len = .45 + .55 * dice (j, k * 3 + w.seed + 1); if (f >= len) continue; const d in = cl (f / .05), much = .5 + .5 * dice (j, k * 5 + w.seed + 3); g += w.glow * across * in * pow (1 - f / len, .8) * much; c += w.core * across * across * (dice (j, k + w.seed + 2) > .5f ? 1 : .15) * much * in * exp (-f / (len * .33));
                }
                const d side = calm * exp (-pow (abs (h) / 1.7, 6)); g = side * (wall + g) * flare; c *= side;
            }
            const d up = 1 - .30 * pow (abs (y) / 69, 2), dark = hum * (1 - .34 * pow (cl (hypot ((u - .5) * 1.75, (y / 138) * 1.75)), 3.2)); all[(size_t) (q * each + i)] = { (float) (dark * cl (g + up * flick * lampG)), (float) (dark * cl (c + up * flick * lampC)) };
        }
    } });
    softened (all, cols, each, .35); bars (cols, stops, A, .27f, .35f, [&] (d u, Two* out) { std::copy_n (all.data() + juce::jlimit (0, cols - 1, (int) (u * cols)) * each, each, out); });
}
// ---- Chorus. Classic and Wide (1687, his 29 Dec, 22:28): a few wide waves of light on the thin lines, white in the middle, the light runs along them. RATE at the plug-in's own speed, DEPTH how far they swing, MIX brings in more of them and
// brightens them
void lightWaves (const std::vector<d>& v, d T, bool wide)
{
    constexpr int stops = 130; const auto sw = swell(); const d A = .35 * sw.extra, dep = mx (.04, (v[1] + .07) * sw.high - .07), cnt = 4 + 12 * (.05 + .22 * v[2]), sp = 112 / (cnt - 1), z = wide ? .40 - .14 * A : 1, far = (wide ? 1.35 : 1) * 2.0, m = .45 + 1.1 * v[2];
    std::array<std::array<float, (size_t) stops + 1>, 17> y {}; std::array<d, 17> al {}; for (int j = 0; j < 17; ++j)
    {
        const d idx = j - 8.0, on = cl ((cnt / 2 - abs (idx)) * 1.6 + .2); if (on <= 0) continue; al[(size_t) j] = on * mn (1.2, .78 + .22 * abs (sin (j * .6 + 1)) + .30 * A);
        for (int i = 0; i <= stops; ++i) { const d u = .5 + (i / (d) stops - .5) * z; y[(size_t) j][(size_t) i] = (float) (idx * sp + far * (.8 + 11 * dep) * sin (TAU * (1.7 * u + T) + j * .6) * sin (TAU * (.8 * u - T * .5) + j * .3)); }
    }
    slits (46, stops, A, [&] (d q, Two* out)
    {
        const d Y = -69 + 138 * q;
        for (int i = 0; i <= stops; ++i)
        {
            d g = 0, c = 0; for (int j = 0; j < 17; ++j) { if (al[(size_t) j] <= 0) continue; const d x = Y - y[(size_t) j][(size_t) i]; if (abs (x) > 46) continue; const d l = .55 + .45 * sin (TAU * (i / (d) stops - T * .25) + 1.1 * j); g += al[(size_t) j] * (1.2 * gau (x, 7.5) + .30 * gau (x, 14)); c += al[(size_t) j] * (.80 + .60 * l) * gau (x, 4.6); }
            out[i] = lit (sw, g * m, c * m);
        }
    });
}
// Vintage (1723, his 29 Dec, 23:31: "definitely a lock"): a sea of light that comes closer: every line begins far away, thin and with many small waves, and grows on its way to you, while all of them swing from side to side. RATE how fast, DEPTH how
// high the waves are, MIX brings in every second line and brightens all of them, DRIFT: every line wanders up and down in its own time, WOBBLE: the thin lines slide to the side, as on an old tape, WARMTH: how soft and far the light round the lines is.
// wide (1740, 23:39: "a for sure lock"): fewer lines, far apart, with waves so long that you see only a part of one
void sea (const std::vector<d>& v, d T, bool wide)
{
    struct Kind { int lines; d cyc0, cyc1, top, open, low, high, fat0, fat, side, phase, shine; }; static constexpr Kind both[] { { 11, 4.2, 1.6, .16, .95, .006, .075, .0075, .020, 2.4, 9, 1 }, { 6, 1.15, .42, .10, 1.10, .010, .165, .0085, .034, 1.3, 7, .7 } }; const auto& k = both[wide ? 1 : 0];
    constexpr int stops = 200, over_ = 10, all = stops + 2 * over_ + 1; const auto of = [&] (size_t i, d or_) { return i < v.size() ? v[i] : or_; }; const auto sw = swell(); const d A = .35 * sw.extra, t = T * .25, dep = (.25 + 1.5 * v[1]) * sw.high, m = .52 + .8 * v[2], drift = of (3, .45), wob = of (4, .35), warm = of (5, .5), x_ = TAU * t, swing = k.side * (sin (x_) + .18 * sin (3 * x_)), far = 2.4 + 2 * warm, haze = .06 + .4 * warm;
    struct Line { std::array<float, (size_t) all> y, flat; d fat, b, light; }; std::vector<Line> lines ((size_t) k.lines); int used = 0;
    for (int j = 0; j < k.lines; ++j)
    {
        const d z = fr (j / (d) k.lines + t), b = cl (z * 5) * cl ((1 - z) * 6) * (.45 + .55 * z) * (j % 2 ? cl (v[2] * 2.2) : 1); if (b < .01) continue; auto& l = lines[(size_t) used++]; l.b = b; l.light = j * 1.3; l.fat = k.fat0 + k.fat * z * z; const d near_ = pow (z, 2.05), high = (k.low + k.high * near_) * dep, cyc = TAU * (k.cyc0 - (k.cyc0 - k.cyc1) * z), wander_ = .055 * drift * (.25 + near_) * (.7 * sin (TAU * (T * .093 + j * .37)) + .3 * sin (TAU * (T * .21 + j * .71)));
        for (int i = 0; i < all; ++i) { const d ph = cyc * ((i - over_) / (d) stops - .5) + swing + k.phase * z, slope = high * cyc * cos (ph) * 138 / 246; l.y[(size_t) i] = (float) (k.top + k.open * near_ + wander_ + high * sin (ph)); l.flat[(size_t) i] = (float) (1 / sqrt (1 + .75 * slope * slope)); }
    }
    slits (46, stops, A, [&, used] (d q, Two* out)
    {
        const d slide = stops * wob * (.023 * sin (TAU * (1.3 * q + t)) + .0115 * sin (TAU * (3.1 * q - 2 * t)) + .004 * sin (q * 110 + TAU * 9 * t)); std::fill_n (out, stops + 1, Two { 0, 0 });
        for (int j = 0; j < used; ++j)
        {
            const auto& l = lines[(size_t) j]; const float reach = (float) (l.fat * (1.8 * far) + .01);
            for (int i = 0; i <= stops; ++i)
            {
                const d at = juce::jlimit (0.0, (d) all - 1.001, i + over_ + slide); const int n = (int) at; const float f = (float) (at - n), y = l.y[(size_t) n] + (l.y[(size_t) n + 1] - l.y[(size_t) n]) * f, off = ((float) q - y) * l.flat[(size_t) n]; if (std::abs (off) > reach) continue;
                const d w = .5 + .5 * sin (TAU * k.shine * i / stops - x_ + l.light); out[i].glow += (float) (l.b * (1.15 * gau (off, l.fat * 1.65) + haze * gau (off, l.fat * far))); out[i].core += (float) (l.b * (.55 + .75 * w) * gau (off, l.fat));
            }
        }
        for (int i = 0; i <= stops; ++i) out[i] = lit (sw, out[i].glow * m, out[i].core * m);
    });
}
// The 60s: wide waves of light on the thin lines, white in the middle; where a wave was its light fades away (1645), very faint behind them a wide light sweeps over the lines (1672). RATE the speed, DEPTH how high the waves are, MIX how
// bright; a note makes them flare. 60 I (1681): two that glide up and down, meet and part. 60 II (1694): five that swing across each other. 60 I+II (1695): the two of 60 I, larger, and four slim quick ones that run through them
void sixties (const std::vector<d>& v, d T, int k)
{
    constexpr int stops = 110, ago = 18; const int n = k == 0 ? 2 : k == 1 ? 5 : 6; const auto sw = swell(); const d A = 0, tall = mix (1, sw.high, .42), high = .25 + 1.5 * v[1], amp = .17 * high, m = .30 + 1.4 * v[2], t = T / 5; struct Wave { d w, much; bool round; }; auto kind = [k] (int j) { return k == 0 ? Wave { .0805, 1, false } : k == 1 ? Wave { .0437, 1, false } : j < 2 ? Wave { .065, 1, false } : Wave { .026, .85, true }; };   // round: goes out at the bottom and comes in at the top
    auto place = [=] (int j, d u, d s)
    {
        if (k == 0 || (k == 2 && j < 2)) { const int e = j ? 1 : -1; return .5 + .20 * e * sin (TAU * s) + amp * sin (TAU * (u + .15 * e - s)); }
        if (k == 1) { const int e = j % 2 ? -1 : 1; return .5 + (j - 2) * .105 + .10 * sin (TAU * (s + j / 5.0)) + high * (.20 - .012 * j) * sin (TAU * (1.05 * u + j / 5.0 - e * s)); }
        const int q = j - 2, e = q % 2 ? -1 : 1; return q / 4.0 + e * s + .15 * high * sin (TAU * (1.7 * u + q / 4.0 - 2 * e * s));
    };
    std::vector<float> at ((size_t) (n * (ago + 1) * (stops + 1))); auto put = [&] (int j, int q, int i) -> float& { return at[(size_t) ((j * (ago + 1) + q) * (stops + 1) + i)]; }; for (int j = 0; j < n; ++j) for (int q = 0; q <= ago; ++q) for (int i = 0; i <= stops; ++i) put (j, q, i) = (float) place (j, i / (d) stops, t - q * .2 / ago);
    std::array<std::array<float, stops + 1>, 2> sweep {}; for (int e = 0; e < 2; ++e) for (int i = 0; i <= stops; ++i) { const int way = e ? 1 : -1; sweep[(size_t) e][(size_t) i] = (float) (way * t + (e ? .65 : .2) + .8 * amp * sin (TAU * (.8 * i / (d) stops + .3 * way - t))); }
    slits (46, stops, .35 * sw.extra, [&] (d x_, Two* out)
    {
        const d x = .5 + (x_ - .5) / tall; for (int i = 0; i <= stops; ++i)
        {
            d g = 0, c = 0; for (int j = 0; j < n; ++j) { const auto w = kind (j); auto off = [&] (int q) { const d a = x - put (j, q, i); return w.round ? fr (a + .5) - .5 : a; }; c += w.much * gau (off (0), w.w); d top = 0; for (int q = 1; q <= ago; ++q) { const d a = off (q); if (abs (a) > w.w * 3.4) continue; const d b = 1 - q / (ago + 1.0); top = mx (top, b * b * gau (a, w.w * 1.45)); } g += w.much * top; }
            d back = 0; for (int e = 0; e < 2; ++e) back += comet ((e ? 1 : -1) * (sweep[(size_t) e][(size_t) i] - x), .30, .10); c = cl (c * mn (1.15, m) * (1 + .15 * A)); out[i] = lit (sw, g * m + (k == 0 ? .27 : .22) * back * (1 - .7 * c), c);
        }
    });
}
// ---- Flanger: brighter plates. RATE the speed, FEEDBACK squeezes the ribbons, MIX the brightness ----
void throughZero (const std::vector<d>&, d);
void flanger (const std::vector<d>& v, d T, int mode)
{
    if (mode == 1) { throughZero (v, T); return; }   // V16
    const d B = .25 + .85 * v[1], m = v[2], A = struck(); auto bulge = [&] (d x, d y) { if (A < .005) return pt (x, y); const d r = hypot (x / 124, y / 95), z = 1 + 1.05 * A * gau (r, .55); return pt (x * z, y * z); }; auto at = [&] (d i, d w) { return i * 15 * (1 + .5 * B * sin (TAU * (w * .8 - T))) + 12 * B * sin (TAU * (w - T * .5)); }; const int rows = 48;
    for (int i = -21; i <= 21; ++i) for (int j = 0; j < rows; ++j)
    {
        const d w0 = (d) j / rows, w1 = (j + 1.05) / rows, gl = floor (pow (.5 + .5 * cos (TAU * ((w0 + .02) * 1.2 - T * 1.5 + i * .06)), 2) * 5 + .5) / 5, sc = j % 2 ? .88 : 1; auto y = [] (d w) { return -69 + 138 * w; }; const d xm = at (i + .32, w0), more = A < .005 ? 0 : .9 * A * gau (hypot (xm / 124, y (w0) / 95), .5); juce::Path q; const P a1 = bulge (at (i, w0), y (w0)), b1 = bulge (at (i + .64, w0), y (w0)), c1 = bulge (at (i + .64, w1), y (w1)), d1 = bulge (at (i, w1), y (w1)); q.addQuadrilateral (a1.x, a1.y, b1.x, b1.y, c1.x, c1.y, d1.x, d1.y);
        const d al = (.16 + .84 * gl) * mix (.30, 1.0, m) * sc + .10 * m + .5 * more; const auto c = i % 4 == 0 && gl > .5 ? col.interpolatedWith (juce::Colours::white, (float) (.85 * m + .1)) : col.brighter ((float) (.35 * m * gl)); G->setColour (c.interpolatedWith (juce::Colours::white, (float) cl (.85 * cl (more - .25) + over (al))).withAlpha ((float) cl (al * shine))); G->fillPath (q);   // a note: a lens bulges out of the middle (432)
    }
}
// Through-zero (1496): the ribbons in squares. They bend one way, stand straight and white where the copy meets the original (twice a turn of T), and bend the other way; light runs through them four times a turn.
// RATE the speed, FEEDBACK how far they bend, MIX how bright; a note makes the light in them flare up
void throughZero (const std::vector<d>& v, d T)
{
    const d D = sin (TAU * T), one = exp (-pow (D / .14, 2)), B = D * (.5 + v[1]), m = mix (.40, 1, pow (mx (0, v[2]), .6)), A = struck(); const int nx = 52, ny = 24;
    for (int i = 0; i < nx; ++i) for (int j = 0; j < ny; ++j)
    {
        const d x0 = -123 + 246 * (i + .5) / nx, y0 = -69 + 138 * (j + .5) / ny, x = x0, w = (y0 + 69) / 138;
        const d q = (x - 35.4 * B * sin (TAU * (w - .15))) / (26 * mx (.12, 1 + .55 * B * sin (TAU * (w * .8 - .1)))), c = pow (.5 + .5 * cos (TAU * q), 1.5), light = pow (.5 + .5 * cos (TAU * ((w + .02) * 1.2 + q * .15 - T * 4)), 2);
        const d h = floor (cl (c * (.34 + .66 * light) + c * one + .30 * A * c * light) * 6 + .5) / 6, al = (.07 + .93 * h) * m, white = mx (.9 * one * c, h > .82 ? 1 : .15 * h) * mix (.55, 1, v[2]); G->setColour (col.interpolatedWith (juce::Colours::white, (float) cl (mx (white, over (al)))).withAlpha ((float) cl (al * shine))); G->fillRect (R ((float) (x0 - 1.95), (float) (y0 - 2.45), 3.9f, 4.9f));
    }
}
// ---- Phaser (1701, his 29 Dec, 22:50): the fan of light with its dark gaps, on the thin lines of an old screen. It comes out of a lamp on top, is brightest there and fades on the way down; the lines slide a little, the white is warm. RATE moves the
// gaps, MIX brightens, FEEDBACK repeats the fan beside itself, 8 stages open it wider with more rays; on a note solid rays burst out between them ----
void phaser (const std::vector<d>& v, d T)
{
    const d fb = v[1], m = .45 + .55 * v[2], st = v[3], open = mix (.76, 1.34, st), oy = -60, bri = mix (.30, 1, m), A = struck(), thick = 1.5 + .9 * m, t = T * .37; const int n = (int) (24 + 22 * st), gaps = 2 + (int) (2.01 * st); std::array<d, 4> gap {}; for (int k = 0; k < gaps; ++k) gap[(size_t) k] = open * .82 * sin (TAU * (T * .25 + k * .5 / gaps * 1.7 + k * .21)); const d gapW = .075 + .02 * (1 - st);
    constexpr int stops = 200, each = stops + 1; const int rows = juce::jlimit (12, 46, (int) (juce::jlimit (8, 1200, juce::roundToInt (138 * realY)) / 4.6)); std::vector<Two> all ((size_t) (rows * each));
    // how much of a ray there is at an angle: thin ones, step apart, seen r away; close to the lamp they melt into each other
    auto rays = [] (d th, d r, d step, int most, d w) { const d at = floor (th / step + .5); const d apart = step * r, blur = .5 * w + .75, melted = mn (1, w / mx (apart, .01)); const d edge = cl (((most + .5) * step - abs (th)) * r / 4.5 + .5); if (edge <= 0) return 0.0; if (const d k = apart / (2.2 * blur); k < 1) return edge * melted * (1 - .55 * k * k * k * (.5 - .5 * cos (TAU * th / step))); return abs (at) > most ? 0.0 : mn (1, .5 * w / blur + .18) * gau ((th - at * step) * r, blur); };
    together ([&] (int o, int of) { for (int q = o; q < rows; q += of)
    {
        const d z = (q + .5) / rows, y = -69 + 138 * z, dy = y - oy, slide = 1.5 * sin (TAU * (1.3 * z + t)) + .8 * sin (TAU * (3.1 * z - 2 * t)) + .35 * sin (q * 2.4 + TAU * 7 * t), hum = 1 - .20 * gau (fr (z + t + .5) - .5, .16);
        for (int i = 0; i <= stops; ++i)
        {
            const d x = -123 + 246.0 * i / stops + slide, r = hypot (x, dy), th = atan2 (x, dy); d g = 0, c = 0;
            if (abs (th) < open + .1) { d w = 1; for (int k = 0; k < gaps; ++k) w *= 1 - .93 * gau (th - gap[(size_t) k], gapW); g = (.07 + .93 * w) * bri * rays (th, r, open / n, n, thick); }
            if (fb > .01) for (int e = -1; e <= 1; e += 2) for (int k = 1; k < 4; ++k) { const d x1 = x - e * k * 22, th1 = atan2 (x1, dy) - e * k * .20 * open; if (abs (th1) < open + .05) g += fb * bri * .42 * pow (.70, k) * rays (th1, hypot (x1, dy), 2 * open / n, n / 2, 1.3); }
            if (A > .01) for (int k = -5; k <= 5; ++k) { const d half = .055 * open * (1 + .5 * hs (k + beat.count)), in = cl ((half - abs (th - k * .185 * open)) * r / 1.6 + .5) * .95 * A * (.55 + .45 * hs (k * 3 + beat.count)); g = mx (g, in); if (k % 2 == 0) c = mx (c, .8 * in); }
            g = mn (1, g); const d lamp = cl (1.7 * gau (r, 8 + 4 * A)), round_ = gau (r, 16 + 24 * A) * (.5 + .5 * m); g = mx (g, .62 * round_); c = mx (c, lamp); const d fall = 1.25 * exp (-r / 120), far = 1.5 * fall * (g - .5 * c), dark = hum * (1 - .45 * pow (cl (hypot ((i / (d) stops - .5) * 1.75, (z - .5) * 1.75)), 3.2)); all[(size_t) (q * each + i)] = { (float) (dark * cl (far)), (float) (dark * cl (1.3 * c + .45 * fall * g * g)) };
        }
    } });
    softened (all, rows, each, .38); const auto own = col; col = col.interpolatedWith (juce::Colour (0xffd9823f), .12f); slits (rows, stops, A, [&] (d z, Two* out) { std::copy_n (all.data() + juce::jlimit (0, rows - 1, (int) (z * rows)) * each, each, out); }, 1.0f); col = own;
}
// ---- Filter (733): under its line light comes up from below with the sound, the lows at the left, the highs at the right, the louder the higher and the brighter. What the filter takes away stays dark.
// (Until V16 the sound itself came in at the corner; his note of 29 Dec: out) ----
d cloud (d x, d y) { auto one = [] (d x1, d y1) { const d ix = floor (x1), iy = floor (y1), u = sm (x1 - ix), v = sm (y1 - iy); auto h = [] (d m, d n) { return hs (m * 1.17 + n * 57.31); }; return mix (mix (h (ix, iy), h (ix + 1, iy), u), mix (h (ix, iy + 1), h (ix + 1, iy + 1), u), v); }; return .50 * one (x, y) + .28 * one (x * 2.03 + 7, y * 2.03 + 3) + .14 * one (x * 4.1 + 1, y * 4.1 + 9) + .08 * one (x * 8.2 + 4, y * 8.2 + 2); }
void tinted (const std::vector<float>& resp, const std::vector<double>& tones, d t, d wide)
{
    if (resp.size() < 2) return;
    const d X = 124 * wide; auto at = [&] (d u) { const d x = cl (u) * (d) (resp.size() - 1); const size_t i = (size_t) mn (x, (d) resp.size() - 2); return (d) mix (resp[i], resp[i + 1], x - (d) i); };
    auto top = [&] (d u) { const d y = mn (76, -6 - 20 * std::log10 (at (u) + 1e-5) * 2.15); return y > -38 ? y : -38 - 22 * tanh ((-38 - y) / 22); };   // what is let through stands a little above the middle
    const int steps = juce::roundToInt (480 * wide); juce::Path line, area; area.startNewSubPath (pt (-X - 1, 80)); for (int i = 0; i <= steps; ++i) { const d u = i / (d) steps; const P z = pt (-X + 2 * X * u, top (u)); i ? line.lineTo (z) : line.startNewSubPath (z); area.lineTo (z); } area.lineTo (pt (X + 1, 80)); area.closeSubPath();
    {
        // how high the light stands at u (0..1: 20 Hz to 20 kHz), smoothly from one part of the range to the next
        const int n = (int) tones.size(); auto high = [&] (d u) -> d { if (n < 2) return 0; const d x = cl ((u * 3 - log10 (45.0 / 20)) / log10 (11000.0 / 45)) * (n - 1); d s = 0, w = 0; for (int i = 0; i < n; ++i) { const d q = gau (x - i, .62); s += q * tones[(size_t) i]; w += q; } return s / w * (u < .12 ? .62 + .38 * sm (u / .12) : u > .92 ? 1 - .5 * sm ((u - .92) / .08) : 1); };
        const int nx = juce::roundToInt (150 * wide), ny = 84; const d up = .9 * t + 2.6 * beat.rush; juce::Image im = sheet (nx, ny); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); for (int i = 0; i < nx; ++i)
        {
            const d u = (i + .5) / nx, h = 1.06 * high (u), tp = top (u); for (int j = 0; j < ny; ++j) { const d y1 = -69 + 138 * (j + .5) / ny, y = cl ((69 - y1) / mx (12, 69 - tp)), q = sm (cl ((.02 + h - y) / .36 + .5)); if (y1 < tp - 3) continue; const d x = (2 * u - 1) * wide, w = .07 + (.16 + 1.5 * h) * q * (q > .001 ? .70 + .5 * cloud (x * 2.6 + 2, y * 1.4 - up * .5) : 0); b.setPixelColour (i, j, col.interpolatedWith (juce::Colours::white, (float) cl ((w - .72) * .80)).withAlpha ((float) cl (.70 * w))); }
        } }
        juce::Graphics::ScopedSaveState keep (*G); G->reduceClipRegion (area); G->setImageResamplingQuality (juce::Graphics::highResamplingQuality); G->setOpacity (1); G->drawImage (im, R ((float) -X, -69, (float) (2 * X), 138));
    }
    for (int i = 9; i > 0; --i) { G->setColour (juce::Colours::white.withAlpha (.014f + .003f * (float) (9 - i))); G->strokePath (line, juce::PathStrokeType (1.5f + .62f * (float) i, juce::PathStrokeType::curved)); }
    stk (line, .88, 1.5, 1, false);
}
thread_local d wideX = 1;   // a box much wider than the stage: how much further the stream runs sideways
// ---- Bode: a stream of small particles. What each knob really does: SHIFT lifts (or lowers) every one by the same amount, SPREAD sends the two sides apart, BLUR smears them, FEEDBACK: every repeat is shifted again,
// MIX how many of them are the shifted ones (the rest stay grey and straight). Twenty paths to run along: u along the way, l which lane (0..1), s how far it is shifted (-1..1) ----
using Way = P (*) (d u, d l, d s, d t); struct Path_ { const char* n; Way f; d speed; };
const Path_ ways[] {
{ "River", [] (d u, d l, d s, d) { return pt (-130 + 260 * u, (l - .5) * 116 - s * 46 * sm (u)); }, 1 },
{ "Two rivers", [] (d u, d l, d s, d) { const d side = l < .5 ? -1 : 1, q = fr (l * 2) - .5; return pt (-130 + 260 * u, side * 34 + q * 40 - s * 26 * side * sm (u)); }, 1 },
};
d swept (d u) { d q = 0; for (d t : beat.age) if (t < 1.2) q += gau (u - 1.6 * t + .10, .13); return beat.much * mn (1, q); }   // a note: light runs along the stream (517)
void bode (int k, const std::vector<d>& v, d T)
{
    const auto& w = ways[k]; const d sh = (v[0] - .5) * 2, sp = v[1], bl = v[2], fb = v[3] * .82, m = v[4], gap = mix (.022, .15, v[5]), dr = v[6], opp = v[7], L0 = mix (.018, .20, bl); const int n = (int) (150 * mix (1, wideX, .6));
    for (int i = 0; i < n; ++i)
    {
        const d l = hs (i * 1.7 + 3), u0 = fr (hs (i + 40) + T * .16 * w.speed * (.75 + .5 * hs (i + 9))), wet = cl ((m - hs (i + 77)) * 9 + .5 * (m > .02)), side = l < .5 ? 1 : -1, s0 = cl (mix (sh, side * abs (sh) * 1.25, opp) + side * sp * .85 + dr * .55 * sin (TAU * (T * .45 + 2 * u0 + .35 * l)), -1.6, 1.6), size = .8 + 1.1 * hs (i + 5);
        auto trail = [&] (d u1, d s, d len, d al, d wd, int white) { const d on = swept (u1); al *= 1 + 1.3 * on; wd *= 1 + .5 * on; if (on > .45) white = 1; const int q = 7; P a1; for (int j = 0; j <= q; ++j) { const d u = u1 - len * (1 - (d) j / q); P z = w.f (cl (u, -.05, 1.05), l, s, T); z.x *= (float) wideX; if (j && u > 0 && u < 1) ln (a1.x, a1.y, z.x, z.y, al * (.12 + .88 * j / q) * sin (PI * cl (u * 1.02)) * 1.25, wd, white); a1 = z; } if (u1 < 1) dt (a1.x, a1.y, wd * .62, al * sin (PI * cl (u1)) * (1 - .55 * bl), white); };
        if (wet < 1) trail (u0, 0, .03, .34 * (1 - wet), size * .9, 1);
        if (wet > 0)
        {
            const int soft = 1 + (int) (3.99 * bl); for (int b = 0; b < soft; ++b) { const d off = soft == 1 ? 0 : (b - (soft - 1) / 2.0) * .055 * bl; trail (u0 + off * .5, s0 + off * 1.6, L0, wet * (b ? .42 : .95) * (1 - .25 * bl), size * (1 + .5 * bl), i % 9 == 0 && b == 0); }
            for (int r = 1; r < 6; ++r) { const d al = pow (fb, r); if (al < .05) break; trail (u0 - gap * r, s0 * (1 + .55 * r), L0 * .8, wet * al * .8, size * .85, 0); }
        }
    }
}
// ---- Clipper (V16, his picks from the Triad chat): one wave against a ceiling. The louder it is and the further GAIN is up, the higher it wants to go; CEILING where it has to stop. Soft (650): the ceiling gives way
// where the wave leans on it, KNEE how far. Hard (685, sliced off): what stands over the ceiling is cut off and flies away. Analog (692, the light stays): its light stays behind for a moment, KNEE how round ----
void clipper (const std::vector<d>& v, d T, int mode)
{
    const d ce = mix (9, 43.5, v[0]), k = v[1], push = 1.25 * mix (.78, 1.9, v[2]), sm_ = mix (.25, .95, pow (k, .8)), round_ = 1 + 1.43 * k; const int n = 246; auto X = [&] (d i) { return -123 + 246 * i / n; };
    auto high = [&] (d loud) { return 72 * tanh (push * (.25 + 1.45 * loud)) / ce; }; const d A = high (beat.level); auto raw = [&] (d i, d a, d late) { return a * sin (TAU * (2.5 * i / n - .64 * (T - late))); };
    auto cut = [&] (d x) { const d a = abs (x); if (mode == 1) return cl (x, -1, 1); if (mode == 2) return sg (x) * tanh (a * round_) / tanh (round_) * (x > 0 ? .98 : .82); return sg (x) * (a <= 1 - sm_ ? a : 1 - sm_ + sm_ * tanh ((a - 1 + sm_) / sm_)); };
    const d give = .262 * ce * pow (k / .35, .45); auto lift = [&] (d x) { return mode == 0 ? give * tanh (1.5 * pow (mx (0, abs (x) - .35), 2)) : 0.0; }; auto wave = [&] (d a, d late, bool whole) { juce::Path q; for (int i = 0; i <= n; ++i) { const d x = raw (i, a, late); const P z = pt (X (i), whole ? -x * ce : -(cut (x) * ce + sg (x) * .92 * lift (x))); i ? q.lineTo (z) : q.startNewSubPath (z); } return q; };
    using St = juce::PathStrokeType; const auto line = wave (A, 0, false); juce::Path body (line); body.lineTo (pt (123, 0)); body.lineTo (pt (-123, 0)); body.closeSubPath();
    if (mode == 2)
    {
        for (int i = 7; i > 0; --i) { const d late = .030 * i; G->setColour (C (.34 - .042 * i, 0)); G->strokePath (wave (beat.past != nullptr && beat.past->size() > 1 ? high (loudBefore (late)) : A, late, false), St ((float) (1.54 + 1.74 * i), St::curved, St::butt)); }
        solid2 (body, C (.16, 0)); G->setColour (C (1, 0).brighter (.3f)); G->strokePath (line, St (1.4f, St::curved)); return;
    }
    solid2 (body, C (mode == 1 ? .26 : .24, 0)); G->setColour (C (.20, 1)); G->strokePath (wave (A, 0, true), St (.6f)); G->setColour (C (1, 0)); G->strokePath (line, St (1.55f, mode == 1 ? St::mitered : St::curved));
    if (mode == 0)
    {
        for (int q = -1; q <= 1; q += 2) { juce::Path c; for (int i = 0; i <= n; ++i) { const d x = raw (i, A, 0); const P z = pt (X (i), q * (ce + 2.6 + (x * q < 0 ? lift (x) : 0))); i ? c.lineTo (z) : c.startNewSubPath (z); } G->setColour (C (.80, 1)); G->strokePath (c, St (1.15f, St::curved)); }
        return;
    }
    const d gone = std::fmod (beat.age[0], .6), fly = 4.6 + 23.6 * gone, al = cl (1.5 - 2.6 * gone);
    for (int q = -1; q <= 1; q += 2)
    {
        for (int i = 0; i <= n; ++i)
        {
            if (raw (i, A, 0) * q <= 1) continue; const int from = i; juce::Path cap; cap.startNewSubPath (pt (X (from), -q * (ce + fly))); for (; i <= n && raw (i, A, 0) * q > 1; ++i) cap.lineTo (pt (X (i), -raw (i, A, 0) * ce - q * fly)); cap.lineTo (pt (X (i - 1), -q * (ce + fly))); cap.closeSubPath();
            if (al > 0) solid2 (cap, C (.85 * al, 1)); G->setColour (C (1, 1)); G->fillRect (R ((float) (X (from) - 1.5), (float) (-q * ce - 1), (float) (X (i - 1) - X (from) + 3), 2.0f));
        }
        G->setColour (C (.55, 1)); G->fillRect (R (-124, (float) (q * ce - .36), 248, .72f));
    }
}
// The squares of the Delay, for every type of it. coarse (SAMPLE RATE and BITS, 1776): seen with fewer and larger squares, and with fewer steps of light
struct Board
{
    d v[25][13]; bool white[25][13]; Board() { for (auto& c : v) for (auto& q : c) q = 0; for (auto& c : white) for (auto& q : c) q = false; } void whiten (d from) { for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j) white[i][j] = v[i][j] > from; }
    void show (d coarse, d bits) const
    {
        const d c = coarse < .02 ? 1 : 1 + 2.4 * floor (coarse * 7 + .5) / 7; if (c < 1.01) { const int steps = bits > 9 ? 0 : juce::jmax (2, (int) pow (2, bits - 1.0)); for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j) { d q = cl (v[i][j]); if (steps) q = floor (q * steps + .5) / steps; rc ((i - 12) * 10.0, (j - 6) * 10.6, 8.4, 8.8, .05 + .95 * q, white[i][j], true, 1.5); } return; }
        const int nx = (int) ceil (12.3 / c), ny = (int) ceil (6.5 / c), steps = juce::jmax (2, (int) mx (2, bits)); const d k2 = cl ((c - 1) / 1.6);
        for (int a = -nx; a <= nx; ++a) for (int e = -ny; e <= ny; ++e)
        {
            d s = 0, n = 0, top = 0, w = 0; const d x0 = 12 + (a - .5) * c, x1 = x0 + c, y0 = 6 + (e - .5) * c, y1 = y0 + c; for (int i = juce::jmax (0, (int) floor (x0 + .5)); i <= juce::jmin (24, (int) ceil (x1 - .5)); ++i) for (int j = juce::jmax (0, (int) floor (y0 + .5)); j <= juce::jmin (12, (int) ceil (y1 - .5)); ++j) { const d part = mx (0, mn (x1, i + .5) - mx (x0, i - .5)) * mx (0, mn (y1, j + .5) - mx (y0, j - .5)); if (part < .001) continue; const d q = cl (v[i][j]); s += part * q * q; n += part; if (part > .3) top = mx (top, q); w += white[i][j] ? part : 0; }
            if (n < .05) continue; const d q = cl (mix (1.05 * sqrt (s / n), .30 * top + .82 * sqrt (s / n), k2)), l = floor (q * steps + mix (.5, .66, k2)) / steps; rc (a * c * 10.0, e * c * 10.6, 10 * c - 1.6, 10.6 * c - 1.8, .05 + .95 * cl (l), w / n > .5, true, mn (3, 1.5 * c));
        }
    }
};
// Ping-pong (757): a ball of light jumps from wall to wall, at a wall with every repeat. TIME how long a jump takes, FEEDBACK how many there are, MIX how bright it is. Every note throws its own ball
void pingBall (Board& b, const double* age, d per, d fb, d m)
{
    static constexpr int nx = 25, ny = 13; static thread_local d lit[nx][ny]; for (auto& c : lit) for (auto& q : c) q = 0; auto side = [] (int e) { return e == 0 ? 0 : e % 2 ? -1 : 1; }; const d bright = mix (.24, 1.35, m), slow = mn (.012, per * .05), tail = 9;
    auto spot = [&] (d bx, d by, d w, d amt) { const int x0 = (int) floor (bx - 2.6 * w) + 12, x1 = (int) ceil (bx + 2.6 * w) + 12; for (int i = juce::jmax (0, x0); i <= juce::jmin (nx - 1, x1); ++i) for (int j = 0; j < ny; ++j) lit[i][j] = mx (lit[i][j], amt * gau (hypot (i - 12 - bx, (j - 6) * 1.06 - by), w)); };
    for (int h = 0; h < 4; ++h)
    {
        for (d q = 0; q < tail; q += 1)
        {
            const d on = age[h] - q * mx (.004, slow); if (on < 0) continue; const d legs = on / per, am = pow (fb, legs * .62); if (am < .02 || legs > 400) continue; const int e = (int) floor (legs); const d u = legs - e, x0 = side (e) * 11.5, x1 = side (e + 1) * 11.5, hop = (e == 0 ? 6 : 10.5) * pow (mix (.80, .97, fb), e);
            spot (mix (x0, x1, u), 5.6 - hop * 4 * u * (1 - u) * .98, 1.35, (e == 0 ? mx (bright, .55 * (1 - u)) : bright) * am * (1 - q / tail));
        }
        // where it touches a wall a small ring runs out
        const int now_ = (int) floor (age[h] / per); for (int e = juce::jmax (1, now_ - 4); e <= now_; ++e) { const d on = age[h] - e * per, am = pow (fb, e * .62) * bright; if (am < .02 || on > .7) continue; for (int i = 0; i < nx; ++i) for (int j = 0; j < ny; ++j) { const d r = hypot (i - 12 - side (e) * 12, (j - 6) * 1.06 - 5.6), q = on - r / 30; if (r < 5.5 && q >= 0) lit[i][j] = mx (lit[i][j], .75 * am * exp (-9 * q)); } }
    }
    for (int i = 0; i < nx; ++i) for (int j = 0; j < ny; ++j) { const d v = cl (lit[i][j]); b.v[i][j] = v; b.white[i][j] = v > .78; }
}
void delayTiles (Board& b, d age, d per, d fb, d m)
{
    for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j)
    {
        d v = 0, w = 0;
        for (int k = 0; k < 40; ++k)
        {
            const d am = pow (fb, k), on = age - k * per; if (on < 0 || am < .012) break; const d r = mx (abs (i - 12), abs (j - 6) * 1.7);
            const d q = (on - r * .128 * per) * 1.25 / per; if (q < 0) continue; const d e = am * exp (-mix (2.7, 1.15, fb) * q); if (k) v = mx (v, e * mix (.10, 1, m)); else w = mx (w, e * exp (-r * .05));
        }
        b.v[i][j] = mx (v, w); b.white[i][j] = mx (v, w) > .8;
    }
}
// ---- the new types on the same squares (his picks of 30 Dec, 00:27 to 02:18). age: how long ago each of the last notes was
d ring (d age, d out) { return age <= 0 ? 0 : (1 - exp (-age / .008)) * exp (-age / out); }
// Tape (1770): three snakes, one for each head. They set off together with the sound; the second needs twice as long, the third three times. At the end of its way each reaches its head and that lights up: the echo. What the heads read sets off again.
// keep: how much is left after one round; heads: which of them are on: the way of one that is off stays dark
void tapeSnakes (Board& b, const double* age, d per, d keep, int heads, d m)
{
    constexpr int bins = 1200; constexpr d each = .005; static thread_local std::array<float, bins> written; written.fill (0); static constexpr d reads[] { 1.0, .86, .74 }; const d T = mx (.05, per), bright = mix (.35, 1.0, sqrt (m)); d sum = 0; for (int h = 0; h < 3; ++h) if (heads & (1 << h)) sum += reads[h];
    for (int h = 0; h < 4; ++h) if (age[h] >= 0 && age[h] < bins * each - .01) { auto& q = written[(size_t) (age[h] / each)]; q = mx (q, 1.0f); }
    for (int i = bins; --i >= 0;) if (const float a = written[(size_t) i]; a > .03f) for (int h = 0; h < 3 && sum > 0; ++h) if (heads & (1 << h)) if (const int to = i - juce::jmax (1, (int) (T * (h + 1) / each)); to >= 0) written[(size_t) to] = (float) mn (1, written[(size_t) to] + a * keep * reads[h] / sum);
    for (int h = 0; h < 3; ++h)
    {
        struct Cell { int i, j; }; std::array<Cell, 51> way {}; int L = 0; const int y0 = 1 + h * 4; for (int q = 0; q <= 12; ++q) { const int up = q % 2; for (int s = 0; s < 3; ++s) way[(size_t) L++] = { q * 2, y0 + (up ? 2 - s : s) }; if (q < 12) way[(size_t) L++] = { q * 2 + 1, y0 + (up ? 0 : 2) }; }
        const bool on = heads & (1 << h); std::array<d, 52> lit {}; d at = 0; if (on) for (int i = 0; i < bins; ++i) if (const d a = written[(size_t) i]; a > .03)
        {
            const d gone = i * each, l = pow (a * reads[h], .55) * bright, p = floor (gone / (T * (h + 1)) * (L - 1)); at = mx (at, l * ring (gone - T * (h + 1), .14)); if (p > L + 34) continue; for (int s = juce::jmin (L - 1, (int) p); s >= 0 && p - s < 34; --s) lit[(size_t) s] = mx (lit[(size_t) s], l * exp (-(p - s) / 6.0));
        }
        for (int s = 0; s < L; ++s) { auto& q = b.v[way[(size_t) s].i][way[(size_t) s].j]; q = mx (q, mx (on ? .10 : .035, lit[(size_t) s])); } for (int k = 0; k < 3; ++k) { auto& q = b.v[24][y0 + k]; q = mx (q, on ? .30 + .9 * at : .10); }
    }
    b.whiten (.8);
}
// Reverse (1755): the picture of Stereo, backwards: the light gathers from the edges and closes in the middle, just when the echo stops
void backwards (Board& b, const double* age, d per, d fb, d m)
{
    const d P = mx (.05, per), bright = mix (.35, 1.0, sqrt (m)); struct Swell_ { d left, l; }; std::array<Swell_, 64> all {}; int n = 0; for (int h = 0; h < 4; ++h) { d a = 1; for (int k = 1; k < 40 && a > .03 && n < 64; ++k, a *= fb) if (const d left = (k + 1) * P - age[h]; left > 0 && left < 3 * P) all[(size_t) n++] = { left, pow (a, .8) * bright }; }
    for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j) { const d r = mx (abs (i - 12), abs (j - 6) * 1.7); d v = 0; for (int e = 0; e < n; ++e) { const d left = all[(size_t) e].left - r * .075 * P; if (left >= 0 && left < P * 1.3) v = mx (v, all[(size_t) e].l * exp (-left / (.30 * P))); } for (int h = 0; h < 4; ++h) v = mx (v, .9 * ring (age[h], .10) * gau (r, 2.2)); b.v[i][j] = v; } b.whiten (.8);
}
// Cloud (1759): the first echo is a clean ring, the next ones scatter, until it only sparkles. DIFFUSION: how soon
void scatter (Board& b, const double* age, d per, d fb, d m, d diffuse)
{
    const d T = mx (.05, per), bright = mix (.35, 1.0, sqrt (m)); struct Echo_ { d age, l, far; int k; }; std::array<Echo_, 80> all {}; int n = 0; for (int h = 0; h < 4; ++h) { d a = 1; for (int k = 0; k < 24 && a > .03 && n < 80; ++k) { const d on = age[h] - k * T; if (on < 0) break; if (on < .9 + 1.4 * T) all[(size_t) n++] = { on, pow (a, .7) * (k ? bright : 1), cl (k / 6.0 * diffuse / .7), k }; a *= k ? fb : .9; } }
    for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j) { const d r = mx (abs (i - 12), abs (j - 6) * 1.7); d v = 0; for (int e = 0; e < n; ++e) { const auto& q = all[(size_t) e]; const d own = q.far > 0 ? hs (i * 13.7 + j * 71.3 + q.k * 5.1) : 0, on = q.age - (1 - q.far) * r * .10 * T - q.far * own * 1.35 * T; if (on < 0) continue; const d l = q.l * exp (-on / (.085 + .14 * q.far)); if (l > v) v = mx (v, l * (1 - .35 * q.far * hs (i * 3.1 + j * 17.7 + q.k))); } b.v[i][j] = v; } b.whiten (.8);
}
// Analog (1771): with every echo squares light up in random places and blink away, fewer with every echo. TONE pulled down turns them, step by step, into lamps that warm the squares around them and cool down slowly (1772). count: how many notes there were
void lamps (Board& b, const double* age, int count, d per, d fb, d m, d tone)
{
    const d T = mx (.05, per), bright = mix (.35, 1.0, sqrt (m)), soft = cl ((1 - tone) * 1.5); static thread_local d warm[25][13]; for (auto& c : warm) for (auto& q : c) q = 0; static thread_local bool hot[25][13]; for (auto& c : hot) for (auto& q : c) q = false;
    for (int h = 0; h < 4; ++h)
    {
        d a = 1; for (int k = 0; k < 24 && a > .03; ++k)
        {
            const d on = age[h] - k * T; if (on < 0) break; const d am = a; a *= k ? fb : .9; if (on > 2) continue; const int no = ((count - h) * 31 + k * 7) % 7919; const d l = pow (am, .45) * (k ? bright : 1);
            if (soft < .995 && on < .8) for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j)
            {
                if (hs (i * 12.9898 + j * 78.233 + no * .37) > .05 + .21 * pow (am, .7)) continue; const d q = on - .05 * hs (i * 3.3 + j * 9.1 + no), life = .07 + .34 * hs (i * 7.7 + j * 2.1 + no * 1.3); if (q < 0) continue; const bool blinks = hs (i + j * 31.0 + no * 2.2) > .55;
                b.v[i][j] = mx (b.v[i][j], (1 - soft) * l * (q < life ? 1 - .35 * q / life : exp (-(q - life) / .045)) * (.42 + .58 * hs (i * 4.9 + j * 6.1 + no * .7)) * (blinks && fr (q / .085) > .55 ? .25 : 1));
            }
            if (soft > .005) for (int q = 0; q < 4 + (int) (7 * am); ++q)
            {
                const d t = on - .035 * q * hs (q + no), out = .16 + .10 * hs (q * 3.1 + no); if (t <= 0) continue; const d w = soft * l * (1 - exp (-t / .018)) * (.62 * exp (-t / out) + .38 * exp (-t / (out * 2.6))); const int x0 = (int) (1.5 + 23 * hs (q * 17.3 + no * .71)), y0 = (int) (1.5 + 11 * hs (q * 5.9 + no * 1.13));
                for (int x = juce::jmax (0, x0 - 3); x <= juce::jmin (24, x0 + 3); ++x) for (int y = juce::jmax (0, y0 - 3); y <= juce::jmin (12, y0 + 3); ++y) { const d r2 = (x - x0) * (x - x0) + (y - y0) * (y - y0); warm[x][y] = mx (warm[x][y], w * (r2 < .5 ? 1.15 : .80 * exp (-r2 / 3.6))); if (r2 < .5 && w > .42) hot[x][y] = true; }
            }
        }
    }
    for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j) b.v[i][j] = mx (b.v[i][j], warm[i][j]); b.whiten (.8); for (int i = 0; i < 25; ++i) for (int j = 0; j < 13; ++j) b.white[i][j] = b.white[i][j] || hot[i][j];
}
void diffuserLook (int look, d fc, d res, d shape, d t)
{
    const int n = 2400; const d sr = 48000, Q = exp (5.26 * res * res) / 32, w0 = TAU * fc / sr, al = sin (w0) / (2 * Q); const int stages = ss::filters::diffuserStages ((float) shape);
    std::vector<d> y ((size_t) n + 1); std::vector<bool> jump ((size_t) n + 1, false); d prev = 0, turns = 0, lastV = 0;
    for (int i = 0; i <= n; ++i)
    {
        const d f = 20 * pow (1000.0, (d) i / n), w = TAU * f / sr; const std::complex<d> z = std::polar (1.0, -w); const auto h = ((1 - al) - 2 * cos (w0) * z + (1 + al) * z * z) / ((1 + al) - 2 * cos (w0) * z + (1 - al) * z * z);
        d ph = -std::arg (h); if (i == 0) { if (ph < 0) ph += TAU; turns = ph; } else { d dd = ph - prev; while (dd < -PI) dd += TAU; while (dd > PI) dd -= TAU; turns += dd; } prev = ph;
        const d v = fr (turns * stages / TAU); jump[(size_t) i] = i > 0 && v < lastV - .5; lastV = v; y[(size_t) i] = v;
    }
    const d top = -50, bot = look == 1 ? 40 : 52, X0 = -124, X1 = 124; auto X = [&] (int i) { return mix (X0, X1, (d) i / n); }; auto Y = [&] (d v) { return mix (top, bot, v); };
    juce::Path line, fill; fill.startNewSubPath (pt (X0, 71)); int lines = 0;
    for (int i = 0; i <= n; ++i) { if (jump[(size_t) i]) { ++lines; fill.lineTo (pt (X (i), Y (1))); line.lineTo (pt (X (i), Y (1))); line.lineTo (pt (X (i), Y (0))); fill.lineTo (pt (X (i), Y (0))); } const P q = pt (X (i), Y (y[(size_t) i])); i ? line.lineTo (q) : line.startNewSubPath (q); fill.lineTo (q); }
    fill.lineTo (pt (X1, 71)); fill.closeSubPath(); const d many = cl (lines / 45.0);
    if (look == 1) { G->setGradientFill (juce::ColourGradient (C (.85, 0), pt (0, top), C (.12, 0), pt (0, 71), false)); G->fillPath (fill); } else { G->setColour (C (.72, 0)); G->fillPath (fill); }
    { juce::Graphics::ScopedSaveState k (*G); G->reduceClipRegion (fill); for (int s = -1; s <= 1; s += 2) { const d u = fr (t), at = cl (std::log (fc / 20) / std::log (1000.0)) * 248 - 124 + s * 200 * u; juce::ColourGradient g (C (0, 1), pt (at - 55, 0), C (0, 1), pt (at + 55, 0), false); g.addColour (.5, C (.13 * sin (PI * u), 1)); G->setGradientFill (g); G->fillRect (R ((float) at - 55, -70, 110, 142)); } }
    stk (line, 1 - .35 * many, 1.7 - .8 * many, 1, many < .4);
}

// ---- Bode, Left down, right up: a waterfall on the left, a fountain on the right. The left side goes down, the right side up, and they never run into one thing ----
P fallAndRise (d u, d l, d sd, d s, d sp, d t) { const d w = 1 + (.6 + 2.2 * s) * pow (cl ((u - .48) / .52), 1.7); return pt (sd * (60 + 8 * sp) + (l - .5) * 52 * w + 2 * sin (TAU * (u * 2 + l * 3 - t * .1)), sd * (78 - 156 * u)); }
void bodeOpposite (const std::vector<d>& v, d T)
{
    const d s0 = abs (v[0] - .5) * 2, sp = v[1], bl = v[2], fb = v[3] * .82, m = v[4], gap = mix (.022, .15, v[5]), dr = v[6]; const d L0 = mix (.012 + .045 * s0, .20, bl); const int n = (int) (170 * mix (1, wideX, .6));
    for (int i = 0; i < n; ++i)
    {
        const d sd = i & 1 ? 1 : -1, l = hs (i * 1.7 + 3), u0 = fr (hs (i + 40) + T * .16 * 1.0 * (.75 + .5 * hs (i + 9))), wet = cl ((m - hs (i + 77)) * 9 + .5 * (m > .02)), size = .8 + 1.1 * hs (i + 5), s = cl (s0 + dr * .7 * sin (TAU * (T * .35 + u0 + l)), 0, 1.5);
        auto trail = [&] (d u1, d ss_, d len, d al, d wd, int white) { const d on = swept (u1); al *= 1 + 1.3 * on; wd *= 1 + .5 * on; if (on > .45) white = 1; const int q = 7; P a1; for (int j = 0; j <= q; ++j) { const d u = u1 - len * (1 - (d) j / q); P z = fallAndRise (cl (u, -.05, 1.05), l, sd, ss_, sp, T); z.x *= (float) wideX; if (j && u > 0 && u < 1) ln (a1.x, a1.y, z.x, z.y, al * (.12 + .88 * j / q) * sin (PI * cl (u * 1.02)) * 1.25, wd, white); a1 = z; } dt (a1.x, a1.y, wd * .62, al * sin (PI * cl (u1)) * (1 - .55 * bl), white); };
        if (wet < 1) { P z = fallAndRise (hs (i + 40), l, sd, 0, 0, 0); z.x *= (float) wideX; dt (z.x, z.y, .9 * size, .38 * (1 - wet), 1); }   // the sound as it was: it stands still
        if (wet > 0) { const int soft = 1 + (int) (3.99 * bl); for (int b = 0; b < soft; ++b) { const d off = soft == 1 ? 0 : (b - (soft - 1) / 2.0) * .055 * bl; trail (u0 + off * .5, s + off, L0, wet * (b ? .42 : .95) * (1 - .25 * bl), size * (1 + .5 * bl), i % 9 == 0 && b == 0); } for (int r = 1; r < 6; ++r) { const d al = pow (fb, r); if (al < .05) break; trail (u0 - gap * r, s * (1 + .5 * r), L0 * .8, wet * al * .8, size * .85, 0); } }
    }
}
// ---- Distortion: a picture for each mode. DRIVE does to it what the mode does to the sound, TONE takes the colour out, MIX sets how fast it moves (never fast) ----
// (one value per step in x that changes into another as t goes on, and what is made of it)
thread_local d D = 0, T = 0;
// what a hit does to the pictures: up (u, v) = how much higher everything stands at a place (u: 0 left .. 1 right, v: 0 back .. 1 front). 1 = as without a hit
struct Hit { int way = 0, count = 0; d age[4] { 9, 9, 9, 9 }, much = 0, level = 0, hard = 0; }; thread_local Hit hit;
const Carries carries { [] { return [b = beat, w = wideX, d1 = D, t1 = T, h = hit] { beat = b; wideX = w; D = d1; T = t1; hit = h; }; } };
d rise (d t, d in, d out) { return t <= 0 ? 0 : (1 - exp (-t / in)) * exp (-t / out); }
d push (d u, d v)
{
    d s = 0; const d m = hit.much; if (hit.way == 0 || m <= 0) return 0; if (hit.way == 10) return m * 1.25 * (hit.level - .42);
    for (d t : hit.age) if (t > 0 && t < 4) switch (hit.way)
    {
        case 1: s += 1.05 * rise (t, .014, .17); break;                                                                   // Jump
        case 2: s += .95 * exp (-t / .30) * sin (TAU * 2.9 * t) * (t < .02 ? t / .02 : 1); break;                          // Spring
        case 3: { const d q = (sqrt ((u - .5) * (u - .5) * 4 + .02) - 2.1 * t + .02) / .20; s += 1.45 * exp (-q * q) * exp (-t * .9); break; }  // From the middle
        case 4: { const d q = (u - 2.0 * t + .10) / .11; s += 1.45 * exp (-q * q); break; }                                // Left to right
        case 5: { const d q = (v - 2.2 * t + .12) / .20; s += 1.35 * exp (-q * q); break; }                                // Towards you
        case 6: s += .22 * rise (t, .02, .20); break;                                                                      // Rush (T does the rest)
        case 7: s += .18 * rise (t, .014, .22); break;                                                                     // More drive (D does the rest)
        case 9: case 21: case 22: case 23: case 24: case 25: case 26: case 41: case 42: case 43: case 44: case 45: case 46: case 47: case 48: case 49: case 50: case 51: s += (hit.way == 21 || hit.way == 24 ? .85 : hit.way == 23 || hit.way == 25 || hit.way > 40 ? .50 : 1.0) * (-.80 * exp (-pow ((t - .035) / .032, 2)) + 1.25 * (t > .06 ? rise (t - .06, .02, .20) : 0)); break;    // Ducks, then shoots up (21 to 23: and follows the loudness; 24 to 26: and rushes on)
        case 52: case 53: case 54:                                                                                          // the Stomp Box: a ring runs out from the middle, the same way in every direction (53: a second one behind it; 54: the foot comes down first)
        {
            const d r = hypot ((u - .5) * 2.5, (v - .5) * 2.0), t1 = hit.way == 54 ? t - .055 : t; auto ring_ = [&] (d w, d big) { const d q = (r - 2.45 * w + .08) / (.165 + .04 * w); return w <= 0 ? 0 : big * exp (-q * q) * exp (-w * .8); };
            s += ring_ (t1, 1.55); if (hit.way == 53) s += ring_ (t - .17, 1.05); if (hit.way == 54) s -= .95 * exp (-pow ((t - .035) / .034, 2)) * exp (-r * r * 1.6); break;
        }
        default: break;
    }
    if ((hit.way > 20 && hit.way < 24) || (hit.way > 40 && hit.way < 52)) s += (hit.way == 21 ? 1.0 : hit.way == 22 ? .55 : 1.25) * (hit.level - .42);
    s *= m; return s > 0 ? 1.25 * tanh (s / 1.25) : s;
}
d up (d u, d v = .5, d k = 1) { return mx (.06, 1 + k * push (u, v)); }
d node (d i, d t, d s, int wrap = 0) { if (wrap) i = i - wrap * floor (i / wrap); const d it = floor (t), f = sm (cl ((t - it - .15) / .7)); return mix (hs (i * 1.31 + it * 7.77 + s * 17.7), hs (i * 1.31 + (it + 1) * 7.77 + s * 17.7), f) * 2 - 1; }
d J (d x, d t, d s = 0, int wrap = 0) { const d i = floor (x); return mix (node (i, t, s, wrap), node (i + 1, t, s, wrap), x - i); } d Sm (d x, d t, d s = 0, int wrap = 0) { const d i = floor (x); return mix (node (i, t, s, wrap), node (i + 1, t, s, wrap), sm (x - i)); }
d rough (d x, d t, d s) { return mix (Sm (x * .8, t, s) * .85, J (x * 1.1, t, s) * .55 + J (x * 3.1, t, s + 3) * .42 + J (x * 7.3, t, s + 5) * .24, D) * (1 + .35 * D); }
d tongue (d x, d t, d s, int wrap = 0) { return mix (.5 + .5 * Sm (x, t, s, wrap), .78 * pow (abs (J (x * 2, t, s, wrap * 2)), .75) + .30 * abs (J (x * 5, t * 1.3, s + 2, wrap * 5)), .9 * D) * .75 + .25 * (.5 + .5 * sin (t * 1.4 + (wrap ? 0 : x))); }
d spike (d x, d t, d s, int wrap = 0) { return mix (.35 + .35 * Sm (x * .5, t, s, wrap / 2), pow (.5 + .5 * J (x * 1.4, t, s, wrap ? (int) (wrap * 1.4) : 0), 4.5) * 2.1 + .05, D); }
d hump (d u) { return pow (sin (PI * cl (u, .001, .999)), .55); } d sig (d v) { return 1 / (1 + exp (-cl (v, -40, 40))); }
juce::Colour shade (d v) { v *= shine; if (v > 1) v = 1 + (v - 1) * (1 - .75 * pale); return v < 1 ? ss::ui::display().interpolatedWith (col, (float) cl (v)) : col.interpolatedWith (juce::Colours::white, (float) cl (v - 1)); }
template <class Fn> void full (Fn f, d base, juce::Colour c, int n = 260) { juce::Path q; q.startNewSubPath (pt (-124, base)); for (int i = 0; i <= n; ++i) q.lineTo (pt (-124 + 248.0 * i / n, f ((d) i / n))); q.lineTo (pt (124, base)); q.closeSubPath(); G->setColour (c); G->fillPath (q); }
// one layer: solid (what is behind it is hidden) or glass
template <class Fn> void solid (Fn f, d base, d fill, d al, d w, bool wh, int n = 420) { full (f, base, juce::Colours::black, n); full (f, base, C (fill, 0), n); plt (-124, 124, f, al, w, wh, n, false); }
template <class Fn> void glass (Fn f, d base, d fill, d al, d w, bool wh, int n = 420) { full (f, base, C (fill, 0), n); plt (-124, 124, f, al, w, wh, n, false); }
// ranges passing by: h (x, k, u), 0 = the ground, 1 = high
template <class Fn> void ranges (Fn h, int n = 5, d top = -14, d span = 74, int res = 420) { for (int k = 0; k < n; ++k) { const d z = k / (n - 1.0), y0 = top + span * z, sp = .35 + 1.5 * z; solid ([=] (d u) { return y0 - (13 + 25 * z) * h (u * (5 - 2.2 * z) + T * sp, k, u); }, 72, .10 + .24 * z, .3 + .7 * z, .9 + 1.2 * z, k == n - 2, res); } }
// rows rolling in: h (x, id, u, v)
template <class Fn> void roll (Fn h, int nr = 13, d spd = .6, d H0 = 7, d H1 = 52, d w0 = 38, d w1 = 19, int res = 420) { const d q0 = T * spd; for (int j = 0; j <= nr; ++j) { const d v = (j + fr (q0)) / nr, id = j - floor (q0), y0 = -36 + 118 * pow (v, 1.7), on = cl (v * 7), H = H0 + H1 * pow (v, 1.4); auto f = [=] (d u) { return y0 - H * up (u, v) * h ((u - .5) * mix (w0, w1, v) + 60, id, u, v); }; full (f, y0 + 26 * v + 8, juce::Colours::black, res); plt (-124, 124, f, on * (.25 + .75 * v), .7 + 1.4 * v, (int) abs (id) % 5 == 2, res, false); } }
// flames, one in front of the other: h (u, k)
template <class Fn> void fire (Fn h, int n = 4, d H0 = 104, d dH = 22, bool down = false, int res = 420) { for (int k = 0; k < n; ++k) { const d H = H0 - dH * k; glass ([=] (d u) { const d h1 = H * h (u, k) * up (u, n > 1 ? k / (n - 1.0) : 1); return down ? -72 + h1 : 72 - h1; }, down ? -72 : 72, .13 + .14 * k, .5 + .16 * k, 1.1 + .3 * k, k == n - 1, res); } }
// a closed line round the middle: r (turn 0..1)
template <class Fn> void ring (Fn r, d al, d w, bool wh, d fill = 0, d cy = 0, int n = 480, d sx = 1.35, d sy = .95) { juce::Path q; for (int i = 0; i <= n; ++i) { const d u = (d) i / n; const P z = pol (r (u), TAU * u, sx, sy); const P e = pt (z.x, z.y + cy); i ? q.lineTo (e) : q.startNewSubPath (e); } q.closeSubPath(); if (fill > 0) { G->setColour (C (fill, 0)); G->fillPath (q); } if (al > .01) stk (q, al, w, wh, false); }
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
d folded (d v) { v = fr (v / 2) * 2; return v > 1 ? 2 - v : v; }                       // over the top it comes back down
// a plane in perspective, from the back to the front: h (x -1..1, z 0..1) lifts it
juce::Path poly (const std::vector<P>& v, bool closed = true) { juce::Path q; for (size_t i = 0; i < v.size(); ++i) i ? q.lineTo (v[i]) : q.startNewSubPath (v[i]); if (closed) q.closeSubPath(); return q; }
void solidPath (const juce::Path& q, juce::Colour c) { G->setColour (c); G->fillPath (q); }
#define ink ss::ui::display()
inline const auto none = [] (d, d, d, d) {};
template <class H, class B> void plane (H h, int nr, B between, d y0_ = -30, d dy = 86, d A0 = 20, d A1 = 18, bool net = false, d w0 = 86, d w1 = 46, int nc = 260)
{
    std::vector<P> last; for (int j = 0; j <= nr; ++j)
    {
        const d v = j / (d) nr, y0 = y0_ + dy * pow (v, 1.15), w = w0 + w1 * v; std::vector<P> l; l.reserve ((size_t) nc + 1); for (int i = 0; i <= nc; ++i) { const d x = -1 + 2.0 * i / nc; l.push_back (pt (x * w, y0 - h (x, v) * (A0 + A1 * v))); }
        auto f = l; f.push_back (pt (w, y0 + 60)); f.push_back (pt (-w, y0 + 60)); solidPath (poly (f), ink); stk (poly (l, false), .24 + .70 * v, .8 + .8 * v, j == nr - 5, false);
        if (net && ! last.empty()) for (int i = 0; i <= nc; i += 10) ln (last[(size_t) i].x, last[(size_t) i].y, l[(size_t) i].x, l[(size_t) i].y, .14 + .34 * v, .7 + .4 * v); last = l; between (v, y0, w, A0 + A1 * v);
    }
}
// a camera round a thing in space (up = minus)
struct Spot3 { d x, y, z; };
struct Eye { d yaw = .6, pitch = .42, s = 1, cx = 0, cy = 0; d toward (d x, d z) const { return x * sin (yaw) + z * cos (yaw); } d deep (Spot3 v) const { return toward (v.x, v.z) * cos (pitch) - v.y * sin (pitch); } P at (Spot3 v) const { const d x = v.x * cos (yaw) - v.z * sin (yaw), z = toward (v.x, v.z), y2 = v.y * cos (pitch) + z * sin (pitch), f = s / (1 - deep (v) * .0026); return pt (cx + x * f, cy + y2 * f); } };
d dome (d r) { return r < 1 ? sqrt (1 - r * r) : 0; }      // half a ball
// Asym: one peak and one bowl
struct Pair { d px, pz, bx, bz; }; Pair pair() { const d a0 = T * .45; return { -.42 + .05 * cos (a0), .50 + .09 * sin (a0), .42 + .05 * cos (a0 + 2), .52 + .08 * sin (a0 * .8 + 1) }; }
d peak (d r) { return mix (.8 * exp (-r * r * 10), 3.1 * exp (-r * 5.0), D); } d belly (d r, d R0) { return dome (r / R0); }
// Tube: a lava lamp, heated from below. Where the blobs are is worked out here, the picture itself further down (soft::lava)
struct LavaBlob { float x, y, r2; }; void lavaLamp(); void softBands();
// ---- hits that wreck the lines (Rectify and Sine Shaper, his wish of 25 Dec, 21:46): 11 to 20 ----
// a line goes through here on its way to the screen; without a hit it comes out as it went in
struct Blow { d t, w, seed; };   // one hit: its age, how badly things are broken right now (0..1 and a little more), its own chance
int blows (Blow* b) { int n = 0; for (int i = 0; i < 4; ++i) { const d t = hit.age[i]; if (t <= 0 || t > 1.4 || hit.hard <= 0) continue; const d w = (1 - pow (1 - cl (t / .10), 3)) * (1 - sm (cl ((t - .13) / .52))); if (w > .002 || (hit.way == 14 && t < .95)) b[n++] = { t, w * hit.hard, (hit.count - i) * 3.77 + 11 }; } return n; }
struct Spot { P p; d al = 1; int part = 0; };
P turned (P q, P c, d a, d k = 1) { const d x = q.x - c.x, y = q.y - c.y; return pt (c.x + (x * cos (a) - y * sin (a)) * k, c.y + (x * sin (a) + y * cos (a)) * k); }
P seedAt (int i, d seed) { return pt (-124 + 248 * (((i % 7) + .15 + .7 * hs (i * 3.1 + seed)) / 7), -69 + 138 * (((i / 7) + .15 + .7 * hs (i * 5.7 + seed)) / 4)); }   // 28 splinters of glass
Spot flown (P q, int i, const Blow& b) { const P c = seedAt (i, b.seed); const d dx = c.x, dy = c.y + 8, r = hypot (dx, dy) + 14, go = b.w * (16 + 34 * hs (i * 7.7 + b.seed)); auto z = turned (q, c, b.w * (hs (i * 9.1 + b.seed) - .5) * 2.6, 1 - .16 * b.w); return { pt (z.x + dx / r * go, z.y + dy / r * go + 20 * b.w * b.w), 1, i }; }
Spot wreck (P q, d u, d v)
{
    Blow bl[4]; const int n = blows (bl); Spot s { q }; for (int i = 0; i < n; ++i)
    {
        const auto& b = bl[i]; const d w = b.w; P& z = s.p; switch (hit.way)
        {
            case 12: { int j = 0; d x = -124; while (x < z.x && j < 30) { x += 7 + 22 * hs (j * 2.3 + b.seed); ++j; } const d st = floor (w * 6 + .5) / 6, r = hs (j * 3.1 + b.seed), f = hs (j * 8.3 + b.seed); z = pt (z.x + (f - .5) * 26 * st, z.y * (r > .72 ? 1 - 2.0 * cl (st) : 1) + (r - .5) * 128 * st); s.part = s.part * 31 + j; break; }   // cut into strips, every strip thrown up or down
            case 14: { const d f = (u - 1.7 * b.t + .16) / .24, e = exp (-f * f) * hit.hard; z = pt (z.x + 34 * e * cos (u * 44 - b.t * 26 + v * 2.4), z.y + 74 * e * sin (u * 44 - b.t * 26 + v * 2.4)); break; }   // a whip runs through, the lines fall over themselves
            case 15: { const P c = pt (-60 + 120 * hs (b.seed), -16 + 26 * hs (b.seed + 3)); const d dx = z.x - c.x, dy = (z.y - c.y) * 1.25, r = hypot (dx, dy) + 1e-3, th = atan2 (dy, dx), R0 = 74 * w * (1 + .34 * J (th * 4.5 + 20, 0, b.seed) + .10 * sin (th * 17 + b.t * 40)), r1 = pow (pow (r, 2.4) + pow (mx (0, R0), 2.4), 1 / 2.4), a = th + 1.1 * w * exp (-r / 46); z = pt (c.x + r1 * cos (a), c.y + r1 * sin (a) / 1.25); break; }   // a hole is torn into it
            case 16: { const d g = u * 74 + v * 13, k0 = floor (g), f = g - k0; auto tooth = [&] (d e) { return (((int) e & 1) ? 1 : -1) * pow (hs (e * 1.7 + b.seed), 1.6); }; const d flat = b.t < .07 ? sm (b.t / .035) * (1 - sm ((b.t - .035) / .035)) * cl (hit.hard) : 0; z.y = (float) (mix (z.y, 14, .9 * flat) + 118 * (b.t < .045 ? 0 : w) * mix (tooth (k0), tooth (k0 + 1), f)); break; }   // squashed flat, then all teeth
            case 17: { const P c = pt (-30 + 60 * hs (b.seed), -4); const d dx = z.x - c.x, dy = z.y - c.y, r = hypot (dx * .8, dy), side = hs (b.seed + 5) > .5 ? 1 : -1; z = turned (z, c, side * 7.2 * w * exp (-pow (r / 62, 2)), 1 - .30 * cl (w) * exp (-pow (r / 80, 2))); break; }   // a whirl winds them up
            case 18: { int best = 0; d m = 1e9; for (int j = 0; j < 28; ++j) { const P c = seedAt (j, b.seed); const d e = (c.x - z.x) * (c.x - z.x) + (c.y - z.y) * (c.y - z.y); if (e < m) { m = e; best = j; } } const auto f = flown (z, best, b); z = f.p; s.part = s.part * 31 + best; break; }   // splinters
            case 19: { const d step = floor (b.t / .04); d y = -69; int j = 0; while (y < z.y && j < 40) { y += 4 + 17 * hs (j * 1.9 + b.seed + step * 2.7); ++j; } const d r = hs (j * 4.1 + b.seed + step * 5.3); z.x += (float) ((r - .5) * 230 * w * (hs (j * 6.3 + step) > .35 ? 1 : .12)); if (hs (j * 9.7 + step * 1.3 + b.seed) < .42 * w) s.al = 0; s.part = s.part * 31 + j; break; }   // the signal is lost
            default: break;
        }
    }
    if (n > 0 && hit.way > 30 && hit.way < 41 && (v <= 1.1 || v > 1.5))
    {
        const auto& b = bl[0]; const d y0 = 22, S = cl (hit.hard, 0, 1.15), hill = mx (0, y0 - q.y), x = u + .010 * (1 - v), thin = .72 + .28 * v; auto at = [&] (d N_) { return pt (floor (x * N_), x * N_ - floor (x * N_)); }; auto rnd = [&] (d i) { return hs (i * 1.9 + b.seed); };
        d h = 0, w = b.w, H = (26 + 1.0 * hill) * S, dx = 0, on = cl (b.w * 1.7); const d flat = b.t < .08 ? sm (b.t / .03) * (1 - sm ((b.t - .035) / .045)) : 0; switch (hit.way)
        {
            case 31: { const P k = at (20); h = pow (sin (PI * k.y), .85) * (.55 + .60 * rnd (k.x)); break; }   // round teeth
            case 32: { const P k = at (10.5); const d e = abs (2 * k.y - 1) / .84; h = e < 1 ? pow (1 - pow (e, 4.5), .36) * (1 - .20 * exp (-pow ((k.y - .5) / .13, 2))) * (.78 + .34 * rnd (k.x)) : 0; break; }   // molars, a dent on top
            case 33: { const P k = at (13); const d late = abs (x - .5) * .30, t = b.t - late, e = t <= 0 ? 0 : (1 - pow (1 - cl (t / .09), 3)) * (1 - sm (cl ((t - .16) / .38))); h = sqrt (mx (0, 1 - pow (2 * k.y - 1, 2))) * 1.05 * e / mx (.2, on); on = mx (on, .4 * e); H = (34 + .55 * hill) * S; break; }   // domes, from the middle outwards
            case 34: { const bool jaw = v > 1.5; const P k = at (15); const d p0 = jaw ? fr (k.y + .5) : k.y, i = jaw ? floor (x * 15 + .5) + 40 : k.x; h = pow (sin (PI * p0), .62) * (.80 + .30 * rnd (i)); const d bite = exp (-pow ((b.t - .055) / .045, 2)) + .55 * exp (-pow ((b.t - .24) / .05, 2)); if (jaw) { s.p = pt (q.x, -80 + (46 * bite + 44 * h) * S * cl (b.w * 2.2)); return s; } H = (30 + .75 * hill + 10 * bite) * S; break; }   // two jaws bite
            case 35: { const P k = at (14); h = pow (sin (PI * pow (k.y, .52)), .9) * (.70 + .50 * rnd (k.x)); dx = 13 * h * h; break; }   // fins, all leaning one way
            case 36: { const P k = at (15); const d t = b.t - .30 * (k.x / 15), e = t <= 0 ? 0 : (1 - exp (-t / .016)) * (exp (-t / .13) * 1.35 + .25 * exp (-t / .4) * cos (t * 46)); h = pow (sin (PI * k.y), .7) * e; on = cl (mx (b.w * .9, 2.2 * e)); w = 1; H = (40 + .85 * hill) * S; break; }   // one after the other
            case 37: { const P k = at (32); const d e = abs (2 * k.y - 1) / .60; h = e < 1 ? pow (1 - pow (e, 5), .45) * (.25 + 1.05 * pow (rnd (k.x), 1.3)) : 0; break; }   // fingers
            case 38: { const P k = at (16); const d side = ((int) k.x & 1) ? 1 : -1; h = pow (sin (PI * k.y), .8) * (.62 + .58 * side * cos (b.t * 27)); break; }   // springing, every other one down
            case 39: { const P k = at (17); const d c = .3 + .4 * rnd (91), e = (k.x + .5) / 17 - c; h = pow (sin (PI * k.y), .72) * (.16 + 1.75 * exp (-pow (e / .15, 2))); H = (46 + .45 * hill) * S; break; }   // a crown, big in the middle
            case 40: { const d a = TAU * x * 23 + 1.1 * sin (x * 31 + b.seed); dx = 6.2 * sin (a) * S; h = .34 + .40 * cos (a + .9) * (.7 + .5 * rnd (floor (x * 23))); H = (30 + .62 * hill) * S; break; }   // crumpled like a can
            default: break;
        }
        s.p = pt (q.x + dx * cl (w * 1.5) * thin, mix (mix ((d) q.y, y0 - 1.38 * H * h * thin, on), y0 - 1.5, .92 * flat * cl (S)));
    }
    return s;
}
d broken() { Blow b[4]; const int n = blows (b); d w = 0; for (int i = 0; i < n; ++i) w = mx (w, hit.way == 14 ? .3 : b[i].w); return cl (w); }
void put (juce::Path& q, d al, d w, bool wh, bool glow) { if (al <= .004) return; if (glow) { G->setColour (C (al * .16, 0)); G->strokePath (q, juce::PathStrokeType ((float) (w * 3.6), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } G->setColour (C (al, wh)); G->strokePath (q, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
// a line that can be bent, cut, thrown about: place (u) = where it lies, v = which of several it is (0..1)
template <class Fn> void strand (Fn place, d v, d al, d w, bool wh, int n = 420, bool glow = false)
{
    Blow bl[4]; const int m = blows (bl); const int way = hit.way;
    if (m > 0 && way == 11)   // it snaps: the pieces fly off, turning, and find each other again
    {
        const auto& b = bl[0]; d u0 = 0; int j = 0; while (u0 < 1 && j < 40) { const d u1 = mn (1, u0 + .025 + .085 * hs (j * 2.9 + v * 41 + b.seed)); const P c = place ((u0 + u1) / 2); const d r1 = hs (j * 5.3 + v * 17 + b.seed), r2 = hs (j * 7.9 + v * 29 + b.seed), dx = (c.x * .5 + 70 * (r1 - .5)) * b.w, dy = (-58 * r2 + 22) * b.w * 1.3 + 46 * b.w * b.t * b.t * 9, a = (r1 - .5) * 9 * b.w; juce::Path q; const int k = juce::jmax (3, (int) (n * (u1 - u0))); for (int i = 0; i <= k; ++i) { auto z = turned (place (mix (u0, u1 - .004 * cl (b.w * 6), i / (d) k)), c, a); z.x += (float) dx; z.y += (float) dy; i ? q.lineTo (z) : q.startNewSubPath (z); } put (q, al, w, wh, glow && b.w < .05); u0 = u1; ++j; } return;
    }
    if (m > 0 && way == 13)   // blown to dust
    {
        const auto& b = bl[0]; const d gone = cl (b.w * 3.2), k = n / 2.4; if (gone < 1) { juce::Path q; for (int i = 0; i <= n; ++i) { auto z = place (i / (d) n); i ? q.lineTo (z) : q.startNewSubPath (z); } put (q, al * (1 - gone), w, wh, glow); }
        for (int i = 0; i < k; ++i) { const d u = (i + hs (i * 1.3 + v * 7)) / k, r1 = hs (i * 3.7 + v * 13 + b.seed), r2 = hs (i * 6.1 + v * 19 + b.seed), a = TAU * r2 + 2.2 * b.t, far = b.w * (12 + 96 * r1 * r1); const P z = place (u); dt (z.x + z.x * .22 * b.w + far * cos (a), z.y + far * .72 * sin (a) - 12 * b.w, (.55 + .95 * r1) * (.6 + .3 * w), al * gone * (1 - .45 * r1 * b.w), wh); } return;
    }
    if (m > 0 && way == 20)   // it comes loose at one end, falls, and is whipped tight again
    {
        const auto& b = bl[0]; const bool left = hs (v * 23 + b.seed) > .5; const d fall = b.t < .26 ? pow (b.t / .26, 1.7) : 0, back = b.t >= .26 ? exp (-(b.t - .26) / .13) : 0, h = cl (hit.hard, 0, 1.15); juce::Path q; for (int i = 0; i <= n; ++i) { const d u = i / (d) n, e = left ? u : 1 - u; auto z = place (u); const d drop = (fall + back * cos ((b.t - .26) * 34)) * h, ring = back * h * sin (e * PI * 7) * cos ((b.t - .26) * 62); z.x += (float) ((left ? -1 : 1) * 92 * abs (drop) * e * e); z.y += (float) (108 * drop * pow (e, 1.5) + 26 * ring + 9 * drop * sin (e * 13 + b.t * 17 + v * 5)); i ? q.lineTo (z) : q.startNewSubPath (z); } put (q, al, w, wh, glow); return;
    }
    for (int copy = 0; copy < (way == 19 && m > 0 ? 2 : 1); ++copy)
    {
        juce::Path q; bool down = false; int part = 0; for (int i = 0; i <= n; ++i) { const d u = i / (d) n; const auto z = wreck (place (u), u, v); if (z.al <= 0 || (down && z.part != part)) { put (q, al * (copy ? .45 : 1), w * (copy ? .6 : 1), copy ? ! wh : wh, glow && ! copy); q.clear(); down = false; } if (z.al <= 0) continue; const P e = copy ? pt (z.p.x + 9 * bl[0].w, z.p.y - 3 * bl[0].w) : z.p; down ? q.lineTo (e) : q.startNewSubPath (e); down = true; part = z.part; } put (q, al * (copy ? .45 : 1), w * (copy ? .6 : 1), copy ? ! wh : wh, glow && ! copy);
    }
}
// what lies under a line: goes with it where it can, and is gone where the line is in pieces
template <class Fn> void under (Fn place, d base, juce::Colour c, d v, int n = 300)
{
    const d b = broken(); const bool pieces = hit.way == 11 || hit.way == 12 || hit.way == 13 || hit.way == 18 || hit.way == 19 || hit.way == 20; const auto col_ = c.withMultipliedAlpha ((float) (pieces ? 1 - cl (b * 5) : 1 - .35 * b)); if (col_.getAlpha() < 2) return; juce::Path q; for (int i = 0; i <= n; ++i) { const d u = i / (d) n; const P z = pieces ? place (u) : wreck (place (u), u, v).p; i ? q.lineTo (z) : q.startNewSubPath (z); } for (int i = n; i >= 0; i -= 6) { const d u = i / (d) n; const P o = pt (place (u).x, base); q.lineTo (pieces || hit.way > 30 ? o : wreck (o, u, v).p); } q.closeSubPath(); G->setColour (col_); G->fillPath (q);
}
// the splinters themselves: thin edges, a breath of colour
void splinters()
{
    Blow bl[4]; if (hit.way != 18 || blows (bl) == 0) return; const auto& b = bl[0]; for (int i = 0; i < 28; ++i) { std::vector<P> v { pt (-124, -69), pt (124, -69), pt (124, 69), pt (-124, 69) }; const P c = seedAt (i, b.seed); for (int j = 0; j < 28 && ! v.empty(); ++j) { if (j == i) continue; const P e = seedAt (j, b.seed); const d nx = e.x - c.x, ny = e.y - c.y, k = nx * (e.x + c.x) / 2 + ny * (e.y + c.y) / 2; std::vector<P> o; for (size_t a = 0; a < v.size(); ++a) { const P p0 = v[a], p1 = v[(a + 1) % v.size()]; const d d0 = nx * p0.x + ny * p0.y - k, d1 = nx * p1.x + ny * p1.y - k; if (d0 <= 0) o.push_back (p0); if ((d0 < 0) != (d1 < 0)) { const d f = d0 / (d0 - d1); o.push_back (pt (mix (p0.x, p1.x, f), mix (p0.y, p1.y, f))); } } v = std::move (o); } if (v.size() < 3) continue; juce::Path q; for (size_t a = 0; a < v.size(); ++a) { const P z = flown (v[a], i, b).p; a ? q.lineTo (z) : q.startNewSubPath (z); } q.closeSubPath(); const d f = cl (b.w * 2.4); G->setColour (C (.07 * f * (.4 + hs (i * 3.3 + b.seed)), 0)); G->fillPath (q); G->setColour (C (.40 * f, 1)); G->strokePath (q, juce::PathStrokeType (.7f)); }
}
bool wild() { return ((hit.way > 10 && hit.way < 21) || (hit.way > 30 && hit.way < 41)) && broken() > 0; }
// Rectify, fourth round (his wish of 26 Dec, 00:42): 71 to 80. The wave is 62's, exactly; round it pointed, abstract shapes that keep coming up, one lot behind the other
struct Thorn { P at; d ang, len, wide, bend = 0, shoulder = 0, taper = 1; };   // where it stands, which way it points (0: up), how long, how wide at the foot; bend: it curls; shoulder: a crystal, straight up to there
void thorn (const Thorn& q, d al, d tone, d line = 1.1, bool ridge = true)
{
    if (q.len < 1 || al < .02) return; constexpr int n = 14; P mid[n + 1], l[n + 1], r[n + 1]; P z = q.at; d a = q.ang; const d st = q.len / n;
    for (int i = 0; i <= n; ++i) { const d u = i / (d) n, w = q.shoulder < 0 ? (u < .34 ? u / .34 : (1 - u) / .66) : q.shoulder > 0 ? (u < q.shoulder ? 1 + .25 * u / q.shoulder : 1.25 * (1 - (u - q.shoulder) / (1 - q.shoulder))) : pow (1 - u, q.taper); mid[i] = z; const d nx = cos (a), ny = sin (a); l[i] = pt (z.x - nx * q.wide * w / 2, z.y - ny * q.wide * w / 2); r[i] = pt (z.x + nx * q.wide * w / 2, z.y + ny * q.wide * w / 2); z = pt (z.x + sin (a) * st, z.y - cos (a) * st); a += q.bend / n; }
    juce::Path body, left, right, edge, spine; body.startNewSubPath (l[0]); left.startNewSubPath (l[0]); right.startNewSubPath (r[0]); edge.startNewSubPath (l[0]); for (int i = 1; i <= n; ++i) { body.lineTo (l[i]); left.lineTo (l[i]); right.lineTo (r[i]); edge.lineTo (l[i]); } for (int i = n; i >= 0; --i) { body.lineTo (r[i]); left.lineTo (mid[i]); right.lineTo (mid[i]); edge.lineTo (r[i]); } spine.startNewSubPath (mid[0]); for (int i = 1; i <= n; ++i) spine.lineTo (mid[i]);
    body.closeSubPath(); left.closeSubPath(); right.closeSubPath(); G->setColour (juce::Colours::black.withAlpha ((float) (.72 * al))); G->fillPath (body); G->setColour (C (tone * al, 0)); G->fillPath (left); G->setColour (C (tone * .36 * al, 0)); G->fillPath (right); if (ridge) { G->setColour (C (.40 * al, 0)); G->strokePath (spine, juce::PathStrokeType ((float) (line * .6))); }
    G->setColour (C (.95 * al, 0)); G->strokePath (edge, juce::PathStrokeType ((float) line, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void facet (P a, P b, P c, d tone, d al) { juce::Path q; q.startNewSubPath (a); q.lineTo (b); q.lineTo (c); q.closeSubPath(); G->setColour (juce::Colours::black.withAlpha ((float) (.6 * al))); G->fillPath (q); G->setColour (C (tone * al, 0)); G->fillPath (q); G->setColour (C (.62 * al, 0)); G->strokePath (q, juce::PathStrokeType (.7f, juce::PathStrokeType::curved)); }
void spikes (int look, const Blow& b, d S, d bite)
{
    const d t = b.t, seed = b.seed; auto rnd = [seed] (d i) { return hs (i * 1.73 + seed); };
    // one of them, coming up at its own time: out quickly and a little too far, a second push with the second bite, then down again
    auto come = [&] (d when, d hold = .20, d down = .34) { const d x = t - when; if (x <= 0) return 0.0; const d out_ = 1 - pow (1 - cl (x / .085), 3), over = .16 * exp (-x * 13) * sin (cl (x * 9) * PI * 2); return (out_ + over + .10 * bite) * (1 - sm (cl ((x - hold) / down))) * S; };
    // three lots, the furthest first; floor: side 1, ceiling: side -1
    auto lots = [&] (auto one, d ceiling = .62) { for (int lot = 0; lot < 3; ++lot) for (int side = -1; side <= 1; side += 2) one (lot, (d) side, (.34 + .30 * lot) , (side > 0 ? 1.0 : ceiling) * (.98 + .15 * lot), .085 * lot + (side < 0 ? .03 : 0)); };
    auto stand = [] (d x, d side) { return pt (x, side * 76); }; auto way = [] (d side, d lean) { return side > 0 ? lean : PI - lean; };   // straight into the picture, leaning by so much
    switch (look)
    {
        case 71: lots ([&] (int lot, d side, d al, d big, d when) { for (int i = 0; i < 6; ++i) { const d id = i * 11 + lot * 97 + side * 41, x = -124 + 248 * (i + .15 + .7 * rnd (id)) / 6; const int m = 3 + (int) (2.9 * rnd (id + 1)); for (int j = 0; j < m; ++j) { const d c = (j - (m - 1) / 2.0) / m, g = come (when + .035 * rnd (id + j + 3)); thorn ({ stand (x + c * 16, side), way (side, c * 1.25 + .16 * (rnd (id + j) - .5)), big * (34 + 50 * (1 - abs (c) * 1.3) * (.6 + .6 * rnd (id + j + 7))) * g, 7 + 5 * rnd (id + j + 5), 0, .70 }, al * cl (g * 3), .52, .9); } } }); break;   // crystals
        case 72: lots ([&] (int lot, d side, d al, d big, d when) { for (int i = 0; i < 7; ++i) { const d id = i * 7 + lot * 61 + side * 23, x = -124 + 248 * (i + .5 + .5 * (rnd (id) - .5)) / 7, dir = rnd (id + 1) < .5 ? -1 : 1, g = come (when + .05 * rnd (id + 2)), len = big * (52 + 38 * rnd (id + 3)) * g; const d a0 = way (side, -.45 * dir), bend = dir * side * (1.25 + .5 * rnd (id + 4)); P z = stand (x, side); d a = a0; for (int k = 0; k < 10; ++k) { if (k == 3 || k == 5 || k == 7) thorn ({ z, a - bend * (k == 5 ? -1 : 1) * .55, len * (.36 - .03 * k), 5.5 - .4 * k, -bend * .5 }, al * cl (g * 3), .45, .8, false); z = pt (z.x + sin (a) * len / 10, z.y - cos (a) * len / 10); a += bend / 10; } thorn ({ stand (x, side), a0, len, 13, bend, 0, .9 }, al * cl (g * 3), .50, 1.1); } }); break;   // thorns with thorns on them
        case 73: lots ([&] (int lot, d side, d al, d big, d when) { for (int i = 0; i < 5; ++i) { const d id = i * 13 + lot * 71 + side * 19, x = -124 + 248 * (i + .5 + .55 * (rnd (id) - .5) + .33 * (lot % 2)) / 5; for (int j = -6; j <= 6; ++j) { const d c = j / 6.0, g = come (when + .028 * abs (j) * .5 + .02 * rnd (id + j)); thorn ({ stand (x + c * 5, side), way (side, c * 1.12), big * (88 - 44 * abs (c) - 26 * rnd (id + j + 9) * ((j & 1) ? 1.4 : .4)) * g, 4.6 }, al * cl (g * 3), .55, .75, false); } } }); break;   // fans of needles
        case 74: { std::function<void (P, d, d, d, int, d, d, d)> branch = [&] (P z, d a, d len, d wide, int depth, d id, d al, d when) { const d g = come (when); if (g <= .01) return; const d bend = .5 * (rnd (id) - .5); if (depth > 0) for (int k = 0; k < 3; ++k) { const d u = .30 + .22 * k, e = (k & 1) ? 1 : -1; const d a1 = a + bend * u; const P q = pt (z.x + sin (a + bend * u / 2) * len * g * u, z.y - cos (a + bend * u / 2) * len * g * u); branch (q, a1 + e * (.62 + .22 * rnd (id + k + 3)), len * (.58 - .09 * k), wide * .66, depth - 1, id * 1.7 + k * 5 + 1, al, when + .035); } thorn ({ z, a, len * g, wide, bend }, al * cl (g * 3), .50, depth ? 1.1 : .8, false); };
            lots ([&] (int lot, d side, d al, d big, d when) { for (int i = 0; i < 4; ++i) { const d id = i * 9 + lot * 53 + side * 31; branch (stand (-124 + 248 * (i + .5 + .6 * (rnd (id) - .5) + .3 * (lot % 2)) / 4, side), way (side, .5 * (rnd (id + 1) - .5)), big * (60 + 24 * rnd (id + 2)), 12, 2, id, al, when + .04 * rnd (id + 4)); } }, .55); break; }   // antlers
        case 75: lots ([&] (int lot, d side, d al, d big, d when) { const int m = 7; for (int i = 0; i <= m; ++i) { const d id = i * 5 + lot * 37 + side * 17, x = -124 + 248 * (i + .5 * (lot % 2)) / m, g = come (when + .06 * rnd (id)), H = big * (34 + 58 * rnd (id + 1)) * g, hw = 20 + 8 * rnd (id + 2), a = al * cl (g * 3); if (H < 1) continue; auto at = [&] (d dx, d h) { return pt (x + dx, side * (76 - h * H)); }; const P tip = at (9 * (rnd (id + 3) - .5), 1), L = at (-hw, 0), R0 = at (hw, 0), m1 = at (-hw * .42, .30 + .14 * rnd (id + 4)), m2 = at (hw * .10 * (rnd (id + 5) - .5) * 6, .40 + .2 * rnd (id + 6)), m3 = at (hw * .48, .24 + .16 * rnd (id + 7)), c = at (hw * .1, 0); facet (L, m1, c, .22, a); facet (m1, m2, c, .40, a); facet (m2, m3, c, .16, a); facet (m3, R0, c, .10, a); facet (L, tip, m1, .62, a); facet (m1, tip, m2, .46, a); facet (m2, tip, m3, .24, a); facet (m3, tip, R0, .13, a); } }); break;   // folded paper
        case 76: for (int i = 0; i < 46; ++i) { const d id = i * 3.1, side = i % 4 == 3 ? -1 : 1, x = t - .30 * i / 46.0 * (1 + .2 * rnd (id)); if (x <= 0) continue; const d al = cl (x * 16) * (1 - sm (cl ((x - .16) / .34))) * cl (S * 1.4), v = 250 + 250 * rnd (id + 1), h = v * x - 330 * x * x, px = -118 + 236 * rnd (id + 2) + (rnd (id + 3) - .5) * 90 * x, len = 28 + 34 * rnd (id + 4), a = way (side, (rnd (id + 5) - .5) * (.5 + 5.5 * x)); thorn ({ pt (px, side * (82 - h * .85)), a, len * S, 6 + 7 * rnd (id + 6), .3 * (rnd (id + 7) - .5), -1 }, al * (.5 + .5 * rnd (id + 9)), .60, 1.0); } break;   // splinters thrown up, more and more of them
        case 77: lots ([&] (int lot, d side, d al, d big, d when) { for (int i = 0; i < 4; ++i) { const d id = i * 17 + lot * 43 + side * 29, x = -124 + 248 * (i + .5 + .5 * (rnd (id) - .5) + .35 * (lot % 2)) / 4; for (int j : { -4, 4, -3, 3, -2, 2, -1, 1, 0 }) { const d c = j / 4.0, g = come (when + .02 * abs (j)); thorn ({ stand (x + c * 9, side), way (side, c * .62), big * (84 - 34 * abs (c) + 12 * (rnd (id + j) - .5)) * g, 9.5, c * side * .95, 0, .62 }, al * cl (g * 3), .46, .9); } } }, .55); break;   // plants of blades
        case 78: lots ([&] (int lot, d side, d al, d big, d when) { const int m = 5; for (int i = 0; i < m; ++i) { const d id = i * 19 + lot * 47 + side * 13, x = -124 + 248 * (i + .5 + .5 * (lot % 2)) / m, g = come (when + .05 * rnd (id)), len = big * (74 + 22 * rnd (id + 1)) * g, shut = .55 + .45 * cl (bite * 1.2); for (int e = -1; e <= 1; e += 2) { thorn ({ stand (x + e * 17, side), way (side, e * .62), len, 11, -e * side * (1.05 + .75 * shut), 0, .8 }, al * cl (g * 3), .50, 1.1); thorn ({ stand (x + e * 9, side), way (side, e * .30), len * .52, 6, -e * side * (.5 + .7 * shut), 0, .8 }, al * cl (g * 3) * .8, .40, .8, false); } } }); break;   // pairs of claws, closing
        case 79: lots ([&] (int lot, d side, d al, d big, d when) { const int m = 4; for (int i = 0; i < m; ++i) { const d id = i * 21 + lot * 67 + side * 27, x = -124 + 248 * (i + .5 + .5 * (rnd (id) - .5) + .4 * (lot % 2)) / m, g = come (when + .05 * rnd (id + 1)); if (g < .02) continue; const P c = pt (x, side * (84 - (14 + 34 * rnd (id + 2)) * g)); const int n = 11; const d turn_ = (rnd (id + 3) - .5) * 1.6 * (1 + t * 1.6); for (int ring = 0; ring < 2; ++ring) for (int j = 0; j < n; ++j) { const bool long_ = (j % 2 == 0) != (ring == 1); thorn ({ c, TAU * (j + .5 * ring) / n + turn_, big * (ring ? .55 : 1.0) * (long_ ? 34 + 34 * rnd (id + j + 5) : 14 + 12 * rnd (id + j + 5)) * g, ring ? 6.0 : 8.5, 0, 0, .9 }, al * cl (g * 3) * (ring ? 1.0 : .85), .50, .9); } } }); break;   // stars, all spikes
        case 80: lots ([&] (int lot, d side, d al, d big, d when) { const int m = 5; for (int i = 0; i < m; ++i) { const d id = i * 23 + lot * 59 + side * 7, x = -124 + 248 * (i + .5 + .5 * (lot % 2)) / m, H = big * (70 + 30 * rnd (id)); for (int j : { 3, -3, 2, -2, 1, -1, 0 }) { const d g = come (when + .025 * abs (j) + .03 * rnd (id + 1)), h = H * (1 - .24 * abs (j)) * g, xx = x + j * 6.5; if (h < 1) continue; const d a = al * cl (g * 3); thorn ({ stand (xx, side), way (side, 0), h, 8.5 }, a, .48, 1.0); thorn ({ stand (xx, side), way (side, 0), h * .62, 4.6 }, a * .9, .10, .7, false); if (abs (j) < 2) { const d y = side * (76 - h - 7 * g), r = (j ? 2.6 : 4.2) * g; facet (pt (xx - r * .62, y), pt (xx, y - r * 1.7), pt (xx, y + r * 1.7), .75, a); facet (pt (xx + r * .62, y), pt (xx, y - r * 1.7), pt (xx, y + r * 1.7), .25, a); } } } }, .55); break;   // towers with a cut stone over each
        default: break;
    }
}
// Rectify, third round (his wish of 25 Dec, 23:45): 61 to 70. The wave dips into the lower half as well, and teeth come in from the ceiling and the floor
bool bites (int look)
{
    Blow bl[4]; const int n = blows (bl); if (n == 0 || look < 61 || look > 90) return false; d w0 = 0; for (int i = 0; i < n; ++i) w0 = mx (w0, bl[i].w); const auto& b = bl[0]; const d S = cl (hit.hard * 1.35, 0, 1.2), w = cl (w0 * 1.35), t = b.t, seed = b.seed; const d bite = exp (-pow ((t - .065) / .055, 2)) + .62 * exp (-pow ((t - .27) / .065, 2));
    const d Y = mix (22, look == 66 ? -6 : look == 68 ? -8 : 2, sm (w)); auto rnd = [&] (d i) { return hs (i * 1.9 + seed); }; 
    // a row of teeth from the ceiling (-1) or the floor (1): h (u) = how long each is, 0..1
    auto jaw = [&] (int side, auto h, d reach, d len, d al, d line) { juce::Path q, o; q.startNewSubPath (pt (-126, side * 80)); for (int i = 0; i <= 620; ++i) { const d u = i / 620.0; const P z = pt (-124 + 248 * u, side * (74 - (reach - 26 * (1 - w)) - len * h (u) * w)); q.lineTo (z); i ? o.lineTo (z) : o.startNewSubPath (z); } q.lineTo (pt (126, side * 80)); q.closeSubPath(); G->setColour (juce::Colours::black.withAlpha ((float) (.55 * w))); G->fillPath (q); G->setColour (C (al * .34 * w, 0)); G->fillPath (q); G->setColour (C (al * w, 0)); G->strokePath (o, juce::PathStrokeType ((float) line, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    auto row = [&] (d N_, d po, d shift, d id, d least) { return [=] (d u) { const d g = u * N_ + shift, i = floor (g), p0 = g - i; return pow (mx (0, sin (PI * p0)), po) * (least + (1.15 - least) * hs (i * 1.9 + seed + id)); }; };
    auto box = [&] (d N_, d shift, d id) { return [=] (d u) { const d g = u * N_ + shift, i = floor (g), e = abs (2 * (g - i) - 1) / .86; return e < 1 ? pow (1 - pow (e, 5), .34) * (.72 + .4 * hs (i * 2.7 + seed + id)) : 0; }; };
    auto closing = [=] (d u) { return sm ((t * 3.4 - u) / .22) * (1 - sm ((t - .24 - .22 * u) / .16)) * cl (S); };   // the zip, from left to right
    auto midway = [=] (d u) { return 4 + 9 * sin (u * 5 + T * .4); }; auto seam = [=] (d u) { return 12.5 * sin (TAU * u * 11); };
    // fifth round (his wish of 26 Dec, 03:36), 81 to 90: 63's long fangs and 67's mirror, with one sharp, jagged edge behind the wave and nothing that looks like an object
    // the edge: points that lean a little this way or that, never evenly spaced; po: how hollow their sides are; low: how far the edge comes back between two of them
    auto sharp = [&] (d N_, d po, d shift, d id, d least, d low = 0) { return [=] (d u) { const d x = u * N_ + shift, g = x + .22 * sin (x * 1.3 + id) + .10 * sin (x * 2.9 + id * 2), i = floor (g), p0 = g - i, k = .5 + .42 * (hs (i * 2.3 + seed + id + 4) - .5), v = p0 < k ? p0 / k : (1 - p0) / (1 - k), top = least + (1.15 - least) * hs (i * 1.9 + seed + id), a0 = low * hs (i * 3.3 + seed + id), a1 = low * hs ((i + 1) * 3.3 + seed + id); return mix (p0 < k ? a0 : a1, top, pow (v, po)); }; };
    auto cracked = [&] (d N_, d shift, d id) { return [=] (d u) { d y = 0, a = .62, q = N_; for (int o = 0; o < 4; ++o) { const d g = u * q + shift * (o + 1), i = floor (g), f0 = g - i; y += a * mix (hs (i * 1.9 + seed + id + o * 13), hs ((i + 1) * 1.9 + seed + id + o * 13), f0); a *= .66; q *= 2.1; } return y; }; };
    int also = 0;   // 84: the full wave has a mirror too, 87: the mirror is the jagged one, 88: the wave is as well
    if (look > 80)
    {
        const d in = 20 * bite * S; const int which = look; look = which == 83 || which == 84 ? 63 : 67; also = which;
        switch (which)
        {
            case 81: for (int k = 2; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (7.5 + 2.5 * k, 1.45, .3 * k + (e > 0 ? .55 : 0), k * 31 + (e > 0 ? 9 : 0), .20), in * (1 - .25 * k) - 4, (72 - 15 * k) * S, k ? .40 - .12 * k : .72, k ? .8 : 1.4); break;
            case 82: for (int k = 2; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (13 + 5 * k, 1.05, .4 * k + e * .3, k * 23 + e * 7 + 9, .35, .55), in * .9 + 3 * k, (46 - 6 * k) * S, k ? .38 - .12 * k : .72, k ? .8 : 1.4); break;
            case 83: for (int k = 2; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (7.5 + 2 * k, 1.55, .3 * k + (e > 0 ? .55 : 0), k * 31 + (e > 0 ? 9 : 0), .15), in * (1 - .25 * k) - 4, (80 - 16 * k) * S, k ? .42 - .12 * k : .9, k ? .9 : 1.6); break;
            case 84: for (int k = 2; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (10 + 3 * k, 1.35, .3 * k + (e > 0 ? .5 : 0), k * 19 + (e > 0 ? 5 : 0), .25, .2), in * (1 - .25 * k) - 2, (60 - 13 * k) * S, k ? .36 - .11 * k : .66, k ? .8 : 1.3); break;
            case 85: for (int k = 1; k >= 0; --k) for (int e = -1; e <= 1; e += 2) { auto own = sharp (15 + 4 * k, 1.35, .4 * k, k * 27 + 3, .55); jaw (e, [=] (d u) { const d room = 1 - cl (flip (Sm (u * 6.2 + T * .55 + 9, 0, 1) * 1.05) * 1.25); return own (u) * (.18 + .95 * room); }, in * .55 - 3, (68 - 14 * k) * S, k ? .30 : .74, k ? .8 : 1.4); } break;   // longest where the wave leaves room
            case 86: for (int k = 3; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (9 + 3.5 * k, 1.12, (k & 1 ? 1 : -1) * (.35 + .9 * t) + k * .6, k * 41 + e * 11 + 13, .30, .60), in * (.9 - .15 * k) + 7 * k, (52 - 5 * k) * S, k ? .34 - .07 * k : .60, k ? .7 : 1.2); break;   // ridge behind ridge, sliding past each other
            case 87: for (int k = 1; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (12 + 4 * k, 1.4, .4 * k + e * .25, k * 17 + e * 5 + 7, .3, .15), in * .7, (40 - 8 * k) * S, k ? .28 : .60, k ? .8 : 1.2); break;
            case 88: for (int k = 2; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (9 + 3 * k, 1.5, .35 * k + (e > 0 ? .5 : 0), k * 29 + (e > 0 ? 3 : 0), .2), in * (1 - .25 * k) - 3, (62 - 13 * k) * S, k ? .34 - .10 * k : .58, k ? .8 : 1.2); break;
            case 89: for (int k = 1; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, sharp (11 + 5 * k, 2.1, .5 * k + (e > 0 ? .5 : 0), k * 37 + (e > 0 ? 6 : 0), .45), 6 * S + in * .3, (84 - 20 * k) * S * (.50 + .55 * mn (1, bite * 1.3)), k ? .30 : .80, k ? .8 : 1.4); break;   // thin and very long, all the way to the middle
            case 90: for (int k = 2; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, cracked (6 + 2 * k, k * .37 + (e > 0 ? .4 : 0), k * 43 + (e > 0 ? 21 : 0)), in * .9 - 14 + 4 * k, (58 - 6 * k) * S, k ? .38 - .12 * k : .74, k ? .8 : 1.3); break;
            default: break;
        }
    }
    // behind the wave: the teeth
    else if (look > 70) { spikes (look, b, cl (hit.hard * 1.15, 0, 1.15), bite); look = 62; }   // (71 to 80: the wave stays 62's)
    else switch (look)
    {
        case 61: jaw (-1, row (13, .62, .5, 50, .7), 8 + 20 * bite * S, 26 * S, .30, .9); jaw (1, row (13, .62, 0, 60, .7), 8 + 20 * bite * S, 26 * S, .30, .9); jaw (-1, row (13, .62, 0, 0, .75), 28 * bite * S, 34 * S, .85, 1.6); jaw (1, row (13, .62, .5, 20, .75), 28 * bite * S, 34 * S, .85, 1.6); break;
        case 62: jaw (-1, row (18, .8, .5, 0, .75), 34 * bite * S, 26 * S, .85, 1.5); jaw (1, row (18, .8, .5, 20, .75), 34 * bite * S, 26 * S, .85, 1.5); break;
        case 63: for (int k = 2; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, row (7.5 + 2 * k, 1.7, .3 * k + (e > 0 ? .55 : 0), k * 31 + (e > 0 ? 9 : 0), .15), (20 - 5 * k) * bite * S - 4, (74 - 16 * k) * S, k ? .42 - .12 * k : .9, k ? .9 : 1.7); break;
        case 64: break;
        case 65: for (int k = 1; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, box (10 + 3 * k, e * (.42 * sin (t * 23) * w + .25) + .4 * k, k * 17 + e), 26 * bite * S + 3 * k, (32 + 6 * k) * S, k ? .34 : .85, k ? .9 : 1.6); break;
        case 66: jaw (-1, row (15, .62, .5, 0, .7), 4 * S, 16 * S, .40, 1.1); jaw (1, row (15, .62, 0, 20, .7), 14 * bite * S, 24 * S, .85, 1.6); break;
        case 67: jaw (-1, row (22, .7, .5, 0, .6), 6 * S, 15 * S, .55, 1.1); jaw (1, row (22, .7, .5, 0, .6), 6 * S, 15 * S, .55, 1.1); break;
        case 68: jaw (-1, row (12, .62, .5, 0, .8), 16 * bite * S, 22 * S, .70, 1.4); jaw (1, row (24, .8, 0, 20, .6), 2 * S, 13 * S, .45, 1.1); break;
        case 69: for (int k = 1; k >= 0; --k) for (int e = -1; e <= 1; e += 2) jaw (e, row (8 + 3 * k, 3.4, .5 * k, k * 13, .75), 6 * S + 10 * bite * S, (58 - 12 * k) * S * (.55 + .5 * mn (1, bite * 1.3)), k ? .36 : .9, k ? .9 : 1.6); break;
        case 70: jaw (-1, row (14, .62, 0, 0, .75), 24 * bite * S, 30 * S, .75, 1.4); jaw (1, row (14, .62, .5, 20, .75), 24 * bite * S, 30 * S, .75, 1.4); break;
        default: break;
    }
    // the wave itself, its older selves behind it
    const d spin = look == 70 ? cos (TAU * (1 - pow (1 - cl (t / .52), 2.4))) : 1, amp = 1 + .22 * w * S;
    for (int k = 5; k >= 0; --k)
    {
        const d A = (62 - 5 * k) * (look == 67 ? .72 : look == 70 ? .86 : 1), v = 1 - k / 5.0; auto sg0 = [=] (d u) { return Sm (u * 6.2 + T * .55 - k * .10 + 9, 0, 1) * 1.05; }; auto folded = [=] (d u) { const d q = sg0 (u); return flip (q) * (q < 0 ? 1 + .3 * sin (PI * sm (D)) : 1); };
        auto tooth = [=] (d u, d N_, d po) { const d g = u * N_ + .010 * k * N_ * .3, i = floor (g); return pow (mx (0, sin (PI * (g - i))), po) * (.7 + .5 * hs (i * 1.9 + seed)); };
        auto pointed = [=] (d u) { const d g = u * 17 + .010 * k * 5.1, i = floor (g), p0 = g - i, q = .5 + .34 * (hs (i * 2.3 + seed + 4) - .5); return pow (p0 < q ? p0 / q : (1 - p0) / (1 - q), 1.25) * (.72 + .5 * hs (i * 1.9 + seed)); };
        auto value = [=] (d u) -> d   // 1 = as high as a hill, below 0 = under the line
        {
            const d f0 = folded (u), q = sg0 (u), full_ = q * 1.12; switch (look)
            {
                case 61: return mix (f0, full_ * amp, w);
                case 62: return mix (f0, (.16 * tanh (q * 14) + .95 * q) * (.12 + 1.05 * tooth (u, 18, .75)), w);
                case 63: return mix (f0, full_ * 1.12 + .10 * sin (u * 60 - t * 40) * w, w);
                case 65: return mix (f0, .78 * tanh (2.4 * full_) + .06 * sin (u * 70) * w, w);
                case 66: return f0 * mix (1, -1.12 - .14 * bite, w) + (.16 * tooth (u, 15, .8) * -1) * w;
                case 67: if (also == 88) return mix (f0, (.12 + 1.02 * f0) * (.12 + 1.06 * pointed (u)), w); return mix (f0, (.14 + 1.0 * f0) * (.16 + 1.0 * tooth (u, 20, .72)), w);
                case 68: return mix (f0, (.24 + .9 * f0) * (.30 + .85 * tooth (u, 12, .42)), w);
                case 69: return mix (f0, full_ * 1.05 * (1 - .25 * bite * w), w);
                case 70: return f0 * spin * mix (1, 1.1, w) + .10 * spin * tooth (u, 14, .8) * w;
                default: return mix (f0, full_, w);
            }
        };
        auto f = [=] (d u) { d y = Y - A * value (u); if (look == 64) y = mix (y, midway (u) + seam (u) * (1 - .12 * k), closing (u)); return y; };
        full (f, Y, C (k ? .06 : .28 * (look == 64 ? 1 - .7 * w : 1), 0), 620); if (look == 67 || also == 84) { auto g = [=] (d u) { return also == 87 ? Y + A * (.14 + 1.05 * folded (u)) * (.10 + 1.10 * pointed (u)) * w : Y + (Y - f (u)) * w * (also == 84 ? .92 : 1); }; full (g, Y, C ((k ? .06 : .28) * w, 0), 620); plt (-124, 124, g, (k ? .5 * pow (.76, k) : .9) * w * (also == 84 ? .8 : 1), k ? 1.0 : 1.8, 0, 700, false); }
        if (k == 0 && look != 67) plt (-124, 124, [=] (d u) { return Y - A * mn (0, sg0 (u)) * (look == 70 ? spin : 1); }, .26 * (look == 70 ? 1 + 2.4 * w : 1 - w), .9 + (look == 70 ? .8 * w : 0), 0, 420, false);
        if (look == 68) { auto g = [=] (d u) { const d x = u * 12 + .010 * k * 3.6, i = floor (x), p0 = x - i, leg = pow (mx (0, abs (sin (TAU * p0))), 2.6) * (p0 < .5 ? .75 + .45 * hs (i * 4.1 + seed) : .6 + .5 * hs (i * 6.7 + seed)); return Y + (5 + (54 - 5 * k) * S * leg * (.85 + .15 * bite)) * w; }; full (g, Y, C ((k ? .04 : .22) * w, 0), 700); plt (-124, 124, g, (k ? .45 * pow (.72, k) : .85) * w, k ? .9 : 1.6, 0, 700, false); }
        plt (-124, 124, f, k ? .6 * pow (.76, k) : 1, k ? 1.0 : 2.0, k == 0, 760, k == 0);
    }
    if (look == 64) for (int e = -1; e <= 1; e += 2) { juce::Path q, o; q.startNewSubPath (pt (-126, e * 80)); bool on = false; for (int i = 0; i <= 700; ++i) { const d u = i / 700.0, c = closing (u); const P z = pt (-124 + 248 * u, mix (e * (86 - 14 * w), midway (u) + seam (u) + e * 5.5, c)); q.lineTo (z); on ? o.lineTo (z) : o.startNewSubPath (z); on = true; } q.lineTo (pt (126, e * 80)); q.closeSubPath(); G->setColour (C (.24, 0)); G->fillPath (q); G->setColour (C (.85, 0)); G->strokePath (o, juce::PathStrokeType (1.5f)); }
    ln (-124, Y, 124, Y, .35 * (look == 64 ? 1 - w : 1), .9); return true;
}
// Overdrive's other designs (his wish of 25 Dec, 23:07): 42 to 51. The same ranges, hardly drifting; when it gets loud the peaks go flat and square, like the wave itself
void squares (int look)
{
    d e0 = 0; for (d t : hit.age) e0 = mx (e0, 1.35 * rise (t, .012, .24)); const d Q = cl (hit.hard * (1.20 * e0 + .80 * mx (0, hit.level - .35)) + .08 * D), drift = T * .05, tm = T * .42, plate = mix (-66, -23, sm (Q));
    for (int k = 0; k < 5; ++k)
    {
        const d z = k / 4.0, y0 = 6 + 60 * z, A = 17 + 22 * z, s = drift * (.5 + z) + k * 7.3, wide = 6.2 - 2.6 * z;
        auto fire = [=] (d u) { return tongue (u * (15 - 6 * z) + s * 2, T * 1.5, k + 9); }; auto hills = [=] (d u) { return cl (1.05 * Sm (u * wide * 2.1 + s, tm, k) + .42 * Sm (u * wide * 4.6 + s * 2, tm * 1.3, k + 4), -1, 1); }; auto range = [=] (d u) { return .40 + .62 * hills (u) + .55 * fire (u); };   // hills -1..1, range about 0..1.4
        auto sq = [=] (d v, d g) { return tanh (g * v) / tanh (g); };
        auto high = [=] (d u) -> d
        {
            switch (look)
            {
                case 42: return .52 + .78 * sq (.8 * hills (u) + .42 * (fire (u) - .42) * (1 - .9 * Q), .9 + 17 * Q * Q);                             // the peaks go square
                case 43: return mn (.50 + (range (u) - .50) * (1 + 3.2 * Q), mix (1.75, 1.02, Q));                                                                    // cut flat under a ceiling
                case 44: { const d N_ = 11 - 4 * z, g = u * N_ + s * .6, i = floor (g), p = g - i, box = sig ((p - .20) / .012) * sig ((.80 - p) / .012); return mix (range (u), .12 + box * (.85 + .55 * hs (i * 2.3 + k * 11)), sm (Q * 1.25)); }   // square teeth
                case 45: return .52 + .74 * sq (hills (u) + .24 * (fire (u) - .42) * (1 - cl (1.4 * Q)), .9 + 4.6 * Q);                                 // square with round corners
                case 46: { const d st = mix (.07, .44, Q), g = (.46 + .72 * hills (u) + .30 * fire (u) * (1 - .8 * Q)) * (1 + .35 * Q) / st + .25, i = floor (g), p = g - i; return st * (i + sm ((p - .5) / .10 + .5)); }   // steps, coarser and coarser
                case 47: { const d a = TAU * (u * (3.4 - 1.2 * z) + k * .23) + s * .8; d v = 0; for (int j = 0; j < 9; ++j) v += sin ((2 * j + 1) * a) / (2 * j + 1) * (j ? cl (Q * 10 - j + 1) : 1); return .52 + .82 * v; }   // a clean wave gets its overtones and turns square
                case 48: { const d N_ = 19 - 8 * z, g = u * N_ + s * .5, i = floor (g), p = g - i, h = .30 + .95 * (.5 + .5 * node (i, tm * 1.6, k + 3)); return p < .10 ? .04 : mn (h * (1 + 1.6 * Q), 1.28 - .10 * hs (i + k * 5) * (1 - Q)); }   // blocks, all pushed up to one height
                case 49: { const d N_ = 14 - 6 * z, g = u * N_ + s * .5, i = floor (g), p = g - i; return .06 + mn ((1 - abs (2 * p - 1)) * (.75 + .60 * hs (i * 3.1 + k * 7)) * (1 + 3.4 * Q), mix (1.5, 1.02, Q)); }   // sharp teeth, cut flat
                case 50: return .40 + (range (u) - .40) * (1 + 1.5 * Q);                                                                                             // pressed down by a plate (below)
                case 51: { const d v = sq (.85 * hills (u), 1.0 + 17 * Q * Q), top = cl (.5 + .5 * v); return .46 + .72 * v + fire (u) * mix (.40, .62 * top, Q); }   // square, with fire on top
                default: return range (u);
            }
        };
        auto f = [=] (d u) { d y = y0 - A * (.55 + .45 * up (u, z, 1.3)) * (1 + .25 * Q) * high (u); if (look == 50) { const d lid = plate + 15.5 * k; y = y < lid ? lid + .02 * (y - lid) : y; } return y; }; auto r = [=] (d u) { return y0 - .52 * (y0 - f (u)) + 3; };
        full (f, 72, juce::Colours::black, 700); full (f, 72, C (.12 + .20 * z, 0), 700); plt (-124, 124, f, .35 + .65 * z, .9 + 1.0 * z, k == 3, 1000, false); plt (-124, 124, r, .16 + .20 * z, .8, 0, 500, false);
    }
    if (look == 50) ln (-124, plate - 3, 124, plate - 3, .25 + .75 * Q, 1.8, 1);
}
struct ModeLook { const char* n; void (*f)(); }; const ModeLook modeLooks[] {   // in the order of the effect's modes
{ "Tube: Heated from below", [] { lavaLamp(); } },
{ "Soft Clip: Flames", [] { for (int k = 0; k < 4; ++k) { const d H = 104 - 22 * k; auto f = [=] (d u) { const d x = u * (7 + k), e = pow (sin (PI * u), .6), b = mix (.5 + .5 * Sm (x + sin (T + k), 0, k + 2), pow (abs (J (x * 1.9 + k * 3, T * 1.9 + k * .3, 0)), .8), D * .85) * .7 + .3 * (.5 + .5 * sin (T * 2 + x)); return 72 - H * e * (.25 + .85 * b) * up (u, k / 3.0); }; full (f, 72, C (.13 + .13 * k, k == 3), 300); plt (-124, 124, f, .5 + .16 * k, 1.1 + .3 * k, k == 3, 340, false); } } },
{ "Hard Clip: Paper flames", [] { for (int k = 0; k < 6; ++k) { const d H = 128 - 19 * k; auto f = [=] (d u) { return 74 - H * up (u, k / 5.0) * hump (u * .9 + .05) * (.28 + .78 * tongue (u * (5 + .7 * k), T * 1.2 + k * .35, k + 2)); }; full (f, 74, shade (.16 + .27 * k + (k == 5 ? .5 : 0)), 300); } } },
{ "Diode 1: Spikes on a sheet", [] { const int nr = 13; for (int j = 0; j < nr; ++j) { const d v = j / (nr - 1.0), y0 = -30 + 86 * pow (v, 1.2), w = 84 + 38 * v; auto f = [=] (d u) { const d X = u * 9, Z = v * 6 + T * .55; const d s = mix (.5 + .5 * Sm (X * .5 + Z * .4, 0, 0) * sin (Z + X), pow (.5 + .5 * J (X * 1.4, Z * 1.6, 0), 5) * 2.3, D); return y0 - s * (9 + 13 * v) * (.6 + .9 * D) * up (u, v, 1.9); }; juce::Path q; q.startNewSubPath (pt (-w, y0 + 12)); for (int i = 0; i <= 220; ++i) q.lineTo (pt (-w + 2 * w * i / 220, f (i / 220.0))); q.lineTo (pt (w, y0 + 12)); q.closeSubPath(); G->setColour (C (1, 2)); G->fillPath (q); plt (-w, w, f, .25 + .7 * v, .8 + .8 * v, j == nr - 3, 220, false); } } },
// (Diode 2 and Linear Fold changed places on 25 Dec, 19:43: the sharp, skinny peaks fit the fold better)
{ "Diode 2: Fire falling", [] { for (int k = 0; k < 4; ++k) { const d H = 74 - 13 * k; auto f = [=] (d u) { const d x = u * (6.5 + k), v = .35 + .65 * (.5 + .5 * Sm (x, T * 1.3 + k * .4, k + 2)) + .25 * (.5 + .5 * sin (T * 1.6 + x)); return -72 + H * up (u, k / 3.0, 1.35) * (.16 + 1.25 * folded (v * (.62 + 3.1 * D))) * (.6 + .4 * hump (u)); }; full (f, -72, C (.13 + .15 * k, 0), 420); plt (-124, 124, f, .5 + .16 * k, 1.1 + .3 * k, k == 3, 520, false); } } },
{ "Linear Fold: Breaking the surface", [] { const d th = mix (.86, .52, D); roll ([=] (d x, d id, d, d) { return pow (thorn (x * 1.05, T * .35, id, th, mix (3.2, 2.0, D)), .8) * (.9 + .75 * D); }); } },
{ "Sin Fold: Every row a little more folded", [] { const int nr = 14; const d q0 = T * .5; for (int j = 0; j <= nr; ++j) { const d v = (j + fr (q0)) / nr, id = j - floor (q0), y0 = -36 + 112 * pow (v, 1.55), on = cl (v * 7), H = 5 + 27 * v, g = 1 + 6.5 * D * pow (v, 1.2); auto f = [=] (d u) { return y0 - H * up (u, v) * (1 + sin (PI / 2 * g * sin ((u - .5) * mix (13, 8.5, v) + T * .25))); }; full (f, y0 + 24 * v + 8, juce::Colours::black, 620); plt (-124, 124, f, on * (.25 + .75 * v), .8 + 1.3 * v, (int) abs (id) % 5 == 2, 720, false); } } },
{ "Zero-Square: Blocks of fire", [] { fire ([] (d u, int k) { return .10 + (.80 + .10 * sin (T * .9 + k)) * mx (0, zq (Sm (u * (7 + 1.5 * k) + 5 * k, T * .8 + k * .4, k + 2) + .16)) * (.70 + .30 * hump (u)); }, 4, 118, 25, false, 620); } },
{ "Downsample: City", [] { const int nr = 9; const d q0 = T * .38, cw = mix (.24, 1.15, pow (D, .8)); for (int j = 0; j <= nr; ++j) { const d v = (j + fr (q0)) / nr, id = j - floor (q0), y0 = -30 + 112 * pow (v, 1.5), on = cl (v * 6), w = mix (12, 27, v) * cw, dep = 3 + 9 * v; const int n = (int) (130 / w) + 1; for (int i = -n; i <= n; ++i) { const d s = .5 + .5 * Sm (i * cw * .62 + 50, T * .12, id), H = (9 + 46 * v) * (.12 + 1.05 * s) * up (i * w / 248 + .5, v), x0 = i * w - w * .47, x1 = i * w + w * .47, in_ = 1 - .06; juce::ColourGradient g (shade (on * (.18 + .55 * v * (.4 + s))), pt (0, y0 - H), shade (on * .04), pt (0, y0 + 4), false); G->setGradientFill (g); G->fillRect (R ((float) x0, (float) (y0 - H), (float) (x1 - x0), (float) (H + 14 * v))); quad (pt (x0, y0 - H), pt (x1, y0 - H), pt (x1 * in_, y0 - H - dep * .55), pt (x0 * in_, y0 - H - dep * .55), shade (on * (.30 + .85 * v * (.35 + s)))); } } } },
{ "Asym: A cloth you can see through", [] { const auto p = pair(); Eye c; c.yaw = .30 * sin (T * .22); c.pitch = .30; c.cy = -2; const d R0 = .46 + .12 * D; auto h = [&] (d x, d z) { return up (x * .5 + .5, z) * (peak (hypot ((x - p.px) * 1.4, (z - p.pz) * 1.4)) * 21 - (.75 + .85 * D) * 34 * belly (hypot ((x - p.bx) * 1.35, (z - p.bz) * 1.1), R0)); }; const int nz_ = 20, nx = 34; auto at = [&] (d x, d z) { return c.at ({ x * 104, -h (x, z), (z - .5) * 120 }); }; for (int j = 0; j <= nz_; ++j) { const d z = j / (d) nz_; std::vector<P> l; for (int i = 0; i <= 320; ++i) l.push_back (at (-1 + i / 160.0, z)); solidPath (poly (l), C (.03, 0)); stk (poly (l, false), .22 + .70 * z, .8 + .8 * z, j == nz_ - 5, false); } for (int i = 0; i <= nx; ++i) { std::vector<P> l; for (int j = 0; j <= 60; ++j) l.push_back (at (-1 + 2.0 * i / nx, j / 60.0)); stk (poly (l, false), .24, .75, false, false); } } },
{ "Rectify: The lower half swings up", [] { if (bites (hit.way)) return; const d y0 = 22; const bool z = wild(); for (int k = 5; k >= 0; --k) { const d A = 62 - 5 * k; auto sg0 = [=] (d u) { return Sm (u * 6.2 + T * .55 - k * .10 + 9, 0, 1) * 1.05; }; auto f = [=] (d u) { return y0 - A * up (u, 1 - k / 5.0) * flip (sg0 (u)) * (sg0 (u) < 0 ? 1 + .3 * sin (PI * sm (D)) : 1); }; auto at = [=] (d u) { return pt (-124 + 248 * u, f (u)); }; if (z) { if (k == 0) strand ([=] (d u) { return pt (-124 + 248 * u, y0 - A * mn (0, sg0 (u))); }, 1.2, .26, .9, false, 420); under (at, y0, C (k ? .06 : .28, 0), 1 - k / 5.0); strand (at, 1 - k / 5.0, k ? .6 * pow (.76, k) : 1, k ? 1.0 : 2.0, k == 0, 620, k == 0); continue; } if (k == 0) plt (-124, 124, [=] (d u) { return y0 - A * up (u, 1) * mn (0, sg0 (u)); }, .26, .9, 0, 420, false); full (f, y0, C (k ? .06 : .28, 0), 520); plt (-124, 124, f, k ? .6 * pow (.76, k) : 1, k ? 1.0 : 2.0, k == 0, 620, k == 0); } if (z && hit.way == 34) strand ([=] (d u) { return pt (-124 + 248 * u, -80); }, 2, .85, 1.6, false, 620); if (z && hit.way < 30) { strand ([=] (d u) { return pt (-124 + 248 * u, y0); }, .5, .35, .9, false, 420); splinters(); } else ln (-124, y0, 124, y0, .35, .9); } },
{ "Sine Shaper: Twisted ribbon", [] { const int n = 150; auto e = [] (d u, int s) { const d ph = TAU * (.8 + 1.5 * D) * u + T * .5 + (.4 + 1.8 * D) * sin (TAU * u * .9 - T * .35), sway = 13 * sin (u * 4 + T * .4); return pt (-126 + 252 * u, sway + s * 46 * up (u, .5) * sin (ph)); }; if (wild()) { Blow bl[4]; const int m = blows (bl); for (int i = 0; i <= n; ++i) { const d u = (d) i / n; P a1 = e (u, 1), b1 = e (u, -1); const d ph = abs (a1.y - b1.y) / 92, r1 = hs (i * 3.7 + (m ? bl[0].seed : 0)), r2 = hs (i * 8.9 + (m ? bl[0].seed : 0)); d al = .10 + .50 * ph; if (m && hit.way == 11) { const auto& b = bl[0]; const P c = pt ((a1.x + b1.x) / 2, (a1.y + b1.y) / 2), g = pt ((c.x * .5 + 80 * (r1 - .5)) * b.w, (-64 * r2 + 22) * b.w * 1.3 + 46 * b.w * b.t * b.t * 9); a1 = turned (a1, c, (r1 - .5) * 11 * b.w) + g; b1 = turned (b1, c, (r1 - .5) * 11 * b.w) + g; } else if (m && hit.way == 13) { const auto& b = bl[0]; const d gone = cl (b.w * 3.2); for (int k = 0; k < 5; ++k) { const d q1 = hs (i * 2.3 + k * 7.7 + b.seed), q2 = hs (i * 4.9 + k * 3.1 + b.seed), far = b.w * (12 + 96 * q1 * q1), a = TAU * q2 + 2.2 * b.t, x = mix (a1.x, b1.x, k / 4.0), y = mix (a1.y, b1.y, k / 4.0); dt (x * (1 + .22 * b.w) + far * cos (a), y + far * .72 * sin (a) - 12 * b.w, .5 + .7 * q1, (al + .15) * gone); } al *= 1 - gone; } else if (m && hit.way == 20) { const auto& b = bl[0]; const d late = .10 * r1, q = b.t - late, down = q <= 0 ? 0 : q < .26 ? pow (q / .26, 2) : exp (-(q - .26) / .09) * cos ((q - .26) * 24), h = cl (hit.hard, 0, 1.15); a1 = turned (a1, b1, (r2 - .5) * 3.4 * down * h); a1.y += (float) (100 * down * h); b1.y += (float) (100 * down * h); } else { const auto s0 = wreck (a1, u, .3), s1 = wreck (b1, u, .7); if (s0.al <= 0 || s1.al <= 0) continue; if (s0.part != s1.part) { const auto sm_ = wreck (pt ((a1.x + b1.x) / 2, (a1.y + b1.y) / 2), u, .5); if (hit.way == 18) { for (int k = 0; k < 24; ++k) { const auto z0 = wreck (pt (mix (a1.x, b1.x, k / 24.0), mix (a1.y, b1.y, k / 24.0)), u, .5), z1 = wreck (pt (mix (a1.x, b1.x, (k + 1) / 24.0), mix (a1.y, b1.y, (k + 1) / 24.0)), u, .5); if (z0.part == z1.part) ln (z0.p.x, z0.p.y, z1.p.x, z1.p.y, al, 1.0); } continue; } if (hit.way == 19) { for (int k = 0; k < 9; ++k) { const auto z0 = wreck (pt (a1.x, mix (a1.y, b1.y, (k + .5) / 9.0)), u, .5); if (z0.al > 0) { const d hh = (b1.y - a1.y) / 18; ln (z0.p.x, z0.p.y - hh, z0.p.x, z0.p.y + hh, al, 1.0); } } continue; } (void) sm_; } a1 = s0.p; b1 = s1.p; } ln (a1.x, a1.y, b1.x, b1.y, al, 1.0); } strand ([=] (d u) { return e (u, 1); }, .3, 1, 2.0, false, 420); strand ([=] (d u) { return e (u, -1); }, .7, 1, 2.0, true, 420); splinters(); return; } for (int i = 0; i <= n; ++i) { const d u = (d) i / n; const P a1 = e (u, 1), b1 = e (u, -1); const d ph = abs (a1.y - b1.y) / 92; ln (a1.x, a1.y, b1.x, b1.y, .10 + .50 * ph, 1.0); } crv ([=] (d u) { return e (u, 1); }, 1, 2.0, 0, false, 0, 320, false); crv ([=] (d u) { return e (u, -1); }, 1, 2.0, 1, false, 0, 320, false); } },
{ "Stomp Box: The ground breaks into plates", [] { const d b = T * .62; const int nr = 9; for (int j = 0; j <= nr; ++j) { const d v = j / (d) nr, v2 = v - .86 / nr, y0 = -30 + 96 * pow (v, 1.3), y1 = -30 + 96 * pow (mx (0, v2), 1.3), Z = (v - .5) * 2.0, w0 = mix (12.5, 21, v), w1 = mix (12.5, 21, mx (0, v2)); for (int i = -7; i <= 7; ++i) { const d X = i / 5.6, r = hypot (X, Z); d s = 0; for (int e = 0; e < 2; ++e) { const d ph = fr (b) + e; s += exp (-pow ((r - ph * 1.25) / (.17 + .06 * ph), 2)) * exp (-ph * .75); } if (hit.way) s = mx (0, s * (1 - (hit.way > 51 ? .9 : .75) * mn (1, hit.much)) + .95 * push (i / 14.0 + .5, v)); const d H = mn (mix (2, .75, D) * (hit.way ? 1.5 : 1), s * (1.1 + 1.0 * D * hs (i * 3 + j * 17))) * (13 + 24 * v), tl = D * 6 * s * (hs (i * 7 + j * 5) - .5), jx = D * 2.2 * s * (hs (i + j * 9) - .5); const P a1 = pt ((i - .46) * w0 + jx, y0 - H + tl), b1 = pt ((i + .46) * w0 + jx, y0 - H - tl), c1 = pt ((i + .46) * w1 + jx, y1 - H - tl), e1 = pt ((i - .46) * w1 + jx, y1 - H + tl); quad (a1, b1, pt (b1.x, y0 + 4), pt (a1.x, y0 + 4), shade (.05 + .22 * s)); quad (a1, b1, c1, e1, shade (.10 + .10 * v + .85 * cl (s))); auto g = poly ({ a1, b1, c1, e1 }); stk (g, .25 + .35 * v + .4 * cl (s), .7 + .5 * v, s > .85, false); } } } },
{ "Tape Sat.: Warm layers", [] { const int n = 9; for (int k = 0; k < n; ++k) { const d q = k / (n - 1.0), y0 = mix (-52, 64, q), g = 1 - abs (2 * q - 1); auto f = [=] (d u) { const d h = Sm (u * 3.0 + T * (.25 + .20 * q) + k * .55, 0, 0) + .25 * sin (u * 8 + T * .7 + k); const d w = up (u, q); return y0 - (7 + 13 * D) * w * tanh (h * (1 + 2.2 * D)) * (.6 + .6 * g) - 6 * D * g - 12 * (w - 1) * g; }; full (f, 74, shade (.12 + (.55 + .75 * D) * pow (g, 1.2) + .10 * q), 260); plt (-124, 124, f, .18 + .3 * g, .8, 0, 260, false); } } },
{ "Overdrive: Burning ranges", [] { if (hit.way > 41) { squares (hit.way); return; } for (int k = 0; k < 5; ++k) { const d z = k / 4.0, y0 = 4 + 60 * z, sp = (.30 + 1.0 * z) * (hit.way == 41 ? .08 : 1); auto r = [=] (d u) { return y0 - (12 + 20 * z) * (.45 + .55 * up (u, z, 1.3)) * (.35 + rough (u * (5 - 2.2 * z) + T * sp, 0, k)); }; auto f = [=] (d u) { return r (u) - (12 + 30 * z) * up (u, z, 1.7) * tongue (u * (15 - 6 * z) + T * sp * 3, T * 1.6, k + 9); }; full (f, 72, juce::Colours::black, 320); full (f, 72, C (.12 + .20 * z, 0), 320); plt (-124, 124, f, .35 + .65 * z, .9 + 1.0 * z, k == 3, 420, false); plt (-124, 124, r, .20 + .25 * z, .8, 0, 260, false); } } },
{ "Soft Sat.: Soft light in bands", softBands },
};
void distortion (const std::vector<d>& v, d t, int mode, const fxart::Live& l)
{
    const auto keep = col; col = keep.withMultipliedSaturation ((float) mix (.08, 1, pow (v[1], .8))).withMultipliedBrightness ((float) mix (.55, 1, v[1])); D = v[0]; T = t;
    hit = {}; if (l.way > 0)
    {
        hit.way = l.way; hit.much = fxart::hitForce (v); hit.level = l.level; hit.count = l.hits; hit.hard = pow (v[2], .5) * (.80 + .35 * v[0]); for (int i = 0; i < 4; ++i) hit.age[i] = l.age[i]; d e = 0; for (d a0 : l.age) e += rise (a0, .012, l.way == 8 ? .26 : .17);
        if (l.way == 6 || (l.way > 23 && l.way < 27)) T += l.rush * (l.way == 24 ? .75 : l.way == 26 ? .40 : 1); if (l.way == 7) D = cl (D + .62 * hit.much * mn (1, 1.25 * e)); const d on = hit.much * mn (1, 1.2 * e);
        if (l.way == 8) col = col.withMultipliedBrightness ((float) (1 - .42 * hit.much)).interpolatedWith (juce::Colours::white, (float) (.72 * on)).withMultipliedBrightness ((float) (1 + .7 * on)); else if (l.way == 10 || (l.way > 20 && l.way < 24) || (l.way > 40 && l.way < 52)) col = col.withMultipliedBrightness ((float) (1 - hit.much * .5 * (1 - l.level))).interpolatedWith (juce::Colours::white, (float) (.22 * hit.much * l.level)); else col = col.interpolatedWith (juce::Colours::white, (float) (.20 * on));
    }
    modeLooks[juce::jlimit (0, (int) std::size (modeLooks) - 1, mode)].f(); col = keep; hit = {};
}
}
}
// ---- the Reverb's four spaces, worked out for every point: in single precision and with quick sines, so they run while you play ----
namespace ss::ui::live::soft
{
namespace
{
using d = float; constexpr float PI = 3.14159265f, TAU = 6.28318531f; using std::floor; using std::abs; using std::hypot;
inline float sin (float x) { x = x * .159154943f; x -= floor (x + .5f); const float y = 8.0f * x - 16.0f * x * abs (x); return .225f * (y * abs (y) - y) + y; }
inline float cos (float x) { return sin (x + 1.57079633f); }
inline float exp (float x) { return std::exp (x); }  inline float pow (float x, float y) { return std::pow (x, y); }  inline float atan2 (float y, float x) { return std::atan2 (y, x); }
inline float mix (float x, float y, float t) { return x + (y - x) * t; }  inline float mx (float x, float y) { return x > y ? x : y; }  inline float mn (float x, float y) { return x < y ? x : y; }
inline float cl (float x, float lo = 0, float hi = 1) { return x < lo ? lo : x > hi ? hi : x; }  inline float fr (float x) { return x - floor (x); }  inline float sm (float x) { x = cl (x); return x * x * (3 - 2 * x); }
struct RV { d mix = .7, decay = .45, size = .45, pre = 0, diff = .4, move = .35, lo = 0, hi = 1, fb = .45, rate = .35, wide = 1; bool freeze = false; d T = 0; d age[4] { 9, 9, 9, 9 };
    // what stays the same for a whole picture, worked out once (ready())
    static constexpr int steps = 1024; static constexpr float latest = 1.6f; float light[steps + 2] {}; d hit = 0, amount = 0; struct Column { d px, on, w, e, lit, to; }; Column columns[24]; int numColumns = 0; };
// row (y, x, v): a whole line of points at once
template <class Fn> void fieldRows (Fn row, int nx, float wide)
{
    // (on the screen's own points, or worked out between fewer of them: fine, FxKit.h)
    fine (nx, juce::roundToInt ((float) nx * 138.0f / (246.0f * wide)), R (-123 * wide, -69, 246 * wide, 138), [&] (float y, int n, float* v) { static thread_local std::vector<float> xs; static thread_local float xsWide = 0; if ((int) xs.size() != n || xsWide != wide) { xs.resize ((size_t) n); xsWide = wide; for (int i = 0; i < n; ++i) xs[(size_t) i] = (-123 + 246 * ((float) i + .5f) / (float) n) * wide; } row (-69 + 138 * y, xs.data(), v, n); }, Tinted ((float) shine));
}
template <class Fn> void field (Fn f, int nx, float wide) { fieldRows ([&] (d y, const float* xs, float* v, int n) { for (int i = 0; i < n; ++i) v[i] = f (xs[i], y); }, nx, wide); }
d netc (d x, d y, d t, int n = 5) { const d px = fr (x) * TAU - 250, py = fr (y) * TAU - 250; d i = px, j = py, c = 1; static const d ph[] { 0, 1.9, 4.1, 2.6, 5.3 }; for (int k = 0; k < n; ++k) { const d q = t * (k % 2 ? 1 : -1) + ph[k]; const d ni = px + cos (q - i) + sin (q + j), nj = py + sin (q - j) + cos (q + i); i = ni; j = nj; const d s = sin (i + q), o = cos (j + q); c += 200 * abs (s * o) / std::sqrt (px * px * o * o + py * py * s * s + 1e-9f); } return cl (abs (1.17 - pow (c / n, 1.4)), 0, 1.2); }
// ---- Convolve (his pick, 54): a pool on the floor of a dark room. Light falls on it through a hole in the ceiling and dances on the back wall. SIZE opens the hole and shows more of the
// water, TONE dulls the colour, MIX makes it brighter until it sparkles. The water always moves a little; now and then a ring bubbles up somewhere. V13: DECAY how far light and waves get, DAMP sharp to matt, GAIN how much the water moves; ATTACK and PRE-DELAY how the light comes up after a note ----
void pool (const std::vector<double>& v, double time, int nx, float wide, const double* ages)
{
    const d T = (d) std::fmod (time, 900.0), sz = (d) v[0], tone = (d) v[1], m = (d) v[2], HY = -42, K = 111, Z0 = 1.72, WALL = 3.3, yb = HY + K / WALL, y0 = HY + K / Z0, R = mix (.13, 1.12, pow (sz, .85)), dec = (d) v[4], damp = (d) v[6], mv = mix (.30, 1.70, (d) v[7]); d come = 0; for (int i = 0; i < 4; ++i) { const d q = (d) ages[i] - .55f * (d) v[5]; if (q > 0 && q < 8) come += (1 - exp (-q / (.03f + 1.1f * (d) v[3]))) * exp (-q / (.35f + 1.5f * dec)); } const d br = mix (.16, 1.25, pow (m, .75)) * (.86f + .36f * mn (come, 1.3f)), keeps = mix (1.10f, .14f, dec), spill = mix (4.4f, .8f, dec), sharp = mix (7.0f, 2.6f, damp), matt = mix (1, .62f, damp); const auto keep = col; col = keep.withMultipliedSaturation ((float) mix (.15, 1.05, pow (tone, .8))).withMultipliedBrightness ((float) mix (.55, 1, tone));
    struct Bub { d x, z, age, a; } bs[6]; int nb = 0; { const d every = .85; const int now = (int) floor (T / every); for (int q = 0; q < 6; ++q) { const int k = now - q; const d age = T - k * every - .4 * hs (k + 9); if (age < 0) continue; const d th = TAU * hs (k * 3 + 1), r = sqrt (hs (k * 5 + 2)) * R * .8; auto& nw = bs[nb++]; nw.x = r * cos (th); nw.z = Z0 + r * sin (th); nw.age = age; nw.a = (d) (exp (-age * keeps) * (.6 + .4 * hs (k))) * mv; } }
    auto rings = [&] (d X, d Z) { d w = 0; for (int i = 0; i < nb; ++i) { const auto& b = bs[i]; const d f = hypot (X - b.x, Z - b.z) - .34 * b.age, s = .012 + .010 * b.age; if (f > .2 || f * f > 5 * s) continue; w += b.a * sin (f * 34) * exp (-f * f / s); } return w; };
    auto swell = [&] (d X, d Z) { return mv * .5 * sin (X * 2.1 + T * .7) * cos (Z * 1.7 - T * .5) + mv * .32 * sin (X * 4.3 - T * .9 + 1.7 * sin (Z * 1.9 + T * .3)) + mv * .24 * sin (Z * 5.2 + T * 1.1 + X * 1.3); };
    auto beam = [&] (d x, d y) { const d h = 1 - (y - HY) * Z0 / K; if (h < 0) return 0.0; const d w = R * (1 - .16 * h) + .02, q = (x * Z0 / 124) / w; if (abs (q) > 3.2) return 0.0; const d edge = sqrt (mx (0, 1 - q * q)); return ((edge > 0 ? edge * (.62 + .38 * sin (q * 9 + 1.6 * sin (T * .35) + 2 * nz (q * 5 + T * .1, 3))) * (.30 + .24 * cl (h)) : 0) + .16 * exp (-q * q * .711)) * sm (h / .22); };
    auto net = [=] (d x, d y, d t, int n) { const d c = netc (x, y, t, n); if (damp > .004f) return pow (c, sharp) * matt; const d c2 = c * c, c4 = c2 * c2; return c4 * c2 * c; };
    field ([&] (d x, d y)
    {
        d l = .018 + br * beam (x, y); if (y > yb)
        {
            const d z = K / (y - HY), X = x * z / 124, r = hypot (X, z - Z0), L = sig ((R - r) / (.03 + .05 * R)); const bool wet = L > .006; const d g = wet ? rings (X, z) : 0, w = swell (X * 1.7, z * 1.7) + 1.4 * g; if (wet) { const d c = net (X * .62 + .5 + .05 * g, z * .651 + .05 * g, T * .62, 5) + .55 * mx (0, g); l += L * br * (.16 + 1.05 * c + .10 * w); }
            l += .10 * br * exp (-mx (0, r - R) * spill) * (.6 + .5 * w); if (z < Z0) l += .62 * sm ((Z0 - z) / .30) * br * beam (x + 7 * w, 2 * y0 - y - 3 * w) * exp (-(Z0 - z) * 1.3) * (1 - .7 * L);
        }
        else { const d g = exp (-abs (x) / (mix (30, 95, sz) * mix (.5f, 1.5f, dec))); l += .05 * br * g; if (g > .02) l += br * .55 * (.25 + .75 * sz) * net (x / 90 + .5 + .05 * sin (T), y / 60 + .3, -T * .5, 4) * g * cl ((y + 69) / 60); }
        return l;
    }, nx, wide);
    if (m > .15) for (int i = 0; i < (int) (200 * (1 - .85f * damp)); ++i)   // MIX up: glints on the water, where the light is
    {
        const d per = (d) (.7 + 1.1 * hs (i + 5)), q = (d) (T / per + hs (i * 3)); const int n = (int) floor (q); const d on = pow (sin (PI * (q - n)), 3), th = (d) (TAU * hs (n * 7 + i * 13)), r = (d) sqrt (hs (n * 11 + i * 5)) * R * .96f, X = r * cos (th), z = Z0 + r * sin (th); if (z < .97f || on < .05f) continue;
        const d c = net (X * .62f + .5f, z * .651f, T * .62f, 5), v = 1.5f * m * m * on * cl (.22f + 1.6f * c), x = X * 124 / z, y = HY + K / z, sz2 = (d) (.55 + .75 * hs (i + 40)) / z; if (v < .04f || y > 70) continue; live::dt (x, y, sz2 * 2.6f, .16f * v); live::dt (x, y, sz2, cl (v * 1.5f), 1);
    }
    col = keep;
}
d sig (d v) { return 1 / (1 + exp (-cl (v, -40, 40))); } d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
// the light in the room after every hit; late: how much later it gets here
d after (const RV& v, d late = 0) { const d q = mn (late * (RV::steps / RV::latest), (d) RV::steps); const int i = (int) q; return v.light[i] + (v.light[i + 1] - v.light[i]) * (q - (d) i); }
d flash (const RV& v) { return v.hit; }
d cutOf (const RV& v, d y) { d q = 1; if (v.lo > .005f) q *= sig (-(y - (92 - 98 * v.lo)) / 11); if (v.hi < .995f) q *= sig ((y + (92 - 98 * (1 - v.hi))) / 11); return q; }
d cuts (const RV& v, d x, d y, d q) { juce::ignoreUnused (x); if (v.lo > .005) q *= sig (-(y - (92 - 98 * v.lo)) / 11); if (v.hi < .995) { q *= sig ((y + (92 - 98 * (1 - v.hi))) / 11); q = mn (q, mix (.62, 2, v.hi * v.hi)); } return q; }
d much (const RV& v) { return v.amount; }
void ready (RV& v)
{
    for (int i = 0; i < RV::steps + 2; ++i) { if (v.freeze) { v.light[i] = 1.25f; continue; } const d late = (d) i * (RV::latest / RV::steps); d s = 0; for (d a0 : v.age) { const d t = a0 - v.pre * .42f - late; if (t > 0) s += (1 - exp (-t / (.012f + .16f * v.diff * v.diff))) * exp (-t / (.10f + 1.9f * v.decay * v.decay)); } v.light[i] = .54f + mn (s, 1.3f) * .78f; }
    v.hit = v.freeze ? .4f : exp (-v.age[0] / .11f); v.amount = mix (.0f, 1.18f, pow (v.mix, .8f));
    // the Hall's columns, from the far ones to the near ones
    v.numColumns = 0; const d rr = mix (.50f, .855f, v.size), e = mix (.5f, 5.5f, v.diff * v.diff); for (int k = 13; k >= -9; --k) { const d px0 = 112 * pow (rr, (d) k); if (px0 < 13) continue; if (px0 > 123 * v.wide + 26) break; const d w = 1.0f + .088f * px0; v.columns[v.numColumns++] = { px0, cl ((px0 - 13) / 9), w, mn (e, w * .42f), v.amount * after (v, px0 / 123 * .42f * (.3f + v.size)) * exp (-px0 / (mix (34, 190, v.decay) * v.wide)) * 1.25f, w + 6 * e }; }
}
// ---- Room: SIZE pushes the far wall away, DECAY lets the light run further along the walls, DIFFUSION turns the rays into one soft light, MOVEMENT the ripples on the floor ----
d room (const RV& v, d x, d y)
{
    const d Bw = mix (82, 22, pow (v.size, .85)), Bh = .56 * Bw, sc = Bw / 50, side = pow (v.wide, .85), ax = abs (x) / (Bw * side), ay = abs (y) / Bh, z = mx (ax, ay), m = much (v), T = v.T;
    const d r = hypot (x, (y - .71 * Bh) * 1.3); const d sun = (1.75 * exp (-r / (13 * sc)) + .55 * exp (-r / (40 * sc)) * mix (.25, 1, m)) * (.72 + .5 * flash (v) + .25 * after (v) * m);
    const d far = 1 / mx (z, 1), ang = atan2 (y, x / side), reach = pow (far, mix (3.2, .55, v.decay) * mix (1.1, .72, v.size)); d w = m * after (v, (1 - far) * .30 * v.size) * reach * .82;
    const d floorish = sig ((ay - ax) * Bw / z / .8), rays = pow (.5 + .5 * sin (ang * 23 + 2.4 * v.move * sin (T)), 2); d fl = mix (.62 + .85 * rays, .95, sm (v.diff)); if (y > 0 && floorish > .01) fl += mix (.15, 1.1, v.move) * pow (netc (x / z / 60 + .5, 1.6 / z + .01, T, 4), mix (7, 3, v.diff));
    w *= mix (.70, fl, floorish); const d zf = 123 / Bw, rib = fr (zf / z / .8); w *= 1 - .20 * v.size * exp (-pow ((rib - .5) / .07, 2)) * (z > 1.02 ? 1 : 0);
    return mix (cuts (v, x, y, w), sun, sig ((1 - z) * Bw / .55));
}
// ---- Hall: SIZE brings in more columns and takes the candle further away, the light travels out from column to column, DIFFUSION softens their edges, MOVEMENT makes the flame flicker ----
d hall (const RV& v, d x, d y)
{
    const d T = v.T, m = much (v), sway = v.move * (7 * sin (T * 1.3) + 3 * sin (T * 3.1)), fk = 1 + v.move * (.16 * sin (T * 5.3) + .10 * sin (T * 9.1 + 1)), fs = mix (9.5, 4.2, v.size), r = hypot (x - sway * .3, (y - 8) * 1.1), core = 1.95 * exp (-pow (r / fs, 2)) * (.75 + .55 * flash (v));
    d q = fk * m * after (v) * exp (-r / mix (17, 82, v.decay)) * .95;
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < v.numColumns; ++k)
    {
        const auto& c = v.columns[k]; const d dx = x - s * c.px; if (abs (dx) > c.to) continue; const d cover = sig ((c.w - abs (dx)) / c.e) * c.on, face = .16 + .84 * pow (cl (.5 - s * (dx - sway * .05) / c.w * .5), 1.4);
        q = mix (q, q * .10 + fk * c.lit * face, cover);
    }
    if (y > 30) { const d fy = y - 36; q += fk * m * after (v) * .60 * sig (fy / 2.5) * gau (x - sway * .3, (fs * .75 + mx (0, fy) * .24) * (1 + .35 * sin (y * 1.55 - T * 1.7) * (.3 + v.move))) * (.70 + .30 * sin (y * 1.55 - T * 1.7)) * exp (-mx (0, fy) / mix (12, 48, v.decay)); }
    q = cuts (v, x, y, q); return mx (core, q) + .25 * mn (core, q);
}
// ---- Plate: SIZE opens the circle, DECAY makes the rays longer, DIFFUSION melts the rays into a glow, MOVEMENT how much the edge and the water move ----
d plate (const RV& v, d x, d y)
{
    const d T = v.T, m = much (v), th = atan2 (y, x), w = mix (.6, 15, v.move) * (sin (th * 5 + T) * .5 + sin (th * 9 - 2 * T) * .35 + sin (th * 3 + 2 * T) * .4), R0 = mix (19, 72, v.size), r = hypot (x, y * 1.12) + w * R0 / 45; const d in = sig ((R0 - r) / mix (1.1, 7, v.diff));
    const d wetIn = m * after (v) * (.42 + .85 * pow (netc ((x + 123) / 90, (y + 69) / 90, T, 4), mix (8, 2.6, v.diff))), src = in * 1.35 * exp (-hypot (x - 6, y + 5) / (7 + 6 * R0 / 45)) * (.55 + .7 * flash (v)); const d ray = pow (.5 + .5 * sin (th * 17 + 3 * sin (th * 4 + T)), 3);
    return src + cuts (v, x, y, in * wetIn + (1 - in) * mix (ray, .42, sm (v.diff)) * m * after (v, mx (0, r - R0) / 120 * .34) * .92 * exp (-mx (0, r - R0) / (mix (7, 85, v.decay) * pow (v.wide, .7))));
}
// ---- Space: the loop. Every repeat is another net of light behind the last one: later (PRE-DELAY), weaker (FEEDBACK), larger and softer ----
// (worked out a whole line at a time: how bright each net is right now and what its light makes of it are the same for every point)
struct Net { d tile, at, on, t; static constexpr int steps = 512; float curve[steps + 2]; };
inline d down (d x) { const int i = (int) x; return (d) (i - (int) (x < (d) i)); }   inline d wave (d x) { x *= .159154943f; x -= down (x + .5f); const d y = 8 * x - 16 * x * abs (x); return .225f * (y * abs (y) - y) + y; }
void netLine (const float* X, const float* Y, d t, float* c, int n)
{
    constexpr int most = 256; constexpr d quarter = 1.57079633f; float px[most], py[most], ii[most], jj[most]; static const d ph[] { 0, 1.9f, 4.1f, 2.6f, 5.3f }; n = juce::jmin (n, most);
    for (int i = 0; i < n; ++i) { px[i] = ii[i] = (X[i] - down (X[i])) * TAU - 250; py[i] = jj[i] = (Y[i] - down (Y[i])) * TAU - 250; c[i] = 1; }
    for (int k = 0; k < 5; ++k) { const d q = t * (k % 2 ? 1 : -1) + ph[k]; for (int i = 0; i < n; ++i) { const d a = ii[i], b = jj[i], ni = px[i] + wave (q - a + quarter) + wave (q + b), nj = py[i] + wave (q - b) + wave (q + a + quarter), s = wave (ni + q), o = wave (nj + q + quarter); ii[i] = ni; jj[i] = nj; c[i] += 200 * abs (s * o) / std::sqrt (px[i] * px[i] * o * o + py[i] * py[i] * s * s + 1e-9f); } }
}
void space (const RV& v, int nx, float wide)
{
    const d m = much (v), T = v.T, base = mix (46, 215, v.size), wob = v.move * v.move * 30, dim = m * .04f * after (v) + .10f * flash (v) * m; Net nets[4]; int num = 0; d w = 1;
    for (int k = 0; k < 4; ++k)
    {
        auto& q = nets[num++]; q.tile = 1 / (base * (1 + .62f * k)); q.t = (k % 2 ? -1 : 1) * T * .8f; const d soft = mix (8, 2.5f, cl (v.diff * .7f + .22f * k)); d e = 0; for (d a0 : v.age) { const d t = a0 - (.02f + v.pre * .42f) * k; if (t > 0) e += (1 - exp (-t / (.012f + .10f * v.diff))) * exp (-t / (.16f + .55f * v.fb)); }
        q.on = .88f * m * w * (.50f + .85f * (v.freeze ? 1.0f : mn (e, 1.3f))); for (int i = 0; i < Net::steps + 2; ++i) q.curve[i] = q.on * pow (cl (abs (1.17f - pow (i * (2.0f / Net::steps), 1.4f)), 0, 1.2f), soft); w *= mix (.10f, .86f, v.fb); if (w < .03f) break;
    }
    nx = juce::jmin (nx, 256, juce::roundToInt (246 * wide * realX)); float across[4][256]; for (int k = 0; k < num; ++k) for (int i = 0; i < nx; ++i) across[k][i] = wob * .7f * sin ((-123 + 246 * ((float) i + .5f) / (float) nx) * wide / 41 - T * .8f + k * 2.3f);
    fieldRows ([&] (d y, const float* xs, float* out, int)
    {
        float X[256], Y[256], c[256]; for (int i = 0; i < nx; ++i) out[i] = 0;
        for (int k = 0; k < num; ++k)
        {
            const auto& q = nets[k]; const d dx = 123 + wob * sin (y / 34 + T * .9f + k * 1.7f) + wob * .5f * sin (y / 13 - T * 1.3f); for (int i = 0; i < nx; ++i) { X[i] = (xs[i] + dx) * q.tile + .23f * k; Y[i] = (y + 69 + across[k][i]) * q.tile + .41f * k; }
            netLine (X, Y, q.t, c, nx); for (int i = 0; i < nx; ++i) { const d at = mn (c[i] * (.2f * Net::steps / 2.0f), (d) Net::steps); const int n = (int) at; out[i] += q.curve[n] + (q.curve[n + 1] - q.curve[n]) * (at - (d) n); }
        }
        const d cut = cutOf (v, y), most = v.hi < .995f ? mix (.62f, 2, v.hi * v.hi) : 9.0f; for (int i = 0; i < nx; ++i) out[i] = mn ((out[i] + dim) * cut, most);
    }, nx, wide);
}
// ---- the Distortion's Tube (his pick, 24 Dec 23:42): blobs rising and sinking, lit by the heat below. DRIVE makes them fatter and the heat brighter ----
void lava (const live::LavaBlob* b, int n, d D, d floorAt, d roofAt)
{
    const d k1 = .55f + .85f * D, k2 = .35f + .75f * D, hotTo = .55f + 1.45f * D, air = .10f + .55f * D; field ([=] (d x, d y)
    {
        d s = 0, gx = 0, gy = 0; for (int i = 0; i < n; ++i) { const d dx = x - b[i].x, dy = y - b[i].y, q = 1 / (dx * dx + dy * dy + 8), a = b[i].r2 * q, g = 2 * a * q; s += a; gx -= dx * g; gy -= dy * g; }
        const d e1 = k1 * exp ((y - 72 + 5 * sin (x / 27 + floorAt)) / 9), e2 = k2 * exp (-(y + 72 + 5 * sin (x / 31 - roofAt)) / 9); s += e1 + e2; gy += (e1 - e2) / 9;
        const d slope = std::sqrt (gx * gx + gy * gy) + 1e-5f, h = cl ((y + 72) / 144), dark = .02f + air * h * h * h, in = (s - 1) / (.7f * slope); if (in < -9) return dark;
        const d lit = mix (.28f, hotTo, h * std::sqrt (h) * mix (1, h, .4f)) * (.80f + .34f * exp (-mx (0, s - 1) * 1.6f) * gy / (slope + .012f)); return mix (dark, lit, sig (in));
    }, 330, 1);
}
// ---- Space's star dust (his pick, 24 Dec 22:05): SIZE zooms out: what is there draws together and gets smaller, more and more comes in from the edges. MIX more of them, FEEDBACK they leave copies behind,
// DIFFUSION soft instead of sharp, DEPTH and RATE sway them with the light. A quarter smaller since 25 Dec 14:21, his wish. Every hit runs through them from the middle outwards ----
// (thousands of small lights: all worked into one picture, because asking the computer to draw each on its own is what made Space slow on a Mac)
struct Dust
{
    struct Light { float x, y, a, b, al; int white, kind; }; std::vector<Light> all; float k, wide; int W, H;
    explicit Dust (float w) : wide (w) { k = juce::jlimit (1.0f, 1800.0f / (246.0f * wide), G->getInternalContext().getPhysicalPixelScaleFactor()); W = juce::roundToInt (246.0f * wide * k); H = juce::roundToInt (138.0f * k); all.reserve (4096); }
    void add (d x, d y, d a, d b, d al, int white, int kind) { all.push_back ({ (x + 123 * wide) * k, (y + 69) * k, a * k, b * k, cl (al), white, kind }); }
    void glow (d x, d y, d r, d al, int white) { add (x, y, r, r, al, white, 0); }   void dot (d x, d y, d r, d al, int white) { if (al > .01f && r > 0) add (x, y, r, r, al, white, 1); }   void bar (d x, d y, d halfW, d halfH, d al, int white) { add (x, y, halfW, halfH, al, white, 2); }
    void draw()
    {
        if (all.empty()) return; juce::Image im = sheet (W, H); { juce::Image::BitmapData b (im, juce::Image::BitmapData::writeOnly); const float cr = col.getFloatRed() * 255, cg = col.getFloatGreen() * 255, cb = col.getFloatBlue() * 255;
        together ([&] (int o, int of)
        {
            // how much light there is and how much of it is white, for every point of this helper's lines (o, o + of, ...)
            const int rows = (H - o + of - 1) / of; std::vector<float> al ((size_t) (rows * W)), wh ((size_t) (rows * W));
            for (const auto& q : all)
            {
                const float up = q.b + .5f; int j0 = juce::jmax (0, (int) floor (q.y - up)), j1 = juce::jmin (H - 1, (int) floor (q.y + up)); j0 += ((o - j0) % of + of) % of;
                for (int j = j0; j <= j1; j += of)
                {
                    float *A = al.data() + (size_t) (j / of * W), *B = wh.data() + (size_t) (j / of * W); const float dy = (float) j + .5f - q.y; float reach = q.a + .5f; if (q.kind == 0) { const float s = q.a * q.a - dy * dy; if (s <= 0) continue; reach = std::sqrt (s); }
                    const int i0 = juce::jmax (0, (int) floor (q.x - reach)), i1 = juce::jmin (W - 1, (int) floor (q.x + reach)); const float w = q.white ? 1.0f : 0.0f, inv = 1 / q.a;
                    auto put = [&] (int i, float c) { A[i] += c * (1 - A[i]); B[i] += c * (w - B[i]); };
                    if (q.kind == 0) for (int i = i0; i <= i1; ++i) { const float dx = (float) i + .5f - q.x, c = q.al * mx (0, 1 - std::sqrt (dx * dx + dy * dy) * inv); A[i] += c * (1 - A[i]); B[i] += c * (w - B[i]); }
                    else if (q.kind == 1 && q.a < .6f) { const float all_ = q.al * PI * q.a * q.a * mx (0, 1 - abs (dy)); for (int i = i0; i <= i1; ++i) put (i, all_ * mx (0, 1 - abs ((float) i + .5f - q.x))); }
                    else if (q.kind == 1) for (int i = i0; i <= i1; ++i) { const float dx = (float) i + .5f - q.x; put (i, q.al * cl (q.a + .5f - std::sqrt (dx * dx + dy * dy))); }
                    else { const float tall = mn (q.b + .5f - abs (dy), mn (1, 2 * q.b)); if (tall > 0) for (int i = i0; i <= i1; ++i) put (i, q.al * tall * cl (q.a + .5f - abs ((float) i + .5f - q.x), 0, mn (1, 2 * q.a))); }
                }
            }
            for (int r = 0; r < rows; ++r) { const float *A = al.data() + (size_t) (r * W), *B = wh.data() + (size_t) (r * W); auto* px = (juce::PixelARGB*) b.getLinePointer (o + r * of); for (int i = 0; i < W; ++i) if (A[i] > .002f) { const float up1 = A[i] * (float) shine, a1 = up1 > 1 ? 1 : up1, w1 = B[i] * (float) shine, w0 = w1 > a1 ? a1 : w1, c = a1 - w0, w = w0 * 255; px[i].setARGB ((juce::uint8) (a1 * 255 + .5f), (juce::uint8) (c * cr + w + .5f), (juce::uint8) (c * cg + w + .5f), (juce::uint8) (c * cb + w + .5f)); } }
        }); }
        juce::Graphics::ScopedSaveState keep (*G); G->setImageResamplingQuality (juce::Graphics::mediumResamplingQuality); G->drawImage (im, R (-123 * wide, -69, 246 * wide, 138));
    }
};
void stars (const RV& v)
{
    struct Star { d x, y, z, r, twRate, twAt; }; static const auto sky = [] { std::vector<Star> q; for (int i = 0; i < 5200; ++i) q.push_back ({ (d) hs (i), (d) hs (i + 50), (d) hs (i * 1.3 + 7), (d) hs (i + 9), (d) (1.1 + 2.2 * hs (i + 21)), (d) (6.283185 * hs (i + 22)) }); return q; }();
    const d m = much (v), T = v.T, wob = v.move * v.move * 30 + 1.5, zoom = 1.45 * pow (.215, v.size), soft = v.diff, X1 = 126 * v.wide, sz = .76f * pow (zoom, .45), W0 = 860 * v.wide, dust = mix (1, .82, v.size), reach = .18 + .55 * v.fb; const int n = juce::jmin ((int) sky.size(), (int) (2600 * v.wide * (.12 + .88 * v.mix)));
    Dust lights (v.wide);
    for (int i = 0; i < n; ++i)
    {
        const auto& st = sky[(size_t) i]; const d near_ = .35 + .65 * st.z * st.z, zz = zoom * (.94 + .12 * st.z); d x = (fr (st.x + T * .0012 * near_) - .5) * W0 * zz, y = (fr (st.y - T * .0008 * near_) - .5) * 482 * zz; if (abs (x) > X1 || abs (y) > 72) continue;
        d r0 = (.34 + .85 * st.z * st.z * st.z * (.5 + st.r)) * sz; const d far_ = hypot (x, y) / 130;
        d lit = .40; if (v.freeze) lit = 1.2; else for (d a0 : v.age) { const d t = a0 - far_ * .28; if (t > 0 && t < reach * 6) lit += 1.1 * exp (-t / reach); }
        d al = near_ * dust * (.55 + .45 * sin (T * st.twRate + st.twAt)) * mn (lit, 1.5) * (.35 + .75 * m); if (al < .02) continue;
        x += wob * .55 * sin (y / 34 + T * .9 + st.z * 2); y += wob * .40 * sin (x / 41 - T * .8 + st.z * 3); al = cuts (v, x, y, cl (al)); if (al < .02) continue; const int white = i % 5 != 0 ? 1 : 0;
        for (int c = 0; c < 3; ++c) { const d ga = c ? pow (v.fb * .8, c) * .55 : 1; if (ga < .05 || (c && r0 < .36)) break; const d k = 1 + .055 * c * (1 + v.pre), X = x * k, Y = y * k; if (r0 > .34) lights.glow (X, Y, r0 * (2.3 + 3.0 * soft) + .5, al * ga * mix (.15, .32, soft), white); lights.dot (X, Y, r0 * (.78 + .5 * soft), al * ga * (1 - .62 * soft), white); }
        if (st.z > .93 && al > .3 && soft < .7) { const d L0 = r0 * 4.5 * al * (1 - soft); lights.bar (x, y, L0, .225f, al * .5, white); lights.bar (x, y, .225f, L0, al * .5, white); }
    }
    lights.draw();
}

}
}
namespace ss::ui::live
{
namespace
{
void lavaLamp() { LavaBlob b[11]; for (int i = 0; i < 11; ++i) { const d r = (10 + 10 * hs (i + 8)) * (.80 + .55 * D); b[i] = { (float) (-108 + 216 * (i + .5) / 11 + 12 * sin (T * .28 + i * 2.1)), (float) (88 * (1 - 4 * abs (fr (T * (.045 + .030 * hs (i + 2)) + (i * 7 % 11 + .5) / 11) - .5))), (float) (r * r) }; const d k = push (b[i].x / 248 + .5, cl ((b[i].y + 60) / 120)); b[i].y -= (float) (30 * k); b[i].r2 *= (float) cl (1 + .55 * k, .25, 2.4); } soft::lava (b, 11, (float) D, (float) std::fmod (T * .5, TAU), (float) std::fmod (T * .4, TAU)); }
// Soft Sat.: soft light in bands. What belongs to a column is worked out once, then every point of the screen on its own: its bands end sharply where a hit lifts them, so nothing between points can be guessed
void softBands()
{
    const int W = juce::jlimit (8, 1800, juce::roundToInt (246 * realX)), H = juce::jlimit (8, 1200, juce::roundToInt (138 * realY)); struct Band { float c, foot, thin, high; }; std::vector<Band> all ((size_t) W * 5);
    for (int i = 0; i < W; ++i) for (int k = 0; k < 5; ++k)
    {
        const d x = -123 + 246 * (i + .5) / W, c = -48 + 24 * k + 11 * sin (x / 52 + T * .45 + k * 1.4) + 5 * sin (x / 23 - T * .5 + k), z = push (x / 246 + .5, k / 4.0), w = mix (4.5, 13.5, D) * (.8 + .4 * sin (x / 40 + T * .3 + k * 2)) * cl (1 + .9 * z, .3, 2.6);
        all[(size_t) (k * W + i)] = { (float) c, (float) (c - 9 * z), (float) (1 / w), (float) (cl (1 + .45 * z, .3, 2) * (.45 + .35 * D) * (.7 + .3 * sin (x / 33 - T * .4 + k * 1.1))) };
    }
    fine (W, H, R (-123, -69, 246, 138), [&, sharpY = (float) H / 138.0f] (float at, int n, float* v)
    {
        auto fall = [] (float x) { float q = 1 + juce::jmax (-24.0f, x) * (1.0f / 256); q *= q; q *= q; q *= q; q *= q; q *= q; q *= q; q *= q; q *= q; return q; }; const float y = -69 + 138 * at; for (int i = 0; i < n; ++i) v[i] = 0;
        for (int k = 0; k < 5; ++k) { const auto* b = all.data() + k * W; for (int i = 0; i < n; ++i) { const float q = (y - b[i].foot) * b[i].thin, qq = q * q, over = juce::jmin (1.0f, juce::jmax (0.0f, (b[i].c - y) * sharpY + .5f)); v[i] += b[i].high * (over * fall (qq * -.55f) + (1 - over) * fall (qq * -1.6f)); } }
        for (int i = 0; i < n; ++i) { const float x = juce::jmin (4.5f, v[i] * 1.1f), q = x * x; v[i] = 1.35f * juce::jmin (1.0f, x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28)))); }
    }, Tinted (1.0f));
}
}
}

namespace ss::ui::fxart
{
namespace
{
double nrm (const Effect& e, int i) { return i < (int) e.params.size() ? (double) e.params[(size_t) i].normalised() : 0.0; }
bool diffuses (const Effect& e) { return e.type == "Filter" && filters::isDiffuser (e.mode); }
}
bool isLive (const Effect& e)
{
    static const juce::StringArray t { "Saturation", "Distortion", "Compressor", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Convolve", "Delay", "Reverb", "Filter", "Clipper" };
    return t.contains (e.type);
}
// V15 (his picks, 26 Dec): a note moves these too. Reverb, Convolve and Delay have their own way with a note
bool movedByHits (const Effect& e)
{
    static const juce::StringArray t { "Distortion", "Compressor", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Clipper", "Saturation" }; return t.contains (e.type) && (e.type != "Distortion" || distortionWay (e.mode) > 0);
}
double power (const juce::String& t, const std::vector<double>& v)
{
    auto of = [&] (size_t i) { return i < v.size() ? juce::jlimit (0.0, 1.0, v[i]) : 0.0; };
    if (t == "Distortion" || t == "Saturation") return 0.5 * (of (0) + of (2)); if (t == "Compressor" || t == "Clipper") return of (2); if (t == "Hyper / Dimension") return 0.5 * (of (0) + of (2)); if (t == "Chorus" || t == "Flanger" || t == "Phaser") return 0.35 * of (1) + 0.65 * of (2);
    if (t == "Bode") return of (4); if (t == "Convolve") return 0.6 * of (2) + 0.4 * of (7); if (t == "Delay") return 0.4 * of (1) + 0.6 * of (2); if (t == "Reverb") return 0.75 * of (0) + 0.25 * of (1); return 0.5;
}
// every percent of loudness is a percent of light: -40 dB is none, -3 dB is all of it. Up at once, down gently
double LoudLight::step (double loud, double dt, bool resting)
{
    const double to = juce::jlimit (0.0, 1.0, (juce::Decibels::gainToDecibels (loud, -100.0) + 40.0) / 37.0); lit = to > lit ? lit + (to - lit) * (1.0 - std::exp (-dt / 0.012)) : juce::jmax (to, lit - dt * 1.5); floor += ((resting ? 0.72 : 0.42) - floor) * (1.0 - std::exp (-dt * 1.8)); return lit;
}
std::vector<double> liveValues (const Effect& e)
{
    const auto& t = e.type;
    if (t == "Compressor") return { nrm (e, 0), std::sqrt (juce::jlimit (0.0, 1.0, (e.p (1) - 1.0) / 19.0)), nrm (e, 2) };
    if (t == "Phaser") return { nrm (e, 0), nrm (e, 1), nrm (e, 2), e.mode == 1 ? 1.0 : 0.0 };
    if (t == "Bode") return { nrm (e, 0), nrm (e, 1) * (e.mode == 0 ? 0.4 : 1.0), nrm (e, 3), nrm (e, 5), nrm (e, 2), nrm (e, 4), nrm (e, 6), e.mode == 2 ? 1.0 : 0.0 };
    if (t == "Delay") { const auto& q = static_cast<const DelayEffect&> (e); return { juce::jlimit (0.03, 4.0, e.p (0) * 0.001), e.p (1), e.p (2), (double) e.mode, e.p (DelayEffect::tone), q.coarse(), e.p (DelayEffect::bits), (double) q.heads(), e.p (DelayEffect::diffusion), q.round() }; }
    if (t == "Reverb") return { nrm (e, 2), nrm (e, 1), nrm (e, 0), juce::jlimit (0.0, 1.5, e.p (3) / 500.0), nrm (e, 4), nrm (e, 5), nrm (e, 6), nrm (e, 7), nrm (e, 8), nrm (e, 9), e.mode < 3 ? e.p (10) : 0.0 };
    if (t == "Convolve") { const bool old = static_cast<const ConvolveEffect&> (e).asBefore; return { nrm (e, 0), nrm (e, 1), nrm (e, 2), old ? 0.0 : std::sqrt (juce::jlimit (0.0, 1.0, e.p (3) / 1000.0)), old ? 0.5 : (double) e.p (4), old ? 0.0 : e.p (5) / 500.0, old ? 0.0 : (double) e.p (6), old ? 0.5 : nrm (e, 7) }; }
    if (diffuses (e)) return { nrm (e, 0), e.p (1), e.p (3) };
    if (t == "Hyper / Dimension" && e.params.size() > 5 && e.knobUsed (5)) { const double many = e.p (4) / 7.0, hyper = many > 0 ? e.p (2) : 0.0; return { many, nrm (e, 1), 0.8 * (1.0 - (1.0 - hyper) * (1.0 - e.p (5))), e.p (0), e.p (2), e.p (5), e.p (6), e.p (7), e.p (8) }; }   // (V18: every knob has its own part of the picture)
    if (t == "Hyper / Dimension") return { 0.25 + 0.75 * nrm (e, 0), nrm (e, 1), nrm (e, 2), 0.3, nrm (e, 2), 0.6 * nrm (e, 2) };   // (a song from V17 and before: its three knobs)
    std::vector<double> v; for (int i = 0; i < (int) e.params.size(); ++i) v.push_back (nrm (e, i)); return v;
}
double liveSpeed (const Effect& e)
{
    const auto& t = e.type;
    if (t == "Chorus") { return e.mode < 2 || e.mode > 4 ? (double) juce::jmin (1.6f, e.p (0)) : juce::jlimit (0.15, 2.5, std::sqrt ((double) e.p (0) / 0.8)); }   // (the 60s: 1 where the original stands; 60 I+II goes 9.75 times a second, its picture never does)
    if (t == "Flanger") return e.mode == 1 ? 0.208 * std::pow (juce::jmax (0.01, (double) e.p (0)) / 0.4, 0.6) : 0.08 + 0.8 * e.p (0);   // (Through-zero: as in the film he chose at the first setting of RATE; never more than two white moments a second)
    if (t == "Phaser") return 0.9 * e.p (0);
    if (t == "Hyper / Dimension" && e.params.size() > 5 && e.knobUsed (5)) return 0.45 + 1.1 * nrm (e, 3);
    if (t == "Bode" && e.mode == 2) return 0.10 + 3.0 * std::abs (nrm (e, 0) - 0.5);
    if (t == "Distortion") { const double m = nrm (e, 2); return 0.22 + 1.25 * m * m; }
    if (t == "Reverb") { const double q = e.mode == 3 ? nrm (e, 9) : nrm (e, 5); return e.mode < 3 && e.p (10) > 0.5f ? 0.0 : e.mode == 3 ? 0.15 + 4.5 * q * q : 0.4 + 3.2 * q * q; }
    return diffuses (e) ? 0.25 : 1.0;
}
double liveEvery (const Effect& e)
{
    if (e.type == "Delay") { const double fb = juce::jmax (0.05, static_cast<const DelayEffect&> (e).round()), n = juce::jlimit (1.0, 12.0, std::log (0.06) / std::log (fb)); return juce::jlimit (1.4, 6.0, e.p (0) * 0.001 * (n + (e.mode == DelayEffect::tape || e.mode == DelayEffect::reverse ? 2.5 : 1.5)) + 0.7); }
    return e.type == "Reverb" ? 2.2 : e.type == "Convolve" ? 3.4 : movedByHits (e) || (e.type == "Filter" && ! diffuses (e)) ? 2.4 : 0.0;
}
// Tube, Soft Clip and Hard Clip follow the loudness, Diode 1 ducks and shoots up, Diode 2 comes towards you, Linear Fold ducks, Sin Fold gets more drive, Zero-Square rushes on, Downsample, Asym,
// Rectify's mirror with jagged ridges behind it, Sine Shaper is crushed into teeth, the Stomp Box's blocks go up in two rings that run out from the middle, Tape Sat., Overdrive's peaks go square, Soft Sat.
int distortionWay (int mode) { static constexpr int ways[] { 10, 10, 10, 9, 5, 9, 7, 6, 7, 9, 86, 16, 53, 22, 42, 26 }; return juce::isPositiveAndBelow (mode, (int) std::size (ways)) ? ways[mode] : 0; }
double moveOf (const juce::String& t, const std::vector<double>& v) { if (t == "Compressor" || t == "Clipper") return 1.0; const size_t i = t == "Bode" ? 4 : 2; return i < v.size() ? std::pow (juce::jlimit (0.0, 1.0, v[i]), 0.6) : 0.0; }   // MIX: how much of it one sees move
double hitForce (const std::vector<double>& v) { return v.size() < 3 ? 0.0 : std::pow (juce::jmax (0.0, v[2]), 0.7) * (0.55 + 0.60 * v[0]); }
bool liveGlides (const juce::String& type, size_t i) { return ! (type == "Delay" && (i == 0 || i == 3 || i == 7)); }
void drawLive (juce::Graphics& g, juce::Rectangle<float> box, const juce::String& type, juce::Colour colour, const Live& l)
{
    using namespace live;
    if (box.isEmpty() || l.v.empty()) return;
    juce::Graphics::ScopedSaveState keep (g);
    juce::Path clip; clip.addRoundedRectangle (box, 14.0f); g.reduceClipRegion (clip);
    if (l.alpha < 0.99) g.beginTransparencyLayer ((float) l.alpha);
    // a box wider than the stage: some pictures stretch, the reverbs' rooms and the Bode's stream really get wider, the rest are cut off above and below
    const float sx = box.getWidth() / 246.0f, sy = box.getHeight() / 138.0f; const bool tapeOn = type == "Delay" && l.v.size() > 3 && (int) l.v[3] == DelayEffect::tape && sx < sy, wider = sx / sy > 1.12f, widens = wider && (type == "Reverb" || type == "Bode" || type == "Convolve" || (type == "Filter" && ! l.resp.empty())), stretches = tapeOn || (wider && (type == "Distortion" || type == "Compressor" || type == "Chorus" || type == "Flanger" || type == "Hyper / Dimension" || type == "Clipper"));   // (the Tape beside its heads: all of its three ways is seen)
    const float wide = widens ? sx / sy : 1.0f; wideX = wide; const float k0 = widens ? sy : juce::jmax (sx, sy);
    g.addTransform (juce::AffineTransform::scale (stretches ? sx : k0, stretches ? sy : k0).translated (box.getCentreX(), box.getCentreY()));
    { const float real = g.getInternalContext().getPhysicalPixelScaleFactor(); const float here = real / std::sqrt ((stretches ? sx : k0) * (stretches ? sy : k0)); realX = here * (stretches ? sx : k0); realY = here * (stretches ? sy : k0); }   // (asked after the scaling above: that is in it)
    G = &g; col = colour; const auto& v = l.v; const double T = l.T; const bool field = type == "Reverb" || type == "Convolve"; shine = field ? l.light : juce::jmax (1.0, l.light); pale = field ? 0.0 : juce::jlimit (0.0, 1.0, (1.0 - l.light) * 2.2); beat = {};   // (quiet: white turns into the colour before all of it gets darker)
    beat.level = l.level; beat.play = l.play; beat.loud = l.loud; beat.rush = l.rush; beat.much = moveOf (type, v); beat.count = l.hits; beat.past = &l.past; beat.pastAt = l.pastAt; for (int i = 0; i < 4; ++i) beat.age[i] = l.age[i];
    if (type == "Saturation") saturation (v, T, l.mode);
    else if (type == "Distortion") distortion (v, T + 3, l.mode, l);
    else if (type == "Compressor") compressor (v, T, l.mode);
    else if (type == "Clipper") clipper (v, T, l.mode);
    else if (type == "Hyper / Dimension") { if (l.mode < 2) standingRoom (v, T, l.mode == 0); else hyper (v, T, l.mode == 3); }
    else if (type == "Chorus") { if (l.mode < 2) lightWaves (v, T, l.mode == 1); else if (l.mode > 4) sea (v, T, l.mode == 6); else sixties (v, T, l.mode - 2); }
    else if (type == "Flanger") flanger (v, T, l.mode);
    else if (type == "Phaser") phaser (v, T);
    else if (type == "Bode") { if (l.mode == 2) bodeOpposite (v, T); else bode (l.mode == 1 ? 1 : 0, v, T); }
    else if (type == "Convolve")
    {
        const int nx = juce::jlimit (110, 300, juce::roundToInt (box.getWidth() / 1.9f)); if (l.mode == 1) soft::pool (v, T + 6, juce::roundToInt ((float) nx * finer()), wide, l.age);
        else { spaces::Values q { (float) v[0], (float) v[1], (float) v[2], (float) v[3], (float) v[4], (float) v[5], (float) v[6], (float) v[7] }; static const spaces::Look looks[] { spaces::Look::spring, spaces::Look::spring, spaces::Look::plate, spaces::Look::metal, spaces::Look::cabs, spaces::Look::weird }; static const float sharp[] { 1.40f, 1, 1.25f, 1, 1.45f, 1 }; const int m = juce::jlimit (0, 5, l.mode); spaces::draw (looks[m], q, T + 6, l.age, l.hits, juce::roundToInt ((float) juce::jmin (nx, 236) * sharp[m] * finer()), wide); }
    }
    else if (type == "Delay")   // v: TIME, FEEDBACK, MIX, the type, TONE, how coarse, BITS, the heads, DIFFUSION, how much is left after a round
    {
        Board b; const int m = (int) v[3]; if (m == DelayEffect::pingPong) pingBall (b, l.age, v[0], v[1], v[2]); else if (m == DelayEffect::tape) tapeSnakes (b, l.age, v[0], v[9], (int) v[7], v[2]); else if (m == DelayEffect::reverse) backwards (b, l.age, v[0], v[1], v[2]); else if (m == DelayEffect::cloud) scatter (b, l.age, v[0], v[9], v[2], v[8]); else if (m == DelayEffect::analog) lamps (b, l.age, l.hits, v[0], v[9], v[2], v[4]); else delayTiles (b, l.age[0], v[0], v[1], v[2]);
        b.show (v[5], v[6]);
    }
    else if (type == "Filter" && ! l.resp.empty()) tinted (l.resp, l.tones, T, wide);
    else if (type == "Filter") diffuserLook (1, 20.0 * std::pow (1000.0, v[0]), v[1], v[2], T);
    else if (type == "Reverb")
    {
        soft::RV r; r.mix = (float) v[0]; r.decay = (float) v[1]; r.size = (float) v[2]; r.pre = (float) v[3]; r.diff = (float) v[4]; r.move = (float) v[5]; r.lo = (float) (v[6] * 0.85); r.hi = (float) (0.1 + 0.9 * v[7]); r.fb = (float) v[8]; r.rate = (float) v[9]; r.freeze = v[10] > 0.5; r.wide = wide; r.T = (float) std::fmod (T, 6283.18530718);
        for (int i = 0; i < 4; ++i) r.age[i] = (float) l.age[i];
        const bool sky = l.mode == 3; const float allOf = r.mix; if (sky) r.mix *= 0.8f;   // (the net a little darker, so the stars stand out)
        soft::ready (r); const int nx = juce::jlimit (110, 246, juce::roundToInt (box.getWidth() / (l.mode < 2 ? 2.6f : 3.4f)));
        if (sky) { soft::space (r, nx, wide); r.mix = allOf; soft::ready (r); soft::stars (r); }
        else { const auto look = l.mode == 0 ? soft::room : l.mode == 1 ? soft::hall : soft::plate; soft::field ([&] (float x, float y) { return look (r, x, y); }, nx, wide); }
    }
    G = nullptr; shine = 1; pale = 0; beat = {};
    if (l.light < 0.995 && ! field) { g.addTransform (juce::AffineTransform::scale (stretches ? sx : k0, stretches ? sy : k0).translated (box.getCentreX(), box.getCentreY()).inverted()); g.setColour (display().withAlpha ((float) (1.0 - juce::jmax (0.0, l.light)))); g.fillRect (box); }   // (quieter: darker, all of it alike)
    if (l.alpha < 0.99) g.endTransparencyLayer();
}
}
