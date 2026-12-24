// Mockups (25 Dec, 00:14): Advanced on Stitch and on Blend, and the Settings, five of each, with the plugin's own sliders
#include "v12.h"
#include "../../Source/Ui.h"
namespace v12
{
namespace
{
using ss::ui::Fader; using S = juce::String;
juce::Colour hsv (d h, d s, d v, d a) { return juce::Colour::fromHSV ((float) h, (float) s, (float) v, (float) a); }
struct Ctl { const char* name; const char* value; d v; };
const Ctl stA[] { { "Start", "1.1 ms", .06 }, { "Keep", "34.4 ms", .34 }, { "Fade", "6.0 ms", .30 }, { "Pitch", "-9.3 st", .31 }, { "Hit rise", "1.0 ms", .12 }, { "Hit ends", "6.0 ms", .26 }, { "Sense", "70 %", .70 }, { "Width", "100 %", .50 } };
const Ctl stB[] { { "Start", "15.1 ms", .22 }, { "Length", "All", 1 }, { "Pitch", "-0.1 st", .50 }, { "Hit rise", "1.0 ms", .12 }, { "Hit ends", "11.0 ms", .36 }, { "Sense", "70 %", .70 }, { "Width", "100 %", .50 } };
const Ctl blA[] { { "Start", "0.0 ms", 0 }, { "Length", "All", 1 }, { "Pitch", "+2.7 st", .56 }, { "Dry", "50 %", .5 }, { "Width", "100 %", .5 } };
const Ctl blB[] { { "Start", "0.0 ms", 0 }, { "Length", "All", 1 }, { "Pitch", "+11.9 st", .75 }, { "Dry", "50 %", .5 }, { "Width", "100 %", .5 } };
const Ctl env[] { { "Attack", "6.0 ms", .14 }, { "Decay", "120 ms", .42 }, { "Sustain", "45 %", .45 }, { "Release", "300 ms", .52 }, { "Tone", "8 kHz", .74 } };
// the plugin's own slider: x, the line's height, how wide
void slide (juce::Graphics& g, d x, d y, d w, const Ctl& c, juce::Colour col, d text = 12.5) { Fader f (c.name, [&c] (double) { return S (c.value); }); f.setRange (0, 1); f.setValue (c.v, juce::dontSendNotification); f.colour = col; f.textSize = (float) text; f.setSize ((int) w, 44); juce::Graphics::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::translation ((float) x, (float) (y - 30))); f.paint (g); }
void number (juce::Graphics& g, d x, d y, d w, const Ctl& c, juce::Colour col, bool on = false) { word (g, c.name, R ((float) x, (float) y - 17, (float) w, 16), bf (12.5), W (.50), M); word (g, c.value, R ((float) x, (float) y, (float) w, 20), bf (15, true), on ? lit (col) : W (.92), M); }
// from A to B, with a mark in the middle
void ab (juce::Graphics& g, d x, d y, d w, const char* name, const char* value, d v, juce::Colour a = cA, juce::Colour b = cB, const char* l = "A", const char* r = "B") { Fader f (name, [value] (double) { return S (value); }); f.setRange (0, 1); f.setValue (v, juce::dontSendNotification); f.from = a; f.to = b; f.middleMark = true; f.leftEnd = l; f.rightEnd = r; f.leftColour = a; f.rightColour = b; f.textSize = 12.5f; f.setSize ((int) w, 44); juce::Graphics::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::translation ((float) x, (float) (y - 30))); f.paint (g); }
d words (juce::Graphics& g, d x, d y, std::initializer_list<const char*> t, std::initializer_list<int> on, juce::Colour c, d size = 14, d gap = 24) { int i = 0; for (auto* s : t) { bool l = false; for (int o : on) l = l || o == i; const auto f = bf (size, l); const d w = wordW (s, f); word (g, s, R ((float) x, (float) y - 12, (float) w + 4, 24), f, l ? lit (c) : W (.55)); x += w + gap; ++i; } return x; }
void dot (juce::Graphics& g, d x, d y, bool on, juce::Colour c) { if (on) { g.setColour (c.withAlpha (.22f)); g.fillEllipse (R (15, 15).withCentre (pt (x, y))); g.setColour (lit (c)); g.fillEllipse (R (9, 9).withCentre (pt (x, y))); } else { g.setColour (W (.35)); g.drawEllipse (R (8.4f, 8.4f).withCentre (pt (x, y)), 1.3f); } }
void toggle (juce::Graphics& g, d x, d y, const char* t, bool on, juce::Colour c, d size = 14) { dot (g, x + 5, y, on, c); word (g, t, R ((float) x + 20, (float) y - 12, 260, 24), bf (size, on), W (on ? .92 : .5)); }
void head (juce::Graphics& g, d x, d y, const char* t, juce::Colour c, d size = 22) { word (g, t, R ((float) x, (float) y - 16, 400, 32), ss::ui::light ((float) size), c); }
void step (juce::Graphics& g, d x, d y, d w, const char* t, juce::Colour c = W (.92)) { auto ar = [&] (d X, d s) { juce::Path p; p.startNewSubPath (pt (X - 2.8 * s, y - 5.5)); p.lineTo (pt (X + 2.8 * s, y)); p.lineTo (pt (X - 2.8 * s, y + 5.5)); g.setColour (W (.55)); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }; ar (x + 8, -1); ar (x + w - 8, 1); word (g, t, R ((float) x + 14, (float) y - 12, (float) w - 28, 24), bf (15, true), c, M); }
// the envelope, drawn as on the Instrument page
void shape (juce::Graphics& g, R b, juce::Colour c, bool box = true) { if (box) { g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (b, 12); } const auto i = b.reduced (16, 14); const P p[] { { i.getX(), i.getBottom() }, { i.getX() + i.getWidth() * .10f, i.getY() }, { i.getX() + i.getWidth() * .38f, i.getY() + i.getHeight() * .55f }, { i.getX() + i.getWidth() * .70f, i.getY() + i.getHeight() * .55f }, { i.getRight(), i.getBottom() } };
    juce::Path q; q.startNewSubPath (p[0]); q.lineTo (p[1]); q.quadraticTo ({ p[1].x + (p[2].x - p[1].x) * .25f, p[2].y }, p[2]); q.lineTo (p[3]); q.quadraticTo ({ p[3].x + (p[4].x - p[3].x) * .22f, p[4].y - 2 }, p[4]); auto f = q; f.closeSubPath(); g.setColour (c.withAlpha (.26f)); g.fillPath (f); g.setColour (lit (c)); g.strokePath (q, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved)); for (int k = 1; k < 5; ++k) { g.setColour (juce::Colours::white); g.fillEllipse (R (8, 8).withCentre (p[k])); } }
