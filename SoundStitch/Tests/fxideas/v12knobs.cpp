// Mockups (25 Dec, 01:14): the knob again. The slit stays exactly as it is, the dots become one smooth line that fades round the value, the cap gets notches, depth and light
#include "v12.h"
#include "../../Source/Ui.h"
#include "../../Source/NightIcons.h"
namespace v12
{
namespace
{
const juce::Colour page { 0xff050506 }; const d A0 = PI * 1.25, A1 = PI * 2.75; const d LX = -.58, LY = -.81;     // the light comes from the upper left
P on (P c, d r, d a) { return pt (c.x + r * sin (a), c.y - r * cos (a)); } d ang (d f) { return A0 + (A1 - A0) * f; }
juce::Colour grey (d v) { v = cl (v, 0, 1); return juce::Colour ((juce::uint8) (255 * v), (juce::uint8) (255 * v), (juce::uint8) (juce::jmin (255.0, 255 * v * 1.05 + 1))); }
juce::Colour glowC (juce::Colour c, d v) { return v <= 1 ? page.interpolatedWith (c, (float) cl (v)) : c.interpolatedWith (juce::Colours::white, (float) cl (v - 1)); }
// ---- the ring: one line; how bright and how wide it is at every place
void ringLine (juce::Graphics& g, P c, d r, juce::Colour col, const std::function<d (d)>& level, const std::function<d (d)>& width, d f0 = 0, d f1 = 1)
{
    const int n = 150; for (int i = 0; i < n; ++i) { const d a = mix (f0, f1, i / (d) n), b = mix (f0, f1, (i + 1.15) / n), m = (a + b) / 2, l = level (m); if (l < .012) continue; const d wa = width (a) / 2, wb = width (juce::jmin (b, f1)) / 2; const d bb = juce::jmin (b, f1); juce::Path q; q.startNewSubPath (on (c, r - wa, ang (a))); q.lineTo (on (c, r + wa, ang (a))); q.lineTo (on (c, r + wb, ang (bb))); q.lineTo (on (c, r - wb, ang (bb))); q.closeSubPath(); g.setColour (glowC (col, l)); g.fillPath (q); }
    for (d e : { f0, f1 }) if (level (e) > .02) { g.setColour (glowC (col, level (e))); const float w = (float) width (e); g.fillEllipse (R (w, w).withCentre (on (c, r, ang (e)))); }
}
// soft light round the value, along the line
void halo (juce::Graphics& g, P c, d r, d v, juce::Colour col, d wide, d al, d sig) { const int n = 18; for (int k = 1; k <= n; ++k) { const d q = k / (d) n, s = sig * 1.9 * (1.02 - q * .98), w = wide * (.25 + 1.0 * q) * (1.15 - .15 * q); juce::Path p; p.addCentredArc (c.x, c.y, (float) r, (float) r, 0, (float) ang (cl (v - s)), (float) ang (cl (v + s) + .0005), true); g.setColour (col.withAlpha ((float) (al * 1.5 / n * (1.1 - .6 * q)))); g.strokePath (p, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
d bell (d f, d v, d s) { const d q = (f - v) / s; return exp (-q * q); }
void ring (juce::Graphics& g, int t, P c, d rr, d v, juce::Colour col, d hv)
{
    const d u = rr / 23, up = 1 + .25 * hv; auto w = [&] (d k) { return [=] (d) { return k * u; }; };
    if (t == 0) { halo (g, c, rr, v, col, 9 * u, .30 * up, .06); ringLine (g, c, rr, col, [=] (d f) { return f <= v ? .13 + up * exp (-(v - f) / .20) : juce::jmax (.11, 1.0 * exp (-(f - v) / .018)); }, w (2.0)); }
    if (t == 1) { halo (g, c, rr, v, col, 9 * u, .32 * up, .07); ringLine (g, c, rr, col, [=] (d f) { return .11 + 1.1 * up * bell (f, v, .115); }, w (2.0)); }
    if (t == 2) { halo (g, c, rr, v, col, 10 * u, .30 * up, .06); ringLine (g, c, rr, col, [=] (d f) { return .12 + 1.1 * up * bell (f, v, .12); }, [=] (d f) { return (1.1 + 3.1 * bell (f, v, .085)) * u; }); }
    if (t == 3) { halo (g, c, rr, v, col, 8 * u, .26 * up, .05); ringLine (g, c, rr, col, [=] (d f) { return f <= v ? .42 + .85 * up * bell (f, v, .10) : .10; }, w (2.2)); }
    if (t == 4) { halo (g, c, rr, v, col, 10 * u, .34 * up, .08); ringLine (g, c, rr, col, [=] (d f) { return 1.2 * up * bell (f, v, .13); }, [=] (d f) { return (1.0 + 1.5 * bell (f, v, .13)) * u; }); }
    if (t == 5) { ringLine (g, c, rr, juce::Colours::white, [] (d) { return .085; }, w (5.6)); ringLine (g, pt (c.x, c.y - .5 * u), rr, juce::Colours::white, [] (d) { return .0121; }, w (4.6)); halo (g, c, rr, v, col, 8 * u, .22 * up, .06); ringLine (g, c, rr, col, [=] (d f) { return 1.15 * up * bell (f, v, .12); }, w (2.3)); }
    if (t == 6) { halo (g, c, rr, v, col, 9 * u, .24 * up, .06); ringLine (g, c, rr - 1.6 * u, col, [=] (d f) { return f <= v ? .16 + up * exp (-(v - f) / .16) : .10; }, w (1.5)); ringLine (g, c, rr + 2.4 * u, col, [=] (d f) { return .06 + .55 * bell (f, v, .20); }, w (1.0)); }
    if (t == 7) { halo (g, c, rr, v, col, 9 * u, .30 * up, .05); ringLine (g, c, rr, juce::Colours::white, [] (d) { return .09; }, w (1.2)); ringLine (g, c, rr, col, [=] (d f) { const d q = abs (f - v); return q < .045 ? 1.15 * up : 1.15 * up * exp (-pow ((q - .045) / .035, 2)); }, w (3.0)); }
    if (t == 8) { halo (g, c, rr - 1 * u, v, col, 17 * u, .42 * up, .10); ringLine (g, c, rr, col, [=] (d f) { return .10 + 1.0 * up * bell (f, v, .09); }, w (1.4)); }
    if (t == 9) { const d r2 = rr * .80; halo (g, c, r2, v, col, 9 * u, .34 * up, .07); ringLine (g, c, r2, col, [=] (d f) { return .13 + 1.15 * up * bell (f, v, .12); }, w (1.9)); }
}
// ---- the cap ----
struct Edge { int n; d deep; int kind; };      // how many notches, how deep, what they look like
d outline (const Edge& e, d a) { const d q = fr (a * e.n / TAU); if (e.kind == 0) return 1; if (e.kind == 1) return 1 - e.deep * (.5 - .5 * cos (TAU * q)); if (e.kind == 2) { const d t = abs (q - .5) * 2; return 1 - e.deep * (t < .34 ? pow (cos (PI / 2 * t / .34), .7) : 0); } return 1 - e.deep * pow (abs (cos (PI * q)), 1.6); }
// lit walls round the edge: every little face as bright as it looks towards the light
void wall (juce::Graphics& g, P c, d r, d r0, const Edge& e, d turn, d base, d gain, d squash = 1, d drop = 0, d flare = 1)
{
    const int n = juce::jmax (180, e.n * 12); auto at = [&] (d a, d k, d y) { const d rr = r * outline (e, a - turn) * k; return pt (c.x + rr * sin (a), c.y - rr * cos (a) * squash + y); }; std::vector<std::pair<d, int>> o; for (int i = 0; i < n; ++i) o.push_back ({ -cos (TAU * (i + .5) / n), i }); if (drop > 0) std::sort (o.begin(), o.end());
    for (auto& w : o) { const int i = w.second; const d a = TAU * i / n, b = TAU * (i + 1.12) / n; const P p = at (a, 1, 0), q = at (b, 1, 0); d nx = -(q.y - p.y), ny = q.x - p.x; const d l = hypot (nx, ny) + 1e-9; nx /= -l; ny /= -l; const d mx_ = sin ((a + b) / 2), my = -cos ((a + b) / 2); if (nx * mx_ + ny * my < 0) { nx = -nx; ny = -ny; }
        const d li = juce::jmax (0.0, nx * LX + ny * LY), v = base + gain * pow (li, 1.3) + .05 * juce::jmax (0.0, nx * .7 + ny * .5); juce::Path f; if (drop > 0) { if (my < -.35) continue; const P p2 = at (a, flare, drop), q2 = at (b, flare, drop); f.startNewSubPath (p); f.lineTo (q); f.lineTo (q2); f.lineTo (p2); f.closeSubPath(); const d side = juce::jmax (0.0, nx * -.75 + ny * .25); juce::ColourGradient gr (grey (base + gain * side * 1.2), pt (c.x, p.y), grey (base * .35), pt (c.x, p2.y), false); g.setGradientFill (gr); g.fillPath (f); }
        else { f.startNewSubPath (p); f.lineTo (q); f.lineTo (pt (c.x + r0 * sin (b), c.y - r0 * cos (b) * squash)); f.lineTo (pt (c.x + r0 * sin (a), c.y - r0 * cos (a) * squash)); f.closeSubPath(); g.setColour (grey (v)); g.fillPath (f); } }
}
void face (juce::Graphics& g, P c, d r, d hi, d lo, d squash = 1, bool dish = false) { const R b ((float) (2 * r), (float) (2 * r * squash)); juce::ColourGradient q (grey (dish ? lo : hi), pt (c.x + r * LX, c.y + r * LY * squash), grey (dish ? hi : lo), pt (c.x - r * LX, c.y - r * LY * squash), false); g.setGradientFill (q); g.fillEllipse (b.withCentre (c)); }
void rim (juce::Graphics& g, P c, d r, d w, d amt, d squash = 1) { const int n = 120; for (int i = 0; i < n; ++i) { const d a = TAU * i / n, b = TAU * (i + 1.1) / n, m = (a + b) / 2, li = sin (m) * LX - cos (m) * LY, v = .10 + amt * pow (juce::jmax (0.0, li), 2.2) + amt * .45 * pow (juce::jmax (0.0, -li), 5); juce::Path f; f.startNewSubPath (pt (c.x + r * sin (a), c.y - r * cos (a) * squash)); f.lineTo (pt (c.x + r * sin (b), c.y - r * cos (b) * squash)); g.setColour (grey (v)); g.strokePath (f, juce::PathStrokeType ((float) w)); } }
void shadow (juce::Graphics& g, P c, d r, d dx, d dy, d al, d squash = 1) { for (int k = 7; k >= 0; --k) { const d q = 1 + .075 * k; g.setColour (juce::Colours::black.withAlpha ((float) (al * .20))); g.fillEllipse (R ((float) (2 * r * q), (float) (2 * r * q * squash)).withCentre (pt (c.x + dx, c.y + dy))); } }
void floor_ (juce::Graphics& g, P c, d r, d v) { juce::ColourGradient q (grey (v), pt (c.x - r * .15, c.y - r * .2), grey (.02).withAlpha (0.0f), pt (c.x - r * .15 + r, c.y - r * .2), true); g.setGradientFill (q); g.fillEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (pt (c.x - r * .15, c.y - r * .2))); }
// the slit: exactly the one in the plugin
void slit (juce::Graphics& g, P c, d rr, d v, juce::Colour col, d hv) { const d a = ang (v), bk = .62; const juce::Line<float> l (on (c, rr * bk * .2, a), on (c, rr * bk * .9, a)); g.setColour (col.withAlpha ((float) (.16 + .08 * hv))); g.drawLine (l, (float) (rr * .32)); g.setColour (col.withAlpha ((float) (.34 + .1 * hv))); g.drawLine (l, (float) (rr * .17)); g.setColour (col.brighter (.55f)); g.drawLine (l, (float) (rr * .075)); }
struct Look { const char* name; int cap, ring; };
const Look looks[] {
    { "Smooth cap, the light trails behind", 0, 0 }, { "Smooth cap, the light fades both ways", 0, 1 }, { "Fine teeth", 1, 1 }, { "Fine teeth, the line swells", 1, 2 }, { "Ten grooves", 2, 0 },
    { "Ten grooves, only the light", 2, 4 }, { "Soft waves round the edge", 3, 1 }, { "Soft waves, the line in a groove", 3, 5 }, { "Metal edge", 4, 1 }, { "Metal edge, filled up to the value", 4, 3 },
    { "A ribbed foot under a flat top", 5, 0 }, { "A ribbed foot, two lines", 5, 6 }, { "Turned metal", 6, 1 }, { "Turned metal, a short light", 6, 7 }, { "Seen a little from above", 7, 1 },
    { "From above, a long shadow", 8, 0 }, { "From above, metal edge", 9, 4 }, { "Fine teeth, light on the panel", 1, 8 }, { "Ten grooves, the line on its edge", 2, 9 }, { "From above, soft waves", 10, 2 } };
void drawIt (juce::Graphics& g, int k, P c, d rr, d v, juce::Colour col, d hv)
{
    rr *= 1 + .07 * hv; const auto& l = looks[k]; const d a = ang (v), Rc = rr * .64; const Edge teeth { 44, .085, 1 }, groove { 10, .15, 2 }, wave { 9, .12, 3 }, ribs { 26, .10, 2 }, none { 1, 0, 0 };
    if (l.cap >= 7)
    {   // from a little above: the wall under the top, a shadow on the panel
        const d sq = .93, h = rr * (l.cap == 8 ? .34 : .27), up = h * .55; floor_ (g, c, rr * 1.75, l.cap == 8 ? .115 : .085); ring (g, l.ring, c, rr, v, col, hv); const d sx = l.cap == 8 ? .75 : .35; for (int q = 0; q < (l.cap == 8 ? 6 : 3); ++q) shadow (g, c, Rc * (1 - .03 * q), rr * sx * q * .22, rr * (.12 + sx * q * .26), .34, .96);
        const Edge e = l.cap == 10 ? wave : ribs; const P t = pt (c.x, c.y - up); g.setColour (grey (.03)); g.fillEllipse (R ((float) (Rc * 2.16), (float) (Rc * 2.16 * sq)).withCentre (pt (t.x, t.y + h))); wall (g, t, Rc, Rc, e, a, .105, .30, sq, h, 1.08); { juce::Path p; for (int i = 0; i <= 360; ++i) { const d b = TAU * i / 360, r = Rc * outline (e, b - a); const P z = pt (t.x + r * sin (b), t.y - r * cos (b) * sq); i ? p.lineTo (z) : p.startNewSubPath (z); } p.closeSubPath(); g.setGradientFill (juce::ColourGradient (grey (.27), pt (t.x + Rc * LX, t.y + Rc * LY), grey (.085), pt (t.x - Rc * LX, t.y - Rc * LY), false)); g.fillPath (p); g.setColour (grey (.40).withAlpha (.35f)); g.strokePath (p, juce::PathStrokeType ((float) (rr * .02))); }
        if (l.cap == 9) { rim (g, t, Rc * .93, rr * .075, .75, sq); face (g, t, Rc * .88, .17, .07, sq); } juce::Graphics::ScopedSaveState z (g); g.addTransform (juce::AffineTransform::scale (1, (float) sq, t.x, t.y)); slit (g, t, rr, v, col, hv); return;
    }
    if (l.ring == 8) floor_ (g, c, rr * 1.6, .06); ring (g, l.ring, c, rr, v, col, hv); shadow (g, c, Rc, rr * .05, rr * .10, .5);
    if (l.cap == 0) { face (g, c, Rc, .34, .05); face (g, c, Rc * .95, .185, .075); }
    if (l.cap == 1) { wall (g, c, Rc * 1.04, Rc * .84, teeth, a, .055, .42); face (g, c, Rc * .87, .30, .05); face (g, c, Rc * .84, .17, .075); }
    if (l.cap == 2) { wall (g, c, Rc * 1.05, Rc * .80, groove, a, .06, .36); face (g, c, Rc * .84, .28, .05); face (g, c, Rc * .81, .165, .075); }
    if (l.cap == 3) { wall (g, c, Rc * 1.07, Rc * .84, wave, a, .06, .36); face (g, c, Rc * .87, .27, .05); face (g, c, Rc * .845, .17, .07); }
    if (l.cap == 4) { wall (g, c, Rc * 1.05, Rc * .90, ribs, a, .045, .30); rim (g, c, Rc * .885, rr * .055, .80); face (g, c, Rc * .84, .155, .065); }
    if (l.cap == 5) { wall (g, c, Rc * 1.12, Rc * .80, ribs, a, .045, .30); shadow (g, c, Rc * .80, rr * .02, rr * .05, .55); face (g, c, Rc * .82, .36, .06); face (g, c, Rc * .775, .19, .085); }
    if (l.cap == 6) { face (g, c, Rc * 1.03, .42, .05); face (g, c, Rc * .97, .10, .09); const int n = 200; for (int i = 0; i < n; ++i) { const d b = TAU * i / n, m = b * 2 + .95, s = .105 + .115 * pow (.5 + .5 * cos (m), 3) + .012 * hs (i); juce::Path f; f.addPieSegment (R ((float) (Rc * 1.92), (float) (Rc * 1.92)).withCentre (c), (float) b, (float) (b + TAU / n * 1.3), 0); g.setColour (grey (s)); g.fillPath (f); } }
    slit (g, c, rr, v, col, hv);
}
// the knob's slit, standing on a slider's cap
void slitBar (juce::Graphics& g, R r, juce::Colour c, d hv) { const juce::Line<float> l (r.getCentreX(), r.getY() + r.getHeight() * .16f, r.getCentreX(), r.getBottom() - r.getHeight() * .16f); g.setColour (c.withAlpha ((float) (.16 + .08 * hv))); g.drawLine (l, 6.6f); g.setColour (c.withAlpha ((float) (.34 + .1 * hv))); g.drawLine (l, 3.7f); g.setColour (c.brighter (.55f)); g.drawLine (l, 1.7f); }
// ---- the sliders with the same light ----
struct SLook { const char* name; int cap, line; };
const SLook sl[] { { "The cap you have, the light fades both ways", 0, 1 }, { "The cap you have, the light trails behind", 0, 0 }, { "Dark cap with the knob's slit", 1, 1 }, { "Dark and ribbed", 2, 1 }, { "Ribbed, the line swells", 2, 2 }, { "Ribbed, the light trails behind", 2, 0 }, { "Metal edge", 3, 1 }, { "Metal edge, the line in a groove", 3, 5 }, { "Seen from above, with a shadow", 4, 1 }, { "Ribbed, only the light", 2, 4 } };
void slider1 (juce::Graphics& g, int k, d x, d y, d w, d v, juce::Colour ca, juce::Colour cb, d hv)
{
    const auto& l = sl[k]; const auto at = [&] (d f) { return ca.interpolatedWith (cb, (float) cl (f)); }; const auto c = at (v); const bool two = ca != cb; const d up = 1 + .25 * hv; const d px = x + w * v;
    auto lev = [&] (d f) { const d q = (f - v) * w / 170; switch (l.line) { case 0: return two ? .16 + 1.1 * up * exp (-abs (q) / .16) : f <= v ? .15 + 1.1 * up * exp (q / .22) : .10 + up * exp (-q / .02); case 4: return 1.2 * up * bell (q, 0, .17) + (two ? .10 : .03); default: return .13 + 1.12 * up * bell (q, 0, .16); } }; auto wid = [&] (d f) { const d q = (f - v) * w / 170; return l.line == 2 ? 1.2 + 3.4 * bell (q, 0, .11) : l.line == 4 ? 1.1 + 1.6 * bell (q, 0, .15) : 2.2; };
    if (l.line == 5) { g.setColour (W (.075)); g.fillRoundedRectangle (R ((float) x - 3, (float) y - 3.2f, (float) w + 6, 6.4f), 3.2f); g.setColour (juce::Colour (0xff020203)); g.fillRoundedRectangle (R ((float) x - 2.4f, (float) y - 3.0f, (float) w + 4.8f, 5.2f), 2.6f); }
    for (int i = 1; i <= 16; ++i) { const d q = i / 16.0, sx = 34 * (1.05 - q) + 4, sy = 7.5 * (.25 + .75 * (1 - q)); g.setColour (c.withAlpha ((float) (.030 * up))); g.fillEllipse (R ((float) (2 * sx), (float) (2 * sy)).withCentre (pt (cl (px, x, x + w), y))); }
    const int n = (int) w; for (int i = 0; i < n; ++i) { const d f = (i + .5) / n, h = wid (f); g.setColour (glowC (at (f), lev (f))); g.fillRect (R ((float) (x + i), (float) (y - h / 2), 1.15f, (float) h)); } if (two) { g.setColour (W (.35)); g.fillRect (R ((float) (x + w / 2) - .5f, (float) y - 6, 1, 12)); }
    const d kk = 1 + .14 * hv; const float cw = (float) (13 * kk), ch = (float) (22 * kk); const R r = R (cw, ch).withCentre (pt (px, y)); for (int i = 5; i >= 0; --i) { g.setColour (juce::Colours::black.withAlpha (.13f)); g.fillRoundedRectangle (r.expanded ((float) i * .9f).translated (l.cap == 4 ? 2.5f : .8f, l.cap == 4 ? 4.0f : 1.8f), 3.5f); }
    if (l.cap == 0) { ss::ui::drawFaderCap (g, pt (px, y), two ? c.interpolatedWith (juce::Colours::white, .3f) : c, 1, (float) hv); return; }
    auto body = [&] (R b, d hi, d lo, float rad) { g.setGradientFill (juce::ColourGradient (grey (hi), b.getTopLeft(), grey (lo), b.getBottomRight(), false)); g.fillRoundedRectangle (b, rad); };
    if (l.cap == 4) { const float h = 5.0f * (float) kk; body (r.translated (0, h * .5f), .12, .03, 3.0f); for (int i = 0; i < 6; ++i) { g.setColour (grey (.18 - .02 * i)); g.fillRect (r.getX() + 1.6f + (float) i * (cw - 3.2f) / 5.3f, r.getBottom() - h * .5f, 1.0f, h * .9f); } const R t = r.translated (0, -h * .5f); body (t, .42, .08, 3.0f); body (t.reduced (.8f), .25, .085, 2.4f); slitBar (g, t, c, hv); return; }
    if (l.cap == 3) { body (r, .85, .16, 3.0f); body (r.reduced (1.2f), .19, .065, 2.2f); slitBar (g, r, c, hv); return; }
    body (r, .40, .06, 3.0f); body (r.reduced (.8f), .22, .08, 2.4f); if (l.cap == 2) for (int i = 0; i < 7; ++i) for (int e = -1; e <= 1; e += 2) { const float X = r.getX() + 1.6f + (float) i * (cw - 3.2f) / 6.4f; if (abs (X + .4f - (float) px) < 2.4f) continue; g.setColour (grey (.02)); g.fillRect (X, r.getY() + (e < 0 ? 1.2f : ch * .62f), .9f, ch * .32f); g.setColour (grey (.36).withAlpha (.7f)); g.fillRect (X + .9f, r.getY() + (e < 0 ? 1.2f : ch * .62f), .5f, ch * .32f); } slitBar (g, r, c, hv);
}
void cell (juce::Graphics& g, int k, d x, d y, const d* v, int hot)
{
    drawIt (g, k, pt (x + 118, y + 96), 54, v[0], cC, 0); const char* n[] { "Drive", "Tone", "Mix" }; for (int i = 0; i < 3; ++i) { const P c = pt (x + 40 + 78 * i, y + 236); const bool h = i == hot; const juce::String t = i == 1 ? (v[1] > .5 ? juce::String (.5 * pow (36.0, v[1]), 2) + " kHz" : juce::String (juce::roundToInt (500 * pow (36.0, v[1]))) + " Hz") : juce::String (juce::roundToInt (v[i] * 100)) + "%"; drawIt (g, k, c, 23, v[i], cC, h ? 1 : 0); word (g, n[i], R (90, 18).withCentre (pt (c.x, c.y - 46)), bf (h ? 13.5 : 12.5, h), W (h ? .95 : .6), M); word (g, t, R (90, 18).withCentre (pt (c.x, c.y + 46)), bf (13, true), h ? lit (cC) : W (.92), M); }
    word (g, juce::String (k + 1) + "   " + looks[k].name, R ((float) x, (float) y + 308, 240, 20), bf (12.5, true), W (.8), M);
}
}
int knobs20 (const juce::File& out, const juce::String& what)
{
    if (what == "knobs20-sliders")
    {
        const int W0 = 1240, H0 = 590; auto draw = [&] (juce::Graphics& g, const d* v, int hot) { for (int k = 0; k < 10; ++k) { const d x = 26 + 612 * (k % 2), y = 20 + 114 * (k / 2); word (g, juce::String (k + 1) + "   " + sl[k].name, R ((float) x, (float) y, 420, 20), bf (12.5, true), W (.55)); const char* n[] { "Crossfade", "Low end", "Output" }; const juce::String t[] { juce::String (13.4 * v[0], 1) + " ms", juce::String (100 - juce::roundToInt (v[1] * 100)) + " / " + juce::String (juce::roundToInt (v[1] * 100)), juce::String (-24 + 28 * v[2], 1) + " dB" }; for (int i = 0; i < 3; ++i) { const d X = x + 2 + 196 * i, Y = y + 74; const bool h = i == hot; const auto a = i == 1 ? cA : cC, b = i == 1 ? cB : cC; word (g, n[i], R ((float) X, (float) Y - 36, 100, 18), bf (12.5, h), W (h ? .95 : .55)); word (g, t[i], R ((float) X, (float) Y - 36, 166, 18), bf (12.5, true), h ? lit (a.interpolatedWith (b, (float) v[1])) : W (.92), Rt); slider1 (g, k, X + 6, Y, 154, v[i], a, b, h ? 1 : 0); } } };
        Frames f { out.getChildFile ("sliders") }; f.dir.deleteRecursively(); for (int i = 0; i < 114; ++i) { auto im = canvas (W0, H0, 1); juce::Graphics g (im); g.fillAll (page); d v[] { .34, .5, .80 }; int hot = -1; const d t = i / 12.5; auto go = [&] (int q, d a, d b, d from, d to) { if (t >= a && t < b) { hot = q; const d u = (t - a) / (b - a); v[q] = u < .4 ? mix (v[q], from, sm (u / .4)) : u < .78 ? mix (from, to, sm ((u - .4) / .38)) : mix (to, v[q], sm ((u - .78) / .22)); } }; go (0, .3, 2.9, 0, 1); go (1, 3.2, 5.9, 0, 1); go (2, 6.2, 8.8, .05, 1); draw (g, v, hot); f.add (im); }
        auto im = canvas (W0, H0, 2); juce::Graphics g (im); g.fillAll (page); g.addTransform (juce::AffineTransform::scale (2)); const d v[] { .34, .62, .80 }; draw (g, v, 0); savePng (im, out.getChildFile ("All 10 sliders.png")); return 0;
    }
    const int w = 1240, h = 346; auto vals = [] (int f, d* v, int& hot) { const d t = f / 12.5; v[0] = .66; v[1] = .55; v[2] = .72; hot = -1; auto go = [&] (int i, d a, d b, d from, d to) { if (t >= a && t < b) { hot = i; const d u = (t - a) / (b - a); v[i] = u < .45 ? mix (v[i], from, sm (u / .45)) : u < .8 ? mix (from, to, sm ((u - .45) / .35)) : mix (to, v[i], sm ((u - .8) / .2)); } }; go (0, .3, 4.0, .04, 1.0); go (1, 4.3, 6.4, .1, .9); go (2, 6.7, 8.8, .15, 1.0); };
    for (int s = 0; s < 4; ++s) { Frames f { out.getChildFile ("knobs" + juce::String (s + 1)) }; f.dir.deleteRecursively(); for (int i = 0; i < 114; ++i) { auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (page); d v[3]; int hot; vals (i, v, hot); for (int q = 0; q < 5; ++q) cell (g, s * 5 + q, 14 + 246 * q, 8, v, hot); f.add (im); } }
    auto im = canvas (w, h * 4, 2); juce::Graphics g (im); g.fillAll (page); g.addTransform (juce::AffineTransform::scale (2)); const d v[] { .66, .55, .72 }; for (int k = 0; k < 20; ++k) cell (g, k, 14 + 246 * (k % 5), 8 + h * (k / 5), v, 0); savePng (im, out.getChildFile ("All 20 knobs.png")); return 0;
}
}
