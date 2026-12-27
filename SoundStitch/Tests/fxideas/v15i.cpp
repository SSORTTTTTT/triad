// V15 mockups, third round (26 Dec, 18:08): the title, the Stitch sign (the front and the back of a wave come together), what stands in the folder, how Save moves, how what is selected is read, the new logo in the header
#include "v15.h"
#include "v15pen.h"
#include "../../Source/WordLight.h"
#include "../../Source/NightIcons.h"
namespace v15
{
using juce::Graphics;
namespace
{
const juce::Colour ground (0xff050506), dark (0xff070708); const auto round_ = juce::PathStrokeType::rounded; const auto curved_ = juce::PathStrokeType::curved;
void stroke (Graphics& g, const juce::Path& p, d w, juce::Colour c) { g.setColour (c); g.strokePath (p, juce::PathStrokeType ((float) w, curved_, round_)); }
void line (Graphics& g, P a, P b, d w, juce::Colour c) { juce::Path p; p.startNewSubPath (a); p.lineTo (b); stroke (g, p, w, c); }
d hov (d t, d a, d b) { return sm (cl ((t - a) / .18)) * (1 - sm (cl ((t - b) / .2))); }
juce::Path through (std::vector<P> q) { juce::Path p; p.startNewSubPath (q[0]); for (size_t i = 0; i + 1 < q.size(); ++i) { const P a = i ? q[i - 1] : q[i], b = q[i], c = q[i + 1], e = i + 2 < q.size() ? q[i + 2] : c; p.cubicTo (b + (c - a) / 6.0f, c - (e - b) / 6.0f, c); } return p; }
// his logo (IMG_7963), drawn after his picture: three points, white and grey lines. Nothing moves in it
void mark (Graphics& g, R r, d thick = 1)
{
    const float s = juce::jmin (r.getWidth() / 372.0f, r.getHeight() / 358.0f); const auto m = juce::AffineTransform::translation (-267.0f, -331.0f).scaled (s).translated (r.getCentreX(), r.getCentreY()); const auto w = juce::Colour (0xfff2f2f2), q = juce::Colour (0xff9b9b9d); auto put = [&] (std::vector<P> z, juce::Colour c) { auto p = through (std::move (z)); p.applyTransform (m); stroke (g, p, 6.6 * thick * s, c); };
    put ({ { 274, 160 }, { 279, 190 }, { 290, 220 }, { 312, 246 }, { 345, 264 }, { 390, 271 }, { 446, 271 } }, q); put ({ { 312, 246 }, { 322, 290 }, { 340, 330 }, { 362, 365 }, { 398, 402 }, { 440, 431 } }, q); put ({ { 210, 246 }, { 206, 336 }, { 200, 426 } }, q); put ({ { 203, 350 }, { 270, 353 }, { 339, 350 } }, q);
    put ({ { 90, 239 }, { 118, 247 }, { 150, 250 }, { 185, 245 }, { 211, 234 }, { 240, 208 }, { 260, 183 }, { 274, 160 } }, w); put ({ { 93, 465 }, { 130, 447 }, { 165, 437 }, { 200, 434 }, { 232, 446 }, { 250, 472 }, { 259, 502 } }, w);
    const float D[3][3] { { 211, 246, 25 }, { 339, 349, 29.5f }, { 200, 426, 25 } }; for (auto& z : D) { P c (z[0], z[1]); m.transformPoint (c.x, c.y); g.setColour (w); g.fillEllipse (R (2 * z[2] * s, 2 * z[2] * s).withCentre (c)); }
}
// ---- the title: no grey box. The mouse comes, a click, he types ----
const char* const titleNames[] { "A line comes in under it", "A pen shows up", "The light runs through it", "Dots become a line", "Four corners close in", "The brackets open", "Large and thin", "Light runs along the line", "The letters rise", "A thin edge lights up" };
const char* const asks[] { "(your title here)", "Name this sound", "Untitled", "Give it a name", "Your title here", "title", "Your title", "Name it here", "Name your sound", "Sound name" };
constexpr d titleSecs = 7.0;
void titleTile (Graphics& g, R b, int k, d t)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const auto purple = v12::lit (v12::cC); const d in = .8, click = 2.3, o = hov (t, in, 4.6), typed0 = 2.75; const juce::String full = "Night 808"; const int n = juce::jlimit (0, full.length(), (int) floor ((t - typed0) / .13) + 1); const bool edit = t >= click && t < 5.0; const bool has = t >= typed0; const float size = k == 7 ? 32.0f : 25.0f; const auto f = k == 7 ? v12::hf (size) : v12::bf (size);
    const juce::String ask = asks[k - 1], shown = has ? full.substring (0, n) : edit ? juce::String() : ask; const float wAsk = v12::wordW (ask, f), wNow = has ? v12::wordW (shown, f) : edit ? 0.0f : wAsk, fw = 268, cy = b.getCentreY(), cx0 = b.getX() + 34 + fw / 2, half = juce::jmax (wNow, edit && ! has ? wAsk * .8f : 0.0f) / 2; const juce::Colour rest = has ? v12::W (.92) : v12::W (.40 + .30 * o);
    const float under = cy + size * .82f;
    switch (k)
    {
        case 1: { const float L = (float) ((has && ! edit ? 0 : 1) * (half + 10) * sm (cl ((t - in) / .40)) * (t > 4.6 && ! edit ? 1 - sm (cl ((t - 4.8) / .3)) : 1)); if (L > 1) line (g, { cx0 - L, under }, { cx0 + L, under }, 2, (edit ? purple : v12::W (.75)).withMultipliedAlpha ((float) mx (o, edit ? 1 : 0))); break; }
        case 2: { const d a = o; if (a > .01) { const P c (cx0 + half + 24 + (float) (8 * (1 - a)), cy - (float) (3 * sin (TAU * (t - in) * 1.1) * exp (-(t - in) * 1.2))); juce::Path q; q.startNewSubPath (c.x - 8, c.y + 8); q.lineTo (c.x - 6, c.y + 2); q.lineTo (c.x + 4, c.y - 8); q.lineTo (c.x + 8, c.y - 4); q.lineTo (c.x - 2, c.y + 6); q.closeSubPath(); stroke (g, q, 1.8, (edit ? purple : v12::W (.9)).withMultipliedAlpha ((float) a)); } break; }
        case 4: { const int m = 22; const float L = half + 12; const d q = sm (cl ((t - in) / .45)) * (t > 4.8 ? 1 - sm (cl ((t - 4.8) / .3)) : 1); for (int i = 0; i < m; ++i) { const float x = cx0 - L + 2 * L * ((float) i + .5f) / m, w = (float) mix (2.0, 2.0 * L / m + 1.5, q); g.setColour ((edit ? purple : v12::W (.30 + .5 * q))); g.fillRoundedRectangle (x - w / 2, under - 1, w, 2, 1); } break; }
        case 5: { const d q = sm (cl ((t - in) / .30)) * (t > 4.8 ? 1 - sm (cl ((t - 4.8) / .3)) : 1); const float L = half + 14 + (float) (10 * (1 - q)), hh = 21 + (float) (7 * (1 - q)); for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) { const P c (cx0 + sx * L, cy + sy * hh); juce::Path z; z.startNewSubPath (c.x - sx * 9, c.y); z.lineTo (c); z.lineTo (c.x, c.y - sy * 9); stroke (g, z, 2, (edit ? purple : v12::W (.85)).withMultipliedAlpha ((float) mx (.16, q))); } break; }
        case 6: { const d q = o * 1.0; const float L = half + 12 + (float) (9 * q + 2.5 * sin (TAU * 1.8 * mx (0, t - in)) * exp (-mx (0, t - in) * 3)); for (int s = -1; s <= 1; s += 2) v12::word (g, s < 0 ? "(" : ")", R (24, 40).withCentre ({ cx0 + s * L, cy - 1 }), v12::bf (size + 2), (edit ? purple : v12::W (.45 + .45 * q)), v12::M); break; }
        case 8: { const float L = half + 14; g.setColour (v12::W (.16)); g.fillRoundedRectangle (cx0 - L, under - 1, 2 * L, 2, 1); if (o > .02 || edit) for (int i = 0; i < 40; ++i) { const d u = (i + .5) / 40, v = gau (u - (fr ((t - in) / 1.4) * 1.6 - .3), .16) * mx (o, edit ? 1 : 0); if (v > .03) { g.setColour ((edit ? purple : juce::Colours::white).withAlpha ((float) v)); g.fillRect (cx0 - L + 2 * L * (float) i / 40, under - 1, 2 * L / 40 + .6f, 2.0f); } } break; }
        case 10: { const float L = half + 24; g.setColour (juce::Colour (0xff000000)); g.fillRoundedRectangle (cx0 - L, cy - 24, 2 * L, 48, 12); g.setColour ((edit ? purple : v12::W (.8)).withMultipliedAlpha ((float) (.14 + .70 * mx (o, edit ? 1 : 0)))); g.drawRoundedRectangle (cx0 - L, cy - 24, 2 * L, 48, 12, 1.5f); break; }
        default: break;
    }
    if (shown.isNotEmpty())
    {
        const R at (cx0 - fw / 2, cy - 24, fw, 48); if (k == 9) { float x = cx0 - wNow / 2; for (int i = 0; i < shown.length(); ++i) { const auto ch = shown.substring (i, i + 1); const float w = v12::wordW (shown.substring (0, i + 1), f) - v12::wordW (shown.substring (0, i), f); const d q = t - in - .045 * i, up = q > 0 && ! has ? 6 * exp (-pow ((q - .16) / .12, 2)) : 0; v12::word (g, ch, R (x - 6, cy - 24 - (float) up, w + 12, 48), f, rest.interpolatedWith (juce::Colours::white, (float) cl (up / 6)), v12::M); x += w; } }
        else ss::ui::drawLitWordAt (g, at, shown, f, v12::M, rest, purple, -1, (float) (has ? (t > 5.0 ? hov (t, 5.0, 5.2) * 0 : 0) : k == 3 || k == 7 || k == 2 ? o : .55 * o), mx (0, t - in), has && t > 5.0 ? t - 5.0 : 99);
    }
    if (edit && (fr (t * 1.6) < .62 || (t > typed0 && n < full.length()))) { const float x = cx0 + (has ? wNow / 2 + 3 : 0); g.setColour (purple); g.fillRoundedRectangle (x, cy - size * .52f, 2, size * 1.04f, 1); }
    ss::ui::drawLitWordAt (g, R (b.getRight() - 118, cy - 20, 90, 40), "Auto", v12::bf (22), v12::L, v12::W (.55), purple, 1, 0, 0, 99);
    d mx_ = b.getRight() - 60, my = b.getBottom() - 6; auto go = [&] (d a0, d x, d y) { const d v = sm (cl ((t - a0) / .45)); mx_ = mix (mx_, x, v); my = mix (my, y, v); }; go (.35, cx0 + 46, cy + 30); go (4.6, b.getRight() - 60, b.getBottom() - 6); v12::cursor (g, mx_, my, .9);
}
// ---- Stitch: the front of a wave and the back of one come together ----
const char* const stitchNames[] { "Front and back slide together", "The same, filled", "Bars from above and below", "They click into each other", "Two ends, one knot", "Sewn with three stitches", "A needle sews them", "Like two magnets", "One fades out, one fades in", "The seam lights up, then the color" };
constexpr d stitchSecs = 5.4;
d hitWave (d x) { const d e = x < 0 ? 1 - .10 * (x + 1) : .80 * exp (-1.35 * x); return x < 0 ? -e * sin (TAU * (1.95 * pow (x + 1, .80))) : -e * sin (TAU * 1.05 * x + TAU * 1.95); }   // -1 .. 0 the hit, 0 .. 1 what rings after it
void stitchSign (Graphics& g, P c, d s, int k, d t, juce::Colour a, juce::Colour b)   // t < 0: still. Half as wide as 2 x 30
{
    const d per = 2.4, q = t < 0 ? per : fr (t / per) * per, W = 29, H = 15; auto joined = [&] (d late = 0) { return t < 0 ? 1.0 : sm (cl ((q - .10 - late) / .55)) * (1 - sm (cl ((q - per + .30) / .30))); }; const d j = joined(), flash = t < 0 ? 0 : exp (-pow ((q - .68) / .16, 2)); auto at = [&] (d x, d y) { return pt (c.x + x * s, c.y + y * s); };
    auto half = [&] (int side, d dx, d dy, d al, d w = 3, bool fill = false, d cut = 0) { juce::Path p; const d x0 = side < 0 ? -1 : 0 + cut, x1 = side < 0 ? 0 - cut : 1; if (fill) p.startNewSubPath (at (x0 * W + dx, dy)); for (int i = 0; i <= 60; ++i) { const d x = mix (x0, x1, i / 60.0); const P z = at (x * W + dx, H * hitWave (x) + dy); i || fill ? p.lineTo (z) : p.startNewSubPath (z); } if (fill) { p.lineTo (at (x1 * W + dx, dy)); p.closeSubPath(); g.setColour ((side < 0 ? a : b).withMultipliedAlpha ((float) (.45 * al))); g.fillPath (p); } stroke (g, p, (fill ? 1.8 : w) * s, (side < 0 ? a : b).withMultipliedAlpha ((float) al)); };
    const d gap = 11 * (1 - j);
    switch (k)
    {
        case 1: half (-1, -gap, 0, .55 + .45 * j); half (1, gap, 0, .55 + .45 * j); if (flash > .02) { g.setColour (juce::Colours::white.withAlpha ((float) flash)); g.fillEllipse (R ((float) (7 * s), (float) (7 * s)).withCentre (at (0, H * hitWave (-.0001)))); } break;
        case 2: half (-1, -gap, 0, .6 + .4 * j, 3, true); half (1, gap, 0, .6 + .4 * j, 3, true); if (flash > .02) line (g, at (0, -H - 1), at (0, H + 1), 2.2 * s, juce::Colours::white.withAlpha ((float) (.85 * flash))); break;
        case 3: { const d A[] { .55, 1, .78, .9 }, B[] { .74, .52, .36, .22 }; for (int i = 0; i < 8; ++i) { const bool l = i < 4; const d v = l ? A[i] : B[i - 4], z = joined (.05 * (l ? 3 - i : i - 4)), x = -26 + 7.4 * i, off = (l ? -1 : 1) * 15 * (1 - z); g.setColour ((l ? a : b).withMultipliedAlpha ((float) (.25 + .75 * z))); const P z0 = at (x - 1.9, -H * v + off); g.fillRoundedRectangle (z0.x, z0.y, (float) (3.8 * s), (float) (2 * H * v * s), (float) (1.9 * s)); } break; }
        case 4: { for (int side = -1; side <= 1; side += 2) { const d dx = side * (gap * .8 + 1.4); juce::Path p; const d sx = side; p.startNewSubPath (at (sx * 28 + dx, -13)); p.lineTo (at (dx, -13)); p.lineTo (at (dx, -5)); p.cubicTo (at (dx + 9, -9), at (dx + 9, 9), at (dx, 5)); p.lineTo (at (dx, 13)); p.lineTo (at (sx * 28 + dx, 13)); p.closeSubPath(); const auto col_ = side < 0 ? a : b; g.setColour (col_.withMultipliedAlpha (.20f)); g.fillPath (p); stroke (g, p, 2 * s, col_); juce::Path w; for (int i = 0; i <= 30; ++i) { const d u = i / 30.0, x = side < 0 ? mix (-25, -4, u) : mix (11, 25, u); const P z = at (x + dx, (side < 0 ? 7.5 : 5 * exp (-u)) * sin (TAU * (side < 0 ? 2.4 : 1.2) * u)); i ? w.lineTo (z) : w.startNewSubPath (z); } stroke (g, w, 1.9 * s, col_); } break; }
        case 5: { const d y0 = H * hitWave (0); half (-1, -gap, 0, 1, 3, false, .12); half (1, gap, 0, 1, 3, false, .12); juce::Path r; r.addEllipse (R ((float) (9.5 * s * j), (float) (9.5 * s * j)).withCentre (at (0, y0 * .8))); stroke (g, r, 2.6 * s, juce::Colours::white.withAlpha ((float) (.92 * j))); break; }
        case 6: { half (-1, -2.5 - gap * .5, 0, .95); half (1, 2.5 + gap * .5, 0, .95); for (int i = 0; i < 3; ++i) { const d z = t < 0 ? 1 : sm (cl ((q - .45 - .22 * i) / .2)) * (1 - sm (cl ((q - per + .3) / .3))), y = -9 + 9 * i; if (z > .02) line (g, at (-5.5, y + 2), at (-5.5 + 11 * z, y + 2 - 4 * z), 2.4 * s, juce::Colours::white.withAlpha (.95f)); } break; }
        case 7: { half (-1, -2, 0, .95); half (1, 2, 0, .95); const d u = t < 0 ? 1 : cl ((q - .15) / 1.5); juce::Path th; auto f = [&] (d v) { return at (7 * sin (TAU * 2 * v), mix (-15, 15, v)); }; for (int i = 0; i <= 80; ++i) { const P z = f (u * i / 80.0); i ? th.lineTo (z) : th.startNewSubPath (z); } stroke (g, th, 1.7 * s, juce::Colours::white.withAlpha (.80f)); if (t >= 0 && u < 1) { const P e = f (u), e0 = f (mx (0, u - .05)); auto dv = e - e0; const float len = juce::jmax (.001f, dv.getDistanceFromOrigin()); dv = dv / len; line (g, e, e + dv * (float) (9 * s), 2.4 * s, juce::Colours::white); } break; }
        case 8: { const d z = t < 0 ? 0 : 12 * exp (-mx (0, q - .5) * 5.5) * abs (cos (TAU * 1.7 * mx (0, q - .5))) * (q < .5 ? 1 : 1) * (q > per - .3 ? 0 : 1) + (t >= 0 && q > per - .3 ? 12 * sm ((q - per + .3) / .3) : 0); half (-1, -z, 0, 1, 3.2); half (1, z, 0, 1, 3.2); break; }
        case 9: { const d z = t < 0 ? 0 : 4 * sin (TAU * t / 2.4); juce::Path p1, p2, w1, w2; p1.startNewSubPath (at (-29, 13)); p1.lineTo (at (-29, -13)); p1.lineTo (at (-6 + z, -13)); p1.quadraticTo (at (1 + z, -13), at (8 + z, 13)); p1.closeSubPath(); p2.startNewSubPath (at (29, 13)); p2.lineTo (at (29, -13)); p2.lineTo (at (6 + z, -13)); p2.quadraticTo (at (-1 + z, -13), at (-8 + z, 13)); p2.closeSubPath(); g.setColour (a.withMultipliedAlpha (.36f)); g.fillPath (p1); g.setColour (b.withMultipliedAlpha (.36f)); g.fillPath (p2); stroke (g, p1, 2 * s, a); stroke (g, p2, 2 * s, b); break; }
        default: { const d z = t < 0 ? 1 : cl ((q - .25) / .9) * (1 - sm (cl ((q - per + .3) / .3))); for (int side = -1; side <= 1; side += 2) { half (side, 0, 0, .0); juce::Path p; for (int i = 0; i < 50; ++i) { const d u0 = i / 50.0, u1 = (i + 1.05) / 50, x0 = side * u0, x1 = side * u1; const float on = (float) cl ((z * 1.25 - u0) * 6); line (g, at (x0 * W, H * hitWave (x0)), at (x1 * W, H * hitWave (x1)), 3 * s, juce::Colours::white.withAlpha (.55f).interpolatedWith (side < 0 ? a : b, on)); } } line (g, at (0, -H - 2), at (0, H + 2), 2.2 * s, juce::Colours::white.withAlpha ((float) (t < 0 ? .0 : exp (-pow ((q - .25) / .22, 2))))); break; }
    }
}
void stitchTile (Graphics& g, R b, int k, d t)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const auto A = v12::lit (v12::cA), B = v12::lit (v12::cB), purple = v12::lit (v12::cC); const d in = .7, click = 3.1, o = hov (t, in, stitchSecs - .5); const bool on = t >= click; const auto pale = juce::Colours::white; const float cy = b.getCentreY();
    auto show = [&] (d x, d s, d tt, d warm, juce::Colour text, bool word) { stitchSign (g, { (float) x, cy }, s, k, tt, pale.withAlpha (.72f).interpolatedWith (A, (float) (.35 + .65 * warm)), pale.withAlpha (.72f).interpolatedWith (B, (float) (.35 + .65 * warm))); if (word) ss::ui::drawLitWordAt (g, R ((float) (x + 53 * s), cy - 22, 120, 44), "Stitch", v12::bf (22), v12::L, text, purple, -1, (float) (on ? 0 : o), mx (0, t - in), on ? t - click : 99); };
    show (b.getX() + 62, 1.35, t < in ? -1 : t - in, mx (o, on ? 1 : 0), on ? purple : v12::W (.72), true); stitchSign (g, { b.getRight() - 78, cy }, .74, k, -1, A, B); v12::word (g, "in the window", R (b.getRight() - 128, b.getBottom() - 24, 100, 16), v12::bf (11), v12::W (.34), v12::M);
    d mx_ = b.getX() + 300, my = b.getBottom() - 8; auto go = [&] (d a0, d x, d y) { const d v = sm (cl ((t - a0) / .4)); mx_ = mix (mx_, x, v); my = mix (my, y, v); }; go (.3, b.getX() + 164, cy + 20); go (stitchSecs - .55, b.getX() + 300, b.getBottom() - 8); v12::cursor (g, mx_, my, .9);
}
// ---- the folder on a card: what stands in it ----
const char* const folderNames[] { "A plus", "An arrow into it", "A note", "Three bars", "A speaker", "One hit", "Swap", "A sheet comes out", "It opens, light in it", "Only the folder" };
constexpr d smallSecs = 3.4;
void folderSign (Graphics& g, P c, d s, int k, d t, juce::Colour ink)
{
    const d o = t < 0 ? 0 : sm (cl (t / .3)), T = t < 0 ? 0 : t; auto at = [&] (d x, d y) { return pt (c.x + x * s, c.y + y * s); }; auto ln = [&] (P a, P b, d w = 2) { line (g, at (a.x, a.y), at (b.x, b.y), w * s, ink); };
    const bool opens = k == 9 || k == 10 || k == 8; juce::Path back; back.startNewSubPath (at (13, 9)); back.lineTo (at (-13, 9)); back.quadraticTo (at (-15, 9), at (-15, 7)); back.lineTo (at (-15, -9)); back.quadraticTo (at (-15, -11), at (-13, -11)); back.lineTo (at (-5, -11)); back.lineTo (at (-2, -7.5)); back.lineTo (at (13, -7.5)); back.quadraticTo (at (15, -7.5), at (15, -5.5)); back.lineTo (at (15, 7)); back.quadraticTo (at (15, 9), at (13, 9));
    if (k == 8) { const d y = -4 - 9 * o; juce::Path q; q.addRoundedRectangle (R (at (-9, y), at (9, 7)), (float) (1.6 * s)); g.setColour (ink.withMultipliedAlpha (.9f)); { juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (R (at (-20, -30), at (20, -7.6 + 4 * o)).toNearestInt()); stroke (g, q, 1.8 * s, ink); line (g, at (-5, y + 3.4), at (5, y + 3.4), 1.6 * s, ink.withMultipliedAlpha (.7f)); } }
    if (k == 9 && o > .01) { juce::Graphics::ScopedSaveState z (g); g.setGradientFill (juce::ColourGradient (ink.withMultipliedAlpha ((float) (.75 * o)), at (0, 6), ink.withMultipliedAlpha (0.0f), at (0, -22), false)); juce::Path q; q.startNewSubPath (at (-12, 6)); q.lineTo (at (-15 - 3 * o, -20)); q.lineTo (at (15 + 3 * o, -20)); q.lineTo (at (12, 6)); q.closeSubPath(); g.fillPath (q); }
    stroke (g, back, 2 * s, ink); if (opens) { const d a = o * 5.5; juce::Path f; f.startNewSubPath (at (-15, 8.6)); f.lineTo (at (-12 + a * .6, -2.6 + a * .7)); f.lineTo (at (18.5 + a * .5, -2.6 + a * .7)); f.lineTo (at (15, 8.6)); f.closeSubPath(); g.setColour (dark); g.fillPath (f); stroke (g, f, 2 * s, ink); }
    switch (k)
    {
        case 1: { const d a = PI / 2 * o; for (int i = 0; i < 2; ++i) { const d b = a + i * PI / 2; ln (pt (-4.4 * cos (b), .9 - 4.4 * sin (b)), pt (4.4 * cos (b), .9 + 4.4 * sin (b)), 2.2); } break; }
        case 2: { const d y = t < 0 ? 0 : 3 * sin (TAU * T / .9) * o; ln (pt (0, -8 + y - 6), pt (0, 3.4 + y)); ln (pt (-4, -.4 + y), pt (0, 3.6 + y)); ln (pt (4, -.4 + y), pt (0, 3.6 + y)); break; }
        case 3: { const d y = -1.6 * abs (sin (TAU * T / 1.1)) * o; g.setColour (ink); g.fillEllipse (R ((float) (5.4 * s), (float) (4.2 * s)).withCentre (at (-2, 4.2 + y))); ln (pt (.4, 4 + y), pt (.4, -4.4 + y), 1.8); juce::Path q; q.startNewSubPath (at (.4, -4.4 + y)); q.quadraticTo (at (4.6, -3 + y), at (4.4, .8 + y)); stroke (g, q, 1.8 * s, ink); break; }
        case 4: for (int i = 0; i < 3; ++i) { const d h = (i == 1 ? 9.5 : 5.6) * (1 - .45 * o * (.5 + .5 * sin (TAU * T / (.55 + .12 * i) + i * 2))); g.setColour (ink); const P z = at (-6 + 4.8 * i, 5.4 - h); g.fillRoundedRectangle (z.x, z.y, (float) (2.6 * s), (float) (h * s), (float) (1.3 * s)); } break;
        case 5: { const d r = 4.8 + .9 * o * sin (TAU * T / .5) * exp (-fr (T / 1.0) * 2); juce::Path q; q.addEllipse (R ((float) (2 * r * s), (float) (2 * r * s)).withCentre (at (0, .8))); stroke (g, q, 1.8 * s, ink); g.setColour (ink); g.fillEllipse (R ((float) (3.4 * s), (float) (3.4 * s)).withCentre (at (0, .8))); break; }
        case 6: { juce::Path q; const d e = t < 0 ? 1 : cl (fr (T / 1.1) * 1.1 / .45); q.startNewSubPath (at (-8, .8)); for (int i = 0; i <= 30; ++i) { const d x = i / 30.0; q.lineTo (at (-8 + 16 * x, .8 - (x <= e ? 6.2 * exp (-3 * x) : 0))); } for (int i = 30; i >= 0; --i) { const d x = i / 30.0; q.lineTo (at (-8 + 16 * x, .8 + (x <= e ? 6.2 * exp (-3 * x) : 0))); } q.closeSubPath(); g.setColour (ink); g.fillPath (q); break; }
        case 7: { const d x = 1.8 * sin (TAU * T / 1.0) * o; ln (pt (-6 + x, -1.6), pt (6 + x, -1.6), 1.8); ln (pt (3 + x, -4.4), pt (6 + x, -1.6), 1.8); ln (pt (6 - x, 3.6), pt (-6 - x, 3.6), 1.8); ln (pt (-3 - x, 6.4), pt (-6 - x, 3.6), 1.8); break; }
        default: break;
    }
}
// ---- Save (891 to 896), the gear and the polarity as they will move ----
const char* const saveNames[] { "Slides down onto a line", "Its shutter opens", "Lines write themselves", "Drops into a tray", "A tick draws itself", "Fills with light" };
void saveSign (Graphics& g, P c, d s, int k, d t, juce::Colour ink)
{
    const d T = t < 0 ? 0 : t, q = t < 0 ? 99 : fr (T / 1.7) * 1.7; auto at = [&] (d x, d y) { return pt (c.x + x * s, c.y + y * s); }; d dy = 0; if (k == 1 && t >= 0) dy = q < .25 ? -5 * sm (q / .25) : -5 * (1 - sm (cl ((q - .30) / .18))); if (k == 4 && t >= 0) dy = q < .3 ? -8 * sm (q / .3) : -8 + 10 * sm (cl ((q - .34) / .20)) - 2 * sm (cl ((q - .6) / .2));
    juce::Path f; f.startNewSubPath (at (-10, -8 + dy)); f.quadraticTo (at (-10, -10 + dy), at (-8, -10 + dy)); f.lineTo (at (6, -10 + dy)); f.lineTo (at (10, -6 + dy)); f.lineTo (at (10, 8 + dy)); f.quadraticTo (at (10, 10 + dy), at (8, 10 + dy)); f.lineTo (at (-8, 10 + dy)); f.quadraticTo (at (-10, 10 + dy), at (-10, 8 + dy)); f.closeSubPath();
    if (k == 6 && t >= 0) { juce::Graphics::ScopedSaveState z (g); const d u = sm (cl (q / .7)) * (1 - sm (cl ((q - 1.35) / .3))); g.reduceClipRegion (R (at (-12, 10 - 20 * u), at (12, 12)).toNearestInt()); g.setColour (ink.withMultipliedAlpha (.40f)); g.fillPath (f); }
    stroke (g, f, 2 * s, ink); const d sh = k == 2 && t >= 0 ? 4 * sm (cl (q / .25)) * (1 - sm (cl ((q - .9) / .3))) : 0; juce::Path top; top.startNewSubPath (at (-5 + sh, -10 + dy)); top.lineTo (at (-5 + sh, -4.6 + dy)); top.lineTo (at (4 + sh, -4.6 + dy)); top.lineTo (at (4 + sh, -10 + dy)); stroke (g, top, 1.8 * s, ink);
    juce::Path low; low.startNewSubPath (at (-6, 10 + dy)); low.lineTo (at (-6, 2.4 + dy)); low.lineTo (at (6, 2.4 + dy)); low.lineTo (at (6, 10 + dy)); if (k != 5 || t < 0) stroke (g, low, 1.8 * s, ink); if (k == 3) for (int i = 0; i < 2; ++i) { const d u = t < 0 ? 0 : sm (cl ((q - .15 - .3 * i) / .3)) * (1 - sm (cl ((q - 1.35) / .25))); if (u > .02) line (g, at (-3.6, 5 + 2.8 * i), at (-3.6 + 7.2 * u, 5 + 2.8 * i), 1.5 * s, ink); }
    if (k == 5 && t >= 0) { const d u = sm (cl ((q - .1) / .5)); juce::Path z = through ({ at (-4.5, 3.6), at (-1.2, 6.6), at (5, 0) }); juce::Path zz; juce::Path r; r.startNewSubPath (at (-4.5, 3.4)); if (u < .35) r.lineTo (at (-4.5 + 3.3 * u / .35, 3.4 + 3.2 * u / .35)); else { r.lineTo (at (-1.2, 6.6)); const d v = (u - .35) / .65; r.lineTo (at (-1.2 + 6.2 * v, 6.6 - 7.2 * v)); } stroke (g, r, 2.2 * s, v12::lit (v12::cC)); juce::ignoreUnused (z, zz); }
    if (k == 1) { const d on = t < 0 ? .0 : exp (-pow ((q - .52) / .20, 2)); if (t >= 0) line (g, at (-12, 14.5), at (12, 14.5), 2 * s, ink.withMultipliedAlpha ((float) (.30 + .70 * on))); } if (k == 4 && t >= 0) { juce::Path z; z.startNewSubPath (at (-13.5, 8)); z.lineTo (at (-13.5, 14)); z.lineTo (at (13.5, 14)); z.lineTo (at (13.5, 8)); stroke (g, z, 2 * s, ink.withMultipliedAlpha (.75f)); }
}
void gearSign (Graphics& g, P c, d s, d t, juce::Colour ink)   // turns to the right a little, and stays there while the mouse is on it
{
    const d a = t < 0 ? 0 : PI / 4 * (1 - exp (-6.5 * t) * cos (7 * t)); juce::Path p; const int n = 8; for (int i = 0; i <= n * 12; ++i) { const d u = i / 12.0, f = fr (u), r = f < .16 || f > .84 ? 11 : f > .26 && f < .74 ? 8.2 : mix (11, 8.2, f < .5 ? (f - .16) / .10 : (.84 - f) / .10), th = a + TAU * u / n; const P z = pt (c.x + r * s * cos (th), c.y + r * s * sin (th)); i ? p.lineTo (z) : p.startNewSubPath (z); } p.closeSubPath(); stroke (g, p, 2 * s, ink); juce::Path h; h.addEllipse (R ((float) (7.6 * s), (float) (7.6 * s)).withCentre (c)); stroke (g, h, 2 * s, ink);
}
void polaritySign (Graphics& g, P c, d s, d t, juce::Colour ink)   // the wave swings over and back, the same movement as on a click
{
    const d q = t < 0 ? 0 : fr (t / 1.6) * 1.6, k = t < 0 ? 1 : cos (PI * (sm (cl (q / .45)) - sm (cl ((q - .85) / .45)))); for (int m = 0; m < 2; ++m) { juce::Path p; for (int i = 0; i <= 50; ++i) { const d x = i / 50.0; const P z = pt (c.x + (-14 + 28 * x) * s, c.y + (m ? 1 : -1) * k * 9 * s * sin (TAU * x)); i ? p.lineTo (z) : p.startNewSubPath (z); } stroke (g, p, 2.2 * s, ink.withMultipliedAlpha (m ? .32f : 1.0f)); }
}
void smallTile (Graphics& g, R b, int group, int k, d t)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const d in = .55, out = smallSecs - .45, o = hov (t, in, out); const auto ink = v12::W (.72 + .28 * o); const P c (b.getCentreX(), b.getCentreY() + (group == 0 ? 4.0f : 0.0f)); const d tt = t >= in && t < out ? t - in : -1, s = 1.9 * (1 + .06 * o); if (group == 0) folderSign (g, c, s, k, tt, ink); else if (k <= 6) saveSign (g, c, s, k, tt, ink); else if (k == 7) gearSign (g, c, s, tt, ink); else polaritySign (g, c, s, tt, ink);
    const d v = sm (cl ((t - .15) / .4)) * (1 - sm (cl ((t - out + .05) / .4))); v12::cursor (g, mix (b.getRight() - 24, c.x + 22, v), mix (b.getBottom() - 10, c.y + 26, v), .85);
}
// ---- what is selected, and the marks on a waveform ----
const char* const readNames[] { "Only the text, on the dark band", "The length between two arrows", "Four small columns", "The length large and thin", "A soft black field, larger letters" };
void readTile (Graphics& g, R b, int k)
{
    g.saveState(); { juce::Path q; q.addRoundedRectangle (b, 10); g.reduceClipRegion (q); } g.setColour (dark); g.fillRect (b); const auto A = v12::cA; const float mid = b.getY() + b.getHeight() * .42f, x0 = b.getX() + b.getWidth() * .34f, x1 = b.getX() + b.getWidth() * .74f; auto wave = [&] (R clip, d al) { juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (clip.toNearestInt()); juce::Path p; for (float x = b.getX(); x <= b.getRight(); x += 1) { const d u = (x - b.getX()) / b.getWidth(); const P e (x, mid - (float) (b.getHeight() * .36 * exp (-.6 * u) * sin (TAU * (6.4 * u + .3 * exp (-u * 8))))); x > b.getX() ? p.lineTo (e) : p.startNewSubPath (e); } stroke (g, p, 1.4, A.withAlpha ((float) (.65 * al))); p.lineTo (b.getRight(), mid); p.lineTo (b.getX(), mid); p.closeSubPath(); g.setColour (A.withAlpha ((float) (.14 * al))); g.fillPath (p); };
    wave (b, .55); g.setColour (v12::W (.10)); g.fillRect (R (x0, b.getY(), x1 - x0, b.getHeight())); wave (R (x0, b.getY(), x1 - x0, b.getHeight()), .8); const float top = b.getBottom() - 62; g.setGradientFill (juce::ColourGradient (dark.withAlpha (0.0f), 0, top - 26, dark.withAlpha (.95f), 0, top + 8, false)); g.fillRect (b.withTop (top - 26)); g.setColour (v12::W (.95)); g.fillRect (x0 - 1, b.getY(), 2.0f, b.getHeight()); g.fillRect (x1 - 1, b.getY(), 2.0f, b.getHeight());
    const float cx = (x0 + x1) / 2, y = b.getBottom() - 32; const auto red = v12::lit (A); const juce::String dash = juce::String::fromUTF8 (" \xe2\x80\x93 ");
    switch (k)
    {
        case 1: v12::word (g, "17.46 ms", R (240, 24).withCentre ({ cx, y - 8 }), v12::bf (19, true), v12::W (.96), v12::M); v12::word (g, "1140.4" + dash + "1157.8 ms    770 samples", R (400, 20).withCentre ({ cx, y + 14 }), v12::bf (14), v12::W (.62), v12::M); break;
        case 2: { const float w = v12::wordW ("17.46 ms", v12::bf (19, true)); v12::word (g, "17.46 ms", R (240, 24).withCentre ({ cx, y }), v12::bf (19, true), v12::W (.96), v12::M); for (int s = -1; s <= 1; s += 2) { const float a = cx + s * (w / 2 + 12), e = s < 0 ? x0 + 9 : x1 - 9; line (g, { a, y }, { e, y }, 1.8, red); line (g, { e, y }, { e - s * 6.0f, y - 5 }, 1.8, red); line (g, { e, y }, { e - s * 6.0f, y + 5 }, 1.8, red); } v12::word (g, "1140.4 ms", R (x0 - 128, y - 12, 116, 24), v12::bf (15), v12::W (.72), v12::Rt); v12::word (g, "1157.8 ms", R (x1 + 12, y - 12, 116, 24), v12::bf (15), v12::W (.72)); break; }
        case 3: { const char* h[] { "From", "To", "Length", "Samples" }; const char* v[] { "1140.4 ms", "1157.8 ms", "17.46 ms", "770" }; const float X[] { -126, -52, 22, 88 }; for (int i = 0; i < 4; ++i) { v12::word (g, h[i], R (cx + X[i], y - 20, 100, 18), v12::bf (13), v12::W (.50)); v12::word (g, v[i], R (cx + X[i], y - 2, 110, 24), v12::bf (14, true), i == 2 ? red : v12::W (.95)); } break; }
        case 4: { const float w = v12::wordW ("17.46 ms", v12::hf (34)); v12::word (g, "17.46 ms", R (cx - w / 2 - 70, y - 20, w + 10, 40), v12::hf (34), v12::W (.97)); v12::word (g, "1140.4" + dash + "1157.8 ms", R (cx + w / 2 - 56, y - 15, 180, 18), v12::bf (14), v12::W (.72)); v12::word (g, "770 samples", R (cx + w / 2 - 56, y + 3, 180, 18), v12::bf (14), v12::W (.50)); break; }
        default: { const R f (356, 38); const auto r = f.withCentre ({ cx, y }); g.setColour (juce::Colour (0xf4000000)); g.fillRoundedRectangle (r, 12); v12::word (g, "17.46 ms", r.withTrimmedLeft (18).withWidth (90), v12::bf (17, true), red); v12::word (g, "1140.4" + dash + "1157.8 ms", r.withTrimmedLeft (110).withWidth (150), v12::bf (15), v12::W (.90)); v12::word (g, "770 samples", r.withTrimmedLeft (244).withWidth (96), v12::bf (15), v12::W (.55), v12::Rt); break; }
    }
    // the marks: larger, bright enough on every ground
    { const float mx0 = b.getX() + 96; g.setColour (red); g.fillRect (mx0 - 1, b.getY(), 2.0f, b.getHeight()); const juce::String m = "Keep  61.7 ms"; const auto f = v12::bf (15, true); const float w = v12::wordW (m, f) + 18; g.setColour (juce::Colour (0xe6000000)); g.fillRoundedRectangle (mx0 + 8, b.getY() + 12, w, 25, 8); v12::word (g, m, R (mx0 + 17, b.getY() + 12, w, 25), f, red.brighter (.25f)); }
    g.restoreState();
}
// ---- the header with his logo ----
const char* const headNames[] { "The logo on the left, the two beams to the right of the name", "The same, the beams after the version", "The beams between Sound and Stitch", "Only the logo; the beams come out when the mouse is on the name" };
void headTile (Graphics& g, R b, int k, d t)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); const float cy = b.getCentreY(), s = 1.5f; mark (g, R (46 * s, 44 * s).withCentre ({ b.getX() + 56, cy }), 1.75); const auto f = v12::bf (22 * s, true); float x = b.getX() + 104; const d o = k == 4 ? hov (t, 1.0, 3.6) : 0; auto beams = [&] (float at, d al = 1) { juce::Graphics::ScopedSaveState z (g); if (al < .999) g.beginTransparencyLayer ((float) al); ss::ui::nightui::drawLogo (g, R (38 * s, 38 * s).withCentre ({ at + 19 * s, cy })); if (al < .999) g.endTransparencyLayer(); }; auto put = [&] (const juce::String& q, d al, float size = 22, bool bold = true) { const auto z = v12::bf (size * s, bold); const float w = v12::wordW (q, z); v12::word (g, q, R (x, cy - 24, w + 6, 48), z, v12::W (al)); x += w; };
    if (k == 3) { put ("Sound", .95); beams (x + 6); x += 38 * s + 10; put ("Stitch", .95); x += 16; put ("V15", .42, 12, false); }
    else { put ("Sound Stitch", .95); x += 14; if (k == 1) { beams (x); x += 38 * s + 14; put ("V15", .42, 12, false); } else if (k == 2) { put ("V15", .42, 12, false); x += 12; beams (x); } else { put ("V15", .42 * (1 - o), 12, false); if (o > .01) beams (x - 26 - (float) (16 * (1 - o)), o); } }
    if (k == 4) { const d v = sm (cl ((t - .5) / .5)) * (1 - sm (cl ((t - 3.5) / .5))); v12::cursor (g, mix (b.getRight() - 60, b.getX() + 230, v), mix (b.getBottom() - 12, cy + 14, v), 1); } juce::ignoreUnused (f);
}
}
void folderAgain (Graphics& g, P c, d s, int k, d t, juce::Colour q) { folderSign (g, c, s, k, t, q); }
void stitchAgain (Graphics& g, P c, d s, int k, d t, juce::Colour a, juce::Colour b) { stitchSign (g, c, s, k, t, a, b); }
void logoMark (Graphics& g, R r, d thick) { mark (g, r, thick); }
int places (const juce::File& out, const juce::StringArray& args)   // v15place|title, stitch, folder, save, read or head|film or a time
{
    const juce::String key = args[1]; const bool film = args[2] == "film"; const int which = key == "title" ? 0 : key == "stitch" ? 1 : key == "folder" ? 2 : key == "save" ? 3 : key == "read" ? 4 : 5; const int cols[] { 2, 2, 5, 4, 1, 1 }, count[] { 10, 10, 10, 8, 5, 4 }, tw[] { 466, 466, 184, 232, 700, 700 }, th[] { 98, 92, 104, 112, 178, 86 }, first[] { 861, 871, 881, 891, 901, 911 }; const d secs[] { titleSecs, stitchSecs, smallSecs, smallSecs, .1, 4.6 }; const char* const names[] { "Title", "Stitch icon", "Folder icon", "Save hover", "Selection text", "Header with the logo" };
    const int C = cols[which], N = count[which], cw = tw[which], ch = th[which], rowH = ch + 36, W0 = C * cw + (C + 1) * 14, H0 = 8 + ((N + C - 1) / C) * rowH + 2, delay = 4; const bool still = which == 4; Out o (out, juce::String (names[which]) + " " + juce::String (first[which]) + " to " + juce::String (first[which] + (which == 3 ? 5 : N - 1)), W0, H0, delay, film && ! still); const int frames = film && ! still ? juce::roundToInt (secs[which] * 100 / delay) : 1;
    for (int m = 0; m < frames; ++m)
    {
        const d t = film ? m * delay / 100.0 : args[2].getDoubleValue(); { Graphics g (o.im); g.fillAll (ground); for (int i = 0; i < N; ++i)
        {
            const R b ((float) (14 + (i % C) * (cw + 14)), (float) (8 + i / C * rowH), (float) cw, (float) ch); switch (which) { case 0: titleTile (g, b, i + 1, t); break; case 1: stitchTile (g, b, i + 1, t); break; case 2: smallTile (g, b, 0, i + 1, t); break; case 3: smallTile (g, b, 1, i + 1, t); break; case 4: readTile (g, b, i + 1); break; default: headTile (g, b, i + 1, t); break; }
            const juce::String nm = which == 0 ? titleNames[i] : which == 1 ? stitchNames[i] : which == 2 ? folderNames[i] : which == 3 ? (i < 6 ? saveNames[i] : i == 6 ? "Settings, turns right" : "Polarity, swings over") : which == 4 ? readNames[i] : headNames[i]; const bool no = which == 3 && i > 5; if (! no) v12::word (g, juce::String (first[which] + i), R (b.getX() + 2, b.getBottom() + 4, 40, 24), v12::bf (16, true), v12::W (.97)); v12::word (g, nm, R (b.getX() + (no ? 4.0f : 38.0f), b.getBottom() + 4, (float) cw - 34, 24), v12::bf (which == 2 || which == 3 ? 13.0f : 15.5f), v12::W (.62));
        } } o.add();
    }
    return 0;
}
}