juce::Image load1 (const S& n) { return juce::ImageFileFormat::loadFrom (juce::File ("/home/claude/s12b/" + n + ".png")); }
// the real page, opened up: h1 more points under A and B, h2 more under the combined sound
struct Page
{
    juce::Image im; std::unique_ptr<juce::Graphics> g; int h1, h2;
    Page (const S& simple, const S& adv, int a, int b) : im (canvas (1440, 996 + a + b, 2)), h1 (a), h2 (b)
    {
        g = std::make_unique<juce::Graphics> (im); const auto s = load1 (simple), v = load1 (adv); g->fillAll (s.getPixelAt (20, 1100));
        auto part = [&] (const juce::Image& from, int y0, int y1, int to) { g->drawImageAt (from.getClippedImage ({ 0, y0 * 2, 2880, (y1 - y0) * 2 }), 0, to * 2); }; part (v, 0, 52, 0); part (s, 52, 506, 52); part (s, 506, 906, 506 + a); part (s, 906, 996, 906 + a + b); g->addTransform (juce::AffineTransform::scale (2));
    }
};
const d xa = 34, xb = 730, wab = 676;      // where the two waveforms are
const juce::Colour none;
template <size_t N> void grid (juce::Graphics& g, d x, d y, d w, const Ctl (&c)[N], juce::Colour col, int per, d dy, d gap = 26) { const d cw = (w - gap * (per - 1)) / per; for (size_t i = 0; i < N; ++i) slide (g, x + (cw + gap) * (d) (i % (size_t) per), y + dy * (d) (i / (size_t) per), cw, c[i], col); }
juce::Image advanced (bool blend, int k)
{
    const S s = blend ? "Blend" : "Stitch", v = blend ? "2 Blend - Advanced" : "1 Stitch - Advanced"; const auto stc = juce::Colour (0xffb466e0);
    auto toggles = [&] (juce::Graphics& g, d x, d y, d dy, d dx = 0) { if (blend) { toggle (g, x, y, "Show envelope", true, stc); toggle (g, x + dx, y + dy, "Loop", false, stc); } else { toggle (g, x, y, "Match levels", true, stc); toggle (g, x + dx, y + dy, "Align phase", true, stc); toggle (g, x + 2 * dx, y + 2 * dy, "Snap to zero", true, stc); if (dx > 0 && x + 3 * dx < 1400) toggle (g, x + 3 * dx, y, "Loop", false, stc); } };
    if (k == 0)
    {   // 1: the sliders right under what they change
        Page p (s, v, blend ? 66 : 118, 66); auto& g = *p.g; const d y = 506 + 36;
        if (blend) { grid (g, xa, y, wab, blA, cA, 5, 0); grid (g, xb, y, wab, blB, cB, 5, 0); } else { grid (g, xa, y, wab, stA, cA, 4, 54); grid (g, xb, y, wab, stB, cB, 4, 54); }
        const d y2 = 906 + p.h1 + 34; if (blend) { grid (g, xa, y2, 900, env, stc, 5, 0); toggles (g, 1000, y2 - 4, 0, 160); } else { slide (g, xa, y2, 200, { "Crossfade", "4.0 ms", .3 }, stc); ab (g, 280, y2, 270, "Low end", "50 / 50", .5); ab (g, 596, y2, 270, "Mids", "50 / 50", .5); toggles (g, 910, y2 - 4, 0, 142); } return p.im;
    }
    if (k == 1)
    {   // 2: three columns, like the FX page
        Page p (s, v, 0, blend ? 226 : 286); auto& g = *p.g; const d y = 906 + 30, w3 = 424, x2 = 508, x3 = 982; const auto n = [&] (d x, const char* t, const char* sub, juce::Colour c) { head (g, x, y, t, c); word (g, sub, R ((float) (x + wordW (t, ss::ui::light (22)) + 14), (float) y - 11, 200, 24), bf (12), W (.42)); };
        n (xa, "Sound A", blend ? "" : "The hit", cA); n (x2, "Sound B", blend ? "" : "The body", cB); n (x3, blend ? "Blended Sound" : "Stitch", "", stc);
        if (blend) { grid (g, xa, y + 58, w3, blA, cA, 2, 54); grid (g, x2, y + 58, w3, blB, cB, 2, 54); grid (g, x3, y + 58, w3, env, stc, 2, 54); toggles (g, x3 + 226, y + 58 + 104, 0, 0); }
        else { grid (g, xa, y + 58, w3, stA, cA, 2, 54); grid (g, x2, y + 58, w3, stB, cB, 2, 54); slide (g, x3, y + 58, w3, { "Crossfade", "4.0 ms", .3 }, stc); ab (g, x3, y + 112, w3, "Low end", "50 / 50", .5); ab (g, x3, y + 166, w3, "Mids", "50 / 50", .5); toggles (g, x3, y + 216, 0, 122); }
        if (blend) { g.setColour (load1 ("Blend").getPixelAt (20, 1100)); g.fillRect (R ((float) x3 + 220, (float) y + 150, 220, 40)); toggle (g, x3 + 226, y + 162, "Show envelope", true, stc); toggle (g, x3 + 368, y + 162, "Loop", false, stc); } return p.im;
    }
    if (k == 2)
    {   // 3: only names and numbers
        Page p (s, v, 52, 52); auto& g = *p.g; const d y = 506 + 26, y2 = 906 + p.h1 + 28; auto row = [&] (const auto& c, d x, d w, juce::Colour col) { const d n = (d) std::size (c), cw = w / n; for (size_t i = 0; i < std::size (c); ++i) number (g, x + cw * (d) i, y, cw, c[i], col, i == 3 && col == cA); };
        if (blend) { row (blA, xa, wab, cA); row (blB, xb, wab, cB); for (int i = 0; i < 5; ++i) number (g, xa + 128 * i, y2, 128, env[i], stc); toggles (g, 760, y2 + 2, 0, 170); }
        else { row (stA, xa, wab, cA); row (stB, xb, wab, cB); number (g, xa, y2, 110, { "Crossfade", "4.0 ms", 0 }, stc); number (g, xa + 130, y2, 110, { "Low end", "50 A  50 B", 0 }, stc); number (g, xa + 260, y2, 110, { "Mids", "50 A  50 B", 0 }, stc); toggles (g, 520, y2 + 2, 0, 160); } return p.im;
    }
    if (k == 3)
    {   // 4: one strip: choose the sound, its sliders appear
        Page p (s, v, 0, blend ? 106 : 132); auto& g = *p.g; const d y = 906 + 34; const char* n[] { "Sound A", "Sound B", blend ? "Blended" : "Stitch" }; const juce::Colour c[] { cA, cB, stc }; const int on = blend ? 2 : 0; const d dy = blend ? 28 : 34;
        for (int i = 0; i < 3; ++i) word (g, n[i], R ((float) xa, (float) (y - 14 + dy * i), 160, 26), bf (17, i == on), i == on ? lit (c[i]) : W (.45)); g.setColour (W (.08)); g.fillRect (R (180, (float) y - 14, 1, (float) (dy * 3 - 4)));
        if (blend) { shape (g, R (214, (float) y - 20, 300, 92), stc); grid (g, 556, y + 38, 620, env, stc, 5, 0); toggles (g, 1230, y + 14, 34, 0); } else grid (g, 220, y + 14, 1186, stA, cA, 4, 56, 40); return p.im;
    }
    // 5: the FX page's knobs
    Page p (s, v, blend ? 112 : 112, blend ? 112 : 112); auto& g = *p.g; auto kn = [&] (const auto& c, d x, d w, juce::Colour col, d y) { const d n = (d) std::size (c), cw = w / n; for (size_t i = 0; i < std::size (c); ++i) knob (g, x + cw * ((d) i + .5), y, 13, c[i].name, c[i].value, c[i].v, col); }; const d y = 506 + 54, y2 = 906 + p.h1 + 54;
    if (blend) { kn (blA, xa, wab, cA, y); kn (blB, xb, wab, cB, y); shape (g, R (34, (float) y2 - 44, 300, 90), stc); kn (env, 360, 640, stc, y2); toggles (g, 1080, y2 - 14, 34, 0); }
    else { kn (stA, xa, wab, cA, y); kn (stB, xb, wab, cB, y); const Ctl m[] { { "Crossfade", "4.0 ms", .3 } }; kn (m, xa, 110, stc, y2); ab (g, 210, y2 + 8, 330, "Low end", "50 / 50", .5); ab (g, 600, y2 + 8, 330, "Mids", "50 / 50", .5); toggles (g, 1000, y2 - 28, 30, 0); } return p.im;
}
// ---- the Settings ----
void wavy (juce::Graphics& g, R b, juce::Colour c, d seed, bool fill = true) { juce::Path p; const auto m = b.getCentreY(); for (int i = 0; i <= 240; ++i) { const d u = i / 240.0, e = exp (-u * 2.1) * (1 - exp (-u * 60)); const P z (b.getX() + b.getWidth() * (float) u, m - (float) (b.getHeight() * .46 * e * sin (u * (34 + seed * 14) - u * u * 9))); i ? p.lineTo (z) : p.startNewSubPath (z); } if (fill) { auto f = p; f.lineTo (b.getRight(), m); f.lineTo (b.getX(), m); f.closeSubPath(); g.setColour (c.withAlpha (.16f)); g.fillPath (f); } g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.6f)); }
void hues (juce::Graphics& g, d x, d y, d w, juce::Colour c, bool names = true, d gap = 46)
{   // a colour in three sliders: which colour, how strong, how bright
    float h, s, b; c.getHSB (h, s, b); const char* n[] { "Colour", "Strength", "Brightness" }; const d v[] { h, s, b }; for (int k = 0; k < 3; ++k) { const d Y = y + gap * k; juce::ColourGradient gr (k == 0 ? hsv (0, .75f, .9f, 1) : k == 1 ? hsv (h, 0, b, 1) : juce::Colours::black, pt (x, Y), k == 0 ? hsv (1, .75f, .9f, 1) : k == 1 ? hsv (h, 1, b, 1) : hsv (h, s, 1, 1), pt (x + w, Y), false); if (k == 0) for (int i = 1; i < 6; ++i) gr.addColour (i / 6.0, hsv (i / 6.0f, .75f, .9f, 1)); g.setGradientFill (gr); g.fillRoundedRectangle (R ((float) x, (float) Y - 1.5f, (float) w, 3), 1.5f); ss::ui::drawFaderCap (g, pt (x + w * v[k], Y), c, 1, 0); if (names) word (g, n[k], R ((float) x, (float) Y - 28, 140, 16), bf (12.5), W (.5)); }
}
void line (juce::Graphics& g, d x, d y, d w, const char* n, const std::function<void()>& what) { word (g, n, R ((float) x, (float) y - 12, (float) w, 24), bf (14.5), W (.62)); what(); }
juce::Image settings (int k)
{
    auto im = canvas (1440, 996, 2); juce::Graphics g (im); const auto stc = cC; const auto page = load1 ("Stitch"); g.fillAll (page.getPixelAt (20, 1100)); g.addTransform (juce::AffineTransform::scale (2)); auto top = [&] { g.drawImageTransformed (page.getClippedImage ({ 0, 0, 2880, 104 }), juce::AffineTransform::scale (.5f)); }; auto under = [&] (d a) { g.drawImageTransformed (page, juce::AffineTransform::scale (.5f)); if (a > 0) { g.setColour (juce::Colours::black.withAlpha ((float) a)); g.fillRect (0, 52, 1440, 944); } }; const auto box = juce::Colour (0xff131318);
    auto done = [&] (d x, d y) { word (g, "Done", R ((float) x - 60, (float) y - 14, 60, 28), bf (16, true), lit (stc), Rt); };
    if (k == 0)
    {   // 1: three columns, like the FX page
        top(); head (g, 34, 104, "Settings", W (.92), 30); done (1406, 104); const d x1 = 34, x2 = 508, x3 = 982, y = 184; head (g, x1, y, "Colours", cA); head (g, x2, y, "Playing", cB); head (g, x3, y, "Export", stc);
        words (g, x1, y + 48, { "Sound Blend", "Neon", "Ice", "Ember" }, { 0 }, stc, 14.5, 26); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const d Y = y + 106 + 190 * i; word (g, n[i], R ((float) x1, (float) Y - 12, 200, 24), bf (16, true), lit (c[i])); hues (g, x1, Y + 48, 400, c[i]); } words (g, x1, y + 686, { "Save as preset", "Reset" }, {}, stc, 14, 30);
        auto L1 = [&] (d x, int r, const char* a, const std::function<void (d, d)>& f) { const d Y = y + 60 + 74 * r; word (g, a, R ((float) x, (float) Y - 14, 300, 22), bf (12.5), W (.5)); f (x, Y + 18); };
        L1 (x2, 0, "New sounds", [&] (d x, d Y) { words (g, x, Y, { "Tune to the key", "As loaded" }, { 0 }, cB, 15); }); L1 (x2, 1, "Key", [&] (d x, d Y) { step (g, x - 8, Y, 130, "C"); }); L1 (x2, 2, "Octave", [&] (d x, d Y) { words (g, x, Y, { "Nearest", "C1", "C2" }, { 0 }, cB, 15); }); L1 (x2, 3, "Tuning", [&] (d x, d Y) { words (g, x, Y, { "To the cent", "Whole semitones" }, { 0 }, cB, 15); }); L1 (x2, 4, "A note plays", [&] (d x, d Y) { words (g, x, Y, { "While held", "To the end" }, { 0 }, cB, 15); }); L1 (x2, 5, "Cuts", [&] (d x, d Y) { words (g, x, Y, { "Snap to zero", "Free" }, { 0 }, cB, 15); }); L1 (x2, 6, "Output of a new sound", [&] (d x, d Y) { words (g, x, Y, { "Soft clip", "Normalize", "Off" }, { 2 }, cB, 15); });
        L1 (x3, 0, "Folder", [&] (d x, d Y) { word (g, "Music / Sound Stitch / Exports", R ((float) x, (float) Y - 12, 300, 24), bf (15, true), W (.92)); word (g, "Change", R ((float) x + 330, (float) Y - 12, 94, 24), bf (14), W (.55), Rt); }); L1 (x3, 1, "Quality", [&] (d x, d Y) { step (g, x - 8, Y, 250, "WAV  24-bit  44.1 kHz"); }); L1 (x3, 2, "Double quality while rendering", [&] (d x, d Y) { words (g, x, Y, { "On", "Off" }, { 1 }, stc, 15); }); L1 (x3, 3, "Names", [&] (d x, d Y) { words (g, x, Y, { "Sound A x Sound B", "Typed" }, { 0 }, stc, 15); }); L1 (x3, 4, "Signature", [&] (d x, d Y) { word (g, "(SSORT)", R ((float) x, (float) Y - 12, 200, 24), bf (15, true), W (.92)); words (g, x + 200, Y, { "On", "Off" }, { 1 }, stc, 15); }); L1 (x3, 5, "Window", [&] (d x, d Y) { step (g, x - 8, Y, 120, "85 %"); }); L1 (x3, 6, "Opens in", [&] (d x, d Y) { words (g, x, Y, { "Simple", "Advanced" }, { 0 }, stc, 15); });
    }
    if (k == 1)
    {   // 2: chapters on the left
        top(); head (g, 34, 104, "Settings", W (.92), 30); done (1406, 104); const char* t[] { "Colours", "Playing", "Tuning", "Export", "Window" }; for (int i = 0; i < 5; ++i) word (g, t[i], R (34, 190.0f + 58 * (float) i, 220, 34), bf (20, i == 0), i == 0 ? lit (stc) : W (.45)); g.setColour (W (.08)); g.fillRect (R (270, 180, 1, 740));
        const d x = 330; words (g, x, 206, { "Sound Blend", "Neon", "Ice", "Ember" }, { 0 }, stc, 17, 34); words (g, 1160, 206, { "Save as preset", "Reset" }, {}, stc, 15, 30); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const float Y = 262 + 222 * (float) i; g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (R ((float) x, Y, 460, 188), 14); wavy (g, R ((float) x + 14, Y + 14, 432, 160), c[i], i); word (g, n[i], R (840, Y - 4, 300, 28), bf (18, true), lit (c[i])); hues (g, 840, Y + 72, 566, c[i], true, 52); }
    }
    if (k == 2)
    {   // 3: one quiet box in front of the plugin
        under (.62); const R b (400, 120, 640, 800); g.setColour (box); g.fillRoundedRectangle (b, 16); const d x = b.getX() + 36, x9 = b.getRight() - 36; head (g, x, 160, "Settings", W (.92), 26); done (x9, 160); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const d X = x + 192 * i; g.setColour (c[i]); g.fillRoundedRectangle (R ((float) X, 206, 176, 54), 10); word (g, n[i], R ((float) X, 264, 176, 24), bf (13, i == 0), i == 0 ? W (.95) : W (.5), M); } hues (g, x, 330, x9 - x, cA, false, 28);
        d Y = 434; auto row = [&] (const char* a, const std::function<void (d)>& f) { word (g, a, R ((float) x, (float) Y - 12, 260, 24), bf (15), W (.62)); f (Y); Y += 41; }; auto right = [&] (std::initializer_list<const char*> t, int on) { return [&g, x9, t, on, stc] (d y) { d w = 0; int i = 0; for (auto* q : t) w += wordW (q, bf (15, i++ == on)) + 22; words (g, x9 - w + 22, y, t, { on }, stc, 15, 22); }; };
        row ("Preset", right ({ "Sound Blend", "Neon", "Ice", "Ember" }, 0)); row ("New sounds", right ({ "Tune to the key", "As loaded" }, 0)); row ("Key", [&] (d y) { step (g, x9 - 110, y, 118, "C"); }); row ("Octave", right ({ "Nearest", "C1", "C2" }, 0)); row ("A note plays", right ({ "While held", "To the end" }, 0)); row ("Output of a new sound", right ({ "Soft clip", "Normalize", "Off" }, 2)); row ("Quality", [&] (d y) { step (g, x9 - 230, y, 238, "WAV  24-bit  44.1 kHz"); }); row ("Folder", right ({ "Music / Sound Stitch / Exports" }, 0)); row ("Names", right ({ "Sound A x Sound B", "Typed" }, 0)); row ("Signature", right ({ "(SSORT)", "Off" }, 1)); row ("Window", [&] (d y) { step (g, x9 - 110, y, 118, "85 %"); }); row ("Opens in", right ({ "Simple", "Advanced" }, 0));
    }
    if (k == 3)
    {   // 4: a menu under the gear, a step through each setting
        under (0); const R b (1024, 58, 392, 634); juce::DropShadow (juce::Colours::black, 30, { 0, 10 }).drawForRectangle (g, b.toNearestInt()); g.setColour (box); g.fillRoundedRectangle (b, 11); const d x = b.getX() + 22, x9 = b.getRight() - 12; d Y = 90; auto row = [&] (const char* a, const char* v, bool on = false) { word (g, a, R ((float) x, (float) Y - 12, 170, 24), bf (15, true), on ? lit (stc) : W (.9)); step (g, x9 - 190, Y, 190, v, on ? lit (stc) : W (.75)); Y += 38; };
        row ("Colours", "Sound Blend"); const juce::Colour c[] { cA, cB, stc }; const char* n[] { "Sound A", "Sound B", "Combined" }; for (int i = 0; i < 3; ++i) { word (g, n[i], R ((float) x, (float) Y - 12, 120, 24), bf (15, true), lit (c[i])); float h, s, br; c[i].getHSB (h, s, br); juce::ColourGradient gr (hsv (0, .75f, .9f, 1), pt (x9 - 186, Y), hsv (1, .75f, .9f, 1), pt (x9 - 12, Y), false); for (int q = 1; q < 6; ++q) gr.addColour (q / 6.0, hsv (q / 6.0f, .75f, .9f, 1)); g.setGradientFill (gr); g.fillRoundedRectangle (R ((float) x9 - 186, (float) Y - 1.5f, 174, 3), 1.5f); ss::ui::drawFaderCap (g, pt (x9 - 186 + 174 * h, Y), c[i], 1, 0); Y += 38; }
        Y += 8; row ("New sounds", "Tune to the key", true); row ("Key", "C"); row ("Octave", "Nearest"); row ("A note plays", "While held"); row ("Output", "Off"); Y += 8; row ("Quality", "WAV 24-bit 44.1"); row ("Folder", "Exports"); row ("Names", "A x B"); row ("Signature", "Off"); Y += 8; row ("Window", "85 %"); row ("Opens in", "Simple"); cursor (g, x + 104, 90 + 38 * 4 + 12, 1.15);
    }
    if (k == 4)
    {   // 5: the three sounds in their colours, everything else in two quiet rows
        top(); head (g, 34, 104, "Settings", W (.92), 30); done (1406, 104); words (g, 560, 105, { "Sound Blend", "Neon", "Ice", "Ember" }, { 0 }, stc, 16, 34); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const float X = 34 + 474 * (float) i; g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (R (X, 156, 424, 240), 14); wavy (g, R (X + 16, 176, 392, 200), c[i], i); word (g, n[i], R (X, 412, 424, 28), bf (17, true), lit (c[i])); hues (g, X, 484, 424, c[i], true, 48); }
        auto cell = [&] (int col, int row, const char* a, const std::function<void (d, d)>& f) { const d X = 34 + 474 * col, Y = 676 + 78 * row; word (g, a, R ((float) X, (float) Y - 14, 300, 22), bf (12.5), W (.5)); f (X, Y + 18); };
        cell (0, 0, "New sounds", [&] (d x, d y) { words (g, x, y, { "Tune to the key", "As loaded" }, { 0 }, cA, 15); }); cell (0, 1, "Key and octave", [&] (d x, d y) { step (g, x - 8, y, 100, "C"); words (g, x + 130, y, { "Nearest", "C1", "C2" }, { 0 }, cA, 15); }); cell (0, 2, "A note plays", [&] (d x, d y) { words (g, x, y, { "While held", "To the end" }, { 0 }, cA, 15); });
        cell (1, 0, "Quality", [&] (d x, d y) { step (g, x - 8, y, 250, "WAV  24-bit  44.1 kHz"); }); cell (1, 1, "Folder", [&] (d x, d y) { word (g, "Music / Sound Stitch / Exports", R ((float) x, (float) y - 12, 300, 24), bf (15, true), W (.92)); }); cell (1, 2, "Names", [&] (d x, d y) { words (g, x, y, { "Sound A x Sound B", "Typed" }, { 0 }, cB, 15); });
        cell (2, 0, "Output of a new sound", [&] (d x, d y) { words (g, x, y, { "Soft clip", "Normalize", "Off" }, { 2 }, stc, 15); }); cell (2, 1, "Window", [&] (d x, d y) { step (g, x - 8, y, 120, "85 %"); }); cell (2, 2, "Opens in", [&] (d x, d y) { words (g, x, y, { "Simple", "Advanced" }, { 0 }, stc, 15); });
    }
    return im;
}
}
int advs (const juce::File& out, const juce::String& what)
{
    const char* a[] { "Sliders under each sound", "Three columns like FX", "Only names and numbers", "One strip, choose the sound", "Knobs like FX" }; const char* b[] { "Three columns", "Chapters on the left", "One box in front", "A menu under the gear", "Three sounds in their colours" }; ss::ui::soundColours().a = cA; ss::ui::soundColours().b = cB; ss::ui::soundColours().c = cC;
    for (int k = 0; k < 5; ++k) { const S n (k + 1); if (what == "adv" || what == "adv-stitch") savePng (advanced (false, k), out.getChildFile ("Stitch Advanced " + n + " - " + a[k] + ".png")); if (what == "adv" || what == "adv-blend") savePng (advanced (true, k), out.getChildFile ("Blend Advanced " + n + " - " + a[k] + ".png")); if (what == "adv" || what == "adv-settings") savePng (settings (k), out.getChildFile ("Settings " + n + " - " + b[k] + ".png")); } return 0;
}
}
