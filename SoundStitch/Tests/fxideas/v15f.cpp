// V15 mockups, second round: signs that say what they do (Cut, Copy, Paste, Duplicate, Delete, Silence, Fade in, Fade out), and where they and the words can stand
#include "v15.h"
#include "../../Source/WordLight.h"
namespace v15
{
namespace
{
using juce::Graphics; const juce::Colour ground (0xff050506), dark (0xff070708); d ease (d u) { u = 1 - cl (u); return 1 - u * u * u; }
const char* const words[] { "Cut", "Copy", "Paste", "Duplicate", "Delete", "Silence", "Fade in", "Fade out" };
const char* const setNames[] { "Clear signs", "Small waves", "Blocks", "Bars", "Clear signs, larger and thin", "Clear signs, filled", "Signs with short text", "Small waves, what is new in colour", "Clear signs, what is new in colour", "Small waves that do it under the mouse" };
// A sign in a square of 20. act: how far it has come in doing what it does (1: done). a: its ink, b: the ink of what is new
struct Ink { juce::Colour a, b; };
void icon (Graphics& g, int set, int k, P c, d s, Ink ink, d act = 1)
{
    juce::Path q, f, q2, f2; const float th = set == 5 ? 1.05f : 1.6f; auto at = [&] (d x, d y) { return pt (c.x + x * s, c.y + y * s); }; juce::Path* now_ = &q; auto M = [&] (d x, d y) { now_->startNewSubPath (at (x, y)); }; auto N = [&] (d x, d y) { now_->lineTo (at (x, y)); };
    auto box = [&] (juce::Path& p, d x, d y, d w, d h, d r = 1.6) { p.addRoundedRectangle ((float) (c.x + x * s), (float) (c.y + y * s), (float) (w * s), (float) (h * s), (float) (r * s)); }; auto ring = [&] (juce::Path& p, d x, d y, d r) { p.addEllipse (R ((float) (2 * r * s), (float) (2 * r * s)).withCentre (at (x, y))); };
    auto wavy = [&] (juce::Path& p, d x0, d x1, d y0, auto amp, d per = 4.6, d ph = 0) { const int n = juce::jmax (6, (int) (abs (x1 - x0) * 5)); for (int i = 0; i <= n; ++i) { const d x = mix (x0, x1, (d) i / n); const P z = at (x, y0 - amp ((d) i / n) * sin (TAU * (x - x0) / per + ph)); i ? p.lineTo (z) : p.startNewSubPath (z); } };
    auto arrow = [&] (juce::Path& p, d x, d y0, d y1, d w = 3) { p.startNewSubPath (at (x, y0)); p.lineTo (at (x, y1)); p.startNewSubPath (at (x - w, y1 - w)); p.lineTo (at (x, y1)); p.lineTo (at (x + w, y1 - w)); };
    auto dashed = [&] (juce::Path& p, d x, d y0, d y1) { for (d y = y0; y < y1 - .1; y += 3.4) { p.startNewSubPath (at (x, y)); p.lineTo (at (x, mn (y1, y + 1.7))); } };
    const bool clear = set == 1 || set == 5 || set == 6 || set == 9, small = set == 2 || set == 8 || set == 10; auto one = [] (d) { return 1.0; }; juce::ignoreUnused (one);
    if (clear || set == 7) switch (k)
    {
        case 0: M (-6.6, -9); N (3.5, 4.0); M (6.6, -9); N (-3.5, 4.0); ring (set == 6 ? f : q, -5.2, 6.3, 3.0); ring (set == 6 ? f : q, 5.2, 6.3, 3.0); break;
        case 1: if (set == 6) { box (f, -8.5, -4.5, 11.5, 13.5); now_ = &q; M (-4.2, -8.6); N (6.6, -8.6); N (7.8, -7.4); N (7.8, 4.6); break; } box (set == 9 ? q2 : q, -8.5, -4.5, 11.5, 13.5); M (-4.2, -8.6); N (6.6, -8.6); N (7.8, -7.4); N (7.8, 4.6); break;
        case 2: if (set == 6) { box (f, -7.5, -7.5, 15, 16.5); box (f, -3.4, -10, 6.8, 4); break; } box (q, -7.5, -7.5, 15, 16.5); box (f, -3.4, -9.8, 6.8, 4.2, 1.2); arrow (set == 9 ? q2 : q, 0, -2.2, 5.6); break;
        case 3:
            if (set == 7) break; box (set == 6 ? f : q, -10, -2.4, 8, 10.4); box (set == 6 || set == 1 || set == 5 ? f : f2, 2, -2.4, 8, 10.4); now_ = set == 9 ? &q2 : &q; for (int i = 0; i <= 14; ++i) { const d a0 = PI + PI * i / 14; const P z = at (6.0 * cos (a0), -4.6 + 5.0 * sin (a0)); i ? now_->lineTo (z) : now_->startNewSubPath (z); } M (3.0, -7.4); N (6.0, -4.4); N (9.0, -7.4); break;
        case 4:
            if (set == 7) { M (-10, 0); N (-4.6, -6.6); N (9.6, -6.6); N (9.6, 6.6); N (-4.6, 6.6); q.closeSubPath(); M (-.8, -2.9); N (5, 2.9); M (5, -2.9); N (-.8, 2.9); break; }
            M (-7.6, -5.6); N (7.6, -5.6); M (-2.8, -5.8); N (-2.8, -8.6); N (2.8, -8.6); N (2.8, -5.8); now_ = set == 6 ? &f : &q; M (-5.9, -5.4); N (-4.9, 8.8); N (4.9, 8.8); N (5.9, -5.4); if (set == 6) f.closeSubPath(); else { now_ = set == 9 ? &q2 : &q; M (-1.8, -1.8); N (-1.6, 5.4); M (1.8, -1.8); N (1.6, 5.4); } break;
        case 5: now_ = set == 6 ? &f : &q; M (-10, -3.2); N (-6.2, -3.2); N (-1.2, -7.6); N (-1.2, 7.6); N (-6.2, 3.2); N (-10, 3.2); now_->closeSubPath(); now_ = set == 9 ? &q2 : &q; M (3.2, -3.2); N (9.4, 3.2); M (9.4, -3.2); N (3.2, 3.2); break;
        default: { const d m = k == 6 ? 1 : -1; if (set == 6 || set == 7) { f.startNewSubPath (at (-9.5 * m, 6.5)); f.quadraticTo (at (3 * m, 5), at (9.5 * m, -7.5)); f.lineTo (at (9.5 * m, 6.5)); f.closeSubPath(); break; } wavy (q, -9.5 * m, 9.5 * m, 0, [] (d u) { return 8.4 * pow (u, 1.15); }, 4.75 * m); if (set == 9) { now_ = &q2; M (-9.5 * m, -1.6); N (9.5 * m, -10); } break; }
    }
    if (small) switch (k)   // what happens to a piece of sound
    {
        case 0: { const d up = 8.6 * ease (act); wavy (q, -10, -4.4, 4.4, [] (d) { return 4.6; }, 3.73); wavy (q, 4.4, 10, 4.4, [] (d) { return 4.6; }, 3.73, PI); wavy (q2, -3.4, 3.4, 4.4 - up, [] (d) { return 4.6; }, 4.53); break; }
        case 1: { const d go = 8.6 * ease (act); wavy (q, -8.4, 8.4, 4.6, [] (d) { return 3.4; }, 5.6); wavy (q2, -8.4, 8.4, 4.6 - go, [] (d) { return 3.4; }, 5.6); break; }
        case 2: { const d dn = ease (act); wavy (q, -10, -4.4, 4.8, [] (d) { return 4.4; }, 3.73); wavy (q, 4.4, 10, 4.8, [] (d) { return 4.4; }, 3.73, PI); wavy (q2, -3.4, 3.4, mix (-7, 4.8, dn), [] (d) { return 4.4; }, 4.53); if (act > .9) arrow (q, 0, -10, -3.0, 2.8); break; }
        case 3: { const d go = ease (act); auto hit = [] (d u) { return 8.4 * exp (-2.6 * u); }; wavy (q, -10, -1.2, 0, hit, 3.5); wavy (q2, mix (-10, 1.6, go), mix (-1.2, 10.4, go), 0, hit, 3.5); break; }
        case 4: { const d m = set == 10 ? 1 - ease (act) * .999 : 1; wavy (q, -10, -5, 0, [] (d) { return 5.6; }, 3.33); wavy (q, 5, 10, 0, [] (d) { return 5.6; }, 3.33, PI); if (set == 10 && act < .98) { wavy (q2, -3.6, 3.6, 0, [m] (d) { return 5.6 * m; }, 4.8); break; } now_ = &q2; M (-2.8, -2.8); N (2.8, 2.8); M (2.8, -2.8); N (-2.8, 2.8); break; }
        case 5: { const d m = 1 - ease (act); wavy (q, -10, -4.6, 0, [] (d) { return 6.2; }, 3.6); wavy (q, 4.6, 10, 0, [] (d) { return 6.2; }, 3.6, PI); wavy (q2, -4.6, 4.6, 0, [m] (d) { return 6.2 * m; }, 4.6); break; }
        default: { const d m = k == 6 ? 1 : -1, e = ease (act); wavy (q, -10 * m, 10 * m, 0, [e] (d u) { return 7.6 * mix (1, pow (u, 1.15), e); }, 5.0 * m); now_ = &q2; M (-10 * m, mix (-10, -2.0, e)); N (10 * m, -10); break; }
    }
    if (set == 3) switch (k)
    {
        case 0: box (f, -10, -5, 5.6, 10, 1); box (f, 4.4, -5, 5.6, 10, 1); dashed (q, -2.4, -7.6, 8); dashed (q, 2.4, -7.6, 8); break; case 1: box (q, -4.4, -8.4, 13, 10.4, 1.2); box (f, -8.6, -2, 13, 10.4, 1.2); break;
        case 2: box (f, -6.4, 1.6, 12.8, 7, 1); arrow (q, 0, -9.6, -1.4, 3); break; case 3: box (f, -10, -5, 9, 10, 1); box (f, 1, -5, 9, 10, 1); { juce::Path cut; now_ = &cut; M (3, 0); N (8, 0); M (5.5, -2.5); N (5.5, 2.5); juce::Path st; juce::PathStrokeType ((float) (1.5 * s)).createStrokedPath (st, cut); f.setUsingNonZeroWinding (false); f.addPath (st); f.setUsingNonZeroWinding (true); q2 = {}; g.setColour (ink.a); juce::Path b1; box (b1, -10, -5, 9, 10, 1); g.fillPath (b1); juce::Path b2; box (b2, 1, -5, 9, 10, 1); g.fillPath (b2); g.setColour (dark); g.fillPath (st); return; }
        case 4: box (q, -7, -5, 14, 10, 1); M (-9.6, 7.6); N (9.6, -7.6); break; case 5: box (f, -10, -5, 4.6, 10, 1); box (f, 5.4, -5, 4.6, 10, 1); M (-3.4, 0); N (3.4, 0); break;
        default: { const d m = k == 6 ? 1 : -1; f.startNewSubPath (at (-9.5 * m, 6)); f.lineTo (at (9.5 * m, -7)); f.lineTo (at (9.5 * m, 6)); f.closeSubPath(); break; }
    }
    if (set == 4)
    {
        auto bar = [&] (juce::Path& p, d x, d h, d y0 = 0) { p.startNewSubPath (at (x, y0 - h)); p.lineTo (at (x, y0 + h)); }; const d H[] { 3, 6.4, 8.4, 5, 2.6 };
        switch (k)
        {
            case 0: bar (q, -9, 4); bar (q, -5.6, 7); bar (q, 5.6, 6); bar (q, 9, 3.4); dashed (q, 0, -9, 9.4); break; case 1: for (int i = 0; i < 4; ++i) { bar (q, -8.5 + 3.4 * i, H[i] * .72, 3.2); bar (q2, -1.7 + 3.4 * i, H[i] * .72, -3.2); } break;
            case 2: bar (q, -9, 3.4, 3); bar (q, -5.6, 5.4, 3); bar (q, 5.6, 5.4, 3); bar (q, 9, 3.4, 3); arrow (q, 0, -7, 5.6, 2.8); break; case 3: for (int i = 0; i < 3; ++i) { bar (q, -9.4 + 3.2 * i, i == 0 ? 8 : i == 1 ? 4.6 : 2.4); bar (q2, 3 + 3.2 * i, i == 0 ? 8 : i == 1 ? 4.6 : 2.4); } break;
            case 4: for (int i = 0; i < 5; ++i) bar (q, -7 + 3.5 * i, H[i] * .8); { juce::Path x_; x_.startNewSubPath (at (-9.6, 7.6)); x_.lineTo (at (9.6, -7.6)); g.setColour (ink.a); g.strokePath (q, juce::PathStrokeType ((float) (1.7 * s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (dark); g.strokePath (x_, juce::PathStrokeType ((float) (5 * s))); g.setColour (ink.a); g.strokePath (x_, juce::PathStrokeType ((float) (1.7 * s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); return; }
            case 5: bar (q, -9.4, 6); bar (q, -6, 7.6); for (d x : { -2.6, .6, 3.8 }) bar (q, x - .6, .05); bar (q, 6.4, 7.6); bar (q, 9.8, 6); break; default: for (int i = 0; i < 6; ++i) bar (q, -9 + 3.6 * i, k == 6 ? .4 + 1.6 * i : 8.4 - 1.6 * i); break;
        }
    }
    const juce::PathStrokeType pen ((float) (th * s * (set == 4 ? 1.06 : 1)), juce::PathStrokeType::curved, juce::PathStrokeType::rounded); g.setColour (ink.a); g.fillPath (f); g.strokePath (q, pen); if (set == 6 && k == 2) { juce::Path a1; arrow (a1, 0, -2.2, 5.6); g.setColour (dark); g.strokePath (a1, juce::PathStrokeType ((float) (1.8 * s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    if (set == 7 && k == 3) v12::word (g, juce::String::fromUTF8 ("\xc3\x97" "2"), R ((float) (40 * s), (float) (24 * s)).withCentre (at (0, -.4)), v12::bf (17 * s, true), ink.a, v12::M); g.setColour (set == 8 || set == 9 || set == 10 ? ink.b : ink.a); g.fillPath (f2); g.strokePath (q2, pen);
}
// ---- the ten sets side by side, the mouse goes over all eight ----
constexpr d setSecs = 6.0;
void setTile (Graphics& g, R b, int set, d t)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const float w = (b.getWidth() - 20) / 8; const d per = .70, s = set == 5 ? 1.75 : 1.55;
    for (int i = 0; i < 8; ++i)
    {
        const d in = .15 + per * i, on = sm (cl ((t - in) / .14)) * (1 - sm (cl ((t - in - per) / .16))); const P c (b.getX() + 10 + w * ((float) i + .5f), b.getY() + 46); const juce::Colour tint = v12::lit (v12::cA);
        icon (g, set, i, c, s * (1 + .10 * on), { v12::W (.78 + .22 * on), set >= 8 ? tint : v12::W (.78 + .22 * on) }, set == 10 && on > .01 ? cl ((t - in - .10) / .42) : 1); v12::word (g, words[i], R (w + 10, 18).withCentre ({ c.x, b.getBottom() - 21 }), v12::bf (12), v12::W (.48 + .50 * on), v12::M);
    }
    const d x = b.getX() + 10 + w * cl ((t - .15) / per + .0, 0, 7.6) + 12; v12::cursor (g, x, b.getY() + 62, 1);
}
// ---- the words, or the signs, over a selection ----
struct Visit { int i; d a, b; }; const Visit visits[] { { 3, 1.90, 2.85 }, { 5, 3.10, 3.95 }, { 6, 4.15, 5.05 } }; constexpr d click = 4.65, placeSecs = 6.0;
struct Place { const char* name; int set; int place; int light; };
// place: 1 along the top over the selection, 2 along the bottom, 3 in the middle of the selection, 4 two columns beside it, 5 always at the top left, 6 always at the top right in two rows, 7 where the mouse let go, 8 half on the left edge, half on the right, 9 two rows in the middle, 10 above the selection, outside the wave
// light: 0 the word is lit where the mouse is, 1 near the mouse brighter, 2 fills with colour from below, 3 a light runs along all of them, 4 the rest goes dark, 5 a line runs to it
const Place wordsAt[] { { "Along the bottom", 0, 2, 0 }, { "In the middle of the selection, two rows", 0, 9, 0 }, { "Always at the top left", 0, 5, 0 }, { "Two columns beside the selection", 0, 4, 0 }, { "Always at the top right, two rows", 0, 6, 0 } };
const Place signsAt[] { { "Clear signs along the top, a light runs along them", 1, 1, 3 }, { "Small waves along the bottom, near the mouse brighter", 8, 2, 1 }, { "Clear signs in the middle of the selection, they fill with colour", 9, 3, 2 }, { "Clear signs beside the selection, the rest goes dark", 1, 4, 4 }, { "Small waves above the wave, a line runs to them", 8, 10, 5 },
    { "Clear signs where the mouse lets go", 9, 7, 1 }, { "Filled signs, half on each edge of the selection", 6, 8, 2 }, { "Small waves that do it, along the top", 10, 1, 4 }, { "Thin signs always at the top left, a line runs to them", 5, 5, 5 }, { "Small waves that do it, in the middle, two rows", 10, 9, 3 } };
void placeTile (Graphics& g, R b, const Place& P_, d t)
{
    const juce::Colour red = v12::cA, tint = v12::lit (v12::cC); const bool signs = P_.set > 0; const float head = P_.place == 10 ? 44.0f : 0.0f; const R w0 = b.withTrimmedTop (head); const float mid = w0.getCentreY(), amp = w0.getHeight() * .45f; const d s0 = b.getX() + b.getWidth() * (P_.place == 4 || P_.place == 7 ? .16 : P_.place >= 5 && P_.place <= 6 ? .36 : .28), s1 = s0 + (P_.place == 8 ? 330 : P_.place == 3 || P_.place == 9 ? 400 : 250) * ease ((t - .45) / .70); const d on = sm (cl ((t - 1.10) / .22)), out = sm (cl ((t - 5.35) / .25)), a = on * (1 - out); const bool sel = t > .45 && t < 5.5;
    juce::Graphics::ScopedSaveState keep (g); { juce::Path clip; clip.addRoundedRectangle (b, 10); g.reduceClipRegion (clip); } g.setColour (dark); g.fillRect (b);
    auto y = [&] (d x) { const d u = (x - b.getX()) / b.getWidth(), p1 = TAU * (8.2 * u + .28 * exp (-u * 9)); return mid - amp * (float) cl (1.5 * exp (-.55 * u) * sin (p1), -1, 1); };
    auto wave = [&] (d al) { juce::Path q, e; q.startNewSubPath (b.getX(), mid); for (float x = b.getX(); x <= b.getRight(); x += 1.0f) { q.lineTo (x, y (x)); juce::approximatelyEqual (x, b.getX()) ? e.startNewSubPath (x, y (x)) : e.lineTo (x, y (x)); } q.lineTo (b.getRight(), mid); q.closeSubPath(); g.setColour (red.withAlpha ((float) (.13 * al))); g.fillPath (q); g.setColour (red.withAlpha ((float) (.62 * al))); g.strokePath (e, juce::PathStrokeType (1.3f)); g.fillRect (b.getX(), mid - .5f, b.getWidth(), 1.0f); };
    // where they stand
    const auto f = v12::bf (15, true); float w[8], all = 0; const float gap = signs ? 0.0f : 26.0f, cell = 52; for (int i = 0; i < 8; ++i) { w[i] = signs ? cell : v12::wordW (words[i], f); all += w[i] + (i ? gap : 0); } R at[8]; const float mx_ = (float) ((s0 + s1) / 2), h = signs ? 38.0f : 24.0f;
    auto row = [&] (int from, int to, float x, float yy) { for (int i = from; i < to; ++i) { at[i] = R (x, yy - h / 2, w[i] + (signs ? 0 : 4), h); x += w[i] + gap; } }; auto wide = [&] (int from, int to) { float s = 0; for (int i = from; i < to; ++i) s += w[i] + (i > from ? gap : 0); return s; }; auto centred = [&] (float cx, float ww) { return juce::jlimit (b.getX() + 20, b.getRight() - 20 - ww, cx - ww / 2); };
    switch (P_.place)
    {
        case 1: row (0, 8, centred (mx_, all), b.getY() + 32); break; case 2: row (0, 8, centred (mx_, all), b.getBottom() - 30); break; case 3: row (0, 8, centred (mx_, all), mid); break; case 5: row (0, 8, b.getX() + 22, b.getY() + 30); break; case 10: row (0, 8, centred (mx_, all), b.getY() + 23); break;
        case 4: for (int i = 0; i < 8; ++i) at[i] = R ((float) s1 + 26 + (float) (i % 2) * (signs ? 64.0f : 104.0f), b.getY() + 24 + (float) (i / 2) * 42.0f, signs ? cell : w[i] + 4, h); break;
        case 6: { const float x0 = b.getRight() - 24 - juce::jmax (wide (0, 4), wide (4, 8)); row (0, 4, x0, b.getY() + 30); row (4, 8, x0, b.getY() + 62); break; }
        case 7: row (0, 8, juce::jlimit (b.getX() + 20, b.getRight() - 20 - all, (float) s1 + 14), mid + 34); break;
        case 8: for (int i = 0; i < 8; ++i) at[i] = R (i < 4 ? (float) s0 - 54 : (float) s1 + 8, b.getY() + 20 + (float) (i % 4) * 44.0f, cell, h); break;
        default: row (0, 4, centred (mx_, wide (0, 4)), mid - (signs ? 24.0f : 18.0f)); row (4, 8, centred (mx_, wide (4, 8)), mid + (signs ? 24.0f : 18.0f)); break;
    }
    // the wave steps back behind them, like 401
    wave (1 - .42 * a); if (sel) { const d fade = 1 - out; { juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (R ((float) s0, w0.getY(), (float) (s1 - s0), w0.getHeight()).toNearestInt()); wave (P_.place == 3 || P_.place == 9 ? .10 * a : .55 * a); } g.setColour (juce::Colours::white.withAlpha ((float) ((P_.place == 3 || P_.place == 9 ? .05 : .10) * fade))); g.fillRect ((float) s0, w0.getY(), (float) (s1 - s0), w0.getHeight()); g.setColour (juce::Colours::white.withAlpha ((float) (.95 * fade))); g.fillRect ((float) s0 - 1, w0.getY(), 2.0f, w0.getHeight()); g.fillRect ((float) s1 - 1, w0.getY(), 2.0f, w0.getHeight()); }
    {
        R z = at[0]; for (auto& q : at) z = z.getUnion (q); auto down = [&] (float y0, float y1, d al0, d al1) { g.setGradientFill (juce::ColourGradient (dark.withAlpha ((float) (al0 * a)), 0, y0, dark.withAlpha ((float) (al1 * a)), 0, y1, false)); g.fillRect (R (b.getX(), juce::jmin (y0, y1), b.getWidth(), std::abs (y1 - y0))); }; const int p1 = P_.place;
        if (p1 == 1 || p1 == 5) { g.setColour (dark.withAlpha ((float) (.90 * a))); g.fillRect (b.withBottom (z.getCentreY() + 6)); down (z.getCentreY() + 6, z.getBottom() + 34, .90, 0); }
        if (p1 == 2) { g.setColour (dark.withAlpha ((float) (.90 * a))); g.fillRect (b.withTop (z.getCentreY() - 6)); down (z.getCentreY() - 6, z.getY() - 34, .90, 0); }
        if (p1 == 4 || p1 == 6 || p1 == 7) { const float x0 = p1 == 6 ? z.getX() - 90 : (float) s1 + 1, x1 = p1 == 6 ? z.getX() + 10 : (float) s1 + 26; g.setGradientFill (juce::ColourGradient (dark.withAlpha (0.0f), x0, 0, dark.withAlpha ((float) (.80 * a)), x1, 0, false)); g.fillRect (b.withLeft (x0)); }
        if (p1 == 8) { g.setColour (dark.withAlpha ((float) (.80 * a))); g.fillRect (b.withRight ((float) s0 - 1)); g.fillRect (b.withLeft ((float) s1 + 1)); }
    }
    auto hov = [&] (int i) { d v = 0; for (auto& q : visits) if (q.i == i) v = mx (v, sm (cl ((t - q.a) / .18)) * (1 - sm (cl ((t - q.b) / .18)))); return v; }; auto since = [&] (int i) { for (auto& q : visits) if (q.i == i) return t - q.a; return -1.0; }; const d any = mx (hov (3), mx (hov (5), hov (6)));
    // the mouse
    d cx = s0, cy = mid + 26; { auto go = [&] (d a0, d b0, d x, d yy_) { const d v = sm (cl ((t - a0) / (b0 - a0))); cx = mix (cx, x, v); cy = mix (cy, yy_, v); }; cx = t > .45 ? s1 : mix (s0 - 60, s0, sm (t / .4)); for (auto& q : visits) go (q.a - (q.i == 3 ? .50 : .28), q.a + .02, at[q.i].getCentreX() + 5, at[q.i].getCentreY() + 8); go (5.05, 5.6, b.getCentreX() + 250, mid + 60); }
    if (P_.light == 5 && a > .01) { d x = at[0].getX(), ww = 0; const d v1 = sm (cl ((t - 1.75) / .25)), v2 = sm (cl ((t - 2.9) / .25)), v3 = sm (cl ((t - 3.98) / .25)); auto X = [&] (int i) { return (d) at[i].getCentreX(); }; x = mix (mix (mix (X (0), X (3), v1), X (5), v2), X (6), v3); ww = 26 * v1 * (1 - sm (cl ((t - 5.05) / .2))); g.setColour (tint.withAlpha ((float) a)); g.fillRoundedRectangle ((float) (x - ww / 2), at[0].getBottom() - 1, (float) ww, 2.0f, 1.0f); }
    for (int i = 0; i < 8; ++i)
    {
        const d late = sm (cl ((t - 1.10 - .03 * i) / .20)) * (1 - out); if (late < .01) continue; const auto r = at[i].translated (0, (float) (5 * (1 - late))); const d o = hov (i), pc = i == 6 && t > click ? exp (-(t - click) / .40) : 0; const bool off = i == 2;   // (nothing to paste yet)
        if (! signs) { const int side = r.getCentreX() < b.getCentreX() ? -1 : 1; ss::ui::drawLitWordAt (g, r, words[i], f, v12::L, juce::Colours::white.withAlpha ((float) (late * (off ? .34 : .82))), tint.withAlpha ((float) late), side, (float) o, since (i), i == 6 && t >= click ? t - click : 99.0); continue; }
        d al = off ? .32 : .76; const P c = r.getCentre(); if (P_.light == 1) al *= .62 + .72 * exp (-pow (hypot (cx - c.x, cy - c.y) / 74, 2)) * a; if (P_.light == 4) al *= 1 - .52 * any * (1 - o); al = mn (1, al + .24 * o); d sweep = 0; if (P_.light == 3) { const d u = fr ((t - 1.2) / 2.2) * 1.5 - .25; sweep = .75 * gau (i / 7.0 - u, .16); al = mn (1, al + .30 * sweep); }
        juce::Colour ink = juce::Colours::white.withAlpha ((float) (late * al)); if (P_.light == 3) ink = ink.interpolatedWith (tint.withAlpha ((float) (late * al)), (float) (.9 * sweep)); ink = ink.interpolatedWith (tint.withAlpha ((float) late), (float) pc); const juce::Colour second = v12::lit (red).withAlpha ((float) (late * mn (1, al + .15))).interpolatedWith (tint.withAlpha ((float) late), (float) pc);
        const d size = (P_.set == 5 ? 1.42 : 1.28) * (1 + .13 * o), act = P_.set == 10 && o > .01 ? cl ((since (i) - .05) / .45) : 1; icon (g, P_.set, i, c, size, { ink, second }, act);
        if (P_.light == 2 && o > .01) { juce::Graphics::ScopedSaveState z (g); const float hh = 24.0f * (float) o * (float) size; g.reduceClipRegion (R (c.x - 24, c.y + 12 * (float) size - hh, 48, hh + 2).toNearestInt()); g.setColour (dark); g.fillRect (R (34, 34).withCentre (c)); icon (g, P_.set, i, c, size, { tint, juce::Colours::white }, act); }
        if (o > .02) { const float ww = v12::wordW (words[i], v12::bf (14, true)); const bool above = P_.place == 2; const bool sideways = P_.place == 4 || P_.place == 8; R z = R (ww + 18, 24).withCentre ({ c.x, above ? r.getY() - 13 : r.getBottom() + 13 }); if (sideways) z = R (ww + 18, 24).withCentre ({ P_.place == 8 && i < 4 ? r.getX() - ww / 2 - 8 : r.getRight() + ww / 2 + 8, c.y }); if (P_.place == 4 && i % 2 == 0) z = z.withCentre ({ r.getX() - ww / 2 - 6, c.y }); z = z.constrainedWithin (b.reduced (4)); g.setColour (dark.withAlpha ((float) (.86 * o))); g.fillRoundedRectangle (z, 8); v12::word (g, words[i], z, v12::bf (14, true), v12::W (.94 * o).interpolatedWith (tint, (float) pc), v12::M); }
    }
    v12::cursor (g, cx, cy, 1);
}
// ---- his pick 710, the name under every sign, lit like 401's words; the wave steps back like 401 ----
struct Menu { const char* name; int sound; bool purple; }; const Menu menus[] { { "On Sound A: the colored part takes Sound A's color", 0, false }, { "On Sound B: Sound B's color", 1, false }, { "On the combined sound: its color", 2, false }, { "Always purple, whatever the sound (here on Sound A)", 0, true } };
constexpr d menuSecs = 7.6; const Visit tour[] { { 0, 1.75, 2.45 }, { 3, 2.75, 3.55 }, { 4, 3.80, 4.50 }, { 5, 4.75, 5.45 }, { 6, 5.70, 6.60 } }; constexpr d press = 6.20;
void menuTile (Graphics& g, R b, const Menu& q, d t)
{
    const juce::Colour C_[] { v12::cA, v12::cB, v12::cC }, own = C_[q.sound], tint = v12::lit (q.purple ? v12::cC : own); const float mid = b.getCentreY(), amp = b.getHeight() * .45f; const d s0 = b.getX() + b.getWidth() * .30, s1 = s0 + 330 * ease ((t - .45) / .70), on = sm (cl ((t - 1.10) / .22)), out = sm (cl ((t - 6.95) / .25)), a = on * (1 - out); const bool sel = t > .45 && t < 7.15;
    juce::Graphics::ScopedSaveState keep (g); { juce::Path clip; clip.addRoundedRectangle (b, 10); g.reduceClipRegion (clip); } g.setColour (dark); g.fillRect (b);
    auto y = [&] (d x) { const d u = (x - b.getX()) / b.getWidth(), f = q.sound == 1 ? 5.2 : q.sound == 2 ? 6.6 : 8.2; return mid - amp * (float) cl (1.5 * exp (-.55 * u) * sin (TAU * (f * u + .28 * exp (-u * 9))), -1, 1); };
    auto wave = [&] (d al) { juce::Path z, e; z.startNewSubPath (b.getX(), mid); for (float x = b.getX(); x <= b.getRight(); x += 1.0f) { z.lineTo (x, y (x)); juce::approximatelyEqual (x, b.getX()) ? e.startNewSubPath (x, y (x)) : e.lineTo (x, y (x)); } z.lineTo (b.getRight(), mid); z.closeSubPath(); g.setColour (own.withAlpha ((float) (.13 * al))); g.fillPath (z); g.setColour (own.withAlpha ((float) (.62 * al))); g.strokePath (e, juce::PathStrokeType (1.3f)); g.fillRect (b.getX(), mid - .5f, b.getWidth(), 1.0f); };
    wave (1 - .42 * a); if (sel) { const d f = 1 - out; { juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (R ((float) s0, b.getY(), (float) (s1 - s0), b.getHeight()).toNearestInt()); wave (.55 * a); } g.setColour (juce::Colours::white.withAlpha ((float) (.10 * f))); g.fillRect ((float) s0, b.getY(), (float) (s1 - s0), b.getHeight()); g.setColour (juce::Colours::white.withAlpha ((float) (.95 * f))); g.fillRect ((float) s0 - 1, b.getY(), 2.0f, b.getHeight()); g.fillRect ((float) s1 - 1, b.getY(), 2.0f, b.getHeight()); }
    const float cell = 104, x0 = juce::jlimit (b.getX() + 18, b.getRight() - 18 - 8 * cell, (float) ((s0 + s1) / 2) - 4 * cell), iy = b.getY() + 36, wy = b.getY() + 78, solid = wy + 14; g.setColour (dark.withAlpha ((float) (.92 * a))); g.fillRect (b.withBottom (solid)); g.setGradientFill (juce::ColourGradient (dark.withAlpha ((float) (.92 * a)), 0, solid, dark.withAlpha (0.0f), 0, solid + 46, false)); g.fillRect (R (b.getX(), solid, b.getWidth(), 46));
    auto hov = [&] (int i) { d v = 0; for (auto& z : tour) if (z.i == i) v = mx (v, sm (cl ((t - z.a) / .18)) * (1 - sm (cl ((t - z.b) / .18)))); return v; }; auto since = [&] (int i) { for (auto& z : tour) if (z.i == i) return t - z.a; return -1.0; };
    for (int i = 0; i < 8; ++i)
    {
        const d late = sm (cl ((t - 1.10 - .03 * i) / .20)) * (1 - out); if (late < .01) continue; const P c (x0 + cell * ((float) i + .5f), iy + (float) (5 * (1 - late))); const d o = hov (i), pc = i == 6 && t >= press ? exp (-(t - press) / .40) : 0; const bool off = i == 2; const d al = late * (off ? .34 : .80 + .20 * o);
        icon (g, 10, i, c, 1.72 * (1 + .12 * o), { juce::Colours::white.withAlpha ((float) al).interpolatedWith (tint.withAlpha ((float) late), (float) pc), tint.withAlpha ((float) (late * (off ? .40 : .92 + .08 * o))) }, o > .01 && since (i) >= 0 && ! off ? cl ((since (i) - .05) / .45) : 1);
        ss::ui::drawLitWordAt (g, R (cell, 26).withCentre ({ c.x, wy }), words[i], v12::bf (18, true), v12::M, juce::Colours::white.withAlpha ((float) (late * (off ? .34 : .82))), tint.withAlpha ((float) late), c.x < b.getCentreX() ? -1 : 1, (float) o, since (i), i == 6 && t >= press ? t - press : 99.0);
    }
    d cx = t > .45 ? s1 : mix (s0 - 60, s0, sm (t / .4)), cy = mid + 40; auto go = [&] (d a0, d b0, d x, d yy) { const d v = sm (cl ((t - a0) / (b0 - a0))); cx = mix (cx, x, v); cy = mix (cy, yy, v); }; for (auto& z : tour) go (z.a - (z.i == 0 ? .55 : .28), z.a + .03, x0 + cell * (z.i + .5) + 17, iy + 6); go (6.7, 7.2, b.getCentreX() + 250, mid + 60); v12::cursor (g, cx, cy, 1);
}
// ---- 395 and 396 together: thin letters, the chosen one grows ----
struct Grow { const char* name; float small, big; }; const Grow grows[] { { "32, the chosen one grows to 40", 32, 40 }, { "32, the chosen one grows to 46", 32, 46 }, { "32, the chosen one grows to 52", 32, 52 }, { "36, the chosen one grows to 58", 36, 58 } };
void growTile (Graphics& g, R b, const Grow& z, d t)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const juce::Colour C_[] { v12::cA, v12::cB, v12::cC }; const char* n[] { "Sound A", "Sound B", "Stitch" }; const d in1 = .8, c1 = 1.8, in2 = 2.5, c2 = 3.4, back = 4.5; const int now_ = t < c1 ? 0 : t < c2 ? 1 : t < back ? 2 : 0; auto up = [] (d v) { v = cl (v); return v < 1 ? 1 - exp (-5.2 * v) * cos (4.4 * v) : 1.0; };   // (it swings in a little, it doesn't jump)
    float size[3]; d was[3]; for (int i = 0; i < 3; ++i) { was[i] = i == 0 ? (t < back ? 1 - up ((t - c1) / .42) : up ((t - back) / .42)) : i == 1 ? up ((t - c1) / .42) * (1 - up ((t - c2) / .42)) : up ((t - c2) / .42) * (1 - up ((t - back) / .42)); size[i] = mix (z.small, z.big, was[i]); }
    const float all = size[0] + size[1] + size[2], k = juce::jmin (1.10f, (b.getHeight() - 12) / all), textW = v12::wordW ("Sound B", v12::hf (z.big)); float yy = b.getCentreY() - all * k / 2, mid_[3];
    for (int i = 0; i < 3; ++i) { const float h = size[i] * k; mid_[i] = yy + h / 2; yy += h; }
    for (int i = 0; i < 3; ++i)
    {
        const d hov = i == 1 ? sm (cl ((t - in1) / .20)) * (1 - sm (cl ((t - 2.25) / .20))) : i == 2 ? sm (cl ((t - in2) / .20)) * (1 - sm (cl ((t - 4.1) / .20))) : 0, tc = i == 1 ? t - c1 : i == 2 ? t - c2 : -1; const auto rest = v12::W (.42).interpolatedWith (v12::lit (C_[i]), (float) cl (was[i]));
        ss::ui::drawLitWordAt (g, R (b.getX() + 24, mid_[i] - 30, 260, 60), n[i], v12::hf (size[i]), v12::L, rest, v12::lit (C_[i]), -1, (float) hov, t - (i == 1 ? in1 : in2), tc >= 0 ? tc : 99.0);
    }
    const float dx = b.getX() + 24 + textW * 1.05f + 20; g.setColour (v12::W (.08)); g.fillRect (dx, b.getY() + 22, 1.0f, b.getHeight() - 44); const char* sl[3][2] { { "Start", "Hit rise" }, { "Start", "Hit rise" }, { "Crossfade", "Low end" } }; const char* va[3][2] { { "22.7 ms", "1.0 ms" }, { "9.0 ms", "2.4 ms" }, { "4.0 ms", "70 / 30" } }; const float vv[3][2] { { .42f, .32f }, { .30f, .44f }, { .36f, .30f } };
    for (int i = 0; i < 2; ++i) { const float y = b.getCentreY() - 34 + i * 56, x = dx + 24, w = b.getRight() - 26 - x; v12::word (g, sl[now_][i], R (x, y - 14, w, 16), v12::bf (12.5), v12::W (.55)); v12::word (g, va[now_][i], R (x, y - 14, w, 16), v12::bf (12.5), v12::W (.85), v12::Rt); const R tr (x + 6, y + 12, w - 12, 4); ss::ui::drawFaderLine (g, tr, vv[now_][i], C_[now_], C_[now_], false, 0, 1); ss::ui::drawFaderCap (g, { tr.getX() + tr.getWidth() * vv[now_][i], tr.getCentreY() }, C_[now_], 1, 0); }
    d cx = b.getX() + 170, cy = b.getBottom() - 14; auto go = [&] (d a0, d b0, d x, d y) { const d v = sm (cl ((t - a0) / (b0 - a0))); cx = mix (cx, x, v); cy = mix (cy, y, v); }; go (.3, .8, b.getX() + 104, mid_[1] + 6); go (2.1, 2.5, b.getX() + 96, mid_[2] + 6); go (4.1, 4.5, b.getX() + 110, mid_[0] + 6); v12::cursor (g, cx, cy, 1);
}
}
int icons (const juce::File& out, const juce::StringArray& args)   // v15icons|sets, words or signs|film or a time|0 or 5, v15icons|menu or grow|film or a time
{
    if (args[1] == "menu" || args[1] == "grow")
    {
        const bool menu = args[1] == "menu", film = args[2] == "film"; const int delay = 4, cw = menu ? 920 : 560, ch = menu ? 214 : 146, rowH = ch + 38, W0 = cw + 28, H0 = 8 + 4 * rowH + 4, first = menu ? 781 : 791; const d secs = menu ? menuSecs : 5.4; Out o (out, menu ? "Cut Copy Paste menu 781 to 784" : "Sound A Sound B Stitch 791 to 794", W0, H0, delay, film); const int frames = film ? juce::roundToInt (secs * 100 / delay) : 1;
        for (int m = 0; m < frames; ++m) { const d t = film ? m * delay / 100.0 : args[2].getDoubleValue(); { Graphics g (o.im); g.fillAll (ground); for (int i = 0; i < 4; ++i) { const R b (14.0f, (float) (8 + i * rowH), (float) cw, (float) ch); if (menu) menuTile (g, b, menus[i], t); else growTile (g, b, grows[i], t); v12::word (g, juce::String (first + i), R (b.getX() + 4, b.getBottom() + 5, 44, 24), v12::bf (17, true), v12::W (.97)); v12::word (g, menu ? menus[i].name : grows[i].name, R (b.getX() + 46, b.getBottom() + 5, 600, 24), v12::bf (16), v12::W (.66)); } } o.add(); }
        return 0;
    }
    const bool sets = args[1] == "sets", ws = args[1] == "words", film = args[2] == "film"; const int from = args[3].getIntValue(), delay = 5, cw = sets ? 452 : 920, ch = sets ? 108 : 214, W0 = sets ? 2 * cw + 42 : cw + 28, rowH = ch + 38, H0 = 8 + 5 * rowH + 4, first = sets ? 701 : ws ? 721 : 711 + from; const d secs = sets ? setSecs : placeSecs;
    const juce::String name = sets ? juce::String ("New icons 701 to 710") : ws ? juce::String ("Words in other places 721 to 725") : "Icons light and place " + juce::String (first) + " to " + juce::String (first + 4); Out o (out, name, W0, H0, delay, film); const int frames = film ? (int) (secs * 100 / delay) : 1;
    for (int m = 0; m < frames; ++m)
    {
        const d t = film ? m * delay / 100.0 : args[2].getDoubleValue(); { Graphics g (o.im); g.fillAll (ground); for (int i = 0; i < (sets ? 10 : 5); ++i) { const R b (sets ? (float) (14 + (i % 2) * (cw + 14)) : 14.0f, (float) (8 + (sets ? i / 2 : i) * rowH), (float) cw, (float) ch); const char* nm = sets ? setNames[i] : ws ? wordsAt[i].name : signsAt[from + i].name; if (sets) setTile (g, b, i + 1, t); else placeTile (g, b, ws ? wordsAt[i] : signsAt[from + i], t);
            v12::word (g, juce::String (first + i), R (b.getX() + 4, b.getBottom() + 5, 44, 24), v12::bf (17, true), v12::W (.97)); v12::word (g, nm, R (b.getX() + 46, b.getBottom() + 5, 600, 24), v12::bf (16), v12::W (.66)); } } o.add();
    }
    return 0;
}
}
