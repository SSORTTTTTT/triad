// V13, next round (25 Dec, 19:24): the pages before a sound is there (291 to 296 Stitch, Blend, Instrument; 297 to 299 FX), the presets' menu (300 to 303), the small hints (304 to 306)
#include "v12.h"
namespace v12
{
using namespace ss::ui;
void topArrow (juce::Graphics&, P at, int no, int kind, d hov, d th, d tc, d t); void topName (juce::Graphics&, P at, const juce::String&, const juce::String&, d t, d dir, int how);
namespace
{
const juce::Colour pageC (0xff050505), menuC (0xff131217); juce::Image emptyP, emptyFx, fullFx; Snd sA, sB;
d fade (d t, d a0, d b0) { return sm ((t - a0) / (b0 - a0)); } d easeO (d x) { x = cl (x); return 1 - pow (1 - x, 3); }
void piece (juce::Graphics& g, const juce::Image& im, R r, d al = 1) { juce::Graphics::ScopedSaveState k (g); g.reduceClipRegion (r.toNearestInt()); g.setOpacity ((float) al); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (im, R (0, 0, 1440, 1440.0f * im.getHeight() / im.getWidth())); g.setOpacity (1); }
void quiet (juce::Graphics& g, R r) { g.setColour (pageC); g.fillRect (r); }
void small (juce::Graphics& g, P at, int kind, d hov, d th, d t) { juce::Graphics::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::scale (.80f).translated (at)); topArrow (g, pt (0, 0), 271, kind, hov, th, 99, t); }
struct Bar { d hovL = 0, hovR = 0, t = 0; juce::String a0 = "Init", b0 = "Init"; d tn = 9; d dir = 1; d lit_ = 0; };
void header (juce::Graphics& g, const juce::Image& im, const Bar& b) { piece (g, im, R (0, 0, 1440, 58)); quiet (g, R (1012, 4, 334, 56)); small (g, pt (1036, 27), 2, 0, 0, b.t); small (g, pt (1076, 27), 3, 0, 0, b.t); topArrow (g, pt (1134, 24), 271, 0, b.hovL, b.t, 99, b.t); topArrow (g, pt (1308, 24), 271, 1, b.hovR, b.t, 99, b.t); topName (g, pt (1221, 21), b.a0, b.b0, b.tn, b.dir, 0); for (int i = 0; i < 5; ++i) { g.setColour (i ? W (.22) : lit (cC)); g.fillRoundedRectangle (R (i ? 3.6f : 7.0f, 3.8f).withCentre (pt (1221 + (i - 2) * 11, 45)), 1.9f); } }
d beat (d t, d every = 2.2) { return exp (-fr (t / every) * 3.4); }
d kickAt (d u) { return sin (TAU * (4.6 * u + 1.35 * (1 - exp (-u * 6)))) * exp (-u * 3.4) * (u < .01 ? u / .01 : 1); }
d bodyAt (d u, d ph) { return sin (TAU * (5.2 * u) + ph) * pow (1 - u, .7) * .8; }
d shape (int i, d u, d ph) { return i ? bodyAt (u, ph) : kickAt (u); }
void folder (juce::Graphics& g, d x, d y, d s, juce::Colour c, d t, d w = 1.6)
{
    juce::Path q; const d a0 = s, b0 = s * .74; q.startNewSubPath (pt (x - a0, y + b0)); q.lineTo (pt (x - a0, y - b0)); q.lineTo (pt (x - a0 * .25, y - b0)); q.lineTo (pt (x - a0 * .02, y - b0 * .68)); q.lineTo (pt (x + a0, y - b0 * .68)); q.lineTo (pt (x + a0, y + b0)); q.closeSubPath(); q = q.createPathWithRoundedCorners ((float) (s * .16)); g.setColour (c); g.strokePath (q, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path v; for (int i = 0; i <= 40; ++i) { const d u = i / 40.0; const auto z = pt (x + (u - .5) * a0 * 1.25, y + b0 * .20 - b0 * .34 * sin (TAU * 1.5 * u - t * 3) * sin (PI * u)); i ? v.lineTo (z) : v.startNewSubPath (z); } g.strokePath (v, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
template <class F> void glowField (juce::Graphics& g, R b, juce::Colour c, F f)   // soft light, worked out point by point
{
    const int nx = (int) (b.getWidth() / 4), ny = (int) (b.getHeight() / 4); juce::Image im (juce::Image::ARGB, nx, ny, true); { juce::Image::BitmapData dd (im, juce::Image::BitmapData::writeOnly); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) dd.setPixelColour (i, j, c.withAlpha ((float) cl (f ((d) i / (nx - 1), (d) j / (ny - 1))))); }
    juce::Graphics::ScopedSaveState k (g); juce::Path clip; clip.addRoundedRectangle (b, 14); g.reduceClipRegion (clip); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (im, b);
}
const char* recent[2][6] { { "Soft Kick 04", "Punch Short", "Knock 12", "Tight Rim", "Snare Crack", "Click Low" }, { "808 Long", "Round Sub", "Growl Bass", "Warm 808", "Pluck Low", "Deep Tail" } };
// what a waiting place looks like: k the look, i the sound, on how much it is awake (a sound held over it)
void waiting (juce::Graphics& g, int k, int i, R b, d t, d on, d al, bool words = true)
{
    const auto c = i ? cB : cA; const d bt = beat (t + i * .35), amp = mix (.30 + .55 * bt, 1.0 + .25 * bt, on), X0 = b.getX(), W1 = b.getWidth(), cy = b.getCentreY(); auto line = [&] (d y, d A0, d a1, d w, d ph, d x0, d x1) { juce::Path q; for (int e = 0; e <= 260; ++e) { const d u = e / 260.0; const auto z = pt (mix (x0, x1, u), y - A0 * shape (i, u, ph)); e ? q.lineTo (z) : q.startNewSubPath (z); } g.setColour (c.withAlpha ((float) cl (a1 * al))); g.strokePath (q, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    d wy = cy - 6; const auto name = juce::String ("Drop Sound ") + (i ? "B" : "A");
    if (k == 0) { wy = cy - 96; line (cy + 48, 74 * amp, mix (.62, 1, on), 2.0, -t * 2.2, X0 + 40, b.getRight() - 40); g.setColour (c.withAlpha ((float) (.16 * al))); g.fillRect (R (b.getX() + 40, (float) cy + 47.5f, b.getWidth() - 80, 1)); }
    if (k == 1) { wy = cy - 108; const d st = 14.5; const int nx = (int) ((W1 - 60) / st); for (int e = 0; e <= nx; ++e) for (int j = -7; j <= 7; ++j) { const d u = (d) e / nx, env = i ? pow (1 - u, .7) * (.62 + .38 * sin (u * 26 - t * 2.2)) : exp (-u * 3.0) * (.70 + .30 * sin (u * 40 * (1.3 - u))), h = cl ((env * amp * 7.6 - abs (j)) + .6), tw = .85 + .15 * sin (t * 3 + e * 1.7 + j * 2.3); g.setColour (c.withAlpha ((float) ((.10 + .82 * h * tw) * al))); const d r = 1.5 + 2.3 * h; g.fillEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (pt (X0 + 30 + e * st, cy + 52 + j * st * .92))); } }
    if (k == 2) { wy = cy - 104; for (int e = 8; e >= 0; --e) { const d scan = fr (t / 3.2) * 9, dd = [&] { d q = scan - e; return q < 0 ? q + 9 : q; }(), lt = mx (0, 1 - dd / 3.0); line (cy + 84 - e * 11.5, 40 * amp * (1 - .04 * e), (.16 + .68 * lt + .15 * on) * (1 - .05 * e), 1.4 + .9 * lt, -t * 1.4 + e * .5, X0 + 60 + e * 15, b.getRight() - 170 + e * 15); } }
    if (k == 3)   // the sounds used last, like a menu
    {
        wy = b.getY() + 52; for (int e = 0; e < 6; ++e) { const d y = b.getY() + 120 + e * 41, in = al * easeO (cl (al * 1.6 - e * .1)); const bool hot = on > .02 && false; const float xx = b.getX() + 178; juce::Path q; for (int m = 0; m <= 60; ++m) { const d u = m / 60.0; const auto z = pt (xx + 62 * u, y - 10 * shape (i, u, e * 1.3) * (.6 + .4 * hs (e + i * 7))); m ? q.lineTo (z) : q.startNewSubPath (z); } g.setColour (c.withAlpha ((float) (.75 * in))); g.strokePath (q, juce::PathStrokeType (1.3f)); word (g, recent[i][e], R (xx + 86, (float) y - 14, 240, 28), bf (16), hot ? lit (c) : W (.80 * in)); }
    }
    if (k == 4) { wy = cy + 34; const d br = mix (1.05 + .22 * sin (t * 1.7 + i), 1.6, on) * al; glowField (g, b, c, [&] (d u, d v) { const d x = (u - .5) * 2.1, top = .10, w = .10 + .40 * v, cone = exp (-pow (abs (x) / w, 2.6)) * (.10 + .30 * pow (1 - v, .8)) * (v < .80 ? 1 : exp (-(v - .80) * 22)), dx = x / .62, dy = (v - .80) / .085, pool = exp (-(dx * dx + dy * dy)) * .75, haze = .05 * exp (-x * x * 3) * (1 + .5 * sin (x * 9 + t) * sin (v * 7 - t * .7)); (void) top; return (cone + pool + haze) * br; }); }
    if (k == 5) { wy = cy + 44; folder (g, b.getCentreX(), cy - 38 - 5 * on, 40 * (1 + .06 * on), c.withAlpha ((float) (mix (.80, 1, on) * al)), t * (1 + on), 2.6); }
    if (words) { word (g, name, R (b.getX(), (float) wy - 24, b.getWidth(), 48), hf (k == 3 ? 27 : 31), lit (c).withAlpha ((float) (mix (.88, 1, on) * al)), M); if (k != 3) word (g, "or click", R (b.getX(), (float) wy + 20, b.getWidth(), 22), bf (14), W (.42 * al), M); }
}
void result (juce::Graphics& g, int k, R b, d t, d al, d grown)   // underneath: both, already joined
{
    const d amp = (.30 + .45 * beat (t)) * (1 - grown), cy = b.getCentreY(), sm_ = .30; if (k == 1) { const d st = 14.5; const int nx = (int) (b.getWidth() / st); for (int e = 0; e <= nx; ++e) for (int j = -5; j <= 5; ++j) { const d u = (d) e / nx; const auto c = u < sm_ ? cA : cB; const d env = u < sm_ ? exp (-u * 6) * (.7 + .3 * sin (u * 70)) : pow (1 - u, .8) * (.62 + .38 * sin (u * 38 - t * 2)), h = cl (env * amp * 9 - abs (j) + .6); g.setColour (c.withAlpha ((float) ((.08 + .72 * h) * al))); const d r = 1.4 + 2.0 * h; g.fillEllipse (R ((float) (2 * r), (float) (2 * r)).withCentre (pt (b.getX() + e * st, cy + j * st * .92))); } return; }
    if (k == 4) { glowField (g, b, cC, [&] (d u, d v) { const d x = u - .5, y = (v - .55) / .13; return .55 * al * exp (-x * x * 9 - y * y) * (.8 + .2 * sin (t * 1.7)); }); return; }
    for (int f = (k == 2 ? 4 : 0); f >= 0; --f) for (int i = 0; i < 2; ++i) { juce::Path q; for (int e = 0; e <= 300; ++e) { const d u = (i ? sm_ : 0) + (i ? 1 - sm_ : sm_) * e / 300.0, y = i ? pow (1 - (u - sm_) / (1 - sm_), .7) * sin (TAU * 9 * (u - sm_) - t * 1.8 * 0 + PI) : kickAt (u / sm_ * .8) * 1.1; const auto z = pt (b.getX() + u * b.getWidth() + f * 7, cy - y * 70 * amp - f * 8); e ? q.lineTo (z) : q.startNewSubPath (z); } g.setColour ((i ? cB : cA).withAlpha ((float) ((k == 3 || k == 5 ? .30 : .52) * al * pow (.55, f)))); g.strokePath (q, juce::PathStrokeType (1.7f)); }
}
const char* lookName[] { "A waiting line", "Dots", "Frames", "The last sounds you used", "Light where it lands", "The folder" };
void sceneStitch (juce::Graphics& g, int k, d t)   // loads in, a sound comes, it becomes the wave
{
    g.setColour (pageC); g.fillRect (R (0, 0, 1440, 996)); header (g, emptyP, { 0, 0, t }); const d out = 1 - fade (t, 6.9, 7.3), on = fade (t, 2.7, 3.1) * (1 - fade (t, 3.55, 3.75)), got = easeO ((t - 3.6) / .55); const R A (32, 76, 680, 426), B (728, 76, 680, 426), C_ (32, 540, 1376, 330);
    const d a0 = fade (t, .15, .75) * out, b0 = fade (t, .35, .95) * out, c0 = fade (t, .60, 1.25) * out; auto rise = [] (R r, d q) { return r.translated (0, (float) (14 * (1 - easeO (q)))); };
    { const d q = a0 * (1 - got); if (q > .01) waiting (g, k, 0, rise (A, fade (t, .15, .75)), t, on, q); } waiting (g, k, 1, rise (B, fade (t, .35, .95)), t, 0, b0); if (c0 > 0) result (g, k, rise (C_, fade (t, .6, 1.25)), t, c0, 0);
    if (got > 0) { const R w (52, 130, 640, 350); juce::Graphics::ScopedSaveState ks (g); const float wdt = (float) (w.getWidth() * easeO ((t - 3.6) / .8)); g.reduceClipRegion (R (w.getX(), w.getY(), wdt, w.getHeight()).toNearestInt()); wave (g, w, sA.b, sA.sr, 0, .20, 1.0 * (.2 + .8 * got), cA, true, out); word (g, "Soft Kick 04", R (52, 76, 300, 34), hf (20), lit (cA).withAlpha ((float) (got * out))); }
    piece (g, emptyP, R (0, 905, 1440, 91), fade (t, .8, 1.4) * out);
    if (t > 1.7 && t < 5.4) { const d u = sm ((t - 1.8) / 1.1), x = mix (470, 356, u), y = mix (770, 286, u), hide = 1 - fade (t, 5.0, 5.3); if (t < 3.6) { const R chip (R ((float) x + 14, (float) y + 12, 134, 30)); g.setColour (juce::Colour (0xff1b1a20).withAlpha ((float) (fade (t, 1.7, 1.95)))); g.fillRoundedRectangle (chip, 9); word (g, "Soft Kick 04", chip, bf (14), W (.9), M); } if (hide > .3) cursor (g, x, y, 1.7); }
}
// ---- FX with nothing in it ----
const char* const fxNames[] { "Distortion", "Saturation", "Waveshaper", "Clipper", "EQ", "Filter", "Compressor", "Multiband", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Delay", "Reverb", "Convolve", "Utility", "Splitter L/H", "Splitter L/M/H" };
juce::String shortName (int i) { return i == 8 ? "Hyper / Dim." : fxNames[i]; }
struct Pre { const char* n; std::vector<int> fx; }; struct Fold { const char* n; std::vector<Pre> p; };
const std::vector<Fold> folds {
    { "Percussion", { { "Tight Snap", { 0, 6, 4 } }, { "Wood Room", { 1, 15 } }, { "Crushed Hat", { 0, 5 } }, { "Wide Clap", { 8, 14 } }, { "Rim in a Can", { 15, 5, 3 } }, { "Dusty Perc", { 1, 4, 13 } }, { "Long Shaker", { 13, 14 } } } },
    { "Kick", { { "Soft Punch", { 1, 6 } }, { "Hard Knock", { 0, 3, 4 } }, { "Click Forward", { 4, 0 } }, { "Round Low", { 1, 5 } }, { "Broken Drum", { 2, 3 } }, { "Big Room", { 6, 14 } } } },
    { "808 and Bass", { { "Warm 808", { 1, 4 } }, { "Speaker Break", { 0, 15, 3 } }, { "Growl Low", { 17, 0, 12 } }, { "Clean Sub, Dirty Top", { 17, 0 } }, { "Slow Swell", { 5, 11 } }, { "Rubber", { 10, 6 } } } },
    { "Synth", { { "Glass Pluck", { 13, 14 } }, { "Night Pad", { 9, 14, 5 } }, { "Wide Keys", { 8, 9 } }, { "Cold Lead", { 0, 10, 13 } }, { "Slow Swirl", { 11, 14 } }, { "Far Bells", { 12, 15 } } } },
    { "Synth Colour", { { "Tape Colour", { 1, 9 } }, { "Old Chorus", { 9, 1 } }, { "Silver Comb", { 10, 15 } }, { "Bent Down", { 12, 5 } }, { "Vowels", { 5, 11 } }, { "Sharp Fold", { 0, 4 } } } },
    { "Space", { { "Small Pool", { 15 } }, { "Cathedral", { 14, 4 } }, { "Metal Hall", { 15, 14 } }, { "Star Field", { 14, 9 } }, { "Echo Steps", { 13, 5 } } } },
    { "Lo-fi", { { "Telephone", { 5, 0 } }, { "Worn Tape", { 1, 10 } }, { "Eight Bit", { 0, 3 } }, { "Attic Radio", { 5, 1, 14 } } } },
    { "Mine", { { "My first one", { 0, 14 } } } } };
void icons (juce::Graphics& g, d x, d y, const std::vector<int>& v, d size, juce::Colour c, bool fromRight = true) { d q = x; for (size_t i = 0; i < v.size(); ++i) { const int e = fromRight ? v[v.size() - 1 - i] : v[i]; fxart::drawIcon (g, R ((float) size, (float) size).withCentre (pt (q, y)), fxNames[e], c); q += (fromRight ? -1 : 1) * (size + 11); } }
void sceneFx (juce::Graphics& g, int k, d t)
{
    g.setColour (pageC); g.fillRect (R (0, 0, 1440, 996)); { Bar b; b.t = t; if (k == 1 && t > 4.0) { b.b0 = "Night Pad"; b.tn = t - 4.0; } header (g, emptyFx, b); } const d out = 1 - fade (t, 6.4, 6.8), in0 = fade (t, .1, .6) * out; piece (g, emptyFx, R (0, 58, 1440, 300), in0); quiet (g, R (24, 62, 150, 28)); word (g, "Combined Sound", R (34, 64, 160, 20), bf (12.5), W (.62 * in0)); const char* nm[] { "Sound A", "Sound B", "Combined Sound" }; const char* un[] { "The hit", "The body", "After the stitch" }; const juce::Colour cc[] { cA, cB, cC }; const float cx[] { 34, 498, 962 };
    const int sel = 2; const bool added = t > 4.0; const d ad = easeO ((t - 4.0) / .45); quiet (g, R (0, 360, 1440, 636)); for (int i = 0; i < 3; ++i) { const d q = fade (t, .2 + .12 * i, .75 + .12 * i) * out; word (g, nm[i], R (cx[i], 386, 260, 32), hf (22), (i == sel ? lit (cc[i]) : cc[i].withMultipliedBrightness (.75f)).withMultipliedAlpha ((float) q)); word (g, un[i], R (cx[i] + wordW (nm[i], hf (22)) + 12, 391, 200, 24), bf (12), W (.45 * q)); if (! (added && i == sel)) { g.setColour (W (.6 * q)); const float px = cx[i] + 214, py = 446; g.fillRect (px - 5.5f, py - 1, 12.0f, 2.0f); g.fillRect (px - .5f, py - 6, 2.0f, 12.0f); } }
    const int pick = k == 1 ? -1 : 14; P target = pt (720, 720); const d hov = fade (t, 2.9, 3.05) * (1 - fade (t, 4.0, 4.2));
    if (k == 0)   // every effect is there already
    {
        const int cols = 5; for (int i = 0; i < 19; ++i) { const int c = i % cols, r = i / cols; const d x = 96 + c * 262, y = 584 + r * 84 + 12 * (1 - easeO ((t - .45 - .035 * i) / .5)), q = fade (t, .45 + .035 * i, .95 + .035 * i) * out * (added ? 1 - .55 * ad : 1); const d h = i == pick ? hov : 0; if (i == pick) target = pt (x + 70, y + 8); const auto col_ = W (.82).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) q); fxart::drawIcon (g, R (30, 30).withCentre (pt (x, y)), fxNames[i], col_); word (g, shortName (i), R ((float) x + 32, (float) y - 15, 190, 30), bf (18), col_); }
    }
    if (k == 1)   // start from a preset
    {
        for (int f = 0; f < 6; ++f) { const d x = 52 + f * 232, q = fade (t, .45 + .07 * f, 1.0 + .07 * f) * out * (added ? 1 - .55 * ad : 1); word (g, folds[(size_t) f].n, R ((float) x, 548, 220, 28), hf (20), lit (cC).withMultipliedAlpha ((float) (q * .95))); for (size_t e = 0; e < mn (6, (d) folds[(size_t) f].p.size()); ++e) { const d y = 604 + e * 44.0, h = f == 3 && e == 1 ? hov : 0; if (f == 3 && e == 1) target = pt (x + 60, y + 8); word (g, folds[(size_t) f].p[e].n, R ((float) x, (float) y - 14, 220, 28), bf (16), W (.78).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) (q * fade (t, .55 + .05 * e + .05 * f, 1.0 + .05 * e + .05 * f)))); } }
    }
    if (k == 2)   // only the icons in a row, light walks along them
    {
        for (int i = 0; i < 19; ++i) { const d x = 720 + (i - 9) * 70.0, y = 668, q = fade (t, .4 + .03 * i, .9 + .03 * i) * out * (added ? 1 - .55 * ad : 1), walk = exp (-pow ((fr ((t - 1) / 3.4) * 24 - 3 - i) / 1.7, 2)) * (1 - hov), h = i == pick ? hov : 0; if (i == pick) target = pt (x, y + 12); fxart::drawIcon (g, R ((float) (33 + 9 * h), (float) (33 + 9 * h)).withCentre (pt (x, y)), fxNames[i], W (.40 + .5 * walk).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) q)); if (h > 0) word (g, shortName (i), R (200, 40).withCentre (pt (x, y + 54)), hf (22), lit (cC).withAlpha ((float) (h * q)), M); }
    }
    if (added) { const std::vector<int> v = k == 1 ? folds[3].p[1].fx : std::vector<int> { pick }; for (size_t i = 0; i < v.size(); ++i) { const d q = easeO ((t - 4.0 - .10 * i) / .4) * out, y = 446 + 41 * i + 10 * (1 - q); g.setColour (cC.withAlpha ((float) q)); g.fillEllipse (R (10, 10).withCentre (pt (962 + 17, y))); fxart::drawIcon (g, R (23, 23).withCentre (pt (962 + 47, y)), fxNames[v[i]], W (.85 * q)); word (g, fxNames[v[i]], R (962 + 68, (float) y - 12, 240, 24), hf (17), (i == 0 ? lit (cC) : W (.95)).withMultipliedAlpha ((float) q)); } }
    { const d u = sm ((t - 1.9) / .95), z = fade (t, 4.5, 5.2); cursor (g, mix (mix (1180, target.x, u), 1130, z), mix (mix (930, target.y, u), 880, z), 1.7); }
}
// ---- the presets' menu ----
void menuBox (juce::Graphics& g, R r, d al) { juce::DropShadow (juce::Colours::black.withAlpha ((float) (.75 * al)), 34, { 0, 12 }).drawForRectangle (g, r.toNearestInt()); g.setColour (menuC.withAlpha ((float) al)); g.fillRoundedRectangle (r, 16); }
void scenePre (juce::Graphics& g, int k, d t)
{
    g.setColour (pageC); g.fillRect (R (0, 0, 1440, 996)); piece (g, fullFx, R (0, 0, 1440, 996)); if (t > 4.95) { quiet (g, R (958, 404, 470, 180)); const auto& v = folds[3].p[1].fx; for (size_t i = 0; i < v.size(); ++i) { const d q = easeO ((t - 5.0 - .10 * i) / .4), y = 424 + 40.5 * i + 10 * (1 - q); g.setColour (cC.withAlpha ((float) q)); g.fillEllipse (R (10, 10).withCentre (pt (977, y))); fxart::drawIcon (g, R (23, 23).withCentre (pt (1007, y)), fxNames[v[i]], W (.85 * q)); word (g, fxNames[v[i]], R (1028, (float) y - 12, 240, 24), hf (17), W (.95 * q)); } } const d op = easeO ((t - 1.0) / .38) * (1 - fade (t, 5.0, 5.25)), done = t - 5.0; const int f0 = 0, f1 = 3; const d sw = fade (t, 2.55, 2.75); const d dim = .55 * op; g.setColour (juce::Colours::black.withAlpha ((float) dim)); g.fillRect (R (0, 58, 1440, 938));
    Bar b; b.t = t; if (done > 0) { b.a0 = "Init"; b.b0 = "Night Pad"; b.tn = done; } header (g, fullFx, b); const d hp = fade (t, 3.6, 3.75); P c1 = pt (1221, 30), c2, c3; const float ox = 0;
    (void) ox; auto appear = [&] (d i) { return cl ((t - 1.05 - .028 * i) / .28) * (1 - fade (t, 5.0, 5.2)); }; auto put = [&] (const juce::String& s, d x, d y, d w, d h, d al, d size = 16, bool head = false) { word (g, s, R ((float) x, (float) y - 15, (float) w, 30), head ? hf (size) : bf (size), W (.82).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) al)); };
    if (k == 0)   // folders on the left, what is in them on the right, with the effects it uses
    {
        const R m (936, 66, 486, 404); if (op > .01) { menuBox (g, m.translated (0, (float) (-10 * (1 - op))), op); for (int i = 0; i < 8; ++i) { const d y = m.getY() + 40 + i * 46; put (folds[(size_t) i].n, m.getX() + 26, y, 160, i == f0 ? 1 - sw : i == f1 ? sw : 0, appear (i)); if (i == f1) c2 = pt (m.getX() + 90, y + 6); } for (int s = 0; s < 2; ++s) { const auto& F = folds[(size_t) (s ? f1 : f0)]; const d q = s ? sw : 1 - sw; if (q > .01) for (size_t e = 0; e < F.p.size(); ++e) { const d y = m.getY() + 40 + e * 46.0, h = s && e == 1 ? hp : 0; if (s && e == 1) c3 = pt (m.getX() + 260, y + 6); const d al = q * appear (4 + e) * (s ? cl ((t - 2.58 - .03 * e) / .2) : 1); put (F.p[e].n, m.getX() + 206 + 8 * (1 - q), y, 170, h, al); icons (g, m.getRight() - 32, y, F.p[e].fx, 19, W (.42).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) al)); } } }
    }
    if (k == 1)   // one column, a folder opens where it stands
    {
        const d open0 = 1 - sw, open1 = sw; d y = 66 + 38; const d H = 8 * 40 + open0 * 7 * 34 + open1 * 6 * 34 + 34; const R m (1078, 66, 288, (float) H); if (op > .01) { menuBox (g, m.translated (0, (float) (-10 * (1 - op))), op); for (int i = 0; i < 8; ++i) { const d h = i == f0 ? open0 : i == f1 ? open1 : 0; put (folds[(size_t) i].n, m.getX() + 28, y, 190, h, appear (i), 17); if (i == f1 && t < 2.6) c2 = pt (m.getX() + 110, y + 6); const d ang = h * PI / 2; { juce::Graphics::ScopedSaveState ks (g); g.addTransform (juce::AffineTransform::rotation ((float) ang).translated (m.getRight() - 30, (float) y)); juce::Path q; q.startNewSubPath (-3, -5); q.lineTo (3, 0); q.lineTo (-3, 5); g.setColour (W (.5).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) appear (i))); g.strokePath (q, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } y += 40; if (h > .01) { const auto& F = folds[(size_t) i]; for (size_t e = 0; e < F.p.size(); ++e) { const d yy = y - 3 + e * 34.0 * h, hh = i == f1 && e == 1 ? hp : 0; if (i == f1 && e == 1) c3 = pt (m.getX() + 110, yy + 6); put (F.p[e].n, m.getX() + 50, yy, 190, hh, cl (h * 2 - 1) * appear (i + e), 15); } y += F.p.size() * 34.0 * h; } } if (c2.x == 0) c2 = pt (m.getX() + 110, 66 + 38 + 40 + 6); }
    }
    if (k == 2)   // everything at once, over the whole width, like "Add an effect"
    {
        const R m (24, 66, 1392, 380); if (op > .01) { menuBox (g, m.translated (0, (float) (-10 * (1 - op))), op); for (int i = 0; i < 8; ++i) { const d x = m.getX() + 30 + i * 170.0; const d h = i == f1 ? hp : 0; put (folds[(size_t) i].n, x, m.getY() + 38, 170, .85 + .15 * h, appear (i), 19, true); for (size_t e = 0; e < folds[(size_t) i].p.size(); ++e) { const d y = m.getY() + 88 + e * 41.0, hh = i == f1 && e == 1 ? hp : 0; if (i == f1 && e == 1) c3 = pt (x + 60, y + 6); put (folds[(size_t) i].p[e].n, x, y, 170, hh, appear (i + e * .8), 15); } } c2 = pt (820, 240); if (hp > 0) icons (g, m.getRight() - 36, m.getBottom() - 30, folds[f1].p[1].fx, 24, lit (cC).withAlpha ((float) (hp * op))); }
    }
    if (k == 3)   // a wheel: the names roll by, the one in the middle is played
    {
        const auto& F = folds[(size_t) (sw > .5 ? f1 : f0)]; const R m (1016, 66, 410, 366); if (op > .01) { menuBox (g, m.translated (0, (float) (-10 * (1 - op))), op); { juce::Graphics::ScopedSaveState ks (g); g.reduceClipRegion (m.reduced (14, 0).toNearestInt()); const d pos = mix (f0, f1, easeO ((t - 2.45) / .5)); for (int i = 0; i < 8; ++i) { const d x = m.getCentreX() + (i - pos) * 132, h = cl (1 - abs (i - pos)); word (g, folds[(size_t) i].n, R (130, 30).withCentre (pt (x, m.getY() + 34)), hf (16 + 3 * h), W (.42).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) (appear (2) * cl (1.6 - abs (i - pos) * .8))), M); } } c2 = pt (m.getRight() - 60, m.getY() + 42); c3 = pt (m.getCentreX() + 40, m.getY() + 214);
            const d roll = sw > .5 ? mix (-1.0, 1.0, easeO ((t - 3.0) / .8)) : 0 + .0; const d q = abs (sw - .5) * 2; { juce::Graphics::ScopedSaveState ks (g); g.reduceClipRegion (R (m.getX(), m.getY() + 62, m.getWidth(), m.getHeight() - 76).toNearestInt()); for (int e = 0; e < (int) F.p.size(); ++e) { const d z = e - roll, y = m.getY() + 206 + z * 46, h = cl (1 - abs (z)); if (abs (z) > 3.2) continue; const d al = appear (3 + e) * q * cl (1.15 - abs (z) * .33); word (g, F.p[(size_t) e].n, R (300, 40).withCentre (pt (m.getCentreX(), y)), h > .5 ? hf (18 + 8 * h) : bf (15 + 3 * h), W (.8).interpolatedWith (lit (cC), (float) h).withMultipliedAlpha ((float) al), M); } } }
    }
    d x = 860, y = 520; auto go = [&] (d a0, d b0, P to) { const d u = sm ((t - a0) / (b0 - a0)); x = mix (x, to.x, u); y = mix (y, to.y, u); }; go (.2, .85, c1); if (t > 1.4) { if (c2.x > 0) go (1.7, 2.45, c2); if (c3.x > 0) go (3.0, 3.6, c3); go (5.4, 6.2, pt (860, 520)); } if (done > 0 && c3.x == 0) go (5.0, 5.01, pt (1180, 170)); static P keep2[4], keep3[4]; auto& lastC2 = keep2[k]; auto& lastC3 = keep3[k]; if (c2.x > 0) lastC2 = c2; if (c3.x > 0) lastC3 = c3; if (done > 0) { x = lastC3.x; y = lastC3.y; const d u = sm ((t - 5.4) / .8); x = mix (x, 860, u); y = mix (y, 520, u); } else if (t > 3.0 && lastC3.x > 0) { const d u = sm ((t - 3.0) / .6); x = mix (lastC2.x, lastC3.x, u); y = mix (lastC2.y, lastC3.y, u); } cursor (g, x, y, 1.6);
}
// ---- the hints ----
void sceneHint (juce::Graphics& g, int k, d t)
{
    struct H { d x; const char* w; const char* key; }; const H hs_[] { { 1034, "Undo", "Cmd Z" }, { 1078, "Redo", "Cmd Shift Z" }, { 1134, "Previous preset", "" }, { 1308, "Next preset", "" }, { 1365, "Save preset", "" }, { 1407, "Settings", "" } }; g.setColour (pageC); g.fillRect (R (0, 0, 1440, 996)); piece (g, emptyP, R (0, 0, 1440, 58)); quiet (g, R (1012, 4, 334, 56)); const int cur = juce::jlimit (0, 5, (int) (t / 1.15)); const d q = t / 1.15 - cur, on = fade (q, .26, .42) * (1 - fade (q, .90, 1.0)); const d hov = fade (q, .12, .25) * (1 - fade (q, .88, .98)); auto hot = [&] (int i) { return i == cur ? hov : 0.0; };
    const d push_ = k == 2 ? on : 0; small (g, pt (1036, 27), 2, hot (0), (q - .1) * 1.15, t); small (g, pt (1076, 27), 3, hot (1), (q - .1) * 1.15, t); topArrow (g, pt (1134, 24), 271, 0, hot (2), (q - .1) * 1.15, 99, t); topArrow (g, pt (1308, 24), 271, 1, hot (3), (q - .1) * 1.15, 99, t); const d nameOut = k == 2 ? on : 0; word (g, "Init", R (1161, 7, 120, 28), bf (19, true), W (.96 * (1 - nameOut)), M); for (int i = 0; i < 5; ++i) { g.setColour ((i ? W (.22) : lit (cC)).withMultipliedAlpha ((float) (1 - nameOut * .0))); g.fillRoundedRectangle (R (i ? 3.6f : 7.0f, 3.8f).withCentre (pt (1221 + (i - 2) * 11, 45)), 1.9f); }
    (void) push_; const juce::String w0 = hs_[cur].w, key = hs_[cur].key; const auto f = bf (14); const float w = wordW (w0, f), kw = key.isEmpty() ? 0 : wordW (key, bf (12.5)) + 12; d x = hs_[cur].x;
    if (k == 0 && on > 0) { x = mn (x, 1424 - (w + kw) / 2); const float y0 = 66 + (float) (6 * (1 - on)); word (g, w0, R ((float) x - (w + kw) / 2, y0, w + 6, 22), f, W (.92 * on)); word (g, key, R ((float) x - (w + kw) / 2 + w + 12, y0, 120, 22), bf (12.5), W (.42 * on)); }   // only the word, under the sign
    if (k == 1 && on > 0) { x = mn (x, 1424 - (w + kw + 32) / 2); const R r = R (w + kw + 32, 32).withCentre (pt (x, 80 + 6 * (1 - on))); g.setColour (menuC.withAlpha ((float) on)); g.fillRoundedRectangle (r, 11); word (g, w0, R (r.getX() + 16, r.getY(), w + 6, 32), f, W (.94 * on)); word (g, key, R (r.getX() + 28 + w, r.getY(), 120, 32), bf (12.5), W (.45 * on)); }   // the round dark box of the menus
    if (k == 2 && on > 0) word (g, w0, R (1141, 7, 160, 28), bf (15, true), lit (cC).withAlpha ((float) on), M);   // said in the middle, where the preset's name stands
    const d nx = hs_[juce::jmin (5, cur + 1)].x, xx = mix (hs_[cur].x, nx, fade (q, .92, 1.08)); cursor (g, xx + 1, 34, 1.25);
}
const char* fxName[] { "Every effect is already there", "Start from a preset", "Only the icons" }; const char* preName[] { "Folders beside the presets", "Folders that open", "Everything at once", "A wheel" }; const char* hintName[] { "Only the word", "In the menus' box", "In the middle, for a moment" };
}
int pages14 (const juce::File& out, const juce::String& what)   // pages|which|film  or  pages|which|still time;  which: stitch, stitch2, fx, pre, pre2, hint
{
    const auto args = juce::StringArray::fromTokens (what, "|", ""); const juce::File from ("/tmp/emp"); auto img = [&] (const char* n) { return juce::ImageFileFormat::loadFrom (from.getChildFile (n)); }; emptyP = img ("Empty.png"); emptyFx = img ("Empty 2.png"); fullFx = img ("FX.png"); sA = load ("/tmp/mocksnd/F1LTHY LUKRATIVE KICK AVALANCHE.wav"); const auto w = args[1]; const bool film = args[2] == "film"; const int fps = 15;
    struct Set { int no, first, count; d len; R view; int wide; }; const Set s = w == "stitch" ? Set { 291, 0, 3, 7.4, { 0, 0, 1440, 900 }, 960 } : w == "stitch2" ? Set { 294, 3, 3, 7.4, { 0, 0, 1440, 900 }, 960 } : w == "fx" ? Set { 297, 0, 3, 6.9, { 0, 0, 1440, 960 }, 960 } : w == "pre" ? Set { 300, 0, 2, 6.6, { 440, 0, 1000, 690 }, 960 } : w == "pre2" ? Set { 302, 2, 2, 6.6, { 0, 0, 1440, 640 }, 1100 } : Set { 304, 0, 3, 6.9, { 940, 0, 500, 118 }, 960 };
    const d k0 = s.wide / (d) s.view.getWidth(); const int h1 = (int) (s.view.getHeight() * k0), H = s.count * (h1 + 52) + 6; Frames f { out.getChildFile ("pages-" + w) }; f.dir.deleteRecursively();
    for (int n = 0; n < (film ? (int) (s.len * fps) : 1); ++n)
    {
        const d t = film ? n / (d) fps : args[2].getDoubleValue(); auto im = canvas (s.wide, H, 1); juce::Graphics g (im); g.fillAll (juce::Colour (0xff1c1c1f));
        for (int i = 0; i < s.count; ++i)
        {
            const float y0 = (float) (i * (h1 + 52)); const char* nm = w.startsWith ("stitch") ? lookName[s.first + i] : w == "fx" ? fxName[i] : w.startsWith ("pre") ? preName[s.first + i] : hintName[i]; word (g, juce::String (s.no + i), R (16, y0 + 12, 60, 28), bf (19, true), W (.97)); word (g, nm, R (66, y0 + 12, 600, 28), bf (18), W (.7));
            juce::Graphics::ScopedSaveState ks (g); g.addTransform (juce::AffineTransform::translation (-s.view.getX(), -s.view.getY()).scaled ((float) k0).translated (0, y0 + 50)); g.reduceClipRegion (s.view.toNearestInt()); if (w.startsWith ("stitch")) sceneStitch (g, s.first + i, t); else if (w == "fx") sceneFx (g, i, t); else if (w.startsWith ("pre")) scenePre (g, s.first + i, t); else sceneHint (g, i, t);
        }
        if (film) f.add (im); else savePng (im, out.getChildFile ("pages-" + w + ".png"));
    }
    return 0;
}
}
